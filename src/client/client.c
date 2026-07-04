/*
 * client.c -- see include/link/client/client.h
 */

#include "link/client/client.h"

#include "link/common/config.h"
#include "link/common/log.h"
#include "link/net/socket.h"

#include <stddef.h>

void
link_client_config_default(struct link_client_config *config) {
    config->host = NULL;
    config->port = LINK_PORT;
}

int
link_client_run(const struct link_client_config *config) {
    if (config->host == NULL) {
        link_log_error("no host specified");
        return -1;
    }

    int fd = link_socket_connect(config->host, config->port);
    if (fd < 0) {
        return -1;
    }

    link_log_info("connected to %s:%s", config->host, config->port);

    /* No protocol yet; this milestone only proves connectivity. */
    link_socket_close(fd);
    return 0;
}
