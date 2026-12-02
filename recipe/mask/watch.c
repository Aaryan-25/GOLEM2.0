/*
 * mask-watch: the Mask's eyes while GOLEM2.0 runs (started at boot, kept running by init).
 *
 *  - Watch while running: every file written on the system room and the data room is seen with the
 *    program that wrote it (the kernel's fanotify). Guarded files (who may use admin, passwords, what
 *    starts at boot) changed by anything but GOLEM2.0's own tools: Red alert + truth log. Settings
 *    files: a truth-log line (which program changed them).
 *  - Ransomware stop: a program changing many of my files very fast (more than RANSOM_FILES files in
 *    RANSOM_SECONDS seconds) is paused at once (SIGSTOP), with a Red alert; I decide on SPELL >
 *    Running (mask resume PID / mask end PID). My own commands and the Asus sync are paused too, but
 *    the alert asks instead of warning.
 *  - Unknown programs: a program running from outside the locked system files (/usr), and not on my
 *    allowed list (/etc/golem/mask-allowed.txt), gets a Red alert, a truth-log line and a stop button.
 * Writes what it sees to the truth log through "mask log" (so the chain stays whole).
 * 📝 based on old Golem: mask/watch.py (guarded files), mask/ransom.py (the mass-change stop).
 */
#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/fanotify.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define RANSOM_FILES 150
#define RANSOM_SECONDS 10
#define MAXP 256

static const char *GUARDED[] = { "/etc/doas.conf", "/etc/passwd", "/etc/shadow", "/etc/group", "/etc/inittab",
    "/etc/profile", "/etc/profile.d/", "/etc/golem/start", "/etc/golem/serial-login", "/etc/golem/udhcpc.script",
    "/etc/ld.so.preload", "/etc/ld.so.conf.d/", "/etc/resolv.conf", "/etc/hosts", "/etc/udev/", "/etc/xbps.d/", "/etc/sv/", 0 };
/* GOLEM2.0's own tools that may change guarded files (changing your password, the hardware waker), by
 * program name. (Shell scripts all run as the toolbox, so the name is what tells them apart.) */
static const char *TRUSTED[] = { "passwd", "cryptsetup", "udevadm", "udevd", 0 };

static void run(const char *a0, const char *a1, const char *a2, const char *a3) {
    pid_t p = fork();
    if (p == 0) { int n = open("/dev/null", O_RDWR); dup2(n, 0); dup2(n, 1); dup2(n, 2);
                  execl(a0, a0, a1, a2, a3, (char *)0); _exit(1); }
    if (p > 0) waitpid(p, 0, 0);
}
static void truth(const char *what) { run("/usr/local/bin/mask", "log", "mask", what); }
static void alert(const char *what) { run("/usr/local/bin/golem-watch", "alert", what, 0); }

static int exe_of(pid_t pid, char *out, size_t n) {
    char p[64]; snprintf(p, sizeof p, "/proc/%d/exe", pid);
    ssize_t k = readlink(p, out, n - 1); if (k < 0) { out[0] = 0; return 0; } out[k] = 0; return 1;
}
static int starts(const char *s, const char *pre) { return !strncmp(s, pre, strlen(pre)); }
static int on_list(const char *s, const char **l) {      /* (a name, or the start of a path: shadow, shadow+...) */
    for (int i = 0; l[i]; i++) if (!strncmp(s, l[i], strlen(l[i]))) return 1;
    return 0;
}
static void comm_of(pid_t pid, char *out, size_t n) {     /* its name ("busybox passwd" counts as passwd) */
    char p[64]; snprintf(p, sizeof p, "/proc/%d/comm", pid); snprintf(out, n, "?");
    FILE *f = fopen(p, "r"); if (f) { if (fgets(out, n, f)) out[strcspn(out, "\n")] = 0; fclose(f); }
    if (strcmp(out, "busybox")) return;
    char a[512]; snprintf(p, sizeof p, "/proc/%d/cmdline", pid);
    f = fopen(p, "r"); if (!f) return;
    size_t k = fread(a, 1, sizeof a - 1, f); fclose(f); a[k] = 0;
    size_t first = strlen(a); if (first + 1 < k) { char *b = strrchr(a + first + 1, '/'); snprintf(out, n, "%s", b ? b + 1 : a + first + 1); }
}
static int allowed_program(const char *exe) {
    if (starts(exe, "/usr/")) return 1;                       /* the locked, fingerprinted system files */
    FILE *f = fopen("/etc/golem/mask-allowed.txt", "r"); char l[PATH_MAX]; int ok = 0;
    while (f && fgets(l, sizeof l, f)) { l[strcspn(l, "\n")] = 0; if (*l && !strcmp(l, exe)) ok = 1; }
    if (f) fclose(f);
    return ok;
}
/* My own command: a program whose parents lead to a shell on a text screen (I typed it). */
static int mine(pid_t pid) {
    for (int depth = 0; depth < 12 && pid > 1; depth++) {
        char p[64], buf[512]; snprintf(p, sizeof p, "/proc/%d/stat", pid);
        FILE *f = fopen(p, "r"); if (!f) return 0;
        size_t n = fread(buf, 1, sizeof buf - 1, f); fclose(f); buf[n] = 0;
        char *rp = strrchr(buf, ')'); if (!rp) return 0;
        int ppid, tty; char st;
        if (sscanf(rp + 2, "%c %d %*d %*d %d", &st, &ppid, &tty) != 3) return 0;
        int minor = tty & 0xff;
        if ((tty >> 8) == 4 && ((minor >= 1 && minor <= 6) || (minor >= 64 && minor <= 67))) return 1;   /* tty1..6, the text port */
        pid = ppid;
    }
    return 0;
}

/* Many-files counters, per program. */
static struct { pid_t pid; time_t start; int n; int stopped; } cnt[MAXP];
static void count_write(pid_t pid, const char *path) {
    if (!starts(path, "/home/") || starts(path, "/home/.mask/") || starts(path, "/home/.lantern/")
        || starts(path, "/home/.saves/") || starts(path, "/home/.update/")) return;
    time_t now = time(0); int free_i = -1, i;
    for (i = 0; i < MAXP; i++) { if (cnt[i].pid == pid) break; if (free_i < 0 && (!cnt[i].pid || now - cnt[i].start > 60)) free_i = i; }
    if (i == MAXP) { if (free_i < 0) return; i = free_i; cnt[i].pid = pid; cnt[i].start = now; cnt[i].n = 0; cnt[i].stopped = 0; }
    if (now - cnt[i].start > RANSOM_SECONDS) { cnt[i].start = now; cnt[i].n = 0; }
    if (++cnt[i].n > RANSOM_FILES && !cnt[i].stopped) {
        cnt[i].stopped = 1;
        kill(pid, SIGSTOP);
        char exe[PATH_MAX], msg[PATH_MAX + 200]; exe_of(pid, exe, sizeof exe);
        char comm[64] = "?", p[64]; snprintf(p, sizeof p, "/proc/%d/comm", pid);
        FILE *f = fopen(p, "r"); if (f) { if (fgets(comm, sizeof comm, f)) comm[strcspn(comm, "\n")] = 0; fclose(f); }
        int ask = mine(pid) || !strcmp(comm, "rsync");
        snprintf(msg, sizeof msg, ask ? "%s (%d) is changing many of your files fast: paused. Go on? SPELL > Running (mask resume %d)"
                                      : "%s (%d) was changing many of your files fast (ransomware?): stopped. SPELL > Running (mask end %d)",
                 comm, pid, pid);
        snprintf(p, sizeof p, "%d", pid);
        char line[PATH_MAX + 300]; snprintf(line, sizeof line, "PAUSED %s (pid %s, %s): more than %d files in %d s", comm, p, exe, RANSOM_FILES, RANSOM_SECONDS);
        truth(line); alert(msg);
    }
}

static void file_written(pid_t pid, const char *path) {
    count_write(pid, path);
    if (!starts(path, "/etc/")) return;
    char exe[PATH_MAX], comm[64]; exe_of(pid, exe, sizeof exe); comm_of(pid, comm, sizeof comm);
    char line[2 * PATH_MAX + 100];
    int trusted = 0; for (int i = 0; TRUSTED[i]; i++) if (!strcmp(comm, TRUSTED[i])) trusted = 1;
    if (on_list(path, GUARDED) && !trusted) {
        snprintf(line, sizeof line, "GUARDED FILE CHANGED: %s by %s (pid %d)", path, *exe ? exe : "?", pid);
        truth(line);
        snprintf(line, sizeof line, "%s was changed by %s. Look at the truth log.", path, *exe ? exe : "a program");
        alert(line);
    } else if (starts(path, "/etc/golem/") && !strstr(path, ".new")) {
        static char last[PATH_MAX]; static time_t when;                 /* (one line per file per minute) */
        if (strcmp(last, path) || time(0) - when > 60) {
            snprintf(last, sizeof last, "%s", path); when = time(0);
            snprintf(line, sizeof line, "settings changed: %s by %s", path, *exe ? exe : "?"); truth(line);
        }
    }
}

/* Unknown programs: checked every few seconds. */
static pid_t seen[1024]; static int nseen;
static void scan_programs(void) {
    DIR *d = opendir("/proc"); struct dirent *e;
    while (d && (e = readdir(d))) {
        pid_t pid = atoi(e->d_name); if (pid <= 1) continue;
        char exe[PATH_MAX]; if (!exe_of(pid, exe, sizeof exe) || !*exe) continue;      /* kernel threads */
        if (allowed_program(exe)) continue;
        int known = 0; for (int i = 0; i < nseen; i++) if (seen[i] == pid) known = 1;
        if (known) continue;
        if (nseen < 1024) seen[nseen++] = pid; else nseen = 0;
        char line[PATH_MAX + 120];
        snprintf(line, sizeof line, "UNKNOWN PROGRAM: %s (pid %d), running from outside the system files", exe, pid);
        truth(line);
        snprintf(line, sizeof line, "Unknown program running: %s. Stop it on SPELL > Running (mask end %d), or allow it.", exe, pid);
        alert(line);
    }
    if (d) closedir(d);
}
/* The Mask and the Lantern guard each other: the Red-alert watcher (golem-watch, which also checks the
 * Lantern) must be running. */
static void check_partner(void) {
    DIR *d = opendir("/proc"); struct dirent *e; int found = 0; static int said;
    while (d && !found && (e = readdir(d))) {
        pid_t pid = atoi(e->d_name); if (pid <= 1) continue;
        char c[64]; comm_of(pid, c, sizeof c); if (!strcmp(c, "golem-watch")) found = 1;
    }
    if (d) closedir(d);
    if (!found && !said) { truth("GOLEM-WATCH STOPPED (the Lantern's guard): being restarted"); alert("The Red-alert watcher stopped (it's being restarted)."); }
    said = !found;
}

int main(void) {
    signal(SIGCHLD, SIG_DFL);
    int fan = fanotify_init(FAN_CLASS_NOTIF | FAN_CLOEXEC | FAN_NONBLOCK, O_RDONLY | O_LARGEFILE | O_CLOEXEC);
    if (fan < 0) { perror("mask-watch: fanotify"); }
    else {
        if (fanotify_mark(fan, FAN_MARK_ADD | FAN_MARK_FILESYSTEM, FAN_CLOSE_WRITE, AT_FDCWD, "/") < 0) perror("mask-watch: /");
        if (fanotify_mark(fan, FAN_MARK_ADD | FAN_MARK_FILESYSTEM, FAN_CLOSE_WRITE, AT_FDCWD, "/home") < 0) perror("mask-watch: /home");
    }
    truth("watch started (files written, many-files stop, unknown programs)");
    time_t last_scan = 0; pid_t self = getpid();
    char buf[8192] __attribute__((aligned(__alignof__(struct fanotify_event_metadata))));
    for (;;) {
        struct pollfd pf = { fan, POLLIN, 0 };
        if (fan >= 0 && poll(&pf, 1, 2000) > 0) {
            ssize_t len;
            while ((len = read(fan, buf, sizeof buf)) > 0) {
                struct fanotify_event_metadata *m = (void *)buf;
                for (; FAN_EVENT_OK(m, len); m = FAN_EVENT_NEXT(m, len)) {
                    if (m->fd >= 0) {
                        char p[64], path[PATH_MAX]; snprintf(p, sizeof p, "/proc/self/fd/%d", m->fd);
                        ssize_t k = readlink(p, path, sizeof path - 1);
                        if (k > 0 && m->pid != self) { path[k] = 0; file_written(m->pid, path); }
                        close(m->fd);
                    }
                }
            }
        } else if (fan < 0) sleep(2);
        if (time(0) - last_scan >= 5) { scan_programs(); check_partner(); last_scan = time(0); }
    }
}
