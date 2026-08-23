#ifndef CSTL_VECTOR_H
#define CSTL_VECTOR_H

#include <stddef.h>
#include <stdbool.h>

#include <stl/utils/traits.h>
#include <stl/utils/iter.h>

/*
 * ─────────────────────────────────────────────────────────────────────
 *  Vector(T)  —  contiguous dynamic array
 *
 *  A growable array of T elements stored contiguously in memory.
 *  Supports O(1) amortised push, O(1) indexing, and a rich set of
 *  algorithms: sort, unique, copy, filter, map, binary search, and
 *  predicate-based queries (all_of, any_of, none_of, count_if, ...).
 *
 *  Use cases:
 *    - Default dynamic sequence container
 *    - When cache-local iteration is important
 *    - Interfacing with C APIs that expect contiguous buffers
 *    - Stack-like push/pop (LIFO)
 *
 *  Overhead:
 *    3 × size_t metadata (capacity, length, chunk_size) per vector.
 *    Growth factor is CSTL_VECTOR_GROWTH_FACTOR (default 2.0).
 *    Elements are stored by value — no pointer indirection.
 *
 *  Safe vs unsafe:
 *    pop_unsafe / remove_unsafe — no bounds checking (fast).
 *    pop / remove               — panic on empty / out of bounds.
 *    at / set / front / back    — panic on empty / out of bounds.
 *
 *  Example:
 *    Vector(int) v = vector_init(int);
 *    for (int i = 0; i < 100; i++) vector_push(int, v, i);
 *    vector_sort(int, v, cmp_int);
 *    long idx = vector_bin_search(int, v, 42, cmp_int);
 *    printf("found at %ld\n", idx);
 *    vector_destroy(v);
 * ─────────────────────────────────────────────────────────────────────
 */

/* private */

#define Vector(T) T*

typedef struct {
  size_t capacity;
  size_t length;
  size_t chunk_size;
} VecMetadata;

void _vector_init(void** v, size_t chunk_size, size_t capacity);
void _vector_destroy(void* v);
void _vector_display(void* v, display_fn printer);
void _vector_debug(void* v, display_fn printer);
void _vector_push(void** v, void *el);
void _vector_pop(void** v, void* out);
void _vector_insert(void** v, void* el, size_t index);
void _vector_remove(void** v, void* out, size_t index);
size_t _vector_len(void* v);
size_t _vector_capacity(void* v);
size_t _vector_chunk_size(void* v);

void _vector_at(void* v, size_t index, void* out);
void _vector_set(void* v, size_t index, void* el);
void* _vector_front(void* v);
void* _vector_back(void* v);
void _vector_shrink_to_fit(void** v);
void _vector_clear(void* v);
long _vector_find(void* v, void* el);
long _vector_find_if(void* v, predicate_fn pred);
size_t _vector_count(void* v, void* el);
size_t _vector_count_if(void* v, predicate_fn pred);
bool _vector_all_of(void* v, predicate_fn pred);
bool _vector_any_of(void* v, predicate_fn pred);
bool _vector_none_of(void* v, predicate_fn pred);
void _vector_for_each(void* v, void (*fn)(void*));
long _vector_bin_search(void* v, void* el, cmp_fn cmp);
void* _vector_copy(void* v);
void _vector_sort(void* v, cmp_fn cmp);
void _vector_unique(void* v);
void* _vector_filter(void* v, predicate_fn pred);
void _vector_map_shrink(void** v, void (*fn)(void*, void*), size_t new_chunk_size);
void _vector_map_grow(void** v, void (*fn)(void*, void*), size_t new_chunk_size);
void _vector_map_equal(void** v, void (*fn)(void*, void*), size_t new_chunk_size);
void _vector_pop_safe(void** v, void* out);
void _vector_remove_safe(void** v, void* out, size_t index);


/* public */

#define vector_init(T /* Type */) ({ T* v; _vector_init((void**)&v, sizeof(T), 10); v; })
#define vector_with_capcacity(T /* Type */, capacity /* size_t */) ({ T* v; _vector_init((void**)&v, sizeof(T), (capacity)); v; })
#define vector_destroy(v /* Vector(_) */) _vector_destroy(v)
#define vector_display(T /* Type */, v /* Vector(T) */) _vector_display(v, DISPLAY(T))
#define vector_debug(T /* Type */, v /* Vector(T) */ ) _vector_debug(v, DISPLAY(T))
#define vector_len(v) _vector_len(v)
#define vector_capacity(v) _vector_capacity(v)
#define vector_chunk_size(v) _vector_chunk_size(v)
#define vector_push(T, v, el) _vector_push((void**)&v, (void*)&(T){el})
#define vector_pop_unsafe(T, v) ({ T out; _vector_pop((void**)&v, (void*)&out); out; })
#define vector_pop(T, v) ({ T _out; _vector_pop_safe((void**)&v, (void*)&_out); _out; })
#define vector_insert(T, v, el, idx) _vector_insert((void**)&v, (void*)&(T){el}, idx)
#define vector_remove_unsafe(T, v, idx) ({T out; _vector_remove((void**)&v, (void*)&out, idx); out; })
#define vector_remove(T, v, idx) ({ T _out; _vector_remove_safe((void**)&v, (void*)&_out, idx); _out; })
#define vector_empty(v) (_vector_len(v) == 0)
#define vector_at(T, v, idx) ({ T _out; _vector_at(v, idx, &_out); _out; })
#define vector_set(T, v, el, idx) _vector_set(v, idx, (void*)&(T){el})
#define vector_front(T, v) ((T*)_vector_front(v))
#define vector_back(T, v) ((T*)_vector_back(v))
#define vector_shrink_to_fit(v) _vector_shrink_to_fit((void**)&v)
#define vector_clear(v) _vector_clear(v)
#define vector_find(T, v, val) _vector_find(v, (void*)&(T){val})
#define vector_find_if(T, v, pred) _vector_find_if(v, pred)
#define vector_count(T, v, el) _vector_count(v, (void*)&(T){el})
#define vector_count_if(T, v, el, pred) _vector_count_if(v, pred)
#define vector_all_of(T, v, el, pred) _vector_all_of(v, pred)
#define vector_any_of(T, v, el, pred) _vector_any_of(v, pred)
#define vector_none_of(T, v, el, pred) _vector_none_of(v, pred)
#define vector_for_each(T, v, fn) _vector_for_each(v, fn)
#define vector_bin_search(T, v, val, cmp) _vector_bin_search(v, (void*)&(T){val}, cmp)
#define vector_copy(v) _vector_copy(v)
#define vector_sort(T, v, cmp) _vector_sort(v, cmp)
#define vector_unique(T, v) _vector_unique(v)
#define vector_filter(T, v, pred) ((T*)_vector_filter(v, pred))
#define vector_map(T, U, v, fn) ({ \
    if (sizeof(T) > sizeof(U)) { \
        _vector_map_shrink((void**)&v, fn, sizeof(U)); \
    } else if (sizeof(T) < sizeof(U)) { \
        _vector_map_grow((void**)&v, fn, sizeof(U)); \
    } else { \
        _vector_map_equal((void**)&v, fn, sizeof(U)); \
    } \
    (U*)v; \
})

#endif
