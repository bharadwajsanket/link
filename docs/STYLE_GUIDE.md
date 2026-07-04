# Style guide

These rules are enforced by convention and by the build (`-Wall -Wextra
-Wpedantic -Werror`), and by `.clang-format` for mechanical formatting.
Run `make format` before committing.

## Language and standard

- C23 (`-std=c23`), compiled with Clang.
- POSIX APIs only, gated by `_POSIX_C_SOURCE=200809L` (see ADR-005 in
  `docs/DECISIONS.md`). No GNU-only extensions (`_GNU_SOURCE` territory)
  without revisiting that decision first.
- Linux-first, macOS-compatible. No Windows-specific code.

## Braces and layout

K&R braces — opening brace on the same line as the declaration, closing
brace on its own line:

```c
int
main(void) {
    return 0;
}
```

Function return type on its own line, function name and signature on
the next. This is deliberate (not just `.clang-format`'s default):
it makes `grep -A1 '^function_name'`-style searching for a definition
land on a predictable line, and it's the convention this project has
already used consistently.

- 4 spaces per indent level. No tabs, anywhere, in source files.
- 80-column soft limit (see `.clang-format`'s `ColumnLimit`).

## Naming

- `snake_case` for functions, variables, types, and macros-that-aren't-
  constants.
- `SCREAMING_SNAKE_CASE` for compile-time constants (`LINK_PORT`,
  `LINK_LOG_ERROR`, etc.).
- Lowercase filenames, no exceptions: `socket.c`, not `Socket.c` or
  `socket_IO.c`.
- Every public symbol is prefixed `link_` (functions) or `LINK_` (macros)
  or `link_` (struct/enum tags, e.g. `struct link_server_config`). This
  is the project's namespace convention in the absence of C++-style
  namespaces.
- No abbreviations unless they're industry-standard (`fd`, `addr`,
  `argc`/`argv` are fine; `cfg` for `config` is not — spell it out).
- Meaningful names over short names. A loop index in a three-line loop
  can be `i`; a socket file descriptor held across a function should be
  `fd` or `listen_fd`/`client_fd`, not `s` or `x`.

## Error handling

- Every syscall's return value is checked. No exceptions.
- Every allocation is checked (the project currently does no dynamic
  allocation; when it starts, this rule applies immediately, not
  retroactively-discovered later).
- A function that can fail returns an unambiguous sentinel (`-1` for
  functions returning `int` file descriptors or status; `NULL` for
  functions returning pointers) and — for anything below the CLI layer —
  logs a diagnostic via `link_log_error`/`link_log_warn` *before*
  returning, so the failure is never silent. See `docs/API.md`'s note on
  not double-logging at the call site.
- Prefer early return over nested `if`/`else` for error handling:

  ```c
  /* Preferred */
  int fd = link_socket_connect(host, port);
  if (fd < 0) {
      return -1;
  }
  /* ... success path ... */

  /* Avoid */
  int fd = link_socket_connect(host, port);
  if (fd >= 0) {
      /* ... success path, deeply nested ... */
  } else {
      return -1;
  }
  ```

## Global state

- No mutable global application state. The two existing exceptions —
  the logger's level (`log.c`) and the shutdown flag
  (`server.c`'s `g_shutdown_requested`) — are deliberately not
  "application state": one is output configuration, the other is a
  `volatile sig_atomic_t` written only by a signal handler, which is the
  standard POSIX-mandated pattern for signal-to-mainline communication
  and cannot reasonably be threaded through as a parameter. Any new
  global should be held to the same bar: justify in a comment why it
  isn't a parameter instead.

## Comments

- Document *why*, not *what*. A comment restating what the next line of
  code obviously does is noise. A comment explaining why a particular
  approach was chosen, what invariant a piece of code depends on, or
  what a seam is for (see the accept-loop comment in `server.c`) is
  valuable.
- Every header file's public declarations get a comment explaining
  behavior, ownership, and failure modes — see any existing header
  (`socket.h`, `server.h`) as the template.
- No commented-out code. Delete it; version control remembers it.
- No `TODO` comments left in merged code. If something is deliberately
  unfinished, it's either a documented seam (with a comment explaining
  what attaches there and pointing at the relevant `docs/PLAN.md` phase)
  or it doesn't belong in the tree yet.

## Headers

- Every `.c` file that exposes anything beyond `main()` has a matching
  `.h` under the mirrored `include/link/...` path.
- Include guards: `LINK_<PATH>_<FILE>_H`, e.g.
  `LINK_COMMON_CONFIG_H` for `include/link/common/config.h`.
- Include order within a file: the file's own header first (for `.c`
  files), then other project headers, then a blank line, then system/
  libc headers, alphabetized within each group. See any existing `.c`
  file for the pattern.
- Don't rely on transitive includes. If a file uses `NULL`, it includes
  `<stddef.h>` (or another header that provides it as its actual job,
  like `<stdio.h>` when the file already needs printf) explicitly, even
  if some other included header happens to pull it in already. A libc
  upgrade or platform change can silently break a build that relied on
  an accidental transitive include.

## Modules and responsibility

- One clear responsibility per module (see `docs/ARCHITECTURE.md`).
  Before adding a function to an existing file, ask whether it belongs
  to that file's stated responsibility; if not, it belongs in a new or
  different module.
- Layers call only downward (CLI → application → network → POSIX). See
  `docs/ARCHITECTURE.md`'s dependency table. A network-layer file must
  never include an application-layer header.
- No speculative abstraction. Don't add a parameter, a config option, or
  an indirection layer for a feature that isn't being implemented yet.
  When in doubt, prefer the version with fewer moving parts and revisit
  when the actual need arrives — see `docs/DECISIONS.md`'s ADR-004 for a
  concrete example of a deferred decision.

## Formatting tool

`.clang-format` encodes the mechanical parts of this guide (brace style,
indent width, column limit). Run `make format` before committing; don't
hand-tune formatting `clang-format` already covers.
