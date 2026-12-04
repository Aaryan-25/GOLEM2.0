/*
 * golem-input: keyboard, idle and the text screens' look.
 *
 *   golem-input idle               (started at boot) no key pressed for idle_dim minutes: the screen
 *                                  dims; idle_lock minutes: the session ends, so the login asks your
 *                                  password again (a real lock screen comes later). Any key undims.
 *                                  Re-reads /etc/golem/settings.conf on HUP (the Power page sends it).
 *                                  Ctrl+Alt+Esc anywhere: the Lantern's panic key (goes dark at once,
 *                                  every USB device cut; "lantern panic"). Ctrl+Alt+End: Echo's STOP key.
 *                                  Ctrl+Alt+Backspace: the rescue key (golem-guard rescue: every heavy job
 *                                  stopped, stuck screens ended); it works even when the screen is stuck.
 *   golem-input repeat slow|normal|fast    how soon and how fast a held key repeats (every keyboard)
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
static void drop_device(int i) {
    close(fds[i].fd); nfds--;
    fds[i] = fds[nfds]; memcpy(fdname[i], fdname[nfds], sizeof fdname[i]);
}
static void open_devices(void) {
    DIR *d = opendir("/dev/input"); struct dirent *e;
    while (d && (e = readdir(d)) && nfds < MAXD) {
        if (strncmp(e->d_name, "event", 5)) continue;  /* fixed: the length of the word it compares or skips */
        int have = 0; for (int i = 0; i < nfds; i++) if (!strcmp(fdname[i], e->d_name)) have = 1;
        if (have) continue;
        char p[300]; snprintf(p, sizeof p, "/dev/input/%s", e->d_name);
        int fd = open(p, O_RDONLY | O_NONBLOCK);
        if (fd >= 0) { fds[nfds].fd = fd; fds[nfds].events = POLLIN; snprintf(fdname[nfds], sizeof fdname[nfds], "%.60s", e->d_name); nfds++; }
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
        if (!grey && !warm) { fputs("\033]R", f); fclose(f); continue; }
        for (int i = 0; i < 16; i++) {  /* fixed: the text screens have 16 colours */
            float r = vga[i][0], g = vga[i][1], b = vga[i][2];
            if (grey) r = g = b = 0.3f * r + 0.59f * g + 0.11f * b;  /* fixed: the text screens' standard 16 colours (VGA) and the standard grey mix */
            if (warm) { g *= warm == 1 ? 0.9f : 0.78f; b *= warm == 1 ? 0.72f : 0.45f; }  /* fixed: how much warmer the night light makes the text screens (soft and strong: the nightlight setting) */
            fprintf(f, "\033]P%X%02x%02x%02x", i, (int)r, (int)g, (int)b);
        }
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
/* Lock: end every session on the text screens (tty1..6); the login screen comes back by itself. */
static void lock_sessions(void) {
    DIR *d = opendir("/proc"); struct dirent *e;
    while (d && (e = readdir(d))) {
        int pid = atoi(e->d_name); if (pid <= 1) continue;
        char p[64], buf[512]; snprintf(p, sizeof p, "/proc/%d/stat", pid);
        FILE *f = fopen(p, "r"); if (!f) continue;
        size_t n = fread(buf, 1, sizeof buf - 1, f); fclose(f); buf[n] = 0;
        char *rp = strrchr(buf, ')'); if (!rp) continue;
        int tty = 0; char st; int ppid, pgrp, sess;
        if (sscanf(rp + 2, "%c %d %d %d %d", &st, &ppid, &pgrp, &sess, &tty) != 5) continue;  /* fixed: a fixed count of fields or arguments (the format's, not a choice) */
        if ((tty >> 8) == 4 && (tty & 0xff) >= 1 && (tty & 0xff) <= 6) {     /* on tty1..tty6 */  /* fixed: a fixed count of fields or arguments (the format's, not a choice) */
            char comm[32] = {0}; snprintf(p, sizeof p, "/proc/%d/comm", pid);
            f = fopen(p, "r"); if (f) { if (fgets(comm, sizeof comm, f)) comm[strcspn(comm, "\n")] = 0; fclose(f); }
            if (strcmp(comm, "getty") && strcmp(comm, "login")) kill(pid, SIGHUP), kill(pid, SIGKILL);
        }
    }
    if (d) closedir(d);
}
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
/* The panic key: Ctrl+Alt+Esc (held Ctrl and Alt, any side, then Esc). */
static int ctrl, alt, rescue_on = 1;
static void panic_key(const struct input_event *ev) {
    if (ev->type != EV_KEY) return;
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
    DIR *d = opendir("/sys/class/backlight"); struct dirent *e;
    while (d && (e = readdir(d))) if (e->d_name[0] != '.') snprintf(light, sizeof light, "/sys/class/backlight/%s", e->d_name);
    if (d) closedir(d);
    int dim = 0, lock = 0; time_t last = time(NULL), rescan = 0; int dimmed = 0;
    for (;;) {
        if (reload) { reload = 0; dim = minutes("idle_dim", "2"); lock = minutes("idle_lock", "5");
                      char r[24]; setting("rescue_key", r, sizeof r, "on"); rescue_on = strcmp(r, "off") != 0; }
        if (time(NULL) - rescan >= 1) { open_devices(); rescan = time(NULL); }    /* new keyboards */
        if (poll(fds, nfds, 1000) > 0) {  /* fixed: it wakes every second to count idle time */
            struct input_event ev; int any = 0;
            for (int i = nfds - 1; i >= 0; i--) {
                if (fds[i].revents & POLLIN) while (read(fds[i].fd, &ev, sizeof ev) == sizeof ev) { any = 1; panic_key(&ev); }
                if (fds[i].revents & (POLLERR | POLLHUP | POLLNVAL)) drop_device(i);     /* unplugged */
            }
            if (any) { last = time(NULL); if (dimmed) { backlight(0); dimmed = 0; } }
        }
        long quiet = time(NULL) - last;
        if (dim && !dimmed && quiet >= dim * 60L) { backlight(1); dimmed = 1; }
        if (lock && quiet >= lock * 60L) {
            if (someone_logged_in()) lock_sessions();
            last = time(NULL);
        }
    }
}

int main(int argc, char **argv) {
    if (argc > 1 && !strcmp(argv[1], "idle")) idle();
    else if (argc > 2 && !strcmp(argv[1], "repeat")) repeat(argv[2]);
    else if (argc > 1 && !strcmp(argv[1], "look")) look();
    else if (argc > 1 && !strcmp(argv[1], "boot")) { char r[16]; setting("key_repeat", r, sizeof r, "normal"); repeat(r); look(); }
    else { fprintf(stderr, "use: golem-input idle | repeat slow|normal|fast | look | boot\n"); return 1; }
    return 0;
}
