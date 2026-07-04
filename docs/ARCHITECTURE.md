# Architecture

## Layering

```
CLI                  (main_link.c, main_linkd.c)
  |
Application layer    (link/client, link/server)
  |
Network layer         (link/net)
  |
POSIX
```

Each layer calls only downward. A layer never reaches back up into the
layer that called it, and never reaches sideways past the layer directly
below it (the application layer does not touch raw `sockaddr` structs,
for instance — that is the network layer's job).

### CLI (`src/main_link.c`, `src/main_linkd.c`)

Responsibility: turn `argv` into a config struct, call one application-
layer entry point, translate its return value into a process exit code.
Nothing else. If a `main()` in this project ever grows an `if` statement
that isn't argument validation, that's a sign logic leaked upward from
the application layer and should move back down.

### Application layer (`include/link/server`, `include/link/client`,
`src/server`, `src/client`)

Responsibility: process lifecycle. On the server side: install signal
handlers, bind and listen (via the network layer), run the accept loop,
shut down cleanly. On the client side: connect (via the network layer),
hand off to whatever comes next, disconnect.

This layer is where the protocol will attach once it exists (see
`docs/PROTOCOL.md` and the Phase 3 milestone in `docs/PLAN.md`). The
attachment point is intentionally marked in the code:

- `link_server_run()`'s accept loop, where each accepted connection is
  currently closed immediately.
- `link_client_run()`, immediately after a successful connect.

The application layer is also where a future concurrency model
(ADR-004) will live — it owns the accept loop, so it owns the decision
of how many connections run at once and how.

### Network layer (`include/link/net`, `src/net`)

Responsibility: POSIX socket mechanics — `getaddrinfo(3)`, `bind(2)`,
`listen(2)`, `accept(2)`, `connect(2)`, `close(2)` — wrapped with
consistent error checking and logging. This layer knows nothing about
the link protocol, authentication, or any application state. It exposes
four functions: `link_socket_listen`, `link_socket_accept`,
`link_socket_connect`, `link_socket_close`.

Internally, `link_socket_listen()` and `link_socket_connect()` share a
`resolve()` helper for `getaddrinfo(3)` (see ADR-006 in
`docs/DECISIONS.md`) — the only difference between binding and
connecting is the `AI_PASSIVE` flag and what happens to each candidate
address once resolved.

If a second transport is ever needed (a Unix domain socket for local
testing, for instance), it is added here, behind the same four-function
shape, without the application layer needing to change.

### Common (`include/link/common`, `src/common`)

Not a layer in the call-graph sense — every layer may depend on it.
Contains:

- `config.h`: every compile-time constant in the project (port,
  backlog, buffer sizes, version string). No module should hardcode a
  value that belongs here.
- `log.h` / `log.c`: a minimal leveled logger writing to `stderr`,
  keeping `stdout` free for future protocol data or piped output.

### Not yet implemented: protocol and crypto layers

Two layers are designed but not built:

- **Protocol** (`link/protocol`, planned) sits between the application
  and network layers. It owns frame encoding/decoding, version
  negotiation, and eventually multiplexed channels. See
  `docs/PROTOCOL.md`.
- **Crypto** (`link/crypto`, planned) sits behind the protocol layer,
  wrapping an established cryptographic library. See
  `docs/SECURITY.md` and ADR-003.

Both are deliberately absent from the current milestone. Building them
before their design is settled (Phase 2 in `docs/PLAN.md`) risks a
rewrite; the current foundation is structured so they can be added
without disturbing the CLI, application, or network layers.

## Why this shape

### Why layers instead of one `main()`

Tools in this space (SSH-alikes) tend to accrete a large `main()` that
mixes argument parsing, socket setup, and protocol handling. That is
fast to write once, and hard to test, extend, or reason about
afterward. Splitting concerns from the start means:

- The application layer is callable without a CLI at all — useful for
  future unit tests that exercise `link_server_run()` directly.
- The network layer can gain a second transport without the
  application layer noticing.
- The protocol layer, once written, has exactly one seam to attach to
  in each direction (accept loop; post-connect), rather than being
  smeared across `main()`.

### Why `link_server_run()` / `link_client_run()` specifically

Both take a config struct and block until completion. This shape was
chosen (ADR-002) because it is trivially embeddable: in tests, in a
future `--foreground`/daemonization wrapper, or in a different frontend
entirely, without touching argument parsing.

### Why the accept loop closes every connection immediately

There is no protocol yet, so there is nothing meaningful to do with a
connection once accepted. Closing it immediately — rather than echoing
data, or leaving it open and doing nothing — keeps the current
milestone honest about what is and isn't implemented, and gives an
unambiguous, commented seam for the protocol layer.

### Why crypto is absent, not stubbed

The project's own rules forbid inventing cryptographic primitives.
Rather than write a fake or placeholder crypto module, the current
milestone is explicit and documented plaintext (see
`docs/SECURITY.md`). A stub that looks like encryption but isn't would
be more dangerous than an honestly-labeled absence.

### Signal handling

`linkd` installs handlers for `SIGINT` and `SIGTERM` that set a
`volatile sig_atomic_t` flag, polled by the accept loop. This is the
standard async-signal-safe pattern for POSIX C: the handler itself does
no unsafe work (no logging, no allocation), and shutdown logging and
cleanup happen back in normal (non-signal) context once `accept()`
returns or is interrupted.

### Feature-test macros

The project compiles with `-std=c23`, which — in strict mode — hides
glibc's POSIX declarations unless a feature-test macro requests them.
`_POSIX_C_SOURCE=200809L` is defined once, in the Makefile, rather than
`_GNU_SOURCE` or per-file macros (ADR-005), to stay portable to
macOS/BSD libc and to guarantee every translation unit agrees on what's
visible.

## Module dependency summary

| Module            | Depends on                          | Depended on by       |
|--------------------|--------------------------------------|------------------------|
| `link/common/log`   | libc only                            | everything             |
| `link/common/config`| nothing (constants only)             | everything              |
| `link/net`          | `link/common/log`                    | `link/server`, `link/client` |
| `link/server`       | `link/net`, `link/common`             | `main_linkd.c`          |
| `link/client`       | `link/net`, `link/common`             | `main_link.c`           |

No cycles. No module in `link/net` includes anything from `link/server`
or `link/client`. This is enforced by convention today; if the project
grows enough to warrant it, a future milestone could add a `make
lint-deps` check that greps for disallowed includes.
