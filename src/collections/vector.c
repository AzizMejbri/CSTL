#include <stl/collections/vector.h>

#include <stdlib.h>
#include <string.h>

#include <stl/utils/config.h>
#include <stl/utils/error.h>

void _vector_init(void** v, size_t chunk_size){
  VecMetadata* metadata = malloc(chunk_size * 10 + sizeof(VecMetadata));
  metadata -> capacity = 10;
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
    metadata = realloc(metadata, metadata->capacity * CSTL_VECTOR_GROWTH_FACTOR + sizeof(VecMetadata)) ;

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

void _vector_pop(void** v, void* out){
  VecMetadata* metadata = (VecMetadata*)((char*)(*v) - sizeof(VecMetadata));

  memcpy(
      out,
      (char*)(*v) + metadata -> length * metadata -> chunk_size,
      metadata -> chunk_size
  ); 
  metadata -> length --;
}
