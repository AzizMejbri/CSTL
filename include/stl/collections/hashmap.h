#ifndef CSTL_HASHMAP_H
#define CSTL_HASHMAP_H

#include <stddef.h>
#include <stdbool.h>

#include <stl/utils/traits.h>
#include <stl/utils/config.h>

/*
 * ─────────────────────────────────────────────────────────────────────
 *  HashMap(K, V)  —  open-addressing hash map
 *
 *  A hash map from K to V using the same open-addressing scheme as
 *  HashSet.  Each bucket stores both a key and a value.  Automatically
 *  resizes when load exceeds CSTL_HASHSET_MAX_LOAD_PERCENT (default
 *  75%).
 *
 *  Use cases:
 *    - Key-value associations
 *    - Caches / lookup tables
 *    - Symbol tables
 *
 *  Overhead:
 *    6 × size_t metadata + 2 × size_t key/val sizes.
 *    Each bucket has a state enum (EMPTY / OCCUPIED / DELETED) followed
 *    by the key and value bytes.
 *
 *  Customisation:
 *    Provide a hash_fn and cmp_fn via hashmap_with().
 *    Default NULL uses the built-in FNV-1a hash and memcmp-based
 *    equality on the key bytes.
 *
 *  Example:
 *    HashMap(int, double) m = hashmap_init(int, double);
 *    hashmap_insert(int, double, m, 1, 3.14);
 *    double v = hashmap_get(int, double, m, 1);
 *    hashmap_destroy(m);
 * ─────────────────────────────────────────────────────────────────────
 */

/* private */

typedef struct {
  size_t capacity;
  size_t length;
  size_t key_size;
  size_t val_size;
  size_t entry_size;
  hash_fn hash;
  cmp_fn eq;
} HashMapMetadata;

#define HashMap(K, V) void*

void _hashmap_init(void** m, size_t ks, size_t vs, size_t cap, hash_fn h, cmp_fn eq);
void _hashmap_destroy(void* m);
size_t _hashmap_len(void* m);
bool _hashmap_contains(void* m, void* key);
void _hashmap_insert(void** m, void* key, void* val);
void _hashmap_get(void* m, void* key, void* out);
void _hashmap_remove(void** m, void* key);
void _hashmap_clear(void* m);
void _hashmap_for_each(void* m, void (*fn)(void*, void*));
void _hashmap_display(void* m, display_fn k_print, display_fn v_print);
void _hashmap_debug(void* m, display_fn k_print, display_fn v_print);

/* public */

#define hashmap_init(K /* KeyType */, V /* ValType */)                    ({ void* _m; _hashmap_init(&_m, sizeof(K), sizeof(V), CSTL_HASHSET_DEFAULT_CAPACITY, NULL, NULL); _m; })
#define hashmap_with(K /* KeyType */, V /* ValType */, cap /* size_t */, h /* hash_fn */, eq /* cmp_fn */)        ({ void* _m; _hashmap_init(&_m, sizeof(K), sizeof(V), cap, h, eq); _m; })
#define hashmap_destroy(m /* HashMap(K,V) */)                    _hashmap_destroy(m)
#define hashmap_empty(m /* HashMap(K,V) */)                      (_hashmap_len(m) == 0)
#define hashmap_insert(K /* KeyType */, V /* ValType */, m /* HashMap(K,V) */, k /* K */, v /* V */)         _hashmap_insert((void**)&m, (void*)&(K){k}, (void*)&(V){v})
#define hashmap_get(K /* KeyType */, V /* ValType */, m /* HashMap(K,V) */, k /* K */)               ({ V _out; _hashmap_get(m, (void*)&(K){k}, &_out); _out; })
#define hashmap_contains(K /* KeyType */, m /* HashMap(K,V) */, k /* K */)             _hashmap_contains(m, (void*)&(K){k})
#define hashmap_remove(K /* KeyType */, m /* HashMap(K,V) */, k /* K */)               _hashmap_remove((void**)&m, (void*)&(K){k})
#define hashmap_len(m /* HashMap(K,V) */)                        _hashmap_len(m)
#define hashmap_clear(m /* HashMap(K,V) */)                      _hashmap_clear(m)
#define hashmap_for_each(K /* KeyType */, V /* ValType */, m /* HashMap(K,V) */, fn /* void(*)(void*,void*) */)         _hashmap_for_each(m, fn)
#define hashmap_display(K /* KeyType */, V /* ValType */, m /* HashMap(K,V) */)              _hashmap_display(m, DISPLAY(K), DISPLAY(V))
#define hashmap_debug(K /* KeyType */, V /* ValType */, m /* HashMap(K,V) */)                _hashmap_debug(m, DISPLAY(K), DISPLAY(V))

#endif
