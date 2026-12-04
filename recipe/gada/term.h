/* term.h: GADA's own terminal engine (the Council, 3 Dec evening: keep it, improve it, never replace it).
 * No drawing here (that's gada.c), so it can be tested on its own (tests/term-test.c).
 *   - a screen of cells (each holds one letter, or a joined Devanagari cluster), long scroll-back, the
 *     second screen full-screen programs use (vi, top), scroll regions, the usual xterm codes, mouse
 *   - command blocks from the shell's invisible marks (OSC 133: A prompt, B command, C output, D;result):
 *     exact start, end and result of every command; its folder (OSC 7), how long it took, its memory
 *   - recording (every byte with its time), so a session can be played back
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>
/* fixed-numbers: the terminal's control codes and text-encoding maths below are the VT100/xterm and UTF-8 standards, not choices (the terminal's own choices are settings: scrollback, history, suggestions) */

#define T_MAXC 400
typedef struct { char s[16]; uint8_t a; } Cell;           /* a: 1 bold, 2 inverse, 4 dim, 8 underline */
typedef struct { Cell c[T_MAXC]; int n; } Line;
typedef struct {
    long prompt, cmd, out, end;    /* line numbers (counted from the first line ever) */
    int cmd_col, code, done, folded; double secs; long mem_kb; char text[512], cwd[512]; struct timespec t0;
} Block;
typedef struct {
    int rows, cols, fd; pid_t pid; char name[48], cwd[1024];
    Line *hist; long hcap, hn, hfirst;                    /* scroll-back: lines that left the top */
    Line *scr, *alt, *main_scr; int alt_on;               /* the screen (and the full-screen programs' one) */
    int cy, cx, sy, sx, top, bot, attr, wrapnext, mouse, sgr_mouse, paste, cur_hidden, app_keys;
    int esc; char buf[512]; int bn; char u8[8]; int u8n, u8need;
    Block *blk; int nblk, capblk; int at_prompt;           /* at_prompt: between B and C */
    long view;                                             /* how far scrolled back (lines), 0 = live */
    FILE *rec; struct timespec rec_t0;
    int dirty;
} Term;

static long t_lines(Term *t) { return t->hfirst + t->hn + (t->alt_on ? 0 : t->rows); }   /* (counting) */
static long t_abs(Term *t, int y) { return t->hfirst + t->hn + y; }                         /* a screen row, as a line number */
static Line *t_line(Term *t, long n) {                     /* any line by number: scroll-back or screen */
    long base = t->hfirst + t->hn;
    if (n >= base && n < base + t->rows) return &t->scr[n - base];
    if (n >= t->hfirst && n < base) return &t->hist[n - t->hfirst];
    return NULL;
}
static void t_clear_line(Line *l, int a) { for (int i = 0; i < T_MAXC; i++) { l->c[i].s[0] = ' '; l->c[i].s[1] = 0; l->c[i].a = a; } l->n = 0; }
static void t_init(Term *t, int rows, int cols, long scrollback) {
    memset(t, 0, sizeof *t); t->rows = rows; t->cols = cols > T_MAXC ? T_MAXC : cols; t->fd = -1;
    t->hcap = scrollback < 100 ? 100 : scrollback; t->hist = calloc(t->hcap, sizeof(Line));  /* fixed: a buffer or list size (memory, not a choice) */
    t->scr = calloc(rows, sizeof(Line)); t->alt = calloc(rows, sizeof(Line)); t->main_scr = t->scr;
    for (int i = 0; i < rows; i++) { t_clear_line(&t->scr[i], 0); t_clear_line(&t->alt[i], 0); }
    t->bot = rows - 1;
}
static void t_push_hist(Term *t, Line *l) {                /* a line leaves the top: into the scroll-back */
    if (t->hn == t->hcap) { memmove(t->hist, t->hist + 1, (t->hcap - 1) * sizeof(Line)); t->hn--; t->hfirst++; }
    t->hist[t->hn++] = *l;
}
static void t_scroll_up(Term *t, int top, int bot, int n) {
    Line *S = t->scr;
    for (int k = 0; k < n; k++) {
        if (top == 0 && !t->alt_on && bot == t->rows - 1) t_push_hist(t, &S[0]);
        memmove(&S[top], &S[top + 1], (bot - top) * sizeof(Line)); t_clear_line(&S[bot], 0);
    }
}
static void t_scroll_down(Term *t, int top, int bot, int n) {
    for (int k = 0; k < n; k++) { memmove(&t->scr[top + 1], &t->scr[top], (bot - top) * sizeof(Line)); t_clear_line(&t->scr[top], 0); }
}
static void t_newline(Term *t) { if (t->cy == t->bot) t_scroll_up(t, t->top, t->bot, 1); else if (t->cy < t->rows - 1) t->cy++; }

static Block *t_block(Term *t) { return t->nblk ? &t->blk[t->nblk - 1] : NULL; }
static void t_mark(Term *t, const char *m) {               /* the shell's invisible marks */
    if (m[0] == 'A') {
        if (t->nblk == t->capblk) { t->capblk = t->capblk ? t->capblk * 2 : 64; t->blk = realloc(t->blk, t->capblk * sizeof(Block)); }  /* fixed: a buffer or list size (memory, not a choice) */
        Block *b = &t->blk[t->nblk++]; memset(b, 0, sizeof *b); b->prompt = t_abs(t, t->cy); b->cmd = b->out = b->end = -1; b->code = -1;
        snprintf(b->cwd, sizeof b->cwd, "%s", t->cwd); t->at_prompt = 0;
    } else if (m[0] == 'B' && t_block(t)) { t_block(t)->cmd = t_abs(t, t->cy); t_block(t)->cmd_col = t->cx; t->at_prompt = 1; }
    else if (m[0] == 'C' && t_block(t)) {
        Block *b = t_block(t); b->out = t_abs(t, t->cy); t->at_prompt = 0; clock_gettime(CLOCK_MONOTONIC, &b->t0);
        if (b->cmd >= 0) {                                 /* what was typed: the screen from the mark to the line's end */
            int k = 0; for (long n = b->cmd; n < b->out && k < 500; n++) { Line *l = t_line(t, n); if (!l) break;
                for (int x = n == b->cmd ? b->cmd_col : 0; x < t->cols && k < 500; x++) { const char *s = l->c[x].s; while (*s && k < 500) b->text[k++] = *s++; } }
            while (k && b->text[k-1] == ' ') k--; b->text[k] = 0;
        }
    } else if (m[0] == 'D' && t_block(t)) {
        Block *b = t_block(t); if (b->out < 0 || b->done) return;
        b->end = t_abs(t, t->cy); b->code = m[1] == ';' ? atoi(m + 2) : 0; b->done = 1;
        struct timespec now; clock_gettime(CLOCK_MONOTONIC, &now); b->secs = (now.tv_sec - b->t0.tv_sec) + (now.tv_nsec - b->t0.tv_nsec) / 1e9;
    }
}
static void t_osc(Term *t) {
    t->buf[t->bn] = 0;
    if (!strncmp(t->buf, "133;", 4)) t_mark(t, t->buf + 4);  /* fixed: the length of the word it compares or skips */
    else if (!strncmp(t->buf, "7;", 2)) { const char *p = t->buf + 2; if (!strncmp(p, "file://", 7)) { p += 7; p = strchr(p, '/'); } if (p) snprintf(t->cwd, sizeof t->cwd, "%s", p); }  /* fixed: the length of the word it compares or skips */
}
static void t_put(Term *t, const char *u8, int combining) {
    Line *l = &t->scr[t->cy];
    if (combining) {                                       /* a Devanagari sign: joins the letter before it */
        int x = t->cx > 0 ? t->cx - 1 : 0; if (t->wrapnext) x = t->cols - 1;
        size_t k = strlen(l->c[x].s); if (k + strlen(u8) < sizeof l->c[x].s) strcat(l->c[x].s, u8);
        return;
    }
    if (t->wrapnext) { t->cx = 0; t_newline(t); l = &t->scr[t->cy]; t->wrapnext = 0; }
    snprintf(l->c[t->cx].s, sizeof l->c[t->cx].s, "%s", u8); l->c[t->cx].a = t->attr;
    if (t->cx + 1 > l->n) l->n = t->cx + 1;
    if (t->cx == t->cols - 1) t->wrapnext = 1; else t->cx++;
}
static int t_combining(uint32_t c) { return (c >= 0x900 && c <= 0x903) || (c >= 0x93A && c <= 0x94F && c != 0x93D) || (c >= 0x951 && c <= 0x957) || c == 0x962 || c == 0x963 || c == 0x200C || c == 0x200D; }
static void t_csi(Term *t, char f) {
    int p[16] = {0}, np = 0, priv = 0; char *s = t->buf;
    if (*s == '?' || *s == '>' || *s == '=') { priv = *s; s++; }
    while (*s && np < 16) { p[np] = atoi(s); np++; while (*s >= '0' && *s <= '9') s++; if (*s == ';' || *s == ':') s++; else break; }
    int a = np && p[0] ? p[0] : 1; Line *S = t->scr;
    switch (f) {
    case 'A': t->cy = t->cy - a < 0 ? 0 : t->cy - a; break;
    case 'B': case 'e': t->cy = t->cy + a >= t->rows ? t->rows - 1 : t->cy + a; break;
    case 'C': case 'a': t->cx = t->cx + a >= t->cols ? t->cols - 1 : t->cx + a; break;
    case 'D': t->cx = t->cx - a < 0 ? 0 : t->cx - a; break;
    case 'E': t->cx = 0; t->cy = t->cy + a >= t->rows ? t->rows - 1 : t->cy + a; break;
    case 'F': t->cx = 0; t->cy = t->cy - a < 0 ? 0 : t->cy - a; break;
    case 'G': case '`': t->cx = a - 1 >= t->cols ? t->cols - 1 : a - 1; break;
    case 'd': t->cy = a - 1 >= t->rows ? t->rows - 1 : a - 1; break;
    case 'H': case 'f': t->cy = (np && p[0] ? p[0] : 1) - 1; t->cx = (np > 1 && p[1] ? p[1] : 1) - 1;
        if (t->cy >= t->rows) t->cy = t->rows - 1; if (t->cx >= t->cols) t->cx = t->cols - 1; break;
    case 'J': {
        int m = np ? p[0] : 0;
        if (m == 0) { for (int x = t->cx; x < T_MAXC; x++) { S[t->cy].c[x].s[0] = ' '; S[t->cy].c[x].s[1] = 0; S[t->cy].c[x].a = 0; } for (int y = t->cy + 1; y < t->rows; y++) t_clear_line(&S[y], 0); }
        else if (m == 1) { for (int y = 0; y < t->cy; y++) t_clear_line(&S[y], 0); for (int x = 0; x <= t->cx; x++) { S[t->cy].c[x].s[0] = ' '; S[t->cy].c[x].s[1] = 0; } }
        else for (int y = 0; y < t->rows; y++) t_clear_line(&S[y], 0);
        break; }
    case 'K': { int m = np ? p[0] : 0, x0 = m == 0 ? t->cx : 0, x1 = m == 1 ? t->cx + 1 : T_MAXC;
        for (int x = x0; x < x1; x++) { S[t->cy].c[x].s[0] = ' '; S[t->cy].c[x].s[1] = 0; S[t->cy].c[x].a = 0; }
        if (m != 1 && S[t->cy].n > t->cx) S[t->cy].n = t->cx; break; }
    case 'X': for (int x = t->cx; x < t->cx + a && x < T_MAXC; x++) { S[t->cy].c[x].s[0] = ' '; S[t->cy].c[x].s[1] = 0; } break;
    case 'P': { Line *l = &S[t->cy]; int n = a; if (t->cx + n > T_MAXC) n = T_MAXC - t->cx;
        memmove(&l->c[t->cx], &l->c[t->cx + n], (T_MAXC - t->cx - n) * sizeof(Cell));
        for (int x = T_MAXC - n; x < T_MAXC; x++) { l->c[x].s[0] = ' '; l->c[x].s[1] = 0; l->c[x].a = 0; } break; }
    case '@': { Line *l = &S[t->cy]; int n = a; if (t->cx + n > T_MAXC) n = T_MAXC - t->cx;
        memmove(&l->c[t->cx + n], &l->c[t->cx], (T_MAXC - t->cx - n) * sizeof(Cell));
        for (int x = t->cx; x < t->cx + n; x++) { l->c[x].s[0] = ' '; l->c[x].s[1] = 0; } break; }
    case 'L': if (t->cy >= t->top && t->cy <= t->bot) t_scroll_down(t, t->cy, t->bot, a); break;
    case 'M': if (t->cy >= t->top && t->cy <= t->bot) { for (int k = 0; k < a; k++) { memmove(&S[t->cy], &S[t->cy + 1], (t->bot - t->cy) * sizeof(Line)); t_clear_line(&S[t->bot], 0); } } break;
    case 'S': t_scroll_up(t, t->top, t->bot, a); break;
    case 'T': t_scroll_down(t, t->top, t->bot, a); break;
    case 'r': t->top = np && p[0] ? p[0] - 1 : 0; t->bot = np > 1 && p[1] ? p[1] - 1 : t->rows - 1;
        if (t->bot >= t->rows) t->bot = t->rows - 1; if (t->top >= t->bot) { t->top = 0; t->bot = t->rows - 1; } t->cx = 0; t->cy = 0; break;
    case 's': t->sy = t->cy; t->sx = t->cx; break;
    case 'u': t->cy = t->sy; t->cx = t->sx; break;
    case 'm':
        if (!np) { t->attr = 0; break; }
        for (int i = 0; i < np; i++) {
            int v = p[i];
            if (v == 0) t->attr = 0; else if (v == 1) t->attr |= 1; else if (v == 2) t->attr |= 4; else if (v == 4) t->attr |= 8; else if (v == 7) t->attr |= 2;
            else if (v == 22) t->attr &= ~5; else if (v == 24) t->attr &= ~8; else if (v == 27) t->attr &= ~2;
            else if (v == 38 || v == 48) { i += (i + 1 < np && p[i+1] == 5) ? 2 : 4; }   /* colours: GOLEM is black and white */
        }
        break;
    case 'h': case 'l': {
        int on = f == 'h';
        for (int i = 0; i < (np ? np : 1); i++) {
            if (priv != '?') continue;
            switch (p[i]) {
            case 1: t->app_keys = on; break;
            case 25: t->cur_hidden = !on; break;
            case 1000: case 1002: case 1003: t->mouse = on ? p[i] : 0; break;
            case 1006: t->sgr_mouse = on; break;
            case 2004: t->paste = on; break;
            case 47: case 1047: case 1049:
                if (on && !t->alt_on) { if (p[i] == 1049) { t->sy = t->cy; t->sx = t->cx; } t->scr = t->alt; t->alt_on = 1; for (int y = 0; y < t->rows; y++) t_clear_line(&t->alt[y], 0); }
                else if (!on && t->alt_on) { t->scr = t->main_scr; t->alt_on = 0; if (p[i] == 1049) { t->cy = t->sy; t->cx = t->sx; } }
                break;
            }
        }
        break; }
    case 'n': if (np && p[0] == 6) { char r[32]; int k = snprintf(r, sizeof r, "\033[%d;%dR", t->cy + 1, t->cx + 1); if (write(t->fd, r, k) < 0) {} } break;
    case 'c': if (!priv) { if (write(t->fd, "\033[?62;22c", 9) < 0) {} } break;
    }
}
/* Everything the programs write comes through here, byte by byte. */
static void t_feed(Term *t, const char *data, int n) {
    if (t->rec) { struct timespec now; clock_gettime(CLOCK_MONOTONIC, &now);
        fprintf(t->rec, "%.3f %d\n", (now.tv_sec - t->rec_t0.tv_sec) + (now.tv_nsec - t->rec_t0.tv_nsec) / 1e9, n); fwrite(data, 1, n, t->rec); fputc('\n', t->rec); }
    t->dirty = 1;
    for (int i = 0; i < n; i++) {
        unsigned char c = data[i];
        if (t->esc == 1) {                                 /* after ESC */
            if (c == '[') { t->esc = 2; t->bn = 0; } else if (c == ']') { t->esc = 3; t->bn = 0; }
            else if (c == 'P' || c == '_' || c == '^') { t->esc = 5; }   /* (strings we don't use) */
            else if (c == '(' || c == ')' || c == '#' || c == '%') t->esc = 6;
            else { t->esc = 0;
                if (c == '7') { t->sy = t->cy; t->sx = t->cx; } else if (c == '8') { t->cy = t->sy; t->cx = t->sx; }
                else if (c == 'M') { if (t->cy == t->top) t_scroll_down(t, t->top, t->bot, 1); else if (t->cy) t->cy--; }
                else if (c == 'D') t_newline(t); else if (c == 'E') { t->cx = 0; t_newline(t); }
                else if (c == 'c') { for (int y = 0; y < t->rows; y++) t_clear_line(&t->scr[y], 0); t->cy = t->cx = 0; t->attr = 0; t->top = 0; t->bot = t->rows - 1; }
                else if (c == '=') t->app_keys = 1; else if (c == '>') t->app_keys = 0;
            }
            continue;
        }
        if (t->esc == 6) { t->esc = 0; continue; }
        if (t->esc == 2) {                                 /* CSI ... final */
            if (c >= 0x40 && c <= 0x7e) { t->buf[t->bn] = 0; t_csi(t, c); t->esc = 0; }
            else if (t->bn < (int)sizeof t->buf - 1) t->buf[t->bn++] = c;
            continue;
        }
        if (t->esc == 3 || t->esc == 5) {                  /* OSC ... BEL or ESC \ */
            if (c == 7 || c == 0x9c) { if (t->esc == 3) t_osc(t); t->esc = 0; }
            else if (c == 27) { t->esc = t->esc == 3 ? 4 : 7; }
            else if (t->esc == 3 && t->bn < (int)sizeof t->buf - 1) t->buf[t->bn++] = c;
            continue;
        }
        if (t->esc == 4 || t->esc == 7) { if (t->esc == 4) t_osc(t); t->esc = 0; if (c != '\\') i--; continue; }
        if (t->u8need) {                                   /* the rest of a UTF-8 letter */
            if ((c & 0xC0) == 0x80) { t->u8[t->u8n++] = c; if (t->u8n == t->u8need) { t->u8[t->u8n] = 0; t->u8need = 0;
                const unsigned char *u = (unsigned char *)t->u8; uint32_t cp = t->u8n == 2 ? ((u[0] & 0x1F) << 6) | (u[1] & 0x3F)
                    : t->u8n == 3 ? ((u[0] & 0x0F) << 12) | ((u[1] & 0x3F) << 6) | (u[2] & 0x3F) : ((u[0] & 7) << 18) | ((u[1] & 0x3F) << 12) | ((u[2] & 0x3F) << 6) | (u[3] & 0x3F);
                t_put(t, t->u8, t_combining(cp)); } continue; }
            t->u8need = 0;
        }
        if (c >= 0xC0) { t->u8[0] = c; t->u8n = 1; t->u8need = c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : 2; continue; }
        switch (c) {
        case 27: t->esc = 1; break;
        case '\r': t->cx = 0; t->wrapnext = 0; break;
        case '\n': case 11: case 12: t_newline(t); t->wrapnext = 0; break;
        case '\b': if (t->cx) t->cx--; t->wrapnext = 0; break;
        case '\t': t->cx = (t->cx / 8 + 1) * 8; if (t->cx >= t->cols) t->cx = t->cols - 1; break;
        case 7: case 14: case 15: break;
        default: if (c >= 32 && c < 127) { char s[2] = {c, 0}; t_put(t, s, 0); } else if (c >= 0x80 && c < 0xC0) { t_put(t, "?", 0); }
        }
    }
}
static void t_resize(Term *t, int rows, int cols) {        /* keeps what fits; the programs are told */
    if (cols > T_MAXC) cols = T_MAXC; if (rows < 2) rows = 2; if (cols < 10) cols = 10;
    if (rows == t->rows && cols == t->cols) return;
    Line *n = calloc(rows, sizeof(Line)), *na = calloc(rows, sizeof(Line));
    for (int i = 0; i < rows; i++) { t_clear_line(&n[i], 0); t_clear_line(&na[i], 0); }
    int keep = t->cy + 1 > rows ? rows : t->cy + 1, from = t->cy + 1 - keep;
    for (int i = 0; i < from; i++) t_push_hist(t, &t->main_scr[i]);
    for (int i = 0; i < keep; i++) n[i] = t->main_scr[from + i];
    free(t->main_scr); free(t->alt); t->main_scr = n; t->alt = na; t->scr = t->alt_on ? na : n;
    t->cy -= from; t->rows = rows; t->cols = cols; t->top = 0; t->bot = rows - 1; if (t->cx >= cols) t->cx = cols - 1;
    struct winsize ws = {rows, cols, 0, 0}; if (t->fd >= 0) ioctl(t->fd, TIOCSWINSZ, &ws);
    t->dirty = 1;
}
/* The text of a line (for searching, copying, error words). */
static int t_text(Term *t, long n, char *out, int max) {
    Line *l = t_line(t, n); int k = 0; if (!l) { out[0] = 0; return 0; }
    for (int x = 0; x < t->cols && k < max - 16; x++) { const char *s = l->c[x].s; while (*s) out[k++] = *s++; }
    while (k && out[k-1] == ' ') k--; out[k] = 0; return k;
}
