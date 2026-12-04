/* speed.h: GOLEM2.0's stopwatch, shared by the panel (Start panel, FATE) and GADA (SPEED, 3 Dec).
 * Writes one line per measurement into /run/golem/speed.log: "WHEN WHAT MS"
 *   WHEN  milliseconds since the computer started (the same clock as /proc/uptime)
 *   WHAT  open-start, open-fate, open-gada (from the program starting to its first picture on screen),
 *         page (a key that changes the page -> the first picture after it), key (any key -> its picture)
 *   MS    how long it took, in milliseconds
 * The goal board's timing tests (tests/speed.py) read this file. Nothing leaves the laptop. */
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static double sp_now(void) {                       /* ms since the computer started */
    struct timespec t; clock_gettime(CLOCK_BOOTTIME, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6;
}
static double sp_born(void) {                      /* when this program started, ms since the computer started */
    FILE *f = fopen("/proc/self/stat", "r"); char b[1024]; size_t n = f ? fread(b, 1, sizeof b - 1, f) : 0;
    if (f) fclose(f);
    b[n] = 0; char *p = strrchr(b, ')'); if (!p) return sp_now();
    p += 2;                                        /* field 3 (the state); field 22 is when it started */
    for (int field = 3; *p && field < 22; p++) if (*p == ' ') field++;  /* fixed: the kernel's own layout of /proc/self/stat (its 22nd field is the start time) */
    unsigned long long ticks = 0; sscanf(p, "%llu", &ticks);
    return ticks * 1000.0 / sysconf(_SC_CLK_TCK);  /* fixed: thousandths and millionths of a second (a unit, not a choice) */
}
static void sp_log(const char *what, double ms) {
    FILE *f = fopen("/run/golem/speed.log", "a");
    if (f) { fprintf(f, "%.0f %s %.1f\n", sp_now(), what, ms); fclose(f); }
}
