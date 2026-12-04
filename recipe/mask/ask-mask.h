/*
 * ask-mask.h: a script runner (bash, the toolbox's sh, awk) asks the Mask before running a script file
 * it was given by name ("sh file", "bash file", "awk -f file"), and before reading a file with "." or
 * "source" (the Council, 4 Dec): nothing slips past the map. Put into their source by the cook (build.sh).
 *
 * How: first newer Linux's own check (6.14 and later: execveat with AT_EXECVE_CHECK opens the file as if
 * to run it, so mask-law gets asked exactly like for a program start). A file not marked runnable (no x)
 * can't be checked that way, nor a file in my home or /tmp (nothing runs from there as a program): then it
 * asks mask-law itself, over /run/golem/mask-law.sock.
 * No Mask running (the kitchen, inside a cage, very early in the start): there's nobody to ask, so it runs,
 * the same as for programs.
 * A file read with "." or "source" is always asked about over the socket (it isn't a program start).
 * A script piped in ("cat file | sh", "curl ... | sh") or fed from a file ("sh < file") is asked about too
 * (the Auditor, done before the flash): the shell keeps what came in (in memory, at most 8 MB) and asks the
 * Mask about exactly that, before running a line of it. Only what's typed at a keyboard isn't asked about.
 */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/mman.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/syscall.h>
#include <sys/time.h>
#include <sys/un.h>
#include <unistd.h>
#ifndef AT_EMPTY_PATH
#define AT_EMPTY_PATH 0x1000
#endif
#ifndef ST_NOEXEC
#define ST_NOEXEC 8      /* fixed: Linux's own number for "this disk can't run programs" */
#endif
#ifndef AT_EXECVE_CHECK
#define AT_EXECVE_CHECK 0x10000
#endif

/* kind: 'x' a script to run, 's' a file read with "." or "source", 'p' a script piped in (asked over the
   socket only). 1 = the Mask says no; 0 = go on. */
static int golem_mask_says_no(int fd, char kind)
{
    if (fd < 0) return 0;
    if (kind == 'p') kind = 'x';
    else if (kind == 'x') {
        char *none[] = { 0 };
        if (syscall(SYS_execveat, fd, "", none, none, AT_EMPTY_PATH | AT_EXECVE_CHECK) == 0) return 0;
        int e = errno; struct stat st;
        struct statvfs v;                    /* (my home, /tmp: nothing runs from there as a program, so ask instead) */
        int not_runnable = e == EACCES && !fstat(fd, &st) && S_ISREG(st.st_mode)
                           && (!(st.st_mode & 0111) || (!fstatvfs(fd, &v) && (v.f_flag & ST_NOEXEC)));
        if (e != EINVAL && e != ENOSYS && !not_runnable) return 1; /* the Mask (or the kernel) said no */
    }
    /* Older Linux, or no x on the file: ask mask-law itself, handing it the open file. */
    int s = socket(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0); if (s < 0) return 0;
    struct sockaddr_un a = { .sun_family = AF_UNIX }; strcpy(a.sun_path, "/run/golem/mask-law.sock");
    if (connect(s, (struct sockaddr *)&a, sizeof a)) { close(s); return 0; }   /* no Mask running */
    struct timeval tv = { 5, 0 };                                  /* (never hang: a stuck Mask = no) */  /* fixed: a script runner waits at most 5 s for the Mask, then says no (never hang) */
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
    char c = kind, ans = 'n'; struct iovec io = { &c, 1 };
    union { char b[CMSG_SPACE(sizeof(int))]; struct cmsghdr h; } u; memset(&u, 0, sizeof u);
    struct msghdr m = { .msg_iov = &io, .msg_iovlen = 1, .msg_control = u.b, .msg_controllen = sizeof u.b };
    struct cmsghdr *h = CMSG_FIRSTHDR(&m);
    h->cmsg_level = SOL_SOCKET; h->cmsg_type = SCM_RIGHTS; h->cmsg_len = CMSG_LEN(sizeof(int));
    memcpy(CMSG_DATA(h), &fd, sizeof fd);
    if (sendmsg(s, &m, 0) != 1 || read(s, &ans, 1) != 1) ans = 'n';
    close(s);
    return ans != 'y';
}

/* A script piped in or fed from a file: before the shell reads a line, the Mask is asked about all of it.
   Runs once, as the shell starts (before main), and only in sh, ash or bash reading their script from
   standard input (no -c, no script file named) when that isn't a keyboard. */
#ifndef MFD_CLOEXEC
#define MFD_CLOEXEC 1U
#endif
__attribute__((weak, constructor)) void golem_mask_stdin(void)
{
    static int done; if (done) return; done = 1;
    char buf[8192], *a[64]; int n = 0;       /* fixed: a list or buffer size (memory, not a choice) */
    int f = open("/proc/self/cmdline", O_RDONLY | O_CLOEXEC); if (f < 0) return;
    ssize_t k = read(f, buf, sizeof buf - 1); close(f); if (k <= 0) return; buf[k] = 0;
    for (char *p = buf; p < buf + k && n < 64; p += strlen(p) + 1) a[n++] = p;  /* fixed: a list or buffer size (memory, not a choice) */
    int i = 0; const char *b = strrchr(a[0], '/'); b = b ? b + 1 : a[0]; if (*b == '-') b++;
    if (!strcmp(b, "busybox") && n > 1) { i = 1; b = a[1]; }
    if (strcmp(b, "sh") && strcmp(b, "ash") && strcmp(b, "bash")) return;
    int script = 0, sflag = 0;
    for (i++; i < n; i++) {
        const char *o = a[i];
        if (!strcmp(o, "--")) { script = i + 1 < n; break; }
        if (!strncmp(o, "--", 2)) { if (!strcmp(o, "--rcfile") || !strcmp(o, "--init-file")) i++; continue; }  /* fixed: the length of the word it compares or skips */
        if (o[0] == '-' || o[0] == '+') {
            if (!strcmp(o + 1, "o") || !strcmp(o + 1, "O")) { i++; continue; }
            if (o[0] == '-' && strchr(o + 1, 'c')) return;       /* sh -c '...': the words are typed or written in a program */
            if (strchr(o + 1, 's')) sflag = 1;
            continue;
        }
        script = 1; break;                                         /* sh FILE: asked about where it's opened */
    }
    if (script && !sflag) return;
    struct stat st; if (isatty(0) || fstat(0, &st)) return;
    if (S_ISREG(st.st_mode)) {
        if (!golem_mask_says_no(0, 'x')) return;
        fprintf(stderr, "the Mask stopped the script fed into %s: not on the map (it asks you its room)\n", b); _exit(126);  /* fixed: "can't run" (the shells' own number) */
    }
    if (!S_ISFIFO(st.st_mode) && !S_ISSOCK(st.st_mode)) return;
    int m = (int)syscall(SYS_memfd_create, "golem-piped-script", MFD_CLOEXEC); if (m < 0) return;
    size_t total = 0; char chunk[65536]; ssize_t r;  /* fixed: a list or buffer size (memory, not a choice) */
    while ((r = read(0, chunk, sizeof chunk)) > 0) {
        total += (size_t)r;
        if (total > 8u << 20 || write(m, chunk, (size_t)r) != r) {   /* fixed: at most 8 MB piped in (a script, not a film) */
            fprintf(stderr, "the Mask stopped what was piped into %s: more than 8 MB, too big to be a script\n", b); _exit(126); }  /* fixed: "can't run" (the shells' own number) */
    }
    fchmod(m, 0600);                                               /* (not runnable: the Mask is asked over its socket) */
    if (golem_mask_says_no(m, 'p')) {
        fprintf(stderr, "the Mask stopped the script piped into %s: not on the map. Save it to a file, read it, then: %s FILE\n", b, b);
        _exit(126);  /* fixed: "can't run" (the shells' own number) */
    }
    lseek(m, 0, SEEK_SET); dup2(m, 0); close(m);                   /* the shell reads exactly what the Mask allowed */
}

