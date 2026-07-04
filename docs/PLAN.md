# Development plan

This is the roadmap from today's state to a stable v1.0. Milestones are
ordered; later milestones generally depend on earlier ones being solid,
not just present. Checkboxes reflect actual implementation status, not
aspiration — a box is checked only when the corresponding code is merged,
tested, and warning-free.

Nothing beyond "Phase 2: Protocol design" should be treated as scheduled;
phases 3 onward are the intended order but timing is deliberately
unstated, per the project's own no-feature-creep philosophy.

## Phase 0: Foundation

- [x] Build system (GNU Make, `-std=c23 -Wall -Wextra -Wpedantic -Werror`)
- [x] Project layout (`include/`, `src/`, `docs/`, `tests/`)
- [x] Logging module (`link/common/log`)
- [x] Centralized configuration constants (`link/common/config.h`)
- [x] Network layer: POSIX socket wrapper (`link/net/socket`)
- [x] Server application layer: bind, listen, accept loop, signal-driven
      shutdown (`link_server_run`)
- [x] Client application layer: connect, verify, disconnect
      (`link_client_run`)
- [x] CLI entry points (`link`, `linkd`) with argument parsing only
- [x] Smoke test for the logging module

## Phase 1: Documentation and design baseline

- [x] `README.md`
- [x] `docs/PROJECT.md` — mission and non-goals
- [x] `docs/PLAN.md` — this document
- [x] `docs/ARCHITECTURE.md` — layering and module responsibilities
- [x] `docs/PROTOCOL.md` — wire protocol design (design only, no code)
- [x] `docs/SECURITY.md` — current posture and threat model
- [x] `docs/API.md` — internal C API surface
- [x] `docs/DECISIONS.md` — ADR log
- [x] `docs/STYLE_GUIDE.md` — coding conventions

## Phase 2: Protocol design validation

- [ ] Review `docs/PROTOCOL.md` against every "future feature" it claims
      to support (auth, encryption, file transfer, remote shell,
      multiplexed channels, heartbeat, compression, version negotiation)
      and confirm no redesign is required for each
- [ ] Decide on wire encoding details not yet fixed: exact varint or
      fixed-width length encoding for frame length
- [ ] Prototype the frame header struct in a scratch branch to confirm
      alignment and size assumptions on both a 64-bit Linux target and a
      32-bit Raspberry Pi target

## Phase 3: Protocol implementation (framing only)

- [ ] `link/protocol` module: frame header struct, encode/decode
      functions
- [ ] Wire-format unit tests: round-trip encode/decode, malformed-frame
      rejection, truncated-frame handling
- [ ] Integrate framing into `link_server_run()`'s connection seam and
      `link_client_run()`'s post-connect seam, still without any
      meaningful payload semantics (echo or discard only)

## Phase 4: Version negotiation and heartbeat

- [ ] Version negotiation handshake (see `docs/PROTOCOL.md`)
- [ ] Heartbeat frame type and idle-timeout handling
- [ ] Connection-level error frame type and graceful teardown

## Phase 5: Cryptography integration

- [ ] Evaluate libsodium vs. OpenSSL's EVP interface against the
      project's actual requirements (see `docs/SECURITY.md`)
- [ ] `link/crypto` interface module (key exchange, AEAD encrypt/decrypt,
      abstracted behind a small API so the chosen library is swappable)
- [ ] Encrypted transport wrapping the framing layer
- [ ] Key material handling: generation, storage permissions, zeroing on
      free

## Phase 6: Authentication

- [ ] Public-key authentication handshake
- [ ] Known-hosts-equivalent trust model for server identity
- [ ] Authorized-keys-equivalent trust model for client identity
- [ ] Authentication failure handling and rate limiting

## Phase 7: Application-layer features

- [ ] Multiplexed logical channels over a single authenticated
      connection
- [ ] Remote shell channel
- [ ] File transfer channel
- [ ] Optional compression negotiated per-connection

## Phase 8: Concurrency and reliability

- [ ] Select a concurrency model for handling multiple simultaneous
      connections (see ADR-004 in `docs/DECISIONS.md`), informed by the
      actual I/O pattern of the channel design from Phase 7
- [ ] Reconnection / retry behavior on the client
- [ ] Structured error reporting distinguishable from transport failures

## Phase 9: Hardening toward v1.0

- [ ] Fuzz testing of the wire protocol decoder
- [ ] Security review of the crypto and authentication modules
- [ ] Resource-constrained testing on actual Raspberry Pi hardware
- [ ] Configuration file loader (currently all defaults are
      compile-time constants; see `link/common/config.h`)
- [ ] Packaging: install target, man pages, versioned releases
- [ ] Decision on open-sourcing, contingent on the above being complete
