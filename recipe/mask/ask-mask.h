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
 * Not checked (said plainly): a script piped in ("cat file | sh") or typed in.
 */
#include <errno.h>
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

/* kind: 'x' a script to run, 's' a file read with "." or "source". 1 = the Mask says no; 0 = go on. */
static int golem_mask_says_no(int fd, char kind)
{
    if (fd < 0) return 0;
    if (kind == 'x') {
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
