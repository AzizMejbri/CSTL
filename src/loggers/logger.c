#include <stl/loggers/logger.h>

#include <stdio.h>
#include <stdarg.h>

#include <stl/utils/config.h>


#define NONE       ""

#define CUSTOM_PRINT(color, type)\
do{                                                                                                               \
  va_list ap;                                                                                                     \
  va_start(ap);                                                                                                   \
  char buffer[CSTL_LOGGER_BUFFER_MAX];                                                                                        \
  int n = vsnprintf(buffer, sizeof(buffer), fmt, ap);                                                             \
  if ( n < 0 || n > sizeof(buffer)){                                                                              \
    fprintf(stderr, CSTL_LOGGER_RED CSTL_LOGGER_BOLD CSTL_LOGGER_UNDERLINED "[PRETTY ERROR] could not print message, string too long ..." CSTL_LOGGER_RESET CSTL_LOGGER_ENDL); \
    va_end(ap);                                                                                                   \
    return;                                                                                                       \
  }                                                                                                               \
  fprintf(stdout, color type CSTL_LOGGER_RESET "%s" CSTL_LOGGER_ENDL, buffer);                                                            \
  va_end(ap);                                                                                                     \
}while(0)

void debug(const char* fmt, ...){
  CUSTOM_PRINT(CSTL_LOGGER_NONE, CSTL_LOGGER_DEBUG);
}

void log_(const char* fmt, ...){
  CUSTOM_PRINT(CSTL_LOGGER_NONE, CSTL_LOGGER_LOG);
}

void info(const char* fmt, ...){
  CUSTOM_PRINT(CSTL_LOGGER_BLUE, CSTL_LOGGER_INFO);
}

void success(const char* fmt, ...){
  CUSTOM_PRINT(CSTL_LOGGER_GREEN, CSTL_LOGGER_SUCC);
}

void warn(const char* fmt, ...){
  CUSTOM_PRINT(CSTL_LOGGER_YELLOW, CSTL_LOGGER_WARN);
}

void error(const char* fmt, ...){
  CUSTOM_PRINT(CSTL_LOGGER_RED, CSTL_LOGGER_ERR);
}

void critical(const char* fmt, ...){
  CUSTOM_PRINT(CSTL_LOGGER_PURPLE, CSTL_LOGGER_CRIT);
}
