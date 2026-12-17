# Build Instructions

## Tested platform

- Ubuntu 24.04 LTS, x86_64
- build-essential 12.10ubuntu1
- libncurses-dev 6.4+20240113-1ubuntu2.2

## Dependencies

    sudo apt install build-essential libncurses-dev

## YTalk 3.3.0

From the repository root:

    mkdir -p build/ytalk
    (cd build/ytalk && ../../ytalk/configure)
    make -C build/ytalk

Resulting executable:

    build/ytalk/src/ytalk

## Historical YTalk build baseline

2026-12-17: Original YTalk compiled and linked successfully
without source modifications.

Compiler warnings include ignored write() return values
and potential format string truncation.

Runtime testing had not yet been performed at this baseline.
See TESTING.md for subsequent functional and Internet testing.

## Netkit-NTalk 0.17-18

Additional dependencies:

    sudo apt install cmake libwrap0-dev

Build from the repository root:

    cmake -S netkit-ntalk -B build/netkit-ntalk-debian
    cmake --build build/netkit-ntalk-debian

Resulting executables:

    build/netkit-ntalk-debian/talk/netkit-ntalk
    build/netkit-ntalk-debian/talkd/in.ntalkd

## Historical Netkit build baseline

2026-12-17: Built successfully using GCC 13.3.0 and
the Debian 0.17-18 patch series.

The pristine upstream build failed due to missing time.h.

Known compiler warnings in talkd/process.c:
- strcmp() reading a potentially non-null-terminated ut_line.
- strcpy() reading a potentially non-null-terminated ut_line.

These warnings were identified before NewTalk-specific changes.
Subsequent terminal validation improvements are documented in
CHANGELOG.md and TESTING.md.

### Building without TCP Wrappers

For distributions without libwrap development packages:

    cmake -S netkit-ntalk -B build/netkit-ntalk-nowrap \
        -DNEWTALK_USE_TCP_WRAPPERS=OFF

    cmake --build build/netkit-ntalk-nowrap

Access restrictions are managed through the system or network
firewall when TCP Wrappers support is disabled.

### Amazon Linux 2023

Verified build dependencies:

    sudo dnf install -y gcc gcc-c++ make cmake ncurses-devel

Build YTalk:

    mkdir -p build/ytalk
    cd build/ytalk
    ../../ytalk/configure --prefix=/usr/local
    make -j2
    cd ../..

Build talkd:

    cmake -S netkit-ntalk -B build/netkit-ntalk-nowrap \
        -DNEWTALK_USE_TCP_WRAPPERS=OFF

    cmake --build build/netkit-ntalk-nowrap --parallel 2

Both applications build successfully with GCC 11.5.0.

## Installation script

Ubuntu 24.04 build dependencies:

    sudo apt install build-essential cmake libncurses-dev libwrap0-dev

Install NewTalk for use behind NAT:

    ./scripts/install.sh --nat

For Amazon Linux 2023, install the appropriate development
packages and run:

    ./scripts/install.sh --nat --without-tcp-wrappers

For installation without a configured NAT port range:

    ./scripts/install.sh

The script builds as a normal user and uses sudo only for
installation. It preserves existing global port configuration
and backs up previously installed local binaries.

### What the installer does

- Builds YTalk and Netkit-NTalk as an unprivileged user.
- Stores build artifacts under build/install/.
- Installs YTalk as /usr/local/bin/ytalk.
- Installs talkd as /usr/local/libexec/newtalk/in.ntalkd.
- Installs binaries with root ownership and mode 0755.
- Makes numbered backups of existing destination binaries.
- With --nat, adds TCP ports 62000-62007 to the global
  YTalk configuration if no port range is already configured.
- Checks the installed YTalk version.

### What the installer does not do

- Install prerequisite packages.
- Create service accounts.
- Install or configure xinetd or systemd services.
- Start, stop, or restart network services.
- Configure the daemon's public address or NAT translation.
- Modify host firewalls or router port forwarding.
- Modify individual users' configuration files.
- Change terminal message permissions.
- Replace distribution-managed binaries.
- Install manual pages or the traditional Netkit talk client.
- Run the regression test suite.

Running without --nat leaves existing TCP listener
configuration untouched.

**Successful installation does not mean NewTalk is ready
to accept connections.** Service activation and network
configuration must be completed separately using the
[Deployment Guide](docs/DEPLOYMENT.md).
