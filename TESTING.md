# NewTalk Testing

## Test 001 - Local conversation baseline

Date: 2026-12-17
Platform: Ubuntu 24.04 LTS, x86_64
Client: Unmodified YTalk 3.3.0
Daemon: System-installed talkd via xinetd

Result: PASS

Verified:
- UDP daemon discovery
- Invitation delivery
- TCP conversation establishment
- Bidirectional interactive text

Deployment requirements discovered:
- NTALK service enabled on UDP 518.
- Xinetd requires flags = IPv4.
- Daemon runs as nobody with group tty.
- Receiving terminal must be registered in UTMP.
- Terminal must permit messages (mesg y).

Initial failures:
- IPv6 dual-stack socket: bogus address length.
- Insufficient terminal permissions: refusing messages.

Both resolved through xinetd configuration changes.
No source code modifications were required.

## Test 002 - Compiled daemon interoperability

Date: 2026-12-17
Client: YTalk 3.3.0, both endpoints
Daemon: Debian-patched Netkit-NTalk 0.17-18

Daemon executable:
    /usr/local/libexec/newtalk/in.ntalkd

Xinetd configuration:
    flags       = IPv4
    bind        = 127.0.0.1
    socket_type = dgram
    protocol    = udp
    wait        = yes
    user        = nobody
    group       = tty

Initiating client:
    ytalk -h 127.0.0.1 'gsmeiers@127.0.0.1#pts/13'

Responding client:
    ytalk -h 127.0.0.1 gsmeiers@127.0.0.1

Result: PASS

Packet capture confirmed:
- TALK probes: UDP 517, 76-byte requests.
- NTALK negotiation: UDP 518, 84-byte requests.
- NTALK responses: 24 bytes.
- Successful interactive conversation.

Both clients must use consistent addressing when the
development daemon is bound exclusively to loopback.

No NewTalk-specific source modifications were required.

## Test 003 - Configurable TCP listener range

Date: 2026-12-17
Configuration: tcp-port-range 62000 62007

Results:
- Auto-invitation listener allocated TCP 62000.
- Conversation listener allocated TCP 62001.
- Second YTalk instance skipped occupied ports and used TCP 62002.
- Bidirectional conversation established successfully.
- Seven invalid configuration cases rejected with exit status 1.
- Exhausted port range returned EADDRINUSE without fallback.
- Explicit 0 0 configuration restored ephemeral port allocation.
- Configured and default-mode clients communicated successfully.

Result: PASS
