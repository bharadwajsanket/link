/*
 * test_log.c -- smoke test for link/common/log
 *
 * Minimal by design: this milestone has almost no logic worth unit
 * testing yet. This exists mainly to establish where tests live and
 * how they're built, so later milestones (protocol framing, auth)
 * have a pattern to follow.
 *
 * Build and run manually:
 *   clang -std=c23 -Wall -Wextra -Wpedantic -Werror -Iinclude \
 *       tests/test_log.c src/common/log.c -o build/test_log
 *   ./build/test_log
 */

#include "link/common/log.h"

#include <stdio.h>

int
main(void) {
    link_log_set_level(LINK_LOG_DEBUG);

    link_log_error("test error message: %d", 1);
    link_log_warn("test warn message: %d", 2);
    link_log_info("test info message: %d", 3);
    link_log_debug("test debug message: %d", 4);

    printf("ok\n");
    return 0;
}
