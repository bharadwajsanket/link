/*
 * socket.c -- see include/link/net/socket.h
 */

#include "link/net/socket.h"

#include "link/common/log.h"

#include <errno.h>
#include <netdb.h>
#include <stddef.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

/*
 * resolve - run getaddrinfo(3) for (host, port) with the given hints.
 *
 * Shared by link_socket_listen() and link_socket_connect() so the two
 * functions differ only in what they do with each candidate address,
 * not in how they obtain the candidate list.
 *
 * On success stores the result list in *out_result (caller must call
 * freeaddrinfo(3)) and returns 0. On failure logs a diagnostic and
 * returns -1.
 */
static int
resolve(const char *host, const char *port, int ai_flags,
        struct addrinfo **out_result) {
    struct addrinfo hints;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = ai_flags;

    int rc = getaddrinfo(host, port, &hints, out_result);
    if (rc != 0) {
        link_log_error("getaddrinfo: %s", gai_strerror(rc));
        return -1;
    }
    return 0;
}

int
link_socket_listen(const char *host, const char *port, int backlog) {
    struct addrinfo *result = NULL;
    if (resolve(host, port, AI_PASSIVE, &result) < 0) {
        return -1;
    }

    int fd = -1;

    for (struct addrinfo *ai = result; ai != NULL; ai = ai->ai_next) {
        fd = socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
        if (fd < 0) {
            continue;
        }

        int reuse = 1;
        if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &reuse,
                        sizeof(reuse)) < 0) {
            link_log_warn("setsockopt(SO_REUSEADDR): %s", strerror(errno));
        }

        if (bind(fd, ai->ai_addr, ai->ai_addrlen) == 0) {
            break; /* success */
        }

        close(fd);
        fd = -1;
    }

    freeaddrinfo(result);

    if (fd < 0) {
        link_log_error("failed to bind to %s:%s", host ? host : "*", port);
        return -1;
    }

    if (listen(fd, backlog) < 0) {
        link_log_error("listen: %s", strerror(errno));
        close(fd);
        return -1;
    }

    link_log_info("listening on %s:%s", host ? host : "*", port);
    return fd;
}

int
link_socket_accept(int listen_fd) {
    int fd = accept(listen_fd, NULL, NULL);
    if (fd < 0) {
        link_log_error("accept: %s", strerror(errno));
        return -1;
    }
    return fd;
}

int
link_socket_connect(const char *host, const char *port) {
    struct addrinfo *result = NULL;
    if (resolve(host, port, 0, &result) < 0) {
        return -1;
    }

    int fd = -1;

    for (struct addrinfo *ai = result; ai != NULL; ai = ai->ai_next) {
        fd = socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
        if (fd < 0) {
            continue;
        }

        if (connect(fd, ai->ai_addr, ai->ai_addrlen) == 0) {
            break; /* success */
        }

        close(fd);
        fd = -1;
    }

    freeaddrinfo(result);

    if (fd < 0) {
        link_log_error("failed to connect to %s:%s", host, port);
        return -1;
    }

    return fd;
}

void
link_socket_close(int fd) {
    if (fd < 0) {
        return;
    }
    if (close(fd) < 0) {
        link_log_warn("close: %s", strerror(errno));
    }
}
