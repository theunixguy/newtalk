# Deployment Plan

Initial target: modern Linux systems.

Release objectives:

- Versioned source archive generated from Git.
- Reproducible build instructions.
- Simple installation under /usr/local.
- No replacement of distribution-managed binaries.
- Example inetd and xinetd configurations.
- Documented firewall requirements.
- Optional NAT configuration.
- SHA-256 checksums for release archives.
- Preservation of upstream licensing and attribution.

Initial external testers will receive the same documented
installation process intended for eventual public releases.

All examples will use site-independent configuration.

## Verified deployment configurations

NewTalk has been successfully deployed on Ubuntu 24.04 LTS
using xinetd and Amazon Linux 2023 using systemd socket activation.

### Installation paths

    /usr/local/bin/ytalk
    /usr/local/libexec/newtalk/in.ntalkd
    /usr/local/etc/ytalkrc

### System-wide YTalk configuration

File: /usr/local/etc/ytalkrc

    tcp-port-range 62000 62007

Users can override this setting in ~/.ytalkrc, but the resulting
listener ports must match the firewall forwarding configuration.

### xinetd service

Example file: /etc/xinetd.d/ntalk

    service ntalk
    {
        flags       = IPv4
        bind        = 0.0.0.0
        socket_type = dgram
        protocol    = udp
        wait        = yes
        user        = nobody
        group       = tty
        server      = /usr/local/libexec/newtalk/in.ntalkd
        server_args = -N talk.example.net -P 62000-62007
        disable     = no
    }

Replace talk.example.net with the local network's actual public
DNS hostname or public IPv4 address.

### systemd socket activation

File: /etc/systemd/system/newtalk-ntalk.socket

    [Unit]
    Description=NewTalk NTALK UDP Socket

    [Socket]
    ListenDatagram=0.0.0.0:518
    Accept=no

    [Install]
    WantedBy=sockets.target

File: /etc/systemd/system/newtalk-ntalk.service

    [Unit]
    Description=NewTalk NTALK Daemon

    [Service]
    Type=simple
    User=newtalk
    Group=newtalk
    SupplementaryGroups=tty
    ExecStart=/usr/local/libexec/newtalk/in.ntalkd -N talk.example.net -P 62000-62007
    StandardInput=socket
    StandardOutput=inherit
    StandardError=journal
    NoNewPrivileges=yes

Create the dedicated service account before enabling the socket.
Do not run the daemon as root.

For initial local testing, use 127.0.0.1 instead of 0.0.0.0
in the listener configuration.

### Firewall requirements

Forward incoming UDP port 518 and TCP ports 62000-62007
to the Linux host running NewTalk.

Use equivalent internal and external TCP port numbers.
UDP 517 is not required for NAT-aware NTALK conversations.

Configure source restrictions at the firewall as desired.
Restrict access to a trusted external test system initially.

### MikroTik RouterOS example

Assumes the WAN interface list is named WAN and the NewTalk
host has private address 192.168.1.20.

Replace these settings for the actual deployment.

    /ip firewall nat add chain=dstnat action=dst-nat in-interface-list=WAN dst-address-type=local protocol=udp dst-port=518 to-addresses=192.168.1.20 comment="NewTalk NTALK"

    /ip firewall nat add chain=dstnat action=dst-nat in-interface-list=WAN dst-address-type=local protocol=tcp dst-port=62000-62007 to-addresses=192.168.1.20 comment="NewTalk TCP"

Add source-address restrictions for initial testing and ensure
the existing forward filter permits the intended traffic.

No protocol-specific NAT helper is required.

### Normal usage

    ytalk username@hostname

The client requires no additional NAT-related command-line options.

### Security considerations

NewTalk preserves the original unauthenticated, unencrypted
NTALK protocol. Security hardening and resource limits do not
provide cryptographic authentication or confidentiality.
