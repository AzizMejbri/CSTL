#include <stl/collections/hashset.h>

#include <stdlib.h>
#include <string.h>

#include <stl/utils/error.h>

static size_t _hashset_hash_key(HashSetMetadata* meta, const void* key) {
  if (meta->hash) {
    return meta->hash(key, meta->chunk_size);
  }
  const unsigned char* p = (const unsigned char*)key;
  size_t h = 14695981039346656037ULL;
  for (size_t i = 0; i < meta->chunk_size; i++) {
    h ^= p[i];
    h *= 1099511628211ULL;
  }
  return h;
}

static bool _hashset_keys_equal(HashSetMetadata* meta, const void* a, const void* b) {
  if (meta->eq) {
    return meta->eq(a, b) == 0;
  }
  return memcmp(a, b, meta->chunk_size) == 0;
}

static void _hashset_resize(void** v, size_t new_capacity) {
  HashSetMetadata* old_meta = (HashSetMetadata*)((char*)(*v) - sizeof(HashSetMetadata));
  size_t chunk_size = old_meta->chunk_size;
  size_t entry_size = old_meta->entry_size;

  char* new_buf = malloc(sizeof(HashSetMetadata) + new_capacity * entry_size);
  if (!new_buf) panic("HashSet resize allocation failed");

  HashSetMetadata* new_meta = (HashSetMetadata*)new_buf;
  memcpy(new_meta, old_meta, sizeof(HashSetMetadata));
  new_meta->capacity = new_capacity;
  new_meta->length = 0;

  memset(new_buf + sizeof(HashSetMetadata), 0, new_capacity * entry_size);

  char* new_entries = new_buf + sizeof(HashSetMetadata);
  char* old_entries = (char*)(*v);

  for (size_t i = 0; i < old_meta->capacity; i++) {
    unsigned char* old_state = (unsigned char*)(old_entries + i * entry_size);
    if (*old_state == HASH_OCCUPIED) {
      void* old_data = old_entries + i * entry_size + 1;
      size_t h = _hashset_hash_key(new_meta, old_data) % new_capacity;
      for (size_t j = 0; j < new_capacity; j++) {
        size_t idx = (h + j) % new_capacity;
        unsigned char* s = (unsigned char*)(new_entries + idx * entry_size);
        if (*s != HASH_OCCUPIED) {
          *s = HASH_OCCUPIED;
          memcpy(new_entries + idx * entry_size + 1, old_data, chunk_size);
          new_meta->length++;
          break;
        }
      }
    }
  }

  free(old_meta);
  *v = new_entries;
}

void _hashset_init(void** v, size_t chunk_size, size_t capacity, hash_fn hash, cmp_fn eq) {
  if (capacity == 0) capacity = CSTL_HASHSET_DEFAULT_CAPACITY;
  size_t entry_size = 1 + chunk_size;
  char* buf = malloc(sizeof(HashSetMetadata) + capacity * entry_size);
  if (!buf) panic("HashSet allocation failed");

  HashSetMetadata* meta = (HashSetMetadata*)buf;
  meta->capacity = capacity;
  meta->length = 0;
  meta->chunk_size = chunk_size;
  meta->entry_size = entry_size;
  meta->hash = hash;
  meta->eq = eq;

  memset(buf + sizeof(HashSetMetadata), 0, capacity * entry_size);
  *v = buf + sizeof(HashSetMetadata);
}

void _hashset_destroy(void* v) {
  char* meta = (char*)v - sizeof(HashSetMetadata);
  free(meta);
}

size_t _hashset_len(void* v) {
  HashSetMetadata* meta = (HashSetMetadata*)((char*)v - sizeof(HashSetMetadata));
  return meta->length;
}

bool _hashset_contains(void* v, void* key) {
  HashSetMetadata* meta = (HashSetMetadata*)((char*)v - sizeof(HashSetMetadata));
  if (meta->length == 0) return false;

  size_t h = _hashset_hash_key(meta, key) % meta->capacity;
  char* entries = (char*)v;

  for (size_t i = 0; i < meta->capacity; i++) {
    size_t idx = (h + i) % meta->capacity;
    unsigned char* state = (unsigned char*)(entries + idx * meta->entry_size);
    if (*state == HASH_EMPTY) return false;
    if (*state == HASH_OCCUPIED) {
      if (_hashset_keys_equal(meta, entries + idx * meta->entry_size + 1, key)) {
        return true;
      }
    }
  }
  return false;
}

void _hashset_insert(void** v, void* key) {
  HashSetMetadata* meta = (HashSetMetadata*)((char*)(*v) - sizeof(HashSetMetadata));

  if (meta->length * 100 / meta->capacity >= CSTL_HASHSET_MAX_LOAD_PERCENT) {
    _hashset_resize(v, meta->capacity * 2);
    meta = (HashSetMetadata*)((char*)(*v) - sizeof(HashSetMetadata));
  }

  size_t h = _hashset_hash_key(meta, key) % meta->capacity;
  char* entries = (char*)(*v);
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
      memcpy(d, key, meta->chunk_size);
      meta->length++;
      return;
    }

    if (*state == HASH_OCCUPIED && _hashset_keys_equal(meta, data, key)) {
      memcpy(data, key, meta->chunk_size);
      return;
    }

    if (*state == HASH_DELETED && first_deleted == -1) {
      first_deleted = (long)idx;
    }
  }

  panic("HashSet insert failed: no available slot");
}

void _hashset_remove(void** v, void* key) {
  HashSetMetadata* meta = (HashSetMetadata*)((char*)(*v) - sizeof(HashSetMetadata));
  if (meta->length == 0) return;

  size_t h = _hashset_hash_key(meta, key) % meta->capacity;
  char* entries = (char*)(*v);

  for (size_t i = 0; i < meta->capacity; i++) {
    size_t idx = (h + i) % meta->capacity;
    unsigned char* state = (unsigned char*)(entries + idx * meta->entry_size);
    if (*state == HASH_EMPTY) return;
    if (*state == HASH_OCCUPIED && _hashset_keys_equal(meta, entries + idx * meta->entry_size + 1, key)) {
      *state = HASH_DELETED;
      meta->length--;
      return;
    }
  }
}

void _hashset_clear(void* v) {
  HashSetMetadata* meta = (HashSetMetadata*)((char*)v - sizeof(HashSetMetadata));
  memset(v, 0, meta->capacity * meta->entry_size);
  meta->length = 0;
}

void _hashset_for_each(void* v, void (*fn)(void*)) {
  HashSetMetadata* meta = (HashSetMetadata*)((char*)v - sizeof(HashSetMetadata));
  char* entries = (char*)v;
  for (size_t i = 0; i < meta->capacity; i++) {
    unsigned char* state = (unsigned char*)(entries + i * meta->entry_size);
    if (*state == HASH_OCCUPIED) {
      fn(entries + i * meta->entry_size + 1);
    }
  }
}

void _hashset_display(void* v, display_fn printer) {
  HashSetMetadata* meta = (HashSetMetadata*)((char*)v - sizeof(HashSetMetadata));
  if (meta->length == 0) {
    printf("{}\n");
    return;
  }
  printf("{");
  char* entries = (char*)v;
  int first = 1;
  for (size_t i = 0; i < meta->capacity; i++) {
    unsigned char* state = (unsigned char*)(entries + i * meta->entry_size);
    if (*state == HASH_OCCUPIED) {
      if (!first) printf(", ");
      first = 0;
      printer(entries + i * meta->entry_size + 1);
    }
  }
  printf("}\n");
}

void _hashset_debug(void* v, display_fn printer) {
  HashSetMetadata* meta = (HashSetMetadata*)((char*)v - sizeof(HashSetMetadata));
  printf("HashSet {\n\tcapacity: %zu,\n\tlength: %zu,\n\tchunk_size: %zu,\n\tentry_size: %zu,\n\titems: {",
      meta->capacity, meta->length, meta->chunk_size, meta->entry_size);
  char* entries = (char*)v;
  int first = 1;
  for (size_t i = 0; i < meta->capacity; i++) {
    unsigned char* state = (unsigned char*)(entries + i * meta->entry_size);
    if (*state == HASH_OCCUPIED) {
      if (!first) printf(", ");
      first = 0;
      printer(entries + i * meta->entry_size + 1);
    }
  }
  printf("}\n}\n");
}
