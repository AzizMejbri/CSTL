#include <stl/collections/priority_queue.h>

#include <stdlib.h>
#include <string.h>

#include <stl/utils/error.h>

static void _pq_swap(char* a, char* b, size_t sz) {
  for (size_t i = 0; i < sz; i++) {
    char t = a[i]; a[i] = b[i]; b[i] = t;
  }
}

void _pq_init(void** pq, size_t chunk_size, size_t capacity, cmp_fn cmp) {
  if (capacity == 0) capacity = 16;
  char* buf = malloc(sizeof(PQMetadata) + capacity * chunk_size);
  if (!buf) panic("PriorityQueue allocation failed");
  PQMetadata* meta = (PQMetadata*)buf;
  meta->capacity = capacity;
  meta->length = 0;
  meta->chunk_size = chunk_size;
  meta->cmp = cmp;
  *pq = buf + sizeof(PQMetadata);
}

void _pq_destroy(void* pq) {
  char* meta = (char*)pq - sizeof(PQMetadata);
  free(meta);
}

size_t _pq_len(void* pq) {
  PQMetadata* meta = (PQMetadata*)((char*)pq - sizeof(PQMetadata));
  return meta->length;
}

bool _pq_is_empty(void* pq) {
  return _pq_len(pq) == 0;
}

void _pq_push(void** pq, void* el) {
  PQMetadata* meta = (PQMetadata*)((char*)(*pq) - sizeof(PQMetadata));
  if (meta->length == meta->capacity) {
    meta->capacity *= 2;
    meta = realloc(meta, sizeof(PQMetadata) + meta->capacity * meta->chunk_size);
    if (!meta) panic("PriorityQueue realloc failed");
    *pq = (char*)meta + sizeof(PQMetadata);
  }
  char* arr = (char*)(*pq);
  size_t idx = meta->length;
  memcpy(arr + idx * meta->chunk_size, el, meta->chunk_size);
  meta->length++;
  while (idx > 0) {
    size_t parent = (idx - 1) / 2;
    if (meta->cmp(arr + parent * meta->chunk_size, arr + idx * meta->chunk_size) >= 0) break;
    _pq_swap(arr + parent * meta->chunk_size, arr + idx * meta->chunk_size, meta->chunk_size);
    idx = parent;
  }
}

void _pq_pop(void* pq, void* out) {
  PQMetadata* meta = (PQMetadata*)((char*)pq - sizeof(PQMetadata));
  if (meta->length == 0) panic("PriorityQueue is empty");
  char* arr = (char*)pq;
  memcpy(out, arr, meta->chunk_size);
  meta->length--;
  if (meta->length == 0) return;
  memcpy(arr, arr + meta->length * meta->chunk_size, meta->chunk_size);
  size_t idx = 0;
  while (1) {
    size_t largest = idx;
    size_t left = 2 * idx + 1;
    size_t right = 2 * idx + 2;
    if (left < meta->length && meta->cmp(arr + left * meta->chunk_size, arr + largest * meta->chunk_size) > 0)
      largest = left;
    if (right < meta->length && meta->cmp(arr + right * meta->chunk_size, arr + largest * meta->chunk_size) > 0)
      largest = right;
    if (largest == idx) break;
    _pq_swap(arr + idx * meta->chunk_size, arr + largest * meta->chunk_size, meta->chunk_size);
    idx = largest;
  }
}

void _pq_peek(void* pq, void* out) {
  PQMetadata* meta = (PQMetadata*)((char*)pq - sizeof(PQMetadata));
  if (meta->length == 0) panic("PriorityQueue is empty");
  memcpy(out, (char*)pq, meta->chunk_size);
}
