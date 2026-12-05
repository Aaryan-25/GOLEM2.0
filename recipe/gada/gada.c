/*
 * GADA: GOLEM2.0's editor and terminal (item 6). Bare and fast: C, drawn with the same SDL and Mesa
 * as FATE. One screen, 4 areas:
 *   sidebar (Ctrl+B; tabs Ctrl+1..5: FILES, SEARCH, GIT, RUN, EXTEND) | the code (file tabs) |
 *   the drawer below (Ctrl+J: the terminal) | the bottom line (honest SAVED, the gada's lane, where I am)
 * Keys (F1 shows them all): Ctrl+S save (it also saves by itself 2 s after you stop typing),
 * Ctrl+Shift+P command palette, Ctrl+P go to file, Ctrl+G go to line, Ctrl+F find, Ctrl+Z undo,
 * Ctrl+W close the tab, Ctrl+Tab next tab, Alt+arrows between areas, Esc back to the code, F5 run the
 * file (in the drawer), Ctrl+Q quit.
 * Started as admin only to open the screen (doas gada FILE), it then becomes you at once: files are
 * saved as you, the terminal is yours.
 * Language helpers, the debugger and Git are downloaded only on first use, after your yes (later).
 * 📝 based on old Golem: gada/gada.py (areas, keys, the gada's lane, honest SAVED line).
 */
#define _GNU_SOURCE
#include <SDL3/SDL.h>
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <grp.h>
#include <pty.h>
#include <pwd.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#include "stb_image.h"                 /* extensions' pictures in panels */
#include "settings.h"                  /* every number a setting (gset) */
#define PACK "/home/.gada/pack"          /* GADA's helpers (gada-get): Git, clangd, gdb */

#define FONT_MONO "/usr/local/share/golem/CutiveMono-Regular.ttf"       /* the code: equal width */
#define FONT_LATIN "/usr/local/share/golem/GrenzeGotisch-Black.ttf"    /* menus, tabs, messages (GOLEM's letters) */
#define FONT_DEVA "/usr/local/share/golem/GolemJaini-Heavy.ttf"
static SDL_Window *win; static SDL_Renderer *ren; static int W, H;
static stbtt_bakedchar ch[96]; static SDL_Texture *ftex; static float fs, cw, lh;

static void font_load(float size) {
    FILE *fp = fopen(FONT_MONO, "rb"); if (!fp) { fprintf(stderr, "gada: font missing\n"); exit(1); }
    static unsigned char ttf[1 << 20]; fread(ttf, 1, sizeof ttf, fp); fclose(fp);  /* fixed: the font picture's size and its letters (the printable ones, 32 to 127) */
    unsigned char *a = calloc(512 * 512, 1), *rgba = malloc(512 * 512 * 4);  /* fixed: the font picture's size and its letters (the printable ones, 32 to 127) */
    stbtt_BakeFontBitmap(ttf, 0, size, a, 512, 512, 32, 96, ch);  /* fixed: the font picture's size and its letters (the printable ones, 32 to 127) */
    for (int i = 0; i < 512 * 512; i++) { rgba[i*4] = rgba[i*4+1] = rgba[i*4+2] = 255; rgba[i*4+3] = a[i]; }  /* fixed: the font picture's size and its letters (the printable ones, 32 to 127) */
    ftex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, 512, 512);  /* fixed: the font picture's size and its letters (the printable ones, 32 to 127) */
    SDL_UpdateTexture(ftex, NULL, rgba, 512 * 4); SDL_SetTextureBlendMode(ftex, SDL_BLENDMODE_BLEND);  /* fixed: the font picture's size and its letters (the printable ones, 32 to 127) */
    free(a); free(rgba); fs = size; cw = ch['M' - 32].xadvance; lh = size * 1.25f;  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
}
static FILE *dump;                     /* touch /tmp/gada-dump-now: the texts of one frame, with where, go to /tmp/gada-drawn.txt (for tests) */
#include "../panel/letters.h"
#include "../speed/speed.h"            /* the stopwatch: open and key times (/run/golem/speed.log) */
static int negative;                    /* ink on white (the Negative face) */
static float light_x, light_y;          /* where the cursor light should go */
static Uint8 tone(int shade) { return negative ? 255 - shade : shade; }  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
static void put(const char *s, int n, float x, float y, int shade) {      /* the code's letters; shade: 0..255 grey */
    if (dump) fprintf(dump, "%4.0f,%4.0f %4.0fx%-3.0f %3d %.*s\n", x, y, n * cw, fs, shade, n, s);   /* where, how big, how bright, what */
    float dx = x - L_fx.lx, dy = y - L_fx.ly; float lit = 0.6f + 0.4f * expf(-(dx * dx + dy * dy) / (L_fx.lr * L_fx.lr));  /* fixed: the light around the cursor: how bright letters are near it and far from it (the look; letters_light_reach sets how far) */
    Uint8 c = tone(shade * lit); SDL_SetTextureColorMod(ftex, c, c, c + (negative ? 0 : (255 - c) / 12));  /* fixed: the font picture's size and its letters (the printable ones, 32 to 127) */
    float px = x, py = y + fs * 0.8f;  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    for (int i = 0; i < n && s[i]; i++) {
        unsigned char c = s[i]; if (c == '\t') { px += cw * gseti("gada_tab_width", 4); continue; } if (c < 32 || c >= 128) c = '?';
        stbtt_aligned_quad q; stbtt_GetBakedQuad(ch, 512, 512, c - 32, &px, &py, &q, 1);  /* fixed: the font picture's size and its letters (the printable ones, 32 to 127) */
        SDL_FRect src = {q.s0 * 512, q.t0 * 512, (q.s1 - q.s0) * 512, (q.t1 - q.t0) * 512}, dst = {q.x0, q.y0, q.x1 - q.x0, q.y1 - q.y0};  /* fixed: the font picture's size and its letters (the printable ones, 32 to 127) */
        SDL_RenderTexture(ren, ftex, &src, &dst);
    }
}
static void ui(const char *s, int n, float x, float y, int shade) {      /* menus, tabs, messages: GOLEM's letters */
    if (dump) fprintf(dump, "%4.0f,%4.0f %4.0fx%-3.0f %3d %.*s\n", x, y, n * cw, fs, shade, n, s);   /* where, how big, how bright, what */
    char t[512]; snprintf(t, sizeof t, "%.*s", n, s); L_draw(t, x, y, fs, shade / 255.0f);  /* fixed: the font picture's size and its letters (the printable ones, 32 to 127) */
}
static void box(float x, float y, float w, float h, int shade) {
    shade = tone(shade); SDL_SetRenderDrawColor(ren, shade, shade, shade, 255); SDL_FRect r = {x, y, w, h}; SDL_RenderFillRect(ren, &r);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
}

/* ---------- Files (each tab one file: lines of text) ---------- */
typedef struct { char **l; int n, cap; } Text;
typedef struct { char path[1024]; Text t; int cy, cx, top, dirty, pasted; Uint64 edited; Text undo[500]; int nundo; } Doc;
#define MAXDOC 12
static Doc docs[MAXDOC]; static int ndocs, cur = -1;
static char status[256]; static Uint64 status_at;
static void say(const char *s) { snprintf(status, sizeof status, "%s", s); status_at = SDL_GetTicks(); }

static void t_free(Text *t) { for (int i = 0; i < t->n; i++) free(t->l[i]); free(t->l); memset(t, 0, sizeof *t); }
static void t_insline(Text *t, int at, const char *s) {
    if (t->n == t->cap) { t->cap = t->cap ? t->cap * 2 : 64; t->l = realloc(t->l, t->cap * sizeof *t->l); }  /* fixed: a buffer or list size (memory, not a choice) */
    memmove(t->l + at + 1, t->l + at, (t->n - at) * sizeof *t->l); t->l[at] = strdup(s); t->n++;
}
static void t_delline(Text *t, int at) { free(t->l[at]); memmove(t->l + at, t->l + at + 1, (t->n - at - 1) * sizeof *t->l); t->n--; }
static void t_copy(Text *d, const Text *s) { memset(d, 0, sizeof *d); for (int i = 0; i < s->n; i++) t_insline(d, i, s->l[i]); }
static void snapshot(Doc *d) {                    /* for Ctrl+Z */
    if (d->nundo >= 500 || d->nundo >= gseti("gada_undo", 40)) { t_free(&d->undo[0]); memmove(d->undo, d->undo + 1, (d->nundo - 1) * sizeof(Text)); d->nundo--; }
    t_copy(&d->undo[d->nundo++], &d->t);
}
static int open_file(const char *path) {
    for (int i = 0; i < ndocs; i++) if (!strcmp(docs[i].path, path)) return cur = i;
    if (ndocs == MAXDOC) { say("Too many tabs: close one (Ctrl+W)."); return -1; }
    Doc *d = &docs[ndocs]; memset(d, 0, sizeof *d); snprintf(d->path, sizeof d->path, "%s", path);
    FILE *f = fopen(path, "r"); char *line = NULL; size_t cap = 0; ssize_t k;
    while (f && (k = getline(&line, &cap, f)) >= 0) { if (k && line[k-1] == '\n') line[k-1] = 0; t_insline(&d->t, d->t.n, line); }
    if (f) fclose(f); free(line);
    if (!d->t.n) t_insline(&d->t, 0, "");
    void list_put(const char *, const char *, int, int); list_put("recent", path, 1, gseti("gada_recent", 20));
    return cur = ndocs++;
}
static int save(Doc *d) {
    char tmp[1100]; snprintf(tmp, sizeof tmp, "%s.gada-saving", d->path);
    if (d->pasted) { FILE *p = fopen("/run/golem/pasted", "a"); if (p) { fprintf(p, "%s\n", d->path); fclose(p); } }   /* from outside (before writing: the Mask reads it as the file is written) */
    FILE *f = fopen(tmp, "w"); if (!f) { say("Couldn't save (no permission?)"); return 0; }
    for (int i = 0; i < d->t.n; i++) fprintf(f, "%s%s", d->t.l[i], i < d->t.n - 1 ? "\n" : "");
    if (d->t.n && *d->t.l[d->t.n - 1]) fputc('\n', f);
    if (fclose(f) || rename(tmp, d->path)) { say("Couldn't save!"); return 0; }
    d->dirty = 0; return 1;
}

#include "term.h"                 /* the terminal engine: our own (term.h); its look and keys: termui.h */


/* ---------- Areas, sidebar, palette ---------- */
enum { A_CODE, A_SIDE, A_DRAWER, A_PANEL };
static int area = A_CODE, side_on = 1, drawer_on, sidetab, side_sel;
static const char *SIDETABS[] = {"FILES", "SEARCH", "GIT", "RUN", "EXTEND"};
static char cwd[1024], side_items[200][256]; static int nside;
static char prompt[256], prompt_kind;             /* a question on the bottom line: g(oto) f(ind) p(alette) o(file) */
static int swallow, help_on, crt, split = -1; static Uint64 strike_at, gada_x;
static char search_word[128];

static void side_load(void) {
    nside = 0;
    if (sidetab == 0) {
        snprintf(side_items[nside++], 256, "../");  /* fixed: the sidebar list's size (memory, not a choice) */
        DIR *d = opendir(cwd); struct dirent *e;
        while (d && (e = readdir(d)) && nside < 200) {  /* fixed: the sidebar list's size (memory, not a choice) */
            if (e->d_name[0] == '.') continue;
            char p[2048]; struct stat st; snprintf(p, sizeof p, "%s/%s", cwd, e->d_name);
            snprintf(side_items[nside++], 256, "%s%s", e->d_name, !stat(p, &st) && S_ISDIR(st.st_mode) ? "/" : "");  /* fixed: the sidebar list's size (memory, not a choice) */
        }
        if (d) closedir(d);
    } else if (sidetab == 1) {                    /* SEARCH: every line in the folder with the word */
        if (!*search_word) { snprintf(side_items[nside++], 256, "Enter: search this folder for a word"); return; }  /* fixed: the sidebar list's size (memory, not a choice) */
        snprintf(side_items[nside++], 256, "Enter: search again (now: %s)", search_word);  /* fixed: the sidebar list's size (memory, not a choice) */
        char cmd[1400]; snprintf(cmd, sizeof cmd, "grep -rnI --exclude-dir=.git -- '%s' '%s' 2>/dev/null | head -n 190", search_word, cwd);
        FILE *f = popen(cmd, "r"); char line[512];
        while (f && fgets(line, sizeof line, f) && nside < 200) { line[strcspn(line, "\n")] = 0;  /* fixed: the sidebar list's size (memory, not a choice) */
            const char *rel = !strncmp(line, cwd, strlen(cwd)) ? line + strlen(cwd) + 1 : line; snprintf(side_items[nside++], 256, "%s", rel); }  /* fixed: the sidebar list's size (memory, not a choice) */
        if (f) pclose(f);
    } else if (sidetab == 3) {                    /* RUN, and the file's outline (its functions) */  /* fixed: the sidebar's fourth tab (RUN): tabs are numbered from 0 */
        snprintf(side_items[nside++], 256, "F5: run this file (in the drawer)");  /* fixed: the sidebar list's size (memory, not a choice) */
        if (cur >= 0) for (int i = 0; i < docs[cur].t.n && nside < 200; i++) {  /* fixed: the sidebar list's size (memory, not a choice) */
            const char *l = docs[cur].t.l[i];
            if ((strstr(l, "(") && strstr(l, ") {") && l[0] != ' ' && l[0] != '\t') || !strncmp(l, "def ", 4) || strstr(l, "() {") || !strncmp(l, "function ", 9))  /* fixed: the length of the word it compares or skips */
                snprintf(side_items[nside++], 256, ":%d %s", i + 1, l);  /* fixed: the sidebar list's size (memory, not a choice) */
        }
    } else if (sidetab == 2) {                    /* GIT (📝 taken from Git: its helpers come on first use) */
        if (access(PACK "/bin/git", X_OK)) { snprintf(side_items[nside++], 256, "Enter: get Git, clangd and gdb (doas gada-get, your yes)"); return; }  /* fixed: the sidebar list's size (memory, not a choice) */
        char cmd[1400]; snprintf(cmd, sizeof cmd, "cd '%s' && git status --short 2>&1 | head -n 190", cwd);
        FILE *f = popen(cmd, "r"); char line[512]; int repo = 1;
        while (f && fgets(line, sizeof line, f) && nside < 196) { line[strcspn(line, "\n")] = 0;  /* fixed: the sidebar list's size (memory, not a choice) */
            if (strstr(line, "not a git repository")) { repo = 0; break; } snprintf(side_items[3 + nside++], 256, "%s", line); }  /* fixed: the sidebar list's size (memory, not a choice) */
        if (f) pclose(f);
        if (!repo) { nside = 0; snprintf(side_items[nside++], 256, "Enter: make this folder a Git folder (git init)"); return; }  /* fixed: the sidebar list's size (memory, not a choice) */
        snprintf(side_items[0], 256, "Commit every change..."); snprintf(side_items[1], 256, "Push"); snprintf(side_items[2], 256, "Pull");  /* fixed: the sidebar list's size (memory, not a choice) */
        nside += 3;  /* fixed: the sidebar list's size (memory, not a choice) */
    } else {                                      /* EXTEND: GOLEM2.0's extensions that plug into GADA, and the Echo panel */
        snprintf(side_items[nside++], 256, "Echo panel: talk to an Echo (Ctrl+K)");  /* fixed: the sidebar list's size (memory, not a choice) */
        snprintf(side_items[nside++], 256, "The guide: how to make an extension");  /* fixed: the sidebar list's size (memory, not a choice) */
        DIR *d = opendir("/home/.golem/extensions"); struct dirent *e;
        while (d && nside < 200 && (e = readdir(d))) {  /* fixed: the sidebar list's size (memory, not a choice) */
            if (e->d_name[0] == '.') continue; char c[1200], l[300], plugs[200] = ""; snprintf(c, sizeof c, "/home/.golem/extensions/%s/card.txt", e->d_name);
            FILE *f = fopen(c, "r"); while (f && fgets(l, sizeof l, f)) if (!strncmp(l, "plugs=", 6)) { snprintf(plugs, sizeof plugs, "%s", l + 6); plugs[strcspn(plugs, "\n")] = 0; } if (f) fclose(f);  /* fixed: the length of the word it compares or skips */
            if (!strstr(plugs, "gada") && !strstr(plugs, "terminal")) continue;
            snprintf(c, sizeof c, "/home/.golem/extensions/%s/.on", e->d_name);
            snprintf(side_items[nside++], 256, "%s  [%s]", e->d_name, access(c, F_OK) ? "off: Enter switches it on" : "on");  /* fixed: the sidebar list's size (memory, not a choice) */
        }
        if (d) closedir(d);
        if (nside == 2) snprintf(side_items[nside++], 256, "(no extensions for GADA yet: doas golem-ext examples)");  /* fixed: the sidebar list's size (memory, not a choice) */
    }
}
static const char *CMDS[] = {"Save", "Toggle sidebar", "Toggle drawer (terminal)", "Go to line", "Find in file",
                             "Run this file", "Close tab", "Next tab", "Keys (F1)", "Problems (clangd)", "Debug (gdb)",
                             "Git: commit", "Git: push", "Git: pull", "Get the helpers (Git, clangd, gdb)", "New terminal tab", "Play a recording", "Echo panel", "Close the panel", "Quit", 0};
static void run_cmd(const char *c);

/* Black-and-white code colouring: words, strings, comments in shades. */
static int is_kw(const char *w, int n) {
    static const char *kw[] = {"if","else","for","while","do","return","switch","case","break","continue","static","const",
        "int","char","void","float","double","struct","typedef","include","define","def","class","import","from","then","fi",
        "esac","done","function","let","var","fn","pub","use","in","echo","local","unsigned","long","sizeof",0};
    for (int i = 0; kw[i]; i++) if ((int)strlen(kw[i]) == n && !strncmp(kw[i], w, n)) return 1;
    return 0;
}
static void draw_line(const char *s, float x, float y, int maxc) {
    int n = strlen(s), i = 0, col = 0;
    while (i < n && col < maxc) {
        int j = i, shade = 230;  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        if (s[i] == '#' || (s[i] == '/' && s[i+1] == '/')) { j = n; shade = 120; }  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        else if (s[i] == '"' || s[i] == '\'') { char q = s[i]; j = i + 1; while (j < n && s[j] != q) { if (s[j] == '\\') j++; j++; } if (j < n) j++; shade = 170; }  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        else if ((s[i] >= 'a' && s[i] <= 'z') || (s[i] >= 'A' && s[i] <= 'Z') || s[i] == '_') {
            while (j < n && ((s[j] >= 'a' && s[j] <= 'z') || (s[j] >= 'A' && s[j] <= 'Z') || (s[j] >= '0' && s[j] <= '9') || s[j] == '_')) j++;
            shade = is_kw(s + i, j - i) ? 255 : 205;  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        } else j = i + 1;
        if (j > n) j = n;
        int len = j - i; if (col + len > maxc) len = maxc - col;
        put(s + i, len, x + col * cw, y, shade);
        for (int k = i; k < i + len; k++) col += s[k] == '\t' ? gseti("gada_tab_width", 4) : 1;
        i = j;
    }
}
static int match_bracket(Doc *d, int *my, int *mx) {
    char *l = d->t.l[d->cy]; char c = l[d->cx], o = 0; int dir = 0;
    const char *pairs = "()[]{}"; const char *p = c ? strchr(pairs, c) : NULL; if (!p) return 0;
    int idx = p - pairs; o = pairs[idx ^ 1]; dir = idx % 2 ? -1 : 1;
    int depth = 0, y = d->cy, x = d->cx;
    for (int steps = 0; steps < 20000; steps++) {  /* fixed: a safety stop: a search gives up after 20,000 steps so a huge file can't freeze GADA */
        char k = d->t.l[y][x];
        if (k == c) depth++; else if (k == o && --depth == 0) { *my = y; *mx = x; return 1; }
        x += dir;
        while (x < 0 || x >= (int)strlen(d->t.l[y])) { y += dir; if (y < 0 || y >= d->t.n) return 0; x = dir > 0 ? 0 : (int)strlen(d->t.l[y]) - 1; if (x < 0 && dir < 0) continue; if (dir > 0 && !*d->t.l[y]) { x = -1; break; } }
        if (x < 0) { x = 0; continue; }
    }
    return 0;
}

static void ins_text(Doc *d, const char *s);
/* ---------- The dashboard: pinned, recent, today, last session ----------
 * 📝 based on old Golem: editor/dashboard.lua (what shows with no file open; one letter per thing). */
static const char *gpath(const char *n) {
    static char p[4][1200]; static int k; k = (k + 1) % 4; const char *h = getenv("HOME") ? getenv("HOME") : "/tmp";  /* fixed: a list or buffer size (memory, not a choice) */
    snprintf(p[k], sizeof p[k], "%s/.local/share/gada/%s", h, n); return p[k];
}
static void gdir(void) { char d[1200]; const char *h = getenv("HOME") ? getenv("HOME") : "/tmp";
    snprintf(d, sizeof d, "%s/.local", h); mkdir(d, 0700); strcat(d, "/share"); mkdir(d, 0700); strcat(d, "/gada"); mkdir(d, 0700); }
static int list_read(const char *n, char out[][512], int max) {
    FILE *f = fopen(gpath(n), "r"); int c = 0; if (!f) return 0;
    while (c < max && fgets(out[c], 512, f)) { out[c][strcspn(out[c], "\n")] = 0; if (*out[c]) c++; }  /* fixed: the font picture's size and its letters (the printable ones, 32 to 127) */
    fclose(f); return c;
}
void list_put(const char *n, const char *s, int front, int max) {   /* front: to the top; else toggle */
    char l[40][512]; int c = list_read(n, l, 40), had = 0; gdir();  /* fixed: the font picture's size and its letters (the printable ones, 32 to 127) */
    FILE *f = fopen(gpath(n), "w"); if (!f) return;
    for (int i = 0; i < c; i++) if (!strcmp(l[i], s)) had = 1;
    if (front || !had) fprintf(f, "%s\n", s);
    for (int i = 0, k = 1; i < c && k < max; i++) if (strcmp(l[i], s)) { fprintf(f, "%s\n", l[i]); k++; }
    fclose(f);
}
static char dash[18][512]; static int ndash, npinned; static Uint64 dash_at;
static void dash_load(void) {
    npinned = list_read("pinned", dash, 9); ndash = npinned + list_read("recent", dash + npinned, 9 - npinned > 0 ? 9 - npinned : 0);  /* fixed: a buffer or list size (memory, not a choice) */
    dash_at = SDL_GetTicks();
}
static int saves_today(int add) {
    char day[16], l[1][512]; time_t t = time(NULL); strftime(day, sizeof day, "%Y-%m-%d", localtime(&t));
    int n = 0; if (list_read("today", l, 1) && !strncmp(l[0], day, 10)) n = atoi(l[0] + 11);  /* fixed: a buffer or list size (memory, not a choice) */
    if (add) { gdir(); FILE *f = fopen(gpath("today"), "w"); if (f) { fprintf(f, "%s %d\n", day, n + add); fclose(f); } }
    return n + add;
}
static void draw_dash(float x, float y) {
    if (SDL_GetTicks() - dash_at > 2000) dash_load();  /* fixed: the dashboard looks again every 2 seconds while it's open (cheap) */
    char t[200]; time_t now = time(NULL); strftime(t, sizeof t, "G A D A        %A %d %B, %H:%M", localtime(&now));
    ui(t, 60, x, y, 255);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    snprintf(t, sizeof t, "TODAY   %d saves", saves_today(0)); ui(t, 40, x, y + lh * 2, 200);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    ui(npinned ? "PINNED" : "PINNED  (Alt+P pins a file)", 40, x, y + lh * 4, 200);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    float yy = y + lh * 5;  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    for (int i = 0; i < ndash; i++) {
        if (i == npinned) { yy += lh; ui("RECENT", 6, x, yy, 200); yy += lh; }  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        snprintf(t, sizeof t, "%d  %s", i + 1, dash[i]); ui(t, 80, x + 2 * cw, yy, 170); yy += lh;  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    }
    ui("1-9 open   R last session   N new   O open   B files   T terminal   Q close   F1 every key", 100, x, yy + lh, 140);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
}

/* ---------- Help while writing: word suggestions and spell check ----------
 * 📝 based on old Golem: editor/writing.lua. 📝 taken from hunspell (Void's package, signed): the spell checker. */
static char sug[8][64]; static int nsug, sug_sel, sug_fix;      /* sug_fix: suggestions for a misspelt word */
static char bad[300][48]; static int nbad, spell_on;
static int wordc(int c) { return isalnum(c) || c == '_' || c >= 128; }  /* fixed: letters beyond plain English (Hindi and others) count as letters of a word */
static void suggest(Doc *d) {
    nsug = 0; sug_fix = 0; sug_sel = 0; char *l = d->t.l[d->cy]; int b = d->cx; while (b && wordc((unsigned char)l[b-1])) b--;
    int pl = d->cx - b; if (pl < gseti("gada_suggest_after", 3)) return;
    for (int k = 0, lines = 0; k < ndocs && nsug < gseti("gada_suggestions", 5); k++) for (int y = 0; y < docs[k].t.n && nsug < gseti("gada_suggestions", 5) && lines++ < 20000; y++) {
        char *s = docs[k].t.l[y];
        for (int i = 0; s[i] && nsug < gseti("gada_suggestions", 5); ) {
            if (!wordc((unsigned char)s[i])) { i++; continue; }
            int j = i; while (wordc((unsigned char)s[j])) j++;
            if (j - i > pl && j - i < 63 && !strncmp(s + i, l + b, pl) && !(k == cur && y == d->cy && i == b)) {  /* fixed: the length of the word it compares or skips */
                int dup = 0; for (int q = 0; q < nsug; q++) if ((int)strlen(sug[q]) == j - i && !strncmp(sug[q], s + i, j - i)) dup = 1;
                if (!dup) { memcpy(sug[nsug], s + i, j - i); sug[nsug++][j - i] = 0; }
            }
            i = j;
        }
    }
}
static int is_code(const char *p) { const char *e = strrchr(p, '.'); return e && strstr(".c.h.sh.lua.js.py.nix.rs.go", e); }
static void spell_check(Doc *d) {
    nbad = 0; if (!spell_on) return;
    if (access("/usr/bin/hunspell", X_OK)) { say("Spell check needs hunspell."); spell_on = 0; return; }
    char in[64]; snprintf(in, sizeof in, "/tmp/gada-words-%d", (int)getpid()); FILE *f = fopen(in, "w"); if (!f) return;
    int code = is_code(d->path);
    for (int y = 0; y < d->t.n; y++) {                       /* in code: only comments */
        char *s = d->t.l[y], *c = s;
        if (code) { char *h = strstr(s, "//"), *g = strchr(s, '#'), *st = strstr(s, "/*"); c = h ? h : g ? g : st ? st : (strncmp(s, " *", 2) ? NULL : s); }
        if (c) fprintf(f, "%s\n", c);
    }
    fclose(f); gdir(); char cmd[1500];
    snprintf(cmd, sizeof cmd, "touch '%s'; hunspell -d en_US -p '%s' -l < %s | sort -u", gpath("words"), gpath("words"), in);
    FILE *p = popen(cmd, "r"); char w[64];
    while (p && nbad < 300 && fgets(w, sizeof w, p)) { w[strcspn(w, "\n")] = 0; if (*w && strlen(w) < 47) strcpy(bad[nbad++], w); }  /* fixed: a list or buffer size (memory, not a choice) */
    if (p) pclose(p); unlink(in);
}
static int is_bad(const char *s, int n) { for (int i = 0; i < nbad; i++) if ((int)strlen(bad[i]) == n && !strncmp(bad[i], s, n)) return 1; return 0; }
static void spell_fixes(Doc *d) {                          /* Alt+. on a word: its suggestions, or keep it */
    char *l = d->t.l[d->cy]; int b = d->cx, e = d->cx; while (b && wordc((unsigned char)l[b-1])) b--; while (wordc((unsigned char)l[e])) e++;
    if (e == b || e - b > 40 || access("/usr/bin/hunspell", X_OK)) return;  /* fixed: a list or buffer size (memory, not a choice) */
    char cmd[200]; snprintf(cmd, sizeof cmd, "echo '%.*s' | hunspell -a -d en_US 2>/dev/null", e - b, l + b);
    FILE *p = popen(cmd, "r"); char line[1024]; nsug = 0;
    while (p && fgets(line, sizeof line, p)) if (line[0] == '&') {
        char *c = strchr(line, ':'); for (char *t = c ? strtok(c + 1, ",\n") : NULL; t && nsug < 6; t = strtok(NULL, ",\n")) { while (*t == ' ') t++; snprintf(sug[nsug++], 64, "%s", t); }  /* fixed: a buffer or list size (memory, not a choice) */
    }
    if (p) pclose(p);
    snprintf(sug[nsug++], 64, "+ keep \"%.*s\" (my dictionary)", e - b > 30 ? 30 : e - b, l + b); sug_fix = 1; sug_sel = 0;  /* fixed: a buffer or list size (memory, not a choice) */
}
static void edited(Doc *d);
static void sug_take(Doc *d) {
    char *l = d->t.l[d->cy]; int b = d->cx, e = d->cx; while (b && wordc((unsigned char)l[b-1])) b--;
    if (sug_fix) {
        while (wordc((unsigned char)l[e])) e++;
        if (sug[sug_sel][0] == '+') { gdir(); FILE *f = fopen(gpath("words"), "a"); if (f) { fprintf(f, "%.*s\n", e - b, l + b); fclose(f); } say("Kept in my dictionary."); }
        else { snapshot(d); char *nl = malloc(strlen(l) + 64); sprintf(nl, "%.*s%s%s", b, l, sug[sug_sel], l + e); free(d->t.l[d->cy]); d->t.l[d->cy] = nl; d->cx = b + strlen(sug[sug_sel]); edited(d); }  /* fixed: a buffer or list size (memory, not a choice) */
        nsug = 0; spell_check(d); return;
    }
    const char *rest = sug[sug_sel] + (d->cx - b); nsug = 0; ins_text(d, rest); nsug = 0;
}

#include "termui.h"
#include "panels.h"
static float tx0, ty0;                                  /* where the chosen terminal is drawn (for the mouse) */
static void draw_terms(float x, float y, float w, float h, int focused) {
    if (!nterm) return;
    if (splitt >= 0 && splitt < nterm && splitt != curt) {               /* split: two tabs side by side */
        draw_term(&terms[curt], x, y, w / 2 - 2, h, focused); box(x + w / 2 - 1, y, 1, h, 80);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        draw_term(&terms[splitt], x + w / 2 + 2, y, w / 2 - 2, h, 0);
    } else draw_term(&terms[curt], x, y, w, h, focused);
    tx0 = x; ty0 = y;
}
static void bottom_line(float bh);
static void draw_full(void) {                           /* the terminal, full screen (Ctrl+Alt+T, or from the Start panel) */
    float bh = lh * 1.3f; draw_tabs(cw, 2, W - 2 * cw);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    draw_terms(0, lh * 1.3f, W, H - lh * 1.3f - bh, 1);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    bottom_line(bh); draw_note();
}

static void bottom_line(float bh) {
    box(0, H - bh, W, bh, 30);                                              /* the bottom line */  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    char left[400];
    if (prompt_kind) snprintf(left, sizeof left, "%s: %s_", prompt_kind == 'g' ? "Go to line" : prompt_kind == 'f' ? "Find" :
                              prompt_kind == 'o' ? "Open file" : prompt_kind == 'n' ? "New file" : prompt_kind == 'c' ? "Commit message" : prompt_kind == 's' ? "Search the folder for" : prompt_kind == 'N' ? "Name this tab" : prompt_kind == 'G' ? "Search the terminal for" : prompt_kind == 'S' ? "Cast the spell" : prompt_kind == 'R' ? "Play the recording" : "Command", prompt);
    else if (cur >= 0) snprintf(left, sizeof left, "%s  %s   line %d, col %d", docs[cur].dirty ? "UNSAVED" : "SAVED",
                                docs[cur].path, docs[cur].cy + 1, docs[cur].cx + 1);
    else snprintf(left, sizeof left, "GADA");
    ui(left, 120, 8, H - bh + 4, 255);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    if (SDL_GetTicks() - status_at < (Uint64)gseti("gada_message_seconds", 4) * 1000) ui(status, 60, W * 0.55f, H - bh + 4, 200);
    /* the gada: a little mace travelling its lane while something runs, striking on save */
    float gx = W - 14 * cw + (float)(gada_x % (10 * (int)cw)); int strike = SDL_GetTicks() - strike_at < 400;  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    put(strike ? "-o*" : "-o", 3, gx, H - bh + 4, strike ? 255 : 160);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
}

/* ---------- The CRT screen (Aaryan, 5 Dec: "make it work") ----------
 * The whole picture is drawn into a picture of its own, then shown like an old tube: its glass gently curved (the
 * corners pulled in), the letters glowing a little past their edges, dark scanlines across, and the edges darker.
 * gada_crt: off, soft (the start) or strong; Ctrl+Shift+L goes through them. On Ultra light it stays flat (no glow). */
static SDL_Texture *crt_tex, *crt_vig;
static void crt_mesh(SDL_Texture *t, float k, float dx, float dy, float a) {
    enum { GX = 24, GY = 16 };  /* fixed: the curved glass is drawn as a 24 x 16 grid (enough to look smooth) */
    SDL_Vertex v[(GX + 1) * (GY + 1)]; int idx[GX * GY * 6], n = 0;  /* fixed: two triangles (6 corners) per grid square */
    for (int j = 0; j <= GY; j++) for (int i = 0; i <= GX; i++) {
        float u = (float)i / GX, w = (float)j / GY, cx = u * 2 - 1, cy = w * 2 - 1, r2 = cx * cx + cy * cy, f = 1 - k * r2;
        SDL_Vertex *p = &v[j * (GX + 1) + i];
        p->position.x = (cx * f * 0.5f + 0.5f) * W + dx; p->position.y = (cy * f * 0.5f + 0.5f) * H + dy;  /* fixed: from -1..1 back to the screen (halves: maths) */
        p->color = (SDL_FColor){1, 1, 1, a}; p->tex_coord.x = u; p->tex_coord.y = w;
    }
    for (int j = 0; j < GY; j++) for (int i = 0; i < GX; i++) {
        int q = j * (GX + 1) + i; int t6[6] = {q, q + 1, q + GX + 1, q + 1, q + GX + 2, q + GX + 1};
        for (int m = 0; m < 6; m++) idx[n++] = t6[m];  /* fixed: 6 corners per square */
    }
    SDL_RenderGeometry(ren, t, v, (GX + 1) * (GY + 1), idx, n);
}
static int crt_begin(void) {
    if (!crt) return 0;
    if (!crt_tex) { crt_tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, W, H); if (!crt_tex) { crt = 0; return 0; } }
    SDL_SetRenderTarget(ren, crt_tex); return 1;
}
static void crt_end(void) {
    int strong = crt == 2; float t = SDL_GetTicks() / 1000.0f;  /* fixed: thousandths of a second (a unit) */
    SDL_SetRenderTarget(ren, NULL);
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255); SDL_RenderClear(ren);  /* fixed: black, fully drawn */
    float k = strong ? 0.06f : 0.035f;  /* fixed: how curved the glass is, soft or strong (the gada_crt setting) */
    SDL_SetTextureBlendMode(crt_tex, SDL_BLENDMODE_BLEND);
    crt_mesh(crt_tex, k, 0, 0, 1);
    if (L_fx.level) {                                   /* the glow: the picture again, softly, a little to each side */
        SDL_SetTextureBlendMode(crt_tex, SDL_BLENDMODE_ADD);
        float g = strong ? 0.16f : 0.09f;  /* fixed: how much the letters glow (the gada_crt setting) */
        crt_mesh(crt_tex, k, 1.5f, 0, g); crt_mesh(crt_tex, k, -1.5f, 0, g); crt_mesh(crt_tex, k, 0, 1.5f, g * 0.7f);  /* fixed: the glow spreads 1.5 pixels */
    }
    int every = gseti("gada_crt_lines", 3); if (every < 2) every = 2;
    Uint8 dark = strong ? 120 : 70;  /* fixed: how dark the scanlines are (the gada_crt setting) */
    if (strong && L_fx.level >= 2) dark = (Uint8)(dark + 12 * sinf(t * 50));  /* fixed: a faint flicker on strong (the look) */
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND); SDL_SetRenderDrawColor(ren, 0, 0, 0, dark);
    for (int y = 0; y < H; y += every) { SDL_FRect r = {0, (float)y, (float)W, 1}; SDL_RenderFillRect(ren, &r); }
    if (!crt_vig) {                                     /* the darker edges of the tube, made once */
        int vw = 160, vh = 100; Uint8 *px = malloc(vw * vh * 4);  /* fixed: a small picture, stretched over the screen */
        if (px) { for (int y = 0; y < vh; y++) for (int x = 0; x < vw; x++) {
                float cx = x / (vw - 1.0f) * 2 - 1, cy = y / (vh - 1.0f) * 2 - 1, r = cx * cx * 0.8f + cy * cy;  /* fixed: wider than tall, like the screen */
                Uint8 *p = px + (y * vw + x) * 4; p[0] = p[1] = p[2] = 0; float a = r < 0.45f ? 0 : (r - 0.45f) * 1.4f; p[3] = (Uint8)(255 * (a > 0.95f ? 0.95f : a)); }  /* fixed: the edges start darkening near the middle's edge (the look) */
            crt_vig = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, vw, vh);
            if (crt_vig) { SDL_UpdateTexture(crt_vig, NULL, px, vw * 4); SDL_SetTextureBlendMode(crt_vig, SDL_BLENDMODE_BLEND); }  /* fixed: 4 bytes per pixel */
            free(px); }
    }
    if (crt_vig) SDL_RenderTexture(ren, crt_vig, NULL, NULL);
}

static void draw(void) {
    Uint8 bg = tone(0); SDL_SetRenderDrawColor(ren, bg, bg, bg, 255); SDL_RenderClear(ren);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    L_fx.t = SDL_GetTicks() / 1000.0f; L_fx.negative = negative;  /* fixed: thousandths and millionths of a second (a unit, not a choice) */
    if (area == A_DRAWER) { light_x = W * 0.5f; light_y = H * 0.75f; } else if (cur < 0 && area == A_CODE) { light_x = W * 0.3f; light_y = H * 0.2f; }  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    L_light_to(light_x, light_y, W * 0.4f);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    if (fullterm) { draw_full(); return; }
    float sw = side_on ? W * 0.18f : 0, bh = lh * 1.3f, dh = drawer_on ? (gseti("terminal_drawer_rows", 14) + 1.2f) * lh : 0;
    float cx0 = sw + 10, cy0 = lh * 1.4f, ch_ = H - cy0 - bh - dh;  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    if (side_on) {                                                          /* sidebar */
        box(0, 0, sw, H - bh, 18);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        ui(SIDETABS[sidetab], strlen(SIDETABS[sidetab]), 8, 4, 255);       /* its tab's name (the 5 names didn't fit side by side) */  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        for (int i = 0; i < 5; i++) { char d[2] = {'1' + i, 0}; ui(d, 1, sw - (5 - i) * cw * 1.6f, 4, i == sidetab ? 255 : 90); }  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        for (int i = 0; i < nside && 2 + i < (H - bh) / lh; i++) {
            if (area == A_SIDE && i == side_sel) { box(0, lh * (1.6f + i), sw, lh, 60); light_x = 40; light_y = lh * (1.6f + i); }  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
            ui(side_items[i], (int)(sw / cw) - 1, 8, lh * (1.6f + i), 200);  /* fixed: the sidebar list's size (memory, not a choice) */
        }
    }
    for (int i = 0; i < ndocs; i++) {                                       /* file tabs */
        const char *b = strrchr(docs[i].path, '/'); b = b ? b + 1 : docs[i].path;
        char t[64]; snprintf(t, sizeof t, " %s%s ", b, docs[i].dirty ? "*" : "");
        float x = cx0 + i * 18 * cw; if (i == cur) box(x, 0, 17 * cw, lh * 1.2f, 50);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        ui(t, 17, x, 2, i == cur ? 255 : 140);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    }
    float pwid = 0, phei = 0; int Wfull = W;                                /* extension panels: beside or below */
    if (npanel && curp >= 0) { if (panel_below) { phei = (H - bh - dh - cy0) * panel_frac; ch_ -= phei; } else { pwid = (W - sw) * panel_frac; W = W - (int)pwid; } }
    if (cur >= 0) {                                                         /* the code */
        Doc *d = &docs[cur]; int rows = ch_ / lh, maxc = (W - cx0 - 6 * cw) / cw;  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        if (split >= 0 && split < ndocs && split != cur) {                 /* split view: another tab on the right */
            float sx = cx0 + (W - cx0) / 2; maxc = (sx - cx0 - 6 * cw) / cw; box(sx - 2, cy0, 1, ch_, 80);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
            Doc *o = &docs[split]; int mc2 = (W - sx - 6 * cw) / cw;  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
            for (int r = 0; r < rows && o->top + r < o->t.n; r++) draw_line(o->t.l[o->top + r], sx + 4, cy0 + r * lh, mc2);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        }
        if (d->cy < d->top) d->top = d->cy; if (d->cy >= d->top + rows) d->top = d->cy - rows + 1;
        int my = -1, mx = -1; match_bracket(d, &my, &mx);
        for (int r = 0; r < rows && d->top + r < d->t.n; r++) {
            int y = d->top + r; char num[16]; snprintf(num, sizeof num, "%4d", y + 1);
            put(num, 4, cx0, cy0 + r * lh, 80);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
            if (y == my) box(cx0 + (5 + mx) * cw, cy0 + r * lh, cw, lh, 70);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
            draw_line(d->t.l[y], cx0 + 5 * cw, cy0 + r * lh, maxc);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
            if (nbad) for (char *q = d->t.l[y]; *q; ) {                    /* misspelt words: underlined */
                if (!wordc((unsigned char)*q)) { q++; continue; }
                char *e = q; while (wordc((unsigned char)*e)) e++;
                int col = q - d->t.l[y]; if (is_bad(q, e - q) && col < maxc) box(cx0 + (5 + col) * cw, cy0 + r * lh + lh - 3, (e - q) * cw, 2, 200);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
                q = e;
            }
        }
        if (area == A_CODE) { light_x = cx0 + (5 + d->cx) * cw; light_y = cy0 + (d->cy - d->top) * lh; }  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        if (area == A_CODE && (gseti("gada_cursor_blink_ms", 500) == 0 || (SDL_GetTicks() / gseti("gada_cursor_blink_ms", 500)) % 2 == 0)) {
            int vis = 0; for (int i = 0; i < d->cx; i++) vis += d->t.l[d->cy][i] == '\t' ? gseti("gada_tab_width", 4) : 1;
            box(cx0 + (5 + vis) * cw, cy0 + (d->cy - d->top) * lh, 2, lh, 255);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        }
        if (nsug && area == A_CODE) {                                       /* suggestions under the cursor */
            float sx = cx0 + (5 + d->cx) * cw, sy = cy0 + (d->cy - d->top + 1) * lh;  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
            box(sx, sy, 34 * cw, nsug * lh, 40);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
            for (int i = 0; i < nsug; i++) { if (i == sug_sel) box(sx, sy + i * lh, 34 * cw, lh, 90); put(sug[i], 33, sx + cw / 2, sy + i * lh, 240); }  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        }
    } else draw_dash(cx0 + 2 * cw, cy0 + lh);
    W = Wfull;
    if (pwid > 0) draw_panel(W - pwid, 0, pwid, H - bh - dh);
    if (phei > 0) draw_panel(sw, H - bh - dh - phei, W - sw, phei);
    if (drawer_on) {                                                        /* the drawer: the terminal (its tabs on top) */
        float y0 = H - bh - dh; box(sw, y0, W - sw, dh, 12); draw_tabs(sw + 4, y0, W - sw - 8);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        draw_terms(sw, y0 + lh * 1.2f, W - sw, dh - lh * 1.2f, area == A_DRAWER);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    }
    bottom_line(bh); draw_note();
    if (help_on) {
        box(W * 0.2f, H * 0.15f, W * 0.6f, H * 0.7f, 25);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        const char *keys[] = {"Ctrl+S save (also by itself)", "Ctrl+Shift+P command palette", "Ctrl+P go to file", "Ctrl+G go to line",
            "Ctrl+F find", "Ctrl+Z undo", "Ctrl+B sidebar, Ctrl+1..5 its tabs", "Ctrl+J drawer (terminal)", "Alt+arrows between areas",
            "Esc back to the code", "F5 run this file", "Shift+F5 ask where to run it (Private, Online, Cage)", "Ctrl+V paste", "Ctrl+Tab next tab, Ctrl+W close it", "Ctrl+\\ split view", "Ctrl+Shift+L the CRT look", "Ctrl+2 search the folder, Ctrl+4 run and outline",
            "F8 spell check, Alt+. its suggestions", "Tab takes a suggested word", "Alt+P pin to the dashboard", "Ctrl+3 GIT (commit, push, pull, changes)", "Palette: Problems (clangd), Debug (gdb)",
            "Terminal: Ctrl+Shift+Up/Down blocks, F fold, C copy, R rerun, X explain a failure, E explain before running",
            "Terminal: Ctrl+Shift+T/Q/N tabs, Ctrl+PgUp/PgDn switch, Ctrl+Shift+\\ split, G search, W watch, O record",
            "Terminal: Ctrl+Space completion, Right takes a suggestion, Ctrl+Shift+V paste (H history), Alt+S spells, Alt+H Hindi keys",
            "Ctrl+I Info (simple, then deep)", "Ctrl+Q quit", "F1 this list", 0};
        for (int i = 0; keys[i]; i++) ui(keys[i], 60, W * 0.23f, H * 0.18f + i * lh, 230);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    }
}

/* ---------- Editing ---------- */
static void edited(Doc *d) { d->dirty = 1; d->edited = SDL_GetTicks(); }
static void ins_text(Doc *d, const char *s) {
    snapshot(d);
    for (; *s; s++) {
        char *l = d->t.l[d->cy]; int n = strlen(l);
        if (*s == '\n') {
            int ind = 0; while (l[ind] == ' ' || l[ind] == '\t') ind++;          /* auto-indent */
            char *rest = strdup(l + d->cx); l[d->cx] = 0;
            char *nl = malloc(ind + strlen(rest) + 1); memcpy(nl, l, ind); strcpy(nl + ind, rest); free(rest);
            t_insline(&d->t, d->cy + 1, nl); free(nl); d->cy++; d->cx = ind;
        } else {
            char *nl = malloc(n + 2); memcpy(nl, l, d->cx); nl[d->cx] = *s; strcpy(nl + d->cx + 1, l + d->cx);
            free(d->t.l[d->cy]); d->t.l[d->cy] = nl; d->cx++;
        }
    }
    edited(d);
}
static void backspace(Doc *d) {
    snapshot(d);
    char *l = d->t.l[d->cy];
    if (d->cx > 0) { memmove(l + d->cx - 1, l + d->cx, strlen(l + d->cx) + 1); d->cx--; }
    else if (d->cy > 0) {
        char *p = d->t.l[d->cy - 1]; int pn = strlen(p); char *nl = malloc(pn + strlen(l) + 1);
        strcpy(nl, p); strcat(nl, l); free(d->t.l[d->cy - 1]); d->t.l[d->cy - 1] = nl; t_delline(&d->t, d->cy); d->cy--; d->cx = pn;
    }
    edited(d);
}
static void clampx(Doc *d) { int n = strlen(d->t.l[d->cy]); if (d->cx > n) d->cx = n; }
static void do_save(void) {
    if (cur < 0) return;
    if (save(&docs[cur])) { strike_at = SDL_GetTicks(); say("Saved."); saves_today(1); spell_check(&docs[cur]); }
}
static void run_file(void) {
    if (cur < 0) return; do_save(); drawer_on = 1; area = A_DRAWER;
    /* how each kind of file runs: /etc/golem/gada-run.txt (ending, then the command; %f is the file).
     * 📝 based on old Golem: editor/languages.nix (one plain list of languages I can run) */
    char cmd[2400] = "", line[600]; const char *p = docs[cur].path, *e = strrchr(p, '.'); e = e ? e : "";
    FILE *f = fopen("/etc/golem/gada-run.txt", "r");
    while (f && fgets(line, sizeof line, f)) {
        char *sp = strchr(line, ' '); if (line[0] != '.' || !sp || (size_t)(sp - line) != strlen(e) || strncmp(line, e, sp - line)) continue;
        while (*sp == ' ') sp++; sp[strcspn(sp, "\n")] = 0;
        for (char *c = sp, *o = cmd; ; c++) { if (c[0] == '%' && c[1] == 'f') { o += sprintf(o, "'%s'", p); c++; } else if (!(*o++ = *c)) break; }
        break;
    }
    if (f) fclose(f);
    if (!*cmd) { if (!access(p, X_OK)) snprintf(cmd, sizeof cmd, "'%s'", p); else { say("GADA doesn't know how to run this kind of file (gada-run.txt)."); return; } }
    if (!strncmp(cmd, "no ", 3)) { say(cmd + 3); return; }  /* fixed: the length of the word it compares or skips */
    strcat(cmd, "\n"); term_send(cmd, strlen(cmd));
}
/* Ctrl+V: GADA's clipboard into the file. A lot of pasted text (more than paste_outside_lines lines) makes the
 * file count as from outside: when it's run, the Mask asks about it instead of trusting it (the Council, 4 Dec). */
static void paste_into(Doc *d, const char *s) {
    if (!d || !s || !*s) return;
    int lines = 1; for (const char *c = s; *c; c++) lines += *c == '\n';
    ins_text(d, s);
    if (lines > gseti("paste_outside_lines", 5) && !d->pasted) { d->pasted = 1; say("A lot of pasted text: this file now counts as from outside (the Mask asks before it runs)."); }
}
/* Shift+F5: ask where to run it (Private, Online or Cage), through the terminal's "try". */
static void run_file_where(void) {
    if (cur < 0) return; do_save(); drawer_on = 1; area = A_DRAWER;
    char cmd[1200]; snprintf(cmd, sizeof cmd, "try '%s'\n", docs[cur].path); term_send(cmd, strlen(cmd));
}
static void run_cmd(const char *c) {
    if (!strcmp(c, "Save")) do_save();
    else if (!strcmp(c, "Toggle sidebar")) side_on = !side_on;
    else if (!strncmp(c, "Toggle drawer", 13)) drawer_on = !drawer_on;  /* fixed: the length of the word it compares or skips */
    else if (!strcmp(c, "Go to line")) { prompt_kind = 'g'; prompt[0] = 0; }
    else if (!strcmp(c, "Find in file")) { prompt_kind = 'f'; prompt[0] = 0; }
    else if (!strcmp(c, "Run this file")) run_file();
    else if (!strcmp(c, "Keys (F1)")) help_on = !help_on;
    else if (!strcmp(c, "Get the helpers (Git, clangd, gdb)")) term_cmd("doas gada-get");
    else if (!strcmp(c, "Echo panel")) {
        const char *e = gset("gada_echo", ""); char nm[64] = ""; if (*e) snprintf(nm, sizeof nm, "%s", e);
        else { FILE *p = popen("doas -n /usr/local/bin/echo-talk 2>/dev/null", "r"); if (p) { if (fgets(nm, sizeof nm, p)) nm[strcspn(nm, "\n")] = 0; pclose(p); } }
        if (!*nm) say("No Echo yet (make one on the Start panel's ECHO tab)."); else panel_open(nm, 1);
    }
    else if (!strcmp(c, "Close the panel")) panel_close(curp);
    else if (!strcmp(c, "New terminal tab")) { term_new(cwd, "shell"); drawer_on = 1; area = A_DRAWER; }
    else if (!strcmp(c, "Play a recording")) { prompt_kind = 'R'; snprintf(prompt, sizeof prompt, "%s/", gpath("recordings")); }
    else if (!strncmp(c, "Git: ", 5) || !strcmp(c, "Problems (clangd)") || !strcmp(c, "Debug (gdb)")) {  /* fixed: the length of the word it compares or skips */
        if (access(PACK "/bin/git", X_OK)) { say("First get the helpers: Git, clangd, gdb (Ctrl+3, Enter)."); return; }
        char cmd[2400]; const char *p = cur >= 0 ? docs[cur].path : "";
        if (!strcmp(c, "Git: commit")) { prompt_kind = 'c'; prompt[0] = 0; return; }
        if (!strcmp(c, "Git: push")) snprintf(cmd, sizeof cmd, "cd '%s' && git push", cwd);
        else if (!strcmp(c, "Git: pull")) snprintf(cmd, sizeof cmd, "cd '%s' && git pull", cwd);
        else if (!strcmp(c, "Problems (clangd)")) { if (cur < 0) return; do_save();
            snprintf(cmd, sizeof cmd, "clangd --check='%s' 2>&1 | grep -E '\\] Line [0-9]+:|^E\\[' | sed 's/^[EI]\\[[^]]*\\] //'; echo '(problems: done)'", p); }
        else { if (cur < 0) return; const char *e = strrchr(p, '.');
            if (e && !strcmp(e, ".c")) snprintf(cmd, sizeof cmd, "gdb -q /tmp/gada-run"); else snprintf(cmd, sizeof cmd, "gdb -q '%s'", p); }
        term_cmd(cmd);
    }
    else if (!strcmp(c, "Close tab") && cur >= 0) {
        if (docs[cur].dirty) do_save();
        t_free(&docs[cur].t); for (int i = 0; i < docs[cur].nundo; i++) t_free(&docs[cur].undo[i]);
        memmove(docs + cur, docs + cur + 1, (ndocs - cur - 1) * sizeof(Doc)); ndocs--; cur = ndocs ? (cur ? cur - 1 : 0) : -1;
    } else if (!strcmp(c, "Next tab") && ndocs) cur = (cur + 1) % ndocs;
    else if (!strcmp(c, "Quit")) {
        gdir(); FILE *f = fopen(gpath("session"), "w"); for (int i = 0; f && i < ndocs; i++) fprintf(f, "%s\n", docs[i].path); if (f) fclose(f);
        for (int i = 0; i < ndocs; i++) if (docs[i].dirty) save(&docs[i]);
        terms_save(); for (int i = 0; i < nterm; i++) if (terms[i].pid > 0) kill(terms[i].pid, SIGHUP);
        SDL_Quit(); exit(0); }
}
static void answer_prompt(void) {
    char k = prompt_kind; prompt_kind = 0;
    if (k == 'g' && cur >= 0) { int n = atoi(prompt) - 1; if (n >= 0 && n < docs[cur].t.n) { docs[cur].cy = n; docs[cur].cx = 0; } }
    else if (k == 'f' && cur >= 0) {
        Doc *d = &docs[cur];
        for (int i = 1; i <= d->t.n; i++) { int y = (d->cy + i) % d->t.n; char *h = strstr(d->t.l[y], prompt); if (h) { d->cy = y; d->cx = h - d->t.l[y]; return; } }
        say("Not found.");
    } else if (k == 'o' || k == 'n') { char p[2100]; if (prompt[0] == '/') snprintf(p, sizeof p, "%s", prompt); else snprintf(p, sizeof p, "%s/%s", cwd, prompt); open_file(p); area = A_CODE; }
    else if (k == 's') { snprintf(search_word, sizeof search_word, "%s", prompt); for (char *c = search_word; *c; c++) if (*c == '\'') *c = ' '; sidetab = 1; side_load(); area = A_SIDE; }
    else if (k == 'c') { for (char *c = prompt; *c; c++) if (*c == '\'') *c = ' ';
        char cmd[1400]; snprintf(cmd, sizeof cmd, "cd '%s' && git add -A && git commit -m '%s'", cwd, prompt); term_cmd(cmd); sidetab = 2; side_load(); }
    else if (k == 'N') { Term *t = T(); if (t && *prompt) snprintf(t->name, sizeof t->name, "%s", prompt); }
    else if (k == 'G') { snprintf(tsearch, sizeof tsearch, "%s", prompt); tsearch_hit = -1; if (T()) search_next(T(), -1); }
    else if (k == 'S') spell_cast(prompt);
    else if (k == 'R') play_open(prompt);
    else if (k == 'p') { for (int i = 0; CMDS[i]; i++) if (strcasestr(CMDS[i], prompt)) { run_cmd(CMDS[i]); return; } say("No such command."); }
}

static void become_me(void) {                         /* the screen is open: from now on, you, not admin */
    const char *u = getenv("DOAS_USER"); if (!u || getuid() != 0) return;
    struct passwd *pw = getpwnam(u); if (!pw) return;
    if (initgroups(u, pw->pw_gid) || setgid(pw->pw_gid) || setuid(pw->pw_uid)) { fprintf(stderr, "gada: couldn't become %s\n", u); exit(1); }
    setenv("HOME", pw->pw_dir, 1); setenv("USER", u, 1); setenv("PATH", "/usr/local/bin:/usr/bin:/bin:" PACK "/bin", 1);
}

int main(int argc, char **argv) {
    if (argc > 2 && !strcmp(argv[1], "--hindi")) {      /* gada --hindi WORD: the phonetic Hindi of a word (Alt+H's way) */
        char h[512]; ph_hindi(argv[2], h, sizeof h); printf("%s\n", h); return 0; }
    setenv("GIT_EXEC_PATH", PACK "/libexec/git-core", 1); setenv("GIT_PAGER", "cat", 1);
    if (!SDL_Init(SDL_INIT_VIDEO)) { fprintf(stderr, "gada: can't open the screen: %s\n", SDL_GetError()); return 1; }
    win = SDL_CreateWindow("GADA", 0, 0, SDL_WINDOW_FULLSCREEN); ren = win ? SDL_CreateRenderer(win, NULL) : NULL;
    if (!ren) { fprintf(stderr, "gada: can't draw: %s\n", SDL_GetError()); return 1; }
    become_me();
    SDL_SetRenderVSync(ren, 1); SDL_GetWindowSizeInPixels(win, &W, &H);
    font_load(H / (float)gseti("gada_letters_per_height", 46)); L_init(ren, FONT_LATIN, FONT_DEVA);
    {   /* the look from the settings: Negative, and the animation level (letters' aura and writhe) */
        FILE *f = fopen("/etc/golem/settings.conf", "r"); char l[160];
        L_fx.level = 2;
        while (f && fgets(l, sizeof l, f)) {
            if (!strncmp(l, "face=black-on-white", 19)) negative = 1;  /* fixed: the length of the word it compares or skips */
            if (!strncmp(l, "animations=", 11)) L_fx.level = strstr(l, "ultra") ? 0 : !strncmp(l + 11, "light", 5) ? 1 : strstr(l, "full") ? 3 : 2;  /* fixed: the length of the word it compares or skips */
        }
        if (f) fclose(f);
    }
    { const char *c = gset("gada_crt", "soft"); crt = !strcmp(c, "off") ? 0 : !strcmp(c, "strong") ? 2 : 1; }   /* the CRT screen, on from the start */
    if (!getcwd(cwd, sizeof cwd) || access(cwd, R_OK)) snprintf(cwd, sizeof cwd, "%s", getenv("HOME") ? getenv("HOME") : "/");
    for (int i = 1; i < argc; i++) { if (!strcmp(argv[i], "--terminal")) { fullterm = 1; continue; } char p[2100]; if (argv[i][0] == '/') snprintf(p, sizeof p, "%s", argv[i]); else snprintf(p, sizeof p, "%s/%s", cwd, argv[i]); open_file(p); }
    side_load(); hist_load(); SDL_StartTextInput(win);
    fprintf(stderr, "gada: ready (%s)\n", SDL_GetRendererName(ren));
    Uint64 key_at = 0; int shown = 0;
    for (;;) {
        int locked = !access("/run/golem/locked", F_OK);   /* the lock screen is up: show nothing, take no keys (they're the password); the terminal keeps running */
        SDL_Event e; int got = SDL_WaitEventTimeout(&e, 100);  /* fixed: how often the screen wakes to check for work */
        if (locked) while (got) got = SDL_PollEvent(&e);
        while (got) {
            if (e.type == SDL_EVENT_QUIT) run_cmd("Quit");
            else if (e.type == SDL_EVENT_TEXT_INPUT) {
                if (SDL_GetModState() & SDL_KMOD_CTRL) ;          /* (a Ctrl key with Shift can also send its letter: never typed) */
                else if (swallow) swallow = 0;
                else if (prompt_kind) { if (strlen(prompt) + strlen(e.text.text) < sizeof prompt - 1) strcat(prompt, e.text.text); }
                else if (area == A_DRAWER || fullterm) { if (!note_on) type_text(e.text.text); }
                else if (area == A_PANEL && curp >= 0) { Panel *p = &panels[curp]; if (strlen(p->input) + strlen(e.text.text) < sizeof p->input - 1) strcat(p->input, e.text.text); }
                else if (area == A_CODE && cur >= 0 && !(SDL_GetModState() & (SDL_KMOD_CTRL | SDL_KMOD_ALT))) { ins_text(&docs[cur], e.text.text); suggest(&docs[cur]); }
            } else if ((e.type == SDL_EVENT_MOUSE_WHEEL || e.type == SDL_EVENT_MOUSE_BUTTON_DOWN || e.type == SDL_EVENT_MOUSE_BUTTON_UP || e.type == SDL_EVENT_MOUSE_MOTION)
                       && (area == A_DRAWER || fullterm)) { term_mouse(&e, tx0, ty0);
            } else if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && npanel && e.button.x >= px0 && e.button.x < px0 + pww && e.button.y >= py0 && e.button.y < py0 + phh) {
                area = A_PANEL; char l[64]; snprintf(l, sizeof l, "click %d %d", (int)(e.button.x - px0), (int)(e.button.y - py0)); panel_note(&panels[curp], l);
            } else if (e.type == SDL_EVENT_KEY_DOWN) {
                if (!key_at) key_at = e.key.timestamp;
                SDL_Keycode k = e.key.key; SDL_Keymod m = e.key.mod; int ctrl = m & SDL_KMOD_CTRL, alt = m & SDL_KMOD_ALT, shift = m & SDL_KMOD_SHIFT;
                Doc *d = cur >= 0 ? &docs[cur] : NULL;
                if (help_on && (k == SDLK_ESCAPE || k == SDLK_F1)) help_on = 0;
                else if (nsug && d && area == A_CODE && (k == SDLK_TAB || k == SDLK_RETURN || k == SDLK_UP || k == SDLK_DOWN || k == SDLK_ESCAPE)) {
                    if (k == SDLK_UP) sug_sel = sug_sel ? sug_sel - 1 : nsug - 1; else if (k == SDLK_DOWN) sug_sel = (sug_sel + 1) % nsug;
                    else if (k == SDLK_ESCAPE || (k == SDLK_RETURN && !sug_fix)) { nsug = 0; if (k == SDLK_RETURN) ins_text(d, "\n"); }
                    else sug_take(d);
                } else if (!d && !fullterm && area == A_CODE && !prompt_kind && !ctrl && !alt && ((k >= SDLK_1 && k <= SDLK_9) || k == SDLK_R || k == SDLK_N || k == SDLK_O || k == SDLK_B || k == SDLK_T || k == SDLK_Q)) {
                    swallow = 1;                                       /* the dashboard: one letter each */
                    if (k >= SDLK_1 && k <= SDLK_9) { if (k - SDLK_1 < ndash) open_file(dash[k - SDLK_1]); }
                    else if (k == SDLK_R) { char l[12][512]; int c = list_read("session", l, 12); for (int i = 0; i < c; i++) open_file(l[i]); if (!c) say("No last session yet."); }  /* fixed: the font picture's size and its letters (the printable ones, 32 to 127) */
                    else if (k == SDLK_N) { prompt_kind = 'n'; prompt[0] = 0; } else if (k == SDLK_O) { prompt_kind = 'o'; prompt[0] = 0; }
                    else if (k == SDLK_B) { side_on = 1; sidetab = 0; side_load(); area = A_SIDE; } else if (k == SDLK_T) { drawer_on = 1; area = A_DRAWER; }
                    else run_cmd("Quit");
                }
                else if (alt && k == SDLK_P && d) { list_put("pinned", d->path, 0, 9); dash_load(); say(npinned && !strcmp(dash[0], d->path) ? "Pinned to the dashboard." : "Unpinned."); }  /* fixed: the dashboard has keys 1 to 9, so it holds 9 pinned files */
                else if (alt && k == SDLK_PERIOD && d) spell_fixes(d);
                else if (k == SDLK_F8 && d) { spell_on = !spell_on; spell_check(d); say(spell_on ? "Spell check on (F8)." : "Spell check off."); }
                else if (note_on) term_key(k, ctrl, alt, shift);
                else if (prompt_kind) {
                    if (k == SDLK_RETURN) answer_prompt(); else if (k == SDLK_ESCAPE) prompt_kind = 0;
                    else if (k == SDLK_BACKSPACE && *prompt) prompt[strlen(prompt) - 1] = 0;
                } else if (ctrl && alt && npanel && (k == SDLK_LEFT || k == SDLK_RIGHT)) { panel_frac += k == SDLK_LEFT ? 0.05f : -0.05f; if (panel_frac < 0.15f) panel_frac = 0.15f; if (panel_frac > 0.7f) panel_frac = 0.7f; }  /* fixed: one press moves the panel's edge by 5% of the screen, and it stays between 15% and 70% */
                else if (ctrl && alt && npanel && k == SDLK_DOWN) panel_below = !panel_below;
                else if (ctrl && alt && npanel && k == SDLK_W) panel_close(curp);
                else if (ctrl && !alt && k == SDLK_K && !(area == A_DRAWER || fullterm)) run_cmd("Echo panel");
                else if (area == A_PANEL && !(alt && k == SDLK_LEFT) && !(ctrl && shift && k == SDLK_P)) panel_key(k, ctrl);
                else if (alt && k == SDLK_RIGHT && npanel && area == A_CODE) { area = A_PANEL; if (curp < 0) curp = 0; }
                else if (alt && k == SDLK_LEFT && area == A_PANEL) area = A_CODE;
                else if (ctrl && alt && k == SDLK_T) { if (!fullterm) { drawer_on = 1; area = A_DRAWER; } }
                else if ((area == A_DRAWER || fullterm) && !(ctrl && shift && (k == SDLK_P || k == SDLK_L)) && !(ctrl && !shift && k == SDLK_J && !fullterm)
                         && !(alt && !fullterm && (k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_UP || k == SDLK_DOWN)) && k != SDLK_F1)
                    term_key(k, ctrl, alt, shift);          /* in a terminal, the keys go to the shell (and termui's own) */
                else if (ctrl && k == SDLK_I) info_show(area == A_DRAWER || fullterm ? "terminal" : "gada");
                else if (ctrl && k == SDLK_Q) run_cmd("Quit");
                else if (ctrl && k == SDLK_S) do_save();
                else if (ctrl && shift && k == SDLK_P) { prompt_kind = 'p'; prompt[0] = 0; }
                else if (ctrl && k == SDLK_P) { prompt_kind = 'o'; prompt[0] = 0; }
                else if (ctrl && k == SDLK_G) run_cmd("Go to line");
                else if (ctrl && k == SDLK_F) run_cmd("Find in file");
                else if (ctrl && k == SDLK_B) side_on = !side_on;
                else if (ctrl && shift && k == SDLK_L) { crt = (crt + 1) % 3; say(crt == 0 ? "The CRT screen: off (Ctrl+Shift+L)" : crt == 1 ? "The CRT screen: soft" : "The CRT screen: strong"); }  /* fixed: three choices: off, soft, strong */
                else if (ctrl && k == SDLK_BACKSLASH) split = split >= 0 || ndocs < 2 ? -1 : (cur + 1) % ndocs;
                else if (ctrl && k == SDLK_J) { drawer_on = !drawer_on; area = drawer_on ? A_DRAWER : A_CODE; }
                else if (ctrl && k == SDLK_W) run_cmd("Close tab");
                else if (ctrl && k == SDLK_TAB) run_cmd("Next tab");
                else if (ctrl && k >= SDLK_1 && k <= SDLK_5) { side_on = 1; sidetab = k - SDLK_1; side_sel = 0; side_load(); area = A_SIDE; }
                else if (ctrl && k == SDLK_Z && d && d->nundo) { t_free(&d->t); d->t = d->undo[--d->nundo]; if (d->cy >= d->t.n) d->cy = d->t.n - 1; clampx(d); edited(d); }
                else if (k == SDLK_F1) help_on = 1;
                else if (shift && k == SDLK_F5) run_file_where();
                else if (k == SDLK_F5) run_file();
                else if (ctrl && k == SDLK_V && cur >= 0 && nclip) paste_into(&docs[cur], clip[0]);
                else if (alt && (k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_UP || k == SDLK_DOWN)) {
                    area = k == SDLK_LEFT ? A_SIDE : k == SDLK_DOWN ? (drawer_on ? A_DRAWER : area) : A_CODE;
                } else if (k == SDLK_ESCAPE && area != A_DRAWER) area = A_CODE;
                else if (0) {
                } else if (area == A_SIDE) {
                    if (k == SDLK_UP && side_sel) side_sel--; else if (k == SDLK_DOWN && side_sel < nside - 1) side_sel++;
                    else if (k == SDLK_RETURN && sidetab == 1 && side_sel == 0) { prompt_kind = 's'; prompt[0] = 0; }
                    else if (k == SDLK_RETURN && sidetab == 1 && nside) {          /* file:line:text -> open there */
                        char p[2100], *it = side_items[side_sel], *c1 = strchr(it, ':');
                        if (c1) { snprintf(p, sizeof p, "%s/%.*s", cwd, (int)(c1 - it), it); int ln = atoi(c1 + 1);
                            if (open_file(p) >= 0 && ln > 0 && ln <= docs[cur].t.n) { docs[cur].cy = ln - 1; docs[cur].cx = 0; } area = A_CODE; }
                    } else if (k == SDLK_RETURN && sidetab == 2 && nside) {
                        char *it = side_items[side_sel], cmd[1400];
                        if (!strncmp(it, "Enter: get", 10)) run_cmd("Get the helpers (Git, clangd, gdb)");  /* fixed: the length of the word it compares or skips */
                        else if (!strncmp(it, "Enter: make", 11)) { snprintf(cmd, sizeof cmd, "cd '%s' && git init", cwd); term_cmd(cmd); }  /* fixed: the length of the word it compares or skips */
                        else if (side_sel == 0) run_cmd("Git: commit"); else if (side_sel == 1) run_cmd("Git: push"); else if (side_sel == 2) run_cmd("Git: pull");
                        else if (strlen(it) > 3) { snprintf(cmd, sizeof cmd, "cd '%s' && git --no-pager diff -- '%s'", cwd, it + 3); term_cmd(cmd); }  /* fixed: the length of Git's status marks ("M  ") in front of a file name */
                    } else if (k == SDLK_RETURN && sidetab == 4 && nside) {  /* fixed: the sidebar list's size (memory, not a choice) */
                        char *it = side_items[side_sel], name[200];
                        if (side_sel == 0) run_cmd("Echo panel");
                        else if (side_sel == 1) { open_file("/usr/local/share/golem/extensions-guide.md"); area = A_CODE; }
                        else if (sscanf(it, "%199s", name) == 1 && *it != '(') {
                            if (strstr(it, "[on]")) panel_open(name, 0);
                            else { char c[300]; snprintf(c, sizeof c, "doas golem-ext on %s && echo 'Now Enter on it again in EXTEND (Ctrl+5).'", name); term_cmd(c); }
                        }
                    } else if (k == SDLK_RETURN && sidetab == 3 && nside) {  /* fixed: the sidebar list's size (memory, not a choice) */
                        if (side_sel == 0) run_file(); else if (cur >= 0) { docs[cur].cy = atoi(side_items[side_sel] + 1) - 1; docs[cur].cx = 0; area = A_CODE; }
                    } else if (k == SDLK_RETURN && sidetab == 0 && nside) {
                        char *it = side_items[side_sel]; char p[2100];
                        if (!strcmp(it, "../")) { char *s = strrchr(cwd, '/'); if (s && s != cwd) *s = 0; else snprintf(cwd, sizeof cwd, "/"); side_load(); side_sel = 0; }
                        else if (it[strlen(it) - 1] == '/') { snprintf(p, sizeof p, "%s/%.*s", strcmp(cwd, "/") ? cwd : "", (int)strlen(it) - 1, it); snprintf(cwd, sizeof cwd, "%s", p); side_load(); side_sel = 0; }
                        else { snprintf(p, sizeof p, "%s/%s", cwd, it); open_file(p); area = A_CODE; }
                    }
                } else if (d) {
                    if (k != SDLK_BACKSPACE) nsug = 0;
                    if (k == SDLK_RETURN) ins_text(d, "\n");
                    else if (k == SDLK_BACKSPACE) backspace(d);
                    else if (k == SDLK_TAB) ins_text(d, "    ");
                    else if (k == SDLK_DELETE) { if (d->cx < (int)strlen(d->t.l[d->cy]) || d->cy < d->t.n - 1) { d->cx++; if (d->cx > (int)strlen(d->t.l[d->cy])) { d->cy++; d->cx = 0; } backspace(d); } }
                    else if (k == SDLK_UP && d->cy) { d->cy--; clampx(d); } else if (k == SDLK_DOWN && d->cy < d->t.n - 1) { d->cy++; clampx(d); }
                    else if (k == SDLK_LEFT) { if (d->cx) d->cx--; else if (d->cy) { d->cy--; d->cx = strlen(d->t.l[d->cy]); } }
                    else if (k == SDLK_RIGHT) { if (d->cx < (int)strlen(d->t.l[d->cy])) d->cx++; else if (d->cy < d->t.n - 1) { d->cy++; d->cx = 0; } }
                    else if (k == SDLK_HOME) d->cx = 0; else if (k == SDLK_END) d->cx = strlen(d->t.l[d->cy]);
                    else if (k == SDLK_PAGEUP) { int pg = gseti("gada_page_lines", 30); d->cy = d->cy > pg ? d->cy - pg : 0; clampx(d); }
                    else if (k == SDLK_PAGEDOWN) { int pg = gseti("gada_page_lines", 30); d->cy = d->cy + pg < d->t.n ? d->cy + pg : d->t.n - 1; clampx(d); }
                }
            }
            got = SDL_PollEvent(&e);
        }
        if ((drawer_on || fullterm) && !nterm) { if (fullterm) terms_restore(); else term_new(cwd, "shell"); }
        terms_tick(); panels_tick();
        { static Uint64 sent; static int sent_doc = -2; Uint64 ed = cur >= 0 ? docs[cur].edited : 0;      /* notes to panels: the open file */
          if (npanel && (cur != sent_doc || (ed > sent && SDL_GetTicks() - ed > 800))) { sent = SDL_GetTicks(); sent_doc = cur; panels_file_changed(); } }  /* fixed: a panel hears about the file 0.8 s after you stop typing (not at every key) */
        if (!access("/tmp/gada-type-now", F_OK)) {        /* (tests: type this into the terminal, as if by keys; a new line = Enter) */
            FILE *f = fopen("/tmp/gada-type-now", "r"); char b[2048]; size_t n = f ? fread(b, 1, sizeof b - 1, f) : 0; if (f) fclose(f); b[n] = 0; unlink("/tmp/gada-type-now");
            if (!nterm) term_new(cwd, "shell");
            for (char *p = b, *nl; *p; p = nl + 1) { nl = strchr(p, '\n'); if (nl) *nl = 0; type_text(p); usleep(150000); terms_tick(); if (!nl) break; enter_key(T()); usleep(150000); terms_tick(); }  /* fixed: a short pause for the screen or a helper to catch up */
        }
        if (!access("/tmp/gada-paste-now", F_OK) && cur >= 0) {   /* (tests: paste this into the open file, as Ctrl+V would) */
            FILE *f = fopen("/tmp/gada-paste-now", "r"); char b[4096]; size_t n = f ? fread(b, 1, sizeof b - 1, f) : 0; if (f) fclose(f); b[n] = 0; unlink("/tmp/gada-paste-now");
            clip_add(b); paste_into(&docs[cur], clip[0]); }
        if (!access("/tmp/gada-shot-now", F_OK)) { unlink("/tmp/gada-shot-now"); draw(); SDL_Surface *sf = SDL_RenderReadPixels(ren, NULL); if (sf) { SDL_SaveBMP(sf, "/tmp/gada-shot.bmp"); SDL_DestroySurface(sf); } }
        if (!access("/run/golem/want-terminal", F_OK) && !unlink("/run/golem/want-terminal") && !fullterm) { drawer_on = 1; area = A_DRAWER; }
        for (int i = 0; i < ndocs; i++) if (docs[i].dirty && SDL_GetTicks() - docs[i].edited > (Uint64)gseti("gada_autosave_ms", 2000)) { if (save(&docs[i])) strike_at = SDL_GetTicks(); }
        { static Uint64 tsaved; if (nterm && SDL_GetTicks() - tsaved > (Uint64)gseti("gada_terms_save_ms", 3000)) { terms_save(); tsaved = SDL_GetTicks(); } }   /* (tabs' folders kept even after a crash or power cut) */
        if (!access("/tmp/gada-dump-now", F_OK)) { dump = fopen("/tmp/gada-drawn.txt", "w"); unlink("/tmp/gada-dump-now"); }
        if (locked) { SDL_SetRenderDrawColor(ren, 0, 0, 0, 255); SDL_RenderClear(ren); } else if (crt_begin()) { draw(); crt_end(); } else draw();  /* fixed: black (the lock hides everything) */
        SDL_RenderPresent(ren);
        if (!shown) { sp_log("open-gada", sp_now() - sp_born()); shown = 1; }
        if (key_at) { sp_log("key-gada", (SDL_GetTicksNS() - key_at) / 1e6); key_at = 0; }
        if (dump) { fprintf(dump, "screen %dx%d\n", W, H); fclose(dump); dump = NULL; }
    }
}
