#ifndef CSTL_ERROR_H
#define CSTL_ERROR_H


#define panic(msg) \
  fprintf(stderr, "\x1b[31m[ERROR] %s: %d: %s\x1b[m\n", __FILE__, __LINE__, (msg));\
  exit(EXIT_FAILURE);

#define panic_with_code(msg, err_code) \
  fprintf(stderr, "\x1b[31m[ERROR] %s: %d: %s\x1b[m\n", __FILE__, __LINE__, (msg));\
  exit(err_code);


#endif
