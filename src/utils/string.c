#include <stl/utils/string.h>
#include <stl/utils/error.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

/* ── Internal helpers ────────────────────────────────────────────── */

static inline size_t _next_pow2(size_t n) {
  if (n == 0) return 16;
  size_t v = n - 1;
  v |= v >> 1; v |= v >> 2; v |= v >> 4;
  v |= v >> 8; v |= v >> 16;
#if SIZE_MAX > 0xFFFFFFFF
  v |= v >> 32;
#endif
  return v + 1;
}

static void _string_grow(String* s, size_t needed) {
  StringInternal* si = *s;
  size_t new_cap = si->capacity == 0 ? 16 : si->capacity * 2;
  while (new_cap < needed) new_cap *= 2;
  si->capacity = new_cap;
  si->data = realloc(si->data, si->capacity + 1);
  if (!si->data) panic("string: realloc failed");
}

/* ── String ──────────────────────────────────────────────────────── */

void _string_init(String* s) {
  *s = calloc(1, sizeof(StringInternal));
  if (!*s) panic("string_init: alloc failed");
  (*s)->data = malloc(16);
  if (!(*s)->data) panic("string_init: alloc failed");
  (*s)->data[0] = '\0';
  (*s)->length = 0;
  (*s)->capacity = 15;
}

void _string_from_cstr(String* s, const char* cstr) {
  size_t len = strlen(cstr);
  *s = malloc(sizeof(StringInternal));
  if (!*s) panic("string_from_cstr: alloc failed");
  (*s)->length = len;
  (*s)->capacity = len < 15 ? 15 : len;
  (*s)->data = malloc((*s)->capacity + 1);
  if (!(*s)->data) panic("string_from_cstr: alloc failed");
  memcpy((*s)->data, cstr, len + 1);
}

void _string_from_slice(String* s, const char* data, size_t len) {
  *s = malloc(sizeof(StringInternal));
  if (!*s) panic("string_from_slice: alloc failed");
  (*s)->length = len;
  (*s)->capacity = len < 15 ? 15 : len;
  (*s)->data = malloc((*s)->capacity + 1);
  if (!(*s)->data) panic("string_from_slice: alloc failed");
  memcpy((*s)->data, data, len);
  (*s)->data[len] = '\0';
}

void _string_destroy(String* s) {
  if (!s || !*s) return;
  free((*s)->data);
  free(*s);
  *s = NULL;
}

const char* _string_cstr(String s) {
  return s ? s->data : "";
}

size_t _string_len(String s) {
  return s ? s->length : 0;
}

size_t _string_capacity(String s) {
  return s ? s->capacity : 0;
}

bool _string_empty(String s) {
  return !s || s->length == 0;
}

void _string_reserve(String* s, size_t cap) {
  if (!s || !*s) return;
  StringInternal* si = *s;
  if (cap <= si->capacity) return;
  si->capacity = cap;
  si->data = realloc(si->data, cap + 1);
  if (!si->data) panic("string_reserve: realloc failed");
}

void _string_resize(String* s, size_t n, char c) {
  if (!s || !*s) return;
  StringInternal* si = *s;
  if (n > si->capacity) _string_grow(s, n);
  if (n > si->length) memset(si->data + si->length, c, n - si->length);
  si->data[n] = '\0';
  si->length = n;
}

void _string_clear(String* s) {
  if (!s || !*s) return;
  (*s)->data[0] = '\0';
  (*s)->length = 0;
}

void _string_push_char(String* s, char c) {
  if (!s || !*s) return;
  StringInternal* si = *s;
  if (si->length + 1 > si->capacity) _string_grow(s, si->length + 1);
  si->data[si->length++] = c;
  si->data[si->length] = '\0';
}

void _string_push_str(String* s, const char* str) {
  _string_append(s, str);
}

void _string_append(String* s, const char* other) {
  _string_append_n(s, other, strlen(other));
}

void _string_append_n(String* s, const char* data, size_t n) {
  if (!s || !*s || !data || n == 0) return;
  StringInternal* si = *s;
  size_t needed = si->length + n;
  if (needed > si->capacity) _string_grow(s, needed);
  memcpy(si->data + si->length, data, n);
  si->length = needed;
  si->data[needed] = '\0';
}

void _string_insert(String* s, size_t pos, const char* str) {
  if (!s || !*s) return;
  StringInternal* si = *s;
  if (pos > si->length) panic("string_insert: position out of bounds");
  size_t n = strlen(str);
  size_t needed = si->length + n;
  if (needed > si->capacity) _string_grow(s, needed);
  memmove(si->data + pos + n, si->data + pos, si->length - pos + 1);
  memcpy(si->data + pos, str, n);
  si->length = needed;
}

void _string_remove(String* s, size_t pos, size_t n) {
  if (!s || !*s) return;
  StringInternal* si = *s;
  if (pos + n > si->length) panic("string_remove: out of bounds");
  memmove(si->data + pos, si->data + pos + n, si->length - pos - n + 1);
  si->length -= n;
}

int64_t _string_find(String s, const char* needle) {
  if (!s) return -1;
  char* p = strstr(s->data, needle);
  return p ? (int64_t)(p - s->data) : -1;
}

int64_t _string_rfind(String s, const char* needle) {
  if (!s) return -1;
  size_t needle_len = strlen(needle);
  if (needle_len > s->length) return -1;
  for (int64_t i = (int64_t)(s->length - needle_len); i >= 0; --i) {
    if (memcmp(s->data + i, needle, needle_len) == 0) return i;
  }
  return -1;
}

bool _string_starts_with(String s, const char* prefix) {
  if (!s) return false;
  size_t n = strlen(prefix);
  return n <= s->length && memcmp(s->data, prefix, n) == 0;
}

bool _string_ends_with(String s, const char* suffix) {
  if (!s) return false;
  size_t n = strlen(suffix);
  return n <= s->length && memcmp(s->data + s->length - n, suffix, n) == 0;
}

void _string_trim(String* s) {
  if (!s || !*s) return;
  StringInternal* si = *s;
  char* start = si->data;
  char* end = si->data + si->length;
  while (start < end && (unsigned char)*start <= 32) ++start;
  while (end > start && (unsigned char)*(end - 1) <= 32) --end;
  size_t new_len = (size_t)(end - start);
  memmove(si->data, start, new_len);
  si->data[new_len] = '\0';
  si->length = new_len;
}

void _string_to_lower(String* s) {
  if (!s || !*s) return;
  for (size_t i = 0; i < (*s)->length; ++i)
    (*s)->data[i] = (char)tolower((unsigned char)(*s)->data[i]);
}

void _string_to_upper(String* s) {
  if (!s || !*s) return;
  for (size_t i = 0; i < (*s)->length; ++i)
    (*s)->data[i] = (char)toupper((unsigned char)(*s)->data[i]);
}

String _string_substring(String s, size_t start, size_t end) {
  if (!s || start > end || end > s->length) panic("string_substring: invalid range");
  return string_from_slice(s->data + start, end - start);
}

String _string_copy(String s) {
  if (!s) return NULL;
  String out;
  _string_from_slice(&out, s->data, s->length);
  return out;
}

String _string_concat(String a, String b) {
  String out;
  _string_init(&out);
  if (a) _string_append(&out, a->data);
  if (b) _string_append(&out, b->data);
  return out;
}

int _string_compare(String a, String b) {
  if (!a && !b) return 0;
  if (!a) return -1;
  if (!b) return 1;
  size_t min = a->length < b->length ? a->length : b->length;
  int cmp = memcmp(a->data, b->data, min);
  if (cmp) return cmp;
  if (a->length < b->length) return -1;
  if (a->length > b->length) return 1;
  return 0;
}

char _string_at(String s, size_t idx) {
  if (!s || idx >= s->length) panic("string_at: index out of bounds");
  return s->data[idx];
}

void _string_swap(String* a, String* b) {
  StringInternal* tmp = *a;
  *a = *b;
  *b = tmp;
}

/* ── StringBuilder ────────────────────────────────────────────────── */

static void _stringbuilder_grow(StringBuilder* sb, size_t needed) {
  size_t new_cap = sb->capacity == 0 ? 32 : sb->capacity * 2;
  while (new_cap < needed) new_cap *= 2;
  sb->capacity = new_cap;
  sb->data = realloc(sb->data, sb->capacity + 1);
  if (!sb->data) panic("stringbuilder: realloc failed");
}

void _stringbuilder_destroy(StringBuilder* sb) {
  if (!sb) return;
  free(sb->data);
  sb->data = NULL;
  sb->length = 0;
  sb->capacity = 0;
}

static void _stringbuilder_push_n(StringBuilder* sb, const char* data, size_t n) {
  if (!sb || !data || n == 0) return;
  size_t needed = sb->length + n;
  if (needed > sb->capacity) _stringbuilder_grow(sb, needed);
  memcpy(sb->data + sb->length, data, n);
  sb->length = needed;
  sb->data[needed] = '\0';
}

void _stringbuilder_push(StringBuilder* sb, const char* str) {
  _stringbuilder_push_n(sb, str, strlen(str));
}

void _stringbuilder_push_char(StringBuilder* sb, char c) {
  if (!sb) return;
  size_t needed = sb->length + 1;
  if (needed > sb->capacity) _stringbuilder_grow(sb, needed);
  sb->data[sb->length++] = c;
  sb->data[sb->length] = '\0';
}

void _stringbuilder_push_int(StringBuilder* sb, int64_t v) {
  char buf[24];
  int n = snprintf(buf, sizeof(buf), "%lld", (long long)v);
  _stringbuilder_push_n(sb, buf, (size_t)n);
}

void _stringbuilder_push_float(StringBuilder* sb, double v) {
  char buf[64];
  int n = snprintf(buf, sizeof(buf), "%g", v);
  _stringbuilder_push_n(sb, buf, (size_t)n);
}

void _stringbuilder_push_hex(StringBuilder* sb, uint64_t v) {
  char buf[20];
  int n = snprintf(buf, sizeof(buf), "0x%llx", (unsigned long long)v);
  _stringbuilder_push_n(sb, buf, (size_t)n);
}

void _stringbuilder_clear(StringBuilder* sb) {
  if (!sb) return;
  sb->length = 0;
  if (sb->data) sb->data[0] = '\0';
}

const char* _stringbuilder_cstr(StringBuilder* sb) {
  if (!sb || !sb->data) return "";
  sb->data[sb->length] = '\0';
  return sb->data;
}

String _stringbuilder_to_string(StringBuilder* sb) {
  if (!sb) return NULL;
  String s = malloc(sizeof(StringInternal));
  if (!s) panic("stringbuilder_to_string: alloc failed");
  s->length = sb->length;
  s->capacity = sb->capacity;
  s->data = sb->data;
  sb->data = NULL;
  sb->length = 0;
  sb->capacity = 0;
  return s;
}

void _stringbuilder_reserve(StringBuilder* sb, size_t cap) {
  if (!sb || cap <= sb->capacity) return;
  sb->capacity = cap;
  sb->data = realloc(sb->data, cap + 1);
  if (!sb->data) panic("stringbuilder_reserve: realloc failed");
}
