#ifndef CSTL_LOGGER_H
#define CSTL_LOGGER_H


void debug(const char* fmt, ...);
void log_(const char* fmt, ...);
void info(const char* fmt, ...);
void warn(const char* fmt, ...);
void error(const char* fmt, ...);
void success(const char* fmt, ...);
void critical(const char* fmt, ...);


#endif
