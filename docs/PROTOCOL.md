# Protocol design

**Status: design only. Nothing in this document is implemented yet.**
See `docs/PLAN.md` Phase 3 onward for the implementation sequence.

## Goals

The protocol must support, without a redesign, every feature on the
project's roadmap:

- version negotiation
- authentication
- encryption
- heartbeat / idle detection
- multiplexed logical channels
- remote shell (as a channel type)
- file transfer (as a channel type)
- optional compression

The way this document achieves "without a redesign" is by fixing a
small, stable **framing** layer now, and pushing everything
feature-specific into **frame types** and **channel types** that can be
added later purely by defining new constants and payload layouts — never
by changing the frame header shape itself.

## Design principles

1. **Transport independence.** The framing layer only assumes a
   reliable, ordered, byte-stream transport (what TCP provides). It does
   not assume anything about the socket API. This means the protocol
   could run over a Unix domain socket, or in principle a different
   reliable transport, without change.
2. **One frame header shape, forever.** Every frame — regardless of
   what it carries — starts with the same fixed-size header. New
   capabilities are added by defining new `type` values and payload
   layouts, not by changing the header.
3. **Explicit versioning from the first byte.** Version negotiation
   happens before anything else, so incompatible future versions fail
   fast and legibly instead of misparsing each other's frames.
4. **No cryptography defined here.** This document describes where
   encryption attaches (a wrapping layer around framed bytes) and what
   it must provide (confidentiality, integrity, replay resistance), not
   which primitives to use. See `docs/SECURITY.md` and ADR-003.
5. **Length-prefixed, not delimiter-based.** Frames are identified by an
   explicit length field, not a sentinel byte sequence, so payloads may
   contain arbitrary binary data (a requirement for file transfer)
   without escaping.

## Connection lifecycle

```
TCP connect
    |
    v
Version negotiation  (Phase 4)
    |
    v
[Encrypted transport established]   (Phase 5)
    |
    v
Authentication                       (Phase 6)
    |
    v
Channel-multiplexed session          (Phase 7)
    |
    v
Graceful teardown
```

Each stage is a hard prerequisite for the next. A client that has not
completed version negotiation cannot proceed to encryption; a connection
without an established encrypted transport cannot authenticate; an
unauthenticated connection cannot open channels. This ordering is itself
a security property (see `docs/SECURITY.md`): there is no path that
skips a stage.

## Version negotiation

The very first bytes exchanged in both directions are a fixed-size
version frame, sent before any other negotiation, and sent in the clear
(there is no encryption key yet at this point in the handshake):

```
+--------+--------+--------+--------+
| magic (4 bytes: "LNK1")           |
+--------+--------+--------+--------+
| proto_major (1 byte)                |
+--------+
| proto_minor (1 byte)                |
+--------+
```

Both sides send this immediately upon connecting, without waiting for
the peer. Each side then reads the peer's version frame:

- If `magic` does not match, the peer is not speaking this protocol at
  all (e.g. a stray TCP client); close the connection immediately with
  no further response, to avoid giving a fingerprinting oracle to
  unrelated scanners.
- If `magic` matches but `proto_major` differs, the connection cannot
  proceed: major version bumps are reserved for incompatible framing or
  security-relevant changes. Send a single error frame (see below) and
  close.
- If `proto_major` matches but `proto_minor` differs, negotiate down to
  the lower of the two `proto_minor` values. Minor version bumps are
  reserved for additive, backward-compatible changes (new optional frame
  types, new optional channel types) — never for changes to the meaning
  of existing frames.

This scheme means a v1.3 client talking to a v1.1 server operates at the
v1.1 feature set, and a v2.x client talking to a v1.x server fails
loudly instead of silently misinterpreting frames.

## Frame header

After version negotiation, all further data — including the handshake
that establishes encryption, and everything after — is carried in
frames sharing one fixed header:

```
+----------------+----------------+----------------+----------------+
| length (u32, big-endian)                                          |
+----------------+----------------+----------------+----------------+
| type (u8)      | channel_id (u16, big-endian)     | flags (u8)     |
+----------------+----------------+----------------+----------------+
| payload (length - 4 bytes, i.e. excluding this 4-byte sub-header) |
+---------------------------------------------------------------------+
```

Field notes:

- **length** — total size of `type` + `channel_id` + `flags` + payload,
  in bytes, as an unsigned 32-bit big-endian integer. Excludes the
  4-byte `length` field itself. A fixed, sane upper bound (to be set
  when this is implemented, informed by the largest legitimate payload —
  likely a file-transfer chunk) rejects oversized-length attacks before
  allocating a buffer.
- **type** — what kind of frame this is (version negotiation is a
  special case that precedes this header and is not itself typed this
  way; everything after negotiation uses this field). Types are
  allocated in the ranges below.
- **channel_id** — which logical channel this frame belongs to. `0` is
  reserved for connection-level control frames (heartbeat, errors,
  channel-open/close) that are not associated with any data channel.
- **flags** — per-type meaning; reserved as zero until a type defines
  otherwise.

All multi-byte integers are big-endian ("network byte order"), matching
long-standing Unix networking convention (`htons`/`htonl` and friends)
and avoiding any ambiguity about endianness on different personal
machines (a Raspberry Pi and a laptop may differ in native endianness
depending on hardware).

### Why big-endian, fixed-width length rather than a varint

A fixed 4-byte length is simpler to validate (one comparison against a
maximum, no multi-byte varint parsing with its own overflow-checking
subtleties) and the overhead — up to 3 extra bytes per frame versus a
varint — is negligible against realistic payload sizes (file-transfer
chunks, shell I/O). Simplicity was prioritized over the marginal
bandwidth savings, consistent with the project's priority order
(simplicity above performance).

## Frame type ranges

Type values are partitioned into ranges so future additions don't
collide and so a frame's rough purpose is visible from its numeric type
without a lookup table:

| Range       | Purpose                                             |
|-------------|------------------------------------------------------|
| `0x00–0x0F` | Connection control (heartbeat, error, close)          |
| `0x10–0x1F` | Handshake (key exchange, once encryption lands)       |
| `0x20–0x2F` | Authentication                                        |
| `0x30–0x3F` | Channel lifecycle (open, open-confirm, open-fail, eof, close) |
| `0x40–0xFF` | Channel data and channel-type-specific frames         |

### Connection control (`0x00–0x0F`)

- `0x00` **heartbeat** — empty payload. Either side may send this on an
  idle timer; the peer is not required to respond. Used to detect dead
  connections (e.g. a laptop that went to sleep) faster than the OS-level
  TCP keepalive would.
- `0x01` **error** — payload is a UTF-8 message, human-readable, no
  fixed structure required beyond "valid UTF-8, no embedded NUL." Sent
  immediately before closing the connection when a fatal, connection-level
  problem occurs (version mismatch, protocol violation, auth failure).
- `0x02` **close** — empty payload. Graceful shutdown notice, sent
  before closing the TCP connection, distinguishing "I'm done" from
  "the network broke."

### Handshake (`0x10–0x1F`)

Reserved for Phase 5. Exact frame layouts depend on the chosen
cryptographic library's key-exchange API (see `docs/SECURITY.md`) and
are deferred until that library is selected, per ADR-003 — defining the
byte layout before the library choice risks constraining the choice for
no benefit.

### Authentication (`0x20–0x2F`)

Reserved for Phase 6. Expected shape (subject to the same
library-dependency caveat as handshake frames): a client public-key
announcement, a server-issued challenge, and a signed-challenge
response. Details deferred to Phase 6 planning.

### Channel lifecycle (`0x30–0x3F`)

- `0x30` **channel_open** — payload identifies the requested channel
  type (e.g. shell, file-transfer) and any type-specific open parameters
  (to be defined per channel type in its own future document/section).
  `channel_id` in the header names the channel being requested.
- `0x31` **channel_open_confirm** — sent by the receiving side to accept
  a `channel_open`. From this point the `channel_id` is valid for data
  frames in both directions.
- `0x32` **channel_open_failure** — sent instead of `channel_open_confirm`
  if the request is rejected (unknown channel type, resource limit,
  policy). Payload is a human-readable reason, same convention as the
  connection-level error frame.
- `0x33` **channel_eof** — sender will send no more data on this
  channel, but the channel is not yet fully closed (mirrors half-close
  semantics familiar from TCP and from SSH channels).
- `0x34` **channel_close** — the channel is fully closed; `channel_id`
  may be reused by a future `channel_open` after this.

### Channel data (`0x40–0xFF`)

- `0x40` **channel_data** — generic payload bytes for the channel
  identified by `channel_id`. Channel types that need structure beyond
  "opaque bytes" (for example, file transfer's need to convey a
  filename and size before data) define their own sub-framing inside
  this payload, or reserve additional type values in this range if a
  distinct frame type is clearer than sub-framing. That decision is
  deferred to each channel type's own design work in Phase 7.

## Multiplexing

Multiple channels share one authenticated, encrypted TCP connection.
`channel_id` in the frame header is the only demultiplexing key needed;
there is no separate multiplexing sub-protocol to design; the frame
header already carries everything required. This is why `channel_id`
lives in the common header rather than being specific to data frames —
every frame after the connection-control range needs it.

Flow control (what happens if one channel's data floods the connection
and starves others) is explicitly deferred to Phase 7, once real channel
types with real throughput characteristics (shell vs. file transfer)
exist to design against. Designing flow control against a hypothetical
workload risks getting it wrong twice.

## Compression

Deferred to Phase 7, and modeled as connection-level state (a flag
negotiated during the handshake, analogous to version negotiation)
rather than a frame type, since compression — if enabled — applies to
already-decrypted payload bytes uniformly, not to specific frame kinds.
No further design commitment is made here; premature compression-format
choices are exactly the kind of thing that ages badly before real
payload characteristics are known.

## Explicitly out of scope for this document

- Exact cryptographic algorithms and key-exchange frame layouts
  (Phase 5, ADR-003).
- Exact authentication frame layouts (Phase 6).
- Per-channel-type payload structure for shell and file transfer
  (Phase 7).
- Flow control (Phase 7).
- Compression format (Phase 7).

These are deferred deliberately, not omitted by oversight: each depends
on a decision (crypto library, channel semantics) that doesn't exist yet,
and the framing layer above is designed so none of them require changing
the frame header to add later.
