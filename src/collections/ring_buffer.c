#include <stl/collections/ring_buffer.h>

#include <stdlib.h>
#include <string.h>

#include <stl/utils/error.h>

void _ringbuffer_init(void** rb, size_t chunk_size, size_t capacity) {
  char* buf = malloc(sizeof(RingBufferMetadata) + capacity * chunk_size);
  if (!buf) panic("RingBuffer allocation failed");
  RingBufferMetadata* meta = (RingBufferMetadata*)buf;
  meta->capacity = capacity;
  meta->length = 0;
  meta->chunk_size = chunk_size;
  meta->head = 0;
  meta->tail = 0;
  *rb = buf + sizeof(RingBufferMetadata);
}

void _ringbuffer_destroy(void* rb) {
  char* meta = (char*)rb - sizeof(RingBufferMetadata);
  free(meta);
}

size_t _ringbuffer_len(void* rb) {
  RingBufferMetadata* meta = (RingBufferMetadata*)((char*)rb - sizeof(RingBufferMetadata));
  return meta->length;
}

size_t _ringbuffer_capacity(void* rb) {
  RingBufferMetadata* meta = (RingBufferMetadata*)((char*)rb - sizeof(RingBufferMetadata));
  return meta->capacity;
}

bool _ringbuffer_is_empty(void* rb) {
  return _ringbuffer_len(rb) == 0;
}

bool _ringbuffer_is_full(void* rb) {
  return _ringbuffer_len(rb) == _ringbuffer_capacity(rb);
}

void _ringbuffer_push(void** rb, void* el) {
  RingBufferMetadata* meta = (RingBufferMetadata*)((char*)(*rb) - sizeof(RingBufferMetadata));
  memcpy((char*)(*rb) + meta->tail * meta->chunk_size, el, meta->chunk_size);
  meta->tail = (meta->tail + 1) % meta->capacity;
  if (meta->length < meta->capacity) {
    meta->length++;
  } else {
    meta->head = (meta->head + 1) % meta->capacity;
  }
}

void _ringbuffer_pop(void* rb, void* out) {
  RingBufferMetadata* meta = (RingBufferMetadata*)((char*)rb - sizeof(RingBufferMetadata));
  if (meta->length == 0) panic("RingBuffer is empty");
  memcpy(out, (char*)rb + meta->head * meta->chunk_size, meta->chunk_size);
  meta->head = (meta->head + 1) % meta->capacity;
  meta->length--;
}

void _ringbuffer_peek(void* rb, void* out) {
  RingBufferMetadata* meta = (RingBufferMetadata*)((char*)rb - sizeof(RingBufferMetadata));
  if (meta->length == 0) panic("RingBuffer is empty");
  memcpy(out, (char*)rb + meta->head * meta->chunk_size, meta->chunk_size);
}
