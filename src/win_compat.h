/*
 * win_compat.h - Windows / Winsock compatibility shim for fping
 *
 * Stage 1 minimal port: IPv4 only, raw ICMP socket + select() loop.
 *
 * This header provides POSIX-ish definitions (BSD struct ip / struct icmp,
 * struct iovec / msghdr / cmsghdr + CMSG_* macros, recvmsg() wrapper, and a
 * handful of uid/random/signal stubs) so that the shared fping.c can compile
 * for mingw-w64 with as few #ifdef _WIN32 branches as possible.
 *
 * It is only ever included on _WIN32 builds.
 */

#ifndef _FPING_WIN_COMPAT_H
#define _FPING_WIN_COMPAT_H

/* winsock2.h must come before windows.h, and ws2tcpip/iphlpapi after it */
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <process.h> /* _getpid */
#include <stdint.h>
#include <stdlib.h>
#include <errno.h>

/* ------------------------------------------------------------------ *
 * Basic POSIX types / functions that mingw does not provide          *
 * ------------------------------------------------------------------ */

typedef int uid_t;

/* Windows has no setuid/getuid privilege model. fping's privilege-dropping
 * code is a no-op here: everything "runs as the same user". The program must
 * simply be launched from an elevated (Administrator) prompt to open the raw
 * ICMP socket. */
static __inline uid_t geteuid(void) { return 0; }
static __inline uid_t getuid(void) { return 0; }
static __inline int seteuid(uid_t uid) { (void)uid; return 0; }
static __inline int setuid(uid_t uid) { (void)uid; return 0; }

/* random()/srandom() -> rand()/srand() */
#define random() rand()
#define srandom(seed) srand(seed)

/* getpid() -> _getpid() */
#define getpid() _getpid()

/* line-buffered stdout is not meaningfully supported; use unbuffered */
#define setlinebuf(stream) setvbuf((stream), NULL, _IONBF, 0)

/* Windows select() leaves these set-but-unused; keep the Unix code happy. */
#ifndef SIGQUIT
#define SIGQUIT 3
#endif

/* fping's receive path uses MSG_TRUNC/MSG_DONTWAIT as optimizations that we do
 * not support here. Force the plain select()+recvfrom() path by hiding them so
 * fping.c falls back to its portable definitions (MSG_TRUNC -> 0). */
#ifdef MSG_TRUNC
#undef MSG_TRUNC
#endif
#ifdef MSG_DONTWAIT
#undef MSG_DONTWAIT
#endif

/* NOTE: the BSD-style "struct ip" / "struct icmp" definitions and their
 * icmp_id/icmp_seq/... field macros deliberately live in win_icmp.h, NOT
 * here. Those field macros would otherwise clobber the identically-named
 * parameter names in fping.h's function prototypes (which include this
 * header). On POSIX, <netinet/ip_icmp.h> is likewise included only after
 * those prototypes; win_icmp.h reproduces that ordering. */

/* ------------------------------------------------------------------ *
 * struct iovec / msghdr / cmsghdr + CMSG_* macros                    *
 *                                                                    *
 * Stage 1 does not deliver any ancillary (control) data, so the      *
 * recvmsg() shim always reports msg_controllen == 0 and the CMSG     *
 * iteration in fping.c degenerates to a no-op.                       *
 * ------------------------------------------------------------------ */

struct iovec {
    void *iov_base;
    size_t iov_len;
};

struct msghdr {
    void *msg_name;
    socklen_t msg_namelen;
    struct iovec *msg_iov;
    int msg_iovlen;
    void *msg_control;
    size_t msg_controllen;
    int msg_flags;
};

struct cmsghdr {
    size_t cmsg_len;
    int cmsg_level;
    int cmsg_type;
};

/* wincrypt.h (pulled in via windows.h) defines CMSG_DATA as the integer 1.
 * Drop it; we need the POSIX ancillary-data accessor. */
#ifdef CMSG_DATA
#undef CMSG_DATA
#endif

#define CMSG_ALIGN(n) (((n) + sizeof(size_t) - 1) & ~(sizeof(size_t) - 1))
#define CMSG_DATA(cmsg) ((unsigned char *)((struct cmsghdr *)(cmsg) + 1))
#define CMSG_FIRSTHDR(mhdr)                                         \
    ((size_t)(mhdr)->msg_controllen >= sizeof(struct cmsghdr)       \
            ? (struct cmsghdr *)(mhdr)->msg_control                 \
            : (struct cmsghdr *)0)
#define CMSG_NXTHDR(mhdr, cmsg) ((void)(mhdr), (void)(cmsg), (struct cmsghdr *)0)
#define CMSG_SPACE(len) (CMSG_ALIGN(sizeof(struct cmsghdr)) + CMSG_ALIGN(len))
#define CMSG_LEN(len) (CMSG_ALIGN(sizeof(struct cmsghdr)) + (len))

/* recvmsg() shim built on recvfrom(): single iovec, no control data. */
static __inline int recvmsg(int s, struct msghdr *msg, int flags)
{
    int fromlen = (int)msg->msg_namelen;
    int n;

    n = recvfrom((SOCKET)s,
        (char *)msg->msg_iov[0].iov_base,
        (int)msg->msg_iov[0].iov_len,
        flags,
        (struct sockaddr *)msg->msg_name,
        &fromlen);

    msg->msg_namelen = (socklen_t)fromlen;
    msg->msg_controllen = 0;
    msg->msg_flags = 0;

    if (n == SOCKET_ERROR)
        return -1;
    return n;
}

#endif /* _FPING_WIN_COMPAT_H */
