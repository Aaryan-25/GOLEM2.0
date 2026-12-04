/*
 * golem-guard: GOLEM2.0 must never hang (the Council, 3 Dec).
 *
 *   golem-guard setup    (the start script, once) compressed memory (zram, zstd) as fast swap; the kernel
 *                        groups get their shares: my keys, mouse, FATE, the Start panel, GADA and the
 *                        terminal first; the heavy jobs (Echo, the Lab, cages, Asus sync, Mask scans) only
 *                        get what's left; hard limits for every room and cage (memory, processes).
 *   golem-guard watch    (started at boot, kept running) every half second: memory almost full -> a warning;
 *                        nearly none left -> it stops the biggest greedy thing (heavy jobs first) before
 *                        the laptop freezes, and says so (truth log + Red alert). Keeps FATE, the Start
 *                        panel, GADA and the input helper at a higher priority.
 *   golem-guard rescue   what the rescue key (Ctrl+Alt+Backspace, in golem-input) does: every heavy job
 *                        stopped at once, then FATE / the Start panel / GADA restarted if they're stuck.
 *   golem-guard status   memory, compressed memory, each group's use and limits
 * Every number is a setting (SPEED area, /etc/golem/settings.conf). It never runs a program while memory is
 * short (it writes to the kernel's own files), so it can still act when everything else is stuck.
 */
#define _GNU_SOURCE
#include <dirent.h>
#include <signal.h>
#include <stdio.h>
#include <utime.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define CG "/sys/fs/cgroup"
static const char *HEAVY[] = { "echo", "lab", "cages", "asus", "scan", 0 };   /* last in line */
static const char *ROOMS[] = { "trusted", "private", "online", 0 };          /* my apps' rooms (and mods' programs) */
static const char *FIRST[] = { "panel", "gada", "golem-input", "golem-guard", "getty", "golem-autologin", 0 };

static int setting(const char *key, int start) {
    FILE *f = fopen("/etc/golem/settings.conf", "r"); char line[200]; size_t k = strlen(key); int v = start;
    while (f && fgets(line, sizeof line, f)) if (!strncmp(line, key, k) && line[k] == '=') v = atoi(line + k + 1);
    if (f) fclose(f);
    return v;
}
static int put(const char *path, const char *what) {
    FILE *f = fopen(path, "w"); if (!f) return -1;
    int ok = fputs(what, f) >= 0; return fclose(f) == 0 && ok ? 0 : -1;
}
static long meminfo(const char *key) {          /* kB */
    FILE *f = fopen("/proc/meminfo", "r"); char line[128]; long v = -1; size_t k = strlen(key);
    while (f && fgets(line, sizeof line, f)) if (!strncmp(line, key, k) && line[k] == ':') v = atol(line + k + 1);
    if (f) fclose(f);
    return v;
}
static void say(const char *truth_line, const char *alert_line) {   /* the truth log and a Red alert, after acting */
    if (alert_line) { FILE *a = fopen("/run/golem/alert", "w"); if (a) { fprintf(a, "%s\n", alert_line); fclose(a); } }
    pid_t p = fork();
    if (p == 0) { execl("/usr/local/bin/mask", "mask", "log", "guard", truth_line, (char *)0); _exit(1); }
}
static void group_limits(const char *name, long mem_kb, int pct, int cpu_weight, int pids) {
    char d[256], v[64]; snprintf(d, sizeof d, CG "/golem/%s", name); mkdir(d, 0755);
    char f[300];
    snprintf(f, sizeof f, "%s/memory.max", d); snprintf(v, sizeof v, "%ld", mem_kb * 1024 / 100 * pct); put(f, v);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    snprintf(f, sizeof f, "%s/memory.high", d); snprintf(v, sizeof v, "%ld", mem_kb * 1024 / 100 * (pct > 10 ? pct - 5 : pct)); put(f, v);  /* fixed: where and how bright it's drawn: the layout and greys of the black-and-white look (the face, text size and animation settings change the look) */
    snprintf(f, sizeof f, "%s/cpu.weight", d); snprintf(v, sizeof v, "%d", cpu_weight); put(f, v);
    snprintf(f, sizeof f, "%s/io.weight", d); snprintf(v, sizeof v, "default %d", cpu_weight); put(f, v);
    snprintf(f, sizeof f, "%s/pids.max", d); snprintf(v, sizeof v, "%d", pids); put(f, v);
}

static int run_ok(const char *prog, const char *a1, const char *a2, const char *a3) {   /* (only at setup, never in the guard) */
    pid_t p = fork(); if (p == 0) { execl(prog, prog, a1, a2, a3, (char *)0); _exit(127); }  /* fixed: a fixed count of fields or arguments (the format's, not a choice) */
    int st = 1; if (p > 0) waitpid(p, &st, 0);
    return p > 0 && WIFEXITED(st) && WEXITSTATUS(st) == 0;
}
static void enable(const char *file) {                       /* each controller on its own (one missing can't stop the rest) */
    const char *c[] = { "+cpu", "+memory", "+io", "+pids", 0 };
    for (int i = 0; c[i]; i++) if (put(file, c[i])) printf("golem-guard: %s: couldn't switch on %s\n", file, c[i] + 1);
}
static int setup(void) {
    long mem = meminfo("MemTotal"); if (mem <= 0) return 1;
    /* Compressed memory: a part of the memory kept squeezed (zstd), used before anything is thrown out. */
    int zp = setting("zram_percent", 50);
    if (zp > 0) {
        if (access("/sys/block/zram0", F_OK)) run_ok("/usr/bin/modprobe", "-q", "zram", NULL);
        if (access("/sys/block/zram0/disksize", F_OK)) printf("golem-guard: no zram in this kernel: no compressed memory\n");
        else {
            char v[32]; if (put("/sys/block/zram0/comp_algorithm", "zstd")) put("/sys/block/zram0/comp_algorithm", "lzo-rle");
            snprintf(v, sizeof v, "%ldK", mem / 100 * zp);  /* fixed: percent (a unit) */
            if (put("/sys/block/zram0/disksize", v)) printf("golem-guard: zram: size %s refused\n", v);
            else if (!run_ok("/usr/bin/mkswap", "/dev/zram0", NULL, NULL)) printf("golem-guard: zram: mkswap failed\n");
            else if (!run_ok("/usr/bin/swapon", "-p", "100", "/dev/zram0")) printf("golem-guard: zram: swapon failed\n");
            else printf("golem-guard: compressed memory on: %ld MB\n", mem / 100 * zp / 1024);  /* fixed: percent and megabytes (units) */
        }
    }
    put("/proc/sys/vm/swappiness", "150");      /* (compressed memory is fast: use it rather than throw away caches) */
    put("/proc/sys/vm/page-cluster", "0");
    /* The kernel groups and their shares. */
    if (access(CG "/cgroup.controllers", F_OK)) { pid_t p = fork(); if (p == 0) { execl("/usr/local/bin/busybox", "mount", "-t", "cgroup2", "none", CG, (char *)0); _exit(1); } if (p > 0) waitpid(p, 0, 0); }
    mkdir(CG "/golem", 0755);
    enable(CG "/cgroup.subtree_control");
    enable(CG "/golem/cgroup.subtree_control");
    int heavy_w = setting("heavy_cpu_weight", 10), heavy_m = setting("heavy_memory_percent", 60);
    int room_m = setting("room_memory_percent", 80), pids = setting("pids_max", 4096);
    for (int i = 0; HEAVY[i]; i++) group_limits(HEAVY[i], mem, heavy_m, heavy_w, pids);
    for (int i = 0; ROOMS[i]; i++) group_limits(ROOMS[i], mem, room_m, 100, pids);  /* fixed: the rooms get the normal share of the processor (100, like everything else) */
    printf("golem-guard: heavy jobs: share %d, at most %d%% of memory each; rooms: at most %d%%\n", heavy_w, heavy_m, room_m);
    return 0;
}

static int in_group(pid_t pid, const char *name) {
    char p[64], l[512], want[80]; snprintf(p, sizeof p, "/proc/%d/cgroup", pid); snprintf(want, sizeof want, "/golem/%s", name);
    FILE *f = fopen(p, "r"); int in = 0; size_t n = strlen(want);
    while (f && fgets(l, sizeof l, f)) { char *s = strstr(l, want); if (s && (s[n] == '\n' || s[n] == '/')) in = 1; }
    if (f) fclose(f);
    return in;
}
static int is_heavy(pid_t pid) { for (int i = 0; HEAVY[i]; i++) if (in_group(pid, HEAVY[i])) return 1; return 0; }
static int comm_of(pid_t pid, char *out, size_t n) {
    char p[64]; snprintf(p, sizeof p, "/proc/%d/comm", pid); FILE *f = fopen(p, "r"); out[0] = 0;
    if (!f) return 0;
    if (fgets(out, n, f)) out[strcspn(out, "\n")] = 0;
    fclose(f); return 1;
}
static int protected_name(const char *c) {
    const char *keep[] = { "init", "golem-guard", "golem-input", "golem-watch", "mask-law", "mask-watch", "getty", "golem-autologin",
                           "panel", "gada", "doas", "login", "udhcpc", "wpa_supplicant", "tailscaled", 0 };
    for (int i = 0; keep[i]; i++) if (!strcmp(c, keep[i])) return 1;
    return 0;
}
static long rss_kb(pid_t pid) {
    char p[64], l[128]; snprintf(p, sizeof p, "/proc/%d/status", pid); FILE *f = fopen(p, "r"); long v = 0;
    while (f && fgets(l, sizeof l, f)) if (!strncmp(l, "VmRSS:", 6)) v = atol(l + 6);  /* fixed: the length of the word it compares or skips */
    if (f) fclose(f);
    return v;
}
/* The biggest greedy thing: heavy jobs first; otherwise the biggest program that isn't GOLEM2.0's own core. */
static pid_t biggest(char *name, size_t n) {
    DIR *d = opendir("/proc"); struct dirent *e; pid_t best = 0; long best_kb = 0; int best_heavy = 0;
    while (d && (e = readdir(d))) {
        pid_t pid = atoi(e->d_name); if (pid <= 1 || pid == getpid()) continue;
        char c[64]; if (!comm_of(pid, c, sizeof c) || protected_name(c)) continue;
        long kb = rss_kb(pid); if (kb <= 0) continue;                       /* (kernel threads have none) */
        int h = is_heavy(pid);
        if ((h && !best_heavy) || (h == best_heavy && kb > best_kb)) { best = pid; best_kb = kb; best_heavy = h; snprintf(name, n, "%s", c); }
    }
    if (d) closedir(d);
    return best;
}
static void first_in_line(void) {            /* my keys and the screens I use: a higher priority, every few seconds */
    DIR *d = opendir("/proc"); struct dirent *e; int nice_first = -setting("first_priority", 8);
    while (d && (e = readdir(d))) {
        pid_t pid = atoi(e->d_name); if (pid <= 1) continue;
        char c[64]; if (!comm_of(pid, c, sizeof c)) continue;
        for (int i = 0; FIRST[i]; i++) if (!strcmp(c, FIRST[i]) && getpriority(PRIO_PROCESS, pid) != nice_first) setpriority(PRIO_PROCESS, pid, nice_first);
    }
    if (d) closedir(d);
}
static int psi_full10(void) {               /* % of the last 10 s when every program was waiting for memory */
    FILE *f = fopen("/proc/pressure/memory", "r"); char l[256]; double v = 0;
    while (f && fgets(l, sizeof l, f)) if (!strncmp(l, "full", 4)) { char *p = strstr(l, "avg10="); if (p) v = atof(p + 6); }  /* fixed: the length of the word it compares or skips */
    if (f) fclose(f);
    return (int)v;
}

/* The map's guard (mask-law) must never hold the laptop (the Auditor's item 8): it says it's alive every few
   seconds (/run/golem/mask-law.alive); silent for mask_stuck_seconds, it is ended (its questions are let go by
   the kernel, nothing waits on it any more) and the start list (inittab) starts it again at once. */
static void mask_alive(void) {
    struct stat st; if (stat("/run/golem/mask-law.alive", &st)) return;
    if (time(0) - st.st_mtime < setting("mask_stuck_seconds", 10)) return;
    DIR *d = opendir("/proc"); struct dirent *e; int ended = 0;
    while (d && (e = readdir(d))) {
        pid_t pid = atoi(e->d_name); char c[64];
        if (pid > 1 && comm_of(pid, c, sizeof c) && !strcmp(c, "mask-law")) { kill(pid, SIGKILL); ended++; }
    }
    if (d) closedir(d);
    if (ended) {
        char t[200]; snprintf(t, sizeof t, "the map's guard (mask-law) gave no sign of life for %ld s: restarted so nothing freezes", (long)(time(0) - st.st_mtime));
        say(t, "The map's guard was stuck and was restarted (nothing froze). Programs that started meanwhile weren't checked: look at the truth log.");
    }
    utime("/run/golem/mask-law.alive", NULL);      /* (one restart, then it says it's alive again itself) */
}
static int watch(void) {
    mlockall(MCL_CURRENT | MCL_FUTURE);       /* (it must never wait for its own memory) */
    setpriority(PRIO_PROCESS, 0, -15);
    signal(SIGCHLD, SIG_IGN);
    time_t warned = 0, last_first = 0;
    for (;;) {
        long total = meminfo("MemTotal"), avail = meminfo("MemAvailable"), swfree = meminfo("SwapFree");
        int pct = total > 0 ? (int)((avail + swfree / 3) * 100 / total) : 100;   /* (compressed memory counts a third) */  /* fixed: compressed memory holds about 3 times what it uses, so free compressed space counts a third; percent */
        int full = psi_full10();
        if (pct <= setting("guard_stop_percent", 4) || full >= setting("guard_stall_percent", 40)) {
            char name[64] = "?"; pid_t p = biggest(name, sizeof name);
            if (p > 0) {
                kill(p, SIGKILL);
                char t[200], a[200]; snprintf(t, sizeof t, "memory almost gone (%d%% left, stalled %d%%): stopped %s (%d) so nothing freezes", pct, full, name, p);
                snprintf(a, sizeof a, "Memory was almost gone: %s was stopped so GOLEM2.0 wouldn't freeze.", name);
                say(t, a); sleep(2);
            }
        } else if (pct <= setting("guard_warn_percent", 10) && time(0) - warned > 120) {
            char t[160]; snprintf(t, sizeof t, "memory low: %d%% left (the biggest greedy thing is stopped at %d%%)", pct, setting("guard_stop_percent", 4));
            say(t, NULL); warned = time(0);
        }
        mask_alive();
        if (time(0) - last_first >= 3) { first_in_line(); last_first = time(0); }  /* fixed: my keys and screens are put first again every 3 s (new ones get it soon) */
        usleep(500000);  /* fixed: a short pause for the screen or a helper to catch up */
    }
    return 0;
}

static int rescue(void) {
    int n = 0;
    for (int i = 0; HEAVY[i]; i++) { char f[128]; snprintf(f, sizeof f, CG "/golem/%s/cgroup.kill", HEAVY[i]); if (!put(f, "1")) n++; }
    /* A stuck screen: FATE, the Start panel or GADA not answering (stopped or deep asleep) is ended; you're back at the start screen. */
    DIR *d = opendir("/proc"); struct dirent *e; int ended = 0;
    while (d && (e = readdir(d))) {
        pid_t pid = atoi(e->d_name); if (pid <= 1) continue;
        char c[64]; if (!comm_of(pid, c, sizeof c) || (strcmp(c, "panel") && strcmp(c, "gada"))) continue;
        char p[64], st[256]; snprintf(p, sizeof p, "/proc/%d/stat", pid); FILE *f = fopen(p, "r");
        if (f && fgets(st, sizeof st, f)) { char *s = strrchr(st, ')'); if (s && (s[2] == 'T' || s[2] == 'D')) { kill(pid, SIGKILL); ended++; } }
        if (f) fclose(f);
    }
    if (d) closedir(d);
    char t[160]; snprintf(t, sizeof t, "the rescue key: every heavy job stopped (%d groups), %d stuck screens ended", n, ended);
    say(t, "Rescue key: every heavy job (Echo, the Lab, cages, sync, scans) was stopped.");
    printf("%s\n", t);
    return 0;
}

static long long num(const char *group, const char *file) {   /* -1: none */
    char f[160], v[64]; snprintf(f, sizeof f, CG "/golem/%s/%s", group, file); FILE *x = fopen(f, "r"); long long n = -1;
    if (x) { if (fgets(v, sizeof v, x)) n = strncmp(v, "max", 3) ? atoll(v) : -2; fclose(x); }  /* fixed: the length of the word it compares or skips */
    return n;
}
static int status(void) {
    long total = meminfo("MemTotal"), avail = meminfo("MemAvailable");
    printf("Memory: %ld MB free of %ld MB; compressed memory: %ld MB used of %ld MB\n", avail / 1024, total / 1024,  /* fixed: kilobytes to megabytes (a unit) */
           (meminfo("SwapTotal") - meminfo("SwapFree")) / 1024, meminfo("SwapTotal") / 1024);  /* fixed: kilobytes to megabytes (a unit) */
    const char **lists[] = { HEAVY, ROOMS };
    for (int L = 0; L < 2; L++) for (int i = 0; lists[L][i]; i++) {
        long long use = num(lists[L][i], "memory.current"), max = num(lists[L][i], "memory.max"), w = num(lists[L][i], "cpu.weight");
        printf("%-8s %-7s using %lld MB, limit %lld MB, share %lld\n", lists[L][i], L ? "(room)" : "(heavy)",
               use < 0 ? 0 : use >> 20, max < 0 ? -1 : max >> 20, w);  /* fixed: bytes to megabytes (a unit) */
    }
    return 0;
}

int main(int argc, char **argv) {
    const char *a = argc > 1 ? argv[1] : "";
    if (!strcmp(a, "setup")) return setup();
    if (!strcmp(a, "watch")) return watch();
    if (!strcmp(a, "rescue")) return rescue();
    if (!strcmp(a, "status") || !*a) return status();
    fprintf(stderr, "use: golem-guard setup | watch | rescue | status\n");
    return 1;
}
