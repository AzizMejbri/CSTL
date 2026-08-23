#ifndef CSTL_LIST_H
#define CSTL_LIST_H

#include <stddef.h>
#include <stl/utils/traits.h>


/* private */

#define List(T) ListMetaData*

typedef struct {
  size_t chunk_size;
  size_t length; 
  void* head;
  void* tail;
} ListMetaData;

typedef struct {
  void* data;
  void* next;
} ListNode;

void _list_init(void* l, size_t chunk_size);
void _list_destroy(void *l);
void _list_display(void* l, display_fn printer);
void _list_debug(void* l, display_fn printer);
void _list_push(void* l, void* el);


#endif
