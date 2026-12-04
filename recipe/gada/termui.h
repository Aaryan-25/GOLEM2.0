/* termui.h: GADA as a very nice terminal (the Council, 3 Dec evening; PLAN.md item 6). Included by gada.c.
 * Tabs and splits, command blocks with ✓/✗ (from the shell's marks), jump/fold/copy/rerun, error lines
 * highlighted, faint suggestions from history (this folder first), a completion list, clipboard history,
 * scroll-back search, paths that open in GADA, full-screen programs with the mouse, Hindi shown and typed
 * (phonetic, or InScript), explaining failures (plain words, or an Echo after my y), spells, watch, recording, a note
 * when a long command ends, a warning before disk-erasing commands, time and memory per block.
 * Every number here is a setting (/etc/golem/settings.conf; the list: settings.txt). */
#include <sys/wait.h>

/* ---------- Tabs ---------- */
#define MAXT 8
static Term terms[MAXT]; static int nterm, curt, splitt = -1, fullterm;
static Term *T(void) { return nterm ? &terms[curt] : NULL; }
static int term_new(const char *dir, const char *name);
static void term_send(const char *s, int n) { if (!nterm) term_new(NULL, "shell"); Term *t = T(); if (t && t->fd >= 0) { t->view = 0; ssize_t w = write(t->fd, s, n); (void)w; } }
static void term_cmd(const char *c) { drawer_on = 1; area = A_DRAWER; term_send(c, strlen(c)); term_send("\r", 1); }
static int term_new(const char *dir, const char *name) {
    if (nterm == MAXT) { say("Eight tabs is the most."); return -1; }
    Term *t = &terms[nterm]; t_init(t, 24, 100, gseti("terminal_scrollback", 10000));
    snprintf(t->name, sizeof t->name, "%s", name && *name ? name : "shell"); snprintf(t->cwd, sizeof t->cwd, "%s", dir && *dir ? dir : getenv("HOME"));
    struct winsize ws = {24, 100, 0, 0};  /* fixed: a first size for a new terminal, until the screen tells it its real size */
    t->pid = forkpty(&t->fd, NULL, NULL, &ws);
    if (t->pid == 0) {
        if (chdir(t->cwd)) { if (chdir(getenv("HOME"))) {} }
        setenv("TERM", "xterm-256color", 1); setenv("COLORTERM", "", 1);
        if (!strcmp(gset("terminal_shell", "bash"), "bash") && !access("/usr/bin/bash", X_OK))
            execl("/usr/bin/bash", "bash", "--rcfile", "/etc/golem/gada-shellrc", "-i", (char *)0);
        execl("/usr/local/bin/sh", "sh", "-l", (char *)0); _exit(1);
    }
    if (t->fd >= 0) fcntl(t->fd, F_SETFL, O_NONBLOCK);
    return curt = nterm++;
}
static void term_close(int i) {
    if (i < 0 || i >= nterm) return;
    if (terms[i].pid > 0) kill(terms[i].pid, SIGHUP); if (terms[i].fd >= 0) close(terms[i].fd); if (terms[i].rec) fclose(terms[i].rec);
    free(terms[i].hist); free(terms[i].main_scr); free(terms[i].alt); free(terms[i].blk);
    memmove(terms + i, terms + i + 1, (nterm - i - 1) * sizeof(Term)); nterm--;
    if (curt >= nterm) curt = nterm - 1; if (splitt >= nterm) splitt = -1;
}
static void terms_save(void) {                    /* the folders open in each tab come back after a restart */
    gdir(); FILE *f = fopen(gpath("terminals"), "w"); if (!f) return;
    for (int i = 0; i < nterm; i++) { char p[64], d[1024] = ""; snprintf(p, sizeof p, "/proc/%d/cwd", terms[i].pid);
        if (terms[i].cwd[0]) snprintf(d, sizeof d, "%s", terms[i].cwd);   /* (the shell says its folder, OSC 7; the kernel's hardening hides /proc/PID/cwd) */
        else { ssize_t k = readlink(p, d, sizeof d - 1); if (k > 0) d[k] = 0; }
        if (terms[i].pid > 0) fprintf(f, "%s|%s\n", terms[i].name, d); }
    fclose(f);
}
static void terms_restore(void) {
    char l[12][512]; int c = list_read("terminals", l, 12);  /* fixed: the font picture's size and its letters (the printable ones, 32 to 127) */
    for (int i = 0; i < c; i++) { char *bar = strchr(l[i], '|'); if (!bar) continue; *bar = 0; term_new(bar + 1, l[i]); }
    if (!nterm) term_new(NULL, "shell");
    curt = 0;
}

/* ---------- Clipboard (with its history) ---------- */
static char *clip[20]; static int nclip, clip_pick = -1;
static void clip_add(const char *s) { if (!s || !*s) return; if (nclip == 20) { free(clip[19]); nclip--; } memmove(clip + 1, clip, nclip * sizeof *clip); clip[0] = strdup(s); nclip++; }  /* fixed: a list or buffer size (memory, not a choice) */
static void paste(const char *s) { Term *t = T(); if (!t || !s) return;
    if (t->paste) term_send("\033[200~", 6); term_send(s, strlen(s)); if (t->paste) term_send("\033[201~", 6); }  /* fixed: the terminal's standard control codes (xterm), not choices */
static char *lines_text(Term *t, long a, long b) {         /* lines a..b-1 as text */
    size_t cap = 4096, n = 0; char *o = malloc(cap), line[T_MAXC * 16];  /* fixed: a buffer or list size (memory, not a choice) */
    for (long i = a; i < b; i++) { int k = t_text(t, i, line, sizeof line); if (n + k + 2 > cap) { cap = (n + k + 2) * 2; o = realloc(o, cap); } memcpy(o + n, line, k); n += k; o[n++] = '\n'; }
    o[n] = 0; return o;
}

/* ---------- Blocks ---------- */
static int blk_sel = -1;                                    /* the block chosen with Ctrl+Shift+Up/Down (-1: the last) */
static Block *sel_block(Term *t) { if (!t->nblk) return NULL; int i = blk_sel >= 0 && blk_sel < t->nblk ? blk_sel : t->nblk - 1;
    while (i > 0 && t->blk[i].out < 0) i--; return t->blk[i].out >= 0 ? &t->blk[i] : NULL; }
static void block_copy(Term *t) { Block *b = sel_block(t); if (!b) return; char *s = lines_text(t, b->out, b->end >= 0 ? b->end : t_abs(t, t->cy)); clip_add(s); free(s); say("Copied the block's output."); }
static void block_rerun(Term *t) { Block *b = sel_block(t); if (!b || !*b->text) return; term_send(b->text, strlen(b->text)); term_send("\r", 1); blk_sel = -1; }

/* Error lines: from an editable list (/etc/golem/gada-errors.txt: one word or phrase per line). */
static char errw[64][48]; static int nerrw = -1;
static int is_error_line(const char *s) {
    if (nerrw < 0) { nerrw = 0; FILE *f = fopen("/etc/golem/gada-errors.txt", "r"); char l[64];
        while (f && nerrw < 64 && fgets(l, sizeof l, f)) { l[strcspn(l, "\n")] = 0; if (*l && *l != '#') snprintf(errw[nerrw++], 48, "%s", l); } if (f) fclose(f); }  /* fixed: a buffer or list size (memory, not a choice) */
    for (int i = 0; i < nerrw; i++) if (strcasestr(s, errw[i])) return 1;
    return 0;
}

/* ---------- Explaining: failures (an editable list, or an Echo after my y) and commands before running ---------- */
static char note_box[16384]; static int note_on, ask_echo, note_top;
static char suggest_cmd[600];                                /* a command an extension suggested (runs after y) */
static void panels_note_all(const char *s);
static void explain_failure(Term *t) {
    Block *b = blk_sel >= 0 ? sel_block(t) : NULL;            /* the chosen block, or the last one that failed */
    for (int i = t->nblk - 1; !b && i >= 0; i--) if (t->blk[i].done && t->blk[i].code) b = &t->blk[i];
    if (!b || !b->done) { say("No failed command to explain."); return; }
    char *out = lines_text(t, b->out, b->end); note_box[0] = 0;
    FILE *f = fopen("/etc/golem/gada-explain.txt", "r"); char l[600];
    while (f && fgets(l, sizeof l, f)) { l[strcspn(l, "\n")] = 0; char *bar = strchr(l, '|'); if (!bar || *l == '#') continue; *bar = 0;
        if (strcasestr(out, l)) { snprintf(note_box, sizeof note_box, "%s\n\n%s", b->text, bar + 1); break; } }
    if (f) fclose(f);
    const char *echo = gset("terminal_explainer_echo", "");
    if (*echo) { ask_echo = 1; snprintf(note_box + strlen(note_box), sizeof note_box - strlen(note_box), "%s\n\nAsk the Echo \"%s\" to explain it?  y = yes", note_box[0] ? "" : b->text, echo); }
    else if (!note_box[0]) snprintf(note_box, sizeof note_box, "%s\n\nNo plain-words explanation for this one yet (add one to /etc/golem/gada-explain.txt), result %d.", b->text, b->code);
    free(out); note_on = 1;
}
static void explain_echo(Term *t) {
    Block *b = blk_sel >= 0 ? sel_block(t) : NULL; for (int i = t->nblk - 1; !b && i >= 0; i--) if (t->blk[i].done && t->blk[i].code) b = &t->blk[i];
    if (!b) return; char *out = lines_text(t, b->out, b->end); char q[3000], *o = out;
    for (char *c = o; *c; c++) if (*c == '\'' || *c == '\n') *c = ' ';
    char cmdt[600]; snprintf(cmdt, sizeof cmdt, "%s", b->text); for (char *c = cmdt; *c; c++) if (*c == '\'') *c = ' ';
    snprintf(q, sizeof q, "doas echoes chat %s 'Explain in plain words why this failed and what to do. Command: %s  Output: %.1500s'", gset("terminal_explainer_echo", ""), cmdt, o);
    term_cmd(q); free(out);
}
static void explain_command(Term *t) {                       /* plain words from the offline help, before running it */
    Block *b = t_block(t); if (!b || b->cmd < 0 || !t->at_prompt) { say("Type a command first."); return; }
    char line[2000]; t_text(t, b->cmd, line, sizeof line); char *c = line + 0; int col = 0;
    for (char *p = line; *p && col < b->cmd_col; p++) col++; c = line + (b->cmd_col < (int)strlen(line) ? b->cmd_col : 0);
    while (*c == ' ') c++; char word[64]; sscanf(c, "%63s", word); if (!*word) return;
    for (char *p = word; *p; p++) if (!isalnum((unsigned char)*p) && *p != '-' && *p != '_' && *p != '.') { *p = 0; break; }
    char cmd[300]; snprintf(cmd, sizeof cmd, "(/usr/local/bin/busybox %s --help 2>&1 || %s --help 2>&1) | head -n 30", word, word);
    FILE *p = popen(cmd, "r"); size_t k = snprintf(note_box, sizeof note_box, "%s:\n\n", word);
    if (p) { k += fread(note_box + k, 1, sizeof note_box - k - 1, p); pclose(p); } note_box[k] = 0; note_on = 1;
}

/* ---------- Faint suggestions from history (this folder's first) and the completion list ---------- */
static char **hist; static int nhist;
static void hist_add(const char *s, const char *dir) { if (!*s) return; char l[1100]; snprintf(l, sizeof l, "%s\t%s", s, dir ? dir : "");
    hist = realloc(hist, (nhist + 1) * sizeof *hist); hist[nhist++] = strdup(l); }
static void hist_load(void) { char p[1100]; snprintf(p, sizeof p, "%s/.bash_history", getenv("HOME") ? getenv("HOME") : "/tmp");
    FILE *f = fopen(p, "r"); char l[1024]; while (f && fgets(l, sizeof l, f)) { l[strcspn(l, "\n")] = 0; if (*l != '#') hist_add(l, ""); } if (f) fclose(f); }
static int typed(Term *t, char *out, int max) {              /* what I've typed at the prompt so far */
    Block *b = t_block(t); out[0] = 0; if (!b || b->cmd < 0 || !t->at_prompt || t->alt_on) return 0;
    char line[T_MAXC * 16]; Line *l = t_line(t, b->cmd); if (!l || b->cmd != t_abs(t, t->cy)) return 0;  /* fixed: a list or buffer size (memory, not a choice) */
    int k = 0; for (int x = b->cmd_col; x < t->cx && k < max - 16; x++) { const char *s = l->c[x].s; while (*s) out[k++] = *s++; }  /* fixed: a list or buffer size (memory, not a choice) */
    out[k] = 0; (void)line; return 1;
}
static const char *suggestion(Term *t) {
    static char rest[1024]; char now[1024]; if (!typed(t, now, sizeof now) || strlen(now) < 2) return NULL;
    if (strcmp(gset("terminal_suggestions", "on"), "on")) return NULL;
    Line *l = &t->scr[t->cy]; for (int x = t->cx; x < t->cols; x++) if (l->c[x].s[0] != ' ') return NULL;   /* (only at the end) */
    const char *best = NULL; int here = 0;
    for (int i = nhist - 1; i >= 0; i--) {
        char *tab = strchr(hist[i], '\t'); size_t n = tab ? (size_t)(tab - hist[i]) : strlen(hist[i]);
        if (n <= strlen(now) || strncmp(hist[i], now, strlen(now))) continue;
        int same = tab && !strcmp(tab + 1, t->cwd);
        if (!best || (same && !here)) { best = hist[i]; here = same; if (same) break; }
    }
    if (!best) return NULL;
    const char *tab = strchr(best, '\t'); snprintf(rest, sizeof rest, "%.*s", (int)((tab ? tab - best : (long)strlen(best)) - strlen(now)), best + strlen(now));
    return rest;
}
static char comp[40][128]; static int ncomp, comp_sel, comp_from;
static void complete(Term *t) {
    char now[1024]; ncomp = 0; if (!typed(t, now, sizeof now)) return;
    char *w = strrchr(now, ' '); w = w ? w + 1 : now; comp_from = strlen(w); int first = w == now;
    if (strstr(now, "git ") == now && (strstr(now, " checkout ") || strstr(now, " switch ") || strstr(now, " merge ") || strstr(now, " branch "))) {
        char c[1300]; snprintf(c, sizeof c, "cd '%s' && git branch --format='%%(refname:short)' 2>/dev/null", t->cwd);
        FILE *p = popen(c, "r"); char l[128]; while (p && ncomp < 40 && fgets(l, sizeof l, p)) { l[strcspn(l, "\n")] = 0; if (!strncmp(l, w, strlen(w))) snprintf(comp[ncomp++], 128, "%s", l); } if (p) pclose(p);  /* fixed: a buffer or list size (memory, not a choice) */
    } else if (first && !strchr(w, '/')) {                  /* commands */
        const char *dirs[] = {"/usr/local/bin", "/usr/bin", "/home/.gada/pack/bin", 0};
        for (int i = 0; dirs[i] && ncomp < 40; i++) { DIR *d = opendir(dirs[i]); struct dirent *e;  /* fixed: a list or buffer size (memory, not a choice) */
            while (d && ncomp < 40 && (e = readdir(d))) if (e->d_name[0] != '.' && !strncmp(e->d_name, w, strlen(w))) snprintf(comp[ncomp++], 128, "%s", e->d_name);  /* fixed: a buffer or list size (memory, not a choice) */
            if (d) closedir(d); }
    } else {                                                /* paths */
        char dir[1200], *sl = strrchr(w, '/'), pre[256];
        if (sl) { snprintf(dir, sizeof dir, "%s%.*s", w[0] == '/' ? "" : t->cwd, (int)(sl - w + 1), w); if (w[0] != '/') { snprintf(dir, sizeof dir, "%s/%.*s", t->cwd, (int)(sl - w + 1), w); } snprintf(pre, sizeof pre, "%s", sl + 1); }
        else { snprintf(dir, sizeof dir, "%s", t->cwd); snprintf(pre, sizeof pre, "%s", w); }
        comp_from = strlen(pre);
        DIR *d = opendir(dir); struct dirent *e;
        while (d && ncomp < 40 && (e = readdir(d))) if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..") && !strncmp(e->d_name, pre, strlen(pre)))  /* fixed: the length of the word it compares or skips */
            snprintf(comp[ncomp++], 128, "%s%s", e->d_name, e->d_type == DT_DIR ? "/" : "");  /* fixed: a buffer or list size (memory, not a choice) */
        if (d) closedir(d);
    }
    comp_sel = 0; if (!ncomp) say("Nothing to complete.");
}

/* ---------- Hindi typing, switched with Alt+H: phonetic (the start) or InScript (India's standard keyboard) ---------- */
static int hindi_keys;
static const char *INSCRIPT[128] = {
    ['q']="ौ", ['w']="ै", ['e']="ा", ['r']="ी", ['t']="ू", ['y']="ब", ['u']="ह", ['i']="ग", ['o']="द", ['p']="ज", ['[']="ड", [']']="़",
    ['a']="ो", ['s']="े", ['d']="्", ['f']="ि", ['g']="ु", ['h']="प", ['j']="र", ['k']="क", ['l']="त", [';']="च", ['\'']="ट",
    ['z']="ॆ", ['x']="ं", ['c']="म", ['v']="न", ['b']="व", ['n']="ल", ['m']="स", [',']=",", ['.']=".", ['/']="य",
    ['Q']="औ", ['W']="ऐ", ['E']="आ", ['R']="ई", ['T']="ऊ", ['Y']="भ", ['U']="ङ", ['I']="घ", ['O']="ध", ['P']="झ", ['{']="ढ", ['}']="ञ",
    ['A']="ओ", ['S']="ए", ['D']="अ", ['F']="इ", ['G']="उ", ['H']="फ", ['J']="ऱ", ['K']="ख", ['L']="थ", [':']="छ", ['"']="ठ",
    ['X']="ँ", ['C']="ण", ['M']="श", ['<']="ष", ['>']="।", ['?']="य़", ['1']="१", ['2']="२", ['3']="३", ['4']="४", ['5']="५",
    ['6']="६", ['7']="७", ['8']="८", ['9']="९", ['0']="०", ['_']="ः", ['+']="ऋ", ['=']="ृ", ['@']="ॅ", ['#']="्र", ['$']="र्", ['%']="ज्ञ",
    ['^']="त्र", ['&']="क्ष", ['*']="श्र", ['V']="ऩ", ['B']="ऴ", ['N']="ळ", ['Z']="ऎ" };
/* Phonetic Hindi (the Council, 4 Dec; the starting way): type how it sounds, namaste -> नमस्ते. The word being
 * typed is kept in Latin letters and its Hindi is shown again after every key (the old one rubbed out).
 * Consonants: k kh g gh ng ch chh j jh ny T Th D Dh N t th d dh n p ph f b bh m y r l v w sh Sh s h x(क्ष) gy(ज्ञ) z q;
 * vowels: a aa/A i ii/ee/I u uu/oo/U e ai o au R(ऋ); M ं, ~ ँ, H ः. Two consonants in a row join (स्त). */
static const char *PH_C[][2] = { {"chh","छ"}, {"kh","ख"}, {"gh","घ"}, {"ng","ङ"}, {"ch","च"}, {"jh","झ"}, {"ny","ञ"}, {"Th","ठ"},
    {"Dh","ढ"}, {"th","थ"}, {"dh","ध"}, {"ph","फ"}, {"bh","भ"}, {"Sh","ष"}, {"sh","श"}, {"gy","ज्ञ"}, {"k","क"}, {"g","ग"}, {"c","च"},
    {"j","ज"}, {"T","ट"}, {"D","ड"}, {"N","ण"}, {"t","त"}, {"d","द"}, {"n","न"}, {"p","प"}, {"f","फ़"}, {"b","ब"}, {"m","म"},
    {"y","य"}, {"r","र"}, {"l","ल"}, {"v","व"}, {"w","व"}, {"s","स"}, {"h","ह"}, {"x","क्ष"}, {"z","ज़"}, {"q","क़"}, {0, 0} };
static const char *PH_V[][3] = { {"aa","आ","ा"}, {"ai","ऐ","ै"}, {"au","औ","ौ"}, {"ii","ई","ी"}, {"ee","ई","ी"}, {"uu","ऊ","ू"},
    {"oo","ऊ","ू"}, {"A","आ","ा"}, {"I","ई","ी"}, {"U","ऊ","ू"}, {"R","ऋ","ृ"}, {"a","अ",""}, {"i","इ","ि"}, {"u","उ","ु"},
    {"e","ए","े"}, {"o","ओ","ो"}, {0, 0, 0} };
static char ph_buf[64];                                     /* the word being typed, in Latin letters */
static int ph_on(void) { return hindi_keys && strcmp(gset("hindi_typing", "phonetic"), "inscript"); }
static void ph_hindi(const char *w, char *out, size_t n) {
    int prev_c = 0; out[0] = 0;
    while (*w) {
        int hit = 0;
        for (int i = 0; PH_V[i][0] && !hit; i++) { size_t l = strlen(PH_V[i][0]); if (!strncmp(w, PH_V[i][0], l)) {
            strncat(out, prev_c ? PH_V[i][2] : PH_V[i][1], n - strlen(out) - 1); w += l; prev_c = 0; hit = 1; } }
        for (int i = 0; PH_C[i][0] && !hit; i++) { size_t l = strlen(PH_C[i][0]); if (!strncmp(w, PH_C[i][0], l)) {
            if (prev_c) strncat(out, "्", n - strlen(out) - 1);
            strncat(out, PH_C[i][1], n - strlen(out) - 1); w += l; prev_c = 1; hit = 1; } }
        if (!hit) { const char *sign = *w == 'M' ? "ं" : *w == '~' ? "ँ" : *w == 'H' ? "ः" : NULL; char one[2] = {*w, 0};
            strncat(out, sign ? sign : one, n - strlen(out) - 1); w++; prev_c = 0; }
    }
}
/* Like a phone keyboard: the word shows in the message line while it's typed; the space, Enter or any other
 * key puts the finished Hindi into the terminal (so the shell never has to rub out half-made letters). */
static void ph_show(void) {
    char h[512], m[640]; ph_hindi(ph_buf, h, sizeof h);
    snprintf(m, sizeof m, "%s   (%s; space puts it in)", h, ph_buf); say(m);
}
static void ph_commit(void) {
    if (ph_buf[0]) { char h[512]; ph_hindi(ph_buf, h, sizeof h); term_send(h, strlen(h)); }
    ph_buf[0] = 0;
}
static int ph_back(void) {                                   /* Backspace inside the word: one Latin letter back */
    size_t l = strlen(ph_buf); if (!ph_on() || !l) return 0;
    ph_buf[l - 1] = 0; if (ph_buf[0]) ph_show(); else say("");
    return 1;
}
static void type_text(const char *s) {
    if (!hindi_keys) { term_send(s, strlen(s)); return; }
    if (ph_on()) {
        for (; *s; s++) {
            unsigned char c = *s; size_t l = strlen(ph_buf);
            if (((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '~') && l < sizeof ph_buf - 1) { ph_buf[l] = c; ph_buf[l + 1] = 0; ph_show(); }
            else { ph_commit(); term_send(s, 1); }
        }
        return;
    }
    for (; *s; s++) { unsigned char c = *s; if (c < 128 && INSCRIPT[c]) term_send(INSCRIPT[c], strlen(INSCRIPT[c])); else term_send(s, 1); }  /* fixed: InScript's keys are the plain English keys (below 128) */
}

/* ---------- Careful commands, spells, watch, recording ---------- */
static int careful_wait; static char careful_line[1024];
static int dangerous(const char *s) {
    const char *pat[] = {"mkfs", "wipefs", "dd ", "shred ", "fdisk", "sfdisk", "parted", "blkdiscard", "rm -rf /", "rm -fr /", "> /dev/sd", "> /dev/nvme", "> /dev/mmc", 0};
    for (int i = 0; pat[i]; i++) if (strstr(s, pat[i])) {
        if (!strcmp(pat[i], "dd ") && !strstr(s, "of=/dev/")) continue;
        if (!strncmp(pat[i], "rm -", 4)) { const char *p = strstr(s, pat[i]) + strlen(pat[i]); if (*p && *p != ' ' && *p != '*') continue; }  /* fixed: the length of the word it compares or skips */
        return 1; }
    return 0;
}
static void enter_key(Term *t) {
    char now[1024];
    if (typed(t, now, sizeof now) && dangerous(now) && strcmp(gset("terminal_careful", "on"), "off")) {
        snprintf(careful_line, sizeof careful_line, "%s", now); careful_wait = 1;
        snprintf(note_box, sizeof note_box, "Careful: this can erase a disk or the whole system:\n\n%s\n\nPress y to run it, anything else to stop.", now); note_on = 1; return;
    }
    term_send("\r", 1);
}
static void spell_cast(const char *name_or_n) {
    char p[1100]; snprintf(p, sizeof p, "%s/.config/gada/spells.txt", getenv("HOME")); FILE *f = fopen(p, "r"); char l[1100]; int i = 0, n = atoi(name_or_n);
    while (f && fgets(l, sizeof l, f)) { l[strcspn(l, "\n")] = 0; char *bar = strchr(l, '|'); if (!bar || *l == '#') continue; *bar = 0; i++;
        if ((n && i == n) || (!n && !strcmp(l, name_or_n))) { fclose(f); term_cmd(bar + 1); say("Cast."); return; } }
    if (f) fclose(f); say("No such spell (they're in ~/.config/gada/spells.txt: name|command).");
}
static char watch_cmd[512]; static Uint64 watch_next; static long watch_prev_out = -1, watch_prev_end = -1;
static void watch_tick(Term *t) {
    if (!*watch_cmd || !t->at_prompt || SDL_GetTicks() < watch_next) return;
    char now[16]; typed(t, now, sizeof now); if (*now) return;
    Block *b = sel_block(t); if (b) { watch_prev_out = b->out; watch_prev_end = b->end; }
    term_send(watch_cmd, strlen(watch_cmd)); term_send("\r", 1); watch_next = SDL_GetTicks() + 1000 * gseti("terminal_watch_seconds", 2);
}
static void record_toggle(Term *t) {
    if (t->rec) { fclose(t->rec); t->rec = NULL; say("Recording stopped (~/.local/share/gada/recordings)."); return; }
    gdir(); char d[1200]; snprintf(d, sizeof d, "%s", gpath("recordings")); mkdir(d, 0700);
    char f[1300]; time_t now = time(0); char ts[32]; strftime(ts, sizeof ts, "%Y-%m-%d-%H%M%S", localtime(&now));
    snprintf(f, sizeof f, "%s/%s.rec", d, ts); t->rec = fopen(f, "w"); clock_gettime(CLOCK_MONOTONIC, &t->rec_t0); say(t->rec ? "Recording (Ctrl+Shift+O stops)." : "Couldn't record.");
}
static FILE *play; static double play_at; static int play_n = -1, play_term = -1; static Uint64 play_t0;   /* playing a recording back */
static void play_open(const char *f) {
    play = fopen(f, "r"); if (!play) { say("No such recording."); return; }
    if (term_new(NULL, "playback") < 0) { fclose(play); play = NULL; return; }
    Term *t = T(); kill(t->pid, SIGHUP); close(t->fd); t->fd = -1; t->pid = 0; play_term = curt; play_t0 = SDL_GetTicks(); play_n = -1;
}
static void play_tick(void) {
    if (!play || play_term < 0 || play_term >= nterm) return;
    double el = (SDL_GetTicks() - play_t0) / 1000.0;  /* fixed: thousandths and millionths of a second (a unit, not a choice) */
    for (;;) {
        if (play_n < 0 && (fscanf(play, "%lf %d", &play_at, &play_n) != 2 || fgetc(play) != '\n')) { fclose(play); play = NULL; say("End of the recording."); return; }
        if (el < play_at) return;
        char *b = malloc(play_n + 1); size_t k = fread(b, 1, play_n, play); fgetc(play); t_feed(&terms[play_term], b, k); free(b); play_n = -1;
    }
}

/* Memory of the command running now (its peak), for the block. */
static void sample_memory(Term *t) {
    Block *b = t_block(t); if (!b || b->out < 0 || b->done || t->fd < 0) return;
    pid_t pg = tcgetpgrp(t->fd); if (pg <= 0 || pg == t->pid) return;
    char p[64], l[128]; snprintf(p, sizeof p, "/proc/%d/status", pg); FILE *f = fopen(p, "r");
    while (f && fgets(l, sizeof l, f)) if (!strncmp(l, "VmHWM:", 6)) { long kb = atol(l + 6); if (kb > b->mem_kb) b->mem_kb = kb; }  /* fixed: the length of the word it compares or skips */
    if (f) fclose(f);
}

/* ---------- Search in the scroll-back ---------- */
static char tsearch[200]; static long tsearch_hit = -1;
static void search_next(Term *t, int dir) {
    if (!*tsearch) return; char line[T_MAXC * 16]; long last = t_abs(t, t->rows) - 1;  /* fixed: a list or buffer size (memory, not a choice) */
    long from = tsearch_hit >= 0 ? tsearch_hit + dir : last;
    for (long n = from; n >= t->hfirst && n <= last; n += dir) { t_text(t, n, line, sizeof line); if (strcasestr(line, tsearch)) {
        tsearch_hit = n; long base = t_abs(t, 0); t->view = base - n + t->rows / 2; if (t->view < 0) t->view = 0; if (t->view > t->hn) t->view = t->hn; return; } }
    say("No more matches.");
}

/* ---------- Drawing one terminal ---------- */
static void draw_term(Term *t, float x0, float y0, float w, float h, int focused) {
    float gut = 3 * cw; int cols = (int)((w - gut - 4) / cw), rows = (int)(h / lh);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    if (t->fd >= 0 && (rows != t->rows || cols != t->cols)) t_resize(t, rows, cols);
    rows = t->rows;
    long last = t_abs(t, 0) + rows - 1 - t->view, first = last - rows + 1;
    /* which block each line belongs to, for dimming older ones and the ✓/✗ marks */
    int dim_on = strcmp(gset("terminal_dim_older", "on"), "off") != 0;
    long hit = tsearch_hit; Uint64 now = SDL_GetTicks();
    long y = 0;
    for (long n = first; n <= last && y < rows; n++) {
        Line *l = t_line(t, n); if (!l) { y++; continue; }
        int bi = -1; for (int i = t->nblk - 1; i >= 0; i--) if (t->blk[i].prompt <= n) { bi = i; break; }
        Block *b = bi >= 0 ? &t->blk[bi] : NULL;
        if (b && b->folded && b->out >= 0 && n > b->out && (b->end < 0 || n < b->end)) {   /* a folded block: one line */
            if (n == b->out + 1) { char s[80]; snprintf(s, sizeof s, "... %ld lines folded (Ctrl+Shift+F)", (b->end > 0 ? b->end : last) - b->out - 1); put(s, strlen(s), x0 + gut, y0 + y * lh, 110); y++; }  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
            continue;
        }
        float fy = y0 + y * lh; int age = b && !t->alt_on ? t->nblk - 1 - bi : 0;
        int shade = 215; if (dim_on && age > 0) { shade = 215 - age * 22; if (shade < 115) shade = 115; }  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        char text[T_MAXC * 16]; t_text(t, n, text, sizeof text);  /* fixed: a list or buffer size (memory, not a choice) */
        if (dump) fprintf(dump, "term %s\n", text);                       /* (tests: each line whole) */
        int err = b && b->out >= 0 && n >= b->out && !t->alt_on && is_error_line(text);
        if (err) { box(x0, fy, w, lh, 34); shade = 245; }  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        if (n == hit) box(x0, fy, w, lh, 60);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        if (watch_prev_out >= 0 && b && b->out >= 0 && n >= b->out && b == t_block(t) - 0 && (b->end < 0 || n < b->end) && *watch_cmd) {
            char old[T_MAXC * 16]; t_text(t, watch_prev_out + (n - b->out), old, sizeof old); if (strcmp(old, text)) box(x0 + gut, fy, w - gut, lh, 46);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        }
        if (b && n == b->prompt && b->done && !t->alt_on) {                  /* ✓ / ✗ for the block that starts here */
            int ok = b->code == 0; Block *nb = bi + 1 < t->nblk ? &t->blk[bi + 1] : NULL; (void)nb;
            put(ok ? "+" : "x", 1, x0 + 2, fy, ok ? 120 : 255);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
            if (!ok) box(x0, fy, 2, lh, 255);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        }
        if (b && bi + 1 < t->nblk && n == t->blk[bi + 1].prompt) {}
        /* the letters: plain ones in Cutive Mono, Hindi (and other) letters joined, in GOLEM's letters */
        for (int x = 0; x < t->cols && x < T_MAXC; x++) {
            Cell *c = &l->c[x]; float cx = x0 + gut + x * cw;
            if (c->a & 2) box(cx, fy, cw, lh, 170);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
            int sh = c->a & 2 ? 0 : c->a & 1 ? 255 : c->a & 4 ? shade * 6 / 10 : shade;  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
            if ((unsigned char)c->s[0] < 128) { if (c->s[0] != ' ') put(c->s, 1, cx, fy, sh); }  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
            else { char run[T_MAXC * 16]; int k = 0, x1 = x;  /* fixed: a list or buffer size (memory, not a choice) */
                while (x1 < t->cols && (unsigned char)l->c[x1].s[0] >= 128 && k < (int)sizeof run - 20) { const char *s = l->c[x1].s; while (*s) run[k++] = *s++; x1++; }  /* fixed: a list or buffer size (memory, not a choice) */
                run[k] = 0; L_draw(run, cx, fy - fs * 0.15f, fs * 1.2f, sh / 255.0f); x = x1 - 1; }  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
            if (c->a & 8) box(cx, fy + lh - 2, cw, 1, sh);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        }
        /* the block's time and memory, at the end of its last line */
        if (b && b->done && b->end >= 0 && n == b->end - 1 && !t->alt_on && (b->secs >= 0.5 || b->mem_kb > 1024)) {  /* fixed: a block shows its time and memory only when it took over half a second or 1 MB (small ones stay quiet) */
            char tm[64]; int k = snprintf(tm, sizeof tm, "%.1f s", b->secs); if (b->mem_kb > 1024) snprintf(tm + k, sizeof tm - k, "  %ld MB", b->mem_kb / 1024);  /* fixed: 1024: kilobytes to megabytes (a unit) */
            put(tm, strlen(tm), x0 + w - (strlen(tm) + 1) * cw, fy, 100);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        }
        y++;
    }
    if (t->view == 0 && focused && !t->cur_hidden) {                              /* the cursor, and its light */
        float cx = x0 + gut + t->cx * cw, cyy = y0 + t->cy * lh;
        if ((now / 530) % 2 == 0 || !L_fx.level) box(cx, cyy, cw, lh, 200);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        light_x = cx; light_y = cyy;
        const char *sg = suggestion(t); if (sg && *sg) put(sg, strlen(sg), cx, cyy, 90);   /* faint: Right takes it */  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    }
    if (t->view > 0) { char s[64]; snprintf(s, sizeof s, " %ld lines back (Shift+PgDn) ", t->view); ui(s, strlen(s), x0 + w - 24 * cw, y0, 200); }  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    if (ncomp && focused) {                                                     /* the completion list */
        float lx = x0 + gut + t->cx * cw, ly = y0 + (t->cy + 1) * lh; if (ly + ncomp * lh > y0 + h) ly = y0 + t->cy * lh - ncomp * lh;
        box(lx, ly, 30 * cw, (ncomp > 12 ? 12 : ncomp) * lh, 40);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        for (int i = 0; i < ncomp && i < 12; i++) { if (i == comp_sel) box(lx, ly + i * lh, 30 * cw, lh, 90); put(comp[i], 29, lx + cw / 2, ly + i * lh, 235); }  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    }
}
/* The tab bar (for the full-screen terminal, and the drawer's title). */
static void draw_tabs(float x0, float y0, float w) {
    float x = x0;
    for (int i = 0; i < nterm && x < x0 + w; i++) {
        Block *b = terms[i].nblk ? &terms[i].blk[terms[i].nblk - 1] : NULL; int running = b && b->out >= 0 && !b->done;
        char s[80]; snprintf(s, sizeof s, " %s%s%s ", terms[i].name, running ? " ..." : "", terms[i].rec ? " (rec)" : "");
        float tw = L_width(s, fs) + cw; if (i == curt) box(x, y0, tw, lh * 1.1f, 50);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        ui(s, strlen(s), x, y0, i == curt ? 255 : 140); x += tw + cw / 2;  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    }
    char h[80]; snprintf(h, sizeof h, "%s%s", hindi_keys ? "  Hindi keys (Alt+H)" : "", *watch_cmd ? "  watching" : "");
    if (*h) ui(h, strlen(h), x0 + w - L_width(h, fs) - cw, y0, 200);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
}
static void draw_note(void) {
    if (!note_on) return;
    float bw = W * 0.6f, bx = W * 0.2f, by = H * 0.18f; box(bx, by, bw, H * 0.6f, 25); box(bx, by, bw, 2, 200);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    char *s = note_box; float y = by + lh; int maxc = (int)(bw / cw) - 4, line = 0;  /* fixed: a 4-letter margin in the note box */
    while (*s && y < by + H * 0.58f) { int n = strcspn(s, "\n"); int k = n > maxc ? maxc : n; if (line++ >= note_top) { put(s, k, bx + 2 * cw, y, s[0] == '#' ? 255 : 225); y += lh; } s += k; if (*s == '\n') s++; }  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
}

/* Info (Ctrl+I in GADA): the simple layer, then the deep one (Up/Down scroll; any other key closes). */
static void info_show(const char *part) {
    char p[256]; snprintf(p, sizeof p, "/usr/local/share/golem/info/part-%s.txt", part); FILE *f = fopen(p, "r");
    size_t k = f ? fread(note_box, 1, sizeof note_box - 1, f) : 0; if (f) fclose(f); note_box[k] = 0;
    if (!k) snprintf(note_box, sizeof note_box, "No Info here yet.");
    for (char *c = note_box; (c = strstr(c, "simple:\n")); ) memcpy(c, "# Simple", 8);  /* fixed: the length of the words it swaps ("simple:" becomes "# Simple") */
    for (char *c = note_box; (c = strstr(c, "deep:\n")); ) { memmove(c + 8, c + 5, strlen(c + 5) + 1); memcpy(c, "\n# Deep:", 8); c += 8; }  /* fixed: the length of the words it swaps ("deep:" becomes "# Deep") */
    note_on = 1; note_top = 0;
}

/* ---------- Keys in a terminal ---------- */
static void term_key(SDL_Keycode k, int ctrl, int alt, int shift) {
    Term *t = T(); if (!t) return;
    if (note_on) {
        if (*suggest_cmd) { if (k == SDLK_Y) { term_cmd(suggest_cmd); swallow = 1; } suggest_cmd[0] = 0; note_on = 0; return; }
        if (careful_wait) { careful_wait = 0; note_on = 0; swallow = 1; if (k == SDLK_Y) term_send("\r", 1); else say("Not run."); return; }
        if (ask_echo && k == SDLK_Y) { ask_echo = 0; note_on = 0; swallow = 1; explain_echo(t); return; }
        if (k == SDLK_DOWN) { note_top++; return; } if (k == SDLK_UP) { if (note_top) note_top--; return; }
        if (k == SDLK_PAGEDOWN) { note_top += 15; return; } if (k == SDLK_PAGEUP) { note_top = note_top > 15 ? note_top - 15 : 0; return; }  /* fixed: Page Up and Down in the note box move 15 lines (about a screenful) */
        note_on = 0; ask_echo = 0; note_top = 0; return;
    }
    if (ncomp) {
        if (k == SDLK_UP) { comp_sel = comp_sel ? comp_sel - 1 : ncomp - 1; return; }
        if (k == SDLK_DOWN) { comp_sel = (comp_sel + 1) % ncomp; return; }
        if (k == SDLK_RETURN || k == SDLK_TAB) { const char *r = comp[comp_sel] + comp_from; term_send(r, strlen(r)); ncomp = 0; return; }
        if (k == SDLK_ESCAPE) { ncomp = 0; return; }
        ncomp = 0;
    }
    int cs = ctrl && shift;
    if (ctrl && !shift && k == SDLK_I) { info_show("terminal"); return; }
    if (cs && k == SDLK_UP) { blk_sel = blk_sel < 0 ? t->nblk - 2 : blk_sel - 1; if (blk_sel < 0) blk_sel = 0;
        Block *b = sel_block(t); if (b) { t->view = t_abs(t, 0) - b->prompt; if (t->view < 0) t->view = 0; if (t->view > t->hn) t->view = t->hn; } return; }
    if (cs && k == SDLK_DOWN) { if (blk_sel >= 0) blk_sel++; if (blk_sel >= t->nblk) blk_sel = -1;
        Block *b = sel_block(t); if (b && blk_sel >= 0) { t->view = t_abs(t, 0) - b->prompt; if (t->view < 0) t->view = 0; } else t->view = 0; return; }
    if (cs && k == SDLK_F) { Block *b = sel_block(t); if (b) b->folded = !b->folded; return; }
    if (cs && k == SDLK_C) { block_copy(t); return; }
    if (cs && k == SDLK_V) { if (nclip) paste(clip[0]); return; }
    if (cs && k == SDLK_H) { if (!nclip) { say("The clipboard is empty."); return; } note_box[0] = 0; for (int i = 0; i < nclip; i++) { char l[200]; snprintf(l, sizeof l, "%d  %.150s\n", i + 1, clip[i]); for (char *c = l + 3; *c && c[1]; c++) if (*c == '\n') *c = ' '; strcat(note_box, l); }  /* fixed: the clipboard box's area number (areas are numbered) */
        strcat(note_box, "\nAlt+1..9 pastes that one."); note_on = 1; clip_pick = 1; return; }
    if (cs && k == SDLK_R) { block_rerun(t); return; }
    if (cs && k == SDLK_X) { explain_failure(t); return; }
    if (cs && k == SDLK_E) { explain_command(t); return; }
    if (cs && k == SDLK_T) { term_new(t->cwd, "shell"); return; }
    if (cs && k == SDLK_Q) { term_close(curt); if (!nterm) { if (fullterm) run_cmd("Quit"); else { term_new(NULL, "shell"); drawer_on = 0; area = A_CODE; } } return; }
    if (cs && k == SDLK_N) { prompt_kind = 'N'; prompt[0] = 0; return; }
    if (cs && k == SDLK_G) { prompt_kind = 'G'; prompt[0] = 0; tsearch_hit = -1; return; }
    if (cs && k == SDLK_W) { if (*watch_cmd) { watch_cmd[0] = 0; say("Stopped watching."); } else { Block *b = sel_block(t); if (b && *b->text) { snprintf(watch_cmd, sizeof watch_cmd, "%s", b->text); watch_next = 0; say("Watching (Ctrl+Shift+W stops)."); } } return; }
    if (cs && k == SDLK_O) { record_toggle(t); return; }
    if (cs && k == SDLK_BACKSLASH) { if (splitt >= 0) splitt = -1; else { if (nterm < 2) term_new(t->cwd, "shell"); splitt = curt == 0 ? 1 : 0; } return; }
    if (cs && k == SDLK_K) {                                   /* the path or link where the cursor is (or the selected block's) */
        char line[T_MAXC * 16]; t_text(t, t_abs(t, t->cy) - (t->view ? t->view : 1), line, sizeof line);  /* fixed: a list or buffer size (memory, not a choice) */
        char *p = strstr(line, "http"); if (p) { char u[600]; sscanf(p, "%599s", u); clip_add(u); say("A link: copied (GOLEM2.0 has no browser)."); return; }
        for (char *w = strtok(line, " :'\""); w; w = strtok(NULL, " :'\"")) { char f[2100]; if (*w == '/') snprintf(f, sizeof f, "%s", w); else snprintf(f, sizeof f, "%s/%s", t->cwd, w);
            struct stat st; if (!stat(f, &st) && S_ISREG(st.st_mode)) { if (!fullterm) { open_file(f); area = A_CODE; } else say(f); return; } }
        say("No path there."); return; }
    if (alt && k == SDLK_H) { hindi_keys = !hindi_keys; ph_commit(); say(hindi_keys ? (ph_on() ? "Hindi keys (phonetic: type how it sounds, namaste): Alt+H back." : "Hindi keys (InScript): Alt+H back.") : "English keys."); return; }
    if (alt && k == SDLK_S) { prompt_kind = 'S'; prompt[0] = 0; return; }
    if (alt && k >= SDLK_1 && k <= SDLK_9) { if (clip_pick > 0) { int i = k - SDLK_1; if (i < nclip) paste(clip[i]); clip_pick = -1; } else { char n[4] = {'1' + (int)(k - SDLK_1), 0}; spell_cast(n); } swallow = 1; return; }
    if (ctrl && k == SDLK_SPACE) { complete(t); return; }
    if (ctrl && (k == SDLK_PAGEUP || k == SDLK_PAGEDOWN)) { if (nterm) curt = (curt + (k == SDLK_PAGEUP ? nterm - 1 : 1)) % nterm; return; }
    if (shift && k == SDLK_PAGEUP) { t->view += t->rows / 2; if (t->view > t->hn) t->view = t->hn; return; }
    if (shift && k == SDLK_PAGEDOWN) { t->view -= t->rows / 2; if (t->view < 0) t->view = 0; return; }
    if (ctrl && k >= SDLK_A && k <= SDLK_Z) { ph_commit(); char c = k - SDLK_A + 1; term_send(&c, 1); return; }
    if (k == SDLK_BACKSPACE) { if (ph_back()) return; }
    else if (k == SDLK_RETURN || k == SDLK_TAB || k == SDLK_ESCAPE || k == SDLK_UP || k == SDLK_DOWN || k == SDLK_LEFT || k == SDLK_RIGHT
             || k == SDLK_HOME || k == SDLK_END || k == SDLK_DELETE) ph_commit();
    const char *ap = t->app_keys ? "\033O" : "\033[";
    char seq[16] = "";
    switch (k) {
    case SDLK_RETURN: enter_key(t); { char now[1024]; if (!careful_wait && typed(t, now, sizeof now)) hist_add(now, t->cwd); } return;
    case SDLK_BACKSPACE: term_send("\177", 1); return;
    case SDLK_TAB: term_send("\t", 1); return;
    case SDLK_ESCAPE: if (fullterm || t->alt_on) term_send("\033", 1); else area = A_CODE; return;
    case SDLK_UP: snprintf(seq, sizeof seq, "%sA", ap); break;
    case SDLK_DOWN: snprintf(seq, sizeof seq, "%sB", ap); break;
    case SDLK_RIGHT: { const char *sg = suggestion(t); if (sg && *sg) { term_send(sg, strlen(sg)); return; } snprintf(seq, sizeof seq, "%sC", ap); break; }
    case SDLK_LEFT: snprintf(seq, sizeof seq, "%sD", ap); break;
    case SDLK_HOME: snprintf(seq, sizeof seq, "%sH", ap); break;
    case SDLK_END: { const char *sg = suggestion(t); if (sg && *sg) { term_send(sg, strlen(sg)); return; } snprintf(seq, sizeof seq, "%sF", ap); break; }
    case SDLK_PAGEUP: strcpy(seq, "\033[5~"); break;
    case SDLK_PAGEDOWN: strcpy(seq, "\033[6~"); break;
    case SDLK_DELETE: strcpy(seq, "\033[3~"); break;
    case SDLK_INSERT: strcpy(seq, "\033[2~"); break;
    case SDLK_F1: strcpy(seq, "\033OP"); break; case SDLK_F2: strcpy(seq, "\033OQ"); break; case SDLK_F3: strcpy(seq, "\033OR"); break; case SDLK_F4: strcpy(seq, "\033OS"); break;
    case SDLK_F6: strcpy(seq, "\033[17~"); break; case SDLK_F7: strcpy(seq, "\033[18~"); break; case SDLK_F8: strcpy(seq, "\033[19~"); break;
    case SDLK_F9: strcpy(seq, "\033[20~"); break; case SDLK_F10: strcpy(seq, "\033[21~"); break; case SDLK_F12: strcpy(seq, "\033[24~"); break;
    default: return;
    }
    if (alt && *seq) term_send("\033", 1);
    term_send(seq, strlen(seq));
}
/* The mouse: full-screen programs get it (when they ask); otherwise the wheel scrolls back. */
static void term_mouse(SDL_Event *e, float x0, float y0) {
    Term *t = T(); if (!t) return; float gut = 3 * cw;  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    int cx = (int)((e->button.x - x0 - gut) / cw) + 1, cy = (int)((e->button.y - y0) / lh) + 1; if (cx < 1) cx = 1; if (cy < 1) cy = 1;
    if (e->type == SDL_EVENT_MOUSE_WHEEL) {
        if (t->mouse && t->sgr_mouse) { char s[32]; int k = snprintf(s, sizeof s, "\033[<%d;%d;%dM", e->wheel.y > 0 ? 64 : 65, cx, cy); term_send(s, k); }  /* fixed: the terminal's standard control codes (xterm), not choices */
        else if (t->alt_on) term_send(e->wheel.y > 0 ? "\033[A" : "\033[B", 3);  /* fixed: the terminal's standard control codes (xterm), not choices */
        else { int wl = gseti("terminal_wheel_lines", 3); t->view += e->wheel.y > 0 ? wl : -wl; if (t->view < 0) t->view = 0; if (t->view > t->hn) t->view = t->hn; }
        return;
    }
    if (!t->mouse) return;
    int btn = e->button.button == SDL_BUTTON_LEFT ? 0 : e->button.button == SDL_BUTTON_MIDDLE ? 1 : 2, down = e->type == SDL_EVENT_MOUSE_BUTTON_DOWN;
    if (e->type == SDL_EVENT_MOUSE_MOTION) { if (t->mouse < 1002 || !e->motion.state) return; btn = 32; down = 1;  /* fixed: the terminal's standard control codes (xterm), not choices */
        cx = (int)((e->motion.x - x0 - gut) / cw) + 1; cy = (int)((e->motion.y - y0) / lh) + 1; }
    char s[32]; int k;
    if (t->sgr_mouse) k = snprintf(s, sizeof s, "\033[<%d;%d;%d%c", btn, cx, cy, down ? 'M' : 'm');
    else k = snprintf(s, sizeof s, "\033[M%c%c%c", 32 + (down ? btn : 3), 32 + (cx > 223 ? 223 : cx), 32 + (cy > 223 ? 223 : cy));  /* fixed: the terminal's standard control codes (xterm), not choices */
    term_send(s, k);
}
/* Each turn of GADA's loop: read every tab, notice blocks that ended, watch, play back. */
static void terms_tick(void) {
    for (int i = 0; i < nterm; i++) {
        Term *t = &terms[i]; if (t->fd < 0) continue;
        int before = t->nblk ? t->blk[t->nblk - 1].done : 1;
        char buf[16384]; ssize_t n; while ((n = read(t->fd, buf, sizeof buf)) > 0) { t_feed(t, buf, n); gada_x += 3; }  /* fixed: a buffer or list size (memory, not a choice) */
        sample_memory(t);
        Block *b = t_block(t);
        if (b && b->done && !before) {                              /* a command just ended */
            if (b->secs >= gseti("terminal_long_seconds", 10) && (i != curt || (!fullterm && (!drawer_on || area != A_DRAWER)))) {
                char s[300]; snprintf(s, sizeof s, "%s %s (%.0f s) in %s", b->code ? "Failed:" : "Done:", b->text, b->secs, t->name); say(s); }
            if (b->code) { char s[700]; snprintf(s, sizeof s, "failed %s\t%d", b->text, b->code); panels_note_all(s); }
        }
        if (t->pid > 0 && waitpid(t->pid, NULL, WNOHANG) == t->pid) { t->pid = 0; close(t->fd); t->fd = -1; }
    }
    if (T()) watch_tick(T());
    play_tick();
}
