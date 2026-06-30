/*
 * fping: socket4_win.c
 *
 * Windows (Winsock) implementation of the IPv4 raw-ICMP socket layer.
 * This is the Stage-1 minimal Windows port and replaces socket4.c when
 * building with mingw-w64. The outgoing-interface (--oiface) / source-address
 * ancillary-data send path is not supported here.
 *
 * See socket4.c for the original POSIX implementation and copyright.
 */

#include "config.h"
#include "fping.h"
#include "flags.h"
#include "win_icmp.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

char* ping_buffer_ipv4 = 0;
size_t ping_pkt_size_ipv4;

int open_ping_socket_ipv4(int *socktype)
{
    struct protoent* proto;
    SOCKET s;
    u_long nonblocking = 1;

    /* confirm that ICMP is available on this machine */
    if ((proto = getprotobyname("icmp")) == NULL)
        crash_and_burn("icmp: unknown protocol");

    /* create raw socket for ICMP calls (ping) - requires Administrator */
    *socktype = SOCK_RAW;
    s = socket(AF_INET, SOCK_RAW, proto->p_proto);
    if (s == INVALID_SOCKET) {
        return -1;
    }

    /* non-blocking IO */
    if (ioctlsocket(s, FIONBIO, &nonblocking) == SOCKET_ERROR) {
        fprintf(stderr, "fping: ioctlsocket(FIONBIO) failed: %d\n", WSAGetLastError());
    }

    return (int)s;
}

void socket_set_outgoing_iface_ipv4(int s, const char *iface_name)
{
    (void)s;
    (void)iface_name;
    fprintf(stderr, "fping: --oiface is not supported on Windows\n");
    exit(1);
}

void init_ping_buffer_ipv4(size_t ping_data_size)
{
    /* allocate ping buffer */
    ping_pkt_size_ipv4 = ping_data_size + ICMP_MINLEN;
    ping_buffer_ipv4 = (char*)calloc(1, ping_pkt_size_ipv4);
    if (!ping_buffer_ipv4)
        crash_and_burn("can't malloc ping packet");
}

void socket_set_src_addr_ipv4(int s, struct in_addr* src_addr, int *ident)
{
    struct sockaddr_in sa;
    socklen_t len = sizeof(sa);

    memset(&sa, 0, len);
    sa.sin_family = AF_INET;
    sa.sin_addr = *src_addr;
    if (bind((SOCKET)s, (struct sockaddr*)&sa, len) == SOCKET_ERROR)
        errno_crash_and_burn("cannot bind source address");

    if (ident) {
        memset(&sa, 0, len);
        if (getsockname((SOCKET)s, (struct sockaddr *)&sa, &len) == SOCKET_ERROR)
            errno_crash_and_burn("can't get ICMP socket identity");

        if (sa.sin_port)
            *ident = sa.sin_port;
    }
}

unsigned short calcsum(unsigned short* buffer, int length)
{
    unsigned long sum;

    /* initialize sum to zero and loop until length (in words) is 0 */
    for (sum = 0; length > 1; length -= 2) /* sizeof() returns number of bytes, we're interested in number of words */
        sum += *buffer++; /* add 1 word of buffer to sum and proceed to the next */

    /* we may have an extra byte */
    if (length == 1)
        sum += (char)*buffer;

    sum = (sum >> 16) + (sum & 0xFFFF); /* add high 16 to low 16 */
    sum += (sum >> 16); /* add carry */
    return ~sum;
}

int socket_sendto_ping_ipv4(int s, struct sockaddr* saddr, socklen_t saddr_len, uint16_t icmp_seq_nr, uint16_t icmp_id_nr, uint8_t icmp_proto)
{
    struct icmp* icp;
    struct timespec tsorig;
    long tsorig_ms;
    int n;

    icp = (struct icmp*)ping_buffer_ipv4;

    icp->icmp_type = icmp_proto;
    if (icmp_proto == ICMP_TSTAMP) {
        clock_gettime(CLOCK_REALTIME, &tsorig);
        tsorig_ms = (tsorig.tv_sec % (24 * 60 * 60)) * 1000 + tsorig.tv_nsec / 1000000;
        icp->icmp_otime = htonl(tsorig_ms);
        icp->icmp_rtime = 0;
        icp->icmp_ttime = 0;
    }
    icp->icmp_code = 0;
    icp->icmp_cksum = 0;
    icp->icmp_seq = htons(icmp_seq_nr);
    icp->icmp_id = icmp_id_nr;

    if (opt_random_data_on) {
        for (n = ((char*)&icp->icmp_data - (char*)icp); n < (int)ping_pkt_size_ipv4; ++n) {
            ping_buffer_ipv4[n] = random() & 0xFF;
        }
    }

    icp->icmp_cksum = calcsum((unsigned short*)icp, ping_pkt_size_ipv4);

    n = sendto((SOCKET)s, ping_buffer_ipv4, ping_pkt_size_ipv4, 0, saddr, saddr_len);

    return n;
}
