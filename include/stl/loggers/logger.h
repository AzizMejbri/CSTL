#ifndef CSTL_LOGGER_H
#define CSTL_LOGGER_H

/*
 * ─────────────────────────────────────────────────────────────────────
 *  Logger  —  colourised printf-style logging
 *
 *  Seven log levels, each with a distinct colour and prefix label.
 *  Uses printf-style format strings.  All output goes to stdout.
 *  Messages longer than CSTL_LOGGER_BUFFER_MAX (default 1024) are
 *  silently dropped with an error to stderr.
 *
 *  Levels (colour / label):
 *    debug    —  none       [ DEBUG ]
 *    log_     —  none       [  LOG  ]
 *    info     —  blue       [ INFO  ]
 *    success  —  green      [SUCCESS]
 *    warn     —  yellow     [ WARN! ]
 *    error    —  red        [ERROR!!]
 *    critical —  purple     [CRIT!!!]
 *
 *  Overhead:
 *    vsnprintf into a fixed stack buffer per call.
 *    No heap allocation.
 *
 *  Example:
 *    debug("hello %s", "world");
 *    info("x = %d", 42);
 *    error("something broke: %s", strerror(errno));
 * ─────────────────────────────────────────────────────────────────────
 */

void debug(const char* fmt, ...);
void log_(const char* fmt, ...);
void info(const char* fmt, ...);
void warn(const char* fmt, ...);
void error(const char* fmt, ...);
void success(const char* fmt, ...);
void critical(const char* fmt, ...);

#endif
