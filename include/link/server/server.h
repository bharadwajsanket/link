/*
 * server.h -- server application layer
 *
 * This is the layer that owns the daemon's lifecycle: it opens a
 * listening socket via the network layer, accepts connections, and
 * will eventually hand each connection off to the (not yet written)
 * protocol layer. It knows nothing about socket internals or
 * getaddrinfo(3); that belongs to link/net.
 */

#ifndef LINK_SERVER_SERVER_H
#define LINK_SERVER_SERVER_H

struct link_server_config {
    const char *host; /* NULL to bind all interfaces */
    const char *port;
    int backlog;
};

/*
 * link_server_config_default - populate a config with the project's
 * default settings (see link/common/config.h).
 */
void link_server_config_default(struct link_server_config *config);

/*
 * link_server_run - run the server until interrupted.
 *
 * Binds and listens per `config`, then loops accepting connections.
 * The current milestone does not yet process client traffic beyond
 * accepting and immediately closing each connection; this is the
 * seam where the protocol layer will attach.
 *
 * Returns 0 on a clean shutdown, or -1 on a fatal startup error.
 */
int link_server_run(const struct link_server_config *config);

#endif /* LINK_SERVER_SERVER_H */
