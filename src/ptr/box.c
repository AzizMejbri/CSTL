#include <stl/ptr/box.h>

#include <stdlib.h>

void* _box_new(size_t chunk_size) {
  return malloc(chunk_size);
}

void _box_delete(void* b) {
  free(b);
}
