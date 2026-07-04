# Architecture Decision Records

Each entry records a decision, the alternatives considered, and why the
chosen option won. Decisions are not deleted when superseded — a new entry
supersedes an old one explicitly, so the history of *why* stays intact.

Status values: `accepted`, `superseded`.

---

## ADR-001: Layered architecture (CLI / application / network / POSIX)

**Status:** accepted

**Context:** Many small Unix networking tools accrete a single large
`main()` that mixes argument parsing, socket setup, and protocol logic.
This is fast to write initially but becomes difficult to test, extend, or
reason about.

**Decision:** Split the codebase into four layers, each calling only
downward:

1. CLI (`main_link.c`, `main_linkd.c`) — argument parsing only.
2. Application (`link/server`, `link/client`) — process lifecycle,
   connection setup, eventually protocol dispatch.
3. Network (`link/net`) — POSIX socket wrapper, transport-only.
4. POSIX — the operating system.

**Alternatives considered:**
- Single `main()` per binary, sockets inline. Rejected: fast to write, but
  untestable without forking real processes, and conflates transport with
  behavior.
- Event-loop-first design (e.g. built around `libuv` or a hand-rolled
  reactor) from day one. Rejected for now: current traffic pattern is one
  connection at a time; an event loop is a real feature to add later
  (see ADR-004), not a foundational requirement.

**Consequences:** Adding a new transport (e.g. Unix domain sockets for
local testing) only touches `link/net`. Adding protocol logic only touches
the application layer's connection-handling seam. Testing the application
layer doesn't require a real CLI invocation.

---

## ADR-002: `link_server_run()` / `link_client_run()` as embeddable entry
points

**Status:** accepted

**Context:** The CLI needs a place to hand off control once arguments are
parsed.

**Decision:** Both binaries expose one blocking entry point that takes a
config struct and runs until completion or signal-driven shutdown:
`link_server_run(const struct link_server_config *)` and
`link_client_run(const struct link_client_config *)`.

**Alternatives considered:**
- Expose lower-level primitives (`link_server_bind()`,
  `link_server_accept_loop()`, etc.) and let `main()` orchestrate them.
  Rejected: this pushes lifecycle logic back into the CLI layer, which
  ADR-001 explicitly avoids.

**Consequences:** The application layer can be exercised directly by
tests or by a future embedding (e.g. a supervisor process, a future
`--foreground` daemonization wrapper) without touching argument parsing.

---

## ADR-003: No cryptography implemented yet; interface-first when it lands

**Status:** accepted

**Context:** The project's own rules forbid inventing cryptographic
primitives. Encryption and authentication are required before v1.0, but
implementing them requires first designing where they attach.

**Decision:** Ship the current milestone as plaintext TCP, explicitly
documented as not safe for untrusted networks (see `docs/SECURITY.md`).
When cryptography is added, it will live behind a `link/crypto` interface
(see `docs/PROTOCOL.md` and `docs/API.md` for the intended shape) backed
by an established library — libsodium is the current leading candidate,
with OpenSSL's EVP interface as a fallback if libsodium's algorithm
choices don't fit a specific requirement.

**Alternatives considered:**
- Delay all further work until crypto is designed. Rejected: the
  transport and lifecycle foundation is independently useful and
  independently testable; blocking on a cryptography design would stall
  unrelated progress.

**Consequences:** Every commit until encryption lands must keep the
plaintext status visible and undisputed — no README or CLI copy may imply
security properties that don't exist yet.

---

## ADR-004: Concurrency model deferred; iterative accept loop for now

**Status:** accepted

**Context:** `link_server_run()` currently accepts and closes one
connection at a time in a `while` loop. Personal infrastructure use
(a handful of machines) does not require concurrent session handling
yet, but the protocol will eventually need to support multiple
simultaneous clients per PLAN.md.

**Decision:** Keep the current single-threaded accept loop for this
milestone. Defer the concurrency decision (fork-per-connection,
thread-per-connection, or a single-threaded event loop with
`poll`/`epoll`/`kqueue`) until the protocol layer exists and its I/O
pattern (e.g. multiplexed channels needing bidirectional async I/O) is
known.

**Alternatives considered:**
- Thread-per-connection now. Rejected: premature — no protocol exists to
  execute per-connection yet, and picking a concurrency primitive before
  knowing the I/O shape (short-lived vs. long-lived multiplexed streams)
  risks a rewrite.

**Consequences:** `docs/PLAN.md` explicitly calls out "select concurrency
model" as its own milestone, gated on the protocol's channel design
(`docs/PROTOCOL.md`).

---

## ADR-005: Feature-test macro `_POSIX_C_SOURCE=200809L` instead of GNU
extensions

**Status:** accepted

**Context:** Compiling with `-std=c23` (strict mode) hides glibc's POSIX
declarations (`getaddrinfo`, `sigaction`, `getopt`, etc.) unless a
feature-test macro requests them. The available options are
`_POSIX_C_SOURCE=200809L` (POSIX.1-2008, portable to macOS/BSD libc as
well) or `_GNU_SOURCE` (glibc-specific superset).

**Decision:** Use `_POSIX_C_SOURCE=200809L` project-wide, defined once in
the Makefile's `CPPFLAGS`, rather than `_GNU_SOURCE` or per-file macros.

**Alternatives considered:**
- `_GNU_SOURCE`: rejected — pulls in nonstandard GNU extensions and
  reduces portability to macOS, which the project explicitly targets.
- Per-file `#define` before includes: rejected — a single Makefile-level
  definition is one place to audit instead of N, and guarantees every
  translation unit agrees.

**Consequences:** Any future POSIX API usage (e.g. `poll`, `pthread_*`)
is already available without further feature-test changes. GNU-only
extensions (e.g. `asprintf`) are off-limits unless this decision is
revisited.

---

## ADR-006: Shared `resolve()` helper in the network layer

**Status:** accepted

**Context:** `link_socket_listen()` and `link_socket_connect()` both need
`getaddrinfo(3)` results and originally duplicated the hints setup and
error handling.

**Decision:** Extract a single static `resolve()` helper in `socket.c`
that both functions call, parameterized only by the `AI_PASSIVE` flag
they differ on.

**Alternatives considered:**
- Leave the duplication. Rejected: two copies of the same
  error-handling logic is exactly the kind of drift `-Werror` doesn't
  catch — a bug fixed in one copy and not the other is a silent trap.

**Consequences:** None functionally; this is an internal, non-breaking
refactor. Noted here because "keep it simple" sometimes means "delete a
duplicate," not just "don't add abstraction."
