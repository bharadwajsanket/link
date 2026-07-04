# Internal API

This documents the C API surface exposed between layers — every public
function, struct, and macro declared under `include/link/`. It mirrors
the header comments; treat the headers as the source of truth if this
document and a header ever disagree; treat that disagreement as a bug in
this document.

Everything below is internal to the project. There is no stable ABI or
external library contract — headers change as the project evolves.

## `link/common/config.h`

Compile-time constants only. No functions.

| Macro | Meaning |
|---|---|
| `LINK_NAME` | Project name string, `"link"` |
| `LINK_VERSION` | Current version string |
| `LINK_PORT` | Default TCP port, as a string (for `getaddrinfo(3)`) |
| `LINK_BACKLOG` | Default `listen(2)` backlog |
| `LINK_MAX_CONNECTIONS` | Reserved for future concurrency limits; not yet enforced anywhere |
| `LINK_IO_BUFFER_SIZE` | Default I/O buffer size; not yet used (no I/O beyond connect/accept exists yet) |
| `LINK_DEFAULT_CONFIG_PATH` | Reserved for a future config-file loader; not yet read anywhere |

## `link/common/log.h`

```c
enum link_log_level {
    LINK_LOG_ERROR = 0,
    LINK_LOG_WARN  = 1,
    LINK_LOG_INFO  = 2,
    LINK_LOG_DEBUG = 3,
};

void link_log_set_level(enum link_log_level level);
void link_log(enum link_log_level level, const char *fmt, ...);

#define link_log_error(...) link_log(LINK_LOG_ERROR, __VA_ARGS__)
#define link_log_warn(...)  link_log(LINK_LOG_WARN, __VA_ARGS__)
#define link_log_info(...)  link_log(LINK_LOG_INFO, __VA_ARGS__)
#define link_log_debug(...) link_log(LINK_LOG_DEBUG, __VA_ARGS__)
```

- `link_log_set_level` — set the minimum level printed; messages below
  it are discarded. Process-wide (not per-thread; the project has no
  threads yet).
- `link_log(level, fmt, ...)` — `printf`-style formatted output to
  `stderr`, prefixed with a timestamp and level tag. Callers should not
  include a trailing newline in `fmt`; one is added automatically.
- The four convenience macros are the intended call sites; calling
  `link_log()` directly is only necessary if the level is dynamic.

**Thread safety:** not thread-safe as written (the level global is a
plain `enum`, not atomic). Not a concern today since nothing in the
project is multi-threaded; revisit if Phase 8 (concurrency) introduces
threads.

## `link/net/socket.h`

```c
int  link_socket_listen(const char *host, const char *port, int backlog);
int  link_socket_accept(int listen_fd);
int  link_socket_connect(const char *host, const char *port);
void link_socket_close(int fd);
```

- `link_socket_listen(host, port, backlog)` — resolve, bind, and listen.
  `host` may be `NULL` to bind all local addresses. `port` follows
  `getaddrinfo(3)` conventions (numeric or service name). Returns a
  non-negative listening file descriptor, or `-1` (diagnostic already
  logged via `link_log_error`).
- `link_socket_accept(listen_fd)` — blocks until a connection arrives.
  Returns a non-negative connected file descriptor, or `-1`.
- `link_socket_connect(host, port)` — resolves and connects. Returns a
  non-negative connected file descriptor, or `-1`.
- `link_socket_close(fd)` — closes a file descriptor. Safe to call with
  a negative `fd` (no-op); logs a warning on an unexpected `close(2)`
  failure but does not treat it as fatal.

**Error handling convention:** every function in this header logs its
own failure via `link_common/log` before returning an error sentinel.
Callers should not re-log the same failure; they may add higher-level
context (e.g. "server startup failed" after a failed
`link_socket_listen`) but should not repeat the low-level error message.

**Ownership:** callers own every file descriptor returned by this
module and are responsible for calling `link_socket_close()` on it
exactly once. Descriptors are never closed internally except on the
error paths within this module's own functions (e.g. a candidate address
that fails to bind is closed before trying the next candidate).

## `link/server/server.h`

```c
struct link_server_config {
    const char *host;  /* NULL to bind all interfaces */
    const char *port;
    int backlog;
};

void link_server_config_default(struct link_server_config *config);
int  link_server_run(const struct link_server_config *config);
```

- `link_server_config_default(config)` — fills `config` with the
  project defaults from `link/common/config.h`. Callers should call this
  before overriding individual fields (e.g. from parsed CLI arguments),
  so unset fields still get sane defaults.
- `link_server_run(config)` — installs `SIGINT`/`SIGTERM` handlers,
  binds and listens per `config`, then loops accepting connections until
  a shutdown signal is received. Currently accepts and immediately
  closes each connection (no protocol yet — see `docs/PROTOCOL.md` and
  the Phase 3 milestone in `docs/PLAN.md`). Returns `0` on clean
  shutdown, `-1` on a fatal startup error (diagnostic already logged).

**Blocking behavior:** this call blocks the calling thread/process for
the server's entire lifetime. It is meant to be the last thing `main()`
calls.

**Signal handling caveat:** `link_server_run` installs process-wide
signal handlers. Calling it more than once in the same process, or
calling it alongside other code that also installs `SIGINT`/`SIGTERM`
handlers, is unsupported.

## `link/client/client.h`

```c
struct link_client_config {
    const char *host;  /* required, no default */
    const char *port;
};

void link_client_config_default(struct link_client_config *config);
int  link_client_run(const struct link_client_config *config);
```

- `link_client_config_default(config)` — fills `config` with defaults;
  `host` is deliberately left `NULL` since there is no reasonable default
  destination, and callers must set it before calling
  `link_client_run`.
- `link_client_run(config)` — connects to `config->host:config->port`,
  logs success, and disconnects. `config->host == NULL` is treated as a
  caller error and logged as such; the function returns `-1` without
  attempting to connect. Returns `0` on success, `-1` on failure
  (diagnostic already logged).

## Planned, not yet declared

The following are referenced in `docs/PLAN.md` and `docs/PROTOCOL.md`
but have no header yet. Listed here so this document stays the single
place to check "does X exist as an API yet":

- `link/protocol/*` — frame encode/decode functions (Phase 3).
- `link/crypto/*` — key exchange and AEAD encrypt/decrypt wrapping the
  chosen library (Phase 5).
- Any authentication API (Phase 6).
- Any channel API (Phase 7).

When each of these is implemented, its section here should be written
alongside the header, not after — this document going stale relative to
the headers is itself a bug to fix, not a formatting nitpick.
