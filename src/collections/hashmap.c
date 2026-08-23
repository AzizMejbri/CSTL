#include <stl/collections/hashmap.h>

#include <stdlib.h>
#include <string.h>

#include <stl/utils/error.h>

enum {
  HASH_EMPTY = 0,
  HASH_OCCUPIED,
  HASH_DELETED
};

static size_t _hashmap_hash_key(HashMapMetadata* meta, const void* key) {
  if (meta->hash) {
    return meta->hash(key, meta->key_size);
  }
  const unsigned char* p = (const unsigned char*)key;
  size_t h = 14695981039346656037ULL;
  for (size_t i = 0; i < meta->key_size; i++) {
    h ^= p[i];
    h *= 1099511628211ULL;
  }
  return h;
}

static bool _hashmap_keys_equal(HashMapMetadata* meta, const void* a, const void* b) {
  if (meta->eq) {
    return meta->eq(a, b) == 0;
  }
  return memcmp(a, b, meta->key_size) == 0;
}

static void _hashmap_resize(void** m, size_t new_capacity) {
  HashMapMetadata* old_meta = (HashMapMetadata*)((char*)(*m) - sizeof(HashMapMetadata));
  size_t key_size = old_meta->key_size;
  size_t val_size = old_meta->val_size;
  size_t entry_size = old_meta->entry_size;

  char* new_buf = malloc(sizeof(HashMapMetadata) + new_capacity * entry_size);
  if (!new_buf) panic("HashMap resize allocation failed");

  HashMapMetadata* new_meta = (HashMapMetadata*)new_buf;
  memcpy(new_meta, old_meta, sizeof(HashMapMetadata));
  new_meta->capacity = new_capacity;
  new_meta->length = 0;

  memset(new_buf + sizeof(HashMapMetadata), 0, new_capacity * entry_size);

  char* new_entries = new_buf + sizeof(HashMapMetadata);
  char* old_entries = (char*)(*m);

  for (size_t i = 0; i < old_meta->capacity; i++) {
    unsigned char* old_state = (unsigned char*)(old_entries + i * entry_size);
    if (*old_state == HASH_OCCUPIED) {
      void* old_key = old_entries + i * entry_size + 1;
      void* old_val = old_entries + i * entry_size + 1 + key_size;
      size_t h = _hashmap_hash_key(new_meta, old_key) % new_capacity;
      for (size_t j = 0; j < new_capacity; j++) {
        size_t idx = (h + j) % new_capacity;
        unsigned char* s = (unsigned char*)(new_entries + idx * entry_size);
        if (*s != HASH_OCCUPIED) {
          *s = HASH_OCCUPIED;
          memcpy(new_entries + idx * entry_size + 1, old_key, key_size);
          memcpy(new_entries + idx * entry_size + 1 + key_size, old_val, val_size);
          new_meta->length++;
          break;
        }
      }
    }
  }

  free(old_meta);
  *m = new_entries;
}

void _hashmap_init(void** m, size_t ks, size_t vs, size_t cap, hash_fn h, cmp_fn eq) {
  if (cap == 0) cap = CSTL_HASHSET_DEFAULT_CAPACITY;
  size_t entry_size = 1 + ks + vs;
  char* buf = malloc(sizeof(HashMapMetadata) + cap * entry_size);
  if (!buf) panic("HashMap allocation failed");

  HashMapMetadata* meta = (HashMapMetadata*)buf;
  meta->capacity = cap;
  meta->length = 0;
  meta->key_size = ks;
  meta->val_size = vs;
  meta->entry_size = entry_size;
  meta->hash = h;
  meta->eq = eq;

  memset(buf + sizeof(HashMapMetadata), 0, cap * entry_size);
  *m = buf + sizeof(HashMapMetadata);
}

void _hashmap_destroy(void* m) {
  char* meta = (char*)m - sizeof(HashMapMetadata);
  free(meta);
}

size_t _hashmap_len(void* m) {
  HashMapMetadata* meta = (HashMapMetadata*)((char*)m - sizeof(HashMapMetadata));
  return meta->length;
}

bool _hashmap_contains(void* m, void* key) {
  HashMapMetadata* meta = (HashMapMetadata*)((char*)m - sizeof(HashMapMetadata));
  if (meta->length == 0) return false;

  size_t h = _hashmap_hash_key(meta, key) % meta->capacity;
  char* entries = (char*)m;

  for (size_t i = 0; i < meta->capacity; i++) {
    size_t idx = (h + i) % meta->capacity;
    unsigned char* state = (unsigned char*)(entries + idx * meta->entry_size);
    if (*state == HASH_EMPTY) return false;
    if (*state == HASH_OCCUPIED) {
      if (_hashmap_keys_equal(meta, entries + idx * meta->entry_size + 1, key)) {
        return true;
      }
    }
  }
  return false;
}

void _hashmap_insert(void** m, void* key, void* val) {
  HashMapMetadata* meta = (HashMapMetadata*)((char*)(*m) - sizeof(HashMapMetadata));

  if (meta->length * 100 / meta->capacity >= CSTL_HASHSET_MAX_LOAD_PERCENT) {
    _hashmap_resize(m, meta->capacity * 2);
    meta = (HashMapMetadata*)((char*)(*m) - sizeof(HashMapMetadata));
  }

  size_t h = _hashmap_hash_key(meta, key) % meta->capacity;
  char* entries = (char*)(*m);
  long first_deleted = -1;

  for (size_t i = 0; i < meta->capacity; i++) {
    size_t idx = (h + i) % meta->capacity;
    unsigned char* state = (unsigned char*)(entries + idx * meta->entry_size);
    void* data = entries + idx * meta->entry_size + 1;

    if (*state == HASH_EMPTY) {
      size_t insert_at = (first_deleted != -1) ? (size_t)first_deleted : idx;
      unsigned char* s = (unsigned char*)(entries + insert_at * meta->entry_size);
      void* d = entries + insert_at * meta->entry_size + 1;
      *s = HASH_OCCUPIED;
      memcpy(d, key, meta->key_size);
      memcpy((char*)d + meta->key_size, val, meta->val_size);
      meta->length++;
      return;
    }

    if (*state == HASH_OCCUPIED && _hashmap_keys_equal(meta, data, key)) {
      memcpy((char*)data + meta->key_size, val, meta->val_size);
      return;
    }

    if (*state == HASH_DELETED && first_deleted == -1) {
      first_deleted = (long)idx;
    }
  }

  panic("HashMap insert failed: no available slot");
}

void _hashmap_get(void* m, void* key, void* out) {
  HashMapMetadata* meta = (HashMapMetadata*)((char*)m - sizeof(HashMapMetadata));

  size_t h = _hashmap_hash_key(meta, key) % meta->capacity;
  char* entries = (char*)m;

  for (size_t i = 0; i < meta->capacity; i++) {
    size_t idx = (h + i) % meta->capacity;
    unsigned char* state = (unsigned char*)(entries + idx * meta->entry_size);
    if (*state == HASH_EMPTY) break;
    if (*state == HASH_OCCUPIED) {
      void* entry_key = entries + idx * meta->entry_size + 1;
      if (_hashmap_keys_equal(meta, entry_key, key)) {
        memcpy(out, (char*)entry_key + meta->key_size, meta->val_size);
        return;
      }
    }
  }
  panic("HashMap get failed: key not found");
}

void _hashmap_remove(void** m, void* key) {
  HashMapMetadata* meta = (HashMapMetadata*)((char*)(*m) - sizeof(HashMapMetadata));
  if (meta->length == 0) return;

  size_t h = _hashmap_hash_key(meta, key) % meta->capacity;
  char* entries = (char*)(*m);

  for (size_t i = 0; i < meta->capacity; i++) {
    size_t idx = (h + i) % meta->capacity;
    unsigned char* state = (unsigned char*)(entries + idx * meta->entry_size);
    if (*state == HASH_EMPTY) return;
    if (*state == HASH_OCCUPIED && _hashmap_keys_equal(meta, entries + idx * meta->entry_size + 1, key)) {
      *state = HASH_DELETED;
      meta->length--;
      return;
    }
  }
}

void _hashmap_clear(void* m) {
  HashMapMetadata* meta = (HashMapMetadata*)((char*)m - sizeof(HashMapMetadata));
  memset(m, 0, meta->capacity * meta->entry_size);
  meta->length = 0;
}

void _hashmap_for_each(void* m, void (*fn)(void*, void*)) {
  HashMapMetadata* meta = (HashMapMetadata*)((char*)m - sizeof(HashMapMetadata));
  char* entries = (char*)m;
  for (size_t i = 0; i < meta->capacity; i++) {
    unsigned char* state = (unsigned char*)(entries + i * meta->entry_size);
    if (*state == HASH_OCCUPIED) {
      void* key = entries + i * meta->entry_size + 1;
      void* val = (char*)key + meta->key_size;
      fn(key, val);
    }
  }
}

void _hashmap_display(void* m, display_fn k_print, display_fn v_print) {
  HashMapMetadata* meta = (HashMapMetadata*)((char*)m - sizeof(HashMapMetadata));
  if (meta->length == 0) {
    printf("{}\n");
    return;
  }
  printf("{");
  char* entries = (char*)m;
  int first = 1;
  for (size_t i = 0; i < meta->capacity; i++) {
    unsigned char* state = (unsigned char*)(entries + i * meta->entry_size);
    if (*state == HASH_OCCUPIED) {
      if (!first) printf(", ");
      first = 0;
      void* key = entries + i * meta->entry_size + 1;
      void* val = (char*)key + meta->key_size;
      k_print(key);
      printf(": ");
      v_print(val);
    }
  }
  printf("}\n");
}

void _hashmap_debug(void* m, display_fn k_print, display_fn v_print) {
  HashMapMetadata* meta = (HashMapMetadata*)((char*)m - sizeof(HashMapMetadata));
  printf("HashMap {\n\tcapacity: %zu,\n\tlength: %zu,\n\tkey_size: %zu,\n\tval_size: %zu,\n\tentry_size: %zu,\n\titems: {",
      meta->capacity, meta->length, meta->key_size, meta->val_size, meta->entry_size);
  char* entries = (char*)m;
  int first = 1;
  for (size_t i = 0; i < meta->capacity; i++) {
    unsigned char* state = (unsigned char*)(entries + i * meta->entry_size);
    if (*state == HASH_OCCUPIED) {
      if (!first) printf(", ");
      first = 0;
      void* key = entries + i * meta->entry_size + 1;
      void* val = (char*)key + meta->key_size;
      k_print(key);
      printf(": ");
      v_print(val);
    }
  }
  printf("}\n}\n");
}
