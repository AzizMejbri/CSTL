#ifndef CSTL_BOX_H
#define CSTL_BOX_H

#include <stddef.h>

/*
 * ─────────────────────────────────────────────────────────────────────
 *  Box(T)  —  heap-allocated single value  (STUB)
 *
 *  The simplest smart pointer: allocates a T on the heap and gives
 *  you an owning T* pointer.  box_delete frees it.  No reference
 *  counting, no sharing — exclusive ownership.
 *
 *  Use cases:
 *    - Storing large values on the heap
 *    - Erasing the size of a type (sized by pointer)
 *    - Owning data across opaque API boundaries
 *
 *  Overhead:
 *    1 × malloc(sizeof(T)) + 1 × free().
 *    box_deref is just a pointer dereference — zero overhead after
 *    the initial allocation.
 *
 *  ╔══════════════════════════════════════════════════════════════╗
 *  ║  NOTE: this component is currently a STUB — the header      ║
 *  ║  declares the public API but no implementation exists yet.  ║
 *  ╚══════════════════════════════════════════════════════════════╝
 *
 *  Example (once implemented):
 *    Box(int) b = box_new(int, 42);
 *    printf("%d\n", box_deref(int, b));
 *    box_delete(b);
 * ─────────────────────────────────────────────────────────────────────
 */

/* private */

#define Box(T) T*

void* _box_new(size_t chunk_size);
void _box_delete(void* b);

/* public */

#define box_new(T /* Type */, val /* T */)                  ({ T* _b = (T*)_box_new(sizeof(T)); *_b = (val); _b; })
#define box_delete(b /* Box(T) */)                    _box_delete(b)
#define box_deref(T /* Type */, b /* Box(T) */)                  (*(T*)(b))

#endif
