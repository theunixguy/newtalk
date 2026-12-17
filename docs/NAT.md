# NAT Design

## Daemon responsibilities

- Retain existing LEAVE_INVITE source and address validation.
- Store the actual private TCP endpoint in the invitation table.
- Optionally rewrite successful LOOK_UP response addresses.
- Rewrite only for external clients.
- Preserve private addresses for internal clients.
- Restrict rewritten endpoints to configured forwarded ports.
- Disable NAT rewriting by default.

The proposed rewrite point is between process_request()
and send_packet() in talkd/talkd.c.

Netkit already substitutes the actual UDP packet source
address and port for the embedded control address.

## Client responsibilities

- Allocate conversation TCP listeners from a configurable range.
- Allocate automatic invitation listeners from that range.
- Preserve existing listener allocation when NAT mode is disabled.
- Review UDP control-port requirements for older talk daemons.

## Firewall responsibilities

- Forward UDP 518 for NTALK.
- Forward the configured TCP listener port range.
- Preserve TCP port numbers between private and public endpoints.
- No application-level protocol helper required.

## Compatibility

No changes to TALK or NTALK packet formats.

Peers behind NAT may require their own compatible configuration.
Legacy daemon UDP reply behavior requires separate testing.

Both client port allocation and daemon address rewriting are implemented.

## Client configuration

Add to ~/.ytalkrc:

    tcp-port-range 62000 62007

Valid listener ports are 1024-65535.

Both endpoints are inclusive. Occupied ports are skipped.
If the range is exhausted, allocation fails without fallback.

To explicitly restore default ephemeral port allocation:

    tcp-port-range 0 0

UDP control sockets are unaffected.

## Daemon configuration design

Optional arguments:

    -N talk.example.org -P 62000-62007

-N accepts a public IPv4 address or DNS hostname.
-P specifies the forwarded TCP listener port range.

The daemon will discover directly connected IPv4 networks
using getifaddrs().

DNS hostnames allow dynamic DNS services without depending
on a particular router manufacturer or external IP service.

No site-specific addresses, hostnames or port ranges may
be hardcoded into the implementation.

NAT rewriting remains disabled by default.

## Implementation status

Core NAT behavior has passed all six isolated laboratory tests.

The configured hostname is resolved during daemon startup.
Directly connected IPv4 networks are detected automatically.

A hostname should resolve to a single externally reachable
IPv4 address.

No changes to the traditional NTALK wire protocol were needed.
