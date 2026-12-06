/*
 * GOLEM2.0 Control Panel.  Open it with:  doas panel
 *
 *   Q / E      previous / next tab        Up / Down   move
 *   Enter      choose                     Esc         back (or leave the panel)
 *   F          find anything (type a word, Enter jumps to the page)
 *
 * Tabs: SPELL (the system) - WEAVE (connections and devices) - MIMIC (the look) - TRUE NAME (about), from the pages file.
 * "panel start": the Start panel (CONTINUE, GADA, ECHO, FATE, MEMORIES, SLUMBER), same template, its own pages file.
 * Every page is drawn from ONE template: a list of rows (label, value, help) plus choices.
 * The pages themselves live in /usr/local/lib/golem/pages (a shell file); this program only draws
 * them and runs the choice you pick. 📝 based on old Golem: panel/panel.py.
 * Look: black and white (or white and black), Grenze Gotisch Black letters (Hindi: Golem Jaini Heavy), silver, lit near the cursor, breathing, sand between pages, drift, a light on
 * your choice. Settings are in /etc/golem/settings.conf and apply at once.
 * Red alert: when /run/golem/alert appears (golem-watch), it covers the panel until Space is pressed 3 times.
 */
#include <SDL3/SDL.h>
#include <math.h>
#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <sys/mman.h>
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#include "stb_image.h"                 /* look packs' pictures (grayscale PNG) */
#include "../speed/speed.h"             /* the stopwatch: open, page and key times (/run/golem/speed.log) */

#define FONT_LATIN "/usr/local/share/golem/GrenzeGotisch-Black.ttf"     /* GOLEM's letters (the Council, 3 Dec) */
#define FONT_DEVA "/usr/local/share/golem/GolemJaini-Heavy.ttf"       /* Hindi / Sanskrit */

/* ---------- Animation levels ---------- */
enum { ULTRA, LIGHT, MID, FULL, AUTO };
static const char *LEVEL_NAME[] = {"ultra-light", "light", "mid", "full", "auto"};
static int GRAINS[] = {0, 1200, 4000, 10000};      /* sand grains per page change */  /* fixed: the starting sand grains; the sand_grains_light, _mid and _full settings replace them when the panel opens */
static const float DRIFT[] = {0, 1.0f, 2.0f, 3.0f};       /* how far things float, in pixels */  /* fixed: how far things drift at each animation level, in pixels (the animations setting chooses the level) */
static int chosen = AUTO, level = MID;

/* ---------- Screen and letters ---------- */
static SDL_Window *win;
static Uint8 ink = 255, paper = 0;        /* white-on-black, or black-on-white (the Face) */  /* fixed: the brightest grey (a pixel's full value) */
static SDL_Renderer *ren;
static SDL_Texture *scenery;                /* a look pack's start screen (Start panel only) */
static int W, H;

#include "letters.h"
typedef struct { float size; } Font;          /* the letters themselves live in letters.h */
static Font f_small, f_big, f_tab;
static float light_x, light_y, light_reach = 0.35f;               /* where the cursor light should go (set while drawing) */  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
static void font_load(Font *f, const char *path, float size) { (void)path; f->size = size; }
static float text_width(Font *f, const char *s) { return L_width(s, f->size); }
/* Draws text with its top-left at (x, y). */
static FILE *dump;                           /* touch /tmp/panel-dump-now: one frame's texts go to /tmp/panel-drawn.txt (tests) */
static void text(Font *f, const char *s, float x, float y, float alpha) {
    if (dump) fprintf(dump, "%4.0f,%4.0f %4.0fx%-3.0f %.2f %s\n", x, y, L_width(s, f->size), f->size, alpha, s);   /* where, how big, how bright, what */
    L_draw(s, x, y, f->size, alpha);
}

/* ---------- Settings ---------- */
#define SETTINGS "/etc/golem/settings.conf"
static const char *PAGES_SH = "/usr/local/lib/golem/pages";      /* "panel start": the Start panel's pages */
static char face[32] = "white-on-black", textsize[16] = "normal", night[16] = "off", bw[8] = "off", red_alert[20] = "dark-red";
static void setting(const char *key, char *out, size_t n) {
    FILE *f = fopen(SETTINGS, "r"); char line[160]; size_t k = strlen(key);
    while (f && fgets(line, sizeof line, f))
        if (!strncmp(line, key, k) && line[k] == '=') { line[strcspn(line, "\n")] = 0; snprintf(out, n, "%s", line + k + 1); }
    if (f) fclose(f);
}

/* ---------- Tabs and pages (read from the pages file) ---------- */
static char TABS[8][24];                    /* the tabs, in the order the pages file names them */
static int NTABS;
#define MAXP 48
typedef struct { int tab; char name[48], id[24], words[96]; } Page;
static Page PAGES[MAXP];
static int NPAGES;

/* One row of a page: KIND|label|value|action|help */
enum { K_ROW, K_ASK, K_SECRET, K_SURE, K_TEXT, K_PIC };
typedef struct { int kind; char label[96], value[64], action[128], help[200]; } Row;
#define MAXR 120
static Row rows[MAXR];
static int nrows, sel_item, top_item;
#define MAXL 12
static char lines[MAXL][160];               /* what the last choice said */
static int nlines;
static int tab, sel_page, focus_right;      /* focus_right: moving inside the page instead of the page list */
static char input[128];                     /* typing (a password, a name, a time) */
static int typing, sure_armed = -1, finding;
static int found[MAXP], nfound;
static char alert_msg[200]; static int alert_left;
/* The pointer (touchpad, mouse), as in the old Golem: the cursor is a lamp in the sand; it moves the light, hovering
 * chooses, a click (or a tap) does it, two fingers or the wheel scroll. golem-input (admin) shares only the pointer's
 * movement, scrolling and clicks in /run/golem/pointer (task 3 on the Dell, 5 Dec: the panel can't read the touchpad). */
typedef struct { volatile unsigned seq; int rx, ry, ax, ay, wheel; unsigned clicks; } GPointer;
static const GPointer *ptr; static GPointer ptr_last;
static float mx = -1, my = -1, pointer_speed = 5; static Uint64 mouse_t, busy_t; static int start_idle = 60;  /* fixed: pointer_speed and start_idle_seconds start values (settings) */
static SDL_FRect hit_tab[8], hit_page[MAXP], hit_row[MAXR];
static SDL_Texture *lamp;
static Uint64 key_at, page_at;             /* when the key being answered was pressed (the stopwatch) */

static void say(const char *s) { if (nlines < MAXL) snprintf(lines[nlines++], 160, "%s", s); }  /* fixed: a buffer or list size (memory, not a choice) */

/* Runs the pages file with these words (no shell in between, so names with quotes are safe),
   and calls back for every line it prints. Typed text goes in PANEL_INPUT. */
static void pages_run(const char *a, const char *b, const char *c, void (*each)(char *)) {
    int fd[2]; if (pipe(fd)) return;
    pid_t pid = fork();
    if (pid == 0) {
        dup2(fd[1], 1); dup2(fd[1], 2); close(fd[0]); close(fd[1]);
        setenv("PANEL_INPUT", input, 1);
        execl(PAGES_SH, "pages", a, b, c, (char *)NULL); _exit(127);  /* fixed: a fixed count of fields or arguments (the format's, not a choice) */
    }
    close(fd[1]);
    FILE *p = fdopen(fd[0], "r"); char buf[512];
    while (p && fgets(buf, sizeof buf, p)) { buf[strcspn(buf, "\n")] = 0; each(buf); }
    if (p) fclose(p);
    waitpid(pid, NULL, 0);
}
static void add_page(char *l) {
    if (NPAGES >= MAXP) return;
    Page *p = &PAGES[NPAGES]; char *f[4] = {0}; int n = 0;
    for (char *t = strtok(l, "|"); t && n < 4; t = strtok(NULL, "|")) f[n++] = t;  /* fixed: a list or buffer size (memory, not a choice) */
    if (n < 3) return;  /* fixed: a list or buffer size (memory, not a choice) */
    p->tab = -1; for (int i = 0; i < NTABS; i++) if (!strcmp(f[0], TABS[i])) p->tab = i;
    if (p->tab < 0 && NTABS < 8) { snprintf(TABS[NTABS], 24, "%s", f[0]); p->tab = NTABS++; }  /* fixed: a buffer or list size (memory, not a choice) */
    if (p->tab < 0) return;
    snprintf(p->name, 48, "%s", f[1]); snprintf(p->id, 24, "%s", f[2]); snprintf(p->words, 96, "%s", n > 3 ? f[3] : "");  /* fixed: a buffer or list size (memory, not a choice) */
    NPAGES++;
}
static void add_row(char *l) {
    if (nrows >= MAXR) return;
    char *f[5] = {0}; char *s = l;
    for (int n = 0; n < 5 && s; n++) {               /* the help (last field) may hold "|" itself */  /* fixed: a list or buffer size (memory, not a choice) */
        f[n] = s; char *bar = n < 4 ? strchr(s, '|') : NULL;  /* fixed: a list or buffer size (memory, not a choice) */
        if (bar) { *bar = 0; s = bar + 1; } else s = NULL;
    }
    Row *r = &rows[nrows]; memset(r, 0, sizeof *r);
    r->kind = !strcmp(f[0], "ask") ? K_ASK : !strcmp(f[0], "secret") ? K_SECRET : !strcmp(f[0], "sure") ? K_SURE
            : !strcmp(f[0], "text") ? K_TEXT : !strcmp(f[0], "pic") ? K_PIC : K_ROW;
    snprintf(r->label, 96, "%s", f[1] ? f[1] : ""); snprintf(r->value, 64, "%s", f[2] ? f[2] : "");  /* fixed: a buffer or list size (memory, not a choice) */
    snprintf(r->action, 128, "%s", f[3] ? f[3] : ""); snprintf(r->help, 200, "%s", f[4] ? f[4] : "");  /* fixed: a buffer or list size (memory, not a choice) */
    if (r->kind == K_PIC) { snprintf(r->help, 200, "%s", f[1] ? f[1] : ""); r->label[0] = 0; }    /* pic|PATH: a picture beside the rows */  /* fixed: a buffer or list size (memory, not a choice) */
    nrows++;
}
static int start_mode;
static int look_changed, exit_with = -1;      /* "EXIT n": the panel closes with code n (the Start panel) */
static void add_line(char *l) {
    if (!strcmp(l, "LOOK")) look_changed = 1; else if (!strncmp(l, "EXIT ", 5)) exit_with = atoi(l + 5); else say(l);  /* fixed: the length of the word it compares or skips */
}

static int page_ids[MAXP], npage_ids;
static void list_pages(void) {
    npage_ids = 0;
    for (int i = 0; i < NPAGES; i++) if (PAGES[i].tab == tab) page_ids[npage_ids++] = i;
}
static int selectable(int i) { return i >= 0 && i < nrows && rows[i].kind != K_TEXT && rows[i].kind != K_PIC; }
static void first_selectable(void) { sel_item = 0; while (sel_item < nrows && !selectable(sel_item)) sel_item++; if (sel_item >= nrows) sel_item = 0; }

/* Fills the right side for the page you're on. */
static void open_page(void) {
    nrows = 0; typing = 0; sure_armed = -1; top_item = 0;
    if (npage_ids) pages_run(PAGES[page_ids[sel_page]].id, "show", "", add_row);
    first_selectable();
}
static void load_look(void);
static void draw_all(void);
/* Info (key I, everywhere): two layers, Simple and Deep, from /usr/local/share/golem/info/ID.txt
 * ("simple:" lines, then "deep:" lines). Tab switches the layer; Up/Down scroll; I or Esc closes. */
static int info_on, info_deep, info_top, info_marked; static char *info_text;
static char *info_load(const char *id) {
    char p[256]; snprintf(p, sizeof p, "/usr/local/share/golem/info/%s.txt", id);
    FILE *f = fopen(p, "r"); if (!f) return NULL; fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *t = malloc(n + 1); n = fread(t, 1, n, f); t[n] = 0; fclose(f); return t;
}
static void info_open(void) {
    free(info_text); info_text = npage_ids ? info_load(PAGES[page_ids[sel_page]].id) : NULL;
    if (!info_text) { char t[64]; snprintf(t, sizeof t, "tab-%s", TABS[tab]); for (char *c = t; *c; c++) *c = tolower((unsigned char)*c) == ' ' ? '-' : tolower((unsigned char)*c); info_text = info_load(t); }
    if (!info_text) info_text = strdup("simple:\nNo Info for this yet.\ndeep:\nNo Info for this yet.\n");
    info_on = 1; info_deep = 0; info_top = 0; info_marked = 0;
}
static void draw_info(void) {
    if (!info_on || !info_text) return;
    SDL_SetRenderDrawColor(ren, paper, paper, paper, 245); SDL_FRect all = {0, 0, W, H}; SDL_RenderFillRect(ren, &all);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    const char *part = strstr(info_text, info_deep ? "deep:" : "simple:"); if (!part) part = info_text; else part = strchr(part, '\n') ? strchr(part, '\n') + 1 : part;
    const char *end = info_deep ? NULL : strstr(part, "deep:");
    text(&f_big, info_deep ? "Info: deep  (Tab: simple)" : "Info: simple  (Tab: deep)", W * 0.08f, H * 0.06f, 1);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    float y = H * 0.14f, lh = f_small.size * 1.35f; int line = 0, maxc = (int)(W * 0.84f / (f_small.size * 0.42f));  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    for (const char *c = part; *c && (!end || c < end) && y < H * 0.9f; ) {  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        int n = strcspn(c, "\n"); if (end && c + n > end) n = end - c;
        const char *s = c; int left = n;
        do { int k = left > maxc ? maxc : left; if (k < left) { int b = k; while (b > 0 && s[b] != ' ') b--; if (b > maxc / 2) k = b; }
             if (line++ >= info_top) { char tline[600]; snprintf(tline, sizeof tline, "%.*s", k, s); text(&f_small, tline, W * 0.08f, y, tline[0] == '#' ? 1 : 0.85f); y += lh; }  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
             s += k; left -= k; while (left > 0 && *s == ' ') { s++; left--; } } while (left > 0);
        c += n; if (*c == '\n') c++;
    }
    text(&f_small, info_marked ? "Marked \"this confused me\": it's on the list to fix (guide confused)." : "Up / Down  scroll      Tab  simple or deep      C  this confused me      I or Esc  close", W * 0.08f, H * 0.94f, 0.4f);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
}

/* Runs the choice on the selected row, shows what it said, and refreshes the page. */
static void act(void) {
    Row *r = &rows[sel_item]; char action[128]; snprintf(action, 128, "%s", r->action);  /* fixed: a buffer or list size (memory, not a choice) */
    nlines = 0; say("Working..."); draw_all(); SDL_RenderPresent(ren);
    nlines = 0; look_changed = 0;
    pages_run(PAGES[page_ids[sel_page]].id, "do", action, add_line);
    memset(input, 0, sizeof input);
    int keep = sel_item; open_page(); if (selectable(keep)) sel_item = keep;
    if (look_changed) load_look();
}
static void choose(void) {
    if (!selectable(sel_item)) return;
    Row *r = &rows[sel_item];
    if (r->kind == K_ASK || r->kind == K_SECRET) { typing = 1; input[0] = 0; SDL_StartTextInput(win); return; }
    if (r->kind == K_SURE && sure_armed != sel_item) { sure_armed = sel_item; nlines = 0; say("Press Enter again to be sure (Esc: no)."); return; }
    sure_armed = -1; act();
}
/* F: find pages by name, by words and by the rows they show. */
static void find(void) {
    nfound = 0; if (!*input) return;
    char q[128]; for (int i = 0; input[i] && i < 127; i++) { q[i] = tolower((unsigned char)input[i]); q[i + 1] = 0; }  /* fixed: a list or buffer size (memory, not a choice) */
    /* First the pages whose name or search words match, then the ones whose Info mentions it (a word in many Infos
     * mustn't push the page itself off the list). */
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0; i < NPAGES && nfound < 12; i++) {  /* fixed: a list or buffer size (memory, not a choice) */
            int dup = 0; for (int j = 0; j < nfound; j++) if (found[j] == i) dup = 1;
            if (dup) continue;
            char hay[8192]; char *inf = pass ? info_load(PAGES[i].id) : NULL;
            snprintf(hay, sizeof hay, "%s %s %s %s", PAGES[i].name, PAGES[i].words, TABS[PAGES[i].tab], inf ? inf : ""); free(inf);
            for (char *c = hay; *c; c++) *c = tolower((unsigned char)*c);
            if (strstr(hay, q)) found[nfound++] = i;
        }
}
static void jump(int page) {
    tab = PAGES[page].tab; list_pages();
    for (int i = 0; i < npage_ids; i++) if (page_ids[i] == page) sel_page = i;
    focus_right = 0; nlines = 0; open_page();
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
    for (int tries = 0; tries < GRAINS[level] * 20 && ngrains < GRAINS[level]; tries++) {  /* fixed: a safety stop for placing grains (20 tries per grain) */
        int x = content.x + rand() % (int)content.w, y = content.y + rand() % (int)content.h;
        if (x >= c->w || y >= c->h) continue;
        Uint8 *px = (Uint8 *)c->pixels + y * c->pitch + x * 4;  /* fixed: 4 bytes per pixel (red, green, blue, see-through) */
        if (abs(px[0] - paper) > 90) {          /* a pixel of a letter becomes a grain */  /* fixed: how different from the paper a pixel must be to count as part of a letter */
            Grain *g = &grains[ngrains++];
            g->tx = x; g->ty = y;
            float a = (rand() % 628) / 100.0f, r = 80 + rand() % 300;  /* fixed: where the sand flies: a full circle (628 hundredths), 80 to 380 pixels away */
            g->x = x + cosf(a) * r; g->y = y + sinf(a) * r - 120;  /* fixed: the sand rises a little (120 pixels) as it flies */
            g->d = (rand() % 400) / 1000.0f;   /* each grain starts a little later */  /* fixed: thousandths and millionths of a second (a unit, not a choice) */
        }
    }
    SDL_DestroySurface(c);
    change_at = SDL_GetTicks();
}

static float ease(float t) { return t < 0 ? 0 : t > 1 ? 1 : 1 - (1 - t) * (1 - t) * (1 - t); }

/* ---------- Drawing ---------- */
static void fill(float x, float y, float w, float h, float a) {
    SDL_SetRenderDrawColor(ren, ink, ink, ink, (Uint8)(a * 255)); SDL_FRect r = {x, y, w, h}; SDL_RenderFillRect(ren, &r);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
}
static void draw_content(float ox, float oy) {
    float y = content.y + oy, lh = f_small.size * 1.45f, vx = content.x + content.w * 0.62f;  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    int fit = (int)((content.h * 0.72f) / lh);  /* fixed: the rows use 72% of the page's height (the rest is title and help) */
    if (sel_item < top_item) top_item = sel_item;
    if (sel_item >= top_item + fit) top_item = sel_item - fit + 1;
    for (int i = 0; i < nrows; i++) if (rows[i].kind == K_PIC) {          /* an Echo's picture (black and white) */
        static SDL_Texture *pic; static char pic_path[200]; static int pw, ph;
        if (strcmp(pic_path, rows[i].help)) { if (pic) SDL_DestroyTexture(pic); pic = NULL; snprintf(pic_path, sizeof pic_path, "%s", rows[i].help);
            int c; unsigned char *px = stbi_load(pic_path, &pw, &ph, &c, 4);  /* fixed: 4 bytes per pixel (red, green, blue, see-through) */
            if (px) { pic = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, pw, ph); SDL_UpdateTexture(pic, NULL, px, pw * 4); SDL_SetTextureBlendMode(pic, SDL_BLENDMODE_BLEND); stbi_image_free(px); } }  /* fixed: 4 bytes per pixel (red, green, blue, see-through) */
        if (pic) { SDL_FRect d = {content.x + content.w - pw - 20 + ox, content.y + oy, pw, ph}; SDL_RenderTexture(ren, pic, NULL, &d); }  /* fixed: the scenery picture sits 20 pixels from the edge */
    }
    for (int i = top_item; i < nrows && i < top_item + fit; i++) {
        Row *r = &rows[i]; if (r->kind == K_PIC) continue;
        if (i < MAXR) hit_row[i] = (SDL_FRect){content.x + ox - 10, y - 4, content.w - 20, lh};  /* fixed: where and how bright it's drawn: the layout of the black-and-white look */
        if (focus_right && i == sel_item) { light_x = content.x + 60; light_y = y;  /* fixed: where and how bright it's drawn: the layout of the black-and-white look */
            static float hy = -1; hy = (hy < 0 || level == ULTRA) ? y : hy + (y - hy) * 0.35f;  /* fixed: the highlight slides to the chosen row (a third of the way each frame) */  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
            float pulse = level >= MID ? 0.10f + 0.06f * sinf(SDL_GetTicks() / 300.0f) : 0.14f;  /* fixed: the chosen row's soft pulse (the look) */
            fill(content.x + ox - 10, hy - 4, content.w - 20, lh, pulse);  /* fixed: the chosen row's highlight, a little wider than the text */
        }
        text(&f_small, r->label, content.x + ox, y, r->kind == K_TEXT ? 0.7f : 1);  /* fixed: text rows are a little dimmer than rows you can choose */
        if (*r->value) text(&f_small, r->value, vx + ox, y, 0.8f);  /* fixed: values are a little dimmer than their names */
        y += lh;
    }
    y += 10;  /* fixed: a small gap before the help line */
    if (typing) {
        char shown[200], dots[128] = {0};
        for (size_t i = 0; i < strlen(input) && i < 120; i++) dots[i] = '*';  /* fixed: a list or buffer size (memory, not a choice) */
        snprintf(shown, 200, "%s:  %s_", rows[sel_item].label, rows[sel_item].kind == K_SECRET ? dots : input);  /* fixed: a buffer or list size (memory, not a choice) */
        text(&f_small, shown, content.x + ox, y, 1); y += lh;
    }
    for (int i = 0; i < nlines; i++) { text(&f_small, lines[i], content.x + ox, y, 0.85f); y += f_small.size * 1.3f; }  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    if (focus_right && selectable(sel_item) && *rows[sel_item].help)          /* what the chosen row does */
        text(&f_small, rows[sel_item].help, content.x + ox, content.y + content.h - f_small.size * 1.5f + oy, 0.55f);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    else if (!focus_right && nrows && rows[0].kind == K_TEXT && *rows[0].help)
        text(&f_small, rows[0].help, content.x + ox, content.y + content.h - f_small.size * 1.5f + oy, 0.55f);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
}

static void draw_all(void) {
    float t = SDL_GetTicks() / 1000.0f;  /* fixed: thousandths and millionths of a second (a unit, not a choice) */
    float ox = DRIFT[level] * sinf(t * 0.7f), oy = DRIFT[level] * cosf(t * 0.5f);  /* fixed: the gentle drift's speed (the look) */
    L_fx.level = level; L_fx.t = t; L_fx.negative = paper > 128; L_fx.sw = W;  /* fixed: where and how bright it's drawn: the layout of the black-and-white look */
    int pointing = mouse_t && SDL_GetTicks() - mouse_t < 3000;   /* fixed: 3 s after the pointer stops, the light goes back to the chosen row (old Golem) */
    L_light_to(pointing ? mx : light_x, pointing ? my : light_y, W * light_reach);
    float want_gone = (start_mode && start_idle > 0 && level != ULTRA && SDL_GetTicks() - busy_t > start_idle * 1000ULL) ? 1 : 0;  /* fixed: seconds to thousandths (a unit) */
    L_fx.gone += (want_gone - L_fx.gone) * (want_gone > L_fx.gone ? 0.01f : 0.15f);  /* fixed: idle: the letters blow away slowly and come back quickly (the look) */
    if (L_fx.gone < 0.001f) L_fx.gone = 0;  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    SDL_SetRenderDrawColor(ren, paper, paper, paper, 255); SDL_RenderClear(ren);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);

    /* Tabs on top */
    float total = 0, gap = W * 0.05f;  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    for (int i = 0; i < NTABS; i++) total += text_width(&f_tab, TABS[i]) + (i ? gap : 0);
    float x = (W - total) / 2;
    for (int i = 0; i < NTABS; i++) {
        hit_tab[i] = (SDL_FRect){x + ox - 10, H * 0.06f + oy - 6, text_width(&f_tab, TABS[i]) + 20, f_tab.size * 1.4f};  /* fixed: a tab can be clicked a little around its word */
        text(&f_tab, TABS[i], x + ox, H * 0.06f + oy, i == tab ? 1 : 0.35f);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        if (i == tab) fill(x + ox, H * 0.06f + oy + f_tab.size * 1.1f, text_width(&f_tab, TABS[i]), 2, 1);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        x += text_width(&f_tab, TABS[i]) + gap;
    }
    /* Pages on the left */
    float y = H * 0.2f; static int top_page;                       /* the list scrolls when it's longer than the room */  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    int fitp = (int)((H * 0.9f - f_small.size * 2.5f - y) / (f_big.size * 1.45f)); if (fitp < 1) fitp = 1;  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    if (sel_page < top_page) top_page = sel_page;
    if (sel_page >= top_page + fitp) top_page = sel_page - fitp + 1;
    if (top_page > 0) text(&f_small, "^", W * 0.05f - 24 + ox, y + oy, 0.5f);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    for (int i = top_page; i < npage_ids && i < top_page + fitp; i++) {
        if (i == sel_page && !focus_right) { light_x = W * 0.05f + 40; light_y = y; }  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        hit_page[i] = (SDL_FRect){W * 0.05f - 12 + ox, y - 6, W * 0.25f, f_big.size * 1.3f + 4};  /* fixed: where and how bright it's drawn: the layout of the black-and-white look */
        static float py = -1; if (i == sel_page) py = (py < 0 || level == ULTRA) ? y : py + (y - py) * 0.35f;  /* fixed: the highlight slides to the chosen page (a third of the way each frame) */
        if (i == sel_page && !focus_right) fill(W * 0.05f - 12 + ox, py - 6, W * 0.25f, f_big.size * 1.3f + 4, level >= MID ? 0.12f + 0.06f * sinf(t * 3) : 0.15f);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        text(&f_big, PAGES[page_ids[i]].name, W * 0.05f + ox, y + oy, i == sel_page ? 1 : 0.7f);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        y += f_big.size * 1.45f;  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    }
    if (top_page + fitp < npage_ids) text(&f_small, "v", W * 0.05f - 24 + ox, y - f_big.size * 1.2f + oy, 0.5f);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    fill(W * 0.33f, H * 0.2f, 1, H * 0.7f, 0.25f);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */

    if (scenery) {                                   /* the look pack's start screen, faint, behind the right side */
        SDL_SetTextureAlphaModFloat(scenery, 0.3f);  /* fixed: the scenery stays faint behind the text */
        SDL_FRect r = {content.x, content.y, content.w, content.h}; SDL_RenderTexture(ren, scenery, NULL, &r);
    }
    /* The right side, gathering out of sand after a page change */
    float since = (SDL_GetTicks() - change_at) / 1000.0f;  /* fixed: thousandths and millionths of a second (a unit, not a choice) */
    if (level != ULTRA && since < 1.2f && ngrains) {  /* fixed: the sand settles in 1.2 seconds */
        SDL_FPoint *pts = malloc(sizeof(SDL_FPoint) * ngrains);
        for (int i = 0; i < ngrains; i++) {
            float k = ease((since - grains[i].d) / 0.7f);  /* fixed: each grain flies for 0.7 seconds */
            pts[i].x = grains[i].x + (grains[i].tx - grains[i].x) * k + ox;
            pts[i].y = grains[i].y + (grains[i].ty - grains[i].y) * k + oy;
        }
        SDL_SetRenderDrawColor(ren, ink, ink, ink, 220);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        SDL_RenderPoints(ren, pts, ngrains); free(pts);
        if (since > 0.8f) draw_content(ox, oy);      /* the real letters fade in under the settling sand */  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    } else draw_content(ox, oy);

    if (finding) {                                   /* F: find anything */
        fill(0, 0, W, H, 0); SDL_SetRenderDrawColor(ren, paper, paper, paper, 235); SDL_FRect all = {0, 0, W, H}; SDL_RenderFillRect(ren, &all);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        char q[200]; snprintf(q, 200, "Find:  %s_", input); text(&f_big, q, W * 0.2f, H * 0.2f, 1);  /* fixed: a buffer or list size (memory, not a choice) */
        float fy = H * 0.3f;  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        for (int i = 0; i < nfound; i++) {
            char s2[120]; snprintf(s2, 120, "%s  >  %s", TABS[PAGES[found[i]].tab], PAGES[found[i]].name);  /* fixed: a buffer or list size (memory, not a choice) */
            if (i == sel_item) fill(W * 0.2f - 12, fy - 6, W * 0.6f, f_big.size * 1.3f + 4, 0.15f);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
            text(&f_big, s2, W * 0.2f, fy, 1); fy += f_big.size * 1.45f;  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        }
        if (*input && !nfound) text(&f_small, "Nothing found.", W * 0.2f, fy, 0.6f);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    }
    text(&f_small, finding ? "Type a word      Up / Down  move      Enter  go there      Esc  back"
                           : start_mode ? "Q / E  tabs      Up / Down  move      Enter  choose      Esc  back      touchpad: point and tap"
                           : "Q / E  tabs      Up / Down  move      Enter  choose      Esc  back      F  find      I  Info      R  starting value",
         W * 0.05f, H * 0.94f, 0.55f);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */

    if (lamp && L_fx.gone < 0.5f && !info_on) {               /* the light itself: the cursor of the realm (old Golem) */  /* fixed: where and how bright it's drawn: the layout of the black-and-white look */
        float s = H * 0.16f, beat = level >= MID ? 1 + 0.08f * sinf(t * 2.2f) : 1;  /* fixed: the lamp's size and its slow beat (the look; from the old Golem) */
        SDL_FRect d = {L_fx.lx - s * beat / 2, L_fx.ly - s * beat / 2 + f_small.size * 0.5f, s * beat, s * beat};  /* fixed: the lamp sits on the letters' middle */
        SDL_SetTextureAlphaModFloat(lamp, paper > 128 ? 0.25f : 0.35f); SDL_RenderTexture(ren, lamp, NULL, &d);  /* fixed: how strong the lamp's glow is (the look) */
    }
    draw_info();
    /* Night light: a warm (or, with the black-and-white filter, grey) veil over everything */
    if (strcmp(night, "off")) {
        Uint8 a = !strcmp(night, "strong") ? 70 : 35;  /* fixed: how strong the night light's veil is (soft or strong: the nightlight setting) */
        if (!strcmp(bw, "on")) SDL_SetRenderDrawColor(ren, 0, 0, 0, a); else SDL_SetRenderDrawColor(ren, 255, 120, 20, a);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        SDL_FRect all = {0, 0, W, H}; SDL_RenderFillRect(ren, &all);
    }
    /* Red alert: covers everything until Space is pressed 3 times */
    if (alert_left > 0) {
        /* Dark red, the one colour in GOLEM2.0 (it's an alert; the Council, 4 Dec); the red_alert setting can make it black and white */
        if (!strcmp(red_alert, "black-and-white")) SDL_SetRenderDrawColor(ren, 40, 40, 40, 250); else SDL_SetRenderDrawColor(ren, 70, 4, 8, 250);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        SDL_FRect all = {0, 0, W, H}; SDL_RenderFillRect(ren, &all);
        Uint8 keep = ink; ink = 255;  /* fixed: the brightest grey (a pixel's full value) */
        text(&f_tab, "RED ALERT", (W - text_width(&f_tab, "RED ALERT")) / 2, H * 0.3f, 1);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        text(&f_big, alert_msg, (W - text_width(&f_big, alert_msg)) / 2, H * 0.45f, 1);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        char n[64]; snprintf(n, 64, "press SPACE  x%d", alert_left);  /* fixed: a buffer or list size (memory, not a choice) */
        text(&f_small, n, (W - text_width(&f_small, n)) / 2, H * 0.6f, 0.8f);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        ink = keep;
    }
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
    for (int i = 0; i < 10000; i++) { pts[i].x = rand() % W; pts[i].y = rand() % H; }  /* fixed: the test pattern Auto draws to measure the screen's speed (10,000 dots) */
    SDL_SetRenderVSync(ren, 0);                  /* measure the real speed, not the screen's refresh */
    Uint64 start = SDL_GetTicksNS();
    for (int k = 0; k < 10; k++) { SDL_RenderClear(ren); SDL_RenderPoints(ren, pts, 10000); draw_all(); SDL_RenderPresent(ren); }  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    double ms = (SDL_GetTicksNS() - start) / 1e7;     /* per frame */
    SDL_SetRenderVSync(ren, 1); SDL_HideCursor();      /* (no arrow: the lamp is the cursor) */
    return ms < 8 ? FULL : ms < 16 ? MID : ms < 40 ? LIGHT : ULTRA;  /* fixed: Auto's levels: a frame under 8 ms is Full, 16 Mid, 40 Light, slower Ultra light */
}

/* Reads the look from the settings and applies it at once: Face, text size, night light, filter, animations. */
static int measured = -1;
/* Look pack: the Start panel shows its start-screen picture behind its right side (loaded only while
   the Start panel is open). The pack's look.txt says which file: "start-screen: picture.png". */
static void load_scenery(void) {
    char pack[64] = "none", path[400], line[300];
    setting("look_pack", pack, sizeof pack);
    if (!strcmp(pack, "none") || strchr(pack, '/')) return;
    snprintf(path, sizeof path, "/home/.looks/%s/look.txt", pack);
    FILE *f = fopen(path, "r"); if (!f) return;
    char file[200] = "";
    while (fgets(line, sizeof line, f))
        if (!strncmp(line, "start-screen:", 13)) sscanf(line + 13, "%199s", file);  /* fixed: the length of the word it compares or skips */
    fclose(f);
    if (!*file || strstr(file, "..")) return;
    snprintf(path, sizeof path, "/home/.looks/%s/%s", pack, file);
    int w, h, n; unsigned char *g = stbi_load(path, &w, &h, &n, 1);          /* grayscale */
    if (!g) return;
    unsigned char *rgba = malloc((size_t)w * h * 4);  /* fixed: a buffer or list size (memory, not a choice) */
    for (int i = 0; i < w * h; i++) { rgba[4*i] = rgba[4*i+1] = rgba[4*i+2] = g[i]; rgba[4*i+3] = 255; }  /* fixed: the brightest grey (a pixel's full value) */
    SDL_Surface *sf = SDL_CreateSurfaceFrom(w, h, SDL_PIXELFORMAT_RGBA32, rgba, w * 4);  /* fixed: 4 bytes per pixel (red, green, blue, see-through) */
    if (sf) { scenery = SDL_CreateTextureFromSurface(ren, sf); SDL_DestroySurface(sf); }
    free(rgba); stbi_image_free(g);
}
/* Up or Down: the next row (inside a page) or the next page; both wrap around at the ends. */
static void updown(int d) {
    sure_armed = -1;
    if (focus_right) {
        int i = sel_item;
        for (int n = 0; n < nrows; n++) { i = (i + d + nrows) % nrows; if (selectable(i)) break; }
        if (selectable(i)) sel_item = i;
    } else if (npage_ids) { sel_page = (sel_page + d + npage_ids) % npage_ids; nlines = 0; open_page(); page_changed(); }
}
/* The ring: Enter or a click sends a ring of light out from the lamp (old Golem). */
static void ring(void) { L_fx.ring_t = SDL_GetTicks() / 1000.0f; L_fx.rx = L_fx.lx; L_fx.ry = L_fx.ly; }  /* fixed: thousandths of a second (a unit) */
static int inside(SDL_FRect r, float x, float y) { return r.w > 0 && x >= r.x && x <= r.x + r.w && y >= r.y && y <= r.y + r.h; }
/* The pointer: read what golem-input shared, move the lamp, hover, click, scroll. */
static void pointer_poll(void) {
    if (!ptr) { int f = open("/run/golem/pointer", O_RDONLY); if (f < 0) return;
                void *m = mmap(NULL, sizeof(GPointer), PROT_READ, MAP_SHARED, f, 0); close(f); if (m == MAP_FAILED) return;
                ptr = m; do ptr_last = *ptr; while (ptr_last.seq & 1); return; }
    GPointer now; unsigned s;
    do { s = ptr->seq; now = *ptr; } while ((s & 1) || s != ptr->seq);
    int drx = now.rx - ptr_last.rx, dry = now.ry - ptr_last.ry, dax = now.ax - ptr_last.ax, day = now.ay - ptr_last.ay;
    int wheel = now.wheel - ptr_last.wheel, clicks = (int)(now.clicks - ptr_last.clicks); ptr_last = now;
    if (!drx && !dry && !dax && !day && !wheel && !clicks) return;
    busy_t = SDL_GetTicks();
    if (access("/run/golem/locked", F_OK) == 0 || alert_left > 0 || info_on || typing || finding) return;   /* (a red alert wants Space; typing wants keys) */
    if (mx < 0) { mx = L_fx.lx; my = L_fx.ly; }
    float k = pointer_speed / 5.0f;                    /* fixed: 5 is the pointer_speed setting's middle (its start) */
    mx += (drx + dax * W / 10000.0f * 1.6f) * k; my += (dry + day * W / 10000.0f * 1.6f) * k;  /* fixed: a touchpad's width moves the lamp 1.6 screens' width at the middle speed */
    mx = mx < 0 ? 0 : mx > W ? W : mx; my = my < 0 ? 0 : my > H ? H : my;
    if (drx || dry || dax || day) {
        mouse_t = SDL_GetTicks();
        for (int i = 0; i < nrows && i < MAXR; i++) if (inside(hit_row[i], mx, my) && selectable(i) && (i != sel_item || !focus_right)) { sel_item = i; focus_right = 1; sure_armed = -1; }
        for (int i = 0; i < npage_ids && i < MAXP; i++) if (inside(hit_page[i], mx, my) && (i != sel_page || focus_right)) {
            focus_right = 0; if (i != sel_page) { sel_page = i; nlines = 0; open_page(); page_changed(); } }
    }
    for (; wheel > 0; wheel--) updown(-1);
    for (; wheel < 0; wheel++) updown(1);
    while (clicks-- > 0) {
        for (int i = 0; i < NTABS; i++) if (inside(hit_tab[i], mx, my) && i != tab) {
            tab = i; sel_page = 0; focus_right = 0; nlines = 0; list_pages(); open_page(); page_changed(); ring(); return; }
        for (int i = 0; i < nrows && i < MAXR; i++) if (inside(hit_row[i], mx, my) && selectable(i)) { sel_item = i; focus_right = 1; ring(); choose(); return; }
        for (int i = 0; i < npage_ids && i < MAXP; i++) if (inside(hit_page[i], mx, my)) { focus_right = 0; ring(); if (selectable(sel_item)) focus_right = 1; return; }
        ring();
    }
}
/* The lamp: a soft round glow, made once (white; the face decides how it shows). */
static void make_lamp(void) {
    int n = 128; Uint8 *px = malloc(n * n * 4); if (!px) return;  /* fixed: the lamp's picture is 128 pixels across (a size, not a choice) */
    for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
        float dx = (x - n / 2.0f) / (n / 2.0f), dy = (y - n / 2.0f) / (n / 2.0f), r2 = dx * dx + dy * dy;
        Uint8 *p = px + (y * n + x) * 4; p[0] = p[1] = p[2] = paper > 128 ? 0 : 255; p[3] = (Uint8)(255 * expf(-r2 * 4.5f) * (r2 < 1));  /* fixed: the glow fades from the middle (the look) */
    }
    lamp = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, n, n);
    if (lamp) { SDL_UpdateTexture(lamp, NULL, px, n * 4); SDL_SetTextureBlendMode(lamp, SDL_BLENDMODE_BLEND); }  /* fixed: where and how bright it's drawn: the layout of the black-and-white look */
    free(px);
}

void load_look(void) {
    char anim[16] = "auto";
    setting("face", face, sizeof face); setting("textsize", textsize, sizeof textsize);
    setting("nightlight", night, sizeof night); setting("bw", bw, sizeof bw); setting("red_alert", red_alert, sizeof red_alert); setting("animations", anim, sizeof anim);
    if (!strcmp(face, "black-on-white")) { ink = 0; paper = 255; } else { ink = 255; paper = 0; }  /* fixed: the brightest grey (a pixel's full value) */
    float k = !strcmp(textsize, "small") ? 0.85f : !strcmp(textsize, "big") ? 1.2f : !strcmp(textsize, "huge") ? 1.45f : 1;  /* fixed: the text sizes small, big and huge (the textsize setting chooses) */
    font_load(&f_small, FONT_LATIN, H / 36.0f * k);  /* fixed: letter heights as parts of the screen's height (textsize scales them) */
    font_load(&f_big, FONT_LATIN, H / 26.0f * k);  /* fixed: letter heights as parts of the screen's height (textsize scales them) */
    font_load(&f_tab, FONT_LATIN, H / 22.0f * k);  /* fixed: letter heights as parts of the screen's height (textsize scales them) */
    { char v[16]; const char *k[] = {"sand_grains_light", "sand_grains_mid", "sand_grains_full"};
      for (int i = 0; i < 3; i++) { snprintf(v, sizeof v, "%d", GRAINS[i + 1]); setting(k[i], v, sizeof v); int g = atoi(v); GRAINS[i + 1] = g < 0 ? 0 : g > 20000 ? 20000 : g; }  /* fixed: the 3 sand settings, each at most 20,000 */
      snprintf(v, sizeof v, "35"); setting("letters_light_reach", v, sizeof v); light_reach = atoi(v) / 100.0f;
      snprintf(v, sizeof v, "5"); setting("pointer_speed", v, sizeof v); pointer_speed = atoi(v) < 1 ? 1 : atoi(v);
      snprintf(v, sizeof v, "60"); setting("start_idle_seconds", v, sizeof v); start_idle = atoi(v); }
    chosen = AUTO;
    for (int i = 0; i < AUTO; i++) if (!strcmp(anim, LEVEL_NAME[i])) chosen = i;
    if (chosen == AUTO && measured < 0) measured = measure();
    level = chosen == AUTO ? measured : chosen;
}

/* golem-watch writes a red alert into /run/golem/alert; the panel shows it until Space x3. */
static void check_alert(void) {
    static Uint64 last; if (SDL_GetTicks() - last < 1000) return; last = SDL_GetTicks();  /* fixed: a Red alert is looked for every second */
    FILE *f = fopen("/run/golem/alert", "r"); if (!f) return;
    char m[200] = {0}; if (fgets(m, sizeof m, f)) m[strcspn(m, "\n")] = 0; fclose(f);
    if (alert_left <= 0 || strcmp(m, alert_msg)) { snprintf(alert_msg, sizeof alert_msg, "%s", m); { char n[8] = "3"; setting("alert_presses", n, sizeof n); alert_left = atoi(n) > 0 ? atoi(n) : 3; } }
}

int main(int argc, char **argv) {
    if (argc > 1 && !strcmp(argv[1], "start")) { PAGES_SH = "/usr/local/lib/golem/start-pages"; start_mode = 1; }
    if (!SDL_Init(SDL_INIT_VIDEO)) { fprintf(stderr, "panel: can't open the screen: %s\n", SDL_GetError()); return 1; }
    win = SDL_CreateWindow("Shadow Lantern", 0, 0, SDL_WINDOW_FULLSCREEN);
    ren = win ? SDL_CreateRenderer(win, NULL) : NULL;
    if (!ren) { fprintf(stderr, "panel: can't draw: %s\n", SDL_GetError()); return 1; }
    SDL_SetRenderVSync(ren, 1);
    SDL_GetWindowSizeInPixels(win, &W, &H);
    L_init(ren, FONT_LATIN, FONT_DEVA);
    grains = malloc(sizeof(Grain) * 20000);  /* fixed: a buffer or list size (memory, not a choice) */
    content = (SDL_FRect){W * 0.36f, H * 0.2f, W * 0.6f, H * 0.7f};  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    pages_run("index", "", "", add_page);
    if (!NPAGES) { fprintf(stderr, "panel: no pages found in %s\n", PAGES_SH); return 1; }
    load_look(); make_lamp(); busy_t = SDL_GetTicks();
    if (argc > 1 && !strcmp(argv[1], "start")) load_scenery();
    list_pages();
    if (!start_mode) {   /* opened from MEMORIES to change something: go straight to that page */
        FILE *fo = fopen("/run/golem/fate-open", "r"); char want[64] = {0};
        if (fo) { if (fgets(want, sizeof want, fo)) want[strcspn(want, "\n")] = 0; fclose(fo); remove("/run/golem/fate-open"); }
        for (int i = 0; *want && i < NPAGES; i++) if (!strcmp(PAGES[i].id, want)) {
            tab = PAGES[i].tab; list_pages();
            for (int j = 0; j < npage_ids; j++) if (page_ids[j] == i) sel_page = j;
            break; }
    }
    open_page();
    fprintf(stderr, "panel: drawing with %s, animations: %s, %d pages\n", SDL_GetRendererName(ren), LEVEL_NAME[level], NPAGES);

    draw_all(); SDL_RenderPresent(ren);
    sp_log(start_mode ? "open-start" : "open-fate", sp_now() - sp_born());
    for (int running = 1; running;) {
        if (!access("/run/golem/locked", F_OK)) {   /* the lock screen is up: show nothing, take no keys (they're the password) */
            SDL_Event x; while (SDL_PollEvent(&x)) {}
            SDL_SetRenderDrawColor(ren, 0, 0, 0, 255); SDL_RenderClear(ren); SDL_RenderPresent(ren); SDL_Delay(100); continue;  /* fixed: looks again ten times a second */
        }
        pointer_poll();
        SDL_Event e;
        int got = level == ULTRA ? SDL_WaitEventTimeout(&e, 100) : SDL_PollEvent(&e);   /* (Ultra light: 10 looks a second, so the pointer answers) */   /* Ultra light: draw only when needed */  /* fixed: how often the screen wakes to check for work */
        while (got) {
            if (e.type == SDL_EVENT_QUIT) running = 0;
            else if (e.type == SDL_EVENT_TEXT_INPUT && (typing || finding)) {
                if (strlen(input) + strlen(e.text.text) < sizeof input - 1) strcat(input, e.text.text);
                if (finding) { find(); sel_item = 0; }
            } else if (e.type == SDL_EVENT_KEY_DOWN) {
                SDL_Keycode k = e.key.key; busy_t = SDL_GetTicks();
                if (!key_at) key_at = e.key.timestamp;
                if (!finding && !typing && alert_left <= 0 && (k == SDLK_Q || k == SDLK_E || ((k == SDLK_UP || k == SDLK_DOWN) && !focus_right)))
                    page_at = e.key.timestamp;
                if (alert_left > 0) {                                   /* a red alert takes every key */
                    if (k == SDLK_SPACE && --alert_left == 0) remove("/run/golem/alert");
                } else if (info_on) {
                    if (k == SDLK_ESCAPE || k == SDLK_I) info_on = 0; else if (k == SDLK_TAB) { info_deep = !info_deep; info_top = 0; }
                    else if (k == SDLK_C) {   /* "this confused me": a mark on this page's Info, collected for fixing (guide confused) */
                        FILE *cf = fopen("/home/.golem/confused.txt", "a"); time_t now = time(NULL); char when[32]; strftime(when, sizeof when, "%F %T", localtime(&now));
                        if (cf) { fprintf(cf, "%s|%s|%s\n", when, npage_ids ? PAGES[page_ids[sel_page]].id : TABS[tab], info_deep ? "deep" : "simple"); fclose(cf); }
                        info_marked = 1; }
                    else if (k == SDLK_DOWN) info_top++; else if (k == SDLK_UP && info_top) info_top--;
                    else if (k == SDLK_PAGEDOWN) info_top += 15; else if (k == SDLK_PAGEUP) info_top = info_top > 15 ? info_top - 15 : 0;  /* fixed: Page Up and Down in Info move 15 lines (about a screenful) */
                } else if (!typing && !finding && k == SDLK_I) { info_open();
                } else if (!typing && !finding && k == SDLK_R && focus_right && selectable(sel_item) && npage_ids && !strncmp(PAGES[page_ids[sel_page]].id, "set-", 4)) {   /* R: back to its starting value */  /* fixed: the length of the word it compares or skips */
                    char a[160]; snprintf(a, sizeof a, "reset %s", rows[sel_item].action); nlines = 0;
                    pages_run(PAGES[page_ids[sel_page]].id, "do", a, add_line); int keep = sel_item; open_page(); if (selectable(keep)) sel_item = keep;
                } else if (finding) {
                    if (k == SDLK_ESCAPE) { finding = 0; SDL_StopTextInput(win); input[0] = 0; sel_item = 0; first_selectable(); }
                    else if (k == SDLK_BACKSPACE && *input) { input[strlen(input) - 1] = 0; find(); sel_item = 0; }
                    else if ((k == SDLK_UP || k == SDLK_DOWN) && nfound) sel_item = (sel_item + (k == SDLK_DOWN ? 1 : nfound - 1)) % nfound;
                    else if (k == SDLK_RETURN && nfound) { int p = found[sel_item]; finding = 0; SDL_StopTextInput(win); input[0] = 0; jump(p); page_changed(); }
                } else if (typing) {
                    if (k == SDLK_RETURN) { typing = 0; SDL_StopTextInput(win); act(); }
                    else if (k == SDLK_BACKSPACE && *input) input[strlen(input) - 1] = 0;
                    else if (k == SDLK_ESCAPE) { typing = 0; SDL_StopTextInput(win); memset(input, 0, sizeof input); }
                } else if (k == SDLK_F) {
                    finding = 1; input[0] = 0; nfound = 0; sel_item = 0; SDL_StartTextInput(win);
                } else if (k == SDLK_Q || k == SDLK_E) {
                    tab = (tab + (k == SDLK_E ? 1 : NTABS - 1)) % NTABS; sel_page = 0; focus_right = 0; nlines = 0;
                    list_pages(); open_page(); page_changed();
                } else if (k == SDLK_UP || k == SDLK_DOWN) {
                    updown(k == SDLK_DOWN ? 1 : -1);
                } else if (k == SDLK_RETURN || k == SDLK_RIGHT) {
                    if (!focus_right) { if (selectable(sel_item)) focus_right = 1; }
                    else if (k == SDLK_RETURN) { ring(); choose(); }
                } else if (k == SDLK_ESCAPE || k == SDLK_LEFT) {
                    if (sure_armed >= 0) { sure_armed = -1; nlines = 0; }
                    else if (focus_right) focus_right = 0; else if (k == SDLK_ESCAPE) running = 0;
                }
            }
            got = SDL_PollEvent(&e);
        }
        if (start_mode && !access("/run/golem/want-terminal", F_OK)) { unlink("/run/golem/want-terminal"); exit_with = 21; }   /* Ctrl+Alt+T */  /* fixed: the Start panel's answer to its starter: open the terminal (Ctrl+Alt+T) */
        if (exit_with >= 0) { if (scenery) SDL_DestroyTexture(scenery); SDL_Quit(); return exit_with; }
        check_alert();
        if (!access("/tmp/panel-dump-now", F_OK)) { dump = fopen("/tmp/panel-drawn.txt", "w"); unlink("/tmp/panel-dump-now"); }
        draw_all();
        if (dump) { fprintf(dump, "screen %dx%d\n", W, H); fclose(dump); dump = NULL; }
        SDL_RenderPresent(ren);
        if (key_at) { sp_log("key", (SDL_GetTicksNS() - key_at) / 1e6); key_at = 0; }
        if (page_at) { sp_log("page", (SDL_GetTicksNS() - page_at) / 1e6); page_at = 0; }
    }
    SDL_Quit();
    return 0;
}
