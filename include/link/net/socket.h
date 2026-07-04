/*
 * socket.h -- thin, checked wrapper over POSIX sockets
 *
 * This is the network layer. It knows about file descriptors,
 * getaddrinfo(3), bind(2), listen(2), accept(2), and connect(2). It
 * knows nothing about the link protocol, authentication, or
 * application state. Higher layers (server/client) depend on this
 * module; this module must never depend on them.
 */

#ifndef LINK_NET_SOCKET_H
#define LINK_NET_SOCKET_H

/*
 * link_socket_listen - create a listening TCP socket bound to
 * (host, port).
 *
 * host may be NULL to bind all local addresses. port is a numeric
 * or service-name string, per getaddrinfo(3) conventions.
 *
 * Returns a non-negative listening file descriptor on success, or -1
 * on failure (with a diagnostic already logged).
 */
int link_socket_listen(const char *host, const char *port, int backlog);

/*
 * link_socket_accept - accept a single incoming connection.
 *
 * Blocks until a client connects. Returns a non-negative connected
 * file descriptor on success, or -1 on failure.
 */
int link_socket_accept(int listen_fd);

/*
 * link_socket_connect - open a TCP connection to (host, port).
 *
 * Returns a non-negative connected file descriptor on success, or -1
 * on failure.
 */
int link_socket_connect(const char *host, const char *port);

/*
 * link_socket_close - close a socket file descriptor.
 *
 * Wraps close(2) and logs unexpected errors. Safe to call with a
 * negative fd (no-op).
 */
void link_socket_close(int fd);

#endif /* LINK_NET_SOCKET_H */
