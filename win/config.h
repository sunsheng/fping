/*
 * config.h - hand-written configuration for the Windows (mingw-w64) build.
 *
 * Stage-1 minimal IPv4 port. Used instead of the autotools-generated
 * config.h; selected via "-Iwin" ahead of the source tree in Makefile.win.
 *
 * Deliberately does NOT define:
 *   IPV6                - IPv6 support is out of scope for stage 1
 *   HAVE_MSG_DONTWAIT   - force the portable select()+recvfrom() receive path
 *   HAVE_SO_TIMESTAMPNS - no kernel receive timestamps on Windows
 *   HAVE_IP_RECVTOS     - no TOS ancillary data
 *   USE_SIGACTION       - no sigaction() on Windows
 *   HAVE_UNISTD_H       - avoid pulling in mingw <unistd.h> (we stub uids)
 *   HAVE_SYS_FILE_H     - not needed
 */

#ifndef _FPING_WIN_CONFIG_H
#define _FPING_WIN_CONFIG_H

#define VERSION "5.5-win-stage1"

#define HAVE_STDLIB_H 1

#endif /* _FPING_WIN_CONFIG_H */
