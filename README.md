# NewTalk

NAT-aware UNIX talk services for modern Linux systems.

NewTalk is based on YTalk 3.3.0 and Netkit-NTalk 0.17.

## Goals

- Preserve compatibility with traditional UNIX talk clients.
- Support static NAT without firewall protocol helpers.
- Support configurable external addresses and port ranges.
- Preserve normal operation on local networks.
- Retain YTalk's multi-user conversation capabilities.
- Preserve existing protocol semantics and security checks.
- Minimize unnecessary changes and dependencies.

## Scope

Initial development targets Linux and IPv4 networks using
conventional NAT and configurable port forwarding.

Arbitrary NAT traversal and relay services are outside the
initial project scope.

## Status

Experimental. Upstream sources imported and checksum-verified.
No functional modifications have been made.
Not yet suitable for public Internet deployment.

## Documentation

- [Upstream sources](docs/UPSTREAM.md)
