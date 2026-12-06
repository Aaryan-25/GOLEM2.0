/*
 * golem-input: keyboard, idle and the text screens' look.
 *
 *   golem-input idle               (started at boot) no key pressed for idle_dim minutes: the screen
 *                                  dims; idle_lock minutes: the lock screen (its own text screen, 12;
 *                                  no switching away until your password). It only hides the screen:
 *                                  every program keeps running (an update, a download, Echo). Any key undims.
 *                                  Re-reads /etc/golem/settings.conf on HUP (the Power page sends it).
 *                                  Ctrl+Alt+Esc anywhere: the Lantern's panic key (goes dark at once,
 *                                  every USB device cut; "lantern panic"). Ctrl+Alt+End: Echo's STOP key.
 *                                  Ctrl+Alt+Backspace: the rescue key (golem-guard rescue: every heavy job
 *                                  stopped, stuck screens ended); it works even when the screen is stuck.
 *   golem-input repeat slow|normal|fast    how soon and how fast a held key repeats (every keyboard)
 *   golem-input key NAME           what an Fn key does (brightnessup/down, volumeup/down, mute, airplane);
 *                                  the keys themselves work anywhere (idle watches them)
 *   golem-input look               the black-and-white filter and night light on the text screens
 *                                  (their 16 colours), from settings.conf
 *   golem-input boot               repeat + look from the settings (the start script runs this)
 * 📝 based on old Golem: settings/session_apply.py (idle times, key repeat).
 */
#include <dirent.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <linux/input.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/ioctl.h>
#include <unistd.h>

#define SETTINGS "/etc/golem/settings.conf"

static void setting(const char *key, char *out, size_t n, const char *def) {
    snprintf(out, n, "%s", def);
    FILE *f = fopen(SETTINGS, "r"); char line[160]; size_t k = strlen(key);
    while (f && fgets(line, sizeof line, f))
        if (!strncmp(line, key, k) && line[k] == '=') { line[strcspn(line, "\n")] = 0; snprintf(out, n, "%s", line + k + 1); }
    if (f) fclose(f);
}
static int minutes(const char *key, const char *def) {
    char v[16]; setting(key, v, sizeof v, def);
    return !strcmp(v, "never") ? 0 : atoi(v);
}

/* Every input device (keyboards, touchpads...). New ones are added as they appear (a keyboard
 * plugged in, or let in by the Lantern), gone ones are dropped; open ones are kept. */
#define MAXD 32
static struct pollfd fds[MAXD];
static char fdname[MAXD][64];
static int nfds;
/* The pointer (touchpad, mouse) for the Start panel and FATE (task 3 on the Dell, 5 Dec: they run as you, who may not
 * read input devices). Only its movement, scrolling and clicks are shared, never a key: /run/golem/pointer, read only
 * for others. A touchpad gives places (ABS): the change while a finger is down moves the pointer; a short touch is a click. */
typedef struct { volatile unsigned seq; int rx, ry, ax, ay, wheel; unsigned clicks; } GPointer;   /* ax, ay: 1/10000 of the pad */
static GPointer *ptr;
static struct { int minx, maxx, miny, maxy, lastx, lasty, down, two, moved; struct timespec t0; } pad[MAXD];
static void drop_device(int i) {
    close(fds[i].fd); nfds--;
    fds[i] = fds[nfds]; memcpy(fdname[i], fdname[nfds], sizeof fdname[i]); pad[i] = pad[nfds];
}
static void open_devices(void) {
    DIR *d = opendir("/dev/input"); struct dirent *e;
    while (d && (e = readdir(d)) && nfds < MAXD) {
        if (strncmp(e->d_name, "event", 5)) continue;  /* fixed: the length of the word it compares or skips */
        int have = 0; for (int i = 0; i < nfds; i++) if (!strcmp(fdname[i], e->d_name)) have = 1;
        if (have) continue;
        char p[300]; snprintf(p, sizeof p, "/dev/input/%s", e->d_name);
        int fd = open(p, O_RDONLY | O_NONBLOCK);
        if (fd >= 0) { fds[nfds].fd = fd; fds[nfds].events = POLLIN; snprintf(fdname[nfds], sizeof fdname[nfds], "%.60s", e->d_name);
            struct input_absinfo ax, ay; memset(&pad[nfds], 0, sizeof pad[nfds]);
            if (!ioctl(fd, EVIOCGABS(ABS_X), &ax) && !ioctl(fd, EVIOCGABS(ABS_Y), &ay) && ax.maximum > ax.minimum && ay.maximum > ay.minimum) {
                pad[nfds].minx = ax.minimum; pad[nfds].maxx = ax.maximum; pad[nfds].miny = ay.minimum; pad[nfds].maxy = ay.maximum; }
            pad[nfds].lastx = pad[nfds].lasty = -1; nfds++; }
    }
    if (d) closedir(d);
}

static void repeat(const char *how) {
    int r[2] = {250, 33};                                  /* delay ms, period ms (normal) */  /* fixed: the normal key repeat (wait, then speed): the key_repeat setting chooses slow, normal or fast */
    if (!strcmp(how, "slow")) { r[0] = 500; r[1] = 100; }  /* fixed: the slow key repeat (key_repeat setting) */
    if (!strcmp(how, "fast")) { r[0] = 200; r[1] = 20; }  /* fixed: the fast key repeat (key_repeat setting) */
    open_devices();
    for (int i = 0; i < nfds; i++) ioctl(fds[i].fd, EVIOCSREP, r);
}

/* The text screens' 16 colours, turned grey (filter) and/or warmer (night light). */
static void look(void) {
    static const unsigned char vga[16][3] = {
        {0,0,0},{170,0,0},{0,170,0},{170,85,0},{0,0,170},{170,0,170},{0,170,170},{170,170,170},  /* fixed: the text screens' standard 16 colours (VGA) and the standard grey mix */
        {85,85,85},{255,85,85},{85,255,85},{255,255,85},{85,85,255},{255,85,255},{85,255,255},{255,255,255}};  /* fixed: the brightest grey (a pixel's full value) */
    char bw[8], night[16]; setting("bw", bw, sizeof bw, "off"); setting("nightlight", night, sizeof night, "off");
    int grey = !strcmp(bw, "on"), warm = !strcmp(night, "soft") ? 1 : !strcmp(night, "strong") ? 2 : 0;
    for (int t = 1; t <= 6; t++) {  /* fixed: the text screens' device numbers (tty1 to tty6) */
        char p[16]; snprintf(p, sizeof p, "/dev/tty%d", t);
        FILE *f = fopen(p, "w"); if (!f) continue;
        /* A new palette only colours what's drawn after it, so the screen is redrawn at once: reverse
           video on and off again (the console redraws every letter, now in the new colours). */
        if (!grey && !warm) { fputs("\033]R\033[?5h\033[?5l", f); fclose(f); continue; }
        for (int i = 0; i < 16; i++) {  /* fixed: the text screens have 16 colours */
            float r = vga[i][0], g = vga[i][1], b = vga[i][2];
            if (grey) r = g = b = 0.3f * r + 0.59f * g + 0.11f * b;  /* fixed: the text screens' standard 16 colours (VGA) and the standard grey mix */
            if (warm) { g *= warm == 1 ? 0.9f : 0.78f; b *= warm == 1 ? 0.72f : 0.45f; }  /* fixed: how much warmer the night light makes the text screens (soft and strong: the nightlight setting) */
            fprintf(f, "\033]P%X%02x%02x%02x", i, (int)r, (int)g, (int)b);
        }
        fputs("\033[?5h\033[?5l", f);
        fclose(f);
    }
}

/* ---------- idle ---------- */
static volatile sig_atomic_t reload = 1;
static void on_hup(int s) { (void)s; reload = 1; }
static char light[300];
static int saved = -1;
static void backlight(int dim) {
    if (!*light) return;
    char p[400]; snprintf(p, sizeof p, "%s/brightness", light);
    if (dim && saved < 0) {
        FILE *f = fopen(p, "r"); if (!f || fscanf(f, "%d", &saved) != 1) saved = -1; if (f) fclose(f);
        if (saved > 0) { f = fopen(p, "w"); if (f) { fprintf(f, "%d", saved / 4 > 0 ? saved / 4 : 1); fclose(f); } }  /* fixed: dimmed means a quarter of the brightness you had */
    } else if (!dim && saved >= 0) {
        FILE *f = fopen(p, "w"); if (f) { fprintf(f, "%d", saved); fclose(f); } saved = -1;
    }
}
/* The lock screen: its own text screen; switching away is shut until the password is right (checked
   by "golem-passwd check", the same password as the start). Nothing is stopped: programs on the other
   screens keep running underneath. 📝 decided by itself (the Auditor's item 2): replaced ending the session. */
#include <linux/vt.h>
#include <sys/wait.h>
#include <termios.h>
static int password_right(const char *pw) {
    int p[2]; if (pipe(p)) return 0;
    pid_t c = fork();
    if (c == 0) { dup2(p[0], 0); close(p[0]); close(p[1]); execl("/usr/local/bin/golem-passwd", "golem-passwd", "check", (char *)0); _exit(1); }
    close(p[0]); if (write(p[1], pw, strlen(pw)) < 0) {} close(p[1]);
    int st = 1; if (c > 0) waitpid(c, &st, 0);
    return c > 0 && WIFEXITED(st) && WEXITSTATUS(st) == 0;
}
static void lock_screen(void) {
    signal(SIGCHLD, SIG_DFL);
    int con = open("/dev/tty0", O_RDWR); if (con < 0) _exit(1);
    struct vt_stat vs; int back = ioctl(con, VT_GETSTATE, &vs) ? 1 : vs.v_active;
    const int lockvt = 12;                    /* fixed: the lock's own text screen (1-6 are yours) */
    int t = open("/dev/tty12", O_RDWR); if (t < 0) _exit(1);
    ioctl(con, VT_ACTIVATE, lockvt); ioctl(con, VT_WAITACTIVE, lockvt);
    ioctl(con, VT_LOCKSWITCH, 1);
    int f = open("/run/golem/locked", O_WRONLY | O_CREAT | O_TRUNC, 0644); if (f >= 0) close(f);
    struct termios o, n; tcgetattr(t, &o); n = o; n.c_lflag &= ~(ECHO); n.c_lflag |= ICANON;
    for (;;) {
        dprintf(t, "\033[2J\033[H\n   Shadow Lantern is locked. Everything you left running keeps running.\n\n   Password: ");
        tcflush(t, TCIFLUSH); tcsetattr(t, TCSANOW, &n);
        char pw[256] = {0}; ssize_t r = read(t, pw, sizeof pw - 1);
        tcsetattr(t, TCSANOW, &o);
        if (r <= 0) { sleep(1); continue; }
        pw[strcspn(pw, "\n")] = 0;
        int right = password_right(pw); memset(pw, 0, sizeof pw);
        if (right) break;
        dprintf(t, "\n   Not your password.\n"); sleep(2);   /* fixed: a short wait after a wrong try */
    }
    unlink("/run/golem/locked");
    ioctl(con, VT_UNLOCKSWITCH, 1); ioctl(con, VT_ACTIVATE, back); ioctl(con, VT_WAITACTIVE, back);
    _exit(0);
}
static pid_t locker;
static int locked_now(void) { return locker > 0 && kill(locker, 0) == 0 && access("/run/golem/locked", F_OK) == 0; }
static int someone_logged_in(void) {     /* a shell on a text screen */
    DIR *d = opendir("/proc"); struct dirent *e; int yes = 0;
    while (d && !yes && (e = readdir(d))) {
        char p[300], comm[32] = {0}; snprintf(p, sizeof p, "/proc/%s/comm", e->d_name);
        FILE *f = fopen(p, "r"); if (!f) continue;
        if (fgets(comm, sizeof comm, f) && !strncmp(comm, "sh", 2) && comm[2] == '\n') {
            char fd0[300], tgt[64] = {0}; snprintf(fd0, sizeof fd0, "/proc/%s/fd/0", e->d_name);
            if (readlink(fd0, tgt, sizeof tgt - 1) > 0 && !strncmp(tgt, "/dev/tty", 8) && tgt[8] >= '1' && tgt[8] <= '6') yes = 1;  /* fixed: the length of the word it compares or skips */
        }
        fclose(f);
    }
    if (d) closedir(d);
    return yes;
}
/* The Fn keys (the Auditor's item 10): screen light, sound and airplane mode, on every laptop, with no
   desktop to catch them. Steps from the settings (brightness_steps, sound_step). Airplane mode switches every
   radio (Wi-Fi, Bluetooth) off, or all back on. */
static void find_light(void) {
    DIR *d = opendir("/sys/class/backlight"); struct dirent *e;
    while (d && (e = readdir(d))) if (e->d_name[0] != '.') snprintf(light, sizeof light, "/sys/class/backlight/%s", e->d_name);
    if (d) closedir(d);
}
static int read_num(const char *p) { FILE *f = fopen(p, "r"); int v = -1; if (f) { if (fscanf(f, "%d", &v) != 1) v = -1; fclose(f); } return v; }
static void run_quiet(char *const argv[]) {
    pid_t p = fork();
    if (p == 0) { int n = open("/dev/null", O_RDWR); if (n >= 0) { dup2(n, 1); dup2(n, 2); } execv(argv[0], argv); _exit(1); }
}
static void fn_key(int code, char *said, size_t n) {
    char v[16];
    if (code == KEY_BRIGHTNESSUP || code == KEY_BRIGHTNESSDOWN) {
        if (!*light) { snprintf(said, n, "Screen light: this screen has no light control"); return; }
        char p[400]; snprintf(p, sizeof p, "%s/max_brightness", light); int max = read_num(p);
        snprintf(p, sizeof p, "%s/brightness", light); int now = read_num(p);
        setting("brightness_steps", v, sizeof v, "10"); int steps = atoi(v) > 0 ? atoi(v) : 1;
        int step = max / steps > 0 ? max / steps : 1;
        now += code == KEY_BRIGHTNESSUP ? step : -step;
        if (now > max) now = max;
        if (now < step) now = step;                       /* (never fully dark: the screen stays readable) */
        FILE *f = fopen(p, "w"); if (f) { fprintf(f, "%d", now); fclose(f); }
        saved = -1;                                         /* (an undim mustn't undo it) */
        snprintf(said, n, "Screen light: %d of %d", now, max);
    } else if (code == KEY_VOLUMEUP || code == KEY_VOLUMEDOWN || code == KEY_MUTE) {
        setting("sound_step", v, sizeof v, "5"); char amt[24]; snprintf(amt, sizeof amt, "%d%%%c", atoi(v), code == KEY_VOLUMEUP ? '+' : '-');
        char *up[] = { "/usr/bin/amixer", "-q", "set", "Master", amt, "unmute", 0 };
        char *dn[] = { "/usr/bin/amixer", "-q", "set", "Master", amt, 0 };
        char *mu[] = { "/usr/bin/amixer", "-q", "set", "Master", "toggle", 0 };
        run_quiet(code == KEY_MUTE ? mu : code == KEY_VOLUMEUP ? up : dn);
        snprintf(said, n, "Sound: %s", code == KEY_MUTE ? "mute on/off" : code == KEY_VOLUMEUP ? "louder" : "quieter");
    } else if (code == KEY_RFKILL || code == KEY_WLAN) {
        /* On: every radio that is on now is switched off, and its name kept in /run/golem/airplane. Off:
           only those come back (a radio that was already off, like Bluetooth at the start, stays off). */
        int on = access("/run/golem/airplane", F_OK) != 0, radios = 0; char p[300], name[64];
        if (on) {
            FILE *keep = fopen("/run/golem/airplane", "w");
            DIR *d = opendir("/sys/class/rfkill"); struct dirent *e;
            while (d && (e = readdir(d))) if (e->d_name[0] != '.') {
                snprintf(p, sizeof p, "/sys/class/rfkill/%s/soft", e->d_name);
                if (read_num(p) != 0) continue;
                FILE *f = fopen(p, "w"); if (f) { fputs("1", f); fclose(f); radios++; if (keep) fprintf(keep, "%s\n", e->d_name); }
            }
            if (d) closedir(d);
            if (keep) fclose(keep);
        } else {
            FILE *keep = fopen("/run/golem/airplane", "r");
            while (keep && fscanf(keep, "%63s", name) == 1) {
                snprintf(p, sizeof p, "/sys/class/rfkill/%s/soft", name);
                FILE *f = fopen(p, "w"); if (f) { fputs("0", f); fclose(f); radios++; }
            }
            if (keep) fclose(keep);
            unlink("/run/golem/airplane");
        }
        snprintf(said, n, "Airplane mode: %s (%d radios)", on ? "on, every radio off" : "off, radios back on", radios);
    } else said[0] = 0;
}
/* The panic key: Ctrl+Alt+Esc (held Ctrl and Alt, any side, then Esc). */
static long ms_since(struct timespec *t) { struct timespec n; clock_gettime(CLOCK_MONOTONIC, &n); return (n.tv_sec - t->tv_sec) * 1000 + (n.tv_nsec - t->tv_nsec) / 1000000; }  /* fixed: seconds and nanoseconds to thousandths (units) */
static void pointer_event(int i, const struct input_event *ev) {
    if (!ptr) return;
    int changed = 1; ptr->seq++;
    if (ev->type == EV_REL && ev->code == REL_X) ptr->rx += ev->value;
    else if (ev->type == EV_REL && ev->code == REL_Y) ptr->ry += ev->value;
    else if (ev->type == EV_REL && ev->code == REL_WHEEL) ptr->wheel += ev->value;
    else if (ev->type == EV_KEY && (ev->code == BTN_LEFT || ev->code == BTN_TOUCH || ev->code == BTN_TOOL_DOUBLETAP)) {
        if (ev->code == BTN_LEFT && ev->value == 1) ptr->clicks++;
        else if (ev->code == BTN_TOOL_DOUBLETAP) pad[i].two = ev->value;
        else if (ev->code == BTN_TOUCH && ev->value == 1) { pad[i].down = 1; pad[i].moved = 0; pad[i].lastx = pad[i].lasty = -1; clock_gettime(CLOCK_MONOTONIC, &pad[i].t0); }
        else if (ev->code == BTN_TOUCH && ev->value == 0) {
            if (pad[i].down && !pad[i].moved && ms_since(&pad[i].t0) < 200) ptr->clicks++;   /* fixed: a touch shorter than 0.2 s that barely moved is a tap (a click) */
            pad[i].down = 0; }
    } else if (ev->type == EV_ABS && pad[i].maxx && (ev->code == ABS_X || ev->code == ABS_Y)) {
        int x = ev->code == ABS_X, v = ev->value, *last = x ? &pad[i].lastx : &pad[i].lasty;
        int span = x ? pad[i].maxx - pad[i].minx : pad[i].maxy - pad[i].miny;
        if (pad[i].down && *last >= 0) {
            int d = (int)((long)(v - *last) * 10000 / span);   /* fixed: places are shared in 1/10000 of the pad (a unit) */
            if (d > 30 || d < -30) pad[i].moved = 1;           /* fixed: more than 0.3% of the pad is a move, not a tap */
            if (pad[i].two && !x) ptr->wheel -= d / 300;       /* fixed: two fingers: 3% of the pad's height is one scroll step */
            else if (!pad[i].two) { if (x) ptr->ax += d; else ptr->ay += d; }
        }
        *last = v;
    } else changed = 0;
    ptr->seq++; (void)changed;
}
static void pointer_open(void) {
    int f = open("/run/golem/pointer", O_RDWR | O_CREAT | O_TRUNC, 0644); if (f < 0) return;
    fchmod(f, 0644); if (ftruncate(f, sizeof(GPointer))) { close(f); return; }
    void *m = mmap(NULL, sizeof(GPointer), PROT_READ | PROT_WRITE, MAP_SHARED, f, 0); close(f);
    if (m != MAP_FAILED) { ptr = m; memset(ptr, 0, sizeof *ptr); }
}

static int ctrl, alt, rescue_on = 1;
static void panic_key(const struct input_event *ev) {
    if (ev->type != EV_KEY) return;
    if (ev->value) {
        char said[120]; fn_key(ev->code, said, sizeof said);
        if (*said) { FILE *f = fopen("/run/golem/fn-said", "w"); if (f) { fprintf(f, "%s\n", said); fclose(f); } }
    }
    if (ev->code == KEY_LEFTCTRL || ev->code == KEY_RIGHTCTRL) ctrl = ev->value != 0;
    else if (ev->code == KEY_LEFTALT || ev->code == KEY_RIGHTALT) alt = ev->value != 0;
    else if (ev->code == KEY_ESC && ev->value == 1 && ctrl && alt) {
        pid_t p = fork();
        if (p == 0) { execl("/usr/local/bin/lantern", "lantern", "panic", (char *)0); _exit(1); }
    } else if (ev->code == KEY_END && ev->value == 1 && ctrl && alt) {      /* Echo's STOP key */
        pid_t p = fork();
        if (p == 0) { execl("/usr/local/bin/echoes", "echoes", "stop", (char *)0); _exit(1); }
    } else if (ev->code == KEY_BACKSPACE && ev->value == 1 && ctrl && alt && rescue_on) {   /* the rescue key (never hang) */
        pid_t p = fork();
        if (p == 0) { execl("/usr/local/bin/golem-guard", "golem-guard", "rescue", (char *)0); _exit(1); }
    } else if (ev->code == KEY_T && ev->value == 1 && ctrl && alt) {        /* Ctrl+Alt+T: the terminal, full screen */
        int f = open("/run/golem/want-terminal", O_WRONLY | O_CREAT | O_TRUNC, 0666); if (f >= 0) { fchmod(f, 0666); close(f); }
    }
}
static void idle(void) {
    mlockall(MCL_CURRENT | MCL_FUTURE); setpriority(PRIO_PROCESS, 0, -15);   /* (my keys answer even under full load) */
    signal(SIGHUP, on_hup);
    signal(SIGCHLD, SIG_IGN);                  /* the panic key's helper cleans up after itself */
    find_light(); pointer_open();
    int dim = 0, lock = 0; time_t last = time(NULL), rescan = 0; int dimmed = 0;
    for (;;) {
        if (reload) { reload = 0; dim = minutes("idle_dim", "2"); lock = minutes("idle_lock", "5");
                      char r[24]; setting("rescue_key", r, sizeof r, "on"); rescue_on = strcmp(r, "off") != 0; }
        if (time(NULL) - rescan >= 1) { open_devices(); rescan = time(NULL); }    /* new keyboards */
        if (poll(fds, nfds, 1000) > 0) {  /* fixed: it wakes every second to count idle time */
            struct input_event ev; int any = 0;
            for (int i = nfds - 1; i >= 0; i--) {
                if (fds[i].revents & POLLIN) while (read(fds[i].fd, &ev, sizeof ev) == sizeof ev) { any = 1; panic_key(&ev); pointer_event(i, &ev); }
                if (fds[i].revents & (POLLERR | POLLHUP | POLLNVAL)) drop_device(i);     /* unplugged */
            }
            if (any) { last = time(NULL); if (dimmed) { backlight(0); dimmed = 0; } }
        }
        long quiet = time(NULL) - last;
        if (dim && !dimmed && quiet >= dim * 60L) { backlight(1); dimmed = 1; }
        if (lock && quiet >= lock * 60L) {
            if (someone_logged_in() && !locked_now()) { locker = fork(); if (locker == 0) lock_screen(); }
            last = time(NULL);
        }
    }
}

int main(int argc, char **argv) {
    if (argc > 1 && !strcmp(argv[1], "idle")) idle();
    else if (argc > 2 && !strcmp(argv[1], "repeat")) repeat(argv[2]);
    else if (argc > 1 && !strcmp(argv[1], "look")) look();
    else if (argc > 2 && !strcmp(argv[1], "key")) {      /* golem-input key brightnessup|brightnessdown|volumeup|volumedown|mute|airplane */
        static const struct { const char *n; int c; } k[] = { {"brightnessup", KEY_BRIGHTNESSUP}, {"brightnessdown", KEY_BRIGHTNESSDOWN},
            {"volumeup", KEY_VOLUMEUP}, {"volumedown", KEY_VOLUMEDOWN}, {"mute", KEY_MUTE}, {"airplane", KEY_RFKILL}, {0, 0} };
        find_light(); char said[120] = "";
        for (int i = 0; k[i].n; i++) if (!strcmp(argv[2], k[i].n)) fn_key(k[i].c, said, sizeof said);
        if (!*said) { fprintf(stderr, "use: golem-input key brightnessup|brightnessdown|volumeup|volumedown|mute|airplane\n"); return 1; }
        printf("%s\n", said); wait(NULL);
    }
    else if (argc > 1 && !strcmp(argv[1], "boot")) { char r[16]; setting("key_repeat", r, sizeof r, "normal"); repeat(r); look(); }
    else { fprintf(stderr, "use: golem-input idle | repeat slow|normal|fast | look | boot | key NAME\n"); return 1; }
    return 0;
}
