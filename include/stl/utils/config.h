#ifndef CSTL_CONFIG_H
#define CSTL_CONFIG_H

/*
 * ─────────────────────────────────────────────────────────────────────
 *  Config  —  tunable constants
 *
 *  All library knobs in one place.  Define these before including
 *  any CSTL header to override defaults.
 * ─────────────────────────────────────────────────────────────────────
 */

/* vector — growth factor (default 2.0 = double capacity on resize) */
#define CSTL_VECTOR_GROWTH_FACTOR 2.0

/* hashset — initial capacity and max load % before resize */
#define CSTL_HASHSET_DEFAULT_CAPACITY 16
#define CSTL_HASHSET_MAX_LOAD_PERCENT 75

/* logger — maximum formatted message length */
#define CSTL_LOGGER_BUFFER_MAX 1024

/* logger — ANSI colour / style codes */
#define CSTL_LOGGER_NONE ""
#define CSTL_LOGGER_BOLD "\e[1m"
#define CSTL_LOGGER_UNDERLINED "\e[4m"
#define CSTL_LOGGER_RED "\e[31m"
#define CSTL_LOGGER_GREEN "\e[32m"
#define CSTL_LOGGER_YELLOW "\e[33m"
#define CSTL_LOGGER_BLUE "\e[34m"
#define CSTL_LOGGER_PURPLE "\e[35m"
#define CSTL_LOGGER_WHITE  "\e[37m"
#define CSTL_LOGGER_RESET "\e[m"
#define CSTL_LOGGER_REDBG "\e[41m"
#define CSTL_LOGGER_PURPLEBG "\e[45m"

/* logger — prefix labels */
#define CSTL_LOGGER_ENDL "\n"
#define CSTL_LOGGER_DEBUG "[ DEBUG ] "
#define CSTL_LOGGER_WARN  "[ WARN! ] "
#define CSTL_LOGGER_INFO  "[ INFO  ] "
#define CSTL_LOGGER_SUCC  "[SUCCESS] "
#define CSTL_LOGGER_ERR   "[ERROR!!] "
#define CSTL_LOGGER_LOG   "[  LOG  ] "
#define CSTL_LOGGER_CRIT  "[CRIT!!!] "

/* option — inline storage size for struct-based Option(T) */
#define CSTL_OPTION_INLINE_SIZE 64

#endif
