/*
 * config.h -- centralized compile-time configuration
 *
 * Every magic number in the project should live here, not scattered
 * through the source tree. If a future module needs a tunable value,
 * add it here first and reference the macro everywhere else.
 */

#ifndef LINK_COMMON_CONFIG_H
#define LINK_COMMON_CONFIG_H

/* Project identity */
#define LINK_NAME    "link"
#define LINK_VERSION "0.1.0-dev"

/* Networking defaults.
 *
 * LINK_PORT is a placeholder in the unassigned/private range. It will
 * likely change once the protocol is registered, but every piece of
 * code should reference this macro rather than hardcoding a port. */
#define LINK_PORT           "7722"
#define LINK_BACKLOG        16
#define LINK_MAX_CONNECTIONS 64

/* Buffer sizing. Kept small deliberately: the project targets
 * Raspberry-Pi-class hardware, and oversized static buffers are a
 * common source of both memory waste and stack-overflow bugs. */
#define LINK_IO_BUFFER_SIZE 4096

/* Path defaults. These are placeholders for the future configuration
 * file loader; they are not yet read from disk. */
#define LINK_DEFAULT_CONFIG_PATH "/etc/link/link.conf"

#endif /* LINK_COMMON_CONFIG_H */
