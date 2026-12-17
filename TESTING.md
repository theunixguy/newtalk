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
    ytalk -h 127.0.0.1 'localuser@127.0.0.1#pts/13'

Responding client:
    ytalk -h 127.0.0.1 localuser@127.0.0.1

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

## Test 004 - Isolated NAT laboratory

Date: 2026-12-17
Platform: Ubuntu 24.04 LTS
Tools: iproute2 6.1.0, nftables 1.0.9, Python 3.12.3

Test topology:
- Server: 10.78.0.2
- NAT public address: 198.51.100.1
- External peer: 198.51.100.2
- Forwarded TCP ports: 62000-62007
- Forwarded UDP port: 518

Results:
- Private invitation registration: PASS
- Internal lookup returns 10.78.0.2:62001: PASS
- External lookup returns 198.51.100.1:62001: PASS
- Out-of-range port remains untranslated: PASS
- TCP data exchange through NAT: PASS
- NAT-disabled lookup preserves original address: PASS

Result: All six tests passed.

The test exercises actual Linux network namespaces, routing,
nftables DNAT and an unprivileged Netkit daemon.

This verifies protocol-level NAT behavior. An end-to-end
interactive YTalk conversation across NAT remains to be tested.

Reproduce with:

    sudo bash tests/nat-lab.sh

## Test 005 - Interactive YTalk conversation through NAT

Date: 2026-12-17
Topology: Isolated network namespace NAT laboratory

Initiating client:
- YTalk with TCP range 62000-62007
- Private IP: 10.78.0.2
- Public IP: 198.51.100.1

Responding client:
- YTalk with default ephemeral allocation
- IP: 198.51.100.2

Results:
- Remote invitation delivered successfully.
- Interactive YTalk connection established.
- Private endpoint: 10.78.0.2:62001
- Public endpoint: 198.51.100.1:62001
- External endpoint: 198.51.100.2:51182

Both established sockets were independently verified using ss.

Result: PASS

The test launcher was enhanced to reproduce inetd-style
daemon spawning following normal idle exits.

All six automated NAT regression tests continued to pass.

### Invitation expiration regression — 2026-12-17

- Expired invitations correctly return NOT_HERE.
- Multiple expired entries are safely removed.
- Newer invitations remain available.
- Daemon survives invitation expiration.
- All seven NAT laboratory tests passed.

### Bidirectional interactive NAT testing — 2026-12-17

- Private-to-external conversation: PASS
- External-to-private conversation: PASS
- Incoming terminal notification: PASS
- Interactive text exchange: PASS
- Clean conversation termination: PASS
- Near-instantaneous connection establishment: PASS

A startup delay was traced to sudo attempting to resolve
the system hostname inside the isolated namespaces.
Adding the dynamically determined hostname to the laboratory
hosts file resolved the delay without application changes.

### Packet validation — 2026-12-17

- Empty UDP datagram: PASS
- Incomplete UDP header: PASS
- Oversized UDP datagram: PASS
- Invitation table preserved after invalid input: PASS
- Daemon continued responding to valid requests: PASS
- All eight NAT laboratory regression tests passed.

### Terminal validation — 2026-12-17

- Explicit terminal with mesg n: PASS (permission denied)
- Explicit terminal with mesg y: PASS (notification delivered)
- Nonexistent explicit terminal: PASS (NOT_HERE)
- Original utmp string-handling compiler warnings resolved.

### Terminal notification hardening — 2026-12-17

- Compilation successful.
- Previous ignored-write compiler warning resolved.
- External incoming notification delivered successfully.
- Traditional announcement appearance preserved.
- Blocked terminal and partial-write conditions not yet tested.

### Announcement rate limiting — 2026-12-17

Default limits per 60-second fixed window:
- Per-source IP: 6
- Per-recipient: 12
- Global: 60

Unit test results:
- Per-source limit: PASS
- Per-recipient limit: PASS
- Global limit: PASS
- Window reset: PASS

All seven standard NAT laboratory tests passed.
Live notification rate-limit integration testing remains pending.

### Invitation table resource limits — 2026-12-17

- Maximum configured capacity: PASS
- Reject additional invitations when full: PASS
- Preserve existing invitations: PASS
- Release capacity on deletion: PASS
- Release capacity on expiration: PASS
- Entry accounting after complete cleanup: PASS
- All eight NAT laboratory tests passed.

Existing diagnostic logging write warnings remain in print.c.

### Sanitizer testing — 2026-12-17

Compiler: GCC 13.3.0, Ubuntu 24.04
Instrumentation:
- AddressSanitizer
- UndefinedBehaviorSanitizer
- Frame pointers retained

Results:
- All eight NAT laboratory tests: PASS
- All four announcement rate-limit unit tests: PASS
- All six invitation table unit tests: PASS
- Interactive external notification: PASS
- Interactive YTalk conversation: PASS
- Conversation termination: PASS

No runtime sanitizer diagnostics were observed.
Leak detection was enabled for the unit tests and disabled
during daemon integration testing.

YTalk itself was not sanitizer-instrumented in these tests.

### Optional TCP Wrappers support — 2026-12-17

- Default build with TCP Wrappers: PASS
- Build without TCP Wrappers: PASS
- All eight NAT laboratory tests without TCP Wrappers: PASS

### First successful Internet deployment — 2026-12-17

Source revision tested: `4cc8728` (equivalent to `89aeae5` following Git author identity normalization).

- Ubuntu 24.04 LTS workstation behind MikroTik RouterOS NAT.
- Amazon Linux 2023 cloud instance behind AWS public IPv4 NAT.
- xinetd on Ubuntu and systemd socket activation on Amazon Linux.
- SELinux remained enforcing on Amazon Linux.
- UDP 518 reachable in both directions.
- External-to-private and private-to-external invitations: PASS.
- Real-time bidirectional text exchange: PASS.
- Standard ytalk user@host syntax: PASS.
- Configured TCP listener range: PASS.
- MikroTik UDP and TCP destination NAT counters verified.
- No VPN, relay, or firewall ALG required.

Initial external tests used source-restricted firewall rules.

### Installation script — 2026-12-17

Ubuntu 24.04, GCC 13.3.0:

- Fresh out-of-tree YTalk build: PASS
- Fresh out-of-tree talkd build: PASS
- Installation of both binaries: PASS
- Existing global TCP port configuration preserved: PASS
- Installed client version check: PASS

Inherited YTalk compiler warnings remain.
Amazon Linux builds were verified manually, but the automated
installer has not yet been independently tested there.

### Clean Docker installation — 2026-12-17

Environment: Ubuntu 24.04 LTS disposable Docker containers,
using bridge networking without host directory mounts,
privileged mode, or published ports.

Installer tests:

- Fresh installation with NAT listener configuration: PASS
- Installation without NAT configuration: PASS
- Reinstallation with existing custom TCP range: PASS
- Existing configuration preserved byte-for-byte: PASS
- Numbered binary backups verified byte-for-byte: PASS
- Installation without TCP Wrappers: PASS
- No unintended talk service activation: PASS

Service tests:

- xinetd activation of installed NTALK daemon: PASS
- Daemon running as nobody:tty: PASS
- LEAVE_INVITE protocol request: PASS
- LOOK_UP protocol request: PASS

### Legacy daemon discovery regression — 2026-12-17

An interactive conversation between a Docker container and
the Linux host exposed an inherited YTalk discovery bug.

An incompatible response on UDP port 517 was incorrectly
recognized as evidence of legacy talk protocol support.
The automatic invitation transaction then retried indefinitely,
preventing acceptance of an established TCP connection.

Disabling auto-invitations temporarily resolved the stall.

After validating daemon discovery responses:

- Interactive conversation without disabling auto-invitations: PASS
- Valid NTALK discovery: PASS
- Incompatible daemon response rejected: PASS
- Legacy discovery response formats: PASS
- Aligned legacy lookup: PASS
- Unpadded legacy lookup: PASS
- Invalid response lengths rejected: PASS
- Invalid response answer rejected: PASS

Legacy response formats were tested using synthetic structures.
Interoperability with an original historical talk daemon remains
to be independently verified.

Unbounded UDP transaction retries remain a separate reliability
concern.

### Bounded UDP transactions — 2026-12-17

Replaced indefinite UDP transaction retries with three
attempts of five seconds each, using monotonic deadlines.

Loopback regression tests:

- Unexpected response ignored: PASS
- Subsequent valid response accepted: PASS
- Nonresponding daemon handled: PASS
- Exactly three transmission attempts: PASS
- Observed timeout: 15.014 seconds

Interactive Docker regression test:

- Incoming notification: PASS
- Connection establishment: PASS
- Bidirectional conversation: PASS
- Conversation termination: PASS

The timeout applies to each UDP transaction, not to the
complete multi-transaction invitation or cleanup operation.

### Final Docker upgrade verification — 2026-12-17

Upgraded an existing Docker installation from the committed
source using the standard installation script.

- Clean rebuild and installation: PASS
- Existing TCP listener range preserved: PASS
- Numbered binary backups created: PASS
- Existing xinetd listener retained: PASS
- Installed client verified against build output: PASS
- Host-to-container conversation: PASS
- Container-to-host conversation: PASS
- Automatic invitations enabled on both clients: PASS
