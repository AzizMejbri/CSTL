#ifndef CSTL_STRING_H
#define CSTL_STRING_H

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

/*
 * ─────────────────────────────────────────────────────────────────────
 *  String  —  owned, mutable, heap-allocated UTF-8 string
 *
 *  Owns a NUL-terminated heap buffer.  Grows on demand (2x).  Pass
 *  as a pointer through your API.  Always NUL-terminated — string_cstr
 *  is safe to pass to any C function expecting a const char*.
 *
 *  Overhead:
 *    1 heap allocation (capacity + 1 bytes).  String itself is a
 *    pointer (8 bytes on 64-bit).  String is NOT thread-safe.
 *
 *  Example:
 *    String s = string_from_cstr("hello");
 *    string_push_char(&s, '!');
 *    string_append(&s, " world");
 *    printf("%s\n", string_cstr(s));  // "hello! world"
 *    string_destroy(&s);
 * ─────────────────────────────────────────────────────────────────────
 */

typedef struct {
  char* data;
  size_t length;
  size_t capacity;
} StringInternal;

#define String StringInternal*

void      _string_init(String* s);
void      _string_from_cstr(String* s, const char* cstr);
void      _string_from_slice(String* s, const char* data, size_t len);
void      _string_destroy(String* s);
const char* _string_cstr(String s);
size_t    _string_len(String s);
size_t    _string_capacity(String s);
bool      _string_empty(String s);
void      _string_reserve(String* s, size_t cap);
void      _string_resize(String* s, size_t n, char c);
void      _string_clear(String* s);
void      _string_push_char(String* s, char c);
void      _string_push_str(String* s, const char* str);
void      _string_append(String* s, const char* other);
void      _string_append_n(String* s, const char* data, size_t n);
void      _string_insert(String* s, size_t pos, const char* str);
void      _string_remove(String* s, size_t pos, size_t n);
int64_t   _string_find(String s, const char* needle);
int64_t   _string_rfind(String s, const char* needle);
bool      _string_starts_with(String s, const char* prefix);
bool      _string_ends_with(String s, const char* suffix);
void      _string_trim(String* s);
void      _string_to_lower(String* s);
void      _string_to_upper(String* s);
String    _string_substring(String s, size_t start, size_t end);
String    _string_copy(String s);
String    _string_concat(String a, String b);
int       _string_compare(String a, String b);
char      _string_at(String s, size_t idx);
void      _string_swap(String* a, String* b);

/* public */

#define string_init()                    ({ String _s; _string_init(&_s); _s; })
#define string_from_cstr(cstr /* const char* */)           ({ String _s; _string_from_cstr(&_s, (cstr)); _s; })
#define string_from_slice(data /* const char* */, len /* size_t */)     ({ String _s; _string_from_slice(&_s, (data), (len)); _s; })
#define string_destroy(s /* String */)                _string_destroy(&(s))
#define string_cstr(s /* String */)                   _string_cstr(s)
#define string_len(s /* String */)                    _string_len(s)
#define string_capacity(s /* String */)               _string_capacity(s)
#define string_empty(s /* String */)                  _string_empty(s)
#define string_reserve(s /* String */, cap /* size_t */)           _string_reserve(&(s), (cap))
#define string_resize(s /* String */, n /* size_t */, c /* char */)           _string_resize(&(s), (n), (c))
#define string_clear(s /* String */)                  _string_clear(&(s))
#define string_push_char(s /* String */, c /* char */)           _string_push_char(&(s), (c))
#define string_push_str(s /* String */, str /* const char* */)          _string_push_str(&(s), (str))
#define string_append(s /* String */, other /* const char* */)          _string_append(&(s), (other))
#define string_append_n(s /* String */, data /* const char* */, n /* size_t */)      _string_append_n(&(s), (data), (n))
#define string_insert(s /* String */, pos /* size_t */, str /* const char* */)       _string_insert(&(s), (pos), (str))
#define string_remove(s /* String */, pos /* size_t */, n /* size_t */)         _string_remove(&(s), (pos), (n))
#define string_find(s /* String */, needle /* const char* */)           _string_find((s), (needle))
#define string_rfind(s /* String */, needle /* const char* */)          _string_rfind((s), (needle))
#define string_starts_with(s /* String */, prefix /* const char* */)    _string_starts_with((s), (prefix))
#define string_ends_with(s /* String */, suffix /* const char* */)      _string_ends_with((s), (suffix))
#define string_trim(s /* String */)                   _string_trim(&(s))
#define string_to_lower(s /* String */)               _string_to_lower(&(s))
#define string_to_upper(s /* String */)               _string_to_upper(&(s))
#define string_substring(s /* String */, start /* size_t */, end /* size_t */)  _string_substring((s), (start), (end))
#define string_copy(s /* String */)                   _string_copy(s)
#define string_concat(a /* String */, b /* String */)              _string_concat((a), (b))
#define string_compare(a /* String */, b /* String */)             _string_compare((a), (b))
#define string_at(s /* String */, idx /* size_t */)                _string_at((s), (idx))
#define string_swap(a /* String */, b /* String */)                _string_swap(&(a), &(b))

/*
 * ─────────────────────────────────────────────────────────────────────
 *  StringBuilder  —  efficient string builder
 *
 *  A mutable buffer for incrementally building strings.  Stack-
 *  allocated struct (no pointer indirection).  Internally uses a
 *  heap buffer that grows on demand.  Unlike String, StringBuilder
 *  does NOT own its final output — call stringbuilder_to_string to
 *  transfer ownership to a String.
 *
 *  Overhead:
 *    Heap-allocated buffer (capacity + 1 bytes).  The struct itself
 *    sits on the stack (3 pointers/words).
 *
 *  Example:
 *    StringBuilder sb = stringbuilder_init();
 *    stringbuilder_push(&sb, "count: ");
 *    stringbuilder_push_int(&sb, 42);
 *    String s = stringbuilder_to_string(&sb);
 *    printf("%s\n", string_cstr(s));
 *    stringbuilder_destroy(&sb);
 *    string_destroy(&s);
 * ─────────────────────────────────────────────────────────────────────
 */

/* private */

typedef struct {
  char* data;
  size_t length;
  size_t capacity;
} StringBuilder;


void      _stringbuilder_destroy(StringBuilder* sb);
void      _stringbuilder_push(StringBuilder* sb, const char* str);
void      _stringbuilder_push_char(StringBuilder* sb, char c);
void      _stringbuilder_push_int(StringBuilder* sb, int64_t v);
void      _stringbuilder_push_float(StringBuilder* sb, double v);
void      _stringbuilder_push_hex(StringBuilder* sb, uint64_t v);
void      _stringbuilder_clear(StringBuilder* sb);
const char* _stringbuilder_cstr(StringBuilder* sb);
String    _stringbuilder_to_string(StringBuilder* sb);
void      _stringbuilder_reserve(StringBuilder* sb, size_t cap);

/* public */

#define stringbuilder_init()               ((StringBuilder){ .data = NULL, .length = 0, .capacity = 0 })
#define stringbuilder_destroy(sb /* StringBuilder* */)          _stringbuilder_destroy(sb)
#define stringbuilder_push(sb /* StringBuilder* */, str /* const char* */)        _stringbuilder_push(sb, (str))
#define stringbuilder_push_char(sb /* StringBuilder* */, c /* char */)     _stringbuilder_push_char(sb, (c))
#define stringbuilder_push_int(sb /* StringBuilder* */, v /* int64_t */)      _stringbuilder_push_int(sb, (v))
#define stringbuilder_push_float(sb /* StringBuilder* */, v /* double */)    _stringbuilder_push_float(sb, (v))
#define stringbuilder_push_hex(sb /* StringBuilder* */, v /* uint64_t */)      _stringbuilder_push_hex(sb, (v))
#define stringbuilder_clear(sb /* StringBuilder* */)            _stringbuilder_clear(sb)
#define stringbuilder_cstr(sb /* StringBuilder* */)             _stringbuilder_cstr(sb)
#define stringbuilder_to_string(sb /* StringBuilder* */)        _stringbuilder_to_string(sb)
#define stringbuilder_len(sb /* StringBuilder* */)              ((sb)->length)
#define stringbuilder_capacity(sb /* StringBuilder* */)         ((sb)->capacity)
#define stringbuilder_reserve(sb /* StringBuilder* */, cap /* size_t */)     _stringbuilder_reserve(sb, (cap))

#endif
