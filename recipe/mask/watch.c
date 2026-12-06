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
 *  - The map is the law: mask-law (mask/law.c) stops anything not on the map; what it says comes through
 *    here (truth log, the question on MIMIC > The map, Red alerts). Where new files came from (GADA or a
 *    download) is noted for the suggested room.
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

#define RANSOM_FILES setting_i("mask_ransom_files", 150)
#define RANSOM_SECONDS setting_i("mask_ransom_seconds", 10)
#define MAXP 256

/* A number from the settings (/etc/golem/settings.conf), read at most once a minute. */
static int setting_i(const char *key, int start) {
    static char text[16384]; static time_t when; if (time(0) - when > 60) { when = time(0); text[0] = '\n'; text[1] = 0;  /* fixed: settings are read again at most once a minute (the watcher must stay fast) */
        FILE *f = fopen("/etc/golem/settings.conf", "r"); if (f) { size_t n = fread(text + 1, 1, sizeof text - 2, f); text[n + 1] = 0; fclose(f); } }
    char want[96]; snprintf(want, sizeof want, "\n%s=", key); char *p = strstr(text, want), *q = NULL;
    while (p) { q = p; p = strstr(p + 1, want); }               /* (the last one counts) */
    return q ? atoi(q + strlen(want)) : start;
}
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
/* My own command: a program whose parents lead to a shell on a text screen (I typed it). */
static int mine(pid_t pid) {
    for (int depth = 0; depth < 12 && pid > 1; depth++) {  /* fixed: how far up the family tree of programs it looks (12 parents is plenty) */
        char p[64], buf[512]; snprintf(p, sizeof p, "/proc/%d/stat", pid);
        FILE *f = fopen(p, "r"); if (!f) return 0;
        size_t n = fread(buf, 1, sizeof buf - 1, f); fclose(f); buf[n] = 0;
        char *rp = strrchr(buf, ')'); if (!rp) return 0;
        int ppid, tty; char st;
        if (sscanf(rp + 2, "%c %d %*d %*d %d", &st, &ppid, &tty) != 3) return 0;  /* fixed: a fixed count of fields or arguments (the format's, not a choice) */
        int minor = tty & 0xff;
        if ((tty >> 8) == 4 && ((minor >= 1 && minor <= 6) || (minor >= 64 && minor <= 67))) return 1;   /* tty1..6, the text port */  /* fixed: a fixed count of fields or arguments (the format's, not a choice) */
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
    for (i = 0; i < MAXP; i++) { if (cnt[i].pid == pid) break; if (free_i < 0 && (!cnt[i].pid || now - cnt[i].start > 60)) free_i = i; }  /* fixed: a program's write count is forgotten after a minute of quiet */
    if (i == MAXP) { if (free_i < 0) return; i = free_i; cnt[i].pid = pid; cnt[i].start = now; cnt[i].n = 0; cnt[i].stopped = 0; }
    if (now - cnt[i].start > RANSOM_SECONDS) { cnt[i].start = now; cnt[i].n = 0; }
    if (++cnt[i].n > RANSOM_FILES && !cnt[i].stopped) {
        cnt[i].stopped = 1;
        kill(pid, SIGSTOP);
        char exe[PATH_MAX], msg[PATH_MAX + 200]; exe_of(pid, exe, sizeof exe);  /* fixed: a list or buffer size (memory, not a choice) */
        char comm[64] = "?", p[64]; snprintf(p, sizeof p, "/proc/%d/comm", pid);
        FILE *f = fopen(p, "r"); if (f) { if (fgets(comm, sizeof comm, f)) comm[strcspn(comm, "\n")] = 0; fclose(f); }
        int ask = mine(pid) || !strcmp(comm, "rsync");
        snprintf(msg, sizeof msg, ask ? "%s (%d) is changing many of your files fast: paused. Go on? SPELL > Running (mask resume %d)"
                                      : "%s (%d) was changing many of your files fast (ransomware?): stopped. SPELL > Running (mask end %d)",
                 comm, pid, pid);
        snprintf(p, sizeof p, "%d", pid);
        char line[PATH_MAX + 300]; snprintf(line, sizeof line, "PAUSED %s (pid %s, %s): more than %d files in %d s", comm, p, exe, RANSOM_FILES, RANSOM_SECONDS);  /* fixed: a list or buffer size (memory, not a choice) */
        truth(line); alert(msg);
    }
}

/* Slow ransomware (the Auditor's later item, done before the flash): a program that scrambles my files a few at a
   time stays under the fast count. So, per program (its file and name together, so "busybox head" isn't "busybox
   cp"), over a long window (mask_ransom_slow_minutes): how many of my files it wrote whose start looks scrambled
   (random-looking bytes, in a file whose name doesn't say it's packed, like .zip or .jpg). Past
   mask_ransom_scrambled_files it is paused (and its parent too, unless that's my own shell), the same as the fast stop. */
#include <math.h>
static const char *PACKED[] = { ".zip", ".gz", ".xz", ".zst", ".bz2", ".7z", ".rar", ".tar.", ".jpg", ".jpeg", ".png", ".gif",
    ".webp", ".mp3", ".mp4", ".mkv", ".ogg", ".opus", ".flac", ".m4a", ".webm", ".pdf", ".gguf", ".safetensors", ".bin", ".pt",
    ".img", ".iso", ".gpg", ".age", ".sig", ".key", ".pack", ".idx", ".sqlite", ".db", 0 };
static int packed_name(const char *path) {
    for (int i = 0; PACKED[i]; i++) if (strcasestr(path, PACKED[i])) return 1;
    return strstr(path, "/.git/") != NULL || strstr(path, "/.echo") != NULL || strstr(path, "/.lab") != NULL;
}
static int looks_scrambled(const char *path) {     /* the first 4 kB: almost 8 bits of surprise per byte */
    unsigned char b[4096]; int f = open(path, O_RDONLY | O_CLOEXEC | O_NONBLOCK); if (f < 0) return 0;  /* fixed: a list or buffer size (memory, not a choice) */
    ssize_t n = read(f, b, sizeof b); close(f); if (n < 1024) return 0;  /* fixed: too short to tell (under 1 kB) */
    int c[256] = {0}; for (ssize_t i = 0; i < n; i++) c[b[i]]++;  /* fixed: a byte has 256 values */
    double h = 0; for (int i = 0; i < 256; i++) if (c[i]) { double q = (double)c[i] / n; h -= q * log2(q); }  /* fixed: a byte has 256 values */
    return h > 7.5;  /* fixed: random or encrypted bytes measure almost 8; text, programs and documents far less */
}
static struct { char who[PATH_MAX + 70]; time_t start; int n; int stopped; } slow[64];  /* fixed: a list or buffer size (memory, not a choice) */
static void count_scrambled(pid_t pid, const char *path) {
    if (!starts(path, "/home/") || starts(path, "/home/.") || packed_name(path) || !looks_scrambled(path)) return;
    char exe[PATH_MAX], comm[64], who[PATH_MAX + 70]; exe_of(pid, exe, sizeof exe); comm_of(pid, comm, sizeof comm);  /* fixed: a list or buffer size (memory, not a choice) */
    snprintf(who, sizeof who, "%s %s", exe, comm);
    time_t now = time(0), window = setting_i("mask_ransom_slow_minutes", 60) * 60L; int i, free_i = -1;  /* fixed: minutes to seconds (a unit) */
    for (i = 0; i < 64; i++) { if (!strcmp(slow[i].who, who)) break; if (free_i < 0 && (!slow[i].who[0] || now - slow[i].start > window)) free_i = i; }  /* fixed: the list's size */
    if (i == 64) { if (free_i < 0) return; i = free_i; snprintf(slow[i].who, sizeof slow[i].who, "%s", who); slow[i].start = now; slow[i].n = 0; slow[i].stopped = 0; }  /* fixed: the list's size */
    if (now - slow[i].start > window) { slow[i].start = now; slow[i].n = 0; slow[i].stopped = 0; }
    if (++slow[i].n < setting_i("mask_ransom_scrambled_files", 20) || slow[i].stopped) return;
    slow[i].stopped = 1;
    kill(pid, SIGSTOP);
    char p[64], st[512]; int ppid = 0, sid = 0; snprintf(p, sizeof p, "/proc/%d/stat", pid);
    FILE *f = fopen(p, "r"); if (f) { size_t k = fread(st, 1, sizeof st - 1, f); st[k] = 0; fclose(f);
        char *rp = strrchr(st, ')'); if (rp) sscanf(rp + 2, "%*c %d %*d %d", &ppid, &sid); }
    char line[2 * PATH_MAX + 300];  /* fixed: a list or buffer size (memory, not a choice) */
    snprintf(line, sizeof line, "PAUSED %s (pid %d, %s): scrambled %d of my files in under %ld min (slow ransomware?)", comm, pid, exe, slow[i].n, window / 60);  /* fixed: seconds to minutes (a unit) */
    truth(line);
    if (ppid > 1 && ppid != sid) {                     /* the loop that keeps starting it, unless that's my own shell */
        char pc[64]; comm_of(ppid, pc, sizeof pc); kill(ppid, SIGSTOP);
        snprintf(line, sizeof line, "PAUSED %s (pid %d): it kept starting %s, which scrambled my files", pc, ppid, comm); truth(line);
    }
    snprintf(line, sizeof line, "%s (%d) scrambled %d of your files slowly (ransomware?): paused. SPELL > Running (mask end %d, or mask resume %d)", comm, pid, slow[i].n, pid, pid);
    alert(line);
}

static void origin(pid_t pid, const char *path);
static void file_written(pid_t pid, const char *path) {
    count_write(pid, path); count_scrambled(pid, path); origin(pid, path);
    if (!starts(path, "/etc/")) return;
    char exe[PATH_MAX], comm[64]; exe_of(pid, exe, sizeof exe); comm_of(pid, comm, sizeof comm);
    char line[2 * PATH_MAX + 100];  /* fixed: a list or buffer size (memory, not a choice) */
    int trusted = 0; for (int i = 0; TRUSTED[i]; i++) if (!strcmp(comm, TRUSTED[i])) trusted = 1;
    if (on_list(path, GUARDED) && !trusted) {
        snprintf(line, sizeof line, "GUARDED FILE CHANGED: %s by %s (pid %d)", path, *exe ? exe : "?", pid);
        truth(line);
        snprintf(line, sizeof line, "%s was changed by %s. Look at the truth log.", path, *exe ? exe : "a program");
        alert(line);
    } else if (starts(path, "/etc/golem/") && !strstr(path, ".new")) {
        static char last[PATH_MAX]; static time_t when;                 /* (one line per file per minute) */
        if (strcmp(last, path) || time(0) - when > 60) {  /* fixed: the same file is written down again at most once a minute */
            snprintf(last, sizeof last, "%s", path); when = time(0);
            /* (a quick tool like wifi or golem-key has often ended before it can be named: say so, not "?") */
            snprintf(line, sizeof line, "settings changed: %s by %s", path, *exe ? exe : *comm ? comm : "a program that had already ended"); truth(line);
        }
    }
}

/* The map is the law: mask-law stops programs that aren't on the map and leaves what it has to say in
 * a queue (it never starts programs itself); here it becomes truth-log lines, questions and Red alerts. */
static void law_queue(void) {
    if (rename("/run/golem/mask-law.queue", "/run/golem/mask-law.work")) return;
    FILE *f = fopen("/run/golem/mask-law.work", "r"); char l[2 * PATH_MAX], line[2 * PATH_MAX + 200];  /* fixed: a list or buffer size (memory, not a choice) */
    while (f && fgets(l, sizeof l, f)) {
        l[strcspn(l, "\n")] = 0; char *kind = l, *path = strchr(kind, '\t'); if (!path) continue; *path++ = 0;
        char *sum = strchr(path, '\t'); if (!sum) continue; *sum++ = 0; char *extra = strchr(sum, '\t'); if (!extra) continue; *extra++ = 0;
        char short_sum[17]; snprintf(short_sum, sizeof short_sum, "%s", sum);
        if (!strcmp(kind, "STARTED")) { truth("the map is the law: nothing runs that isn't on it"); continue; }
        if (!strcmp(kind, "LOADER")) {        /* someone started the program loader by itself: a trick to skip the map */
            snprintf(line, sizeof line, "STOPPED: the program loader started by itself (%s, by %s): a way to run a program without asking the map", path, extra); truth(line);
            snprintf(line, sizeof line, "Stopped: something tried to start a program through the loader (%s) to skip the map.", path); alert(line); continue; }
        if (!strcmp(kind, "PIPED")) {          /* a script piped into a shell ("curl ... | sh") that isn't on the map */
            snprintf(line, sizeof line, "STOPPED: a script piped into a shell (fingerprint %s), not on the map", short_sum); truth(line);
            alert("Stopped: a script piped into a shell isn't on the map. Save it to a file, read it, then run it with sh FILE."); continue; }
        if (!strcmp(kind, "SLOW")) {           /* over the time limit (mask_check_ms): the map's last answer for the path */
            if (strcmp(extra, "none")) { snprintf(line, sizeof line, "TOO SLOW TO CHECK (over the time limit): %s -> followed the map's last answer for it: %s", path, extra); truth(line); continue; }
            snprintf(line, sizeof line, "TOO SLOW TO CHECK, stopped: %s (over the time limit, and the map has no answer for it)", path); truth(line);
            snprintf(line, sizeof line, "Stopped: %s took too long to check and isn't on the map.", path); alert(line); continue; }
        if (!strcmp(kind, "AUTO")) {           /* trust what I make: no question, no alert, one truth-log line */
            snprintf(line, sizeof line, "ON THE MAP BY ITSELF (you made it): %s -> Trusted (fingerprint %s)", path, short_sum); truth(line); continue; }
        if (!strcmp(kind, "ASK")) {
            snprintf(line, sizeof line, "NOT ON THE MAP, stopped: %s (fingerprint %s; suggested room: %s)", path, short_sum, extra); truth(line);
            FILE *a = fopen("/home/.mask/asks.txt", "a"); if (a) { fprintf(a, "%ld\t%s\t%s\t%s\n", (long)time(0), path, sum, extra); fclose(a); }
            snprintf(line, sizeof line, "Stopped: %s isn't on the map. MIMIC > The map: Enter gives it the suggested room (%s).", path, extra);
        } else if (!strcmp(kind, "ROOM")) {
            snprintf(line, sizeof line, "STOPPED OUTSIDE ITS ROOM: %s (its room: %s)", path, extra); truth(line);
            snprintf(line, sizeof line, "Stopped: %s runs only in the %s room (mask run %s).", path, extra, path);
        } else if (!strcmp(kind, "CAGE")) {
            snprintf(line, sizeof line, "STOPPED (it lives in a cage): %s", path); truth(line);
            snprintf(line, sizeof line, "Stopped: %s lives in a cage (cage put).", path);
        } else {
            snprintf(line, sizeof line, "BLOCKED: %s (fingerprint %s)", path, short_sum); truth(line);
            snprintf(line, sizeof line, "Blocked: %s.", path);
        }
        alert(line);
    }
    if (f) fclose(f);
    unlink("/run/golem/mask-law.work");
}
/* Where new files came from, for the map (the newest record counts): written or changed by me in GADA (or
 * its terminal) -> "gada", by my settings (FATE, golem-setting) -> "settings": both go on the map by
 * themselves, into Trusted (the Council, 4 Dec: trust what I make), unless I pasted a lot of text into it in
 * GADA -> "pasted": from outside, asked about, a room suggested. Written by a program in GADA's terminal ->
 * "terminal": asked about. Downloaded -> "download"; copied in
 * (cp, mv, tar, cat, unzip...: it may come from a USB stick or outside) -> "copied": both are asked about. */
static int pasted(const char *path) {       /* GADA lists files I pasted a lot of text into (/run/golem/pasted) */
    FILE *f = fopen("/run/golem/pasted", "r"); char l[PATH_MAX]; int yes = 0;
    while (f && fgets(l, sizeof l, f)) { l[strcspn(l, "\n")] = 0; if (!strcmp(l, path)) yes = 1; }
    if (f) fclose(f);
    return yes;
}
static void origin(pid_t pid, const char *path_in) {
    char real[PATH_MAX]; snprintf(real, sizeof real, "%s", path_in);          /* (GADA saves through FILE.gada-saving) */
    size_t rl = strlen(real); if (rl > 12 && !strcmp(real + rl - 12, ".gada-saving")) real[rl - 12] = 0;  /* fixed: the length of ".gada-saving" */
    const char *path = real;
    if ((!starts(path, "/home/") && !starts(path, "/tmp/") && !starts(path, "/etc/golem/")) || starts(path, "/home/.mask/")) return;
    static const char *DL[] = { "curl", "wget", "rsync", "git", "git-remote-http", "tailscaled", "scp", "nc", 0 };
    static const char *COPY[] = { "cp", "mv", "tar", "cat", "dd", "install", "unzip", "unxz", "gunzip", "xz", "gzip", "zstd", "cpio", "busybox", 0 };
    const char *from = NULL; pid_t p = pid;
    for (int depth = 0; depth < 12 && p > 1 && !from; depth++) {  /* fixed: how far up the family tree of programs it looks (12 parents is plenty) */
        char c[64]; comm_of(p, c, sizeof c);
        if (depth == 0) { for (int i = 0; DL[i]; i++) if (!strcmp(c, DL[i])) from = "download";
                          for (int i = 0; COPY[i] && !from; i++) if (!strcmp(c, COPY[i])) from = "copied"; }
        /* Trusted by itself only what GADA's editor saves (GADA itself writes it, not a program in its terminal)
         * and my settings (the Auditor, 4 Dec: "curl ... | tee file" in the terminal asks the Mask). */
        /* (v1044) the Needle (lite-xl) is my editor now, as GADA was: what it saves is mine; what runs in its terminal isn't */
        if (!from && depth == 0 && (!strcmp(c, "gada") || !strcmp(c, "lite-xl"))) from = pasted(path) ? "pasted" : "gada";
        if (!from && depth == 0 && (!strcmp(c, "panel") || !strcmp(c, "golem-setting") || !strcmp(c, "pages") || !strcmp(c, "start-pages"))) from = "settings";
        if (!from && depth > 0 && (!strcmp(c, "gada") || !strcmp(c, "lite-xl"))) from = "terminal";
        char sp[64], buf[512]; snprintf(sp, sizeof sp, "/proc/%d/stat", p); FILE *f = fopen(sp, "r"); if (!f) break;
        size_t n = fread(buf, 1, sizeof buf - 1, f); fclose(f); buf[n] = 0; char *rp = strrchr(buf, ')'); if (!rp) break;
        if (sscanf(rp + 2, "%*c %d", &p) != 1) break;
    }
    if (!from) return;
    static char done[64][PATH_MAX + 16]; static int nd;                /* (each file and kind once, not at every save) */  /* fixed: a list or buffer size (memory, not a choice) */
    char key[PATH_MAX + 16]; snprintf(key, sizeof key, "%s %s", from, path);  /* fixed: a list or buffer size (memory, not a choice) */
    for (int i = 0; i < 64; i++) if (!strcmp(done[i], key)) return;  /* fixed: a list or buffer size (memory, not a choice) */
    snprintf(done[nd++ % 64], sizeof done[0], "%s", key);  /* fixed: a list or buffer size (memory, not a choice) */
    FILE *o = fopen("/home/.mask/origin.txt", "a"); if (o) { fprintf(o, "%s %s\n", from, path); fclose(o); }
}

/* The Mask and the Lantern guard each other: the Red-alert watcher (golem-watch, which also checks the
 * Lantern) must be running. */
static void check_partner(void) {
    DIR *d = opendir("/proc"); struct dirent *e; int found = 0, law = 0; static int said, said_law, since;
    while (d && (e = readdir(d))) {
        pid_t pid = atoi(e->d_name); if (pid <= 1) continue;
        char c[64]; comm_of(pid, c, sizeof c); if (!strcmp(c, "golem-watch")) found = 1; if (!strcmp(c, "mask-law")) law = 1;
    }
    if (d) closedir(d);
    if (!found && !said) { truth("GOLEM-WATCH STOPPED (the Lantern's guard): being restarted"); alert("The Red-alert watcher stopped (it's being restarted)."); }
    said = !found;
    if (++since > 2 && !law && !said_law) { truth("MASK-LAW STOPPED (the map is the law): being restarted"); alert("The map's guard (mask-law) stopped (it's being restarted)."); }
    said_law = !law && since > 2;
}

int main(void) {
    signal(SIGCHLD, SIG_DFL);
    int fan = fanotify_init(FAN_CLASS_NOTIF | FAN_CLOEXEC | FAN_NONBLOCK, O_RDONLY | O_LARGEFILE | O_CLOEXEC);
    if (fan < 0) { perror("mask-watch: fanotify"); }
    else {
        if (fanotify_mark(fan, FAN_MARK_ADD | FAN_MARK_FILESYSTEM, FAN_CLOSE_WRITE, AT_FDCWD, "/") < 0) perror("mask-watch: /");
        if (fanotify_mark(fan, FAN_MARK_ADD | FAN_MARK_FILESYSTEM, FAN_CLOSE_WRITE, AT_FDCWD, "/home") < 0) perror("mask-watch: /home");
    }
    truth("watch started (files written, many-files stop, the map's questions)");
    time_t last_scan = 0; pid_t self = getpid();
    char buf[8192] __attribute__((aligned(__alignof__(struct fanotify_event_metadata))));
    for (;;) {
        struct pollfd pf = { fan, POLLIN, 0 };
        if (fan >= 0 && poll(&pf, 1, 2000) > 0) {  /* fixed: it wakes every 2 s to do its rounds */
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
        law_queue();
        if (time(0) - last_scan >= 5) { check_partner(); last_scan = time(0); }  /* fixed: it checks its partner (the Red-alert watcher) every 5 s */
    }
}
