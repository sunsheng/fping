## Github Status
[![Github Build Status](https://github.com/schweikert/fping/actions/workflows/test.yml/badge.svg)](https://github.com/schweikert/fping/actions/workflows/test.yml)
[![Github Build and Push Docker Image Status](https://github.com/schweikert/fping/actions/workflows/docker-deployment.yml/badge.svg)](https://github.com/schweikert/fping/actions/workflows/docker-deployment.yml)
[![Github CodeQL Status](https://github.com/schweikert/fping/actions/workflows/codeql-analysis.yml/badge.svg)](https://github.com/schweikert/fping/actions/workflows/codeql-analysis.yml)

## External Services
[![Coverage Status](https://coveralls.io/repos/github/schweikert/fping/badge.svg?branch=develop)](https://coveralls.io/github/schweikert/fping?branch=develop)
[![Coverity Scan Build Status](https://scan.coverity.com/projects/11559/badge.svg?flat=1)](https://scan.coverity.com/projects/schweikert-fping)

# fping

fping is a program to send ICMP echo probes to network hosts, similar to ping,
but much better performing when pinging multiple hosts. fping has a long long
story: Roland Schemers did publish a first version of it in 1992 and it has
established itself since then as a standard tool.

_Current maintainer_:  
  David Schweikert \<david@schweikert.ch\>

_Website_:  
  https://fping.org/

_Mailing-list_:  
  https://groups.google.com/group/fping-users

## Installation

If you want to install fping from source, proceed as follows:

0. Run `./autogen.sh`
   (only if you got the source from Github).
1. Run `./configure` with the correct arguments.
   (see: `./configure --help`)
2. Run `make; make install`.
3. Make fping either setuid, or, if under Linux:
   `sudo setcap cap_net_raw,cap_net_admin+ep fping`

If you can't run fping as root or can't use the cap_net_raw capability, you can
also run fping in unprivileged mode. This works on MacOS and also on Linux,
provided that your GID is included in the range defined in
`/proc/sys/net/ipv4/ping_group_range`. This is particularly useful for running
fping in rootless / unprivileged containers. The --fwmark option needs root or
cap_net_admin.

## Cross-compiling static binaries

### Linux ARM32 (musl, fully static)

Using a musl cross-toolchain (e.g. the prebuilt `arm-linux-musleabihf-cross`
from <https://musl.cc/>) produces a single statically-linked binary with no
glibc/musl runtime dependency, ideal for embedded ARM devices:

```sh
./autogen.sh    # only needed when building from a Git checkout
export PATH=/path/to/arm-linux-musleabihf-cross/bin:$PATH
./configure --host=arm-linux-musleabihf \
    CC=arm-linux-musleabihf-gcc \
    CFLAGS="-static -O2" LDFLAGS="-static"
make
# src/fping is now a static ARM ELF:
#   ELF 32-bit LSB executable, ARM, ... statically linked
```

### Windows x86_64 (mingw-w64, static, IPv4-only)

A minimal Windows port is provided via a dedicated `Makefile.win` and the
`src/win_*.{c,h}` / `win/config.h` compatibility layer. It builds a
self-contained `win/fping.exe` that depends only on system DLLs
(`KERNEL32.dll`, `msvcrt.dll`, `WS2_32.dll`):

```sh
make -f Makefile.win
# 32-bit build instead:
make -f Makefile.win CC=i686-w64-mingw32-gcc
```

Notes and current limitations of the Windows build:

* **IPv4 only** — IPv6 is not supported.
* Must be run from an **Administrator** prompt (raw ICMP sockets require
  elevation; Windows has no `cap_net_raw` / setuid equivalent).
* `--oiface` (outgoing interface / source-address selection), kernel receive
  timestamps and received TTL/TOS reporting are not available.

## Usage

Have a look at the [fping(8)](doc/fping.pod) manual page for usage help.
(`fping -h` will also give a minimal help output.)

## Docker usage

You can use the current Docker image from the develop branch directly from GitHub.

Github Docker: `ghcr.io/schweikert/fping:latest`

The following example uses podman, but you can replace `podman` with `docker` if you prefer.

**Load or update Docker image**

```
podman pull ghcr.io/schweikert/fping:latest
```

**Run fping**

```
podman run --rm fping:latest 127.0.0.1
```

## Credits

* Original author:  Roland Schemers (schemers@stanford.edu)
* Previous maintainer:  RL "Bob" Morgan (morgan@stanford.edu)
* Initial IPv6 Support: Jeroen Massar (jeroen@unfix.org / jeroen@ipng.nl)
* Other contributors: see [CHANGELOG.md](CHANGELOG.md)
