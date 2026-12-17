# Deployment Guide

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

## Deployment checklist

Installation and deployment are separate operations.

Complete the following steps in order:

- [ ] Install the build prerequisites.
- [ ] Run the NewTalk installation script.
- [ ] Choose xinetd or systemd socket activation.
- [ ] Configure the NTALK daemon.
- [ ] Configure NAT arguments if required.
- [ ] Start the socket or service.
- [ ] Verify that UDP port 518 is listening.
- [ ] Verify active login sessions and terminal message permissions.
- [ ] Test a local conversation.
- [ ] Configure host and network firewall access if required.
- [ ] Configure router port forwarding if required.
- [ ] Test remote conversations in both directions.

For initial testing, bind the daemon to localhost.
Only permit external access after local testing succeeds.

The examples below assume the default TCP listener range
of 62000-62007. If the installer preserved a different
existing range, adjust the daemon and firewall configuration
to match.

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

On Ubuntu, install xinetd if it is not already installed:

    sudo apt install xinetd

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

After saving the xinetd configuration:

    sudo systemctl enable --now xinetd
    sudo systemctl reload xinetd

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

If the dedicated service account does not exist, create it:

    sudo useradd --system --user-group --no-create-home \
        --home-dir /nonexistent --shell /sbin/nologin newtalk

After saving both systemd unit files:

    sudo systemctl daemon-reload
    sudo systemctl enable --now newtalk-ntalk.socket

Do not run the daemon as root.
Use either xinetd or systemd socket activation, not both.

For initial local testing, use 127.0.0.1 instead of 0.0.0.0
in the listener configuration.

### Verify service operation

    sudo ss -lunp '( sport = :518 )'

Confirm that the intended service is listening on UDP port 518.

### Operation without NAT

For installations not requiring NAT translation, omit both
the -N and -P daemon arguments. Install without --nat if a
fixed TCP listener range is not required.

### Dynamic DNS

The configured public hostname is resolved when talkd starts.
A running daemon must be restarted to immediately pick up a
changed public address.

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

### Local conversation test

Before testing across the Internet, verify that NewTalk
works between two login sessions on the same machine.

In each terminal, run:

    tty
    who
    mesg y

Both terminals should correspond to active login sessions.

For example, if the local username is localuser and the
receiving terminal is /dev/pts/2:

Terminal 1:

    ytalk -h 127.0.0.1 'localuser@127.0.0.1#pts/2'

Terminal 2:

    ytalk -h 127.0.0.1 localuser@127.0.0.1

Substitute the actual username and receiving terminal.

Verify that notifications arrive, both users can exchange
text, and conversations terminate cleanly.

No router port forwarding is needed for this local test.

### Normal usage

To accept incoming terminal notifications, verify the login
session and enable messages on the intended terminal:

    who
    mesg y

To initiate or answer a conversation:

    ytalk username@hostname

The client requires no additional NAT-related command-line options.

### Security considerations

NewTalk preserves the original unauthenticated, unencrypted
NTALK protocol. Security hardening and resource limits do not
provide cryptographic authentication or confidentiality.

### Troubleshooting desktop terminal notifications

Modern terminal emulators, including GNOME Terminal, may
not register terminal sessions in the UNIX utmp database.

A user may therefore receive "not logged in" or "refusing
messages" errors even when terminal messages are enabled.

Check the current terminal:

    tty
    who
    mesg

If the terminal is missing from the who output, enabling
messages alone will not resolve the problem.

On Ubuntu, an alternative is xterm:

    sudo apt install xterm
    xterm +ut &

Inside the new xterm window:

    mesg y
    who

The terminal should now appear in the login database
and be eligible to receive talk notifications.

SSH login sessions also register in utmp.

By default, talkd selects one eligible terminal rather
than broadcasting notifications to every terminal.
