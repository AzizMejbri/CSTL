#ifndef CSTL_CONFIG_H
#define CSTL_CONFIG_H

/* vector configuration */ 

#define CSTL_VECTOR_GROWTH_FACTOR 2.0

/* logger configuration */

#define CSTL_LOGGER_BUFFER_MAX 1024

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

#define CSTL_LOGGER_ENDL "\n"

#define CSTL_LOGGER_DEBUG "[ DEBUG ] "
#define CSTL_LOGGER_WARN  "[ WARN! ] "
#define CSTL_LOGGER_INFO  "[ INFO  ] "
#define CSTL_LOGGER_SUCC  "[SUCCESS] "
#define CSTL_LOGGER_ERR   "[ERROR!!] "
#define CSTL_LOGGER_LOG   "[  LOG  ] "
#define CSTL_LOGGER_CRIT  "[CRIT!!!] "




#endif
