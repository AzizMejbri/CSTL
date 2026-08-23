#ifndef CSTL_PRIORITY_QUEUE_H
#define CSTL_PRIORITY_QUEUE_H

#include <stddef.h>
#include <stdbool.h>

#include <stl/utils/traits.h>

/*
 * ─────────────────────────────────────────────────────────────────────
 *  PriorityQueue(T)  —  binary heap  (STUB)
 *
 *  A max-heap priority queue.  The element with the highest value
 *  (as determined by cmp_fn) is always at the top via peek()/pop().
 *
 *  Use cases:
 *    - Task scheduling by priority
 *    - Dijkstra / A* open sets
 *    - Rolling medians (with a min-heap + max-heap pair)
 *
 *  Overhead:
 *    3 × size_t metadata + underlying dynamic array.
 *    push / pop are O(log n), peek is O(1).
 *
 *  ╔══════════════════════════════════════════════════════════════╗
 *  ║  NOTE: this component is currently a STUB — the header      ║
 *  ║  declares the public API but no implementation exists yet.  ║
 *  ╚══════════════════════════════════════════════════════════════╝
 *
 *  Example (once implemented):
 *    PriorityQueue(int) pq = priority_queue_init(int, 16, cmp_int);
 *    priority_queue_push(int, pq, 3);
 *    priority_queue_push(int, pq, 1);
 *    priority_queue_push(int, pq, 2);
 *    int top = priority_queue_pop(int, pq);  // 3
 *    priority_queue_destroy(pq);
 * ─────────────────────────────────────────────────────────────────────
 */

/* private */

typedef struct {
  size_t capacity;
  size_t length;
  size_t chunk_size;
  cmp_fn cmp;
} PQMetadata;

#define PriorityQueue(T) void*

void _pq_init(void** pq, size_t chunk_size, size_t capacity, cmp_fn cmp);
void _pq_destroy(void* pq);
size_t _pq_len(void* pq);
bool _pq_is_empty(void* pq);
void _pq_push(void** pq, void* el);
void _pq_pop(void* pq, void* out);
void _pq_peek(void* pq, void* out);

/* public */

#define priority_queue_init(T /* Type */, cap /* size_t */, cmp /* cmp_fn */) ({ void* _pq; _pq_init(&_pq, sizeof(T), (cap), (cmp)); _pq; })
#define priority_queue_destroy(pq /* PriorityQueue(T) */)        _pq_destroy(pq)
#define priority_queue_push(T /* Type */, pq /* PriorityQueue(T) */, el /* T */)    _pq_push((void**)&pq, (void*)&(T){el})
#define priority_queue_pop(T /* Type */, pq /* PriorityQueue(T) */)         ({ T _out; _pq_pop(pq, &_out); _out; })
#define priority_queue_peek(T /* Type */, pq /* PriorityQueue(T) */)        ({ T _out; _pq_peek(pq, &_out); _out; })
#define priority_queue_len(pq /* PriorityQueue(T) */)            _pq_len(pq)
#define priority_queue_is_empty(pq /* PriorityQueue(T) */)       _pq_is_empty(pq)

#endif
