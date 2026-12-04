/*
 * echo-feed: feeding an Echo from chats (WhatsApp exports, or chats written by hand), keeping only the
 * messages of the one person this Echo is, each with the message it answered.
 *   echo-feed people CHAT.txt              who is in the chat, most messages first
 *   echo-feed take CHAT.txt PERSON         that person's messages, one per line: TO<TAB>SAID<TAB>KIND
 *                                          (KIND: text, or voice when a voice note was turned into text)
 * Voice notes (.wav next to the chat) become text offline with whisper-cli, if a voice model is given
 * in ECHO_EARS. Messages like "<Media omitted>" and deleted ones are skipped.
 * 📝 based on old Golem: echo/feed.py (the line formats, what's skipped, "to" = the message answered).
 */
#define _GNU_SOURCE
#include <ctype.h>
#include <regex.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

static const char *SKIP[] = {"<media omitted>", "this message was deleted", "you deleted this message",
    "end-to-end encrypted", "null", "<this message was edited>", "missed voice call", "missed video call", 0};
typedef struct { char *who, *text; } Msg;
static Msg *msgs; static int n, cap;

static void add(const char *who, const char *text) {
    if (n == cap) { cap = cap ? cap * 2 : 1024; msgs = realloc(msgs, cap * sizeof *msgs); }  /* fixed: a buffer or list size (memory, not a choice) */
    while (*who == '~' || *who == ' ' || (unsigned char)*who == 0xe2) who++;      /* (WhatsApp's marks) */
    msgs[n].who = strdup(who); msgs[n].text = strdup(text); n++;
}
static void parse(const char *path) {
    FILE *f = fopen(path, "r"); if (!f) { perror(path); exit(1); }
    regex_t st, pl;
    regcomp(&st, "^\\[?([0-9]{1,2}[/.-][0-9]{1,2}[/.-][0-9]{2,4}),? ([0-9]{1,2}[:.][0-9]{2}([:.][0-9]{2})?[  ]?([aApP]\\.?[mM]\\.?)?)\\]?( -)? ([^:]{1,40}): (.*)$", REG_EXTENDED);
    regcomp(&pl, "^([^]:[]{1,40}): (.+)$", REG_EXTENDED);
    char *line = NULL; size_t lc = 0; ssize_t k; int stamped = 0, seen = 0;
    long start = ftell(f);
    while (seen < 200 && (k = getline(&line, &lc, f)) > 0) { seen++; line[strcspn(line, "\r\n")] = 0; if (!regexec(&st, line, 0, 0, 0)) stamped++; }  /* fixed: a list or buffer size (memory, not a choice) */
    fseek(f, start, SEEK_SET); stamped = stamped > 2;
    while ((k = getline(&line, &lc, f)) > 0) {
        line[strcspn(line, "\r\n")] = 0;
        char *l = line; if ((unsigned char)l[0] == 0xe2 && (unsigned char)l[1] == 0x80 && (unsigned char)l[2] == 0x8e) l += 3;  /* fixed: the 3 bytes of the invisible left-to-right mark WhatsApp puts in its chats */
        regmatch_t m[8];
        if (stamped ? !regexec(&st, l, 8, m, 0) : !regexec(&pl, l, 3, m, 0)) {  /* fixed: a fixed count of fields or arguments (the format's, not a choice) */
            int wi = stamped ? 6 : 1, ti = stamped ? 7 : 2;  /* fixed: which parts of a chat line hold the person and the text (the chat format's own layout) */
            char who[64], *text = strndup(l + m[ti].rm_so, m[ti].rm_eo - m[ti].rm_so);
            snprintf(who, sizeof who, "%.*s", (int)(m[wi].rm_eo - m[wi].rm_so), l + m[wi].rm_so);
            add(who, text); free(text);
        } else if (n && *l) {                                  /* a message going on over several lines */
            size_t a = strlen(msgs[n-1].text); msgs[n-1].text = realloc(msgs[n-1].text, a + strlen(l) + 2);
            msgs[n-1].text[a] = ' '; strcpy(msgs[n-1].text + a + 1, l);
        }
    }
    free(line); fclose(f);
}
static int skipped(const char *t) { for (int i = 0; SKIP[i]; i++) if (strcasestr(t, SKIP[i])) return 1; return !*t; }
static void clean(char *s) { for (; *s; s++) if (*s == '\t' || *s == '\n') *s = ' '; }

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "use: echo-feed people CHAT | take CHAT PERSON\n"); return 1; }  /* fixed: a fixed count of fields or arguments (the format's, not a choice) */
    parse(argv[2]);
    if (!strcmp(argv[1], "people")) {
        for (int i = 0; i < n; i++) {
            if (!msgs[i].who) continue;
            int c = 1;
            for (int j = i + 1; j < n; j++) if (msgs[j].who && !strcmp(msgs[j].who, msgs[i].who)) { c++; free(msgs[j].who); msgs[j].who = 0; }
            printf("%d\t%s\n", c, msgs[i].who);
        }
        return 0;
    }
    if (strcmp(argv[1], "take") || argc < 4) return 1;  /* fixed: a fixed count of fields or arguments (the format's, not a choice) */
    const char *ears = getenv("ECHO_EARS"); char before[256] = "";
    char dir[4096]; snprintf(dir, sizeof dir, "%s", argv[2]); char *sl = strrchr(dir, '/'); if (sl) *sl = 0; else strcpy(dir, ".");
    for (int i = 0; i < n; i++) {
        char *t = msgs[i].text;
        if (strcmp(msgs[i].who, argv[3])) { if (!skipped(t)) { snprintf(before, sizeof before, "%.200s", t); clean(before); } continue; }
        const char *kind = "text"; char heard[2048] = "";
        char *v = strcasestr(t, ".wav");
        if (v) {                                               /* a voice note: to text, offline */
            char *b = v; while (b > t && !isspace((unsigned char)b[-1]) && b[-1] != '<' && b[-1] != ':') b--;
            if (!ears) continue;
            char cmd[8192]; snprintf(cmd, sizeof cmd, "whisper-cli -m '%s' -f '%s/%.*s' -l auto -nt -np 2>/dev/null", ears, dir, (int)(v + 4 - b), b);  /* fixed: the length of the file's ending it cuts off (".opus") */
            FILE *p = popen(cmd, "r"); size_t got = p ? fread(heard, 1, sizeof heard - 1, p) : 0; if (p) pclose(p);
            heard[got] = 0; if (!got) continue; t = heard; kind = "voice";
        } else if (skipped(t)) continue;
        char said[700]; snprintf(said, sizeof said, "%.600s", t); clean(said);
        printf("%s\t%s\t%s\n", before, said, kind); before[0] = 0;
    }
    return 0;
}
