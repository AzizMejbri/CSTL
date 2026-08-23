#ifndef CSTL_EITHER_H
#define CSTL_EITHER_H

#include <stddef.h>
#include <string.h>
#include <stdalign.h>
#include <stl/utils/config.h>

/*
 * ─────────────────────────────────────────────────────────────────────
 *  Either(L, R)  —  value-type, lifetime-safe Either
 *
 *  A tagged union holding one of two unrelated types.  Internally a
 *  struct { tag + aligned byte buffer }.  The value is stored inline
 *  — no heap, no dangling pointers.  Pass by value freely across
 *  function boundaries.
 *
 *  Overhead:
 *    sizeof(int) + max(sizeof(L), sizeof(R)) bytes (capped at
 *    CSTL_EITHER_INLINE_SIZE = 64 by default).  Configure by
 *    #define CSTL_EITHER_INLINE_SIZE N  before including either.h.
 *
 *  Example:
 *    Either(int, const char*) parse(const char* s) {
 *      char* end;
 *      long v = strtol(s, &end, 10);
 *      if (*end != '\0')
 *        return either_right(int, const char*, "not a number");
 *      return either_left(int, const char*, (int)v);
 *    }
 *
 *    void demo(void) {
 *      Either(int, const char*) e = parse("42");
 *      if (either_is_left(e))
 *        printf("%d\n", either_unwrap_left(int, e));
 *    }
 * ─────────────────────────────────────────────────────────────────────
 */

#ifndef CSTL_EITHER_INLINE_SIZE
#define CSTL_EITHER_INLINE_SIZE 64
#endif

typedef struct {
  int _tag;  /* 0 = Left, 1 = Right */
  _Alignas(max_align_t) char _data[CSTL_EITHER_INLINE_SIZE];
} _EitherStorage;

#define Either(L, R) _EitherStorage

#define either_left(L /* LeftType */, R /* RightType */, x /* L */) ({ \
    L _val = (x); \
    _EitherStorage _e = { ._tag = 0 }; \
    memcpy(_e._data, &_val, sizeof(L)); \
    _e; \
})

#define either_right(L /* LeftType */, R /* RightType */, x /* R */) ({ \
    R _val = (x); \
    _EitherStorage _e = { ._tag = 1 }; \
    memcpy(_e._data, &_val, sizeof(R)); \
    _e; \
})

#define either_is_left(e /* Either(L,R) */)   (!(e)._tag)
#define either_is_right(e /* Either(L,R) */)  ((e)._tag)

#define either_unwrap_left(L /* LeftType */, e /* Either(L,R) */) ({ \
    L _val; \
    memcpy(&_val, (e)._data, sizeof(L)); \
    _val; \
})

#define either_unwrap_right(R /* RightType */, e /* Either(L,R) */) ({ \
    R _val; \
    memcpy(&_val, (e)._data, sizeof(R)); \
    _val; \
})

/*
 * ─────────────────────────────────────────────────────────────────────
 *  EitherScoped(L, R)  —  pointer-based, ZERO-overhead Either
 *
 *  The value lives in a compound literal on the caller's stack.
 *  NO allocation, NO branching.  At runtime it is literally just a
 *  void* pointing to either an L or an R on the caller's stack.
 *
 *  ╔══════════════════════════════════════════════════════════════╗
 *  ║  WARNING: the pointer is ONLY valid in the function scope   ║
 *  ║  where either_scoped_left/right() *was evaluated*.  The     ║
 *  ║  compound literal dies when that stack frame is popped.     ║
 *  ╚══════════════════════════════════════════════════════════════╝
 *
 *  The caller MUST know which variant was constructed — there is
 *  no runtime tag (that would defeat zero-cost).  Use the struct-
 *  based Either(L, R) when the variant must be queried at runtime.
 *
 *  Overhead: ZERO.  Same as void*.
 *
 *  Example (safe — same scope):
 *    void *e = either_scoped_left(int, const char*, 42);
 *    // we know it's Left, so:
 *    printf("%d\n", either_scoped_unwrap_left(int, e));
 * ─────────────────────────────────────────────────────────────────────
 */

#define EitherScoped(L, R) void*

#define either_scoped_left(L /* LeftType */, R /* RightType */, x /* L */)   ((void*)(L[1]){[0] = (x)})
#define either_scoped_right(L /* LeftType */, R /* RightType */, x /* R */)  ((void*)(R[1]){[0] = (x)})
#define either_scoped_unwrap_left(L /* LeftType */, e /* EitherScoped(L,R) */)  (*(L*)(e))
#define either_scoped_unwrap_right(R /* RightType */, e /* EitherScoped(L,R) */) (*(R*)(e))

#endif
