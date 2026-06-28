#include <stl/collections/vector.h>

#include <stdlib.h>
#include <string.h>

#include <stl/utils/config.h>
#include <stl/utils/error.h>

void _vector_init(void** v, size_t chunk_size, size_t capacity){
  VecMetadata* metadata = malloc(chunk_size * capacity + sizeof(VecMetadata));
  metadata -> capacity = capacity;
  metadata -> chunk_size = chunk_size;
  metadata -> length = 0;
  *v = (char*)metadata + sizeof(VecMetadata);
}

void _vector_destroy(void *v){
  char* metadata = (char*)(v) - sizeof(VecMetadata);
  free(metadata);
}

size_t _vector_len(void *v){
  VecMetadata* metadata = (VecMetadata*)((char*)(v) - sizeof(VecMetadata));
  return metadata->length;
}

size_t _vector_capacity(void *v){
  VecMetadata* metadata = (VecMetadata*)((char*)(v) - sizeof(VecMetadata));
  return metadata->capacity;
}

size_t _vector_chunk_size(void *v){
  VecMetadata* metadata = (VecMetadata*)((char*)(v) - sizeof(VecMetadata));
  return metadata->chunk_size;
}

void _vector_display(void *v, display_fn printer){
  VecMetadata* metadata = (VecMetadata*)((char*)(v) - sizeof(VecMetadata));
  if (metadata->length == 0) {
    printf("[]\n");
    return;
  }
  printf("[");
  char* arr = (char*)metadata + sizeof(VecMetadata); 
  for (unsigned i = 0; i < metadata -> length - 1; i++){
    printer(arr + i * metadata -> chunk_size);
    printf(", ");
  }
  printer(arr + (metadata -> length - 1) * metadata -> chunk_size);
  printf("]\n");
}

void _vector_debug(void *v, display_fn printer){
  VecMetadata* metadata = (VecMetadata*)((char*)(v) - sizeof(VecMetadata));
  if (metadata->length == 0) {
    printf("Vector {\n\tlength: %zu,\n\tcapacity: %zu,\n\tchunk_size: %zu,\n\titems: []\n}\n",
        metadata -> length,
        metadata -> capacity,
        metadata -> chunk_size
    );
    return;
  }
  printf("Vector {\n\tlength: %zu,\n\tcapacity: %zu,\n\tchunk_size: %zu,\n\titems: [",
      metadata -> length,
      metadata -> capacity,
      metadata -> chunk_size
  );
  char* arr = (char*)metadata + sizeof(VecMetadata); 
  for (unsigned i = 0; i < metadata -> length - 1; i++){
    printer(arr + i * metadata -> chunk_size);
    printf(", ");
  }
  printer(arr + (metadata -> length - 1) * metadata -> chunk_size);
  printf("]\n}\n");
}

void _vector_push(void **v, void *el){

  VecMetadata* metadata = (VecMetadata*)((char*)(*v) - sizeof(VecMetadata));
  
  if ( metadata->length == metadata->capacity ) {
    metadata = realloc(metadata, metadata->capacity * metadata->chunk_size * CSTL_VECTOR_GROWTH_FACTOR + sizeof(VecMetadata)) ;

    if ( metadata == NULL ){
      panic("Vector Reallocation failed ..."); 
    }

    metadata->capacity *= CSTL_VECTOR_GROWTH_FACTOR;
  }
  *v = (char*)metadata + sizeof(VecMetadata);
  memcpy(
      (char*)(*v) + metadata -> length * metadata -> chunk_size,
      el,
      metadata -> chunk_size
  ); 
  metadata -> length ++;
}

void _vector_insert(void **v, void *el, size_t index){

  VecMetadata* metadata = (VecMetadata*)((char*)(*v) - sizeof(VecMetadata));
  
  if ( metadata->length == metadata->capacity ) {
    metadata = realloc(metadata, metadata->capacity * metadata->chunk_size * CSTL_VECTOR_GROWTH_FACTOR + sizeof(VecMetadata)) ;

    if ( metadata == NULL ){
      panic("Vector Reallocation failed ..."); 
    }

    metadata->capacity *= CSTL_VECTOR_GROWTH_FACTOR;
  }

  *v = (char*)metadata + sizeof(VecMetadata);
  memmove(
      (char*)(*v) + (index+1) * metadata -> chunk_size,
      (char*)(*v) + index * metadata -> chunk_size,
      (metadata -> length - index ) * metadata -> chunk_size
  ); 

  memcpy(
      (char*)(*v) + index * metadata -> chunk_size,
      el,
      metadata -> chunk_size
  ); 

  metadata -> length ++;
}

void _vector_pop(void** v, void* out){
  VecMetadata* metadata = (VecMetadata*)((char*)(*v) - sizeof(VecMetadata));

  memcpy(
      out,
      (char*)(*v) + (metadata -> length - 1) * metadata -> chunk_size,
      metadata -> chunk_size
  ); 
  metadata -> length --;
}

void _vector_remove(void** v, void* out, size_t index){
  VecMetadata* metadata = (VecMetadata*)((char*)(*v) - sizeof(VecMetadata));

  memcpy(
      out,
      (char*)(*v) + index * metadata -> chunk_size,
      metadata -> chunk_size
  ); 

  memmove(
      (char*)(*v) + index * metadata -> chunk_size,
      (char*)(*v) + (index+1) * metadata -> chunk_size,
      (metadata -> length - index ) * metadata -> chunk_size
  ); 


  metadata -> length --;
}

void _vector_pop_safe(void** v, void* out){
  VecMetadata* metadata = (VecMetadata*)((char*)(*v) - sizeof(VecMetadata));
  if (metadata->length == 0) panic("Vector is empty");
  memcpy(
      out,
      (char*)(*v) + (metadata->length - 1) * metadata->chunk_size,
      metadata->chunk_size
  );
  metadata->length--;
}

void _vector_remove_safe(void** v, void* out, size_t index){
  VecMetadata* metadata = (VecMetadata*)((char*)(*v) - sizeof(VecMetadata));
  if (index >= metadata->length) panic("Vector index out of bounds");
  memcpy(
      out,
      (char*)(*v) + index * metadata->chunk_size,
      metadata->chunk_size
  );
  memmove(
      (char*)(*v) + index * metadata->chunk_size,
      (char*)(*v) + (index + 1) * metadata->chunk_size,
      (metadata->length - index - 1) * metadata->chunk_size
  );
  metadata->length--;
}

void _vector_at(void* v, size_t index, void* out){
  VecMetadata* metadata = (VecMetadata*)((char*)(v) - sizeof(VecMetadata));
  if (index >= metadata->length) panic("Vector index out of bounds");
  memcpy(out, (char*)v + index * metadata->chunk_size, metadata->chunk_size);
}

void _vector_set(void* v, size_t index, void* el){
  VecMetadata* metadata = (VecMetadata*)((char*)(v) - sizeof(VecMetadata));
  if (index >= metadata->length) panic("Vector index out of bounds");
  memcpy((char*)v + index * metadata->chunk_size, el, metadata->chunk_size);
}

void* _vector_front(void* v){
  VecMetadata* metadata = (VecMetadata*)((char*)(v) - sizeof(VecMetadata));
  if (metadata->length == 0) panic("Vector is empty");
  return v;
}

void* _vector_back(void* v){
  VecMetadata* metadata = (VecMetadata*)((char*)(v) - sizeof(VecMetadata));
  if (metadata->length == 0) panic("Vector is empty");
  return (char*)v + (metadata->length - 1) * metadata->chunk_size;
}

void _vector_shrink_to_fit(void** v){
  VecMetadata* metadata = (VecMetadata*)((char*)(*v) - sizeof(VecMetadata));
  size_t new_capacity = metadata->length + 1;
  size_t new_size = new_capacity * metadata->chunk_size + sizeof(VecMetadata);
  metadata = realloc(metadata, new_size);
  if (metadata == NULL) panic("Vector realloc failed during shrink_to_fit");
  metadata->capacity = new_capacity;
  *v = (char*)metadata + sizeof(VecMetadata);
}

void _vector_clear(void* v){
  VecMetadata* metadata = (VecMetadata*)((char*)(v) - sizeof(VecMetadata));
  metadata->length = 0;
}

long _vector_find(void* v, void* el){
  VecMetadata* metadata = (VecMetadata*)((char*)(v) - sizeof(VecMetadata));
  for (size_t i = 0; i < metadata->length; i++){
    if (memcmp((char*)v + i * metadata->chunk_size, el, metadata->chunk_size) == 0) return i;
  }
  return -1;
}

long _vector_find_if(void* v, predicate_fn pred){
  VecMetadata* metadata = (VecMetadata*)((char*)(v) - sizeof(VecMetadata));
  for (size_t i = 0; i < metadata->length; i++){
    if (pred((char*)v + i * metadata->chunk_size)) return i;
  }
  return -1;
}

size_t _vector_count(void* v, void* el){
  VecMetadata* metadata = (VecMetadata*)((char*)(v) - sizeof(VecMetadata));
  size_t count = 0;
  for (size_t i = 0; i < metadata->length; i++){
    if (memcmp((char*)v + i * metadata->chunk_size, el, metadata->chunk_size) == 0) count++;
  }
  return count;
}

size_t _vector_count_if(void* v, predicate_fn pred){
  VecMetadata* metadata = (VecMetadata*)((char*)(v) - sizeof(VecMetadata));
  size_t count = 0;
  for (size_t i = 0; i < metadata->length; i++){
    if (pred((char*)v + i * metadata->chunk_size)) count++;
  }
  return count;
}

bool _vector_all_of(void* v, predicate_fn pred){
  VecMetadata* metadata = (VecMetadata*)((char*)(v) - sizeof(VecMetadata));
  for (size_t i = 0; i < metadata->length; i++){
    if (!pred((char*)v + i * metadata->chunk_size)) return false;
  }
  return true;
}

bool _vector_any_of(void* v, predicate_fn pred){
  VecMetadata* metadata = (VecMetadata*)((char*)(v) - sizeof(VecMetadata));
  for (size_t i = 0; i < metadata->length; i++){
    if (pred((char*)v + i * metadata->chunk_size)) return true;
  }
  return false;
}

bool _vector_none_of(void* v, predicate_fn pred){
  VecMetadata* metadata = (VecMetadata*)((char*)(v) - sizeof(VecMetadata));
  for (size_t i = 0; i < metadata->length; i++){
    if (pred((char*)v + i * metadata->chunk_size)) return false;
  }
  return true;
}

void _vector_for_each(void* v, void (*fn)(void*)){
  VecMetadata* metadata = (VecMetadata*)((char*)(v) - sizeof(VecMetadata));
  for (size_t i = 0; i < metadata->length; i++){
    fn((char*)v + i * metadata->chunk_size);
  }
}

long _vector_bin_search(void* v, void* el, cmp_fn cmp){
  VecMetadata* metadata = (VecMetadata*)((char*)(v) - sizeof(VecMetadata));
  size_t lo = 0, hi = metadata->length;
  while (lo < hi){
    size_t mid = lo + (hi - lo) / 2;
    int c = cmp((char*)v + mid * metadata->chunk_size, el);
    if (c < 0) lo = mid + 1;
    else if (c > 0) hi = mid;
    else return mid;
  }
  return -1;
}

void* _vector_copy(void* v){
  VecMetadata* metadata = (VecMetadata*)((char*)(v) - sizeof(VecMetadata));
  size_t total = metadata->capacity * metadata->chunk_size + sizeof(VecMetadata);
  char* buf = malloc(total);
  if (buf == NULL) panic("Vector copy allocation failed");
  memcpy(buf, metadata, total);
  return buf + sizeof(VecMetadata);
}

void _vector_sort(void* v, cmp_fn cmp){
  VecMetadata* metadata = (VecMetadata*)((char*)(v) - sizeof(VecMetadata));
  qsort(v, metadata->length, metadata->chunk_size, cmp);
}

void _vector_unique(void* v){
  VecMetadata* metadata = (VecMetadata*)((char*)(v) - sizeof(VecMetadata));
  if (metadata->length <= 1) return;
  size_t write = 1;
  for (size_t read = 1; read < metadata->length; read++){
    if (memcmp((char*)v + (write - 1) * metadata->chunk_size,
               (char*)v + read * metadata->chunk_size,
               metadata->chunk_size) != 0){
      if (write != read){
        memcpy((char*)v + write * metadata->chunk_size,
               (char*)v + read * metadata->chunk_size,
               metadata->chunk_size);
      }
      write++;
    }
  }
  metadata->length = write;
}

void* _vector_filter(void* v, predicate_fn pred){
  VecMetadata* metadata = (VecMetadata*)((char*)(v) - sizeof(VecMetadata));
  size_t count = 0;
  for (size_t i = 0; i < metadata->length; i++){
    if (pred((char*)v + i * metadata->chunk_size)) count++;
  }
  size_t cap = count ? count : 1;
  char* buf = malloc(cap * metadata->chunk_size + sizeof(VecMetadata));
  if (buf == NULL) panic("Vector filter allocation failed");
  VecMetadata* new_meta = (VecMetadata*)buf;
  new_meta->capacity = cap;
  new_meta->length = count;
  new_meta->chunk_size = metadata->chunk_size;
  size_t j = 0;
  for (size_t i = 0; i < metadata->length; i++){
    if (pred((char*)v + i * metadata->chunk_size)){
      memcpy(buf + sizeof(VecMetadata) + j * metadata->chunk_size,
             (char*)v + i * metadata->chunk_size,
             metadata->chunk_size);
      j++;
    }
  }
  return buf + sizeof(VecMetadata);
}

void _vector_map_shrink(void** v, void (*fn)(void*, void*), size_t new_chunk_size){
  VecMetadata* metadata = (VecMetadata*)((char*)(*v) - sizeof(VecMetadata));
  size_t old_chunk = metadata->chunk_size;
  size_t len = metadata->length;
  char* tmp = malloc(len * new_chunk_size);
  if (tmp == NULL) panic("Vector map (shrink) temp allocation failed");
  for (size_t i = 0; i < len; i++){
    fn((char*)(*v) + i * old_chunk, tmp + i * new_chunk_size);
  }
  metadata->chunk_size = new_chunk_size;
  metadata->capacity = len + 1;
  size_t new_total = (len + 1) * new_chunk_size + sizeof(VecMetadata);
  metadata = realloc(metadata, new_total);
  if (metadata == NULL) panic("Vector map (shrink) realloc failed");
  memcpy((char*)metadata + sizeof(VecMetadata), tmp, len * new_chunk_size);
  *v = (char*)metadata + sizeof(VecMetadata);
  free(tmp);
}

void _vector_map_grow(void** v, void (*fn)(void*, void*), size_t new_chunk_size){
  VecMetadata* metadata = (VecMetadata*)((char*)(*v) - sizeof(VecMetadata));
  size_t old_chunk = metadata->chunk_size;
  size_t len = metadata->length;
  char* buf = malloc(len * new_chunk_size + sizeof(VecMetadata));
  if (buf == NULL) panic("Vector map (grow) allocation failed");
  memcpy(buf, metadata, sizeof(VecMetadata));
  ((VecMetadata*)buf)->chunk_size = new_chunk_size;
  ((VecMetadata*)buf)->capacity = len;
  for (size_t i = 0; i < len; i++){
    fn((char*)(*v) + i * old_chunk, buf + sizeof(VecMetadata) + i * new_chunk_size);
  }
  free(metadata);
  *v = buf + sizeof(VecMetadata);
}

void _vector_map_equal(void** v, void (*fn)(void*, void*), size_t new_chunk_size){
  VecMetadata* metadata = (VecMetadata*)((char*)(*v) - sizeof(VecMetadata));
  size_t chunk = metadata->chunk_size;
  for (size_t i = 0; i < metadata->length; i++){
    fn((char*)(*v) + i * chunk, (char*)(*v) + i * chunk);
  }
  metadata->chunk_size = new_chunk_size;
}
