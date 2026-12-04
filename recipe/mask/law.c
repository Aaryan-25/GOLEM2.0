/*
 * mask-law: the map is the law (the Council, 3 Dec). Nothing runs that isn't on GOLEM2.0's map.
 *
 * Every program start (the kernel's fanotify asks before it happens, on every filesystem: the system
 * room, the data room, /tmp, USB sticks) is checked:
 *   - the system files (/usr, and /etc's programs): on the built-in map with their fingerprints (made
 *     when cooked; /usr is locked and checked at every start, so its path is enough);
 *   - anything else: its fingerprint must be on my map (/home/.mask/map.txt: ROOM FINGERPRINT PATH),
 *     and it runs only in its room: Trusted anywhere; Private and Online only inside that room (mask run
 *     puts it there); Cage never here (only inside a cage); Block never.
 *   - not on the map (or changed since: a new fingerprint): stopped first, then I'm asked once:
 *     Trusted / Online / Private / Cage / Block (mask map), with a suggested room by where it came from
 *     (written from GADA: Private; downloaded or from a USB stick: Cage).
 * It never starts a program itself (it would wait for its own answer): what it says goes to a queue
 * (/run/golem/mask-law.queue) that mask-watch turns into truth-log lines and Red alerts.
 * Scripts handed to a script runner by name ("sh file", "bash file", "awk -f file"): the runners ask too
 * (see ask-mask.h): through the kernel's own check, which lands here like a program start, or, for a
 * file without x, through /run/golem/mask-law.sock, answered here with the same rules. Files read with
 * "." or "source" are asked about over the socket too (the Council, 4 Dec): on the map like scripts, plus
 * the admin-only settings files (root's, nobody else may change them, on GOLEM2.0's own disks: /etc and
 * the data room's admin folders) count as on the map by that rule; my own files may be read by my shells.
 * Trust what I make (the Council, 4 Dec; narrowed by the Auditor): a file saved in GADA's editor, or written by
 * my settings, that isn't on the map yet goes on it by itself, into Trusted (runs anywhere, may use my files),
 * with a truth-log line; anything a program writes from the terminal asks;
 * downloads, USB sticks, copies and anything from outside are stopped and asked about.
 */
#define _GNU_SOURCE
#include <fcntl.h>
#include <limits.h>
#include <poll.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/fanotify.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/stat.h>
#include <sys/vfs.h>
#include <time.h>
#include <unistd.h>

/* ---------- SHA-256 (public domain, after Brad Conte's) ---------- */
typedef struct { uint8_t d[64]; uint32_t l; uint64_t bl; uint32_t s[8]; } Sha;
static const uint32_t K[64] = {0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
 0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,0x0fc19dc6,
 0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,
 0x06ca6351,0x14292967,0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,
 0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,
 0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
#define ROR(a,b) (((a) >> (b)) | ((a) << (32 - (b))))
static void sha_block(Sha *c) {
    uint32_t m[64], a, b, cc, d, e, f, g, h, t1, t2;
    for (int i = 0, j = 0; i < 16; i++, j += 4) m[i] = (c->d[j] << 24) | (c->d[j+1] << 16) | (c->d[j+2] << 8) | c->d[j+3];  /* fixed: SHA-256's own constants (the fingerprint maths) */
    for (int i = 16; i < 64; i++) m[i] = (ROR(m[i-2],17) ^ ROR(m[i-2],19) ^ (m[i-2] >> 10)) + m[i-7] + (ROR(m[i-15],7) ^ ROR(m[i-15],18) ^ (m[i-15] >> 3)) + m[i-16];  /* fixed: SHA-256's own constants (the fingerprint maths) */
    a = c->s[0]; b = c->s[1]; cc = c->s[2]; d = c->s[3]; e = c->s[4]; f = c->s[5]; g = c->s[6]; h = c->s[7];
    for (int i = 0; i < 64; i++) {  /* fixed: SHA-256's own 64 rounds (the fingerprint maths) */
        t1 = h + (ROR(e,6) ^ ROR(e,11) ^ ROR(e,25)) + ((e & f) ^ (~e & g)) + K[i] + m[i];  /* fixed: SHA-256's own constants (the fingerprint maths) */
        t2 = (ROR(a,2) ^ ROR(a,13) ^ ROR(a,22)) + ((a & b) ^ (a & cc) ^ (b & cc));  /* fixed: SHA-256's own constants (the fingerprint maths) */
        h = g; g = f; f = e; e = d + t1; d = cc; cc = b; b = a; a = t1 + t2;
    }
    c->s[0] += a; c->s[1] += b; c->s[2] += cc; c->s[3] += d; c->s[4] += e; c->s[5] += f; c->s[6] += g; c->s[7] += h;
}
static long deadline;                         /* the time limit of the check in hand (ms; 0 = none) */
static long now_ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000L + t.tv_nsec / 1000000; }  /* fixed: ms in a second, ns in a ms (units) */
static int too_slow;                          /* the last fingerprint ran past the time limit */
static void sha_fd(int fd, char out[65]) {
    Sha c = {.s = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19}};
    uint8_t buf[65536]; ssize_t n; off_t off = 0; too_slow = 0;
    while ((n = pread(fd, buf, sizeof buf, off)) > 0) {
        if (deadline && now_ms() > deadline) { too_slow = 1; out[0] = 0; return; }   /* (never freeze: past the limit, stop reading) */
        off += n;
        for (ssize_t i = 0; i < n; i++) { c.d[c.l++] = buf[i]; if (c.l == 64) { sha_block(&c); c.bl += 512; c.l = 0; } }  /* fixed: the font picture's size and its letters (the printable ones, 32 to 127) */
    }
    uint32_t i = c.l; c.d[i++] = 0x80;
    if (c.l >= 56) { while (i < 64) c.d[i++] = 0; sha_block(&c); i = 0; }  /* fixed: SHA-256's own constants (the fingerprint maths) */
    while (i < 56) c.d[i++] = 0;  /* fixed: SHA-256's own constants (the fingerprint maths) */
    c.bl += c.l * 8; for (int k = 0; k < 8; k++) c.d[63 - k] = c.bl >> (8 * k);  /* fixed: SHA-256's own constants (the fingerprint maths) */
    sha_block(&c);
    for (int k = 0; k < 32; k++) sprintf(out + 2 * k, "%02x", (c.s[k / 4] >> (24 - (k % 4) * 8)) & 0xff);  /* fixed: a list or buffer size (memory, not a choice) */
}

/* ---------- The maps ---------- */
typedef struct { char *key; char room; } Entry;            /* key: a path (system) or a fingerprint (mine) */
static Entry *sys_map, *my_map, *my_paths; static int nsys, nmy, npaths;   /* my_paths: the map's last answer for a path */
static int cmp(const void *a, const void *b) { return strcmp(((Entry *)a)->key, ((Entry *)b)->key); }
static char find(Entry *m, int n, const char *k) { Entry e = {(char *)k, 0}, *r = bsearch(&e, m, n, sizeof e, cmp); return r ? r->room : 0; }
static void add(Entry **m, int *n, int *cap, const char *k, char room) {
    if (*n == *cap) { *cap = *cap ? *cap * 2 : 4096; *m = realloc(*m, *cap * sizeof **m); }  /* fixed: a buffer or list size (memory, not a choice) */
    (*m)[*n].key = strdup(k); (*m)[(*n)++].room = room;
}
static void load_system(void) {   /* system.sha256 ("FINGERPRINT  ./usr/...") and /etc's programs */
    const char *lists[] = {"/usr/local/lib/golem/system.sha256", "/usr/local/lib/golem/system-etc-programs.sha256", 0};
    int cap = 0; char line[PATH_MAX + 100];  /* fixed: a list or buffer size (memory, not a choice) */
    for (int i = 0; lists[i]; i++) {
        FILE *f = fopen(lists[i], "r");
        while (f && fgets(line, sizeof line, f)) {
            line[strcspn(line, "\n")] = 0; char *p = strstr(line, "  ./"); if (!p) continue;
            add(&sys_map, &nsys, &cap, p + 3, 't');  /* fixed: skips the "./" in front of each path in the fingerprint list */
        }
        if (f) fclose(f);
    }
    qsort(sys_map, nsys, sizeof *sys_map, cmp);
}
#define MYMAP "/home/.mask/map.txt"
static struct timespec my_when; static ino_t my_ino; static off_t my_size;
static void load_mine(void) {     /* ROOM FINGERPRINT PATH; room: trusted online private cage block */
    struct stat st; if (stat(MYMAP, &st)) return;              /* (reread whenever it changed: time to the nanosecond, file, size) */
    if (st.st_mtim.tv_sec == my_when.tv_sec && st.st_mtim.tv_nsec == my_when.tv_nsec && st.st_ino == my_ino && st.st_size == my_size) return;
    my_when = st.st_mtim; my_ino = st.st_ino; my_size = st.st_size;
    for (int i = 0; i < nmy; i++) free(my_map[i].key);
    for (int i = 0; i < npaths; i++) free(my_paths[i].key);
    nmy = 0; npaths = 0; static int cap, pcap;
    FILE *f = fopen(MYMAP, "r"); char room[16], sum[80], line[PATH_MAX + 120], path[PATH_MAX];  /* fixed: a list or buffer size (memory, not a choice) */
    while (f && fgets(line, sizeof line, f)) {
        int k = sscanf(line, "%15s %79s %4095[^\n]", room, sum, path);  /* fixed: a path's longest length (Linux's own) */
        if (k < 2 || strlen(sum) != 64) continue;  /* fixed: a fingerprint is 64 letters long */
        add(&my_map, &nmy, &cap, sum, room[0]);
        if (k == 3) {                              /* (a later line for the same path is the newer answer) */  /* fixed: three fields: room, fingerprint, path */
            Entry *e = NULL; for (int i = 0; i < npaths; i++) if (!strcmp(my_paths[i].key, path)) e = &my_paths[i];
            if (e) e->room = room[0]; else add(&my_paths, &npaths, &pcap, path, room[0]);
        }
    }
    if (f) fclose(f);
    qsort(my_map, nmy, sizeof *my_map, cmp); qsort(my_paths, npaths, sizeof *my_paths, cmp);
}

/* Fingerprints of files already seen, so each program is read only once until it changes. */
typedef struct { dev_t dev; ino_t ino; struct timespec mt; off_t size; char sum[65]; } Seen;
static Seen seen[512]; static int nseen_i;
static const char *fingerprint(int fd) {
    struct stat st; if (fstat(fd, &st)) return NULL;
    for (int i = 0; i < 512; i++) if (seen[i].ino == st.st_ino && seen[i].dev == st.st_dev && seen[i].size == st.st_size  /* fixed: the font picture's size and its letters (the printable ones, 32 to 127) */
        && seen[i].mt.tv_sec == st.st_mtim.tv_sec && seen[i].mt.tv_nsec == st.st_mtim.tv_nsec) return seen[i].sum;
    Seen *s = &seen[nseen_i++ % 512]; s->dev = st.st_dev; s->ino = st.st_ino; s->mt = st.st_mtim; s->size = st.st_size;  /* fixed: the font picture's size and its letters (the printable ones, 32 to 127) */
    sha_fd(fd, s->sum); if (too_slow) { s->ino = 0; s->dev = 0; return NULL; } return s->sum;
}

/* settings: read straight from the file (never a program start) */
/* A number from the settings (/etc/golem/settings.conf), read at most once a minute. */
static int setting_i(const char *key, int start) {
    static char text[16384]; static time_t when; if (time(0) - when > 60) { when = time(0); text[0] = '\n'; text[1] = 0;  /* fixed: settings are read again at most once a minute (the guard must stay fast) */
        FILE *f = fopen("/etc/golem/settings.conf", "r"); if (f) { size_t n = fread(text + 1, 1, sizeof text - 2, f); text[n + 1] = 0; fclose(f); } }
    char want[96]; snprintf(want, sizeof want, "\n%s=", key); char *p = strstr(text, want), *q = NULL;
    while (p) { q = p; p = strstr(p + 1, want); }               /* (the last one counts) */
    return q ? atoi(q + strlen(want)) : start;
}

/* ---------- What it says (a queue for mask-watch; never a program start of its own) ---------- */
static void say(const char *kind, const char *path, const char *sum, const char *extra) {
    static char last[PATH_MAX + 80]; static time_t when; char key[PATH_MAX + 80];  /* fixed: a list or buffer size (memory, not a choice) */
    snprintf(key, sizeof key, "%s %s", kind, sum ? sum : path);
    if (!strcmp(key, last) && time(0) - when < setting_i("mask_law_quiet_seconds", 30)) return;          /* (once, not on every try) */
    snprintf(last, sizeof last, "%s", key); when = time(0);
    int q = open("/run/golem/mask-law.queue", O_WRONLY | O_APPEND | O_CREAT | O_CLOEXEC, 0600); if (q < 0) return;
    dprintf(q, "%s\t%s\t%s\t%s\n", kind, path, sum ? sum : "-", extra ? extra : "-"); close(q);
}
static int in_room(pid_t pid, const char *room) {
    char p[64], l[512]; snprintf(p, sizeof p, "/proc/%d/cgroup", pid); FILE *f = fopen(p, "r"); int in = 0;
    while (f && fgets(l, sizeof l, f)) { char want[64]; snprintf(want, sizeof want, "/golem/%s\n", room); if (strstr(l, want)) in = 1; }
    if (f) fclose(f);
    return in;
}
static int removable(int fd) {  /* a USB stick's kind of disk (FAT, exFAT, NTFS) */
    struct statfs fs;
    return !fstatfs(fd, &fs) && (fs.f_type == 0x4d44 || fs.f_type == 0x2011BAB0 || fs.f_type == 0x5346544e || fs.f_type == 0x7366746e);
}
static const char *origin_of(const char *path) {     /* the newest record of where the file came from, or "" */
    static char from[32]; char l[PATH_MAX + 40], f[32], p[PATH_MAX]; from[0] = 0;  /* fixed: a list or buffer size (memory, not a choice) */
    FILE *o = fopen("/home/.mask/origin.txt", "r");
    while (o && fgets(l, sizeof l, o)) if (sscanf(l, "%31s %4095[^\n]", f, p) == 2 && !strcmp(p, path)) snprintf(from, sizeof from, "%s", f);
    if (o) fclose(o);
    return from;
}
static int mine(const char *path, int fd) {         /* saved by GADA's editor, or by my settings */
    if (removable(fd) || !strncmp(path, "/run/media/", 11) || !strncmp(path, "/mnt/", 5)) return 0;  /* fixed: the length of the word it compares or skips */
    const char *f = origin_of(path); return !strcmp(f, "gada") || !strcmp(f, "settings");
}
static const char *suggest(const char *path, int fd) {  /* by where it came from */
    if (removable(fd) || !strncmp(path, "/run/media/", 11) || !strncmp(path, "/mnt/", 5)) return "cage";  /* fixed: the length of the word it compares or skips */
    if (!strcmp(origin_of(path), "pasted")) return "private";  /* a lot of pasted text: from outside, a room (the Council, 4 Dec) */
    return mine(path, fd) ? "trusted" : "cage";         /* downloaded, copied in, or not known: the strongest */
}
static int admin_only(int fd, const char *path) {   /* a settings file only admin can change, on GOLEM2.0's own disks */
    struct stat st;
    return !fstat(fd, &st) && S_ISREG(st.st_mode) && st.st_uid == 0 && !(st.st_mode & 022) && !removable(fd)
        && (!strncmp(path, "/etc/", 5) || !strncmp(path, "/home/.", 7));  /* fixed: the length of the word it compares or skips */
}
static void auto_map(const char *sum, const char *path) {   /* trust what I make: onto my map, room Trusted */
    int f = open(MYMAP, O_WRONLY | O_APPEND | O_CREAT | O_CLOEXEC, 0600); if (f < 0) return;
    dprintf(f, "trusted %s %s\n", sum, path); close(f); say("AUTO", path, sum, "trusted");
}

/* A system file counts only if it really is the file at that path in GOLEM2.0's own (locked) system, as the
 * Mask sees it: same disk, same file number. A look-alike path (a drive mounted over /usr in a private corner,
 * a copy somewhere that prints as "/usr/...") is not it (the Auditor, 4 Dec). */
static int real_system_file(int fd, const char *path) {
    struct stat a, b;
    return find(sys_map, nsys, path) && !fstat(fd, &a) && !stat(path, &b) && a.st_dev == b.st_dev && a.st_ino == b.st_ino;
}
/* The program loader (ld-linux) may start only as the helper the kernel brings in for a program it has just
 * been asked about; started by itself ("ld-linux.so PROGRAM") it would run PROGRAM without asking. */
static struct { pid_t pid; long at; } recent[1024]; static int nrecent;   /* fixed: a list size (memory, not a choice) */
static int loader(const char *path) { const char *b = strrchr(path, '/'); return b && !strncmp(b + 1, "ld-linux", 8); }  /* fixed: the length of "ld-linux" */
static long law_began;   /* when the marks were placed: a program started just before has its loader opened just after */
static int just_started(pid_t pid) {      /* was this process's program just let start? (then the loader is its helper) */
    long t = now_ms();
    for (int i = 0; i < 1024; i++) if (recent[i].pid == pid && t - recent[i].at < 10000) { recent[i].pid = 0; return 1; }  /* fixed: the loader comes right after its program was let start (10 s even on a busy start); 1024: the list's size */
    return 0;
}
/* kind: 'x' a program or script to run, 's' a file a shell reads with "." or "source". */
static int decide(pid_t pid, int fd, const char *path, char kind) {
    if (kind == 'x' && loader(path)) {
        int settling = now_ms() - law_began < 3000;   /* fixed: the first 3 s after the Mask starts (or restarts): a program started a moment before it watched has its loader opened a moment after */
        if ((!just_started(pid) && !settling) || !real_system_file(fd, path)) {
            char ex[64], who[PATH_MAX] = "-"; snprintf(ex, sizeof ex, "/proc/%d/exe", pid); ssize_t k = readlink(ex, who, sizeof who - 1); if (k > 0) who[k] = 0;  /* fixed: a list or buffer size (memory, not a choice) */
            say("LOADER", path, "-", who); return FAN_DENY; }
        return FAN_ALLOW;
    }
    if (real_system_file(fd, path)) return FAN_ALLOW;           /* a system file, on the built-in map, really that file */
    int piped = !strncmp(path, "/memfd:golem-piped-script", 25);  /* fixed: the length of the word it compares or skips */
    if (kind == 's' && admin_only(fd, path)) return FAN_ALLOW;  /* an admin-only settings file (on the map by rule) */
    deadline = now_ms() + setting_i("mask_check_ms", 2000);
    const char *sum = fingerprint(fd); deadline = 0; char room;
    if (!sum && too_slow) {                    /* (never freeze: past the time limit, the map's last answer for this path) */
        load_mine(); room = find(my_paths, npaths, path);
        say("SLOW", path, "-", room == 't' ? "trusted" : room == 'p' ? "private" : room == 'o' ? "online" : room == 'c' ? "cage" : room == 'b' ? "block" : "none");
        if (!room) return FAN_DENY;
        sum = "-";
    } else {
        if (!sum) return FAN_DENY;
        load_mine(); room = find(my_map, nmy, sum);
    }
    if (!room && !piped && sum[0] != '-' && mine(path, fd)) { auto_map(sum, path); load_mine(); room = 't'; }
    switch (room) {
    case 't': return FAN_ALLOW;
    case 'p': case 'o': {
        const char *r = room == 'p' ? "private" : "online";
        if (kind == 's' || in_room(pid, r)) return FAN_ALLOW;   /* (my own files may be read by my shells) */
        say("ROOM", path, sum, r); return FAN_DENY; }
    case 'c': say("CAGE", path, sum, "cage"); return FAN_DENY;
    case 'b': say("BLOCKED", path, sum, "block"); return FAN_DENY;
    default:  if (piped) { say("PIPED", path, sum, "-"); return FAN_DENY; }   /* (nothing to give a room: it isn't a file) */
              say("ASK", path, sum, suggest(path, fd)); return FAN_DENY;
    }
}

/* A script runner asks about a script file it was given (it hands over the open file; see ask-mask.h). */
static int ask_sock = -1;
static void open_ask(void) {
    ask_sock = socket(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC | SOCK_NONBLOCK, 0); if (ask_sock < 0) return;
    struct sockaddr_un a = { .sun_family = AF_UNIX }; strcpy(a.sun_path, "/run/golem/mask-law.sock"); unlink(a.sun_path);
    if (bind(ask_sock, (struct sockaddr *)&a, sizeof a) || listen(ask_sock, 16)) { close(ask_sock); ask_sock = -1; return; }  /* fixed: how many script runners may wait at once to ask (a queue size) */
    chmod(a.sun_path, 0666);                                   /* (everyone's script runners may ask) */
}
static void answer_ask(void) {
    int c = accept4(ask_sock, NULL, NULL, SOCK_CLOEXEC); if (c < 0) return;
    struct timeval tv = { 1, 0 }; setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
    struct ucred who; socklen_t wl = sizeof who; char ch, ans = 'n'; struct iovec io = { &ch, 1 };
    union { char b[CMSG_SPACE(sizeof(int))]; struct cmsghdr h; } u;
    struct msghdr m = { .msg_iov = &io, .msg_iovlen = 1, .msg_control = u.b, .msg_controllen = sizeof u.b };
    if (!getsockopt(c, SOL_SOCKET, SO_PEERCRED, &who, &wl) && recvmsg(c, &m, MSG_CMSG_CLOEXEC) == 1) {
        struct cmsghdr *h = CMSG_FIRSTHDR(&m);
        if (h && h->cmsg_type == SCM_RIGHTS) {
            int fd; memcpy(&fd, CMSG_DATA(h), sizeof fd);
            char p[64], path[PATH_MAX] = "?"; snprintf(p, sizeof p, "/proc/self/fd/%d", fd);
            ssize_t k = readlink(p, path, sizeof path - 1); if (k > 0) path[k] = 0;
            struct stat st;
            if (!fstat(fd, &st) && S_ISREG(st.st_mode) && decide(who.pid, fd, path, ch == 's' ? 's' : 'x') == FAN_ALLOW) ans = 'y';
            close(fd);
        }
    }
    if (write(c, &ans, 1) < 0) { /* (the runner gave up waiting: it already treats that as no) */ }
    close(c);
}

/* Every filesystem that can hold programs gets watched, also ones added later (USB sticks). */
static int fan;
static void mark_all(void) {
    static char marked[64][PATH_MAX]; static int n;
    FILE *f = fopen("/proc/self/mounts", "r"); char dev[256], dir[PATH_MAX], type[64];
    while (f && fscanf(f, "%255s %4095s %63s %*[^\n]", dev, dir, type) == 3) {  /* fixed: field widths that fit the buffers (memory, not a choice) */
        if (strcmp(type, "ext4") && strcmp(type, "vfat") && strcmp(type, "tmpfs") && strcmp(type, "exfat") && strcmp(type, "ntfs3")
            && strcmp(type, "iso9660") && strcmp(type, "squashfs") && strcmp(type, "overlay") && strcmp(type, "fuseblk")) continue;
        int done = 0; for (int i = 0; i < n; i++) if (!strcmp(marked[i], dir)) done = 1;
        if (done || n == 64) continue;  /* fixed: a list or buffer size (memory, not a choice) */
        if (fanotify_mark(fan, FAN_MARK_ADD | FAN_MARK_FILESYSTEM, FAN_OPEN_EXEC_PERM, AT_FDCWD, dir) == 0
            || fanotify_mark(fan, FAN_MARK_ADD | FAN_MARK_MOUNT, FAN_OPEN_EXEC_PERM, AT_FDCWD, dir) == 0) snprintf(marked[n++], PATH_MAX, "%s", dir);
    }
    if (f) fclose(f);
}

int main(void) {
    fan = fanotify_init(FAN_CLASS_CONTENT | FAN_CLOEXEC, O_RDONLY | O_LARGEFILE | O_CLOEXEC);
    if (fan < 0) { perror("mask-law: fanotify"); return 1; }
    load_system(); if (!nsys) { fprintf(stderr, "mask-law: the built-in map is missing\n"); return 1; }
    mark_all(); law_began = now_ms(); open_ask(); say("STARTED", "-", NULL, NULL);
    mlockall(MCL_CURRENT | MCL_FUTURE); setpriority(PRIO_PROCESS, 0, -15);   /* (it must never wait for memory or a turn) */  /* fixed: as high as the keys' helper (golem-input) */
    int alive = open("/run/golem/mask-law.alive", O_WRONLY | O_CREAT | O_CLOEXEC, 0644);   /* the guard watches this: stuck = restarted */
    char buf[8192] __attribute__((aligned(__alignof__(struct fanotify_event_metadata))));
    pid_t self = getpid(); time_t last = 0;
    for (;;) {
        struct pollfd pf[2] = { { fan, POLLIN, 0 }, { ask_sock, POLLIN, 0 } };
        if (poll(pf, ask_sock < 0 ? 1 : 2, 3000) > 0 && (pf[1].revents & POLLIN)) answer_ask();  /* fixed: it wakes every 3 s to look for new disks (USB sticks) to guard */
        if (pf[0].revents & POLLIN) {
            ssize_t len = read(fan, buf, sizeof buf);
            struct fanotify_event_metadata *m = (void *)buf;
            for (; len > 0 && FAN_EVENT_OK(m, len); m = FAN_EVENT_NEXT(m, len)) {
                if (m->fd < 0) continue;
                char p[64], path[PATH_MAX] = "?"; snprintf(p, sizeof p, "/proc/self/fd/%d", m->fd);
                ssize_t k = readlink(p, path, sizeof path - 1); if (k > 0) path[k] = 0;
                struct fanotify_response r = { m->fd, m->pid == self ? FAN_ALLOW : decide(m->pid, m->fd, path, 'x') };
                if (r.response == FAN_ALLOW && m->pid != self && !loader(path)) {   /* a program let start: its loader may follow */
                    recent[nrecent % 1024].pid = m->pid; recent[nrecent % 1024].at = now_ms(); nrecent++; }  /* fixed: the list's size */
                if (write(fan, &r, sizeof r) < 0) perror("mask-law: answer");
                close(m->fd);
            }
        }
        if (alive >= 0) futimens(alive, NULL);                    /* (I'm alive: the guard checks this) */
        if (time(0) - last >= 5) { mark_all(); last = time(0); }  /* fixed: it looks for new disks to guard every 5 s */
    }
}
