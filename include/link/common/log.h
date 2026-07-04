/*
 * log.h -- minimal leveled logging
 *
 * A single, dependency-free logging facility used by every layer of
 * the project. It writes to stderr so it never interferes with a
 * program's stdout (which is reserved for future protocol data or
 * piped output).
 */

#ifndef LINK_COMMON_LOG_H
#define LINK_COMMON_LOG_H

enum link_log_level {
    LINK_LOG_ERROR = 0,
    LINK_LOG_WARN  = 1,
    LINK_LOG_INFO  = 2,
    LINK_LOG_DEBUG = 3,
};

/*
 * link_log_set_level - set the minimum level that will be printed.
 *
 * Messages below this level are discarded. Defaults to LINK_LOG_INFO.
 */
void link_log_set_level(enum link_log_level level);

/*
 * link_log - emit a leveled, formatted log line to stderr.
 *
 * Behaves like printf(3) with an additional leading level argument.
 * Adds a timestamp and level tag; the caller's format string should
 * not include a trailing newline.
 */
void link_log(enum link_log_level level, const char *fmt, ...)
    __attribute__((format(printf, 2, 3)));

#define link_log_error(...) link_log(LINK_LOG_ERROR, __VA_ARGS__)
#define link_log_warn(...)  link_log(LINK_LOG_WARN, __VA_ARGS__)
#define link_log_info(...)  link_log(LINK_LOG_INFO, __VA_ARGS__)
#define link_log_debug(...) link_log(LINK_LOG_DEBUG, __VA_ARGS__)

#endif /* LINK_COMMON_LOG_H */
