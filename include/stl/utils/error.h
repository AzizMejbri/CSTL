#ifndef CSTL_ERROR_H
#define CSTL_ERROR_H


#define panic(msg) \
  do { \
    fprintf(stderr, "\x1b[31m[ERROR] %s: %d: %s\x1b[m\n", __FILE__, __LINE__, (msg));\
    exit(EXIT_FAILURE); \
  } while(0)

#define panic_with_code(msg, err_code) \
  do { \
    fprintf(stderr, "\x1b[31m[ERROR] %s: %d: %s\x1b[m\n", __FILE__, __LINE__, (msg));\
    exit(err_code); \
  } while(0)


#endif
