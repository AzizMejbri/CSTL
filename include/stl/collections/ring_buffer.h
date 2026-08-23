#ifndef CSTL_RING_BUFFER_H
#define CSTL_RING_BUFFER_H

#include <stddef.h>
#include <stdbool.h>

/*
 * ─────────────────────────────────────────────────────────────────────
 *  RingBuffer(T)  —  fixed-capacity FIFO  (STUB)
 *
 *  A fixed-capacity circular buffer.  push() overwrites the oldest
 *  element when full (the buffer is always "full" after capacity
 *  items have been pushed).  pop() removes from the front.
 *
 *  Use cases:
 *    - Bounded FIFO queues
 *    - Sliding window / streaming data
 *    - Producer-consumer with fixed memory
 *
 *  Overhead:
 *    5 × size_t metadata + capacity × sizeof(T) storage, allocated
 *    once at init.  No dynamic resizing.
 *
 *  ╔══════════════════════════════════════════════════════════════╗
 *  ║  NOTE: this component is currently a STUB — the header      ║
 *  ║  declares the public API but no implementation exists yet.  ║
 *  ╚══════════════════════════════════════════════════════════════╝
 *
 *  Example (once implemented):
 *    RingBuffer(int) rb = ringbuffer_init(int, 4);
 *    ringbuffer_push(int, rb, 1);
 *    ringbuffer_push(int, rb, 2);
 *    int x = ringbuffer_pop(int, rb);  // 1
 *    ringbuffer_destroy(rb);
 * ─────────────────────────────────────────────────────────────────────
 */

/* private */

typedef struct {
  size_t capacity;
  size_t length;
  size_t chunk_size;
  size_t head;
  size_t tail;
} RingBufferMetadata;

#define RingBuffer(T) void*

void _ringbuffer_init(void** rb, size_t chunk_size, size_t capacity);
void _ringbuffer_destroy(void* rb);
size_t _ringbuffer_len(void* rb);
size_t _ringbuffer_capacity(void* rb);
bool _ringbuffer_is_empty(void* rb);
bool _ringbuffer_is_full(void* rb);
void _ringbuffer_push(void** rb, void* el);
void _ringbuffer_pop(void* rb, void* out);
void _ringbuffer_peek(void* rb, void* out);

/* public */

#define ringbuffer_init(T /* Type */, cap /* size_t */)          ({ void* _rb; _ringbuffer_init(&_rb, sizeof(T), (cap)); _rb; })
#define ringbuffer_destroy(rb /* RingBuffer(T) */)           _ringbuffer_destroy(rb)
#define ringbuffer_push(T /* Type */, rb /* RingBuffer(T) */, el /* T */)       _ringbuffer_push((void**)&rb, (void*)&(T){el})
#define ringbuffer_pop(T /* Type */, rb /* RingBuffer(T) */)            ({ T _out; _ringbuffer_pop(rb, &_out); _out; })
#define ringbuffer_peek(T /* Type */, rb /* RingBuffer(T) */)           ({ T _out; _ringbuffer_peek(rb, &_out); _out; })
#define ringbuffer_len(rb /* RingBuffer(T) */)               _ringbuffer_len(rb)
#define ringbuffer_capacity(rb /* RingBuffer(T) */)          _ringbuffer_capacity(rb)
#define ringbuffer_is_empty(rb /* RingBuffer(T) */)          _ringbuffer_is_empty(rb)
#define ringbuffer_is_full(rb /* RingBuffer(T) */)           _ringbuffer_is_full(rb)

#endif
