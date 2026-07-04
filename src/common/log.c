/*
 * log.c -- see include/link/common/log.h
 */

#include "link/common/log.h"

#include <stdarg.h>
#include <stdio.h>
#include <time.h>

/* Process-wide log level. Not a "business logic" global, just a
 * knob for output verbosity, so it is acceptable under the
 * project's no-globals rule. */
static enum link_log_level g_log_level = LINK_LOG_INFO;

static const char *
level_tag(enum link_log_level level) {
    switch (level) {
    case LINK_LOG_ERROR:
        return "error";
    case LINK_LOG_WARN:
        return "warn";
    case LINK_LOG_INFO:
        return "info";
    case LINK_LOG_DEBUG:
        return "debug";
    default:
        return "?";
    }
}

void
link_log_set_level(enum link_log_level level) {
    g_log_level = level;
}

void
link_log(enum link_log_level level, const char *fmt, ...) {
    if (level > g_log_level) {
        return;
    }

    char timebuf[32];
    time_t now = time(NULL);
    struct tm tm_result;
    struct tm *tm_info = localtime_r(&now, &tm_result);

    if (tm_info != NULL) {
        strftime(timebuf, sizeof(timebuf), "%Y-%m-%d %H:%M:%S", tm_info);
    } else {
        timebuf[0] = '\0';
    }

    fprintf(stderr, "%s [%s] ", timebuf, level_tag(level));

    va_list args;
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);

    fputc('\n', stderr);
}
