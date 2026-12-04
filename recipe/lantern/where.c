/*
 * lantern-where: which company and country an internet address belongs to, without asking anyone
 * (the Lantern's live connections and records use it; everything stays on the laptop).
 *
 *   lantern-where ADDRESS...      prints "ADDRESS|company|country" for each (IPv4 or IPv6)
 *   lantern-where app tcp|udp PORT    which program owns this laptop's end of a connection (its name)
 *   lantern-where resolve NAME    the addresses of a site name (asked through the Lantern), one per line
 *   lantern-where build OUT COUNTRY4.csv COUNTRY6.csv ASN4.csv ASN6.csv
 *                                 (while cooking) turns the open address lists into one small file
 * The lists: sapics/ip-location-db, "user-country" and "origin-asn" (public domain, PDDL),
 * pinned to one version and fingerprint-checked by the cook.
 * The file: /home/.lantern/where.db (unpacked from /usr/local/lib/golem/where.db.xz at the start).
 * IPv6 addresses are looked up by their first 64 bits (networks are never smaller than that).
 */
#include <arpa/inet.h>
#include <dirent.h>
#include <netdb.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#define DB "/home/.lantern/where.db"
#define NONE 0xFFFFFFFFu
static const char MAGIC[8] = "GWHERE1";

/* ---------------- build (while cooking) ---------------- */
typedef struct { uint64_t start, end; uint32_t val; } Range;
typedef struct { Range *r; size_t n, cap; } Ranges;
static void add(Ranges *rs, uint64_t s, uint64_t e, uint32_t v) {
    if (rs->n == rs->cap) { rs->cap = rs->cap ? rs->cap * 2 : 65536; rs->r = realloc(rs->r, rs->cap * sizeof(Range)); }  /* fixed: a buffer or list size (memory, not a choice) */
    rs->r[rs->n++] = (Range){s, e, v};
}
static int cmp(const void *a, const void *b) {
    const Range *x = a, *y = b; return x->start < y->start ? -1 : x->start > y->start;
}
static char **names; static size_t nnames, capnames;
#define HASH (1u << 18)
static uint32_t *slot;                               /* the same company name is kept once */
static uint32_t name_id(const char *s) {
    if (!slot) { slot = malloc(HASH * sizeof *slot); memset(slot, 0xff, HASH * sizeof *slot); }
    uint32_t h = 2166136261u; for (const char *c = s; *c; c++) h = (h ^ (unsigned char)*c) * 16777619u;
    for (h &= HASH - 1; slot[h] != NONE; h = (h + 1) & (HASH - 1)) if (!strcmp(names[slot[h]], s)) return slot[h];
    if (nnames == capnames) { capnames = capnames ? capnames * 2 : 4096; names = realloc(names, capnames * sizeof *names); }  /* fixed: a buffer or list size (memory, not a choice) */
    names[nnames] = strdup(s); slot[h] = nnames; return nnames++;
}
static int key(const char *ip, int v6, uint64_t *out) {
    unsigned char b[16];
    if (inet_pton(v6 ? AF_INET6 : AF_INET, ip, b) != 1) return 0;
    uint64_t k = 0; for (int i = 0; i < (v6 ? 8 : 4); i++) k = k << 8 | b[i];  /* fixed: the address book file's layout (bytes per field), not a choice */
    *out = k; return 1;
}
static void read_list(const char *path, int v6, int asn, Ranges *rs) {
    FILE *f = fopen(path, "r"); if (!f) { perror(path); exit(1); }
    char line[1024];
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        char *a = line, *b = strchr(a, ','); if (!b) continue; *b++ = 0;
        char *c = strchr(b, ','); if (!c) continue; *c++ = 0;
        uint64_t s, e; if (!key(a, v6, &s) || !key(b, v6, &e)) continue;
        uint32_t v;
        if (!asn) { if (strlen(c) < 2) continue; v = (uint32_t)(unsigned char)c[0] << 8 | (unsigned char)c[1]; }  /* fixed: the address book file's layout (bytes per field), not a choice */
        else {
            char *nm = strchr(c, ','); if (!nm) continue; *nm++ = 0;
            if (*nm == '"') { nm++; char *q = strrchr(nm, '"'); if (q) *q = 0; }
            char both[600]; snprintf(both, sizeof both, "%s (AS%s)", nm, c);
            v = name_id(both);
        }
        add(rs, s, e, v);
    }
    fclose(f);
}
/* Sort, fill the gaps with "nobody", join neighbours with the same answer; write starts + answers. */
static void write_table(FILE *o, Ranges *rs, int v6, int asn) {
    qsort(rs->r, rs->n, sizeof(Range), cmp);
    uint64_t *st = malloc((rs->n * 2 + 1) * sizeof *st); uint32_t *va = malloc((rs->n * 2 + 1) * sizeof *va);
    size_t m = 0; uint64_t next = 0; int any = 0;
    for (size_t i = 0; i < rs->n; i++) {
        Range r = rs->r[i];
        if (any && r.start <= st[m - 1]) { va[m - 1] = r.val; next = r.end + 1; continue; }   /* (smaller than /64) */
        if (!any || r.start > next) { st[m] = any ? next : 0; va[m++] = NONE; }
        if (m && va[m - 1] == r.val) { next = r.end + 1; any = 1; continue; }
        st[m] = r.start; va[m++] = r.val; next = r.end + 1; any = 1;
    }
    st[m] = next; va[m++] = NONE;
    uint32_t n = m; fwrite(&n, 4, 1, o);  /* fixed: the address book file's layout (bytes per field), not a choice */
    for (size_t i = 0; i < m; i++) { if (v6) fwrite(&st[i], 8, 1, o); else { uint32_t s4 = st[i]; fwrite(&s4, 4, 1, o); } }  /* fixed: the address book file's layout (bytes per field), not a choice */
    for (size_t i = 0; i < m; i++) {
        if (asn) fwrite(&va[i], 4, 1, o);  /* fixed: the address book file's layout (bytes per field), not a choice */
        else { uint16_t c = va[i] == NONE ? 0 : va[i]; fwrite(&c, 2, 1, o); }
    }
    fprintf(stderr, "  %s %s: %zu ranges -> %zu\n", v6 ? "IPv6" : "IPv4", asn ? "companies" : "countries", rs->n, m);
    free(st); free(va);
}
static int build(int argc, char **argv) {
    if (argc != 7) { fprintf(stderr, "use: lantern-where build OUT C4 C6 A4 A6\n"); return 1; }  /* fixed: a fixed count of fields or arguments (the format's, not a choice) */
    Ranges c4 = {0}, c6 = {0}, a4 = {0}, a6 = {0};
    read_list(argv[3], 0, 0, &c4); read_list(argv[4], 1, 0, &c6);
    read_list(argv[5], 0, 1, &a4); read_list(argv[6], 1, 1, &a6);
    FILE *o = fopen(argv[2], "wb"); if (!o) { perror(argv[2]); return 1; }
    fwrite(MAGIC, 8, 1, o);  /* fixed: the address book file's layout (bytes per field), not a choice */
    write_table(o, &c4, 0, 0); write_table(o, &c6, 1, 0); write_table(o, &a4, 0, 1); write_table(o, &a6, 1, 1);
    uint32_t n = nnames; fwrite(&n, 4, 1, o);  /* fixed: the address book file's layout (bytes per field), not a choice */
    uint32_t off = 0; for (size_t i = 0; i < nnames; i++) { fwrite(&off, 4, 1, o); off += strlen(names[i]) + 1; }  /* fixed: the address book file's layout (bytes per field), not a choice */
    for (size_t i = 0; i < nnames; i++) fwrite(names[i], strlen(names[i]) + 1, 1, o);
    fprintf(stderr, "  %zu companies\n", nnames);
    return fclose(o) != 0;
}

/* ---------------- look up ---------------- */
typedef struct { uint32_t n; const unsigned char *starts, *vals; } Table;
static const unsigned char *db, *dbend;
static const unsigned char *take(const unsigned char *p, Table *t, int v6, int asn) {
    if (p + 4 > dbend) return NULL;  /* fixed: the address book file's layout (a 4-byte count) */
    memcpy(&t->n, p, 4); p += 4; t->starts = p; p += (size_t)t->n * (v6 ? 8 : 4); t->vals = p; p += (size_t)t->n * (asn ? 4 : 2);  /* fixed: the address book file's layout (bytes per field), not a choice */
    return p <= dbend ? p : NULL;
}
static uint32_t find(const Table *t, uint64_t k, int v6, int asn) {
    long lo = 0, hi = (long)t->n - 1, at = -1;
    while (lo <= hi) {
        long mid = (lo + hi) / 2; uint64_t s;
        if (v6) memcpy(&s, t->starts + mid * 8, 8); else { uint32_t s4; memcpy(&s4, t->starts + mid * 4, 4); s = s4; }  /* fixed: the address book file's layout (bytes per field), not a choice */
        if (s <= k) { at = mid; lo = mid + 1; } else hi = mid - 1;
    }
    if (at < 0) return NONE;
    if (asn) { uint32_t v; memcpy(&v, t->vals + at * 4, 4); return v; }  /* fixed: the address book file's layout (bytes per field), not a choice */
    uint16_t c; memcpy(&c, t->vals + at * 2, 2); return c ? c : NONE;
}
/* ---------------- which program ---------------- */
static unsigned long socket_of(const char *proto, unsigned port) {     /* /proc/net/tcp(6), udp(6) */
    const char *v[2] = {"", "6"};
    for (int i = 0; i < 2; i++) {
        char p[64], line[512]; snprintf(p, sizeof p, "/proc/net/%s%s", proto, v[i]);
        FILE *f = fopen(p, "r"); if (!f) continue;
        while (fgets(line, sizeof line, f)) {
            char local[128]; unsigned lport; unsigned long inode; int uid;
            if (sscanf(line, " %*d: %127[0-9A-Fa-f]:%x %*s %*s %*s %*s %*s %d %*d %lu", local, &lport, &uid, &inode) == 4  /* fixed: a fixed count of fields or arguments (the format's, not a choice) */
                && lport == port && inode) { fclose(f); return inode; }
        }
        fclose(f);
    }
    return 0;
}
static int app(const char *proto, unsigned port) {
    unsigned long ino = socket_of(proto, port);
    if (!ino) { puts("?"); return 0; }
    char want[64]; snprintf(want, sizeof want, "socket:[%lu]", ino);
    DIR *d = opendir("/proc"); struct dirent *e;
    while (d && (e = readdir(d))) {
        if (e->d_name[0] < '1' || e->d_name[0] > '9') continue;
        char p[300]; snprintf(p, sizeof p, "/proc/%s/fd", e->d_name);
        DIR *fd = opendir(p); struct dirent *x;
        while (fd && (x = readdir(fd))) {
            char l[600], t[64] = {0}; snprintf(l, sizeof l, "%s/%s", p, x->d_name);
            if (readlink(l, t, sizeof t - 1) > 0 && !strcmp(t, want)) {
                char c[300], comm[64] = "?"; snprintf(c, sizeof c, "/proc/%s/comm", e->d_name);
                FILE *f = fopen(c, "r"); if (f) { if (fgets(comm, sizeof comm, f)) comm[strcspn(comm, "\n")] = 0; fclose(f); }
                printf("%s\n", comm); closedir(fd); closedir(d); return 0;
            }
        }
        if (fd) closedir(fd);
    }
    if (d) closedir(d);
    puts("?"); return 0;
}

static int resolve(const char *name) {
    struct addrinfo hints = {0}, *res, *r; hints.ai_socktype = SOCK_DGRAM;
    if (getaddrinfo(name, NULL, &hints, &res)) return 1;
    for (r = res; r; r = r->ai_next) {
        char ip[64] = "";
        if (r->ai_family == AF_INET) inet_ntop(AF_INET, &((struct sockaddr_in *)r->ai_addr)->sin_addr, ip, sizeof ip);
        else if (r->ai_family == AF_INET6) inet_ntop(AF_INET6, &((struct sockaddr_in6 *)r->ai_addr)->sin6_addr, ip, sizeof ip);
        if (*ip) puts(ip);
    }
    freeaddrinfo(res); return 0;
}

int main(int argc, char **argv) {
    if (argc > 1 && !strcmp(argv[1], "build")) return build(argc, argv);
    if (argc == 3 && !strcmp(argv[1], "resolve")) return resolve(argv[2]);  /* fixed: a fixed count of fields or arguments (the format's, not a choice) */
    if (argc == 4 && !strcmp(argv[1], "app")) return app(argv[2], (unsigned)atoi(argv[3]));  /* fixed: a fixed count of fields or arguments (the format's, not a choice) */
    if (argc < 2) { fprintf(stderr, "use: lantern-where ADDRESS...\n"); return 1; }
    const char *path = getenv("LANTERN_WHERE") ? getenv("LANTERN_WHERE") : DB;     /* (tests) */
    int fd = open(path, O_RDONLY); struct stat sb;
    if (fd < 0 || fstat(fd, &sb) || sb.st_size < 12) { fprintf(stderr, "lantern-where: no %s\n", path); return 1; }  /* fixed: the address book file's layout (bytes per field), not a choice */
    db = mmap(NULL, sb.st_size, PROT_READ, MAP_PRIVATE, fd, 0); dbend = db + sb.st_size;
    if (db == MAP_FAILED || memcmp(db, MAGIC, 8)) { fprintf(stderr, "lantern-where: %s is not ours\n", DB); return 1; }  /* fixed: the length of the word it compares or skips */
    Table c4, c6, a4, a6; const unsigned char *p = db + 8;  /* fixed: the address book file's layout (bytes per field), not a choice */
    if (!(p = take(p, &c4, 0, 0)) || !(p = take(p, &c6, 1, 0)) || !(p = take(p, &a4, 0, 1)) || !(p = take(p, &a6, 1, 1)) || p + 4 > dbend)  /* fixed: the address book holds 4 tables (countries and companies, for IPv4 and IPv6) */
        { fprintf(stderr, "lantern-where: %s is broken\n", DB); return 1; }
    uint32_t nn; memcpy(&nn, p, 4); const unsigned char *offs = p + 4, *blob = offs + (size_t)nn * 4;  /* fixed: the address book file's layout (bytes per field), not a choice */
    if (blob > dbend) { fprintf(stderr, "lantern-where: %s is broken\n", DB); return 1; }
    for (int i = 1; i < argc; i++) {
        int v6 = strchr(argv[i], ':') != NULL; uint64_t k;
        if (!key(argv[i], v6, &k)) { printf("%s|?|?\n", argv[i]); continue; }
        uint32_t cc = find(v6 ? &c6 : &c4, k, v6, 0), an = find(v6 ? &a6 : &a4, k, v6, 1);
        const char *who = "unknown";
        if (an != NONE && an < nn) { uint32_t o; memcpy(&o, offs + an * 4, 4); if (blob + o < dbend) who = (const char *)blob + o; }  /* fixed: the address book file's layout (bytes per field), not a choice */
        char c[3] = "--"; if (cc != NONE) { c[0] = cc >> 8; c[1] = cc & 0xff; }  /* fixed: the address book file's layout (bytes per field), not a choice */
        printf("%s|%s|%s\n", argv[i], who, c);
    }
    return 0;
}
