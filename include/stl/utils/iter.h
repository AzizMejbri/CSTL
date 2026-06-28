#ifndef CSTL_ITER_H
#define CSTL_ITER_H

#include <stdbool.h>
#include <stddef.h>

typedef struct {
    void* state;
    bool (*next)(void* state, void* out);
    void (*reset)(void* state);
} Iter;

#define for_each(T, iter, body) \
    { \
        Iter _it = (iter); \
        T _el; \
        while (_it.next(_it.state, &_el)) { \
            body \
        } \
    }

#endif
