#include <stl/collections/vector.h>
#include <stl/loggers/logger.h>


#include <stdio.h>

int main(){
  Vector(int) v = vector_init(int);
 
  for(unsigned i = 0; i < 10; i++)
    v[i] = i;

  vector_debug(int, v); fflush(stdout);

  debug("vector.len = %zu", vector_len(v)); fflush(stdout);
  debug("vector.capacity = %zu", vector_capacity(v)); fflush(stdout);

  vector_push(int, v, 1);
  vector_push(int, v, 2);
  vector_push(int, v, 3);

  debug("vector.len = %zu", vector_len(v));
  debug("vector.capacity = %zu", vector_capacity(v));


  vector_debug(int, v); fflush(stdout);

  int out = vector_pop(int, v);
  debug("out = %d", out);
  vector_debug(int, v); fflush(stdout);

  vector_destroy(v);

  return 0;
}
