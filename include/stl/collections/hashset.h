#ifndef CSTL_HASHSET_H
#define CSTL_HASHSET_H

#include <stddef.h>
#include <stdbool.h>

#include <stl/utils/traits.h>
#include <stl/utils/config.h>

/*
 * ─────────────────────────────────────────────────────────────────────
 *  HashSet(T)  —  open-addressing hash set
 *
 *  A hash set with open addressing and tombstone-based deletion.
 *  Stores elements by value with O(1) average insert / contains /
 *  remove.  Automatically resizes when load exceeds
 *  CSTL_HASHSET_MAX_LOAD_PERCENT (default 75%).
 *
 *  Use cases:
 *    - Duplicate detection / deduplication
 *    - Membership testing
 *    - Set operations (via for_each + manual logic)
 *
 *  Overhead:
 *    6 × size_t metadata + 1 × size_t entry_size bytes.
 *    Each bucket has a state enum (EMPTY / OCCUPIED / DELETED).
 *    Load factor kept ≤ 75% — some memory overhead for speed.
 *
 *  Customisation:
 *    Provide a hash_fn and cmp_fn via hashset_with().
 *    Default NULL uses the built-in hash and memcmp-based equality.
 *
 *  Example:
 *    HashSet(int) s = hashset_init(int);
 *    hashset_insert(int, s, 42);
 *    if (hashset_contains(int, s, 42))
 *      printf("found\n");
 *    hashset_remove(int, s, 42);
 *    hashset_destroy(s);
 * ─────────────────────────────────────────────────────────────────────
 */

/* private */

#define HashSet(T) T*

typedef enum {
  HASH_EMPTY = 0,
  HASH_OCCUPIED,
  HASH_DELETED
} HashSetEntryState;

typedef struct {
  size_t capacity;
  size_t length;
  size_t chunk_size;
  size_t entry_size;
  hash_fn hash;
  cmp_fn eq;
} HashSetMetadata;

void _hashset_init(void** v, size_t chunk_size, size_t capacity, hash_fn hash, cmp_fn eq);
void _hashset_destroy(void* v);
size_t _hashset_len(void* v);
bool _hashset_contains(void* v, void* key);
void _hashset_insert(void** v, void* key);
void _hashset_remove(void** v, void* key);
void _hashset_clear(void* v);
void _hashset_for_each(void* v, void (*fn)(void*));
void _hashset_display(void* v, display_fn printer);
void _hashset_debug(void* v, display_fn printer);

/* public */

#define hashset_init(T /* Type */) ({ T* _v; _hashset_init((void**)&_v, sizeof(T), CSTL_HASHSET_DEFAULT_CAPACITY, NULL, NULL); _v; })
#define hashset_with(T /* Type */, capacity /* size_t */, hash_fn /* hash_fn */, eq_fn /* cmp_fn */) ({ T* _v; _hashset_init((void**)&_v, sizeof(T), (capacity), (hash_fn), (eq_fn)); _v; })
#define hashset_destroy(v /* HashSet(T) */) _hashset_destroy(v)
#define hashset_insert(T /* Type */, v /* HashSet(T) */, el /* T */) _hashset_insert((void**)&v, (void*)&(T){el})
#define hashset_contains(T /* Type */, v /* HashSet(T) */, el /* T */) _hashset_contains(v, (void*)&(T){el})
#define hashset_remove(T /* Type */, v /* HashSet(T) */, el /* T */) _hashset_remove((void**)&v, (void*)&(T){el})
#define hashset_len(v /* HashSet(T) */) _hashset_len(v)
#define hashset_empty(v /* HashSet(T) */) (_hashset_len(v) == 0)
#define hashset_clear(v /* HashSet(T) */) _hashset_clear(v)
#define hashset_for_each(T /* Type */, v /* HashSet(T) */, fn /* void(*)(void*) */) _hashset_for_each(v, fn)
#define hashset_display(T /* Type */, v /* HashSet(T) */) _hashset_display(v, DISPLAY(T))
#define hashset_debug(T /* Type */, v /* HashSet(T) */) _hashset_debug(v, DISPLAY(T))

#endif
