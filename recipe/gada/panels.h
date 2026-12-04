/* panels.h: GADA hosts panels (the Council, 3 Dec evening): areas beside or below the code that an
 * extension draws into with short notes (text, headings, code lines, a picture), or an Echo to talk to.
 * No window system: GADA draws them. Alt+Right / Alt+Left move between the code and a panel;
 * Ctrl+Alt+Left / Right make it narrower or wider; Ctrl+Alt+Down puts it below or beside; Ctrl+Alt+W
 * closes it. A selected panel gets my keys, typed lines and clicks. Built so panels can later be shared
 * across GOLEM2.0. */
#define MAXPANEL 4
typedef struct {
    char name[64]; int echo;                  /* echo: talks to an Echo (echo-talk), else an extension */
    pid_t pid; int to, from; char inbuf[8192]; int inn;
    char lines[300][256]; char style[300]; int n;          /* style: s(how) h(eading) 2 (heading2) c(ode) */
    char input[512]; SDL_Texture *pic; int pw, ph; int busy;
} Panel;
static Panel panels[MAXPANEL]; static int npanel, curp = -1, panel_below; static float panel_frac = -1;
static float px0, py0, pww, phh;                          /* where the chosen panel is drawn */

static void panel_line(Panel *p, char st, const char *s) {
    if (p->n == 300) { memmove(p->lines, p->lines + 1, 299 * sizeof p->lines[0]); memmove(p->style, p->style + 1, 299); p->n--; }  /* fixed: a list or buffer size (memory, not a choice) */
    snprintf(p->lines[p->n], 256, "%s", s); p->style[p->n++] = st;  /* fixed: a buffer or list size (memory, not a choice) */
}
static void panel_note(Panel *p, const char *s) {        /* one note to the extension */
    if (p->to < 0 || p->echo) return;
    size_t k = strlen(s); if (write(p->to, s, k) < 0 || write(p->to, "\n", 1) < 0) { close(p->to); p->to = -1; }
}
static void panel_send_file(Panel *p) {                   /* the open file, as notes */
    if (cur < 0 || p->echo) return; Doc *d = &docs[cur]; char l[1200];
    snprintf(l, sizeof l, "open %s", d->path); panel_note(p, l);
    int max = gseti("gada_panel_max_lines", 2000);
    for (int i = 0; i < d->t.n && i < max; i++) { snprintf(l, sizeof l, "text %s", d->t.l[i]); panel_note(p, l); }
    panel_note(p, "textend");
}
static void panels_file_changed(void) { for (int i = 0; i < npanel; i++) panel_send_file(&panels[i]); }
static void panels_note_all(const char *s) { for (int i = 0; i < npanel; i++) panel_note(&panels[i], s); }

static int spawn(const char *a0, char *const argv[], int *to, int *from) {
    int in[2], out[2]; if (pipe(in) || pipe(out)) return -1;
    pid_t p = fork();
    if (p == 0) { dup2(in[0], 0); dup2(out[1], 1); int n = open("/dev/null", O_WRONLY); dup2(n, 2);
        close(in[1]); close(out[0]); execv(a0, argv); _exit(127); }  /* fixed: a fixed count of fields or arguments (the format's, not a choice) */
    close(in[0]); close(out[1]); *to = in[1]; *from = out[0]; fcntl(*from, F_SETFL, O_NONBLOCK); fcntl(*to, F_SETFD, FD_CLOEXEC); fcntl(*from, F_SETFD, FD_CLOEXEC);
    return p;
}
static void panel_open(const char *name, int echo) {
    for (int i = 0; i < npanel; i++) if (!strcmp(panels[i].name, name) && panels[i].echo == echo) { curp = i; area = 3; return; }  /* fixed: the panel area's number (areas are numbered) */
    if (npanel == MAXPANEL) { say("Four panels is the most (Ctrl+Alt+W closes one)."); return; }
    Panel *p = &panels[npanel]; memset(p, 0, sizeof *p); snprintf(p->name, sizeof p->name, "%s", name); p->echo = echo; p->to = p->from = -1;
    if (!echo) {
        char *argv[] = {"doas", "-n", "/usr/local/bin/golem-ext-run", (char *)name, NULL};
        p->pid = spawn("/usr/bin/doas", argv, &p->to, &p->from);
        panel_note(p, "hello gada"); panel_send_file(p);
    } else {
        panel_line(p, 's', "Talk to the Echo: type, then Enter. (Esc: back to the code)");
        char a[400]; snprintf(a, sizeof a, "/home/.golem/avatars/%s/idle.png", name); int w, h, c; unsigned char *px = stbi_load(a, &w, &h, &c, 4);  /* fixed: 4 bytes per pixel (red, green, blue, see-through) */
        if (px) { p->pic = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, w, h); SDL_UpdateTexture(p->pic, NULL, px, w * 4); p->pw = w; p->ph = h; stbi_image_free(px); }  /* fixed: 4 bytes per pixel (red, green, blue, see-through) */
    }
    curp = npanel++; area = 3; if (panel_frac < 0) panel_frac = gseti("gada_panel_width", 35) / 100.0f;
}
static void panel_close(int i) {
    if (i < 0 || i >= npanel) return; Panel *p = &panels[i];
    if (p->to >= 0) close(p->to); if (p->from >= 0) close(p->from); if (p->pid > 0) kill(p->pid, SIGTERM); if (p->pic) SDL_DestroyTexture(p->pic);
    memmove(panels + i, panels + i + 1, (npanel - i - 1) * sizeof(Panel)); npanel--; curp = npanel ? 0 : -1; if (area == 3) area = A_CODE;  /* fixed: the panel area's number (areas are numbered) */
}
static void panel_picture(Panel *p, const char *file) {   /* a picture from the extension's own folder */
    char path[1400]; const char *me = getenv("HOME") ? getenv("HOME") : "/home/lilgolemwitch";
    if (strstr(file, "..") || file[0] == '/') return;
    const char *rooms[] = {"/home/.rooms/private/ext", "/home/.rooms/online/ext", "/home/.golem/extensions", 0}; (void)me;
    for (int i = 0; rooms[i]; i++) { snprintf(path, sizeof path, "%s/%s/%s", rooms[i], p->name, file); if (!access(path, R_OK)) break; }
    int w, h, c; unsigned char *px = stbi_load(path, &w, &h, &c, 4); if (!px) { say("That picture couldn't be read."); return; }  /* fixed: 4 bytes per pixel (red, green, blue, see-through) */
    if (p->pic) SDL_DestroyTexture(p->pic);
    p->pic = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, w, h); SDL_UpdateTexture(p->pic, NULL, px, w * 4);  /* fixed: 4 bytes per pixel (red, green, blue, see-through) */
    p->pw = w; p->ph = h; stbi_image_free(px);
}
static void panel_read(Panel *p) {                         /* what the extension (or the Echo) answers */
    if (p->from < 0) return;
    ssize_t k; while ((k = read(p->from, p->inbuf + p->inn, sizeof p->inbuf - 1 - p->inn)) > 0) p->inn += k;
    if (k == 0) { close(p->from); p->from = -1; p->busy = 0; if (p->echo) { p->pid = 0; } }
    p->inbuf[p->inn] = 0; char *s = p->inbuf, *nl;
    while ((nl = strchr(s, '\n'))) {
        *nl = 0;
        if (p->echo) panel_line(p, 's', s);
        else if (!strncmp(s, "show ", 5) || !strcmp(s, "show")) panel_line(p, 's', s[4] ? s + 5 : "");  /* fixed: the length of the word it compares or skips */
        else if (!strncmp(s, "heading2 ", 9)) panel_line(p, '2', s + 9);  /* fixed: the length of the word it compares or skips */
        else if (!strncmp(s, "heading ", 8)) panel_line(p, 'h', s + 8);  /* fixed: the length of the word it compares or skips */
        else if (!strncmp(s, "code ", 5)) panel_line(p, 'c', s + 5);  /* fixed: the length of the word it compares or skips */
        else if (!strcmp(s, "clear")) { p->n = 0; }
        else if (!strncmp(s, "picture ", 8)) panel_picture(p, s + 8);  /* fixed: the length of the word it compares or skips */
        else if (!strncmp(s, "say ", 4)) say(s + 4);  /* fixed: the length of the word it compares or skips */
        else if (!strncmp(s, "suggest ", 8)) { snprintf(suggest_cmd, sizeof suggest_cmd, "%s", s + 8);  /* fixed: the length of the word it compares or skips */
            snprintf(note_box, sizeof note_box, "%s suggests this command:\n\n%s\n\nPress y to run it in the terminal, anything else not to.", p->name, suggest_cmd); note_on = 1; }
        s = nl + 1;
    }
    memmove(p->inbuf, s, strlen(s) + 1); p->inn = strlen(p->inbuf);
}
static void panels_tick(void) { for (int i = 0; i < npanel; i++) panel_read(&panels[i]); }
static void panel_enter(Panel *p) {                        /* a typed line */
    if (!*p->input) return;
    if (p->echo) {
        if (p->busy) { say("The Echo is still answering."); return; }
        char me[600]; snprintf(me, sizeof me, "> %s", p->input); panel_line(p, 'h', me);
        char *argv[] = {"doas", "-n", "/usr/local/bin/echo-talk", p->name, p->input, NULL};
        if (p->to >= 0) close(p->to);
        p->pid = spawn("/usr/bin/doas", argv, &p->to, &p->from); p->busy = 1;
    } else { char l[600]; snprintf(l, sizeof l, "input %s", p->input); panel_note(p, l); }
    p->input[0] = 0;
}
static void panel_key(SDL_Keycode k, int ctrl) {
    Panel *p = curp >= 0 ? &panels[curp] : NULL; if (!p) return;
    if (k == SDLK_RETURN) panel_enter(p);
    else if (k == SDLK_BACKSPACE) { size_t n = strlen(p->input); if (n) p->input[n - 1] = 0; }
    else if (k == SDLK_ESCAPE) area = A_CODE;
    else if (!p->echo) { const char *nm = SDL_GetKeyName(k); if (nm && *nm && (ctrl || strlen(nm) > 1)) { char l[80]; snprintf(l, sizeof l, "key %s%s", ctrl ? "Ctrl+" : "", nm); panel_note(p, l); } }
}
static void draw_panel(float x, float y, float w, float h) {
    if (curp < 0 || curp >= npanel) return; Panel *p = &panels[curp];
    box(x, y, w, h, 14); box(x, y, 1, h, area == 3 ? 200 : 60);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    px0 = x; py0 = y; pww = w; phh = h;
    char title[120]; snprintf(title, sizeof title, "%s%s", p->echo ? "Echo: " : "", p->name); ui(title, strlen(title), x + cw, y + 2, area == 3 ? 255 : 150);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    float yy = y + lh * 1.5f, maxy = y + h - lh * 2.2f;  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    if (p->pic) { float sc = (w - 2 * cw) / p->pw; if (sc > 1) sc = 1; SDL_FRect r = {x + cw, yy, p->pw * sc, p->ph * sc}; SDL_RenderTexture(ren, p->pic, NULL, &r); yy += r.h + lh / 2; }
    int maxc = (int)((w - 2 * cw) / cw);
    /* the last lines that fit */
    int first = 0; { float need = 0; for (int i = p->n - 1; i >= 0; i--) { float lhh = p->style[i] == 'h' ? lh * 1.6f : p->style[i] == '2' ? lh * 1.3f : lh * ((int)strlen(p->lines[i]) / (maxc > 0 ? maxc : 1) + 1); if (need + lhh > maxy - yy) { first = i + 1; break; } need += lhh; } }  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    for (int i = first; i < p->n && yy < maxy; i++) {
        char st = p->style[i]; const char *s = p->lines[i];
        if (st == 'h') { if (dump) fprintf(dump, "%4.0f,%4.0f heading %s\n", x + cw, yy, s); L_draw(s, x + cw, yy, fs * 1.5f, 1); yy += lh * 1.6f; }  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        else if (st == '2') { if (dump) fprintf(dump, "%4.0f,%4.0f heading2 %s\n", x + cw, yy, s); L_draw(s, x + cw, yy, fs * 1.2f, 0.95f); yy += lh * 1.3f; }  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        else if (st == 'c') { box(x + cw * 0.5f, yy, w - cw, lh, 26); put(s, maxc - 1, x + cw, yy, 220); yy += lh; }  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
        else { int n = strlen(s); do { int k = n > maxc ? maxc : n; char part[512]; snprintf(part, sizeof part, "%.*s", k, s); ui(part, k, x + cw, yy, 215); s += k; n -= k; yy += lh; } while (n > 0 && yy < maxy); }  /* fixed: the font picture's size and its letters (the printable ones, 32 to 127) */
    }
    if (p->busy) ui("...", 3, x + cw, maxy, 180);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    box(x + cw / 2, y + h - lh * 1.4f, w - cw, lh * 1.2f, 30);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    char in[600]; snprintf(in, sizeof in, "%s%s", p->input, area == 3 && (SDL_GetTicks() / 500) % 2 ? "_" : ""); ui(in, strlen(in), x + cw, y + h - lh * 1.35f, 230);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
}
