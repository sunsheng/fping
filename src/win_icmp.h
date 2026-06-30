/*
 * win_icmp.h - BSD-style IPv4 / ICMP packet structures for the Windows port.
 *
 * Windows ships no <netinet/ip.h> or <netinet/ip_icmp.h>, so we reproduce the
 * BSD "struct ip" and "struct icmp" layouts (and the ICMP_* constants) that
 * fping's shared code relies on.
 *
 * IMPORTANT: this header MUST be included only after fping.h's function
 * prototypes have been parsed (mirroring the POSIX build, where
 * <netinet/ip_icmp.h> comes after fping.h). The icmp_id / icmp_seq field
 * macros below would otherwise expand identically-named function-parameter
 * names. It is included from socket4_win.c and from the _WIN32 include block
 * in fping.c, never from fping.h or win_compat.h.
 *
 * x86/x64 Windows is always little-endian.
 */

#ifndef _FPING_WIN_ICMP_H
#define _FPING_WIN_ICMP_H

#include <stdint.h>
#include <winsock2.h> /* struct in_addr */

typedef uint32_t n_time;
typedef uint16_t n_short;

struct ip {
    unsigned int ip_hl : 4; /* header length */
    unsigned int ip_v : 4;  /* version */
    uint8_t ip_tos;         /* type of service */
    uint16_t ip_len;        /* total length */
    uint16_t ip_id;         /* identification */
    uint16_t ip_off;        /* fragment offset field */
    uint8_t ip_ttl;         /* time to live */
    uint8_t ip_p;           /* protocol */
    uint16_t ip_sum;        /* checksum */
    struct in_addr ip_src;  /* source address */
    struct in_addr ip_dst;  /* dest address */
};

#define ICMP_MINLEN 8

/* ICMP type/code constants used by fping */
#define ICMP_ECHOREPLY 0
#define ICMP_UNREACH 3
#define ICMP_SOURCEQUENCH 4
#define ICMP_REDIRECT 5
#define ICMP_ECHO 8
#define ICMP_TIMXCEED 11
#define ICMP_PARAMPROB 12
#define ICMP_TSTAMP 13
#define ICMP_TSTAMPREPLY 14

struct icmp {
    uint8_t icmp_type;
    uint8_t icmp_code;
    uint16_t icmp_cksum;
    union {
        struct ih_idseq {
            n_short icd_id;
            n_short icd_seq;
        } ih_idseq;
        uint32_t ih_void;
    } icmp_hun;
#define icmp_id icmp_hun.ih_idseq.icd_id
#define icmp_seq icmp_hun.ih_idseq.icd_seq
    union {
        struct id_ts {
            n_time its_otime;
            n_time its_rtime;
            n_time its_ttime;
        } id_ts;
        uint8_t id_data[1];
    } icmp_dun;
#define icmp_otime icmp_dun.id_ts.its_otime
#define icmp_rtime icmp_dun.id_ts.its_rtime
#define icmp_ttime icmp_dun.id_ts.its_ttime
#define icmp_data icmp_dun.id_data
};

#endif /* _FPING_WIN_ICMP_H */
