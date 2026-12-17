# NewTalk Changelog

## Unreleased

### Added

- Optional TCP listener port range configuration for YTalk.
- Shared port allocation for conversation and auto-invitation listeners.
- Strict port range validation and collision handling.
- Preservation of original ephemeral allocation by default.
- Documented build and functional test baselines.
- Optional NAT-aware talkd response translation.
- Automatic directly connected IPv4 network detection.
- Public IPv4 addresses and DNS hostname configuration.
- Reproducible network namespace NAT integration tests.

### Fixed

- Initialize daemon response structures before packet processing.

- Fixed an inherited use-after-free bug in talkd's invitation
  expiration routine.
- Added regression testing for multiple expired invitations
  while preserving newer invitations.

- Fixed hostname resolution inside the NAT test laboratory.
- Verified interactive conversations in both NAT directions.
- Verified clean conversation termination.

### Security hardening

- Initialize incoming packet buffers before reception.
- Discard incomplete headers and oversized UDP datagrams.
- Initialize temporary legacy protocol conversion structures.
- Add packet-length validation regression tests.

- Safely handle fixed-width utmp terminal names.
- Enforce NTALK terminal name length bounds.
- Require exact matches for explicitly requested terminals.
- Check message permissions during explicit terminal selection.
- Reject non-character devices during terminal selection.

- Use nonblocking terminal notification writes.
- Validate opened terminal devices with fstat and isatty.
- Reject final-component symbolic links when opening terminals.
- Handle partial and failed writes.
- Close terminal descriptors on error.
- Filter the ASCII DEL character from notifications.

- Add automatic announcement rate limiting.
- Limit notifications per source IP, per recipient, and globally.
- Use monotonic time and fixed-size accounting tables.
- Preserve compatibility with existing talk and YTalk clients.

- Limit the invitation table to 1,024 active entries.
- Reclaim expired entries before enforcing capacity.
- Maintain entry accounting across deletion and expiration.
- Return a protocol failure instead of terminating on allocation failure.
- Prevent terminal announcements when invitation insertion fails.

- Allow an alternate daemon executable in the NAT laboratory.
- Validate hardened daemon with AddressSanitizer and
  UndefinedBehaviorSanitizer.

- Make TCP Wrappers support optional at build time.
- Retain TCP Wrappers support in the default build.
- Use numeric caller addresses when built without TCP Wrappers.

- Verified native builds on Amazon Linux 2023.
- Verified systemd socket activation without xinetd.
- Achieved successful bidirectional Internet conversations
  between two hosts behind independent NAT devices.

- Add a portable build-and-install script.
- Support optional global NAT listener configuration.
- Preserve existing global port settings and back up binaries.

### Additional compatibility fixes

- Validate daemon discovery response lengths, types and answers.
- Validate IPv4 connection addresses in successful lookup replies.
- Prevent incompatible daemon responses from causing incorrect
  legacy protocol detection.
- Add daemon discovery regression tests.
- Verify clean installation, reinstallation, configuration
  preservation and xinetd activation in Docker.
- Verify interactive YTalk conversations between a Docker
  container and its Linux host with auto-invitations enabled.

### UDP transaction reliability

- Replace indefinite UDP retries with bounded attempts.
- Use monotonic deadlines for response timeouts.
- Prevent unexpected replies from extending the timeout.
- Bound stale UDP response draining.
- Validate response lengths and NTALK protocol version.
- Add loopback UDP transaction regression tests.
