# link

A lightweight, secure remote communication tool for personal infrastructure.

`link` is not a replacement for SSH. It is a small, modern, minimal
remote-communication tool, currently being built to connect a handful of
personal machines (laptop, Raspberry Pi, small Linux servers, NAS). If the
architecture holds up, it may eventually be released as a general-purpose
open-source utility.

## Philosophy

`link` follows the Unix philosophy: small, simple, fast, secure,
predictable, readable, maintainable. Every module has one job. Features are
not added speculatively — only when a real milestone needs them.

Priority order for design decisions, highest first:

1. Security
2. Correctness
3. Simplicity
4. Performance
5. Low memory usage
6. Clean architecture

The project is meant to run comfortably on low-end hardware, including
Raspberry Pi class devices.

## Status

**Foundational milestone.** The wire protocol does not exist yet. What's
here is the build system, project layout, and a clean layered skeleton for
both the client (`link`) and the server (`linkd`):

- `linkd` binds, listens, accepts connections, and closes them immediately.
- `link` connects to a `linkd`, confirms connectivity, and disconnects.

This is intentional. The goal of this milestone is a foundation that later
work (encrypted transport, public-key auth, remote shell, file transfer,
multiplexed channels) can be layered onto without a rewrite — not a working
remote-shell tool yet.

## Architecture

```
CLI                  (main_link.c, main_linkd.c)
  |
Application layer    (link/client, link/server)
  |
Network layer         (link/net)
  |
POSIX
```

Each layer only calls downward — the network layer wraps POSIX sockets
and knows nothing about the protocol or application state; the
application layer owns process lifecycle and calls into the network
layer; the CLI only parses arguments and calls into the application
layer. See `docs/ARCHITECTURE.md` for the full breakdown, including the
reasoning behind each boundary and the module dependency table.

A protocol layer (framing, version negotiation, channels) and a crypto
layer (encryption, wrapping an established library) are designed but not
yet implemented — see `docs/PROTOCOL.md` and `docs/SECURITY.md`.

## Project layout

```
link/
  build/          object files (generated, gitignored)
  docs/           design notes
  tests/          test sources
  include/link/   public headers, mirrors src/
    common/       logging, configuration constants
    net/          POSIX socket wrapper
    server/       server application layer
    client/       client application layer
  src/            implementation, mirrors include/link/
  Makefile
  README.md
  LICENSE
  .gitignore
  .clang-format
```

Every `.c` file that exposes anything beyond `main()` has a matching `.h`
in the mirrored `include/link/` path.

## Building

Requirements: Clang with C23 support, GNU Make, a POSIX system
(Linux or macOS).

```sh
make          # builds ./link and ./linkd
make test     # builds and runs the test suite
make clean    # removes build/ and both binaries
make format   # runs clang-format over src/ and include/
```

The build is warning-free by design: `-Wall -Wextra -Wpedantic -Werror`.
A compiler warning is treated as a bug, not a style nit.

## Running

Start a server:

```sh
./linkd -v                 # verbose logging, all interfaces, default port
./linkd -h 127.0.0.1 -p 9000
```

Connect a client (currently just verifies connectivity, then exits):

```sh
./link 127.0.0.1
./link -p 9000 127.0.0.1
```

## Configuration

There is no config-file loader yet. All defaults (port, backlog, buffer
sizes) live in `include/link/common/config.h`. Nothing in the codebase
should hardcode a value that belongs there.

## Security notes

- No cryptography is implemented yet. Traffic is currently plaintext TCP.
  `link` is not yet safe to expose to an untrusted network.
- When encryption and public-key authentication are added, they will rely
  on an established, audited library — not a custom implementation.

## Roadmap

See `docs/PLAN.md` for the full, checkbox-tracked roadmap from today's
state to a stable v1.0. In brief: protocol design is complete (see
`docs/PROTOCOL.md`); framing implementation, encryption, authentication,
and channel-based features (remote shell, file transfer) are the
remaining phases, in that order.

## Documentation

- `docs/PROJECT.md` — mission and explicit non-goals.
- `docs/PLAN.md` — the full development roadmap, with checkboxes.
- `docs/ARCHITECTURE.md` — layering, module responsibilities, and the
  reasoning behind them.
- `docs/PROTOCOL.md` — the wire protocol design (design only; not yet
  implemented).
- `docs/SECURITY.md` — current security posture and threat model. Read
  this before using `link` on any network you don't fully trust.
- `docs/API.md` — the internal C API surface between layers.
- `docs/DECISIONS.md` — an ADR-style log of specific design decisions
  and the alternatives considered.
- `docs/STYLE_GUIDE.md` — the coding conventions enforced in this
  codebase.

## License

MIT. See `LICENSE`.
