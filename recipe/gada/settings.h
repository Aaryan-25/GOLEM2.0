#include <sys/stat.h>
/* ---------- Settings (one place for every number; the starting values are in settings.txt) ---------- */
static char *gset_text; static time_t gset_when;
static const char *gset(const char *key, const char *start) {
    struct stat st; if (!stat("/etc/golem/settings.conf", &st) && st.st_mtime != gset_when) {
        gset_when = st.st_mtime; free(gset_text); gset_text = NULL;
        FILE *f = fopen("/etc/golem/settings.conf", "r"); if (f) { gset_text = calloc(1, st.st_size + 2); gset_text[0] = '\n';
            if (fread(gset_text + 1, 1, st.st_size, f)) {} fclose(f); }
    }
    static char out[8][256]; static int k; k = (k + 1) % 8; char want[96]; snprintf(want, sizeof want, "\n%s=", key);  /* fixed: a list or buffer size (memory, not a choice) */
    char *p = gset_text ? strstr(gset_text, want) : NULL; if (!p) return start;
    p += strlen(want); int n = strcspn(p, "\n"); snprintf(out[k], sizeof out[k], "%.*s", n, p); return out[k];
}
static int gseti(const char *key, int start) { char s[16]; snprintf(s, sizeof s, "%d", start); return atoi(gset(key, s)); }

