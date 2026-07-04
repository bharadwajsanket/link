/*
 * main_linkd.c -- CLI entry point for the link server daemon
 *
 * This file is deliberately thin. Its only job is to parse
 * command-line arguments into a struct link_server_config and hand
 * off to link_server_run(). All real behavior lives in
 * link/server/server.h so it can be exercised without a CLI (tests,
 * future embedding, etc.).
 */

#include "link/common/config.h"
#include "link/common/log.h"
#include "link/server/server.h"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

static void
print_usage(const char *prog_name) {
    fprintf(stderr,
            "usage: %s [-h host] [-p port] [-v]\n"
            "  -h host   bind address (default: all interfaces)\n"
            "  -p port   listen port (default: %s)\n"
            "  -v        verbose (debug) logging\n"
            "  -V        print version and exit\n",
            prog_name, LINK_PORT);
}

int
main(int argc, char *argv[]) {
    struct link_server_config config;
    link_server_config_default(&config);

    int opt;
    while ((opt = getopt(argc, argv, "h:p:vV")) != -1) {
        switch (opt) {
        case 'h':
            config.host = optarg;
            break;
        case 'p':
            config.port = optarg;
            break;
        case 'v':
            link_log_set_level(LINK_LOG_DEBUG);
            break;
        case 'V':
            printf("%s %s\n", LINK_NAME "d", LINK_VERSION);
            return EXIT_SUCCESS;
        default:
            print_usage(argv[0]);
            return EXIT_FAILURE;
        }
    }

    if (link_server_run(&config) < 0) {
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
