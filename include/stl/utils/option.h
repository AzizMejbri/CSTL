#ifndef CSTL_OPTION_H
#define CSTL_OPTION_H

#include <stddef.h>
#include <string.h>
#include <stdalign.h>
#include <stl/utils/config.h>

/*
 * ─────────────────────────────────────────────────────────────────────
 *  Option(T)  —  value-type, lifetime-safe Option
 *
 *  Internally a struct { tag + aligned byte buffer }.  The value is
 *  stored inline — no heap allocation, no pointers to dangle.
 *  Pass by value works freely across function boundaries.
 *
 *  Overhead:
 *    sizeof(int) + sizeof(T) bytes on the stack (capped at
 *    CSTL_OPTION_INLINE_SIZE = 64 by default).  Configure by
 *    #define CSTL_OPTION_INLINE_SIZE N  before including option.h.
 *
 *  Example:
 *    Option(int) divide(int a, int b) {
 *      if (b == 0) return option_none(int);
 *      return option_some(int, a / b);
 *    }
 *
 *    void demo(void) {
 *      Option(int) r = divide(10, 3);
 *      if (option_is_some(r))
 *        printf("%d\n", option_unwrap(int, r));
 *    }
 * ─────────────────────────────────────────────────────────────────────
 */
typedef struct {
  int _tag;
  _Alignas(max_align_t) char _data[CSTL_OPTION_INLINE_SIZE];
} _OptionStorage;

#define Option(T) _OptionStorage

#define option_some(T /* Type */, x /* T */) ({ \
    T _val = (x); \
    _OptionStorage _s = { ._tag = 1 }; \
    memcpy(_s._data, &_val, sizeof(T)); \
    _s; \
})

#define option_none(T /* Type */) ((_OptionStorage){ ._tag = 0 })

#define option_is_some(opt /* Option(T) */)  ((opt)._tag)
#define option_is_none(opt /* Option(T) */)  (!(opt)._tag)

#define option_unwrap(T /* Type */, opt /* Option(T) */) ({ \
    T _val; \
    memcpy(&_val, (opt)._data, sizeof(T)); \
    _val; \
})

#define option_unwrap_or(T /* Type */, opt /* Option(T) */, def /* T */) ({ \
    _OptionStorage _opt = (opt); \
    _opt._tag \
      ? ({ T _v; memcpy(&_v, _opt._data, sizeof(T)); _v; }) \
      : (def); \
})

/*
 * ─────────────────────────────────────────────────────────────────────
 *  OptionScoped(T)  —  pointer-based, ZERO-overhead Option
 *
 *  The value lives in a compound literal on the caller's stack.
 *  NO allocation, NO branching.  At runtime it is literally just a
 *  nullable T* — the same codegen as writing T* and NULL by hand.
 *
 *  ╔══════════════════════════════════════════════════════════════╗
 *  ║  WARNING: the pointer is ONLY valid in the function scope   ║
 *  ║  where option_scoped_some() *was evaluated*.  The compound  ║
 *  ║  literal dies when that stack frame is popped.              ║
 *  ╚══════════════════════════════════════════════════════════════╝
 *
 *  Safe use cases:
 *    - Hot inner loops (every cycle matters)
 *    - Passing optional values to callees within the same frame
 *    - Interfacing with raw-pointer APIs where NULL means absent
 *
 *  DO NOT use when:
 *    - Returning an option from a function         → dangling pointer
 *    - Storing into an out-parameter               → dangling pointer
 *    - Keeping past the current { } block          → dangling pointer
 *
 *  Overhead: ZERO.  Same as raw T* / NULL.
 *
 *  Example (safe — same scope):
 *    void process(void) {
 *      OptionScoped(int) x = option_scoped_some(int, 42);
 *      helper(x);   // fine: helper runs inside this stack frame
 *    }
 *
 *  Example (UB):
 *    OptionScoped(int) bad(void) {
 *      return option_scoped_some(int, 42);  // compound literal dies at '}'
 *    }
 * ─────────────────────────────────────────────────────────────────────
 */

#define OptionScoped(T) T*

#define option_scoped_some(T /* Type */, x /* T */)             ((T*)(T[1]){[0] = (x)})
#define option_scoped_none(T /* Type */)                ((T*)NULL)
#define option_scoped_is_some(opt /* OptionScoped(T) */)           ((opt) != NULL)
#define option_scoped_is_none(opt /* OptionScoped(T) */)           ((opt) == NULL)
#define option_scoped_unwrap(T /* Type */, opt /* OptionScoped(T) */)         (*(opt))
#define option_scoped_unwrap_or(T /* Type */, opt /* OptionScoped(T) */, def /* T */) ({ T* _opt = (opt); _opt ? *_opt : (def); })

#endif
