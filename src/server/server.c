/*
 * server.c -- see include/link/server/server.h
 */

#include "link/server/server.h"

#include "link/common/config.h"
#include "link/common/log.h"
#include "link/net/socket.h"

#include <signal.h>
#include <stddef.h>
#include <unistd.h>

/* Set by the SIGINT/SIGTERM handler, polled by the accept loop.
 * sig_atomic_t is the standard-mandated safe type for this pattern;
 * it is not application state, so it does not violate the
 * no-globals rule. */
static volatile sig_atomic_t g_shutdown_requested = 0;

static void
handle_shutdown_signal(int signum) {
    (void)signum;
    g_shutdown_requested = 1;
}

static int
install_signal_handlers(void) {
    struct sigaction sa;
    sa.sa_handler = handle_shutdown_signal;
    sa.sa_flags = 0;
    if (sigemptyset(&sa.sa_mask) < 0) {
        return -1;
    }

    if (sigaction(SIGINT, &sa, NULL) < 0) {
        return -1;
    }
    if (sigaction(SIGTERM, &sa, NULL) < 0) {
        return -1;
    }
    return 0;
}

void
link_server_config_default(struct link_server_config *config) {
    config->host = NULL;
    config->port = LINK_PORT;
    config->backlog = LINK_BACKLOG;
}

int
link_server_run(const struct link_server_config *config) {
    if (install_signal_handlers() < 0) {
        link_log_error("failed to install signal handlers");
        return -1;
    }

    int listen_fd =
        link_socket_listen(config->host, config->port, config->backlog);
    if (listen_fd < 0) {
        return -1;
    }

    link_log_info("%s server ready (pid %d)", LINK_NAME, (int)getpid());

    while (!g_shutdown_requested) {
        int client_fd = link_socket_accept(listen_fd);
        if (client_fd < 0) {
            if (g_shutdown_requested) {
                break;
            }
            continue; /* transient accept error; keep serving */
        }

        link_log_info("accepted connection (fd %d)", client_fd);

        /* Protocol handling does not exist yet. This is the
         * placeholder seam described in server.h: once a wire
         * protocol is designed, the connection will be handed off
         * here instead of being closed immediately. */
        link_socket_close(client_fd);
    }

    link_log_info("shutting down");
    link_socket_close(listen_fd);
    return 0;
}
