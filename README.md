# NewTalk

**Classic UNIX talk for modern networks.**

NewTalk modernizes YTalk 3.3.0 and Netkit-NTalk 0.17 for
Linux systems operating behind conventional IPv4 NAT.

It preserves the original UNIX talk experience:

    ytalk username@hostname

No central messaging servers, cloud relays, VPNs, or
protocol-specific firewall helpers are required.

## Features

- NAT-aware NTALK invitation handling
- Configurable TCP listener port ranges
- DNS-based public address configuration
- Compatibility with traditional UNIX talk protocols
- YTalk multi-user conversation support
- Announcement rate limiting
- Bounded invitation tables
- Improved packet and terminal validation
- Optional TCP Wrappers support
- xinetd and systemd socket activation support

## Tested platforms

- Ubuntu 24.04 LTS (GCC 13.3.0)
- Amazon Linux 2023 (GCC 11.5.0)

Bidirectional Internet conversations between two independently
NATed Linux systems were successfully verified on December 17, 2026.

## Installation

On Ubuntu:

    sudo apt install build-essential cmake libncurses-dev libwrap0-dev
    ./scripts/install.sh --nat

On Amazon Linux 2023:

    sudo dnf install gcc gcc-c++ make cmake ncurses-devel
    ./scripts/install.sh --nat --without-tcp-wrappers

## Installation is not deployment

**The installation script does not activate any network services.**

It builds and installs the YTalk client and NTALK daemon.
The optional --nat argument configures a TCP listener range
but does not configure the daemon itself or modify firewalls.

Before NewTalk can be used, an administrator must:

1. Configure talkd using xinetd or systemd socket activation.
2. Configure the public address and TCP port range when using NAT.
3. Start the configured service.
4. Enable terminal messages on participating login sessions.
5. Verify local conversations.
6. Configure firewall access and router port forwarding if required.
7. Test conversations with a remote host.

See the [Deployment Guide](docs/DEPLOYMENT.md) for complete
configuration examples and verification commands.

For details of what the installer changes, see
[Build Instructions](BUILD.md).

## Scope and limitations

NewTalk targets conventional IPv4 NAT with configurable
port forwarding. It is not a general-purpose NAT traversal
or relay service.

The traditional NTALK protocol remains unauthenticated
and unencrypted. NewTalk is experimental software, and
security hardening does not eliminate all possible risks.

## Documentation

- [Build instructions](BUILD.md)
- [Deployment guide](docs/DEPLOYMENT.md)
- [Testing and verification](TESTING.md)
- [Change history](CHANGELOG.md)
- [Upstream sources](docs/UPSTREAM.md)
- [NAT architecture](docs/NAT.md)
- [Licensing](LICENSE.md)

## Acknowledgments

NewTalk builds upon the work of the original BSD talk,
Netkit-NTalk, YTalk, and Debian developers and maintainers.

Original copyright and license notices are retained
in the respective source trees.

## Project Maintainer

**Garrett S. Meiers** — Creator and maintainer of NewTalk.

See [Authors and Contributors](AUTHORS.md).
