#ifndef CSTL_VECTOR_H
#define CSTL_VECTOR_H

#include <stddef.h>

#include <stl/utils/traits.h>

/* private */

#define Vector(T) T*

typedef struct {
  size_t capacity;
  size_t length;
  size_t chunk_size;
} VecMetadata;

void _vector_init(void** v, size_t chunk_size);
void _vector_destroy(void* v);
void _vector_display(void* v, display_fn printer);
void _vector_debug(void* v, display_fn printer);
void _vector_push(void** v, void *el);
void _vector_pop(void** v, void* out);
size_t _vector_len(void* v);
size_t _vector_capacity(void* v);
size_t _vector_chunk_size(void* v); 



/* public */

#define vector_init(T) ({ T* v; _vector_init((void**)&v, sizeof(T)); v; })
#define vector_destroy(v) _vector_destroy(v)
#define vector_display(T, v) _vector_display(v, DISPLAY(T))
#define vector_debug(T, v) _vector_debug(v, DISPLAY(T))
#define vector_push(T, v, el) _vector_push((void**)&v, (void*)&(T){el})
// TODO: safe bound checked version
#define vector_pop(T, v) ({ T out; _vector_pop((void**)&v, (void*)&out); out; })
#define vector_len(v) _vector_len(v)
#define vector_capacity(v) _vector_capacity(v)
#define vector_chunk_size(v) _vector_chunk_size(v)

#endif
