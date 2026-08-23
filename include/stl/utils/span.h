#ifndef CSTL_SPAN_H
#define CSTL_SPAN_H

#include <stddef.h>
#include <string.h>
#include <stl/utils/error.h>

/*
 * ─────────────────────────────────────────────────────────────────────
 *  Span(T)  —  non-owning view of contiguous memory
 *
 *  A typed pointer + length pair built on top of a concrete
 *  _SpanStorage struct.  Does NOT own the data — no allocation,
 *  no copy of elements, no destructor needed.  Pass by value
 *  freely across function boundaries.
 *
 *  Use cases:
 *    - Passing array slices without separate ptr+len arguments
 *    - Reading sub-ranges of vectors, arrays, or string buffers
 *    - Zero-overhead views into mmap'd or serialised data
 *
 *  Overhead:  sizeof(void*) + sizeof(size_t).  Zero allocation.
 *
 *  Example:
 *    int arr[] = {10, 20, 30, 40, 50};
 *    Span(int) s = span_from_array(int, arr);
 *    span_at(int, s, 2)                          = 30
 *    Span(int) head = span_first(int, s, 2);      // {10, 20}
 *    Span(int) mid  = span_subspan(int, s, 1, 3); // {20, 30, 40}
 * ─────────────────────────────────────────────────────────────────────
 */

typedef struct {
  void* data;
  size_t len;
} _SpanStorage;

#define Span(T) _SpanStorage

/* ── Construction ────────────────────────────────────────────────── */

#define span_from_parts(T /* Type */, ptr /* T* */, n /* size_t */)  ((Span(T)){ .data = (void*)(ptr), .len = (n) })

#define span_from_array(T /* Type */, arr /* T[] */)     ((Span(T)){ .data = (void*)(arr), .len = sizeof(arr) / sizeof((arr)[0]) })

#define span_from_bytes(T /* Type */, ptr /* void* */, nbytes /* size_t */) ((Span(T)){ .data = (void*)(ptr), .len = (nbytes) / sizeof(T) })

#define span_empty(T /* Type */)               ((Span(T)){ .data = NULL, .len = 0 })

/* ── Accessors ───────────────────────────────────────────────────── */

#define span_data(T /* Type */, s /* Span(T) */)             ((T*)(s).data)
#define span_len(s /* Span(T) */)                 ((s).len)

#define span_at(T /* Type */, s /* Span(T) */, idx /* size_t */)          (((T*)(s).data)[(idx)])

/* ── Sub-slicing ─────────────────────────────────────────────────── */

#define span_first(T /* Type */, s /* Span(T) */, n /* size_t */)         span_subspan(T, s, 0, n)

#define span_last(T /* Type */, s /* Span(T) */, n /* size_t */)          span_subspan(T, s, (s).len - (n), n)

#define span_subspan(T /* Type */, s /* Span(T) */, off /* size_t */, cnt /* size_t */) ({ \
    size_t _off = (off), _cnt = (cnt); \
    if (_off + _cnt > (s).len) panic("span_subspan: out of bounds"); \
    (Span(T)){ .data = (char*)(s).data + _off * sizeof(T), .len = _cnt }; \
})

/* ── Iteration helpers ───────────────────────────────────────────── */

#define span_begin(T /* Type */, s /* Span(T) */)            ((T*)(s).data)
#define span_end(T /* Type */, s /* Span(T) */)              ((T*)(s).data + (s).len)
#define span_for_each(T /* Type */, it /* T* */, s /* Span(T) */)     for (T* it = (T*)(s).data; it < (T*)(s).data + (s).len; ++it)

/* ── Conversions ─────────────────────────────────────────────────── */

#define span_as_bytes(T /* Type */, s /* Span(T) */)         ((Span(char)){ .data = (s).data, .len = (s).len * sizeof(T) })

#endif
