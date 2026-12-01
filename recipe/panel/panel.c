/*
 * GOLEM2.0 Control Panel.  Open it with:  doas panel
 *
 *   Q / E      previous / next tab        Up / Down   move
 *   Enter      choose                     Esc         back (or leave the panel)
 *
 * Tabs: SPELL (system) - WEAVE (controls) - MIMIC (look) - MEMORIES (Claude, logs) - TRUE NAME (about)
 * Look: black and white. Caladea letters. Pages change through sand; things drift; a light marks your choice.
 * Animation levels: Ultra light (none) / Light / Mid / Full / Auto (the panel measures the computer and picks).
 * The panel does nothing by itself: every action runs one of GOLEM2.0's tools (wifi, phone, update,
 * report, task, reboot, poweroff) and shows you what that tool said.
 */
#include <SDL3/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

#define CONF "/etc/golem/panel.conf"
#define FONT_REG "/usr/local/share/golem/Caladea-Regular.ttf"
#define FONT_BOLD "/usr/local/share/golem/Caladea-Bold.ttf"

/* ---------- Animation levels ---------- */
enum { ULTRA, LIGHT, MID, FULL, AUTO };
static const char *LEVEL_NAME[] = {"Ultra light", "Light", "Mid", "Full", "Auto"};
static const int GRAINS[] = {0, 1200, 4000, 10000};      /* sand grains per page change */
static const float DRIFT[] = {0, 1.0f, 2.0f, 3.0f};       /* how far things float, in pixels */
static int chosen = AUTO, level = MID;

/* ---------- Screen and letters ---------- */
static SDL_Window *win;
static SDL_Renderer *ren;
static int W, H;

typedef struct { stbtt_bakedchar ch[96]; SDL_Texture *tex; float size; } Font;
static Font f_small, f_big, f_tab;

static void font_load(Font *f, const char *path, float size) {
    FILE *fp = fopen(path, "rb");
    if (!fp) { fprintf(stderr, "panel: font missing: %s\n", path); exit(1); }
    static unsigned char ttf[1 << 20];
    fread(ttf, 1, sizeof ttf, fp); fclose(fp);
    unsigned char *alpha = calloc(1024 * 1024, 1);
    stbtt_BakeFontBitmap(ttf, 0, size, alpha, 1024, 1024, 32, 96, f->ch);
    unsigned char *rgba = malloc(1024 * 1024 * 4);
    for (int i = 0; i < 1024 * 1024; i++) {           /* white letters; the shape is in the alpha */
        rgba[i * 4] = rgba[i * 4 + 1] = rgba[i * 4 + 2] = 255; rgba[i * 4 + 3] = alpha[i];
    }
    f->tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, 1024, 1024);
    SDL_UpdateTexture(f->tex, NULL, rgba, 1024 * 4);
    SDL_SetTextureBlendMode(f->tex, SDL_BLENDMODE_BLEND);
    f->size = size; free(alpha); free(rgba);
}

static float text_width(Font *f, const char *s) {
    float x = 0;
    for (; *s; s++) if (*s >= 32 && *s < 128) x += f->ch[*s - 32].xadvance;
    return x;
}

/* Draws text with its top-left at (x, y). */
static void text(Font *f, const char *s, float x, float y, float alpha) {
    SDL_SetTextureAlphaModFloat(f->tex, alpha);
    float px = x, py = y + f->size * 0.8f;
    for (; *s; s++) {
        if (*s < 32 || *s >= 128) continue;
        stbtt_aligned_quad q;
        stbtt_GetBakedQuad(f->ch, 1024, 1024, *s - 32, &px, &py, &q, 1);
        SDL_FRect src = {q.s0 * 1024, q.t0 * 1024, (q.s1 - q.s0) * 1024, (q.t1 - q.t0) * 1024};
        SDL_FRect dst = {q.x0, q.y0, q.x1 - q.x0, q.y1 - q.y0};
        SDL_RenderTexture(ren, f->tex, &src, &dst);
    }
}

/* ---------- Tabs and pages ---------- */
static const char *TABS[] = {"SPELL", "WEAVE", "MIMIC", "MEMORIES", "TRUE NAME"};
enum { P_UPDATE, P_POWER, P_INSTALL, P_WIFI, P_PHONE, P_KEYS, P_ANIM, P_LOOK,
       P_CLAUDE, P_TRUTH, P_ABOUT, P_ZONES, NPAGES };
typedef struct { int tab; const char *name; int ready; } Page;
static Page PAGES[NPAGES] = {
    {0, "Update", 1}, {0, "Power", 1}, {0, "Install onto this PC", 0},
    {1, "Wi-Fi", 1}, {1, "Phone key", 1}, {1, "Keys", 0},
    {2, "Animations", 1}, {2, "Faces and colours", 0},
    {3, "Send to Claude", 1}, {3, "Truth log", 0},
    {4, "About", 1}, {4, "Zones", 0},
};

/* What the right side shows: a few lines of text (a tool's answer) and a list of choices. */
#define MAXL 40
static char lines[MAXL][160];
static int nlines;
static char items[MAXL][96];
static int nitems, sel_item;
static int tab, sel_page, focus_right;     /* focus_right: moving inside the page instead of the page list */
static char input[128];                     /* typing (the Wi-Fi password) */
static int typing;
static char typing_for[96];

static void say(const char *s) { if (nlines < MAXL) snprintf(lines[nlines++], 160, "%s", s); }
static void item(const char *s) { if (nitems < MAXL) snprintf(items[nitems++], 96, "%s", s); }

/* Runs one of GOLEM2.0's tools and puts what it said on the page. */
static void draw_all(void);
static void run(const char *cmd, int keep_items) {
    nlines = 0; say("Working..."); draw_all(); SDL_RenderPresent(ren);
    nlines = 0;
    if (!keep_items) nitems = 0;
    FILE *p = popen(cmd, "r");
    char buf[160];
    while (p && fgets(buf, sizeof buf, p)) { buf[strcspn(buf, "\n")] = 0; say(buf); }
    if (p) pclose(p);
    if (!nlines) say("(done)");
}

static int page_ids[NPAGES], npage_ids;
static void list_pages(void) {
    npage_ids = 0;
    for (int i = 0; i < NPAGES; i++) if (PAGES[i].tab == tab) page_ids[npage_ids++] = i;
}

static void save_conf(void) {
    FILE *f = fopen(CONF, "w");
    if (f) { fprintf(f, "animations=%d\n", chosen); fclose(f); }
}

/* Fills the right side for the page you're on. */
static void open_page(void) {
    int p = page_ids[sel_page];
    nlines = nitems = sel_item = 0; typing = 0;
    if (!PAGES[p].ready) { say("Later."); say("This page comes back when we build it together."); return; }
    switch (p) {
    case P_WIFI: say("Choose Scan to see the networks around you."); item("Scan"); item("Disconnect"); break;
    case P_PHONE: say("Plug in your phone, turn on USB tethering, then choose Connect."); item("Connect through the phone"); break;
    case P_UPDATE: say("Updates go into the room you're not using; yours stays safe."); item("Check for a new version"); break;
    case P_POWER: item("Restart"); item("Switch off"); break;
    case P_CLAUDE: item("Send a report"); item("Show Claude's task"); break;
    case P_ANIM:
        say("How much movement. Auto measures this computer and picks.");
        for (int i = 0; i < 5; i++) {
            char s[64]; snprintf(s, 64, "%s%s", LEVEL_NAME[i == 4 ? 4 : i], chosen == i ? "   (chosen)" : "");
            item(s);
        }
        break;
    case P_ABOUT: run("echo \"Version: $(cat /etc/golem/version)\"; "
                      "grep -o 'golem-[ab]' /proc/cmdline | sed 's/golem-/Room: /'; "
                      "echo \"Data room: $(df -h --output=avail /home | tail -n1 | tr -d ' ') free of $(df -h --output=size /home | tail -n1 | tr -d ' ')\"; "
                      "[ -s /etc/golem/github-token ] && echo 'GitHub token: set' || echo 'GitHub token: not set'", 0);
        {   char s[96]; snprintf(s, 96, "Animations now: %s", LEVEL_NAME[level]); say(s); }
        break;
    }
}

/* What Enter does on a choice. */
static void choose(void) {
    int p = page_ids[sel_page];
    const char *it = items[sel_item];
    if (p == P_WIFI) {
        if (!strcmp(it, "Scan")) {
            run("wifi list | tail -n +2", 0);
            int n = nlines; char names[MAXL][96];
            for (int i = 0; i < n; i++) snprintf(names[i], 96, "%s", lines[i]);
            nitems = 0; item("Scan"); item("Disconnect");
            nlines = 0; say(n ? "Choose a network, then type its password." : "No networks found.");
            for (int i = 0; i < n; i++) if (names[i][0]) item(names[i]);
        } else if (!strcmp(it, "Disconnect")) run("wifi off", 1);
        else { typing = 1; input[0] = 0; snprintf(typing_for, 96, "%s", it); SDL_StartTextInput(win); }
    } else if (p == P_PHONE) run("phone", 1);
    else if (p == P_UPDATE) {
        if (!strcmp(it, "Install it")) run("update yes", 0);
        else { run("update check", 0); nitems = 0; item("Check for a new version");
               for (int i = 0; i < nlines; i++) if (strstr(lines[i], "Newest tested") && !strstr(lines[i], "up to date")) { item("Install it"); break; } }
    } else if (p == P_POWER) run(sel_item == 0 ? "reboot" : "poweroff", 1);
    else if (p == P_CLAUDE) {
        if (!strcmp(it, "Send a report")) run("report", 1);
        else if (!strcmp(it, "Show Claude's task")) { run("task show", 0); nitems = 0; item("Send a report"); item("Show Claude's task"); item("Run it"); }
        else if (!strcmp(it, "Run it")) run("task yes", 1);
    } else if (p == P_ANIM) { chosen = sel_item == 4 ? AUTO : sel_item; save_conf(); SDL_Quit(); execl("/proc/self/exe", "panel", NULL); }
}

/* ---------- Sand, drift and the light ---------- */
typedef struct { float x, y, tx, ty, d; } Grain;
static Grain *grains;
static int ngrains;
static Uint64 change_at;                         /* when the last page change started */
static SDL_FRect content;                        /* the right side */

/* Turns what's on the right side into grains, so it can blow away and gather again. */
static void sand_from_content(void) {
    if (level == ULTRA) return;
    SDL_Surface *s = SDL_RenderReadPixels(ren, NULL);
    if (!s) return;
    SDL_Surface *c = SDL_ConvertSurface(s, SDL_PIXELFORMAT_RGBA32); SDL_DestroySurface(s);
    if (!c) return;
    ngrains = 0;
    for (int tries = 0; tries < GRAINS[level] * 20 && ngrains < GRAINS[level]; tries++) {
        int x = content.x + rand() % (int)content.w, y = content.y + rand() % (int)content.h;
        if (x >= c->w || y >= c->h) continue;
        Uint8 *px = (Uint8 *)c->pixels + y * c->pitch + x * 4;
        if (px[0] > 128) {                      /* a white pixel of a letter becomes a grain */
            Grain *g = &grains[ngrains++];
            g->tx = x; g->ty = y;
            float a = (rand() % 628) / 100.0f, r = 80 + rand() % 300;
            g->x = x + cosf(a) * r; g->y = y + sinf(a) * r - 120;
            g->d = (rand() % 400) / 1000.0f;   /* each grain starts a little later */
        }
    }
    SDL_DestroySurface(c);
    change_at = SDL_GetTicks();
}

static float ease(float t) { return t < 0 ? 0 : t > 1 ? 1 : 1 - (1 - t) * (1 - t) * (1 - t); }

/* ---------- Drawing ---------- */
static void draw_content(float ox, float oy) {
    float y = content.y + oy;
    for (int i = 0; i < nlines; i++) { text(&f_small, lines[i], content.x + ox, y, 0.85f); y += f_small.size * 1.3f; }
    y += 12;
    for (int i = 0; i < nitems; i++) {
        if (focus_right && i == sel_item) {
            float pulse = level >= MID ? 0.10f + 0.06f * sinf(SDL_GetTicks() / 300.0f) : 0.14f;
            SDL_SetRenderDrawColor(ren, 255, 255, 255, (Uint8)(pulse * 255));
            SDL_FRect r = {content.x + ox - 10, y - 4, content.w - 20, f_small.size * 1.3f + 4};
            SDL_RenderFillRect(ren, &r);
        }
        text(&f_small, items[i], content.x + ox, y, 1);
        y += f_small.size * 1.5f;
    }
    if (typing) {
        char shown[160], dots[128] = {0};
        for (size_t i = 0; i < strlen(input) && i < 120; i++) dots[i] = '*';
        snprintf(shown, 160, "Password for %s:  %s_", typing_for, dots);
        text(&f_small, shown, content.x + ox, y + 20, 1);
    }
}

static void draw_all(void) {
    float t = SDL_GetTicks() / 1000.0f;
    float ox = DRIFT[level] * sinf(t * 0.7f), oy = DRIFT[level] * cosf(t * 0.5f);
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255); SDL_RenderClear(ren);
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);

    /* Tabs on top */
    float total = 0, gap = W * 0.04f;
    for (int i = 0; i < 5; i++) total += text_width(&f_tab, TABS[i]) + (i ? gap : 0);
    float x = (W - total) / 2;
    for (int i = 0; i < 5; i++) {
        text(&f_tab, TABS[i], x + ox, H * 0.06f + oy, i == tab ? 1 : 0.35f);
        if (i == tab) { SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
                        SDL_FRect u = {x + ox, H * 0.06f + oy + f_tab.size * 1.1f, text_width(&f_tab, TABS[i]), 2}; SDL_RenderFillRect(ren, &u); }
        x += text_width(&f_tab, TABS[i]) + gap;
    }
    /* Pages on the left */
    float y = H * 0.2f;
    for (int i = 0; i < npage_ids; i++) {
        Page *p = &PAGES[page_ids[i]];
        if (i == sel_page && !focus_right) {
            float pulse = level >= MID ? 0.12f + 0.06f * sinf(t * 3) : 0.15f;
            SDL_SetRenderDrawColor(ren, 255, 255, 255, (Uint8)(pulse * 255));
            SDL_FRect r = {W * 0.05f - 12 + ox, y - 6, W * 0.25f, f_big.size * 1.3f + 4}; SDL_RenderFillRect(ren, &r);
        }
        text(&f_big, p->name, W * 0.05f + ox, y + oy, p->ready ? (i == sel_page ? 1 : 0.7f) : 0.3f);
        y += f_big.size * 1.6f;
    }
    SDL_SetRenderDrawColor(ren, 255, 255, 255, 60);
    SDL_FRect line = {W * 0.33f, H * 0.2f, 1, H * 0.7f}; SDL_RenderFillRect(ren, &line);

    /* The right side, gathering out of sand after a page change */
    float since = (SDL_GetTicks() - change_at) / 1000.0f;
    if (level != ULTRA && since < 1.2f && ngrains) {
        SDL_FPoint *pts = malloc(sizeof(SDL_FPoint) * ngrains);
        for (int i = 0; i < ngrains; i++) {
            float k = ease((since - grains[i].d) / 0.7f);
            pts[i].x = grains[i].x + (grains[i].tx - grains[i].x) * k + ox;
            pts[i].y = grains[i].y + (grains[i].ty - grains[i].y) * k + oy;
        }
        SDL_SetRenderDrawColor(ren, 255, 255, 255, 220);
        SDL_RenderPoints(ren, pts, ngrains); free(pts);
        if (since > 0.8f) {                          /* the real letters fade in under the settling sand */
            SDL_SetRenderDrawColor(ren, 0, 0, 0, 0);
            draw_content(ox, oy);
        }
    } else draw_content(ox, oy);

    text(&f_small, "Q / E  tabs      Up / Down  move      Enter  choose      Esc  back",
         W * 0.05f, H * 0.94f, 0.3f);
}

/* Draws the page once off-screen and turns it into sand (used on every page change). */
static void page_changed(void) {
    if (level == ULTRA) return;
    change_at = 0; ngrains = 0;
    draw_all();
    sand_from_content();
}

/* Auto: draw a heavy test frame a few times and see how long it takes. */
static int measure(void) {
    SDL_FPoint pts[10000];
    for (int i = 0; i < 10000; i++) { pts[i].x = rand() % W; pts[i].y = rand() % H; }
    SDL_SetRenderVSync(ren, 0);                  /* measure the real speed, not the screen's refresh */
    Uint64 start = SDL_GetTicksNS();
    for (int k = 0; k < 10; k++) { SDL_RenderClear(ren); SDL_RenderPoints(ren, pts, 10000); draw_all(); SDL_RenderPresent(ren); }
    double ms = (SDL_GetTicksNS() - start) / 1e7;     /* per frame */
    SDL_SetRenderVSync(ren, 1);
    return ms < 8 ? FULL : ms < 16 ? MID : ms < 40 ? LIGHT : ULTRA;
}

int main(int argc, char **argv) {
    FILE *cf = fopen(CONF, "r");
    if (cf) { if (fscanf(cf, "animations=%d", &chosen) != 1) chosen = AUTO; fclose(cf); }
    if (chosen < 0 || chosen > AUTO) chosen = AUTO;
    if (!SDL_Init(SDL_INIT_VIDEO)) { fprintf(stderr, "panel: can't open the screen: %s\n", SDL_GetError()); return 1; }
    win = SDL_CreateWindow("GOLEM2.0", 0, 0, SDL_WINDOW_FULLSCREEN);
    ren = win ? SDL_CreateRenderer(win, NULL) : NULL;
    if (!ren) { fprintf(stderr, "panel: can't draw: %s\n", SDL_GetError()); return 1; }
    SDL_SetRenderVSync(ren, 1);
    SDL_GetWindowSizeInPixels(win, &W, &H);
    font_load(&f_small, FONT_REG, H / 36.0f);
    font_load(&f_big, FONT_REG, H / 26.0f);
    font_load(&f_tab, FONT_BOLD, H / 22.0f);
    grains = malloc(sizeof(Grain) * GRAINS[FULL]);
    content = (SDL_FRect){W * 0.36f, H * 0.2f, W * 0.6f, H * 0.7f};
    list_pages(); open_page();
    level = chosen == AUTO ? measure() : chosen;
    fprintf(stderr, "panel: drawing with %s, animations: %s\n", SDL_GetRendererName(ren), LEVEL_NAME[level]);

    draw_all(); SDL_RenderPresent(ren);
    for (int running = 1; running;) {
        SDL_Event e;
        int got = level == ULTRA ? SDL_WaitEvent(&e) : SDL_PollEvent(&e);   /* Ultra light: draw only when you press a key */
        while (got) {
            if (e.type == SDL_EVENT_QUIT) running = 0;
            else if (e.type == SDL_EVENT_TEXT_INPUT && typing) {
                if (strlen(input) + strlen(e.text.text) < sizeof input - 1) strcat(input, e.text.text);
            } else if (e.type == SDL_EVENT_KEY_DOWN) {
                SDL_Keycode k = e.key.key;
                if (typing) {
                    if (k == SDLK_RETURN) {
                        typing = 0; SDL_StopTextInput(win);
                        char cmd[400]; snprintf(cmd, sizeof cmd, "wifi '%s' '%s'", typing_for, input);
                        memset(input, 0, sizeof input); run(cmd, 1);
                    } else if (k == SDLK_BACKSPACE && *input) input[strlen(input) - 1] = 0;
                    else if (k == SDLK_ESCAPE) { typing = 0; SDL_StopTextInput(win); memset(input, 0, sizeof input); }
                } else if (k == SDLK_Q || k == SDLK_E) {
                    tab = (tab + (k == SDLK_E ? 1 : 4)) % 5; sel_page = 0; focus_right = 0;
                    list_pages(); open_page(); page_changed();
                } else if (k == SDLK_UP || k == SDLK_DOWN) {
                    int d = k == SDLK_DOWN ? 1 : -1;
                    if (focus_right) { if (nitems) sel_item = (sel_item + d + nitems) % nitems; }
                    else { sel_page = (sel_page + d + npage_ids) % npage_ids; open_page(); page_changed(); }
                } else if (k == SDLK_RETURN || k == SDLK_RIGHT) {
                    if (!focus_right) { if (nitems) { focus_right = 1; sel_item = 0; } }
                    else if (k == SDLK_RETURN) choose();
                } else if (k == SDLK_ESCAPE || k == SDLK_LEFT) {
                    if (focus_right) focus_right = 0; else if (k == SDLK_ESCAPE) running = 0;
                }
            }
            got = SDL_PollEvent(&e);
        }
        draw_all();
        SDL_RenderPresent(ren);
    }
    SDL_Quit();
    return 0;
}
