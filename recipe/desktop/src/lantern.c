/*
 * lantern: Shadow Lantern's desktop. A small Wayland compositor (built on wlroots 0.19, starting from its
 * public-domain example, tinywl) that does only what a game console does:
 *   - every program fills the screen, one at a time; the newest one is in front;
 *   - lantern-menu (the sand menu and the FATE panel, a normal Wayland program) floats above them when
 *     called, and gets the keyboard while it's up;
 *   - the keys in lantern.conf's `keys` section work from anywhere (a tap of the Windows key alone: the menu);
 *   - the commands in its `start` section run once, when Lantern starts.
 * It talks to lantern-menu over two small sockets in $XDG_RUNTIME_DIR:
 *   lantern.sock       (here)  list | focus ID | close ID | close-current | show | hide | exec CMD | reload
 *   lantern-menu.sock  (menu)  show | alert TEXT          (sent from here)
 * Start it from a text console:  lantern        (it starts lantern-menu itself)
 */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>
#include <wayland-server-core.h>
#include <xkbcommon/xkbcommon.h>
#define WLR_USE_UNSTABLE
#include <wlr/backend.h>
#include <wlr/backend/session.h>
#include <wlr/backend/libinput.h>
#include <libinput.h>
#include <wlr/render/allocator.h>
#include <wlr/render/wlr_renderer.h>
#include <wlr/types/wlr_compositor.h>
#include <wlr/types/wlr_cursor.h>
#include <wlr/types/wlr_data_device.h>
#include <wlr/types/wlr_idle_notify_v1.h>
#include <wlr/types/wlr_input_device.h>
#include <wlr/types/wlr_keyboard.h>
#include <wlr/types/wlr_output.h>
#include <wlr/types/wlr_output_layout.h>
#include <wlr/types/wlr_pointer.h>
#include <wlr/types/wlr_scene.h>
#include <wlr/types/wlr_screencopy_v1.h>
#include <wlr/types/wlr_seat.h>
#include <wlr/types/wlr_subcompositor.h>
#include <wlr/types/wlr_xcursor_manager.h>
#include <wlr/types/wlr_xdg_output_v1.h>
#include <wlr/types/wlr_xdg_shell.h>
#include <wlr/util/log.h>

#define MENU_ID "lantern-menu"

/* ------------------------------------------------------------------ what Lantern keeps */
struct bind { uint32_t mods; xkb_keysym_t sym; bool tap_super; char *cmd; };

static struct {
    struct wl_display *display;
    struct wlr_backend *backend;
    struct wlr_session *session;              /* the seat (seatd): Ctrl+Alt+F1..F12 change the text screen */
    struct wlr_renderer *renderer;
    struct wlr_allocator *allocator;
    struct wlr_scene *scene;
    struct wlr_scene_output_layout *scene_layout;
    struct wlr_scene_tree *apps, *top;            /* programs; the menu above them */
    struct wlr_xdg_shell *xdg_shell;
    struct wlr_output_layout *layout;
    struct wlr_cursor *cursor;
    struct wlr_xcursor_manager *cursor_mgr;
    struct wlr_seat *seat;
    struct wlr_idle_notifier_v1 *idle;
    struct wl_list views;                         /* struct view.link, front first */
    struct wl_list keyboards;
    struct wl_list outputs;
    struct view *menu;                            /* lantern-menu's window, when it's there */
    bool menu_up;
    struct bind *binds; int nbinds;
    bool super_alone;                             /* the Windows key went down and nothing else since */
    int next_id;
    char conf[512];
    struct wl_listener new_output, new_input, new_toplevel, new_popup;
    struct wl_listener cursor_motion, cursor_motion_abs, cursor_button, cursor_axis, cursor_frame;
    struct wl_listener request_cursor, request_selection;
} L;

struct view {
    struct wl_list link;
    struct wlr_xdg_toplevel *toplevel;
    struct wlr_scene_tree *tree;
    int id;
    bool mapped, is_menu;
    struct wl_listener map, unmap, commit, destroy, request_fullscreen;
};

struct output { struct wl_list link; struct wlr_output *wlr; struct wl_listener frame, request_state, destroy; };
struct keyboard { struct wl_list link; struct wlr_keyboard *wlr; struct wl_listener modifiers, key, destroy; };

/* ------------------------------------------------------------------ small helpers */
static void run(const char *cmd) {
    if (!cmd || !*cmd) return;
    pid_t p = fork();
    if (p == 0) {
        setsid();
        signal(SIGCHLD, SIG_DFL); signal(SIGPIPE, SIG_DFL);
        execl("/bin/sh", "sh", "-c", cmd, (char *) NULL);
        _exit(127);
    }
}

static const char *runtime_dir(void) {
    const char *d = getenv("XDG_RUNTIME_DIR");
    return d && *d ? d : "/tmp";
}

static void tell_menu(const char *msg) {
    char path[256];
    snprintf(path, sizeof path, "%s/lantern-menu.sock", runtime_dir());
    int s = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (s < 0) return;
    struct sockaddr_un a = { .sun_family = AF_UNIX };
    snprintf(a.sun_path, sizeof a.sun_path, "%s", path);
    if (connect(s, (struct sockaddr *) &a, sizeof a) == 0) {
        ssize_t r = write(s, msg, strlen(msg)); (void) r;
    }
    close(s);
}

static void output_box(struct wlr_box *box) {
    struct wlr_output *o = wlr_output_layout_get_center_output(L.layout);
    if (o) wlr_output_layout_get_box(L.layout, o, box);
    else *box = (struct wlr_box){ 0, 0, 1280, 800 };
}

/* ------------------------------------------------------------------ lantern.conf: keys and start */
static const char *conf_path(void) {
    const char *e = getenv("LANTERN_CONF");
    if (e && *e) { snprintf(L.conf, sizeof L.conf, "%s", e); return L.conf; }
    const char *x = getenv("XDG_CONFIG_HOME"), *h = getenv("HOME");
    if (x && *x) snprintf(L.conf, sizeof L.conf, "%s/shadow/lantern.conf", x);
    else snprintf(L.conf, sizeof L.conf, "%s/.config/shadow/lantern.conf", h ? h : "/root");
    return L.conf;
}

static char *trim(char *s) {
    while (*s == ' ' || *s == '\t') s++;
    char *e = s + strlen(s);
    while (e > s && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\n' || e[-1] == '\r')) *--e = 0;
    /* a note: " # " standing alone */
    for (char *p = s; *p; p++)
        if (*p == '#' && (p == s || p[-1] == ' ' || p[-1] == '\t') && (p[1] == 0 || p[1] == ' ' || p[1] == '\t')) {
            *p = 0; e = p;
            while (e > s && (e[-1] == ' ' || e[-1] == '\t')) *--e = 0;
            break;
        }
    return s;
}

static bool parse_combo(const char *combo, struct bind *b) {
    char buf[128]; snprintf(buf, sizeof buf, "%s", combo);
    b->mods = 0; b->sym = XKB_KEY_NoSymbol; b->tap_super = false;
    char *save = NULL, *last = NULL;
    for (char *t = strtok_r(buf, "+", &save); t; t = strtok_r(NULL, "+", &save)) {
        if (last) {
            if (!strcasecmp(last, "super") || !strcasecmp(last, "win") || !strcasecmp(last, "logo")) b->mods |= WLR_MODIFIER_LOGO;
            else if (!strcasecmp(last, "ctrl") || !strcasecmp(last, "control")) b->mods |= WLR_MODIFIER_CTRL;
            else if (!strcasecmp(last, "alt")) b->mods |= WLR_MODIFIER_ALT;
            else if (!strcasecmp(last, "shift")) b->mods |= WLR_MODIFIER_SHIFT;
            else return false;
        }
        last = t;
    }
    if (!last) return false;
    if (!b->mods && (!strcasecmp(last, "super") || !strcasecmp(last, "win"))) { b->tap_super = true; return true; }
    b->sym = xkb_keysym_from_name(last, XKB_KEYSYM_CASE_INSENSITIVE);
    return b->sym != XKB_KEY_NoSymbol;
}

static void load_conf(bool run_start) {
    for (int i = 0; i < L.nbinds; i++) free(L.binds[i].cmd);
    free(L.binds); L.binds = NULL; L.nbinds = 0;
    FILE *f = fopen(conf_path(), "r");
    if (!f) { wlr_log(WLR_INFO, "lantern: no %s yet", L.conf); return; }
    char line[1024], section[32] = "";
    while (fgets(line, sizeof line, f)) {
        char *s = trim(line);
        if (!*s || *s == '#') continue;
        char first[64] = ""; sscanf(s, "%63s", first);
        if (!strcmp(first, "keys") || !strcmp(first, "start") || !strcmp(first, "look") || !strcmp(first, "menu")
            || !strcmp(first, "corner") || !strcmp(first, "tab") || !strcmp(first, "include")) {
            snprintf(section, sizeof section, "%s", first);
            continue;
        }
        if (!strcmp(section, "keys") && !strcmp(first, "bind")) {
            char combo[128] = ""; int n = 0;
            if (sscanf(s, "bind %127s %n", combo, &n) < 1 || !n) continue;
            struct bind b;
            if (!parse_combo(combo, &b)) { wlr_log(WLR_ERROR, "lantern.conf: unknown keys %s", combo); continue; }
            b.cmd = strdup(s + n);   /* menu, slumber, fate ..., close and hide are Lantern's own; anything else runs */
            L.binds = realloc(L.binds, sizeof *L.binds * (L.nbinds + 1));
            L.binds[L.nbinds++] = b;
        } else if (!strcmp(section, "start") && !strcmp(first, "run") && run_start) {
            run(trim(s + 3));
        }
    }
    fclose(f);
    wlr_log(WLR_INFO, "lantern: %d keys from %s", L.nbinds, L.conf);
}

/* ------------------------------------------------------------------ windows */
static struct view *front_app(void) {
    struct view *v;
    wl_list_for_each(v, &L.views, link) if (v->mapped && !v->is_menu) return v;
    return NULL;
}

static void keyboard_to(struct wlr_surface *surface) {
    struct wlr_keyboard *kb = wlr_seat_get_keyboard(L.seat);
    if (!surface) { wlr_seat_keyboard_notify_clear_focus(L.seat); return; }
    if (kb) wlr_seat_keyboard_notify_enter(L.seat, surface, kb->keycodes, kb->num_keycodes, &kb->modifiers);
    else wlr_seat_keyboard_notify_enter(L.seat, surface, NULL, 0, NULL);
}

static void fit(struct view *v) {
    struct wlr_box box; output_box(&box);
    wlr_scene_node_set_position(&v->tree->node, box.x, box.y);
    wlr_xdg_toplevel_set_size(v->toplevel, box.width, box.height);
    if (!v->is_menu) wlr_xdg_toplevel_set_fullscreen(v->toplevel, true);
}

static void focus_app(struct view *v) {
    if (!v || v->is_menu) return;
    struct view *old = front_app();
    if (old && old != v) wlr_xdg_toplevel_set_activated(old->toplevel, false);
    wl_list_remove(&v->link);
    wl_list_insert(&L.views, &v->link);
    struct view *o;                                      /* only the one in front is shown: like a console */
    wl_list_for_each(o, &L.views, link) if (!o->is_menu) wlr_scene_node_set_enabled(&o->tree->node, o == v);
    wlr_scene_node_raise_to_top(&v->tree->node);
    wlr_xdg_toplevel_set_activated(v->toplevel, true);
    if (!L.menu_up) keyboard_to(v->toplevel->base->surface);
}

static void menu_show(bool up) {
    L.menu_up = up && L.menu;
    if (L.menu) {
        wlr_scene_node_set_enabled(&L.menu->tree->node, L.menu_up);
        if (L.menu_up) { wlr_scene_node_raise_to_top(&L.menu->tree->node); keyboard_to(L.menu->toplevel->base->surface); }
    }
    if (!L.menu_up) {
        struct view *v = front_app();
        keyboard_to(v ? v->toplevel->base->surface : NULL);
        if (!v && L.menu) { /* nothing open: the menu is all there is */
            L.menu_up = true;
            wlr_scene_node_set_enabled(&L.menu->tree->node, true);
            keyboard_to(L.menu->toplevel->base->surface);
        }
    }
}

static void menu_call(const char *msg) { tell_menu(msg); menu_show(true); }

/* a key's command: Lantern's own words, or anything to run */
static void do_cmd(const char *cmd) {
    if (!strcmp(cmd, "menu")) menu_call("show");
    else if (!strcmp(cmd, "slumber") || !strncmp(cmd, "fate", 4) || !strncmp(cmd, "alert", 5)) menu_call(cmd);
    else if (!strcmp(cmd, "close")) { struct view *v = front_app(); if (v) wlr_xdg_toplevel_send_close(v->toplevel); }
    else if (!strcmp(cmd, "hide")) { tell_menu("hide"); }
    else if (!strcmp(cmd, "quit")) wl_display_terminate(L.display);      /* leave Lantern (bind it if you want a way out) */
    else run(cmd);
}

static void view_map(struct wl_listener *l, void *data) {
    (void) data;
    struct view *v = wl_container_of(l, v, map);
    v->mapped = true;
    if (v->is_menu) { L.menu = v; fit(v); menu_show(true); return; }
    fit(v);
    focus_app(v);
    if (L.menu_up) { menu_show(false); }                 /* a program just opened: show it */
}

static void view_unmap(struct wl_listener *l, void *data) {
    (void) data;
    struct view *v = wl_container_of(l, v, unmap);
    v->mapped = false;
    if (v->is_menu) { L.menu = NULL; L.menu_up = false; return; }
    struct view *next = front_app();
    if (next) focus_app(next);
    else menu_call("show");                              /* the last program closed: back to the menu */
}

static void view_commit(struct wl_listener *l, void *data) {
    (void) data;
    struct view *v = wl_container_of(l, v, commit);
    if (v->toplevel->base->initial_commit) {
        const char *id = v->toplevel->app_id;
        v->is_menu = id && !strcmp(id, MENU_ID);
        if (v->is_menu) {
            wlr_scene_node_reparent(&v->tree->node, L.top);
        }
        struct wlr_box box; output_box(&box);
        wlr_xdg_toplevel_set_size(v->toplevel, box.width, box.height);
        if (!v->is_menu) wlr_xdg_toplevel_set_fullscreen(v->toplevel, true);
    }
}

static void view_destroy(struct wl_listener *l, void *data) {
    (void) data;
    struct view *v = wl_container_of(l, v, destroy);
    if (L.menu == v) { L.menu = NULL; L.menu_up = false; }
    wl_list_remove(&v->map.link); wl_list_remove(&v->unmap.link); wl_list_remove(&v->commit.link);
    wl_list_remove(&v->destroy.link); wl_list_remove(&v->request_fullscreen.link);
    wl_list_remove(&v->link);
    free(v);
}

static void view_request_fullscreen(struct wl_listener *l, void *data) {
    (void) data;
    struct view *v = wl_container_of(l, v, request_fullscreen);
    if (v->toplevel->base->initialized) wlr_xdg_surface_schedule_configure(v->toplevel->base);
}

static void new_toplevel(struct wl_listener *l, void *data) {
    (void) l;
    struct wlr_xdg_toplevel *t = data;
    struct view *v = calloc(1, sizeof *v);
    v->toplevel = t;
    v->id = ++L.next_id;
    v->tree = wlr_scene_xdg_surface_create(L.apps, t->base);
    v->tree->node.data = v;
    t->base->data = v->tree;
    v->map.notify = view_map; wl_signal_add(&t->base->surface->events.map, &v->map);
    v->unmap.notify = view_unmap; wl_signal_add(&t->base->surface->events.unmap, &v->unmap);
    v->commit.notify = view_commit; wl_signal_add(&t->base->surface->events.commit, &v->commit);
    v->destroy.notify = view_destroy; wl_signal_add(&t->events.destroy, &v->destroy);
    v->request_fullscreen.notify = view_request_fullscreen; wl_signal_add(&t->events.request_fullscreen, &v->request_fullscreen);
    wl_list_insert(L.views.prev, &v->link);
}

struct popup { struct wlr_xdg_popup *popup; struct wl_listener commit, destroy; };
static void popup_commit(struct wl_listener *l, void *data) {
    (void) data;
    struct popup *p = wl_container_of(l, p, commit);
    if (p->popup->base->initial_commit) wlr_xdg_surface_schedule_configure(p->popup->base);
}
static void popup_destroy(struct wl_listener *l, void *data) {
    (void) data;
    struct popup *p = wl_container_of(l, p, destroy);
    wl_list_remove(&p->commit.link); wl_list_remove(&p->destroy.link);
    free(p);
}
static void new_popup(struct wl_listener *l, void *data) {
    (void) l;
    struct wlr_xdg_popup *xp = data;
    struct popup *p = calloc(1, sizeof *p);
    p->popup = xp;
    struct wlr_xdg_surface *parent = wlr_xdg_surface_try_from_wlr_surface(xp->parent);
    if (parent && parent->data) xp->base->data = wlr_scene_xdg_surface_create(parent->data, xp->base);
    p->commit.notify = popup_commit; wl_signal_add(&xp->base->surface->events.commit, &p->commit);
    p->destroy.notify = popup_destroy; wl_signal_add(&xp->events.destroy, &p->destroy);
}

/* ------------------------------------------------------------------ keyboard */
static bool handle_bind(uint32_t mods, xkb_keysym_t sym) {
    xkb_keysym_t lower = xkb_keysym_to_lower(sym);
    for (int i = 0; i < L.nbinds; i++) {
        struct bind *b = &L.binds[i];
        if (b->tap_super) continue;
        if (b->mods == mods && (b->sym == sym || b->sym == lower)) { do_cmd(b->cmd); return true; }
    }
    return false;
}

static void keyboard_key(struct wl_listener *l, void *data) {
    struct keyboard *k = wl_container_of(l, k, key);
    struct wlr_keyboard_key_event *ev = data;
    wlr_idle_notifier_v1_notify_activity(L.idle, L.seat);
    uint32_t keycode = ev->keycode + 8;
    const xkb_keysym_t *syms;
    int n = xkb_state_key_get_syms(k->wlr->xkb_state, keycode, &syms);
    uint32_t mods = wlr_keyboard_get_modifiers(k->wlr);
    bool handled = false;
    for (int i = 0; i < n; i++) {
        bool is_super = syms[i] == XKB_KEY_Super_L || syms[i] == XKB_KEY_Super_R;
        if (ev->state == WL_KEYBOARD_KEY_STATE_PRESSED) {
            if (is_super) { L.super_alone = true; continue; }
            L.super_alone = false;
            if (syms[i] >= XKB_KEY_XF86Switch_VT_1 && syms[i] <= XKB_KEY_XF86Switch_VT_12) {   /* Ctrl+Alt+Fn: another text screen */
                if (L.session) wlr_session_change_vt(L.session, syms[i] - XKB_KEY_XF86Switch_VT_1 + 1);
                handled = true; continue;
            }
            if (mods & (WLR_MODIFIER_LOGO | WLR_MODIFIER_CTRL | WLR_MODIFIER_ALT) || (syms[i] >= XKB_KEY_XF86MonBrightnessUp && syms[i] <= 0x1008FFFF))
                handled |= handle_bind(mods, syms[i]);
            else if (!L.menu_up)
                handled |= handle_bind(mods, syms[i]);
        } else if (is_super && L.super_alone) {
            L.super_alone = false;
            for (int b = 0; b < L.nbinds; b++) if (L.binds[b].tap_super) { do_cmd(L.binds[b].cmd); handled = true; }
        }
    }
    if (!handled) {
        wlr_seat_set_keyboard(L.seat, k->wlr);
        wlr_seat_keyboard_notify_key(L.seat, ev->time_msec, ev->keycode, ev->state);
    }
}

static void keyboard_modifiers(struct wl_listener *l, void *data) {
    (void) data;
    struct keyboard *k = wl_container_of(l, k, modifiers);
    wlr_seat_set_keyboard(L.seat, k->wlr);
    wlr_seat_keyboard_notify_modifiers(L.seat, &k->wlr->modifiers);
}

static void keyboard_destroy(struct wl_listener *l, void *data) {
    (void) data;
    struct keyboard *k = wl_container_of(l, k, destroy);
    wl_list_remove(&k->modifiers.link); wl_list_remove(&k->key.link); wl_list_remove(&k->destroy.link);
    wl_list_remove(&k->link);
    free(k);
}

static void new_keyboard(struct wlr_input_device *dev) {
    struct wlr_keyboard *wk = wlr_keyboard_from_input_device(dev);
    struct keyboard *k = calloc(1, sizeof *k);
    k->wlr = wk;
    struct xkb_context *ctx = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
    struct xkb_rule_names names = { .layout = getenv("XKB_DEFAULT_LAYOUT") };
    struct xkb_keymap *km = xkb_keymap_new_from_names(ctx, &names, XKB_KEYMAP_COMPILE_NO_FLAGS);
    wlr_keyboard_set_keymap(wk, km);
    xkb_keymap_unref(km); xkb_context_unref(ctx);
    const char *d = getenv("LANTERN_REPEAT_DELAY"), *r = getenv("LANTERN_REPEAT_RATE");
    wlr_keyboard_set_repeat_info(wk, r ? atoi(r) : 30, d ? atoi(d) : 300);
    k->modifiers.notify = keyboard_modifiers; wl_signal_add(&wk->events.modifiers, &k->modifiers);
    k->key.notify = keyboard_key; wl_signal_add(&wk->events.key, &k->key);
    k->destroy.notify = keyboard_destroy; wl_signal_add(&dev->events.destroy, &k->destroy);
    wlr_seat_set_keyboard(L.seat, wk);
    wl_list_insert(&L.keyboards, &k->link);
}

static void new_input(struct wl_listener *l, void *data) {
    (void) l;
    struct wlr_input_device *dev = data;
    if (dev->type == WLR_INPUT_DEVICE_KEYBOARD) new_keyboard(dev);
    else if (dev->type == WLR_INPUT_DEVICE_POINTER) {
        wlr_cursor_attach_input_device(L.cursor, dev);
        if (wlr_input_device_is_libinput(dev)) {           /* a laptop's touchpad: tap to click, quiet while typing */
            struct libinput_device *li = wlr_libinput_get_device_handle(dev);
            if (libinput_device_config_tap_get_finger_count(li) > 0) {
                libinput_device_config_tap_set_enabled(li, LIBINPUT_CONFIG_TAP_ENABLED);
                libinput_device_config_tap_set_drag_enabled(li, LIBINPUT_CONFIG_DRAG_ENABLED);
            }
            if (libinput_device_config_dwt_is_available(li)) libinput_device_config_dwt_set_enabled(li, LIBINPUT_CONFIG_DWT_ENABLED);
        }
    }
    uint32_t caps = WL_SEAT_CAPABILITY_POINTER;
    if (!wl_list_empty(&L.keyboards)) caps |= WL_SEAT_CAPABILITY_KEYBOARD;
    wlr_seat_set_capabilities(L.seat, caps);
}

/* ------------------------------------------------------------------ pointer */
static void pointer_moved(uint32_t time) {
    double sx, sy;
    struct wlr_scene_node *node = wlr_scene_node_at(&L.scene->tree.node, L.cursor->x, L.cursor->y, &sx, &sy);
    struct wlr_surface *surface = NULL;
    if (node && node->type == WLR_SCENE_NODE_BUFFER) {
        struct wlr_scene_surface *ss = wlr_scene_surface_try_from_buffer(wlr_scene_buffer_from_node(node));
        if (ss) surface = ss->surface;
    }
    if (!surface) { wlr_cursor_set_xcursor(L.cursor, L.cursor_mgr, "default"); wlr_seat_pointer_clear_focus(L.seat); return; }
    wlr_seat_pointer_notify_enter(L.seat, surface, sx, sy);
    wlr_seat_pointer_notify_motion(L.seat, time, sx, sy);
}
static void cursor_motion(struct wl_listener *l, void *data) {
    (void) l; struct wlr_pointer_motion_event *ev = data;
    wlr_cursor_move(L.cursor, &ev->pointer->base, ev->delta_x, ev->delta_y);
    wlr_idle_notifier_v1_notify_activity(L.idle, L.seat);
    pointer_moved(ev->time_msec);
}
static void cursor_motion_abs(struct wl_listener *l, void *data) {
    (void) l; struct wlr_pointer_motion_absolute_event *ev = data;
    wlr_cursor_warp_absolute(L.cursor, &ev->pointer->base, ev->x, ev->y);
    wlr_idle_notifier_v1_notify_activity(L.idle, L.seat);
    pointer_moved(ev->time_msec);
}
static void cursor_button(struct wl_listener *l, void *data) {
    (void) l; struct wlr_pointer_button_event *ev = data;
    wlr_idle_notifier_v1_notify_activity(L.idle, L.seat);
    wlr_seat_pointer_notify_button(L.seat, ev->time_msec, ev->button, ev->state);
}
static void cursor_axis(struct wl_listener *l, void *data) {
    (void) l; struct wlr_pointer_axis_event *ev = data;
    wlr_seat_pointer_notify_axis(L.seat, ev->time_msec, ev->orientation, ev->delta, ev->delta_discrete, ev->source, ev->relative_direction);
}
static void cursor_frame(struct wl_listener *l, void *data) { (void) l; (void) data; wlr_seat_pointer_notify_frame(L.seat); }
static void request_cursor(struct wl_listener *l, void *data) {
    (void) l; struct wlr_seat_pointer_request_set_cursor_event *ev = data;
    if (L.seat->pointer_state.focused_client == ev->seat_client) wlr_cursor_set_surface(L.cursor, ev->surface, ev->hotspot_x, ev->hotspot_y);
}
static void request_selection(struct wl_listener *l, void *data) {
    (void) l; struct wlr_seat_request_set_selection_event *ev = data;
    wlr_seat_set_selection(L.seat, ev->source, ev->serial);
}

/* ------------------------------------------------------------------ screens */
static void output_frame(struct wl_listener *l, void *data) {
    (void) data;
    struct output *o = wl_container_of(l, o, frame);
    struct wlr_scene_output *so = wlr_scene_get_scene_output(L.scene, o->wlr);
    wlr_scene_output_commit(so, NULL);
    struct timespec now; clock_gettime(CLOCK_MONOTONIC, &now);
    wlr_scene_output_send_frame_done(so, &now);
}
static void output_request_state(struct wl_listener *l, void *data) {
    struct output *o = wl_container_of(l, o, request_state);
    const struct wlr_output_event_request_state *ev = data;
    wlr_output_commit_state(o->wlr, ev->state);
}
static void output_destroy(struct wl_listener *l, void *data) {
    (void) data;
    struct output *o = wl_container_of(l, o, destroy);
    wl_list_remove(&o->frame.link); wl_list_remove(&o->request_state.link); wl_list_remove(&o->destroy.link);
    wl_list_remove(&o->link);
    free(o);
}
static void new_output(struct wl_listener *l, void *data) {
    (void) l;
    struct wlr_output *wo = data;
    wlr_output_init_render(wo, L.allocator, L.renderer);
    struct wlr_output_state st; wlr_output_state_init(&st);
    wlr_output_state_set_enabled(&st, true);
    struct wlr_output_mode *mode = wlr_output_preferred_mode(wo);
    if (mode) wlr_output_state_set_mode(&st, mode);
    wlr_output_commit_state(wo, &st);
    wlr_output_state_finish(&st);
    struct output *o = calloc(1, sizeof *o);
    o->wlr = wo;
    o->frame.notify = output_frame; wl_signal_add(&wo->events.frame, &o->frame);
    o->request_state.notify = output_request_state; wl_signal_add(&wo->events.request_state, &o->request_state);
    o->destroy.notify = output_destroy; wl_signal_add(&wo->events.destroy, &o->destroy);
    wl_list_insert(&L.outputs, &o->link);
    struct wlr_output_layout_output *lo = wlr_output_layout_add_auto(L.layout, wo);
    struct wlr_scene_output *so = wlr_scene_output_create(L.scene, wo);
    wlr_scene_output_layout_add_output(L.scene_layout, lo, so);
    struct view *v;                                       /* everything refits the new screen */
    wl_list_for_each(v, &L.views, link) if (v->mapped) fit(v);
}

/* ------------------------------------------------------------------ lantern.sock: what lantern-menu asks */
static int ctl_fd = -1;
static int ctl_ready(int fd, uint32_t mask, void *data) {
    (void) mask; (void) data;
    int c = accept4(fd, NULL, NULL, SOCK_CLOEXEC);
    if (c < 0) return 0;
    char buf[1024] = {0};
    ssize_t n = read(c, buf, sizeof buf - 1);
    if (n > 0) {
        buf[n] = 0;
        char *cmd = trim(buf);
        char out[8192] = ""; size_t used = 0;
        if (!strcmp(cmd, "list")) {                       /* open programs, front first: ID APP_ID TITLE */
            struct view *v;
            wl_list_for_each(v, &L.views, link) if (v->mapped && !v->is_menu && used < sizeof out - 300)
                used += snprintf(out + used, sizeof out - used, "%d %s %s\n", v->id,
                    v->toplevel->app_id && *v->toplevel->app_id ? v->toplevel->app_id : "program",
                    v->toplevel->title ? v->toplevel->title : "");
        } else if (!strncmp(cmd, "focus ", 6) || !strncmp(cmd, "close ", 6)) {
            int id = atoi(cmd + 6); struct view *v;
            wl_list_for_each(v, &L.views, link) if (v->id == id && !v->is_menu) {
                if (cmd[0] == 'f') { focus_app(v); menu_show(false); } else wlr_xdg_toplevel_send_close(v->toplevel);
                break;
            }
        } else if (!strcmp(cmd, "close-current")) {
            struct view *v = front_app();
            if (v) wlr_xdg_toplevel_send_close(v->toplevel);
        } else if (!strcmp(cmd, "show")) {
            menu_call("show");
        } else if (!strcmp(cmd, "raise")) {                /* the menu asks to come forward (alert, FATE, SLUMBER) */
            menu_show(true);
        } else if (!strcmp(cmd, "hide")) {
            menu_show(false);
        } else if (!strncmp(cmd, "exec ", 5)) {
            run(cmd + 5);
        } else if (!strcmp(cmd, "reload")) {
            load_conf(false);
        } else if (!strcmp(cmd, "quit")) {
            wl_display_terminate(L.display);
        }
        if (!*out) snprintf(out, sizeof out, "ok\n");
        ssize_t w = write(c, out, strlen(out)); (void) w;
    }
    close(c);
    return 0;
}

static void ctl_start(void) {
    struct sockaddr_un a = { .sun_family = AF_UNIX };
    snprintf(a.sun_path, sizeof a.sun_path, "%s/lantern.sock", runtime_dir());
    unlink(a.sun_path);
    ctl_fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (ctl_fd < 0 || bind(ctl_fd, (struct sockaddr *) &a, sizeof a) < 0 || listen(ctl_fd, 8) < 0) {
        wlr_log(WLR_ERROR, "lantern: can't open %s", a.sun_path); return;
    }
    chmod(a.sun_path, 0600);
    wl_event_loop_add_fd(wl_display_get_event_loop(L.display), ctl_fd, WL_EVENT_READABLE, ctl_ready, NULL);
}

static int on_signal(int sig, void *data) {
    (void) data;
    if (sig == SIGHUP) load_conf(false);
    else wl_display_terminate(L.display);
    return 0;
}

int main(int argc, char **argv) {
    wlr_log_init(getenv("LANTERN_DEBUG") ? WLR_DEBUG : WLR_INFO, NULL);
    if (argc > 1 && (!strcmp(argv[1], "-h") || !strcmp(argv[1], "--help"))) {
        puts("lantern: Shadow Lantern's desktop. Run it from a text console. It reads ~/.config/shadow/lantern.conf\n"
             "(keys, start) and starts lantern-menu. A key bound to `quit` leaves it.");
        return 0;
    }
    signal(SIGCHLD, SIG_IGN);
    wl_list_init(&L.views); wl_list_init(&L.keyboards); wl_list_init(&L.outputs);
    L.display = wl_display_create();
    struct wl_event_loop *loop = wl_display_get_event_loop(L.display);
    L.backend = wlr_backend_autocreate(loop, &L.session);
    if (!L.backend) { wlr_log(WLR_ERROR, "lantern: no screen to use"); return 1; }
    L.renderer = wlr_renderer_autocreate(L.backend);
    if (!L.renderer) { wlr_log(WLR_ERROR, "lantern: no renderer"); return 1; }
    wlr_renderer_init_wl_display(L.renderer, L.display);
    L.allocator = wlr_allocator_autocreate(L.backend, L.renderer);
    wlr_compositor_create(L.display, 5, L.renderer);
    wlr_subcompositor_create(L.display);
    wlr_data_device_manager_create(L.display);
    L.layout = wlr_output_layout_create(L.display);
    L.new_output.notify = new_output; wl_signal_add(&L.backend->events.new_output, &L.new_output);
    L.scene = wlr_scene_create();
    L.scene_layout = wlr_scene_attach_output_layout(L.scene, L.layout);
    L.apps = wlr_scene_tree_create(&L.scene->tree);
    L.top = wlr_scene_tree_create(&L.scene->tree);
    L.xdg_shell = wlr_xdg_shell_create(L.display, 3);
    L.new_toplevel.notify = new_toplevel; wl_signal_add(&L.xdg_shell->events.new_toplevel, &L.new_toplevel);
    L.new_popup.notify = new_popup; wl_signal_add(&L.xdg_shell->events.new_popup, &L.new_popup);
    L.cursor = wlr_cursor_create();
    wlr_cursor_attach_output_layout(L.cursor, L.layout);
    L.cursor_mgr = wlr_xcursor_manager_create(NULL, 24);
    L.cursor_motion.notify = cursor_motion; wl_signal_add(&L.cursor->events.motion, &L.cursor_motion);
    L.cursor_motion_abs.notify = cursor_motion_abs; wl_signal_add(&L.cursor->events.motion_absolute, &L.cursor_motion_abs);
    L.cursor_button.notify = cursor_button; wl_signal_add(&L.cursor->events.button, &L.cursor_button);
    L.cursor_axis.notify = cursor_axis; wl_signal_add(&L.cursor->events.axis, &L.cursor_axis);
    L.cursor_frame.notify = cursor_frame; wl_signal_add(&L.cursor->events.frame, &L.cursor_frame);
    L.new_input.notify = new_input; wl_signal_add(&L.backend->events.new_input, &L.new_input);
    L.seat = wlr_seat_create(L.display, "seat0");
    L.request_cursor.notify = request_cursor; wl_signal_add(&L.seat->events.request_set_cursor, &L.request_cursor);
    L.request_selection.notify = request_selection; wl_signal_add(&L.seat->events.request_set_selection, &L.request_selection);
    L.idle = wlr_idle_notifier_v1_create(L.display);
    wlr_screencopy_manager_v1_create(L.display);
    wlr_xdg_output_manager_v1_create(L.display, L.layout);

    const char *socket = wl_display_add_socket_auto(L.display);
    if (!socket) { wlr_backend_destroy(L.backend); return 1; }
    if (!wlr_backend_start(L.backend)) { wlr_backend_destroy(L.backend); wl_display_destroy(L.display); return 1; }
    setenv("WAYLAND_DISPLAY", socket, true);
    setenv("XDG_CURRENT_DESKTOP", "Lantern", true);
    setenv("SDL_VIDEO_DRIVER", "wayland", false);
    setenv("MOZ_ENABLE_WAYLAND", "1", false);
    setenv("QT_QPA_PLATFORM", "wayland", false);
    setenv("GDK_BACKEND", "wayland", false);
    wl_event_loop_add_signal(loop, SIGHUP, on_signal, NULL);
    wl_event_loop_add_signal(loop, SIGTERM, on_signal, NULL);
    wl_event_loop_add_signal(loop, SIGINT, on_signal, NULL);
    ctl_start();
    load_conf(true);
    const char *menu = getenv("LANTERN_MENU");
    run(menu && *menu ? menu : "lantern-menu");
    wlr_log(WLR_INFO, "lantern: running on WAYLAND_DISPLAY=%s", socket);
    wl_display_run(L.display);

    /* leaving: close every program, then let the system take back the screen (the process ends here) */
    wl_display_destroy_clients(L.display);
    struct wl_listener *mine[] = { &L.new_output, &L.new_input, &L.new_toplevel, &L.new_popup, &L.cursor_motion,
        &L.cursor_motion_abs, &L.cursor_button, &L.cursor_axis, &L.cursor_frame, &L.request_cursor, &L.request_selection };
    for (size_t i = 0; i < sizeof mine / sizeof *mine; i++) wl_list_remove(&mine[i]->link);
    wlr_backend_destroy(L.backend);
    return 0;
}
