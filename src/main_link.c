/*
 * main_link.c -- CLI entry point for the link client
 *
 * Thin wrapper: parses arguments into a struct link_client_config
 * and hands off to link_client_run(). See main_linkd.c for the
 * matching daemon entry point and the rationale for keeping these
 * files minimal.
 */

#include "link/client/client.h"
#include "link/common/config.h"
#include "link/common/log.h"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

static void
print_usage(const char *prog_name) {
    fprintf(stderr,
            "usage: %s [-p port] [-v] host\n"
            "  -p port   server port (default: %s)\n"
            "  -v        verbose (debug) logging\n"
            "  -V        print version and exit\n",
            prog_name, LINK_PORT);
}

int
main(int argc, char *argv[]) {
    struct link_client_config config;
    link_client_config_default(&config);

    int opt;
    while ((opt = getopt(argc, argv, "p:vV")) != -1) {
        switch (opt) {
        case 'p':
            config.port = optarg;
            break;
        case 'v':
            link_log_set_level(LINK_LOG_DEBUG);
            break;
        case 'V':
            printf("%s %s\n", LINK_NAME, LINK_VERSION);
            return EXIT_SUCCESS;
        default:
            print_usage(argv[0]);
            return EXIT_FAILURE;
        }
    }

    if (optind >= argc) {
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }

    config.host = argv[optind];

    if (link_client_run(&config) < 0) {
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
