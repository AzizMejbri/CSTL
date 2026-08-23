#ifndef CSTL_ERROR_H
#define CSTL_ERROR_H

#include <stdio.h>
#include <stdlib.h>

/*
 * ─────────────────────────────────────────────────────────────────────
 *  panic / panic_with_code  —  fatal error reporting
 *
 *  Prints a red error message with file + line to stderr, then
 *  terminates the process.  panic() exits with EXIT_FAILURE;
 *  panic_with_code() exits with a custom error code.
 *
 *  Overhead: fprintf + exit — no overhead on the happy path.
 * ─────────────────────────────────────────────────────────────────────
 */

#define panic(msg /* const char* */) \
  do { \
    fprintf(stderr, "\x1b[31m[ERROR] %s:%d: %s\x1b[m\n", __FILE__, __LINE__, (msg));\
    exit(EXIT_FAILURE); \
  } while(0)

#define panic_with_code(msg /* const char* */, err_code /* int */) \
  do { \
    fprintf(stderr, "\x1b[31m[ERROR] %s:%d: %s\x1b[m\n", __FILE__, __LINE__, (msg));\
    exit(err_code); \
  } while(0)

/*
 * ─────────────────────────────────────────────────────────────────────
 *  Error  —  zero-cost, stack-based error value
 *
 *  A simple struct holding an error code + descriptive message.
 *  No heap allocation — the message is a pointer to a string literal
 *  or static buffer.  Pass by value freely.
 *
 *  Overhead: sizeof(int) + 3 pointers (code + message + file + line).
 *  Always stack-allocated, zero allocation.
 *
 *  Example:
 *    Error err = error_new(EINVAL, "invalid argument");
 *    fprintf(stderr, "%s: %s\n", error_message(err), error_file(err));
 * ─────────────────────────────────────────────────────────────────────
 */

typedef struct {
  int code;
  const char* message;
  const char* file;
  int line;
} Error;

#define error_new(code /* int */, msg /* const char* */)        ((Error){ (code), (msg), __FILE__, __LINE__ })
#define error_code(e /* Error */)               ((e).code)
#define error_message(e /* Error */)            ((e).message)
#define error_file(e /* Error */)               ((e).file)
#define error_line(e /* Error */)               ((e).line)

/* Print an Error to stderr in the same style as panic. */
#define error_display(e /* Error */) \
    fprintf(stderr, "\x1b[31m[ERROR %d] %s:%d: %s\x1b[m\n", \
            (e).code, (e).file, (e).line, (e).message)

#define error_panic(e /* Error */) \
    fprintf(stderr, "\x1b[31m[ERROR %d] %s:%d: %s\x1b[m\n", \
            (e).code, (e).file, (e).line, (e).message); \
    exit((e).code);



#endif
