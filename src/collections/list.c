#include <stl/collections/list.h>

#include <stdlib.h>
#include <string.h>

void _list_init(void *l, size_t chunk_size){
  ListMetaData* metadata = (ListMetaData*)l;
  metadata->chunk_size = chunk_size;
  metadata->length = 0;
  metadata->head = metadata->tail = NULL;
}

void _list_push(void *l, void *el){
  ListMetaData* metadata = (ListMetaData*)l;
  char _null[sizeof(void*)] = {0};
  if (metadata->length == 0){
    metadata->head = metadata->tail = malloc(metadata->chunk_size + sizeof(void*));
    memcpy(metadata->head, el, metadata->chunk_size);
    memcpy(metadata->head + sizeof(ListMetaData) - sizeof(void*), _null, sizeof(void*));
    return ;
  }
  
}
