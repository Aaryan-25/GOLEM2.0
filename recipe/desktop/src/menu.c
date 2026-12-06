/*
 * lantern-menu: Lantern's face. The old Golem's sand menu (the words, the carved diamond, the lamp, the moon,
 * dust in the air) and FATE, the settings panel whose every tab, page and row comes from lantern.conf.
 * It's a normal Wayland program; lantern (the compositor) floats it above everything when it's called.
 *
 *   lantern-menu                 run it (lantern starts it)
 *   lantern-menu --send WORDS    tell the running one: show | slumber | fate [TAB [/ PAGE]] | alert TEXT | reload
 *   lantern-menu --check         every mistake in lantern.conf
 *   lantern-menu --get ROW       a row's value            lantern-menu --set ROW VALUE   change a row
 *
 * Ported from FATE (fate/fate.py): the same shaders, the same layout, the same behaviour.
 * Keys in the menu: up/down move, Enter chooses, the back key (Escape) goes back to your program.
 * Keys in FATE: Q E tabs, up/down move, right or Enter opens a page, left/right pick, Enter applies, back key back.
 */
#define _GNU_SOURCE
#include <SDL3/SDL.h>
#define GL_GLEXT_PROTOTYPES 1
#include <GL/gl.h>
#include <GL/glext.h>
#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include "conf.h"
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#include "stb_image.h"

/* ------------------------------------------------------------------ the sand (from the old Golem's realm) */
static const char *VERT =
"#version 330 core\n"
"in vec3 a_from; in vec3 a_to; in vec2 a_more;\n"
"uniform float t_now, fly, slow, ink, erase, size, aspect, drift_amt, shine_amt, sand_alpha, dust_alpha;\n"
"uniform vec2 lamp; uniform float lamp_on, pulse;\n"
"uniform vec2 line_at, line_out;\n"
"out float v_amt; out float v_lit;\n"
"float rnd(float k) { return fract(sin(a_more.x * 91.7 + k * 47.3) * 43758.55); }\n"
"float ease(float x) { return x * x * (3.0 - 2.0 * x); }\n"
"void main() {\n"
"  float wait = rnd(1.0) * 0.35;\n"
"  float e = ease(clamp((fly - wait) / (1.0 - wait), 0.0, 1.0));\n"
"  vec2 p = mix(a_from.xy, a_to.xy, e);\n"
"  float bright = mix(a_from.z, a_to.z, e);\n"
"  vec2 out_dir = normalize(a_from.xy - vec2(0.5) + vec2(rnd(2.0) - 0.5, rnd(3.0) - 0.5) * 0.4 + 1e-4);\n"
"  p += out_dir * sin(3.14159 * e) * (0.02 + 0.10 * rnd(4.0)) * slow;\n"
"  p = vec2(0.5) + (p - vec2(0.5)) * (1.0 + 0.004 * sin(t_now * 0.7));\n"
"  vec2 q = vec2(p.x * aspect, p.y);\n"
"  float along = dot(q - line_at, vec2(-line_out.y, line_out.x));\n"
"  float waver = 0.08 * sin(along * 5.0 + t_now * 0.15) + 0.04 * sin(along * 13.0 - t_now * 0.1) + (rnd(5.0) - 0.5) * 0.25;\n"
"  float away = a_more.y > 1.5 ? 0.0 : a_more.y > 0.5 ? smoothstep(0.0, 0.6, dot(q - line_at, line_out) + waver)\n"
"             : (0.45 + 0.25 * rnd(13.0)) * step(0.35, rnd(10.0));\n"
"  away *= drift_amt;\n"
"  if (a_more.y < 0.5) p.y += 0.003 * sin(p.x * 38.0 - t_now * 1.6);\n"
"  float alive = 1.0;\n"
"  if (away > 0.0) {\n"
"    float life = 4.0 + 5.0 * rnd(6.0);\n"
"    float ph = fract(t_now / life + rnd(7.0));\n"
"    float stay = mix(0.9, 0.1, away);\n"
"    float gone = max(0.0, (ph - stay) / (1.0 - stay));\n"
"    vec2 swirl = vec2(sin(p.y * 9.0 + t_now + a_more.x), cos(p.x * 7.0 - t_now * 0.8 + a_more.x));\n"
"    p += (vec2(line_out.x / aspect, line_out.y) + 0.3 * swirl * vec2(1.0 / aspect, 1.0)) * 0.9 * away * gone * sqrt(gone) * (0.5 + rnd(8.0));\n"
"    alive = smoothstep(0.0, 0.06, ph) * (1.0 - smoothstep(0.35, 1.0, gone));\n"
"  }\n"
"  float a = sand_alpha;\n"
"  if (a_more.y > 2.5) {\n"
"    vec2 v = vec2(0.010 + 0.012 * rnd(14.0), -0.016 - 0.02 * rnd(15.0));\n"
"    p = fract(a_to.xy + v * t_now + 0.01 * vec2(sin(t_now * 0.7 + a_more.x * 9.0), cos(t_now * 0.5 + a_more.x * 7.0)));\n"
"    alive = smoothstep(0.0, 0.08, p.y) * smoothstep(1.0, 0.9, p.y);\n"
"    a = dust_alpha;\n"
"  }\n"
"  if (a_more.y < 0.5 && erase > 0.0) {\n"
"    float g = clamp(erase * 1.6 - rnd(11.0) * 0.6, 0.0, 1.0);\n"
"    p += vec2(0.35 / aspect, -0.12 + 0.24 * rnd(12.0)) * g * g;\n"
"    alive *= 1.0 - g;\n"
"  }\n"
"  vec2 d = vec2((p.x - lamp.x) * aspect, p.y - lamp.y);\n"
"  float r = length(d);\n"
"  float lit = lamp_on * shine_amt * exp(-r * r / 0.012) * 1.5;\n"
"  if (pulse < 1.0) {\n"
"    float ring = exp(-pow((r - pulse * 0.45) / 0.03, 2.0)) * (1.0 - pulse);\n"
"    lit += ring * 2.0;\n"
"    p += normalize(d + 1e-5) * vec2(1.0 / aspect, 1.0) * ring * 0.012;\n"
"  }\n"
"  if (a_more.y < 0.5) lit += 0.7 * shine_amt * exp(-pow((p.x - (fract(t_now / 7.0) * 1.2 - 0.1)) * aspect, 2.0) / 0.006);\n"
"  float twinkle = 0.95 + 0.4 * sin(t_now * (1.5 + 3.0 * rnd(16.0)) + a_more.x * 40.0);\n"
"  v_lit = lit;\n"
"  v_amt = bright * alive * a * twinkle;\n"
"  gl_Position = vec4(p.x * 2.0 - 1.0, 1.0 - p.y * 2.0, 0.0, 1.0);\n"
"  gl_PointSize = size * (0.7 + 0.8 * rnd(9.0)) * (1.0 + 0.6 * min(lit, 1.0));\n"
"}\n";
static const char *FRAG =
"#version 330 core\n"
"in float v_amt; in float v_lit; uniform float ink; out vec4 color;\n"
"void main() {\n"
"  float r = length(gl_PointCoord * 2.0 - 1.0);\n"
"  float a = v_amt * smoothstep(1.0, 0.2, r);\n"
"  color = ink > 0.5 ? vec4(vec3(a * 0.6 / (1.0 + 3.0 * v_lit)), 1.0)\n"
"                    : vec4(vec3(0.95, 0.94, 0.91) * a * (0.6 + 0.9 * v_lit), 1.0);\n"
"}\n";
static const char *LAMP_V =
"#version 330 core\n"
"uniform vec2 lamp; uniform float size, beat;\n"
"void main() { gl_Position = vec4(lamp.x * 2.0 - 1.0, 1.0 - lamp.y * 2.0, 0.0, 1.0); gl_PointSize = size * (1.0 + 0.06 * beat); }\n";
static const char *LAMP_F =
"#version 330 core\n"
"uniform float ink, strength; out vec4 c;\n"
"void main() {\n"
"  float r = length(gl_PointCoord * 2.0 - 1.0);\n"
"  float g = (exp(-r * r * 9.0) * 0.9 + exp(-r * r * 60.0)) * strength;\n"
"  c = ink > 0.5 ? vec4(0.957, 0.957, 0.945, min(1.0, g)) : vec4(vec3(1.0, 0.98, 0.94) * g * 0.55, 1.0);\n"
"}\n";
static const char *QUAD_V =
"#version 330 core\n"
"const vec2 P[4] = vec2[](vec2(-1,-1), vec2(1,-1), vec2(-1,1), vec2(1,1));\n"
"out vec2 uv;\n"
"void main() { vec2 p = P[gl_VertexID]; uv = vec2(p.x * 0.5 + 0.5, 0.5 - p.y * 0.5); gl_Position = vec4(p, 0.0, 1.0); }\n";
static const char *QUAD_F =
"#version 330 core\n"
"in vec2 uv; uniform sampler2D tex; uniform float alpha, shine, aspect; uniform vec2 lamp; out vec4 c;\n"
"void main() {\n"
"  vec4 t = texture(tex, uv);\n"
"  vec2 d = vec2((uv.x - lamp.x) * aspect, uv.y - lamp.y);\n"
"  float lit = 1.0 + shine * 0.5 * exp(-dot(d, d) / 0.02);\n"
"  c = vec4(min(t.rgb * lit, vec3(1.0)), t.a * alpha);\n"
"}\n";
static const char *TINT_F =
"#version 330 core\n"
"uniform vec3 tint; out vec4 c;\n"
"void main() { c = vec4(tint, 1.0); }\n";

#define N_WORDS 16000
#define N_PIC 12000
#define N_DUST 4000
#define N_ALL (N_WORDS + N_PIC + N_DUST)

/* ------------------------------------------------------------------ everything the menu keeps */
typedef struct { unsigned char r, g, b; } RGB;
typedef struct {
    char *value, *pick, *msg, *buf;
    bool reading, touched, err, keep;
    double next_read;
} Live;

enum { M_MENU, M_PANEL, M_READ };
static struct {
    SDL_Window *win; SDL_GLContext gl;
    int W, H;
    Conf *conf; char path[512];
    time_t mtimes[16];
    Tab *tabs; int ntabs;                    /* the file's tabs, MIMIC and MISTAKES */
    Tab mimic, mistakes;
    Live *lives; int nlives;
    /* look */
    bool ink, sandy; char anim[16];
    RGB t_void, t_shade, t_mist, t_text, t_pale, red;
    float drift, trans_len, lamp_size, lamp_glow, lamp_speed, shine, night[3];
    bool trans, lamp_on, ring, diamond, night_on;
    int n_dust, fps;
    float font_scale;
    /* fonts */
    stbtt_fontinfo font, fallback; bool has_font, has_fallback;
    unsigned char *font_data, *fallback_data;
    /* drawing */
    unsigned char *crisp;                    /* W*H*4 RGBA: the sharp layer */
    GLuint prog, lamp_prog, quad_prog, tint_prog, vao, vbo, empty_vao, crisp_tex;
    float *grains_cur;                       /* where the words and picture grains are going: (N_WORDS+N_PIC)*3 */
    float seeds[N_ALL], dust[N_DUST * 3];
    float *scene;                            /* the picture's grains */
    float *panel_homes;
    double t0, fly_t0, fly_len, slow, crisp_wait, pulse_t0, last_key;
    float sand_alpha, sand_goal, crisp_alpha, crisp_goal, erase, erase_goal;
    bool idle, dirty, shown, leaving; char *after;
    float lamp[2], lamp_goal[2], lamp_row[2];
    /* where we are */
    int mode;
    Menu *menu; char menu_name[48];
    Word *items; int nitems; int sel;
    Word prog_items[64]; int nprog; int prog_ids[64]; bool in_continue;
    int tab, page, row; bool focus_rows;
    char footer[256];
    char *alert; int alert_presses;
    char corner_text[4][128];
    double corner_next[4];
    /* INFO: the reader */
    char info_dir[512]; char shelves[8][48]; int nshelves, shelf;
    char guides[256][256]; char gtitle[256][96]; int nguides, guide, scroll; bool reading_text;
    char query[96]; bool typing_query;
    char **lines; int nlines;
    /* events from threads */
    pthread_mutex_t lock;
} S;

static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }

/* The stopwatch (only when LANTERN_SPEED_LOG names a file): one line per measurement, "WHEN WHAT MS",
 * WHEN in ms since the computer started (/proc/uptime's clock), WHAT open-menu, open-fate, open-info,
 * page or key (from the request or the key to the first picture after it), MS how long it took. */
static double sp_t0; static const char *sp_what;
static void sp_start(const char *what) { if (getenv("LANTERN_SPEED_LOG")) { sp_t0 = now(); sp_what = what; } }
static void sp_done(void) {
    if (!sp_what) return;
    FILE *f = fopen(getenv("LANTERN_SPEED_LOG"), "a");
    struct timespec t; clock_gettime(CLOCK_BOOTTIME, &t);
    if (f) { fprintf(f, "%.0f %s %.1f\n", t.tv_sec * 1e3 + t.tv_nsec / 1e6, sp_what, (now() - sp_t0) * 1e3); fclose(f); }
    sp_what = NULL;
}
static float frand(void) { return (float) rand() / (float) RAND_MAX; }
static RGB hexrgb(const char *h) {
    unsigned r = 0, g = 0, b = 0;
    if (h && h[0] == '#') sscanf(h + 1, "%2x%2x%2x", &r, &g, &b);
    return (RGB){ r, g, b };
}
static const char *L(const char *k) { return conf_look(S.conf, k); }

/* ------------------------------------------------------------------ running commands (in threads) */
typedef struct ev { int kind; int idx; bool ok; char *out; struct ev *next; } Ev;
static Ev *evq; enum { E_VALUE, E_APPLIED, E_CMD, E_CORNER };
static void post(int kind, int idx, bool ok, char *out) {
    Ev *e = calloc(1, sizeof *e); e->kind = kind; e->idx = idx; e->ok = ok; e->out = out;
    pthread_mutex_lock(&S.lock);
    Ev **p = &evq; while (*p) p = &(*p)->next; *p = e;
    pthread_mutex_unlock(&S.lock);
    SDL_Event wake = { .type = SDL_EVENT_USER }; SDL_PushEvent(&wake);
}

/* run sh -c CMD (as admin with sudo -n / doas -n when asked), with a time limit; returns its output */
static bool run_cmd(const char *cmd, bool admin, int timeout, const char *value, char **out) {
    int fd[2];
    if (pipe(fd) < 0) { *out = strdup("can't start it"); return false; }
    pid_t p = fork();
    if (p == 0) {
        dup2(fd[1], 1); dup2(fd[1], 2); close(fd[0]); close(fd[1]);
        setenv("FATE_VALUE", value ? value : "", 1); setenv("LANTERN_VALUE", value ? value : "", 1);
        signal(SIGPIPE, SIG_DFL);
        if (admin && geteuid() != 0) {
            if (access("/usr/bin/doas", X_OK) == 0 || access("/usr/local/bin/doas", X_OK) == 0)
                execlp("doas", "doas", "-n", "sh", "-c", cmd, (char *) NULL);
            execlp("sudo", "sudo", "-n", "--preserve-env=FATE_VALUE,LANTERN_VALUE", "sh", "-c", cmd, (char *) NULL);
        }
        execl("/bin/sh", "sh", "-c", cmd, (char *) NULL);
        _exit(127);
    }
    close(fd[1]);
    size_t cap = 4096, len = 0; char *buf = malloc(cap);
    double end = now() + timeout; bool timed = false;
    for (;;) {
        struct pollfd pf = { fd[0], POLLIN, 0 };
        int left = (int) ((end - now()) * 1000);
        if (left <= 0) { timed = true; break; }
        if (poll(&pf, 1, left) <= 0) continue;
        if (len + 1024 > cap) buf = realloc(buf, cap *= 2);
        ssize_t n = read(fd[0], buf + len, 1024);
        if (n <= 0) break;
        len += n;
        if (len > 1 << 20) break;
    }
    close(fd[0]);
    buf[len] = 0;
    int st = 0;
    if (timed) { kill(p, SIGKILL); waitpid(p, &st, 0); free(buf); char m[96]; snprintf(m, sizeof m, "it took longer than %d seconds, so it was stopped", timeout); *out = strdup(m); return false; }
    waitpid(p, &st, 0);
    bool ok = WIFEXITED(st) && WEXITSTATUS(st) == 0;
    if (!ok) {                                  /* the last line of what it said */
        char *e = buf + len; while (e > buf && (e[-1] == '\n' || e[-1] == ' ')) *--e = 0;
        char *l = strrchr(buf, '\n');
        char m[300]; snprintf(m, sizeof m, "%s", l ? l + 1 : (*buf ? buf : "it didn't work"));
        free(buf); *out = strdup(m); return false;
    }
    *out = buf;
    return true;
}

typedef struct { int idx, kind; char *cmd; bool admin; int timeout; char *value; } Job;
static void *job_main(void *a) {
    Job *j = a; char *out = NULL;
    bool ok = run_cmd(j->cmd, j->admin, j->timeout, j->value, &out);
    post(j->kind, j->idx, ok, out);
    free(j->cmd); free(j->value); free(j);
    return NULL;
}
static void job(int kind, int idx, const char *cmd, bool admin, int timeout, const char *value) {
    Job *j = calloc(1, sizeof *j);
    j->kind = kind; j->idx = idx; j->cmd = strdup(cmd); j->admin = admin; j->timeout = timeout; j->value = value ? strdup(value) : NULL;
    pthread_t t; pthread_attr_t at; pthread_attr_init(&at); pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
    if (pthread_create(&t, &at, job_main, j)) { free(j->cmd); free(j->value); free(j); }
    pthread_attr_destroy(&at);
}

static void launch(const char *cmd) {
    pid_t p = fork();
    if (p == 0) { setsid(); signal(SIGPIPE, SIG_DFL); execl("/bin/sh", "sh", "-c", cmd, (char *) NULL); _exit(127); }
}

/* ------------------------------------------------------------------ talking to lantern (the compositor) */
static const char *rdir(void) { const char *d = getenv("XDG_RUNTIME_DIR"); return d && *d ? d : "/tmp"; }
static char *ask_lantern(const char *msg) {
    struct sockaddr_un a = { .sun_family = AF_UNIX };
    snprintf(a.sun_path, sizeof a.sun_path, "%s/lantern.sock", rdir());
    int s = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (s < 0) return NULL;
    if (connect(s, (struct sockaddr *) &a, sizeof a) < 0) { close(s); return NULL; }
    ssize_t w = write(s, msg, strlen(msg)); (void) w;
    shutdown(s, SHUT_WR);
    char *buf = calloc(1, 8192); size_t len = 0; ssize_t n;
    while (len < 8191 && (n = read(s, buf + len, 8191 - len)) > 0) len += n;
    close(s);
    return buf;
}

/* ------------------------------------------------------------------ letters */
static unsigned char *slurp(const char *p, size_t *n) {
    FILE *f = fopen(p, "rb"); if (!f) return NULL;
    fseek(f, 0, SEEK_END); long l = ftell(f); fseek(f, 0, SEEK_SET);
    unsigned char *d = malloc(l); if (fread(d, 1, l, f) != (size_t) l) { free(d); d = NULL; }
    fclose(f); if (n) *n = l; return d;
}
static bool load_font(stbtt_fontinfo *fi, unsigned char **data, const char *const *paths) {
    for (int i = 0; paths[i]; i++) {
        if (!*paths[i]) continue;
        unsigned char *d = slurp(paths[i], NULL);
        if (d && stbtt_InitFont(fi, d, stbtt_GetFontOffsetForIndex(d, 0))) { free(*data); *data = d; return true; }
        free(d);
    }
    return false;
}
static void fonts(void) {
    const char *want = L("font"), *env = getenv("LANTERN_FONT");
    const char *main_paths[] = { strcmp(want, "default") ? want : "", env ? env : "",
        "/usr/local/share/golem/GrenzeGotisch-Black.ttf", "/usr/share/lantern/GrenzeGotisch-Black.ttf",
        "/usr/share/fonts/TTF/DejaVuSerif-Bold.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf",
        "/usr/share/fonts/dejavu/DejaVuSerif-Bold.ttf", "/usr/share/fonts/TTF/DejaVuSans-Bold.ttf", NULL };
    const char *fb_paths[] = { "/usr/local/share/golem/DejaVuSans.ttf", "/usr/share/fonts/TTF/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", "/usr/share/fonts/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/noto/NotoSans-Regular.ttf", "/usr/share/fonts/google-noto/NotoSans-Regular.ttf", NULL };
    S.has_font = load_font(&S.font, &S.font_data, main_paths);
    S.has_fallback = load_font(&S.fallback, &S.fallback_data, fb_paths);
    if (!S.has_font && S.has_fallback) { S.font = S.fallback; S.has_font = true; }
}

static int utf8(const char **s) {
    const unsigned char *p = (const unsigned char *) *s; int c = *p, n = 0;
    if (c < 0x80) n = 0; else if ((c & 0xE0) == 0xC0) { c &= 0x1F; n = 1; } else if ((c & 0xF0) == 0xE0) { c &= 0x0F; n = 2; } else { c &= 0x07; n = 3; }
    p++;
    while (n-- > 0 && (*p & 0xC0) == 0x80) c = (c << 6) | (*p++ & 0x3F);
    *s = (const char *) p;
    return c;
}
static stbtt_fontinfo *font_for(int cp) {
    if (S.has_font && stbtt_FindGlyphIndex(&S.font, cp)) return &S.font;
    if (S.has_fallback && stbtt_FindGlyphIndex(&S.fallback, cp)) return &S.fallback;
    return S.has_font ? &S.font : NULL;
}
static float text_width(const char *s, float px) {
    float w = 0; int prev = 0; stbtt_fontinfo *pf = NULL;
    while (*s) {
        int cp = utf8(&s); stbtt_fontinfo *f = font_for(cp); if (!f) continue;
        float sc = stbtt_ScaleForPixelHeight(f, px);
        int adv, lsb; stbtt_GetCodepointHMetrics(f, cp, &adv, &lsb);
        if (prev && pf == f) w += sc * stbtt_GetCodepointKernAdvance(f, prev, cp);
        w += sc * adv; prev = cp; pf = f;
    }
    return w;
}

static char drawn_now[32768], drawn_last[32768];          /* what the last picture said, for tests and screen readers */
static void drawn_reset(void) { memcpy(drawn_last, drawn_now, sizeof drawn_now); drawn_now[0] = 0; }
static void drawn_add(const char *s, float x, float y) {
    size_t n = strlen(drawn_now);
    if (n < sizeof drawn_now - 300) snprintf(drawn_now + n, sizeof drawn_now - n, "%d,%d %s\n", (int) x, (int) y, s);
}
/* draw text into an RGBA (or one-channel gray when gray != NULL) picture. anchor: 'l' left, 'r' right, 'c' centre;
   y is the middle of the line. returns the right edge. */
static float draw_text(unsigned char *rgba, float *gray, int W, int H, float x, float y, const char *s, RGB col,
                       float px, char anchor, float glow) {
    float w = text_width(s, px);
    if (anchor == 'r') x -= w; else if (anchor == 'c') x -= w / 2;
    drawn_add(s, gray ? x * 2 : x, gray ? y * 2 : y);
    int prev = 0; stbtt_fontinfo *pf = NULL;
    while (*s) {
        int cp = utf8(&s); stbtt_fontinfo *f = font_for(cp); if (!f) continue;
        float sc = stbtt_ScaleForPixelHeight(f, px);
        int asc, desc, gap; stbtt_GetFontVMetrics(f, &asc, &desc, &gap);
        float base = y + (asc + desc) * sc / 2;           /* middle of the letters on y */
        if (prev && pf == f) x += sc * stbtt_GetCodepointKernAdvance(f, prev, cp);
        int adv, lsb; stbtt_GetCodepointHMetrics(f, cp, &adv, &lsb);
        int gw, gh, xo, yo;
        unsigned char *bm = stbtt_GetCodepointBitmap(f, sc, sc, cp, &gw, &gh, &xo, &yo);
        int ox = (int) lroundf(x) + xo, oy = (int) lroundf(base) + yo;
        for (int j = 0; j < gh; j++) {
            int yy = oy + j; if (yy < 0 || yy >= H) continue;
            for (int i = 0; i < gw; i++) {
                int xx = ox + i; if (xx < 0 || xx >= W) continue;
                float a = bm[j * gw + i] / 255.0f; if (a <= 0) continue;
                if (gray) { float *g = &gray[yy * W + xx]; float v = a * glow; if (v > *g) *g = v; }
                else {
                    unsigned char *d = &rgba[(yy * W + xx) * 4];
                    float da = d[3] / 255.0f, oa = a + da * (1 - a);
                    if (oa > 0) {
                        d[0] = (unsigned char) ((col.r * a + d[0] * da * (1 - a)) / oa);
                        d[1] = (unsigned char) ((col.g * a + d[1] * da * (1 - a)) / oa);
                        d[2] = (unsigned char) ((col.b * a + d[2] * da * (1 - a)) / oa);
                    }
                    d[3] = (unsigned char) (oa * 255);
                }
            }
        }
        stbtt_FreeBitmap(bm, NULL);
        x += sc * adv; prev = cp; pf = f;
    }
    return x;
}

static void rect(int x0, int y0, int x1, int y1, RGB c) {
    for (int y = y0 < 0 ? 0 : y0; y < y1 && y < S.H; y++)
        for (int x = x0 < 0 ? 0 : x0; x < x1 && x < S.W; x++) {
            unsigned char *d = &S.crisp[(y * S.W + x) * 4]; d[0] = c.r; d[1] = c.g; d[2] = c.b; d[3] = 255;
        }
}
static void diamond(unsigned char *rgba, float *gray, int W, int H, float cx, float cy, float r, RGB c) {
    for (int y = (int) (cy - r); y <= (int) (cy + r); y++) for (int x = (int) (cx - r); x <= (int) (cx + r); x++) {
        if (x < 0 || y < 0 || x >= W || y >= H) continue;
        float d = fabsf(x - cx) + fabsf(y - cy);
        if (d > r) continue;
        float a = fminf(1, r - d);
        if (gray) { if (a > gray[y * W + x]) gray[y * W + x] = a; }
        else { unsigned char *p = &rgba[(y * W + x) * 4]; p[0] = c.r; p[1] = c.g; p[2] = c.b; p[3] = (unsigned char) (255 * a > p[3] ? 255 * a : p[3]); }
    }
}

/* ------------------------------------------------------------------ grains: where sand sits for a picture */
static uint64_t hilbert(uint32_t x, uint32_t y, uint32_t n) {
    uint64_t d = 0;
    for (uint32_t s = n / 2; s > 0; s /= 2) {
        uint32_t rx = (x & s) > 0, ry = (y & s) > 0;
        d += (uint64_t) s * s * ((3 * rx) ^ ry);
        if (!ry) { if (rx) { x = s - 1 - x; y = s - 1 - y; } uint32_t t = x; x = y; y = t; }
    }
    return d;
}
typedef struct { uint64_t key; float x, y, v; } Grain;
static int grain_cmp(const void *a, const void *b) { uint64_t x = ((Grain *) a)->key, y = ((Grain *) b)->key; return x < y ? -1 : x > y; }

static void homes(const float *img, int w, int h, int n, float *out) {
    double *cum = malloc(sizeof *cum * (size_t) w * h); double tot = 0;
    for (int i = 0; i < w * h; i++) { tot += img[i] > 0 ? pow(img[i], 1.2) : 0; cum[i] = tot; }
    if (n <= 0) { free(cum); return; }
    if (tot <= 0) { memset(out, 0, sizeof *out * 3 * n); free(cum); return; }
    Grain *g = malloc(sizeof *g * n);
    uint32_t big = 1; while (big < (uint32_t) (w > h ? w : h)) big <<= 1;
    for (int k = 0; k < n; k++) {
        double r = frand() * tot; int lo = 0, hi = w * h - 1;
        while (lo < hi) { int m = (lo + hi) / 2; if (cum[m] < r) lo = m + 1; else hi = m; }
        int px = lo % w, py = lo / w;
        g[k] = (Grain){ hilbert(px, py, big), (px + frand()) / w, (py + frand()) / h, img[lo] };
    }
    qsort(g, n, sizeof *g, grain_cmp);
    for (int k = 0; k < n; k++) { out[k * 3] = g[k].x; out[k * 3 + 1] = g[k].y; out[k * 3 + 2] = g[k].v; }
    free(g); free(cum);
}

static void scattered(float *out, int n, float wide) {
    for (int k = 0; k < n; k++) { out[k * 3] = (frand() - 0.5f) * wide + 0.5f; out[k * 3 + 1] = (frand() - 0.5f) * wide + 0.5f; out[k * 3 + 2] = 0; }
}

/* the picture on the right: your own, or the moon (from the old Golem) */
static void make_scene(void) {
    int w = S.W / 2, h = S.H / 2;
    float *a = calloc((size_t) w * h, sizeof *a);
    int bw = (int) (w * 0.42), bh = (int) (h * 0.8);
    const char *p = L("picture");
    int pw = 0, ph = 0; float *pic = NULL;
    if (strcmp(p, "moon")) {
        int iw, ih, ch;
        unsigned char *im = stbi_load(p[0] == '~' && getenv("HOME") ? p : p, &iw, &ih, &ch, 1);
        if (im) {
            float s = fminf((float) bw / iw, (float) bh / ih); pw = (int) (iw * s); ph = (int) (ih * s);
            pic = calloc((size_t) pw * ph, sizeof *pic);
            for (int y = 0; y < ph; y++) for (int x = 0; x < pw; x++) pic[y * pw + x] = im[(int) (y / s) * iw + (int) (x / s)] / 255.0f;
            stbi_image_free(im);
        }
    }
    if (!pic) {
        int s = bw < bh ? bw : bh; pw = ph = s; pic = calloc((size_t) s * s, sizeof *pic);
        for (int j = 0; j < s; j++) for (int i = 0; i < s; i++) {
            float x = -1 + 2.0f * i / (s - 1), y = -1 + 2.0f * j / (s - 1);
            float r = hypotf(x, y) / 0.8f, z = sqrtf(fmaxf(0, 1 - r * r));
            pic[j * s + i] = r < 1 ? 0.05f + 0.95f * powf(fmaxf(0, fminf(1, -0.5f * x + 0.4f * y + 0.7f * z)), 0.8f) : 0;
        }
    }
    int top = (h - ph) / 2, left = (int) (w * 0.53) + (bw - pw) / 2;
    for (int y = 0; y < ph; y++) for (int x = 0; x < pw; x++)
        if (top + y >= 0 && top + y < h && left + x >= 0 && left + x < w) a[(top + y) * w + left + x] = pic[y * pw + x];
    free(pic);
    if (!S.scene) S.scene = calloc(N_PIC * 3, sizeof *S.scene);
    if (S.sandy) homes(a, w, h, N_PIC, S.scene); else memset(S.scene, 0, sizeof *S.scene * N_PIC * 3);
    free(a);
}

/* ------------------------------------------------------------------ the look */
static bool on_battery(void) {
    char p[256]; FILE *f;
    for (int i = 0; i < 4; i++) {
        snprintf(p, sizeof p, "/sys/class/power_supply/BAT%d/status", i);
        if ((f = fopen(p, "r"))) { char s[32] = ""; if (fgets(s, sizeof s, f)) {} fclose(f); if (!strncmp(s, "Discharging", 11)) return true; }
    }
    return false;
}
static void apply_look(void) {
    S.ink = !strcmp(L("face"), "negative");
    if (S.ink) { S.t_void = hexrgb("#f4f4f1"); S.t_shade = hexrgb("#dadad6"); S.t_mist = hexrgb("#707070"); S.t_text = hexrgb("#202020"); S.t_pale = hexrgb("#000000"); }
    else { S.t_void = hexrgb(L("void")); S.t_shade = hexrgb(L("shade")); S.t_mist = hexrgb(L("mist")); S.t_text = hexrgb(L("text")); S.t_pale = hexrgb(L("pale")); }
    snprintf(S.anim, sizeof S.anim, "%s", L("animations"));
    if (!strcmp(S.anim, "auto")) {                            /* AUTO: no sand when the processor draws (no graphics driver) */
        const char *r = SDL_GL_GetCurrentContext() ? (const char *) glGetString(GL_RENDERER) : NULL;
        bool soft = r && (strstr(r, "softpipe") || strstr(r, "llvmpipe") || strstr(r, "Software"));
        snprintf(S.anim, sizeof S.anim, "%s", soft ? "ultra-light" : on_battery() ? "light" : "high");
    }
    S.sandy = strcmp(S.anim, "ultra-light") != 0;
    const char *d = L("drift"); S.drift = (!strcmp(d, "off") ? 0 : !strcmp(d, "strong") ? 1.2f : 0.6f) * (strcmp(S.anim, "high") ? 0 : 1);
    const char *du = L("dust"); S.n_dust = !S.sandy ? 0 : !strcmp(du, "off") ? 0 : !strcmp(du, "sparse") ? 1200 : !strcmp(du, "dense") ? 4000 : 2500;
    if (!strcmp(S.anim, "light")) S.n_dust /= 2;
    S.trans = !strcmp(L("transitions"), "on") && S.sandy;
    const char *ts = L("transition_speed"); S.trans_len = !strcmp(ts, "slow") ? 0.8f : !strcmp(ts, "fast") ? 0.25f : 0.45f;
    S.lamp_on = !strcmp(L("lamp"), "on");
    const char *ls = L("lamp_size"); S.lamp_size = !strcmp(ls, "small") ? 0.10f : !strcmp(ls, "big") ? 0.24f : 0.16f;
    const char *lg = L("lamp_glow"); S.lamp_glow = !strcmp(lg, "soft") ? 0.6f : !strcmp(lg, "bright") ? 1.6f : 1.0f;
    const char *lsp = L("lamp_speed"); S.lamp_speed = !strcmp(lsp, "slow") ? 0.07f : !strcmp(lsp, "fast") ? 0.35f : 0.15f;
    S.shine = !strcmp(L("shine"), "on") ? 1 : 0;
    S.ring = !strcmp(L("ring"), "on");
    S.diamond = !strcmp(L("diamond"), "on");
    S.fps = atoi(L("smoothness")); if (S.fps < 10) S.fps = 60;
    const char *nl = L("night_light");
    S.night_on = strcmp(nl, "off") != 0;
    if (!strcmp(nl, "warm")) { S.night[0] = 1; S.night[1] = 0.88f; S.night[2] = 0.72f; } else { S.night[0] = 1; S.night[1] = 0.78f; S.night[2] = 0.55f; }
    S.red = !strcmp(L("red_alert"), "dark-red") ? (RGB){ 150, 20, 20 } : S.t_pale;
    const char *fsz = L("font_size"); S.font_scale = !strcmp(fsz, "small") ? 0.85f : !strcmp(fsz, "big") ? 1.2f : !strcmp(fsz, "huge") ? 1.45f : 1.0f;
    fonts();
    make_scene();
    S.dirty = true;
}

/* ------------------------------------------------------------------ the tabs: the file's, MIMIC, MISTAKES */
static void free_live(void) {
    for (int i = 0; i < S.nlives; i++) { free(S.lives[i].value); free(S.lives[i].pick); free(S.lives[i].msg); free(S.lives[i].buf); }
    free(S.lives); S.lives = NULL; S.nlives = 0;
}
static void add_row(Page *p, int kind, const char *label, const char *help, const char *look_key) {
    p->rows = realloc(p->rows, sizeof *p->rows * (p->nrows + 1));
    Row *r = &p->rows[p->nrows++]; memset(r, 0, sizeof *r);
    r->kind = kind; snprintf(r->label, sizeof r->label, "%s", label); r->help = help ? strdup(help) : NULL; r->look_key = look_key;
    strcpy(r->where, "built in");
}
static void build_tabs(void) {
    static const char *groups[][10] = {
        { "Face and colour", "face", "night_light", "red_alert", "void", "shade", "mist", "text", "pale", NULL },
        { "Animations", "animations", "drift", "dust", "transitions", "transition_speed", "smoothness", "waking", "idle", NULL },
        { "Cursor", "lamp", "lamp_size", "lamp_glow", "lamp_speed", "ring", "shine", "diamond", NULL },
        { "Text", "font", "font_size", NULL },
        { "Start picture", "picture", NULL },
        { "Keys", "back_key", "close_key", NULL },
        { "Sounds", "sounds", "sound_volume", NULL },
    };
    /* (the MIMIC and MISTAKES tabs are rebuilt each time) */
    for (int p = 0; p < S.mimic.npages; p++) { for (int i = 0; i < S.mimic.pages[p].nrows; i++) free(S.mimic.pages[p].rows[i].help); free(S.mimic.pages[p].rows); }
    free(S.mimic.pages); memset(&S.mimic, 0, sizeof S.mimic);
    for (int p = 0; p < S.mistakes.npages; p++) { for (int i = 0; i < S.mistakes.pages[p].nrows; i++) free(S.mistakes.pages[p].rows[i].help); free(S.mistakes.pages[p].rows); }
    free(S.mistakes.pages); memset(&S.mistakes, 0, sizeof S.mistakes);
    strcpy(S.mimic.name, "MIMIC"); S.mimic.builtin = true;
    int ng = sizeof groups / sizeof groups[0];
    S.mimic.pages = calloc(ng, sizeof *S.mimic.pages); S.mimic.npages = ng;
    for (int g = 0; g < ng; g++) {
        Page *p = &S.mimic.pages[g];
        snprintf(p->name, sizeof p->name, "%s", groups[g][0]);
        snprintf(p->about, sizeof p->about, "Lantern's own look. Saved in lantern.conf under `look`.");
        for (int k = 1; groups[g][k]; k++) {
            int li = look_index(groups[g][k]);
            add_row(p, look_free(groups[g][k]) ? K_TEXT : K_CHOICE, LOOK[li].label, LOOK[li].help, LOOK[li].key);
            Row *r = &p->rows[p->nrows - 1];
            for (int c = 0; c < 12 && LOOK[li].choices[c]; c++) snprintf(r->choices[r->nch++], 48, "%s", LOOK[li].choices[c]);
        }
    }
    if (S.conf->nerrors) {
        strcpy(S.mistakes.name, "MISTAKES"); S.mistakes.builtin = true;
        S.mistakes.pages = calloc(1, sizeof *S.mistakes.pages); S.mistakes.npages = 1;
        Page *p = &S.mistakes.pages[0];
        strcpy(p->name, "In lantern.conf");
        snprintf(p->about, sizeof p->about, "Fix these in lantern.conf (the Needle opens it). Everything else still works.");
        for (int i = 0; i < S.conf->nerrors; i++) {
            char where[96]; snprintf(where, sizeof where, "%.95s", S.conf->errors[i]);
            char *colon = strstr(where, ": "); if (colon) *colon = 0;
            add_row(p, K_ERROR, where, colon ? S.conf->errors[i] + (colon - where) + 2 : S.conf->errors[i], NULL);
        }
    }
    free(S.tabs);
    /* the file's own MIMIC tab (if it has one) gets the built-in look pages after its own */
    static Page *merged; free(merged); merged = NULL;
    int own = -1;
    for (int i = 0; i < S.conf->ntabs; i++) if (!strcasecmp(S.conf->tabs[i].name, "MIMIC")) own = i;
    S.ntabs = S.conf->ntabs + (own < 0 ? 1 : 0) + (S.conf->nerrors ? 1 : 0);
    S.tabs = calloc(S.ntabs, sizeof *S.tabs);
    int k = 0;
    if (own >= 0) {
        Tab *f = &S.conf->tabs[own];
        merged = calloc(f->npages + S.mimic.npages, sizeof *merged);
        memcpy(merged, f->pages, sizeof *merged * f->npages);
        memcpy(merged + f->npages, S.mimic.pages, sizeof *merged * S.mimic.npages);
        for (int i = 0; i < S.conf->ntabs; i++) {
            S.tabs[k] = S.conf->tabs[i];
            if (i == own) { S.tabs[k].pages = merged; S.tabs[k].npages = f->npages + S.mimic.npages; }
            k++;
        }
    } else {
        int at = S.conf->ntabs;                               /* MIMIC goes after WEAVE, or at the end */
        for (int i = 0; i < S.conf->ntabs; i++) if (!strcasecmp(S.conf->tabs[i].name, "WEAVE")) at = i + 1;
        for (int i = 0; i < S.conf->ntabs; i++) { if (i == at) S.tabs[k++] = S.mimic; S.tabs[k++] = S.conf->tabs[i]; }
        if (at == S.conf->ntabs) S.tabs[k++] = S.mimic;
    }
    if (S.conf->nerrors) S.tabs[k++] = S.mistakes;
    /* every row gets its live state */
    free_live();
    int n = 0;
    for (int t = 0; t < S.ntabs; t++) for (int p = 0; p < S.tabs[t].npages; p++) for (int i = 0; i < S.tabs[t].pages[p].nrows; i++) S.tabs[t].pages[p].rows[i].idx = n++;
    S.lives = calloc(n ? n : 1, sizeof *S.lives); S.nlives = n;
}

static void load(void) {
    snprintf(S.path, sizeof S.path, "%s", conf_path());
    struct stat st;
    if (stat(S.path, &st) != 0) {                             /* first start: the starter file */
        const char *starters[] = { "/usr/local/share/lantern/lantern.conf", "/usr/share/lantern/lantern.conf", "/etc/lantern/lantern.conf", NULL };
        char dir[512]; snprintf(dir, sizeof dir, "%s", S.path); char *sl = strrchr(dir, '/');
        if (sl) { *sl = 0; char cmd[1200]; snprintf(cmd, sizeof cmd, "mkdir -p '%s'", dir); if (system(cmd)) {} }
        for (int i = 0; starters[i]; i++) if (access(starters[i], R_OK) == 0) {
            char cmd[1200]; snprintf(cmd, sizeof cmd, "cp '%s' '%s'", starters[i], S.path); if (system(cmd)) {} break;
        }
    }
    Conf *old = S.conf;
    S.conf = conf_load(S.path);
    for (int i = 0; i < 16; i++) S.mtimes[i] = 0;
    for (int i = 0; i < S.conf->nfiles; i++) if (stat(S.conf->files[i], &st) == 0) S.mtimes[i] = st.st_mtime;
    build_tabs();
    conf_free(old);
}

static bool changed(void) {
    struct stat st;
    if (!S.conf->nfiles) return stat(S.path, &st) == 0;
    for (int i = 0; i < S.conf->nfiles; i++) if (stat(S.conf->files[i], &st) != 0 || st.st_mtime != S.mtimes[i]) return true;
    return false;
}

/* ------------------------------------------------------------------ sounds (soft tones, made here) */
static void sound(const char *kind) {
    if (strcmp(L("sounds"), "on")) return;
    char path[512]; snprintf(path, sizeof path, "%s/lantern-%s.wav", rdir(), kind);
    if (access(path, R_OK) != 0) {
        bool move = !strcmp(kind, "move"); float f0 = move ? 660 : 520, f1 = move ? 700 : 880; int ms = move ? 45 : 120;
        int n = 44100 * ms / 1000; FILE *f = fopen(path, "wb"); if (!f) return;
        int32_t sz = 36 + n * 2; int16_t one = 1, bits = 16; int32_t rate = 44100, brate = 88200, sixteen = 16; int16_t align = 2;
        fwrite("RIFF", 1, 4, f); fwrite(&sz, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); fwrite(&sixteen, 4, 1, f);
        fwrite(&one, 2, 1, f); fwrite(&one, 2, 1, f); fwrite(&rate, 4, 1, f); fwrite(&brate, 4, 1, f); fwrite(&align, 2, 1, f); fwrite(&bits, 2, 1, f);
        fwrite("data", 1, 4, f); int32_t ds = n * 2; fwrite(&ds, 4, 1, f);
        for (int i = 0; i < n; i++) { int16_t v = (int16_t) (9000 * sinf(2 * M_PI * (f0 + (f1 - f0) * i / n) * i / 44100.0f) * expf(-5.0f * i / n)); fwrite(&v, 2, 1, f); }
        fclose(f);
    }
    char cmd[700]; int vol = atoi(L("sound_volume"));
    snprintf(cmd, sizeof cmd, "(command -v pw-play >/dev/null && pw-play --volume %.2f '%s') || aplay -q '%s' 2>/dev/null", vol / 100.0, path, path);
    launch(cmd);
}

/* ------------------------------------------------------------------ the sand on the GPU */
static void load_grains(const float *from, const float *to, double length, float slow, float layer0) {
    float *buf = malloc(sizeof *buf * N_ALL * 8);
    for (int k = 0; k < N_ALL; k++) {
        const float *f, *t; float dz = 1;
        if (k < N_WORDS + N_PIC) { f = &from[k * 3]; t = &to[k * 3]; }
        else { f = t = &S.dust[(k - N_WORDS - N_PIC) * 3]; dz = (k - N_WORDS - N_PIC) < S.n_dust ? 1 : 0; }
        float layer = k < N_WORDS ? layer0 : k < N_WORDS + N_PIC ? (layer0 == 0 ? 1 : 2) : 3;
        float *o = &buf[k * 8];
        o[0] = f[0]; o[1] = f[1]; o[2] = f[2] * dz; o[3] = t[0]; o[4] = t[1]; o[5] = t[2] * dz; o[6] = S.seeds[k]; o[7] = layer;
    }
    glBindBuffer(GL_ARRAY_BUFFER, S.vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof *buf * N_ALL * 8, buf);
    free(buf);
    memcpy(S.grains_cur, to, sizeof *to * (N_WORDS + N_PIC) * 3);
    S.fly_t0 = now(); S.fly_len = length > 0.01 ? length : 0.01; S.slow = slow;
}

/* ------------------------------------------------------------------ the menu */
static int menu_y0(void) { return 0; }
static void menu_layout(float *y0, float *step) { if (S.nitems <= 5) { *y0 = 0.30f; *step = 0.11f; } else { *y0 = 0.22f; *step = 0.085f; } }
static float menu_px(void) { float y0, st; menu_layout(&y0, &st); return S.H * st * 0.6f * S.font_scale; }

static void menu_homes(float *out) {
    int w = S.W / 2, h = S.H / 2;
    float y0, step; menu_layout(&y0, &step);
    int n = !strcmp(S.anim, "high") ? N_WORDS : N_WORDS / 2;
    int mark = S.diamond ? n / 14 : 0;
    float *img = malloc(sizeof *img * w * h);
    float mass[64]; int count = S.nitems < 64 ? S.nitems : 64; double tot = 0;
    float **imgs = calloc(count + 1, sizeof *imgs);
    for (int i = 0; i < count; i++) {
        imgs[i] = calloc((size_t) w * h, sizeof *img);
        draw_text(NULL, imgs[i], w, h, w * 0.09f, h * (y0 + i * step) + menu_px() / 4, S.items[i].word, (RGB){ 0 }, menu_px() / 2, 'l', 1);
        double m = 0; for (int p = 0; p < w * h; p++) m += imgs[i][p]; mass[i] = (float) m + 1e-6f; tot += mass[i];
    }
    int k = 0;
    for (int i = 0; i < count; i++) {
        int c = (int) (mass[i] / tot * (n - mark));
        homes(imgs[i], w, h, c, &out[k * 3]);
        float glow = i == S.sel ? 1.0f : 0.55f;
        for (int j = 0; j < c; j++) out[(k + j) * 3 + 2] *= glow;
        k += c;
    }
    if (mark && count) {
        memset(img, 0, sizeof *img * w * h);
        float cy = h * (y0 + S.sel * step) + menu_px() / 4, r = menu_px() / 2 * 0.22f;
        diamond(NULL, img, w, h, w * 0.09f - menu_px() / 2 * 0.95f, cy, r, (RGB){ 0 });
        homes(img, w, h, mark, &out[k * 3]); k += mark;
    }
    for (; k < N_WORDS; k++) { int src = k > 0 ? rand() % k : 0; out[k * 3] = k > 0 ? out[src * 3] : 0.5f; out[k * 3 + 1] = k > 0 ? out[src * 3 + 1] : 0.5f; out[k * 3 + 2] = 0; }
    for (int i = 0; i < count; i++) free(imgs[i]);
    free(imgs); free(img);
}

static void menu_load_sand(double length, float slow, bool gather) {
    if (!S.sandy) { S.dirty = true; return; }
    float *to = malloc(sizeof *to * (N_WORDS + N_PIC) * 3), *from = malloc(sizeof *from * (N_WORDS + N_PIC) * 3);
    menu_homes(to); memcpy(&to[N_WORDS * 3], S.scene, sizeof *to * N_PIC * 3);
    if (gather) scattered(from, N_WORDS + N_PIC, 1.0f);
    else memcpy(from, S.grains_cur, sizeof *from * (N_WORDS + N_PIC) * 3);
    load_grains(from, to, length, slow, 0);
    free(to); free(from);
    S.sand_goal = 1;
}

static int open_programs(void) {             /* ask lantern which programs are open */
    S.nprog = 0;
    char *list = ask_lantern("list");
    if (!list) return 0;
    for (char *l = strtok(list, "\n"); l && S.nprog < 63; l = strtok(NULL, "\n")) {
        int id; char app[128] = "";
        if (sscanf(l, "%d %127s", &id, app) < 2 || !strcmp(l, "ok")) continue;
        S.prog_ids[S.nprog] = id;
        for (char *p = app; *p; p++) *p = toupper((unsigned char) *p);
        char *dot = strrchr(app, '.'); const char *nm = dot ? dot + 1 : app;   /* org.mozilla.firefox: FIREFOX */
        snprintf(S.prog_items[S.nprog].word, 48, "%s", nm);
        snprintf(S.prog_items[S.nprog].action, 512, "focus %d", id);
        S.nprog++;
    }
    free(list);
    return S.nprog;
}

static Word S_items_main[64];
static void show_menu(const char *name, bool gather, int sel) {
    S.mode = M_MENU; S.in_continue = false;
    Menu *m = conf_menu(S.conf, name); if (!m) m = conf_menu(S.conf, "main");
    snprintf(S.menu_name, sizeof S.menu_name, "%s", m->name);
    int progs = open_programs();
    S.nitems = 0;
    for (int i = 0; i < m->nwords && S.nitems < 64; i++) {
        if (!strncmp(m->words[i].action, "continue", 8) && !progs) continue;   /* CONTINUE: only while something is open */
        S_items_main[S.nitems++] = m->words[i];
    }
    S.items = S_items_main;
    S.sel = sel < S.nitems ? sel : 0;
    S.erase_goal = 0; S.idle = false;
    S.crisp_goal = S.sandy ? 0 : 1;
    menu_load_sand(gather ? 2.6 : S.trans_len * 2, 1.0f, gather);
    S.dirty = true;
}

static void show_continue(void) {
    open_programs();
    S.in_continue = true;
    S.nitems = 0;
    for (int i = 0; i < S.nprog; i++) S_items_main[S.nitems++] = S.prog_items[i];
    snprintf(S_items_main[S.nitems].word, 48, "BACK"); snprintf(S_items_main[S.nitems].action, 512, "back"); S.nitems++;
    S.items = S_items_main; S.sel = 0;
    menu_load_sand(S.trans_len * 2, 1.0f, false);
}

static void leave(const char *then) {     /* the words scatter, then Lantern lets the program have the screen */
    if (S.sandy) {
        float *to = malloc(sizeof *to * (N_WORDS + N_PIC) * 3);
        scattered(to, N_WORDS + N_PIC, 2.2f);
        load_grains(S.grains_cur, to, 0.35, 1.0f, 0);
        free(to);
    }
    S.crisp_goal = 0;
    free(S.after); S.after = then ? strdup(then) : strdup("");
    S.leaving = true;
}

static void open_panel(const char *target);
static void open_info(const char *dir);
static void menu_choose(void) {
    if (!S.nitems) return;
    Word *w = &S.items[S.sel];
    S.pulse_t0 = now(); sound("choose");
    const char *a = w->action;
    if (!strncmp(a, "continue", 8)) show_continue();
    else if (!strncmp(a, "focus ", 6)) { char m[64]; snprintf(m, sizeof m, "focus %d", atoi(a + 6)); leave(m); }
    else if (!strncmp(a, "panel", 5)) open_panel(a[5] ? a + 6 : NULL);
    else if (!strncmp(a, "info", 4)) open_info(a[4] ? a + 5 : NULL);
    else if (!strncmp(a, "menu ", 5)) show_menu(a + 5, false, 0);
    else if (!strcmp(a, "back")) show_menu("main", false, 0);
    else if (!strncmp(a, "run ", 4)) { char m[600]; snprintf(m, sizeof m, "run %s", a + 4); leave(m); }
    else { char m[600]; snprintf(m, sizeof m, "run %s", a); leave(m); }
}


/* ------------------------------------------------------------------ INFO: the reader (shelves of guides) */
static int cmpstr(const void *a, const void *b) { return strcmp((const char *) a, (const char *) b); }
static void info_title(const char *path, char *out, int n) {
    FILE *f = fopen(path, "r"); char l[512];
    const char *b = strrchr(path, '/'); snprintf(out, n, "%s", b ? b + 1 : path);
    char *dot = strrchr(out, '.'); if (dot) *dot = 0;
    if (!f) return;
    while (fgets(l, sizeof l, f)) if (l[0] == '#' && l[1] == ' ') { l[strcspn(l, "\n")] = 0; snprintf(out, n, "%s", l + 2); break; }
    fclose(f);
}
static bool contains_ci(const char *path, const char *q) {
    if (!*q) return true;
    FILE *f = fopen(path, "r"); if (!f) return false;
    char l[1024]; bool hit = false;
    while (!hit && fgets(l, sizeof l, f)) if (strcasestr(l, q)) hit = true;
    fclose(f); return hit;
}
static void info_list(void) {                 /* the guides on this shelf (or, while finding, on every shelf) */
    S.nguides = 0;
    for (int sh = 0; sh < S.nshelves; sh++) {
        if (!S.query[0] && sh != S.shelf) continue;
        char d[700]; snprintf(d, sizeof d, "%s/%s", S.info_dir, S.shelves[sh]);
        char cmd[800]; snprintf(cmd, sizeof cmd, "ls '%s' 2>/dev/null", d);
        FILE *p = popen(cmd, "r"); if (!p) continue;
        char name[256];
        while (fgets(name, sizeof name, p) && S.nguides < 256) {
            name[strcspn(name, "\n")] = 0;
            if (!strstr(name, ".md") && !strstr(name, ".txt")) continue;
            snprintf(S.guides[S.nguides], 256, "%.500s/%s", d, name);
            if (!contains_ci(S.guides[S.nguides], S.query)) continue;
            info_title(S.guides[S.nguides], S.gtitle[S.nguides], 96);
            S.nguides++;
        }
        pclose(p);
    }
    if (S.guide >= S.nguides) S.guide = 0;
}
static void info_load(void) {               /* the chosen guide, wrapped to the reading column */
    for (int i = 0; i < S.nlines; i++) free(S.lines[i]);
    free(S.lines); S.lines = NULL; S.nlines = 0; S.scroll = 0;
    if (!S.nguides) return;
    FILE *f = fopen(S.guides[S.guide], "r"); if (!f) return;
    float base = fmaxf(11, fminf(22, S.H / 52.0f)) * S.font_scale * S.H / 1080.0f * 1.6f * 0.85f;
    float width = S.W * 0.58f;
    char l[4096]; bool code = false;
    while (fgets(l, sizeof l, f)) {
        l[strcspn(l, "\n")] = 0;
        if (!strncmp(l, "```", 3)) { code = !code; continue; }
        char kind = code ? 'c' : l[0] == '#' ? 'h' : (l[0] == '-' || l[0] == '*') && l[1] == ' ' ? 'b' : l[0] == '|' ? 't' : 'p';
        char *t = l; while (*t == '#') t++; while (*t == ' ' && kind == 'h') t++;
        char clean[4096]; size_t k = 0;                 /* plain words: no ** or ` marks, links as their words */
        for (char *c = t; *c && k < sizeof clean - 1; c++) {
            if (!code && (*c == '*' || *c == '`')) continue;
            if (!code && *c == ']' && c[1] == '(') { while (*c && *c != ')') c++; if (!*c) break; continue; }
            if (!code && *c == '[') continue;
            clean[k++] = *c;
        }
        clean[k] = 0;
        if (kind == 'b') { clean[0] = 0; char tmp[4096]; snprintf(tmp, sizeof tmp, "·  %s", t + 2); k = 0; for (char *c = tmp; *c && k < sizeof clean - 1; c++) { if (*c == '*' || *c == '`') continue; clean[k++] = *c; } clean[k] = 0; }
        /* wrap by measuring words */
        char *w = clean; char cur[4096] = "";
        if (!*w) { S.lines = realloc(S.lines, sizeof *S.lines * (S.nlines + 1)); S.lines[S.nlines++] = strdup("p"); continue; }
        while (*w) {
            char word[512]; int n = 0; while (*w && *w != ' ' && n < 511) word[n++] = *w++; word[n] = 0; while (*w == ' ') w++;
            char test[4096]; snprintf(test, sizeof test, "%s%s%s", cur, *cur ? " " : "", word);
            if (*cur && text_width(test, base * (kind == 'h' ? 1.15f : 1)) > width) {
                char *ln = malloc(strlen(cur) + 2); sprintf(ln, "%c%s", kind, cur);
                S.lines = realloc(S.lines, sizeof *S.lines * (S.nlines + 1)); S.lines[S.nlines++] = ln;
                snprintf(cur, sizeof cur, "%s%s", kind == 'b' ? "   " : "", word);
            } else snprintf(cur, sizeof cur, "%s", test);
        }
        char *ln = malloc(strlen(cur) + 2); sprintf(ln, "%c%s", kind, cur);
        S.lines = realloc(S.lines, sizeof *S.lines * (S.nlines + 1)); S.lines[S.nlines++] = ln;
    }
    fclose(f);
}
static void open_info(const char *dir) {
    const char *d = dir && *dir ? dir : getenv("LANTERN_INFO");
    if (!d || !*d) d = access("/usr/local/share/lantern/info", R_OK) == 0 ? "/usr/local/share/lantern/info" : "/usr/share/lantern/info";
    snprintf(S.info_dir, sizeof S.info_dir, "%s", d);
    S.nshelves = 0;
    char cmd[700]; snprintf(cmd, sizeof cmd, "ls '%s' 2>/dev/null", S.info_dir);
    FILE *p = popen(cmd, "r");
    if (p) { char n[64]; while (fgets(n, sizeof n, p) && S.nshelves < 8) { n[strcspn(n, "\n")] = 0; struct stat st; char full[700]; snprintf(full, sizeof full, "%s/%s", S.info_dir, n); if (stat(full, &st) == 0 && S_ISDIR(st.st_mode)) snprintf(S.shelves[S.nshelves++], 48, "%s", n); } pclose(p); }
    qsort(S.shelves, S.nshelves, sizeof S.shelves[0], cmpstr);
    for (int i = 0; i < S.nshelves; i++) if (!strcasecmp(S.shelves[i], "LEARN")) { char t[48]; memcpy(t, S.shelves[0], 48); memcpy(S.shelves[0], S.shelves[i], 48); memcpy(S.shelves[i], t, 48); }
    S.mode = M_READ; S.shelf = 0; S.guide = 0; S.reading_text = false; S.query[0] = 0; S.typing_query = false;
    info_list(); info_load();
    S.crisp_goal = 1; S.sand_goal = 0; S.dirty = true;
}
static unsigned char *read_picture(void) {
    int W = S.W, H = S.H;
    drawn_reset();
    memset(S.crisp, 0, (size_t) W * H * 4);
    float base = fmaxf(11, fminf(22, H / 52.0f)) * S.font_scale * H / 1080.0f * 1.6f;
    float f = base, fs = base * 0.8f, ft = base * 1.15f, fr = base * 0.85f;
    int M = (int) (W * 0.06f), LH = (int) (base * 2.1f), RL = (int) (fr * 1.6f);
    draw_text(S.crisp, NULL, W, H, M, H * 0.06f, "SHADOW LANTERN · INFO", S.t_mist, fs, 'l', 1);
    float x = M;
    if (S.query[0] || S.typing_query) { char q[160]; snprintf(q, sizeof q, "FIND: %s%s", S.query, S.typing_query ? "▏" : ""); draw_text(S.crisp, NULL, W, H, x, H * 0.11f, q, S.t_pale, ft, 'l', 1); }
    else for (int i = 0; i < S.nshelves; i++) {
        bool on = i == S.shelf;
        float x1 = draw_text(S.crisp, NULL, W, H, x, H * 0.11f, S.shelves[i], on ? S.t_pale : S.t_mist, ft, 'l', 1);
        if (on) rect((int) x, (int) (H * 0.11f + ft * 0.55f), (int) x1, (int) (H * 0.11f + ft * 0.55f) + 2, S.t_pale);
        x = x1 + LH * 1.1f;
    }
    int y0 = (int) (H * 0.2f), LX = M, RX = M + (int) (W * 0.28f);
    int vis = (int) (H * 0.62f) / LH;
    int top = S.guide - vis + 1 > 0 ? S.guide - vis + 1 : 0;
    for (int i = top; i < S.nguides && i < top + vis; i++) {
        int y = y0 + (i - top) * LH; bool on = i == S.guide;
        if (on && !S.reading_text) rect(LX - 10, y - LH / 2 + 2, RX - 30, y + LH / 2 - 2, S.t_shade);
        char t[64]; snprintf(t, sizeof t, "%.40s", S.gtitle[i]);
        draw_text(S.crisp, NULL, W, H, LX + (on ? 22 : 0), y, t, on ? S.t_pale : S.t_mist, f, 'l', 1);
        if (on && S.diamond) diamond(S.crisp, NULL, W, H, LX + 6, y, f * 0.22f, S.t_pale);
    }
    if (!S.nguides) draw_text(S.crisp, NULL, W, H, LX, y0, S.query[0] ? "Nothing found." : "No guides here yet.", S.t_mist, f, 'l', 1);
    int rvis = (int) (H * 0.62f) / RL;
    for (int i = S.scroll; i < S.nlines && i < S.scroll + rvis; i++) {
        const char *l = S.lines[i]; char k = l[0];
        RGB c = k == 'h' ? S.t_pale : k == 'c' || k == 't' ? S.t_mist : S.t_text;
        draw_text(S.crisp, NULL, W, H, RX, y0 + (i - S.scroll) * RL, l + 1, c, k == 'h' ? fr * 1.15f : fr, 'l', 1);
    }
    if (S.nlines > rvis) { char b[48]; snprintf(b, sizeof b, "%d%%", (S.scroll + rvis) * 100 / S.nlines > 100 ? 100 : (S.scroll + rvis) * 100 / S.nlines); draw_text(S.crisp, NULL, W, H, W - M, H * 0.84f, b, S.t_mist, fs, 'r', 1); }
    draw_text(S.crisp, NULL, W, H, M, H * 0.92f, S.reading_text ? "↑↓ read    PgUp PgDn a page    Esc the list" : "Q E shelves    ↑↓ choose    → read    F find    Esc menu", S.t_pale, fs, 'l', 1);
    S.lamp_row[0] = S.reading_text ? RX - 20 : LX - 2; S.lamp_row[1] = S.reading_text ? y0 : y0 + (S.guide - top) * LH;
    return S.crisp;
}
static void read_key(SDL_Keycode k, bool back) {
    int rvis = (int) (S.H * 0.62f) / (int) (fmaxf(11, fminf(22, S.H / 52.0f)) * S.font_scale * S.H / 1080.0f * 1.6f * 0.85f * 1.6f);
    if (S.typing_query) {
        if (k == SDLK_RETURN || k == SDLK_KP_ENTER) S.typing_query = false;
        else if (k == SDLK_ESCAPE) { S.typing_query = false; S.query[0] = 0; info_list(); info_load(); }
        else if (k == SDLK_BACKSPACE && *S.query) { S.query[strlen(S.query) - 1] = 0; info_list(); info_load(); }
        S.dirty = true; return;
    }
    if (S.reading_text) {
        if (k == SDLK_DOWN) S.scroll = S.scroll + 1 < S.nlines ? S.scroll + 1 : S.scroll;
        else if (k == SDLK_UP) S.scroll = S.scroll > 0 ? S.scroll - 1 : 0;
        else if (k == SDLK_PAGEDOWN || k == SDLK_SPACE) S.scroll = S.scroll + rvis < S.nlines ? S.scroll + rvis : S.scroll;
        else if (k == SDLK_PAGEUP) S.scroll = S.scroll > rvis ? S.scroll - rvis : 0;
        else if (back || k == SDLK_LEFT) S.reading_text = false;
        S.dirty = true; return;
    }
    if (k == SDLK_F || k == SDLK_SLASH) { S.typing_query = true; S.query[0] = 0; }
    else if ((k == SDLK_Q || k == SDLK_E) && S.nshelves && !S.query[0]) { S.shelf = (S.shelf + (k == SDLK_E ? 1 : -1) + S.nshelves) % S.nshelves; S.guide = 0; info_list(); info_load(); sound("move"); }
    else if ((k == SDLK_UP || k == SDLK_DOWN) && S.nguides) { S.guide = (S.guide + (k == SDLK_DOWN ? 1 : -1) + S.nguides) % S.nguides; info_load(); sound("move"); }
    else if ((k == SDLK_RIGHT || k == SDLK_RETURN || k == SDLK_KP_ENTER) && S.nlines) { S.reading_text = true; sound("choose"); }
    else if (back) { if (S.query[0]) { S.query[0] = 0; info_list(); info_load(); } else show_menu("main", false, 0); }
    S.dirty = true;
}

/* ------------------------------------------------------------------ FATE: the panel */
static Tab *cur_tab(void) { return &S.tabs[S.tab % S.ntabs]; }
static Page *cur_page(void) { Tab *t = cur_tab(); return t->npages ? &t->pages[S.page % t->npages] : NULL; }
static Live *live(Row *r) { return &S.lives[r->idx]; }
static void setstr(char **p, const char *v) { free(*p); *p = v ? strdup(v) : NULL; }

static void read_row(Row *r) {
    Live *lv = live(r);
    if (r->look_key) { setstr(&lv->value, L(r->look_key)); if (!lv->touched) setstr(&lv->pick, lv->value); return; }
    if (!r->read || lv->reading) return;
    lv->reading = true;
    job(E_VALUE, r->idx, r->read, r->admin, 8, NULL);
}
/* a live page: its rows come from a command (lines: KIND|label|value|action|help; KIND row, ask, secret, sure, text) */
enum { E_ROWS = 10 };
static void load_live_page(Page *p) {
    if (!p->rows_cmd) return;
    int id = (int) (p - (Page *) 0) ;               /* (unused) */
    (void) id;
    for (int t = 0; t < S.ntabs; t++) for (int k = 0; k < S.tabs[t].npages; k++) if (&S.tabs[t].pages[k] == p)
        job(E_ROWS, t * 1000 + k, p->rows_cmd, false, 15, NULL);
}
static void got_rows(int code, bool ok, char *out) {
    int t = code / 1000, k = code % 1000;
    if (t >= S.ntabs || k >= S.tabs[t].npages) return;
    Page *p = &S.tabs[t].pages[k];
    for (int i = 0; i < p->nrows; i++) { free(p->rows[i].help); free(p->rows[i].value0); }
    free(p->rows); p->rows = NULL; p->nrows = 0;
    if (!ok) {
        p->rows = calloc(1, sizeof *p->rows); p->nrows = 1;
        Row *r = &p->rows[0]; r->kind = K_ERROR; snprintf(r->label, sizeof r->label, "This page couldn't load"); r->help = strdup(out);
    } else for (char *save = NULL, *l = strtok_r(out, "\n", &save); l; l = strtok_r(NULL, "\n", &save)) {
        char *f[5] = { 0 }; int n = 0; f[n++] = l;
        for (char *c = l; *c && n < 5; c++) if (*c == '|') { *c = 0; f[n++] = c + 1; }
        if (n < 2) continue;
        p->rows = realloc(p->rows, sizeof *p->rows * (p->nrows + 1));
        Row *r = &p->rows[p->nrows++]; memset(r, 0, sizeof *r);
        const char *kind = f[0];
        r->kind = !strcmp(kind, "text") ? K_SHOW : (!strcmp(kind, "ask") || !strcmp(kind, "secret")) ? K_TEXT : K_ACTION;
        r->secret = !strcmp(kind, "secret");
        snprintf(r->label, sizeof r->label, "%s", f[1]);
        r->value0 = strdup(n > 2 ? f[2] : "");
        snprintf(r->action, sizeof r->action, "%s", n > 3 ? f[3] : "");
        r->help = n > 4 && *f[4] ? strdup(f[4]) : NULL;
        if (r->kind == K_ACTION && !*r->action) r->kind = K_SHOW;
    }
    /* their live states: new ones at the end */
    for (int i = 0; i < p->nrows; i++) {
        S.lives = realloc(S.lives, sizeof *S.lives * (S.nlives + 1));
        memset(&S.lives[S.nlives], 0, sizeof *S.lives);
        p->rows[i].idx = S.nlives++;
        S.lives[p->rows[i].idx].value = strdup(p->rows[i].value0);
    }
    p->loaded = true;
    if (cur_page() == p && S.row >= p->nrows) S.row = p->nrows ? p->nrows - 1 : 0;
    S.dirty = true;
}
static void refresh_page(void) {
    Page *p = cur_page();
    if (p && p->rows_cmd) { load_live_page(p); return; }
    for (int i = 0; p && i < p->nrows; i++) read_row(&p->rows[i]);
}

static Row *row_by_idx(int idx) {
    for (int t = 0; t < S.ntabs; t++) for (int p = 0; p < S.tabs[t].npages; p++) for (int i = 0; i < S.tabs[t].pages[p].nrows; i++)
        if (S.tabs[t].pages[p].rows[i].idx == idx) return &S.tabs[t].pages[p].rows[i];
    return NULL;
}

static unsigned char *panel_picture(void);
static void page_change(bool first) {
    refresh_page();
    unsigned char *img = panel_picture();
    if (S.trans) {
        int w = S.W / 2, h = S.H / 2;
        float *g = malloc(sizeof *g * w * h);
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            unsigned char *p = &img[((y * 2) * S.W + x * 2) * 4];
            float v = (0.299f * p[0] + 0.587f * p[1] + 0.114f * p[2]) / 255.0f * p[3] / 255.0f;
            g[y * w + x] = S.ink ? (p[3] ? 1 - v : 0) : v;
        }
        float *to = malloc(sizeof *to * (N_WORDS + N_PIC) * 3);
        homes(g, w, h, N_WORDS + N_PIC, to);
        float *from = malloc(sizeof *from * (N_WORDS + N_PIC) * 3);
        memcpy(from, (!first && S.panel_homes) ? S.panel_homes : S.grains_cur, sizeof *from * (N_WORDS + N_PIC) * 3);
        if (!S.panel_homes) S.panel_homes = malloc(sizeof *to * (N_WORDS + N_PIC) * 3);
        memcpy(S.panel_homes, to, sizeof *to * (N_WORDS + N_PIC) * 3);
        load_grains(from, to, S.trans_len * (first ? 1.6 : 1.0), 0.4f, 2.0f);
        S.sand_alpha = 1; S.sand_goal = 0; S.crisp_alpha = 0; S.crisp_goal = 1;
        S.crisp_wait = S.fly_t0 + S.fly_len * 0.85;
        free(g); free(to); free(from);
    } else { S.sand_goal = 0; S.crisp_goal = 1; S.crisp_wait = 0; }
    S.dirty = true;
}

static void go_link(const char *to) {
    char t[128] = "", p[128] = "";
    const char *sl = strchr(to, '/');
    if (sl) { snprintf(t, sizeof t, "%.*s", (int) (sl - to), to); snprintf(p, sizeof p, "%s", sl + 1); } else snprintf(t, sizeof t, "%s", to);
    char *a = t, *b = p;
    while (isspace((unsigned char) *a)) a++; for (char *e = a + strlen(a); e > a && isspace((unsigned char) e[-1]);) *--e = 0;
    while (isspace((unsigned char) *b)) b++; for (char *e = b + strlen(b); e > b && isspace((unsigned char) e[-1]);) *--e = 0;
    for (int i = 0; i < S.ntabs; i++) if (!strcasecmp(S.tabs[i].name, a)) {
        S.tab = i; S.page = 0; S.row = 0; S.focus_rows = false;
        if (*b) for (int j = 0; j < S.tabs[i].npages; j++) if (!strcasecmp(S.tabs[i].pages[j].name, b)) { S.page = j; S.focus_rows = true; }
        return;
    }
}

static void open_panel(const char *target) {
    S.mode = M_PANEL;
    if (target && *target) go_link(target);
    page_change(true);
}

static void value_out(Row *r, Live *lv, char *buf, int n) {
    if (r->kind == K_SLIDER && lv->pick) { double v = atof(lv->pick); if (v == floor(v)) snprintf(buf, n, "%.0f", v); else snprintf(buf, n, "%g", v); }
    else snprintf(buf, n, "%s", lv->pick ? lv->pick : "");
}

static void apply_row(Row *r) {
    Live *lv = live(r);
    S.pulse_t0 = now(); sound("choose");
    if (r->look_key) {
        char why[256];
        if (conf_check_look(r->look_key, lv->pick ? lv->pick : "", why, sizeof why)) { setstr(&lv->msg, why); lv->err = true; }
        else if (conf_write_look(S.path, r->look_key, lv->pick)) { setstr(&lv->msg, "couldn't write lantern.conf"); lv->err = true; }
        else { char m[300]; snprintf(m, sizeof m, "✓ %s: %s", r->label, lv->pick); setstr(&lv->msg, m); lv->err = false; }
        lv->touched = false; S.dirty = true;
        return;
    }
    if (r->kind == K_LINK) { go_link(r->to); page_change(false); return; }
    Page *pg = cur_page();
    if (pg && pg->rows_cmd && pg->do_cmd) {               /* a live page's row: `do` with {action}; typed text as $PANEL_INPUT */
        char *cmd = fill(pg->do_cmd, r->action, false);
        char full[2048]; const char *typed = lv->pick && r->kind == K_TEXT ? lv->pick : "";
        snprintf(full, sizeof full, "PANEL_INPUT=\"$FATE_VALUE\" %s", cmd);
        setstr(&lv->msg, "…"); lv->err = false;
        job(E_APPLIED, r->idx, full, false, 120, typed);
        free(cmd); S.dirty = true;
        return;
    }
    char v[512]; value_out(r, lv, v, sizeof v);
    char *cmd = r->kind == K_ACTION ? strdup(r->run) : fill(r->set, v, r->secret);
    setstr(&lv->msg, "…"); lv->err = false;
    job(E_APPLIED, r->idx, cmd, r->admin, 60, v);
    free(cmd);
    S.dirty = true;
}

static void got_value(Row *r, bool ok, char *out) {
    Live *lv = live(r);
    lv->reading = false;
    lv->next_read = r->every > 0 ? now() + r->every : 0;
    if (!ok) { setstr(&lv->value, NULL); setstr(&lv->msg, out); lv->err = true; S.dirty = true; return; }
    char first[512] = ""; sscanf(out, "%511[^\n]", first);
    char *v = NULL;
    if (r->kind == K_SHOW) {                                  /* the whole output on one line */
        char one[512]; size_t k = 0; bool sp = false;
        for (char *p = out; *p && k < sizeof one - 1; p++) { if (isspace((unsigned char) *p)) { if (!sp && k) one[k++] = ' '; sp = true; } else { one[k++] = *p; sp = false; } }
        while (k && one[k - 1] == ' ') k--; one[k] = 0; v = strdup(one);
    } else if (r->kind == K_TOGGLE) {
        v = strdup(is_on(first) ? r->choices[0] : r->choices[1]);
        for (int i = 0; i < r->nch; i++) if (!strcasecmp(first, r->choices[i])) { free(v); v = strdup(r->choices[i]); }
    } else if (r->kind == K_SLIDER) {
        double d; if (number(first, &d)) { char b[64]; snprintf(b, sizeof b, "%g", d); v = strdup(b); }
    } else if (r->kind == K_CHOICE) {
        for (int i = 0; i < r->nch; i++) if (!strcasecmp(first, r->choices[i])) v = strdup(r->choices[i]);
        double d, best = 1e18;
        if (!v && number(first, &d)) for (int i = 0; i < r->nch; i++) { double c; if (number(r->choices[i], &c) && fabs(c - d) < best) { best = fabs(c - d); free(v); v = strdup(r->choices[i]); } }
        if (!v) v = strdup(first);
    } else v = strdup(first);
    free(lv->value); lv->value = v;
    if (!lv->touched) setstr(&lv->pick, v);
    if (lv->err && !lv->keep) { setstr(&lv->msg, NULL); lv->err = false; }
    S.dirty = true;
}

static void applied(Row *r, bool ok, char *out) {
    Live *lv = live(r);
    lv->touched = false;
    if (ok) {
        char *e = out + strlen(out); while (e > out && (e[-1] == '\n' || e[-1] == ' ')) *--e = 0;
        char *l = strrchr(out, '\n'); const char *last = l ? l + 1 : out;
        char m[400], v[256]; value_out(r, lv, v, sizeof v);
        if (*last) snprintf(m, sizeof m, "✓ %s", last); else if (r->kind == K_ACTION) snprintf(m, sizeof m, "✓ %s", r->label); else snprintf(m, sizeof m, "✓ %s: %s", r->label, v);
        setstr(&lv->msg, m); lv->err = false;
    } else { setstr(&lv->msg, *out ? out : "it didn't work"); lv->err = true; }
    lv->keep = true;
    Page *pg = cur_page();
    if (pg && pg->rows_cmd) {                                 /* a live page shows what it says now */
        char *m = lv->msg ? strdup(lv->msg) : NULL; bool e = lv->err; int keep_row = S.row;
        load_live_page(pg);
        snprintf(S.footer, sizeof S.footer, "%.250s", m ? m : ""); (void) e; free(m); S.row = keep_row;
    } else read_row(r);
    S.dirty = true;
}

/* the sharp panel: the old Golem's Control Panel layout */
static unsigned char *panel_picture(void) {
    int W = S.W, H = S.H;
    drawn_reset();
    memset(S.crisp, 0, (size_t) W * H * 4);
    float base = fmaxf(11, fminf(22, H / 52.0f)) * S.font_scale * H / 1080.0f * 1.6f;
    float f = base, fs = base * 0.8f, ft = base * 1.15f;
    int LH = (int) (base * 2.1f), M = (int) (W * 0.06f);
    draw_text(S.crisp, NULL, W, H, M, H * 0.06f, "SHADOW LANTERN · FATE", S.t_mist, fs, 'l', 1);
    float x = M;
    for (int t = 0; t < S.ntabs; t++) {
        bool on = t == S.tab % S.ntabs;
        RGB c = !strcmp(S.tabs[t].name, "MISTAKES") ? S.red : on ? S.t_pale : S.t_mist;
        float x1 = draw_text(S.crisp, NULL, W, H, x, H * 0.11f, S.tabs[t].name, c, ft, 'l', 1);
        if (on) rect((int) x, (int) (H * 0.11f + ft * 0.55f), (int) x1, (int) (H * 0.11f + ft * 0.55f) + 2, S.t_pale);
        x = x1 + LH * 1.1f;
    }
    draw_text(S.crisp, NULL, W, H, W - M, H * 0.11f, "Q ‹    › E", S.t_mist, fs, 'r', 1);
    int y0 = (int) (H * 0.2f), LX = M, RX = M + (int) (W * 0.2f), VX = M + (int) (W * 0.5f);
    Tab *tab = cur_tab();
    int vis = (int) (H * 0.6f) / LH; if (vis < 3) vis = 3;
    int ptop = S.page - vis + 1 > 0 ? S.page - vis + 1 : 0;
    for (int i = ptop; i < tab->npages && i < ptop + vis; i++) {
        int y = y0 + (i - ptop) * LH; bool on = i == S.page;
        if (on && !S.focus_rows) rect(LX - 10, y - LH / 2 + 2, RX - 30, y + LH / 2 - 2, S.t_shade);
        draw_text(S.crisp, NULL, W, H, LX + (on ? 22 : 0), y, tab->pages[i].name, on ? S.t_pale : S.t_mist, f, 'l', 1);
        if (on && S.diamond) diamond(S.crisp, NULL, W, H, LX + 6, y, f * 0.22f, S.t_pale);
    }
    Page *page = cur_page();
    const char *help = NULL; bool help_err = false;
    if (page) {
        if (S.row >= page->nrows) S.row = page->nrows ? page->nrows - 1 : 0;
        int top = S.row - vis + 1 > 0 ? S.row - vis + 1 : 0;
        for (int i = top; i < page->nrows && i < top + vis; i++) {
            Row *r = &page->rows[i]; Live *lv = live(r);
            int y = y0 + (i - top) * LH; bool on = i == S.row && S.focus_rows;
            if (on) { rect(RX - 14, y - LH / 2 + 2, W - M + 10, y + LH / 2 - 2, S.t_shade); draw_text(S.crisp, NULL, W, H, RX - 4, y, "›", S.t_pale, f, 'l', 1); }
            RGB lc = r->kind == K_ERROR ? S.red : on ? S.t_pale : r->kind == K_SHOW ? S.t_mist : S.t_text;
            draw_text(S.crisp, NULL, W, H, RX + 14, y, r->label, lc, f, 'l', 1);
            /* the value, on the row itself */
            RGB vc = on ? S.t_pale : S.t_text;
            if (lv->buf) {
                char shown[600]; if (r->secret) { size_t k = 0; for (const char *p = lv->buf; *p && k < 590; p++) if ((*p & 0xC0) != 0x80) { memcpy(shown + k, "•", 3); k += 3; } shown[k] = 0; } else snprintf(shown, sizeof shown, "%s", lv->buf);
                strcat(shown, "▏"); draw_text(S.crisp, NULL, W, H, VX, y, shown, S.t_pale, f, 'l', 1);
            } else if (r->kind == K_ACTION || r->kind == K_ERROR) {
                if (r->value0 && *r->value0) draw_text(S.crisp, NULL, W, H, VX, y, r->value0, on ? S.t_pale : S.t_text, f, 'l', 1);
            } else if (r->kind == K_LINK) { draw_text(S.crisp, NULL, W, H, VX, y, "›", S.t_mist, f, 'l', 1);
            } else if (r->secret) { draw_text(S.crisp, NULL, W, H, VX, y, lv->value ? "••••••" : "", S.t_mist, f, 'l', 1);
            } else if (r->kind == K_SHOW || r->kind == K_TEXT) {
                char v[64]; snprintf(v, sizeof v, "%.60s", lv->value ? lv->value : lv->reading ? "…" : "");
                draw_text(S.crisp, NULL, W, H, VX, y, v, on ? S.t_pale : r->kind == K_TEXT ? S.t_text : S.t_mist, f, 'l', 1);
            } else if (r->kind == K_SLIDER) {
                double v = lv->pick ? atof(lv->pick) : r->lo, fr = (v - r->lo) / (r->hi - r->lo);
                int w = (int) ((W - M - VX) * 0.55f);
                rect(VX, y - 1, VX + w, y + 2, S.t_shade); rect(VX, y - 1, VX + (int) (w * fr), y + 2, vc);
                if (lv->value && lv->pick && strcmp(lv->value, lv->pick)) { int ax = VX + (int) (w * (atof(lv->value) - r->lo) / (r->hi - r->lo)); rect(ax - 1, y - 8, ax + 1, y + 8, S.t_mist); }
                diamond(S.crisp, NULL, W, H, VX + w * fr, y, 7, vc);
                char b[64]; value_out(r, lv, b, sizeof b);
                draw_text(S.crisp, NULL, W, H, VX + w + 24, y, lv->pick ? b : "…", vc, f, 'l', 1);
            } else {                                          /* toggle and choice: every choice in a line */
                char marks[MAXCH][48]; int n = r->nch;
                for (int c = 0; c < n; c++) {
                    if (r->nmarks == n) snprintf(marks[c], 48, "%s", r->marks[c]);
                    else if (r->bars) { marks[c][0] = 0; for (int b = 0; b <= c && b < 15; b++) strcat(marks[c], "▮"); }
                    else snprintf(marks[c], 48, "%s", r->choices[c]);
                }
                float gap = LH * 0.7f, tot = 0;
                for (int c = 0; c < n; c++) tot += text_width(marks[c], f) + gap;
                if (VX + tot > W - M) {
                    int pi = -1; for (int c = 0; c < n; c++) if (lv->pick && !strcmp(lv->pick, r->choices[c])) pi = c;
                    char b[128]; snprintf(b, sizeof b, "‹  %s  ›", pi >= 0 ? marks[pi] : lv->pick ? lv->pick : "…");
                    draw_text(S.crisp, NULL, W, H, VX, y, b, vc, f, 'l', 1);
                } else {
                    float cx = VX;
                    for (int c = 0; c < n; c++) {
                        bool chosen = lv->pick && !strcmp(lv->pick, r->choices[c]);
                        float x1 = draw_text(S.crisp, NULL, W, H, cx, y, marks[c], chosen ? vc : S.t_mist, f, 'l', 1);
                        int uy = (int) (y + f * 0.6f);
                        if (lv->value && !strcmp(lv->value, r->choices[c])) rect((int) cx, uy, (int) x1, uy + 1, S.t_mist);
                        if (chosen && on) rect((int) cx, uy, (int) x1, uy + 2, S.t_pale);
                        cx = x1 + gap;
                    }
                }
            }
            if (on) { if (lv->msg) { help = lv->msg; help_err = lv->err; } else { help = r->help; help_err = r->kind == K_ERROR; } }
        }
        if (page->nrows > vis) { char b[32]; snprintf(b, sizeof b, "%d / %d", S.row + 1, page->nrows); draw_text(S.crisp, NULL, W, H, W - M, y0 + vis * LH, b, S.t_mist, fs, 'r', 1); }
        if (!page->nrows) draw_text(S.crisp, NULL, W, H, RX + 14, y0, "This page has no rows yet: add them in lantern.conf.", S.t_mist, f, 'l', 1);
        if (!help || !*help) { help = page->about; help_err = false; }
        S.lamp_row[0] = S.focus_rows ? RX - 4 : LX - 2;
        S.lamp_row[1] = S.focus_rows ? y0 + (S.row - top) * LH : y0 + (S.page - ptop) * LH;
    }
    if (help && *help) { char h[200]; snprintf(h, sizeof h, "%.190s", help); draw_text(S.crisp, NULL, W, H, M, H * 0.86f, h, help_err ? S.red : S.t_mist, fs, 'l', 1); }
    const char *foot = *S.footer ? S.footer : !S.focus_rows ? "Q E tabs    ↑↓ move    → open    Esc menu" : "Q E tabs    ↑↓ move    ←→ pick    Enter apply    Esc back";
    draw_text(S.crisp, NULL, W, H, M, H * 0.92f, foot, S.t_pale, fs, 'l', 1);
    return S.crisp;
}

static unsigned char *menu_picture(void) {      /* corners always; the words too when there's no sand (ultra-light) */
    drawn_reset();
    if (S.sandy) for (int i = 0; i < S.nitems; i++) drawn_add(S.items[i].word, S.W * 0.09f, S.H * 0.3f + i * 40);
    memset(S.crisp, 0, (size_t) S.W * S.H * 4);
    float y0, step; menu_layout(&y0, &step);
    if (!S.sandy) for (int i = 0; i < S.nitems; i++) {
        bool on = i == S.sel; float y = S.H * (y0 + i * step) + menu_px() / 2;
        draw_text(S.crisp, NULL, S.W, S.H, S.W * 0.09f, y, S.items[i].word, on ? S.t_pale : S.t_mist, menu_px(), 'l', 1);
        if (on && S.diamond) diamond(S.crisp, NULL, S.W, S.H, S.W * 0.09f - menu_px() * 0.95f, y, menu_px() * 0.22f, S.t_pale);
    }
    float fs = fmaxf(12, S.H / 60.0f);
    for (int c = 0; c < 4; c++) if (S.corner_text[c][0]) {
        float x = (c & 1) ? S.W * 0.97f : S.W * 0.03f, y = (c & 2) ? S.H * 0.95f : S.H * 0.05f;
        draw_text(S.crisp, NULL, S.W, S.H, x, y, S.corner_text[c], S.t_mist, fs, (c & 1) ? 'r' : 'l', 1);
    }
    if (S.in_continue) draw_text(S.crisp, NULL, S.W, S.H, S.W * 0.09f, S.H * 0.92f, "Enter: go to it    Delete: close it    Esc: back", S.t_mist, fs, 'l', 1);
    return S.crisp;
}

static unsigned char *alert_picture(void) {
    drawn_reset();
    for (int i = 0; i < S.W * S.H; i++) { unsigned char *p = &S.crisp[i * 4]; p[0] = S.red.r; p[1] = S.red.g; p[2] = S.red.b; p[3] = 255; }
    draw_text(S.crisp, NULL, S.W, S.H, S.W / 2, S.H / 2, S.alert, (RGB){ 255, 255, 255 }, S.H * 0.05f, 'c', 1);
    char b[128]; snprintf(b, sizeof b, "press Enter or Space %d more time(s)", 3 - S.alert_presses);
    draw_text(S.crisp, NULL, S.W, S.H, S.W / 2, S.H * 0.62f, b, (RGB){ 255, 220, 220 }, S.H * 0.025f, 'c', 1);
    return S.crisp;
}

/* ------------------------------------------------------------------ keys */
static bool is_key(SDL_Keycode k, const char *name) {
    if (!strcasecmp(name, "Escape")) return k == SDLK_ESCAPE;
    if (!strcasecmp(name, "BackSpace")) return k == SDLK_BACKSPACE;
    if (!strcasecmp(name, "Delete")) return k == SDLK_DELETE;
    if (!strcasecmp(name, "grave")) return k == SDLK_GRAVE;
    if (strlen(name) == 1) return k == (SDL_Keycode) tolower((unsigned char) name[0]);
    return k == SDL_GetKeyFromName(name);
}

static void hide_menu(void) { char *r = ask_lantern("hide"); free(r); S.shown = false; }

static void key(SDL_Keycode k) {
    S.last_key = now();
    if (S.alert) {
        if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
            if (++S.alert_presses >= 3) {
                free(S.alert); S.alert = NULL;
                const char *clear = getenv("LANTERN_ALERT_CLEAR");     /* e.g. doas -n rm -f /run/golem/alert */
                if (clear && *clear) launch(clear);
            }
        }
        S.dirty = true; return;
    }
    if (S.idle) { S.erase_goal = 0; S.idle = false; return; }
    S.footer[0] = 0;
    bool back = is_key(k, L("back_key"));
    if (S.mode == M_MENU) {
        if (k == SDLK_UP || k == SDLK_W || k == SDLK_K) { if (S.nitems) { S.sel = (S.sel - 1 + S.nitems) % S.nitems; menu_load_sand(0.45, 0.25f, false); sound("move"); } }
        else if (k == SDLK_DOWN || k == SDLK_S || k == SDLK_J || k == SDLK_TAB) { if (S.nitems) { S.sel = (S.sel + 1) % S.nitems; menu_load_sand(0.45, 0.25f, false); sound("move"); } }
        else if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE || k == SDLK_RIGHT) menu_choose();
        else if (S.in_continue && is_key(k, L("close_key")) && S.sel < S.nprog) {
            char m[64]; snprintf(m, sizeof m, "close %d", S.prog_ids[S.sel]); free(ask_lantern(m));
            SDL_Delay(150); show_continue(); if (!S.nprog) show_menu("main", false, 0);
        }
        else if (back) {
            if (S.in_continue || strcasecmp(S.menu_name, "main")) show_menu("main", false, 0);
            else if (open_programs()) leave("hide");          /* back to the program you were in */
        }
        S.dirty = true;
        return;
    }
    if (S.mode == M_READ) { read_key(k, back); return; }
    Page *page = cur_page();
    Row *r = S.focus_rows && page && page->nrows ? &page->rows[S.row] : NULL;
    Live *lv = r ? live(r) : NULL;
    if (lv && lv->buf) {
        if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { setstr(&lv->pick, lv->buf); setstr(&lv->buf, NULL); apply_row(r); }
        else if (k == SDLK_ESCAPE) setstr(&lv->buf, NULL);
        else if (k == SDLK_BACKSPACE && *lv->buf) { size_t n = strlen(lv->buf); while (n && (lv->buf[n - 1] & 0xC0) == 0x80) n--; if (n) n--; lv->buf[n] = 0; }
        S.dirty = true;
        return;
    }
    if (k == SDLK_Q || k == SDLK_E || k == SDLK_PAGEUP || k == SDLK_PAGEDOWN) {
        int d = (k == SDLK_E || k == SDLK_PAGEDOWN) ? 1 : -1;
        S.tab = (S.tab + d + S.ntabs) % S.ntabs; S.page = 0; S.row = 0; S.focus_rows = false;
        sound("move"); page_change(false); return;
    }
    if (!S.focus_rows) {
        Tab *t = cur_tab();
        if ((k == SDLK_UP || k == SDLK_DOWN) && t->npages) { S.page = (S.page + (k == SDLK_DOWN ? 1 : -1) + t->npages) % t->npages; S.row = 0; sound("move"); page_change(false); }
        else if ((k == SDLK_RIGHT || k == SDLK_RETURN || k == SDLK_KP_ENTER) && page && page->nrows) { S.focus_rows = true; S.row = 0; sound("choose"); S.dirty = true; }
        else if (back) show_menu("main", false, 0);
        return;
    }
    if ((k == SDLK_UP || k == SDLK_DOWN) && page->nrows) { S.row = (S.row + (k == SDLK_DOWN ? 1 : -1) + page->nrows) % page->nrows; sound("move"); S.dirty = true; return; }
    bool pickable = r && (r->kind == K_TOGGLE || r->kind == K_CHOICE || r->kind == K_SLIDER);
    if ((k == SDLK_LEFT || k == SDLK_RIGHT) && pickable) {
        int st = k == SDLK_RIGHT ? 1 : -1;
        if (r->kind == K_SLIDER) {
            double b = lv->pick ? atof(lv->pick) : r->lo, v = fmin(r->hi, fmax(r->lo, b + st * r->step));
            char s[64]; snprintf(s, sizeof s, "%g", v); setstr(&lv->pick, s);
        } else {
            int i = -1; for (int c = 0; c < r->nch; c++) if (lv->pick && !strcmp(lv->pick, r->choices[c])) i = c;
            i = i < 0 ? 0 : (i + st + r->nch) % r->nch;
            setstr(&lv->pick, r->choices[i]);
        }
        lv->touched = true; setstr(&lv->msg, NULL); sound("move"); S.dirty = true;
        return;
    }
    if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && r) {
        if (r->kind == K_TEXT) { setstr(&lv->buf, r->secret || !lv->value ? "" : lv->value); S.dirty = true; }
        else if (r->kind == K_SHOW || r->kind == K_ERROR) read_row(r);
        else if (r->kind == K_TOGGLE && !lv->touched && lv->value) {
            int i = 0; for (int c = 0; c < r->nch; c++) if (!strcmp(lv->value, r->choices[c])) i = c;
            setstr(&lv->pick, r->choices[(i + 1) % r->nch]); apply_row(r);
        } else apply_row(r);
        return;
    }
    if (back || k == SDLK_LEFT) { S.focus_rows = false; S.dirty = true; }
}

/* ------------------------------------------------------------------ lantern-menu.sock: what others tell it */
static void *listen_main(void *a) {
    (void) a;
    struct sockaddr_un ad = { .sun_family = AF_UNIX };
    snprintf(ad.sun_path, sizeof ad.sun_path, "%s/lantern-menu.sock", rdir());
    unlink(ad.sun_path);
    int s = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (s < 0 || bind(s, (struct sockaddr *) &ad, sizeof ad) < 0 || listen(s, 8) < 0) return NULL;
    chmod(ad.sun_path, 0600);
    for (;;) {
        int c = accept(s, NULL, NULL); if (c < 0) continue;
        char buf[1024] = {0}; ssize_t n = read(c, buf, sizeof buf - 1); close(c);
        if (n > 0) { buf[n] = 0; buf[strcspn(buf, "\n")] = 0; post(E_CMD, 0, true, strdup(buf)); }
    }
    return NULL;
}

static void command(const char *cmd) {
    sp_start(!strncmp(cmd, "fate", 4) || !strncmp(cmd, "panel", 5) ? "open-fate" : !strncmp(cmd, "info", 4) ? "open-info" : "open-menu");
    if (!strcmp(cmd, "show") || !strcmp(cmd, "menu")) { S.shown = true; show_menu("main", !strcmp(L("waking"), "gather"), 0); }
    else if (!strcmp(cmd, "slumber")) { S.shown = true; show_menu("SLUMBER", false, 0); free(ask_lantern("raise")); }
    else if (!strncmp(cmd, "fate", 4) || !strncmp(cmd, "panel", 5)) { S.shown = true; const char *t = strchr(cmd, ' '); open_panel(t ? t + 1 : NULL); free(ask_lantern("raise")); }
    else if (!strncmp(cmd, "info", 4)) { S.shown = true; open_info(cmd[4] ? cmd + 5 : NULL); free(ask_lantern("raise")); }
    else if (!strncmp(cmd, "alert", 5)) { free(S.alert); S.alert = strdup(cmd[5] ? cmd + 6 : "Red alert"); S.alert_presses = 0; S.shown = true; S.dirty = true; free(ask_lantern("raise")); }
    else if (!strcmp(cmd, "reload")) { load(); apply_look(); S.dirty = true; }
    else if (!strcmp(cmd, "hide")) { leave("hide"); }
}

/* ------------------------------------------------------------------ each frame */
static void tick(void) {
    double t = now();
    pthread_mutex_lock(&S.lock); Ev *q = evq; evq = NULL; pthread_mutex_unlock(&S.lock);
    while (q) {
        Ev *n = q->next;
        if (q->kind == E_CMD) command(q->out);
        else if (q->kind == E_ROWS) got_rows(q->idx, q->ok, q->out);
        else if (q->kind == E_CORNER) { if (q->ok) { char one[128] = ""; sscanf(q->out, "%127[^\n]", one); snprintf(S.corner_text[q->idx], 128, "%s", one); } S.dirty = true; }
        else { Row *r = row_by_idx(q->idx); if (r) { if (q->kind == E_VALUE) got_value(r, q->ok, q->out); else applied(r, q->ok, q->out); } }
        free(q->out); free(q); q = n;
    }
    static double last_check;
    if (t - last_check > 0.5) {
        last_check = t;
        if (changed()) {
            char old[48][128]; memcpy(old, S.conf->look, sizeof old);
            load();
            if (S.tab >= S.ntabs) S.tab = 0;
            if (memcmp(old, S.conf->look, sizeof old)) { apply_look(); if (S.mode == M_MENU) show_menu(S.menu_name, false, S.sel); }
            if (S.mode == M_PANEL) page_change(false);
            snprintf(S.footer, sizeof S.footer, "lantern.conf changed: Lantern redrew itself");
            free(ask_lantern("reload"));
        }
    }
    static double live_next;
    if (S.mode == M_PANEL && cur_page() && cur_page()->rows_cmd && cur_page()->every > 0 && t > live_next) { live_next = t + cur_page()->every; load_live_page(cur_page()); }
    if (S.mode == M_PANEL) { Page *p = cur_page(); for (int i = 0; p && i < p->nrows; i++) { Live *lv = live(&p->rows[i]); if (p->rows[i].every > 0 && lv->next_read > 0 && t >= lv->next_read && !lv->reading) read_row(&p->rows[i]); } }
    for (int c = 0; c < S.conf->ncorners && c < 8; c++) {
        Corner *cn = &S.conf->corners[c];
        if (t >= S.corner_next[cn->corner]) { S.corner_next[cn->corner] = t + (cn->every > 0 ? cn->every : 3600); job(E_CORNER, cn->corner, cn->cmd, false, 8, NULL); }
    }
    if (access("/tmp/lantern-menu-dump-now", F_OK) == 0) {     /* tests: what the last picture said */
        unlink("/tmp/lantern-menu-dump-now");
        FILE *f = fopen("/tmp/lantern-menu-drawn.txt", "w");
        if (f) { fputs(drawn_now[0] ? drawn_now : drawn_last, f); fclose(f); }
    }
    const char *af = getenv("LANTERN_ALERT_FILE");
    static double alert_check;
    if (af && *af && !S.alert && t > alert_check) {
        alert_check = t + 1;
        FILE *f = fopen(af, "r");
        if (f) { char a[300] = ""; if (fgets(a, sizeof a, f)) a[strcspn(a, "\n")] = 0; fclose(f);
                 if (*a) { S.alert = strdup(a); S.alert_presses = 0; S.shown = true; S.dirty = true; free(ask_lantern("raise")); } }
    }
    const char *idle = L("idle");
    if (strcmp(idle, "never") && !S.idle && S.mode == M_MENU && t - S.last_key > atoi(idle) * 60) { S.erase_goal = 1; S.idle = true; }
    double fly = fmin(1, (t - S.fly_t0) / S.fly_len);
    if (S.leaving && (fly >= 1 || !S.sandy)) {
        S.leaving = false;
        if (!strncmp(S.after, "focus ", 6)) { free(ask_lantern(S.after)); S.shown = false; }
        else if (!strcmp(S.after, "hide")) hide_menu();
        else if (!strncmp(S.after, "run ", 4)) { launch(S.after + 4); hide_menu(); }
    }
    S.erase += (S.erase_goal - S.erase) * (S.erase_goal > 0 ? 0.012f : 0.05f);
    if (!(S.mode == M_PANEL && S.trans && t < S.crisp_wait)) {
        S.crisp_alpha += (S.crisp_goal - S.crisp_alpha) * 0.25f;
        S.sand_alpha += (S.sand_goal - S.sand_alpha) * 0.25f;
    }
    if (S.alert) S.crisp_alpha = 1;
    if (S.mode == M_MENU) {
        S.sand_alpha += (1 - S.sand_alpha) * 0.25f;
        float y0, step; menu_layout(&y0, &step);
        S.lamp_goal[0] = 0.09f - 0.035f - menu_px() * 0.95f / S.W * 0.5f; S.lamp_goal[1] = y0 + S.sel * step + menu_px() / S.H * 0.5f;
    } else { S.lamp_goal[0] = S.lamp_row[0] / S.W; S.lamp_goal[1] = S.lamp_row[1] / S.H; }
    if (S.mode == M_READ) { S.crisp_alpha += (1 - S.crisp_alpha) * 0.25f; S.sand_alpha *= 0.75f; }
    for (int i = 0; i < 2; i++) S.lamp[i] += (S.lamp_goal[i] - S.lamp[i]) * S.lamp_speed;
}

static void render(void) {
    double t = now();
    if (S.dirty) {
        unsigned char *img = S.alert ? alert_picture() : S.mode == M_PANEL ? panel_picture() : S.mode == M_READ ? read_picture() : menu_picture();
        glBindTexture(GL_TEXTURE_2D, S.crisp_tex);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, S.W, S.H, GL_RGBA, GL_UNSIGNED_BYTE, img);
        S.dirty = false;
    }
    int fw, fh; SDL_GetWindowSizeInPixels(S.win, &fw, &fh);
    glViewport(0, 0, fw, fh);
    glClearColor(S.t_void.r / 255.0f, S.t_void.g / 255.0f, S.t_void.b / 255.0f, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    glEnable(GL_BLEND); glEnable(GL_PROGRAM_POINT_SIZE);
    if (S.sandy && !S.alert) {
        if (S.ink) glBlendFunc(GL_ZERO, GL_ONE_MINUS_SRC_COLOR); else glBlendFunc(GL_ONE, GL_ONE);
        GLuint p = S.prog; glUseProgram(p);
        #define U(n) glGetUniformLocation(p, n)
        glUniform1f(U("t_now"), (float) (t - S.t0));
        glUniform1f(U("fly"), (float) fmin(1, (t - S.fly_t0) / S.fly_len));
        glUniform1f(U("slow"), S.slow); glUniform1f(U("ink"), S.ink); glUniform1f(U("erase"), S.erase);
        glUniform1f(U("size"), fmaxf(2.0f, 3.0f * fh / 1080.0f)); glUniform1f(U("aspect"), (float) fw / fh);
        glUniform2f(U("lamp"), S.lamp[0], S.lamp[1]);
        glUniform1f(U("lamp_on"), S.idle || !S.lamp_on ? 0 : 1);
        glUniform1f(U("pulse"), S.ring ? (float) fmin(1, (t - S.pulse_t0) / 0.6) : 1);
        glUniform2f(U("line_at"), 0.62f * fw / fh, 0.5f); glUniform2f(U("line_out"), 0.94f, -0.34f);
        glUniform1f(U("drift_amt"), S.mode == M_MENU ? S.drift : 0); glUniform1f(U("shine_amt"), S.shine);
        glUniform1f(U("sand_alpha"), S.sand_alpha); glUniform1f(U("dust_alpha"), S.mode == M_PANEL ? 0.6f : 1.0f);
        #undef U
        glBindVertexArray(S.vao); glDrawArrays(GL_POINTS, 0, N_ALL);
    }
    if (S.crisp_alpha > 0.01f) {
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glUseProgram(S.quad_prog);
        glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, S.crisp_tex);
        glUniform1i(glGetUniformLocation(S.quad_prog, "tex"), 0);
        glUniform1f(glGetUniformLocation(S.quad_prog, "alpha"), S.crisp_alpha);
        glUniform1f(glGetUniformLocation(S.quad_prog, "shine"), S.lamp_on ? S.shine : 0);
        glUniform1f(glGetUniformLocation(S.quad_prog, "aspect"), (float) fw / fh);
        glUniform2f(glGetUniformLocation(S.quad_prog, "lamp"), S.lamp[0], S.lamp[1]);
        glBindVertexArray(S.empty_vao); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    }
    if (S.lamp_on && !S.idle && S.sandy && !S.alert) {
        glUseProgram(S.lamp_prog);
        glUniform2f(glGetUniformLocation(S.lamp_prog, "lamp"), S.lamp[0], S.lamp[1]);
        glUniform1f(glGetUniformLocation(S.lamp_prog, "size"), fh * S.lamp_size * (S.mode == M_PANEL ? 0.6f : 1.0f));
        glUniform1f(glGetUniformLocation(S.lamp_prog, "beat"), sinf((float) (t - S.t0) * 2.2f));
        glUniform1f(glGetUniformLocation(S.lamp_prog, "ink"), S.ink);
        float pulse = S.ring ? fmaxf(0, 1 - (float) (t - S.pulse_t0) / 0.5f) : 0;
        glUniform1f(glGetUniformLocation(S.lamp_prog, "strength"), S.lamp_glow * (S.mode == M_PANEL ? 0.6f : 1.0f) * (1 + 1.5f * pulse));
        if (S.ink) glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); else glBlendFunc(GL_ONE, GL_ONE);
        glBindVertexArray(S.empty_vao); glDrawArrays(GL_POINTS, 0, 1);
    }
    if (S.night_on) {
        glBlendFunc(GL_DST_COLOR, GL_ZERO);
        glUseProgram(S.tint_prog);
        glUniform3f(glGetUniformLocation(S.tint_prog, "tint"), S.night[0], S.night[1], S.night[2]);
        glBindVertexArray(S.empty_vao); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    }
}

/* ------------------------------------------------------------------ start */
static GLuint shader(GLenum kind, const char *src) {
    GLuint s = glCreateShader(kind); glShaderSource(s, 1, &src, NULL); glCompileShader(s);
    GLint ok; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) { char log[2048]; glGetShaderInfoLog(s, sizeof log, NULL, log); fprintf(stderr, "lantern-menu: shader: %s\n", log); }
    return s;
}
static GLuint program(const char *vs, const char *fs) {
    GLuint p = glCreateProgram(); glAttachShader(p, shader(GL_VERTEX_SHADER, vs)); glAttachShader(p, shader(GL_FRAGMENT_SHADER, fs));
    glLinkProgram(p); return p;
}

static Row *find_row(Conf *c, const char *name) {           /* NAME, or TAB / PAGE / NAME */
    char want[3][96] = { "", "", "" }; int n = 0;
    char tmp[300]; snprintf(tmp, sizeof tmp, "%s", name);
    for (char *t = strtok(tmp, "/"); t && n < 3; t = strtok(NULL, "/")) { while (*t == ' ') t++; char *e = t + strlen(t); while (e > t && e[-1] == ' ') *--e = 0; snprintf(want[n++], 96, "%s", t); }
    for (int t = 0; t < c->ntabs; t++) for (int p = 0; p < c->tabs[t].npages; p++) for (int i = 0; i < c->tabs[t].pages[p].nrows; i++) {
        Row *r = &c->tabs[t].pages[p].rows[i];
        const char *path[3] = { c->tabs[t].name, c->tabs[t].pages[p].name, r->label };
        bool ok = true; for (int k = 0; k < n; k++) if (strcasecmp(path[3 - n + k], want[k])) ok = false;
        if (ok) return r;
    }
    return NULL;
}

static int send_to_menu(int argc, char **argv) {
    char msg[1024] = "";
    for (int i = 2; i < argc; i++) { if (i > 2) strcat(msg, " "); strncat(msg, argv[i], sizeof msg - strlen(msg) - 2); }
    struct sockaddr_un a = { .sun_family = AF_UNIX };
    snprintf(a.sun_path, sizeof a.sun_path, "%s/lantern-menu.sock", rdir());
    int s = socket(AF_UNIX, SOCK_STREAM, 0);
    if (s < 0 || connect(s, (struct sockaddr *) &a, sizeof a) < 0) { fprintf(stderr, "lantern-menu isn't running\n"); return 1; }
    ssize_t w = write(s, msg, strlen(msg)); (void) w; close(s);
    /* the compositor raises the menu for show (and the Windows key); others raise it themselves */
    if (!strcmp(msg, "show") || !strcmp(msg, "menu")) free(ask_lantern("raise"));
    return 0;
}

int main(int argc, char **argv) {
    signal(SIGPIPE, SIG_IGN);
    if (argc > 1 && !strcmp(argv[1], "--send")) return send_to_menu(argc, argv);
    if (argc > 2 && !strcmp(argv[1], "--ctl")) {             /* talk to lantern itself: list | focus ID | close ID | exec CMD | show | hide */
        char msg[1024] = "";
        for (int i = 2; i < argc; i++) { if (i > 2) strcat(msg, " "); strncat(msg, argv[i], sizeof msg - strlen(msg) - 2); }
        char *r = ask_lantern(msg);
        if (!r) { fprintf(stderr, "lantern isn't running\n"); return 1; }
        fputs(r, stdout); free(r); return 0;
    }
    if (argc > 1 && (!strcmp(argv[1], "--check") || !strcmp(argv[1], "check"))) {
        Conf *c = conf_load(conf_path()); int pages = 0, rows = 0;
        for (int t = 0; t < c->ntabs; t++) { pages += c->tabs[t].npages; for (int p = 0; p < c->tabs[t].npages; p++) rows += c->tabs[t].pages[p].nrows; }
        printf("%d tabs, %d pages, %d rows, %d menus, from %d file(s)\n", c->ntabs, pages, rows, c->nmenus, c->nfiles);
        for (int i = 0; i < c->nerrors; i++) printf("  ✗ %s\n", c->errors[i]);
        if (!c->nerrors) printf("  ✓ no mistakes\n");
        return c->nerrors ? 1 : 0;
    }
    if (argc > 2 && (!strcmp(argv[1], "--get") || !strcmp(argv[1], "--set"))) {
        Conf *c = conf_load(conf_path()); Row *r = find_row(c, argv[2]);
        if (!r) { fprintf(stderr, "no row called %s\n", argv[2]); return 1; }
        char *out = NULL; bool ok;
        if (!strcmp(argv[1], "--get")) ok = r->read ? run_cmd(r->read, r->admin, 8, NULL, &out) : (out = strdup("this row has no read command"), false);
        else { if (argc < 4 && r->kind != K_ACTION) { fprintf(stderr, "--set ROW VALUE\n"); return 2; }
               char *cmd = r->kind == K_ACTION ? strdup(r->run) : fill(r->set, argv[3], r->secret);
               ok = run_cmd(cmd, r->admin, 60, argc > 3 ? argv[3] : "", &out); free(cmd); }
        printf("%s\n", out ? out : ""); return ok ? 0 : 1;
    }
    if (argc > 2 && !strcmp(argv[1], "--look")) {            /* one look setting: print it, or change it and tell the menu */
        Conf *c = conf_load(conf_path());
        if (look_index(argv[2]) < 0) { fprintf(stderr, "no look setting called %s\n", argv[2]); return 1; }
        if (argc < 4) { const char *v = conf_look(c, argv[2]); printf("%s\n", v ? v : ""); return 0; }
        char why[256] = "";
        if (conf_check_look(argv[2], argv[3], why, sizeof why) != 0) { fprintf(stderr, "%s\n", why); return 1; }
        if (conf_write_look(conf_path(), argv[2], argv[3]) != 0) { fprintf(stderr, "couldn't write %s\n", conf_path()); return 1; }
        char *rv[] = { argv[0], "--send", "reload", NULL }; send_to_menu(3, rv);
        printf("%s = %s\n", argv[2], argv[3]); return 0;
    }
    if (argc > 1 && (!strcmp(argv[1], "-h") || !strcmp(argv[1], "--help"))) {
        puts("lantern-menu: Lantern's sand menu and the FATE panel (started by lantern).\n"
             "  --send show|slumber|fate [TAB [/ PAGE]]|alert TEXT|reload\n  --check\n  --get ROW\n  --set ROW VALUE\n  --look KEY [VALUE]");
        return 0;
    }
    srand((unsigned) time(NULL));
    pthread_mutex_init(&S.lock, NULL);
    load();
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS)) { fprintf(stderr, "lantern-menu: %s\n", SDL_GetError()); return 1; }
    SDL_SetHint(SDL_HINT_APP_ID, "lantern-menu");
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    const SDL_DisplayMode *dm = SDL_GetCurrentDisplayMode(SDL_GetPrimaryDisplay());
    S.W = dm && dm->w > 0 ? dm->w : 1280; S.H = dm && dm->h > 0 ? dm->h : 800;
    if (getenv("LANTERN_SIZE")) sscanf(getenv("LANTERN_SIZE"), "%dx%d", &S.W, &S.H);
    S.win = SDL_CreateWindow("Lantern", S.W, S.H, SDL_WINDOW_OPENGL | SDL_WINDOW_BORDERLESS);
    if (!S.win) { fprintf(stderr, "lantern-menu: %s\n", SDL_GetError()); return 1; }
    S.gl = SDL_GL_CreateContext(S.win);
    if (!S.gl) { fprintf(stderr, "lantern-menu: no OpenGL 3.3: %s\n", SDL_GetError()); return 1; }
    SDL_GL_SetSwapInterval(1);
    SDL_StartTextInput(S.win);
    S.prog = program(VERT, FRAG); S.lamp_prog = program(LAMP_V, LAMP_F); S.quad_prog = program(QUAD_V, QUAD_F); S.tint_prog = program(QUAD_V, TINT_F);
    glGenVertexArrays(1, &S.vao); glGenVertexArrays(1, &S.empty_vao); glGenBuffers(1, &S.vbo);
    glBindVertexArray(S.vao); glBindBuffer(GL_ARRAY_BUFFER, S.vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * N_ALL * 8, NULL, GL_DYNAMIC_DRAW);
    GLint af = glGetAttribLocation(S.prog, "a_from"), at = glGetAttribLocation(S.prog, "a_to"), am = glGetAttribLocation(S.prog, "a_more");
    glEnableVertexAttribArray(af); glVertexAttribPointer(af, 3, GL_FLOAT, GL_FALSE, 32, (void *) 0);
    glEnableVertexAttribArray(at); glVertexAttribPointer(at, 3, GL_FLOAT, GL_FALSE, 32, (void *) 12);
    glEnableVertexAttribArray(am); glVertexAttribPointer(am, 2, GL_FLOAT, GL_FALSE, 32, (void *) 24);
    S.crisp = calloc((size_t) S.W * S.H, 4);
    glGenTextures(1, &S.crisp_tex); glBindTexture(GL_TEXTURE_2D, S.crisp_tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, S.W, S.H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    for (int i = 0; i < N_ALL; i++) S.seeds[i] = frand();
    for (int i = 0; i < N_DUST; i++) { S.dust[i * 3] = frand(); S.dust[i * 3 + 1] = frand(); S.dust[i * 3 + 2] = 0.25f + 0.45f * frand(); }
    S.grains_cur = calloc((N_WORDS + N_PIC) * 3, sizeof(float));
    scattered(S.grains_cur, N_WORDS + N_PIC, 1.6f);
    S.t0 = now(); S.fly_len = 1; S.pulse_t0 = -99; S.last_key = now();
    S.lamp[0] = 0.1f; S.lamp[1] = 0.4f;
    apply_look();
    S.shown = true;
    show_menu("main", !strcmp(L("waking"), "gather"), 0);
    pthread_t lt; pthread_create(&lt, NULL, listen_main, NULL); pthread_detach(lt);

    const char *shot = getenv("LANTERN_SHOT");                /* tests: draw for a while, save a picture, quit */
    double shot_at = shot ? now() + atof(getenv("LANTERN_SHOT_AFTER") ? getenv("LANTERN_SHOT_AFTER") : "4") : 0;
    bool running = true;
    while (running) {
        double t0 = now();
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) running = false;
            else if (e.type == SDL_EVENT_KEY_DOWN) {
                Page *p = cur_page();
                bool typing = (S.mode == M_PANEL && S.focus_rows && p && p->nrows && live(&p->rows[S.row])->buf) || (S.mode == M_READ && S.typing_query);
                if (!typing || e.key.key == SDLK_RETURN || e.key.key == SDLK_KP_ENTER || e.key.key == SDLK_ESCAPE || e.key.key == SDLK_BACKSPACE) {
                    int m = S.mode, tb = S.tab, pg = S.page;
                    sp_start("key"); key(e.key.key);
                    if (sp_what && (m != S.mode || tb != S.tab || pg != S.page)) sp_what = "page";
                }
            } else if (e.type == SDL_EVENT_TEXT_INPUT && S.mode == M_READ && S.typing_query) {
                if (strlen(S.query) + strlen(e.text.text) < sizeof S.query - 1) { strcat(S.query, e.text.text); info_list(); info_load(); S.dirty = true; }
            } else if (e.type == SDL_EVENT_TEXT_INPUT) {
                Page *p = cur_page();
                if (S.mode == M_PANEL && S.focus_rows && p && p->nrows) {
                    Live *lv = live(&p->rows[S.row]);
                    if (lv->buf && strlen(lv->buf) < 400) { char *n = malloc(strlen(lv->buf) + strlen(e.text.text) + 1); strcpy(n, lv->buf); strcat(n, e.text.text); free(lv->buf); lv->buf = n; S.dirty = true; }
                }
            }
        }
        tick();
        if (S.shown || S.alert) { render(); SDL_GL_SwapWindow(S.win); sp_done(); }
        else SDL_WaitEventTimeout(NULL, 250);
        if (shot && now() >= shot_at) {
            int fw, fh; SDL_GetWindowSizeInPixels(S.win, &fw, &fh);
            unsigned char *px = malloc((size_t) fw * fh * 3);
            render(); glFinish(); glPixelStorei(GL_PACK_ALIGNMENT, 1);
            glReadPixels(0, 0, fw, fh, GL_RGB, GL_UNSIGNED_BYTE, px);
            FILE *f = fopen(shot, "wb");
            if (f) { fprintf(f, "P6\n%d %d\n255\n", fw, fh); for (int y = fh - 1; y >= 0; y--) fwrite(px + (size_t) y * fw * 3, 1, (size_t) fw * 3, f); fclose(f); }
            free(px);
            const char *next = getenv("LANTERN_SHOT_THEN");      /* e.g. "fate WEAVE / Sound" for a second picture */
            if (next && *next) { command(next); setenv("LANTERN_SHOT_THEN", "", 1); char *s2 = malloc(strlen(shot) + 3); sprintf(s2, "%s.2", shot); shot = s2; shot_at = now() + 3; }
            else running = false;
        }
        double rest = 1.0 / S.fps - (now() - t0);
        if (rest > 0 && S.shown) SDL_Delay((Uint32) (rest * 1000));
    }
    SDL_GL_DestroyContext(S.gl); SDL_DestroyWindow(S.win); SDL_Quit();
    return 0;
}
