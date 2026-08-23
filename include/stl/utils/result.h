#ifndef CSTL_RESULT_H
#define CSTL_RESULT_H

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdalign.h>
#include <stl/utils/config.h>

/*
 * ─────────────────────────────────────────────────────────────────────
 *  Result(T, E)  —  value-type, lifetime-safe Result  (STUB)
 *
 *  A tagged union that holds either Ok(T) or Err(E).  Modeled after
 *  Rust's Result type.  The value is stored inline — no heap
 *  allocation, no pointers to dangle.  Pass by value works freely
 *  across function boundaries.
 *
 *  Internally a struct { tag + aligned byte buffer }.  Both T and E
 *  must fit within CSTL_RESULT_INLINE_SIZE (default 64).  Configure
 *  by #define CSTL_RESULT_INLINE_SIZE N  before including result.h.
 *
 *  Overhead:
 *    sizeof(int) + max(sizeof(T), sizeof(E)) bytes on the stack.
 *
 *  ╔══════════════════════════════════════════════════════════════╗
 *  ║  NOTE: this component is currently a STUB — the header      ║
 *  ║  declares the public API but no implementation exists yet.  ║
 *  ╚══════════════════════════════════════════════════════════════╝
 *
 *  Example (once implemented):
 *    Result(int, const char*) parse_int(const char* s) {
 *      char* end;
 *      long v = strtol(s, &end, 10);
 *      if (*end != '\0')
 *        return result_err(int, const char*, "not a number");
 *      return result_ok(int, const char*, (int)v);
 *    }
 *
 *    void demo(void) {
 *      Result(int, const char*) r = parse_int("42");
 *      if (result_is_ok(r))
 *        printf("%d\n", result_unwrap(int, r));
 *    }
 * ─────────────────────────────────────────────────────────────────────
 */

#ifndef CSTL_RESULT_INLINE_SIZE
#define CSTL_RESULT_INLINE_SIZE 64
#endif

typedef struct {
  int _tag;  /* 0 = Err, 1 = Ok */
  _Alignas(max_align_t) char _data[CSTL_RESULT_INLINE_SIZE];
} _ResultStorage;

#define Result(T, E) _ResultStorage

/* public */

#define result_ok(T /* OkType */, E /* ErrType */, x /* T */) ({ \
    T _val = (x); \
    _ResultStorage _r = { ._tag = 1 }; \
    memcpy(_r._data, &_val, sizeof(T)); \
    _r; \
})

#define result_err(T /* OkType */, E /* ErrType */, e /* E */) ({ \
    E _err = (e); \
    _ResultStorage _r = { ._tag = 0 }; \
    memcpy(_r._data, &_err, sizeof(E)); \
    _r; \
})

#define result_is_ok(r /* Result(T,E) */)   ((r)._tag)
#define result_is_err(r /* Result(T,E) */)  (!(r)._tag)

#define result_unwrap(T /* OkType */, r /* Result(T,E) */) ({ \
    T _val; \
    memcpy(&_val, (r)._data, sizeof(T)); \
    _val; \
})

#define result_unwrap_err(E /* ErrType */, r /* Result(T,E) */) ({ \
    E _err; \
    memcpy(&_err, (r)._data, sizeof(E)); \
    _err; \
})

#define result_unwrap_or(T /* OkType */, r /* Result(T,E) */, def /* T */) ({ \
    _ResultStorage _r = (r); \
    _r._tag \
      ? ({ T _v; memcpy(&_v, _r._data, sizeof(T)); _v; }) \
      : (def); \
})

#define result_expect(T /* OkType */, r /* Result(T,E) */, msg /* const char* */) ({ \
    _ResultStorage _r = (r); \
    if (!_r._tag) { \
        fprintf(stderr, "\x1b[31m[PANIC] %s:%d: %s\x1b[m\n", __FILE__, __LINE__, (msg)); \
        exit(EXIT_FAILURE); \
    } \
    T _v; memcpy(&_v, _r._data, sizeof(T)); _v; \
})

/*
 * ─────────────────────────────────────────────────────────────────────
 *  ResultScoped(T, E)  —  pointer-based, ZERO-overhead Result  (STUB)
 *
 *  The value lives in a compound literal on the caller's stack.
 *  NO allocation, NO branching.  At runtime it is a tagged pointer
 *  that is either a T* (Ok) or NULL (Err).  The error value is NOT
 *  carried — use the struct-based Result(T, E) if you need to
 *  inspect the error.
 *
 *  ╔══════════════════════════════════════════════════════════════╗
 *  ║  WARNING: the pointer is ONLY valid in the function scope   ║
 *  ║  where result_scoped_ok() *was evaluated*.  The compound    ║
 *  ║  literal dies when that stack frame is popped.              ║
 *  ╚══════════════════════════════════════════════════════════════╝
 *
 *  Overhead: ZERO.  Same as raw T* / NULL.
 *
 *  Example (safe — same scope):
 *    ResultScoped(int) r = result_scoped_ok(int, 42);
 *    if (result_scoped_is_ok(r))
 *      printf("%d\n", result_scoped_unwrap(r));
 * ─────────────────────────────────────────────────────────────────────
 */

/* public */

#define ResultScoped(T, E) T*

#define result_scoped_ok(T /* OkType */, E /* ErrType */, x /* T */)     ((T*)(T[1]){[0] = (x)})
#define result_scoped_err(T /* OkType */, E /* ErrType */)       ((T*)NULL)
#define result_scoped_is_ok(opt /* ResultScoped(T,E) */)      ((opt) != NULL)
#define result_scoped_is_err(opt /* ResultScoped(T,E) */)     ((opt) == NULL)
#define result_scoped_unwrap(opt /* ResultScoped(T,E) */)     (*(opt))
#define result_scoped_unwrap_or(opt /* ResultScoped(T,E) */, def /* T */) ({ __typeof__(opt) _opt = (opt); _opt ? *_opt : (def); })


#endif
