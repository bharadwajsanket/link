/*
 * client.h -- client application layer
 *
 * Mirrors server.h on the client side: owns connection setup and
 * will eventually hand the connection to the protocol layer. Kept
 * intentionally minimal for this milestone.
 */

#ifndef LINK_CLIENT_CLIENT_H
#define LINK_CLIENT_CLIENT_H

struct link_client_config {
    const char *host; /* required, no default */
    const char *port;
};

/*
 * link_client_config_default - populate a config with project
 * defaults. `host` is left NULL; the caller must set it.
 */
void link_client_config_default(struct link_client_config *config);

/*
 * link_client_run - connect to a link server and run until the
 * session ends.
 *
 * The current milestone only verifies connectivity: it connects,
 * logs success, and disconnects. This is the seam where the
 * protocol layer will attach.
 *
 * Returns 0 on success, -1 on failure.
 */
int link_client_run(const struct link_client_config *config);

#endif /* LINK_CLIENT_CLIENT_H */
