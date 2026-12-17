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
