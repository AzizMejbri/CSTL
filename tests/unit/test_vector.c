#include <stl/collections/vector.h>
#include <stl/utils/config.h>

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

static int failures = 0;

#define TEST_GROUP(name)  printf("\n=== %s ===\n", name)
#define TEST(name)        printf("  %-44s ", name); fflush(stdout)
#define PASS()            printf(CSTL_LOGGER_GREEN "PASSED" CSTL_LOGGER_RESET CSTL_LOGGER_ENDL)
#define FAIL(msg)         do { printf("FAILED: %s\n", msg); failures++; } while(0)
#define ASSERT(cond)      do { if (!(cond)) { FAIL(#cond); return; } } while(0)
#define ASSERT_EQ(a,b)    do { if ((a) != (b)) { FAIL(#a " == " #b); return; } } while(0)

/* predicate helpers */
static bool is_even(const void* x)  { return *(const int*)x % 2 == 0; }
static bool is_odd(const void* x)   { return *(const int*)x % 2 != 0; }
static bool is_pos(const void* x)   { return *(const int*)x > 0; }
static bool is_neg(const void* x)   { return *(const int*)x < 0; }
static bool all_true(const void* x) { (void)x; return true; }


static int cmp_int(const void* a, const void* b) {
  int x = *(const int*)a, y = *(const int*)b;
  return (x > y) - (x < y);
}

static void inc_fn(void* x)     { (*(int*)x)++; }
static void dbl_fn(void* in, void* out) { *(int*)out = *(int*)in * 2; }
static void half_fn(void* in, void* out){ *(short*)out = *(int*)in / 2; }
static void widen_fn(void* in, void* out){ *(int*)out = *(short*)in; }

typedef struct { int x; double y; } Pair;

/* ------------------------------------------------------------------ */
/*  Panic tests: verify that invalid operations call exit(EXIT_FAILURE) */
/* ------------------------------------------------------------------ */
static void expect_panic(const char* label, void (*fn)(void*), void* arg) {
  TEST(label);
  int pid = fork();
  if (pid == 0) { fn(arg); _exit(0); }
  int status;
  waitpid(pid, &status, 0);
  if (WIFEXITED(status) && WEXITSTATUS(status) == EXIT_FAILURE) PASS();
  else FAIL("expected panic (exit) did not occur");
}

struct panic_arg { void* v; size_t idx; int val; };

static void panic_at(void* p) {
  struct panic_arg* a = p;
  int out;
  _vector_at(a->v, a->idx, &out);
}

static void panic_set(void* p) {
  struct panic_arg* a = p;
  _vector_set(a->v, a->idx, &a->val);
}

static void panic_front(void* v) { _vector_front(v); }
static void panic_back(void* v)  { _vector_back(v); }

static void panic_pop_safe(void* p) {
  _vector_pop_safe((void**)p, &(int){0});
}

static void panic_remove_safe(void* p) {
  struct panic_arg* a = p;
  int out;
  _vector_remove_safe((void**)&a->v, &out, a->idx);
}

/* ================================================================== */
/*  Test: Lifecycle — init / destroy / with_capcacity                  */
/* ================================================================== */
static void test_lifecycle(void) {
  TEST_GROUP("Lifecycle");

  TEST("vector_init creates empty vector");
  Vector(int) v = vector_init(int);
  ASSERT(vector_len(v) == 0);
  ASSERT(vector_capacity(v) == 10);
  ASSERT(vector_chunk_size(v) == sizeof(int));
  ASSERT(vector_empty(v));
  PASS();
  vector_destroy(v);

  TEST("vector_with_capcacity honors custom capacity");
  Vector(int) v2 = vector_with_capcacity(int, 5);
  ASSERT(vector_capacity(v2) == 5);
  ASSERT(vector_len(v2) == 0);
  PASS();
  vector_destroy(v2);

  TEST("vector_with_capcacity large capacity");
  Vector(int) v3 = vector_with_capcacity(int, 1000);
  ASSERT(vector_capacity(v3) == 1000);
  ASSERT(vector_len(v3) == 0);
  PASS();
  vector_destroy(v3);
}

/* ================================================================== */
/*  Test: Push — growth, element integrity                             */
/* ================================================================== */
static void test_push(void) {
  TEST_GROUP("Push");

  TEST("push within initial capacity");
  Vector(int) v = vector_init(int);
  for (int i = 0; i < 10; i++) vector_push(int, v, i);
  ASSERT(vector_len(v) == 10);
  for (int i = 0; i < 10; i++) ASSERT(v[i] == i);
  PASS();

  TEST("push triggers growth beyond capacity");
  for (int i = 10; i < 100; i++) vector_push(int, v, i);
  ASSERT(vector_len(v) == 100);
  ASSERT(vector_capacity(v) >= 100);
  for (int i = 0; i < 100; i++) ASSERT(v[i] == i);
  PASS();
  vector_destroy(v);

  TEST("push preserves data after repeated growth");
  Vector(int) v2 = vector_init(int);
  for (int i = 0; i < 1000; i++) vector_push(int, v2, i * 3);
  ASSERT(vector_len(v2) == 1000);
  for (int i = 0; i < 1000; i++) ASSERT(v2[i] == i * 3);
  PASS();
  vector_destroy(v2);

  TEST("push various types — double");
  Vector(double) vd = vector_init(double);
  vector_push(double, vd, 3.14);
  vector_push(double, vd, 2.71);
  ASSERT(vector_len(vd) == 2);
  ASSERT(vd[0] == 3.14);
  ASSERT(vd[1] == 2.71);
  PASS();
  vector_destroy(vd);
}

/* ================================================================== */
/*  Test: Pop                                                          */
/* ================================================================== */
static void test_pop(void) {
  TEST_GROUP("Pop");

  TEST("pop_unsafe removes and returns last element");
  Vector(int) v = vector_init(int);
  for (int i = 0; i < 5; i++) vector_push(int, v, i);
  ASSERT(vector_len(v) == 5);
  int x = vector_pop_unsafe(int, v);
  ASSERT(x == 4);
  ASSERT(vector_len(v) == 4);
  ASSERT(v[3] == 3);
  PASS();
  vector_destroy(v);

  TEST("vector_pop (safe) works identically");
  Vector(int) v2 = vector_init(int);
  for (int i = 0; i < 3; i++) vector_push(int, v2, i * 10);
  int y = vector_pop(int, v2);
  ASSERT(y == 20);
  ASSERT(vector_len(v2) == 2);
  y = vector_pop(int, v2);
  ASSERT(y == 10);
  ASSERT(vector_len(v2) == 1);
  PASS();
  vector_destroy(v2);

  TEST("pop on single element leaves empty");
  Vector(int) v3 = vector_init(int);
  vector_push(int, v3, 99);
  ASSERT(vector_pop(int, v3) == 99);
  ASSERT(vector_len(v3) == 0);
  PASS();
  vector_destroy(v3);
}

/* ================================================================== */
/*  Test: Insert                                                       */
/* ================================================================== */
static void test_insert(void) {
  TEST_GROUP("Insert");

  TEST("insert at beginning");
  Vector(int) v = vector_init(int);
  for (int i = 1; i <= 3; i++) vector_push(int, v, i);
  vector_insert(int, v, 0, 0);
  ASSERT(vector_len(v) == 4);
  ASSERT(v[0] == 0); ASSERT(v[1] == 1); ASSERT(v[2] == 2); ASSERT(v[3] == 3);
  PASS();

  TEST("insert at middle");
  vector_insert(int, v, 99, 2);
  ASSERT(vector_len(v) == 5);
  ASSERT(v[0] == 0); ASSERT(v[1] == 1); ASSERT(v[2] == 99);
  ASSERT(v[3] == 2); ASSERT(v[4] == 3);
  PASS();

  TEST("insert at end");
  vector_insert(int, v, 777, 5);
  ASSERT(vector_len(v) == 6);
  ASSERT(v[5] == 777);
  PASS();

  TEST("insert triggers growth when full");
  Vector(int) v2 = vector_with_capcacity(int, 2);
  vector_push(int, v2, 10);
  vector_push(int, v2, 20);
  vector_insert(int, v2, 15, 1);
  ASSERT(vector_len(v2) == 3);
  ASSERT(v2[0] == 10); ASSERT(v2[1] == 15); ASSERT(v2[2] == 20);
  PASS();
  vector_destroy(v);
  vector_destroy(v2);
}

/* ================================================================== */
/*  Test: Remove                                                       */
/* ================================================================== */
static void test_remove(void) {
  TEST_GROUP("Remove");

  TEST("remove_unsafe at beginning");
  Vector(int) v = vector_init(int);
  for (int i = 0; i < 5; i++) vector_push(int, v, i);
  int x = vector_remove_unsafe(int, v, 0);
  ASSERT(x == 0);
  ASSERT(vector_len(v) == 4);
  ASSERT(v[0] == 1); ASSERT(v[1] == 2); ASSERT(v[2] == 3); ASSERT(v[3] == 4);
  PASS();

  TEST("remove_unsafe at middle");
  x = vector_remove_unsafe(int, v, 1);
  ASSERT(x == 2);
  ASSERT(vector_len(v) == 3);
  ASSERT(v[0] == 1); ASSERT(v[1] == 3); ASSERT(v[2] == 4);
  PASS();

  TEST("remove_unsafe at end");
  x = vector_remove_unsafe(int, v, 2);
  ASSERT(x == 4);
  ASSERT(vector_len(v) == 2);
  PASS();
  vector_destroy(v);

  TEST("vector_remove (safe) works identically");
  Vector(int) v2 = vector_init(int);
  for (int i = 10; i <= 50; i += 10) vector_push(int, v2, i);
  int y = vector_remove(int, v2, 2);
  ASSERT(y == 30);
  ASSERT(vector_len(v2) == 4);
  ASSERT(v2[0] == 10); ASSERT(v2[1] == 20); ASSERT(v2[2] == 40); ASSERT(v2[3] == 50);
  PASS();
  vector_destroy(v2);
}

/* ================================================================== */
/*  Test: At / Set                                                     */
/* ================================================================== */
static void test_at_set(void) {
  TEST_GROUP("At / Set");

  TEST("vector_at returns element at index");
  Vector(int) v = vector_init(int);
  for (int i = 0; i < 5; i++) vector_push(int, v, i * 10);
  ASSERT(vector_at(int, v, 0) == 0);
  ASSERT(vector_at(int, v, 2) == 20);
  ASSERT(vector_at(int, v, 4) == 40);
  PASS();

  TEST("vector_set modifies element at index");
  vector_set(int, v, 999, 1);
  ASSERT(vector_at(int, v, 1) == 999);
  ASSERT(v[1] == 999);
  PASS();

  TEST("vector_set at last element");
  vector_set(int, v, 444, 4);
  ASSERT(v[4] == 444);
  PASS();
  vector_destroy(v);

  TEST("vector_at on single-element vector");
  Vector(int) v2 = vector_init(int);
  vector_push(int, v2, 42);
  ASSERT(vector_at(int, v2, 0) == 42);
  PASS();
  vector_destroy(v2);
}

/* ================================================================== */
/*  Test: Front / Back                                                 */
/* ================================================================== */
static void test_front_back(void) {
  TEST_GROUP("Front / Back");

  TEST("vector_front returns pointer to first element");
  Vector(int) v = vector_init(int);
  for (int i = 100; i <= 500; i += 100) vector_push(int, v, i);
  int* fp = vector_front(int, v);
  ASSERT(fp == v);
  ASSERT(*fp == 100);
  PASS();

  TEST("vector_back returns pointer to last element");
  int* bp = vector_back(int, v);
  ASSERT(*bp == 500);
  PASS();

  TEST("front/back after modifications");
  vector_pop(int, v);
  ASSERT(*vector_back(int, v) == 400);
  ASSERT(*vector_front(int, v) == 100);
  PASS();
  vector_destroy(v);
}

/* ================================================================== */
/*  Test: Clear                                                        */
/* ================================================================== */
static void test_clear(void) {
  TEST_GROUP("Clear");

  TEST("vector_clear sets length to 0, capacity unchanged");
  Vector(int) v = vector_init(int);
  for (int i = 0; i < 20; i++) vector_push(int, v, i);
  size_t cap = vector_capacity(v);
  vector_clear(v);
  ASSERT(vector_len(v) == 0);
  ASSERT(vector_capacity(v) == cap);
  ASSERT(vector_empty(v));
  PASS();

  TEST("push after clear works (reuses buffer)");
  vector_push(int, v, 55);
  ASSERT(vector_len(v) == 1);
  ASSERT(v[0] == 55);
  PASS();
  vector_destroy(v);
}

/* ================================================================== */
/*  Test: Shrink To Fit                                                */
/* ================================================================== */
static void test_shrink_to_fit(void) {
  TEST_GROUP("Shrink To Fit");

  TEST("vector_shrink_to_fit reduces capacity to length + 1");
  Vector(int) v = vector_init(int);
  for (int i = 0; i < 3; i++) vector_push(int, v, i);
  ASSERT(vector_capacity(v) > vector_len(v) + 1);
  vector_shrink_to_fit(v);
  ASSERT(vector_capacity(v) == vector_len(v) + 1);
  ASSERT(v[0] == 0); ASSERT(v[1] == 1); ASSERT(v[2] == 2);
  PASS();
  vector_destroy(v);

  TEST("shrink_to_fit on empty vector");
  Vector(int) v2 = vector_init(int);
  vector_shrink_to_fit(v2);
  ASSERT(vector_capacity(v2) == 1);
  PASS();
  vector_destroy(v2);
}

/* ================================================================== */
/*  Test: Find                                                         */
/* ================================================================== */
static void test_find(void) {
  TEST_GROUP("Find");

  TEST("vector_find finds existing element");
  Vector(int) v = vector_init(int);
  for (int i = 0; i < 10; i++) vector_push(int, v, i * 2);
  long idx = _vector_find(v, (void*)&(int){6});
  ASSERT(idx == 3);
  PASS();

  TEST("vector_find returns first occurrence with duplicates");
  vector_push(int, v, 6);
  idx = _vector_find(v, (void*)&(int){6});
  ASSERT(idx == 3);
  PASS();

  TEST("vector_find returns -1 for missing element");
  idx = _vector_find(v, (void*)&(int){999});
  ASSERT(idx == -1);
  PASS();
  vector_destroy(v);
}

/* ================================================================== */
/*  Test: Find If                                                      */
/* ================================================================== */
static void test_find_if(void) {
  TEST_GROUP("Find If");

  TEST("vector_find_if finds first element satisfying predicate");
  Vector(int) v = vector_init(int);
  for (int i = 1; i <= 10; i++) vector_push(int, v, i);
  long idx = _vector_find_if(v, is_even);
  ASSERT(idx == 1);  // first even is 2 at index 1
  PASS();

  TEST("vector_find_if finds first odd");
  idx = _vector_find_if(v, is_odd);
  ASSERT(idx == 0);
  PASS();

  TEST("vector_find_if returns -1 when no match");
  Vector(int) v2 = vector_init(int);
  vector_push(int, v2, 2); vector_push(int, v2, 4); vector_push(int, v2, 6);
  idx = _vector_find_if(v2, is_odd);
  ASSERT(idx == -1);
  PASS();
  vector_destroy(v);
  vector_destroy(v2);
}

/* ================================================================== */
/*  Test: Count                                                        */
/* ================================================================== */
static void test_count(void) {
  TEST_GROUP("Count");

  TEST("vector_count returns correct count");
  Vector(int) v = vector_init(int);
  int vals[] = {1, 2, 2, 3, 2, 4, 5, 2, 6};
  for (int i = 0; i < 9; i++) vector_push(int, v, vals[i]);
  ASSERT(_vector_count(v, (void*)&(int){2}) == 4);
  ASSERT(_vector_count(v, (void*)&(int){1}) == 1);
  PASS();

  TEST("vector_count returns 0 for not found");
  ASSERT(_vector_count(v, (void*)&(int){999}) == 0);
  PASS();
  vector_destroy(v);
}

/* ================================================================== */
/*  Test: Count If / All Of / Any Of / None Of                        */
/* ================================================================== */
static void test_predicates(void) {
  TEST_GROUP("Predicates");

  Vector(int) v = vector_init(int);
  for (int i = -5; i <= 5; i++) vector_push(int, v, i);

  TEST("vector_count_if");
  ASSERT(_vector_count_if(v, is_pos) == 5);   // 1..5
  ASSERT(_vector_count_if(v, is_neg) == 5);   // -5..-1
  ASSERT(_vector_count_if(v, is_even) == 5);  // -4,-2,0,2,4
  PASS();

  TEST("vector_all_of false when not all satisfy");
  ASSERT(_vector_all_of(v, is_pos) == false);
  PASS();

  TEST("vector_all_of true when all satisfy");
  Vector(int) v2 = vector_init(int);
  for (int i = 1; i <= 5; i++) vector_push(int, v2, i);
  ASSERT(_vector_all_of(v2, is_pos) == true);
  PASS();
  vector_destroy(v2);

  TEST("vector_any_of true when at least one satisfies");
  ASSERT(_vector_any_of(v, is_neg) == true);
  PASS();

  TEST("vector_any_of false when none satisfy");
  Vector(int) v3a = vector_init(int);
  vector_push(int, v3a, 2); vector_push(int, v3a, 4); vector_push(int, v3a, 6);
  ASSERT(_vector_any_of(v3a, is_neg) == false);
  PASS();

  TEST("vector_none_of true when no element satisfies");
  ASSERT(_vector_none_of(v3a, is_neg) == true);
  PASS();
  vector_destroy(v3a);

  TEST("vector_none_of false when any satisfies");
  ASSERT(_vector_none_of(v, is_even) == false);
  PASS();

  TEST("all_of / any_of / none_of on empty vector");
  Vector(int) empty = vector_init(int);
  ASSERT(_vector_all_of(empty, all_true) == true);
  ASSERT(_vector_any_of(empty, all_true) == false);
  ASSERT(_vector_none_of(empty, all_true) == true);
  ASSERT(_vector_all_of(empty, is_even) == true);
  ASSERT(_vector_any_of(empty, is_even) == false);
  ASSERT(_vector_none_of(empty, is_even) == true);
  PASS();
  vector_destroy(v);
  vector_destroy(empty);
}

/* ================================================================== */
/*  Test: For Each                                                     */
/* ================================================================== */
static void test_for_each(void) {
  TEST_GROUP("For Each");

  TEST("vector_for_each applies function to each element");
  Vector(int) v = vector_init(int);
  for (int i = 0; i < 5; i++) vector_push(int, v, i);
  _vector_for_each(v, inc_fn);
  ASSERT(v[0] == 1); ASSERT(v[1] == 2); ASSERT(v[2] == 3);
  ASSERT(v[3] == 4); ASSERT(v[4] == 5);
  PASS();

  TEST("for_each on empty vector (no crash)");
  Vector(int) empty = vector_init(int);
  _vector_for_each(empty, inc_fn);
  PASS();
  vector_destroy(v);
  vector_destroy(empty);
}

/* ================================================================== */
/*  Test: Binary Search                                                */
/* ================================================================== */
static void test_bin_search(void) {
  TEST_GROUP("Binary Search");

  TEST("vector_bin_search finds element in sorted vector");
  Vector(int) v = vector_init(int);
  for (int i = 0; i < 20; i++) vector_push(int, v, i * 2);
  long idx = _vector_bin_search(v, (void*)&(int){14}, cmp_int);
  ASSERT(idx == 7);
  PASS();

  TEST("vector_bin_search returns -1 for missing element");
  idx = _vector_bin_search(v, (void*)&(int){15}, cmp_int);
  ASSERT(idx == -1);
  PASS();

  TEST("vector_bin_search finds first element");
  ASSERT(vector_at(int, v, 0) == 0);
  idx = _vector_bin_search(v, (void*)&(int){0}, cmp_int);
  ASSERT(idx == 0);
  PASS();

  TEST("vector_bin_search finds last element");
  idx = _vector_bin_search(v, (void*)&(int){38}, cmp_int);
  ASSERT(idx == 19);
  PASS();

  TEST("vector_bin_search on single-element vector");
  Vector(int) v2 = vector_init(int);
  vector_push(int, v2, 42);
  idx = _vector_bin_search(v2, (void*)&(int){42}, cmp_int);
  ASSERT(idx == 0);
  idx = _vector_bin_search(v2, (void*)&(int){99}, cmp_int);
  ASSERT(idx == -1);
  PASS();
  vector_destroy(v);
  vector_destroy(v2);
}

/* ================================================================== */
/*  Test: Sort                                                         */
/* ================================================================== */
static void test_sort(void) {
  TEST_GROUP("Sort");

  TEST("vector_sort sorts ascending");
  Vector(int) v = vector_init(int);
  int unsorted[] = {9, 3, 7, 1, 5, 8, 2, 4, 6, 0};
  for (int i = 0; i < 10; i++) vector_push(int, v, unsorted[i]);
  _vector_sort(v, cmp_int);
  for (int i = 0; i < 10; i++) ASSERT(v[i] == i);
  PASS();

  TEST("sort with duplicates");
  Vector(int) v2 = vector_init(int);
  vector_push(int, v2, 3); vector_push(int, v2, 1); vector_push(int, v2, 3);
  vector_push(int, v2, 2); vector_push(int, v2, 1);
  _vector_sort(v2, cmp_int);
  ASSERT(v2[0] == 1); ASSERT(v2[1] == 1); ASSERT(v2[2] == 2);
  ASSERT(v2[3] == 3); ASSERT(v2[4] == 3);
  PASS();

  TEST("sort single element (no-op)");
  Vector(int) v3 = vector_init(int);
  vector_push(int, v3, 42);
  _vector_sort(v3, cmp_int);
  ASSERT(v3[0] == 42);
  PASS();
  vector_destroy(v);
  vector_destroy(v2);
  vector_destroy(v3);
}

/* ================================================================== */
/*  Test: Unique                                                       */
/* ================================================================== */
static void test_unique(void) {
  TEST_GROUP("Unique");

  TEST("vector_unique removes consecutive duplicates");
  Vector(int) v = vector_init(int);
  int dup[] = {1, 1, 2, 3, 3, 3, 4, 5, 5, 5, 5, 6};
  for (int i = 0; i < 12; i++) vector_push(int, v, dup[i]);
  _vector_unique(v);
  ASSERT(vector_len(v) == 6);
  ASSERT(v[0] == 1); ASSERT(v[1] == 2); ASSERT(v[2] == 3);
  ASSERT(v[3] == 4); ASSERT(v[4] == 5); ASSERT(v[5] == 6);
  PASS();

  TEST("unique on already unique vector (no change)");
  Vector(int) v2 = vector_init(int);
  for (int i = 0; i < 5; i++) vector_push(int, v2, i);
  _vector_unique(v2);
  ASSERT(vector_len(v2) == 5);
  PASS();

  TEST("unique on single element (no change)");
  Vector(int) v3 = vector_init(int);
  vector_push(int, v3, 99);
  _vector_unique(v3);
  ASSERT(vector_len(v3) == 1);
  PASS();

  TEST("unique on empty vector (no change)");
  Vector(int) v4 = vector_init(int);
  _vector_unique(v4);
  ASSERT(vector_len(v4) == 0);
  PASS();
  vector_destroy(v);
  vector_destroy(v2);
  vector_destroy(v3);
  vector_destroy(v4);
}

/* ================================================================== */
/*  Test: Copy                                                         */
/* ================================================================== */
static void test_copy(void) {
  TEST_GROUP("Copy");

  TEST("vector_copy creates independent deep copy");
  Vector(int) v = vector_init(int);
  for (int i = 0; i < 10; i++) vector_push(int, v, i * 3);
  Vector(int) c = vector_copy(v);
  ASSERT(vector_len(c) == vector_len(v));
  ASSERT(vector_capacity(c) == vector_capacity(v));
  for (size_t i = 0; i < vector_len(v); i++) ASSERT(c[i] == v[i]);
  PASS();

  TEST("modifying copy does not affect original");
  vector_set(int, c, 777, 0);
  ASSERT(v[0] == 0);
  ASSERT(c[0] == 777);
  PASS();
  vector_destroy(v);
  vector_destroy(c);

  TEST("copy of empty vector");
  Vector(int) empty = vector_init(int);
  Vector(int) c2 = vector_copy(empty);
  ASSERT(vector_len(c2) == 0);
  ASSERT(vector_capacity(c2) == 10);
  PASS();
  vector_destroy(empty);
  vector_destroy(c2);
}

/* ================================================================== */
/*  Test: Filter                                                       */
/* ================================================================== */
static void test_filter(void) {
  TEST_GROUP("Filter");

  TEST("vector_filter selects matching elements");
  Vector(int) v = vector_init(int);
  for (int i = 0; i < 10; i++) vector_push(int, v, i);
  Vector(int) evens = vector_filter(int, v, is_even);
  ASSERT(vector_len(evens) == 5);
  ASSERT(evens[0] == 0); ASSERT(evens[1] == 2); ASSERT(evens[2] == 4);
  ASSERT(evens[3] == 6); ASSERT(evens[4] == 8);
  PASS();
  vector_destroy(v);
  vector_destroy(evens);

  TEST("filter with no matches returns empty vector");
  Vector(int) v2 = vector_init(int);
  for (int i = 1; i <= 5; i++) vector_push(int, v2, i);
  Vector(int) negs = vector_filter(int, v2, is_neg);
  ASSERT(vector_len(negs) == 0);
  PASS();
  vector_destroy(v2);
  vector_destroy(negs);

  TEST("filter with all matches returns full copy");
  Vector(int) v3 = vector_init(int);
  for (int i = 0; i < 4; i++) vector_push(int, v3, i);
  Vector(int) all = vector_filter(int, v3, all_true);
  ASSERT(vector_len(all) == 4);
  for (size_t i = 0; i < 4; i++) ASSERT(all[i] == (int)i);
  PASS();
  vector_destroy(v3);
  vector_destroy(all);
}

/* ================================================================== */
/*  Test: Map                                                          */
/* ================================================================== */
static void test_map(void) {
  TEST_GROUP("Map");

  TEST("vector_map equal size (int -> int, double each)");
  Vector(int) v = vector_init(int);
  for (int i = 1; i <= 5; i++) vector_push(int, v, i);
  vector_map(int, int, v, dbl_fn);
  ASSERT(vector_len(v) == 5);
  ASSERT(vector_chunk_size(v) == sizeof(int));
  ASSERT(v[0] == 2); ASSERT(v[1] == 4); ASSERT(v[2] == 6);
  ASSERT(v[3] == 8); ASSERT(v[4] == 10);
  PASS();
  vector_destroy(v);

  TEST("vector_map shrink (int -> short, sizeof 4 > 2)");
  Vector(int) v2 = vector_init(int);
  for (int i = 2; i <= 10; i += 2) vector_push(int, v2, i);
  short* s2 = vector_map(int, short, v2, half_fn);
  ASSERT(vector_chunk_size(v2) == sizeof(short));
  ASSERT(vector_len(v2) == 5);
  ASSERT(s2[0] == 1); ASSERT(s2[1] == 2); ASSERT(s2[2] == 3);
  ASSERT(s2[3] == 4); ASSERT(s2[4] == 5);
  PASS();
  vector_destroy(v2);

  TEST("vector_map grow (short -> int, sizeof 2 < 4)");
  Vector(short) v3 = vector_init(short);
  for (short i = 1; i <= 4; i++) vector_push(short, v3, i);
  vector_map(short, int, v3, widen_fn);
  ASSERT(vector_chunk_size(v3) == sizeof(int));
  ASSERT(vector_len(v3) == 4);
  int* iv = (int*)v3;
  ASSERT(iv[0] == 1); ASSERT(iv[1] == 2); ASSERT(iv[2] == 3); ASSERT(iv[3] == 4);
  PASS();
  vector_destroy(v3);
}

/* ================================================================== */
/*  Test: Edge Cases — empty / single / struct / float                */
/* ================================================================== */
static void test_edge_cases(void) {
  TEST_GROUP("Edge Cases");

  TEST("empty vector: len=0, empty=true");
  Vector(int) v = vector_init(int);
  ASSERT(vector_len(v) == 0);
  ASSERT(vector_empty(v));
  PASS();

  TEST("empty vector: push then pop, empty again");
  vector_push(int, v, 1);
  vector_pop(int, v);
  ASSERT(vector_empty(v));
  PASS();
  vector_destroy(v);

  TEST("struct type elements work");
  Vector(Pair) vp = vector_init(Pair);
  Pair p1 = {1, 3.14}, p2 = {2, 2.71};
  _vector_push((void**)&vp, (void*)&p1);
  _vector_push((void**)&vp, (void*)&p2);
  ASSERT(vector_len(vp) == 2);
  ASSERT(vp[0].x == 1 && vp[0].y == 3.14);
  ASSERT(vp[1].x == 2 && vp[1].y == 2.71);
  PASS();
  vector_destroy(vp);

  TEST("double type with chunk_size 8");
  Vector(double) vd = vector_init(double);
  for (int i = 0; i < 5; i++) vector_push(double, vd, i * 1.5);
  ASSERT(vector_chunk_size(vd) == sizeof(double));
  for (int i = 0; i < 5; i++) ASSERT(vd[i] == i * 1.5);
  PASS();
  vector_destroy(vd);

  TEST("char type with chunk_size 1");
  Vector(char) vc = vector_init(char);
  const char* msg = "hello";
  for (const char* p = msg; *p; p++) vector_push(char, vc, *p);
  ASSERT(vector_len(vc) == 5);
  ASSERT(vc[0] == 'h'); ASSERT(vc[2] == 'l'); ASSERT(vc[4] == 'o');
  PASS();
  vector_destroy(vc);

  TEST("large number of elements (10k)");
  Vector(int) vl = vector_init(int);
  for (int i = 0; i < 10000; i++) vector_push(int, vl, i);
  ASSERT(vector_len(vl) == 10000);
  for (int i = 0; i < 10000; i += 1000) ASSERT(vl[i] == i);
  PASS();
  vector_destroy(vl);
}

/* ================================================================== */
/*  Test: Panic — invalid operations call exit(EXIT_FAILURE)           */
/* ================================================================== */
static void test_panics(void) {
  TEST_GROUP("Panic (safe bounds checking)");

  Vector(int) empty = vector_init(int);
  Vector(int) one   = vector_init(int); vector_push(int, one, 42);
  Vector(int) many  = vector_init(int);
  for (int i = 0; i < 5; i++) vector_push(int, many, i);

  /* _vector_at out of bounds */
  expect_panic("at on empty vector",
      panic_at, &(struct panic_arg){.v = empty, .idx = 0});
  expect_panic("at beyond last element",
      panic_at, &(struct panic_arg){.v = many, .idx = 5});
  expect_panic("at on single element at idx 1",
      panic_at, &(struct panic_arg){.v = one, .idx = 1});

  /* _vector_set out of bounds */
  expect_panic("set on empty vector",
      panic_set, &(struct panic_arg){.v = empty, .idx = 0, .val = 0});
  expect_panic("set beyond last element",
      panic_set, &(struct panic_arg){.v = many, .idx = 5, .val = 0});

  /* _vector_front / _vector_back */
  expect_panic("front on empty vector", panic_front, empty);
  expect_panic("back on empty vector",  panic_back,  empty);

  /* _vector_pop_safe on empty */
  expect_panic("pop safe on empty", panic_pop_safe, &(void*){empty});

  /* _vector_remove_safe out of bounds */
  expect_panic("remove safe beyond end",
      panic_remove_safe, &(struct panic_arg){.v = many, .idx = 5});
  expect_panic("remove safe on empty",
      panic_remove_safe, &(struct panic_arg){.v = empty, .idx = 0});

  vector_destroy(empty);
  vector_destroy(one);
  vector_destroy(many);
}

/* ================================================================== */
/*  Test: Display / Debug — no crash, correct output format            */
/* ================================================================== */
static void test_display_debug(void) {
  TEST_GROUP("Display / Debug");

  TEST("vector_display on non-empty vector");
  Vector(int) v = vector_init(int);
  for (int i = 0; i < 3; i++) vector_push(int, v, i);
  vector_display(int, v);
  PASS();

  TEST("vector_debug on non-empty vector");
  vector_debug(int, v);
  PASS();

  TEST("vector_display on empty vector");
  Vector(int) e = vector_init(int);
  vector_display(int, e);
  PASS();

  TEST("vector_debug on empty vector");
  vector_debug(int, e);
  PASS();
  vector_destroy(v);
  vector_destroy(e);
}

/* ================================================================== */
/*  Test: Chained / Combined operations                                */
/* ================================================================== */
static void test_combined(void) {
  TEST_GROUP("Combined Operations");

  TEST("push -> sort -> unique -> copy -> filter chain");
  Vector(int) v = vector_init(int);
  int data[] = {5, 3, 1, 3, 2, 5, 4, 2, 1, 0};
  for (int i = 0; i < 10; i++) vector_push(int, v, data[i]);
  _vector_sort(v, cmp_int);
  _vector_unique(v);
  ASSERT(vector_len(v) == 6);
  ASSERT(v[0]==0); ASSERT(v[1]==1); ASSERT(v[2]==2);
  ASSERT(v[3]==3); ASSERT(v[4]==4); ASSERT(v[5]==5);

  Vector(int) c = vector_copy(v);
  ASSERT(vector_len(c) == 6);

  Vector(int) evens = vector_filter(int, c, is_even);
  ASSERT(vector_len(evens) == 3);
  ASSERT(evens[0]==0); ASSERT(evens[1]==2); ASSERT(evens[2]==4);

  Vector(int) odds = vector_filter(int, c, is_odd);
  ASSERT(vector_len(odds) == 3);
  ASSERT(odds[0]==1); ASSERT(odds[1]==3); ASSERT(odds[2]==5);
  PASS();

  TEST("insert -> remove -> at -> set -> find cycle");
  Vector(int) v2 = vector_init(int);
  for (int i = 0; i < 5; i++) vector_push(int, v2, i);
  vector_insert(int, v2, 99, 2);
  ASSERT(vector_at(int, v2, 2) == 99);
  vector_remove(int, v2, 2);
  ASSERT(vector_at(int, v2, 2) == 2);
  vector_set(int, v2, 77, 0);
  ASSERT(v2[0] == 77);
  long fi = _vector_find(v2, (void*)&(int){77});
  ASSERT(fi == 0);
  PASS();

  TEST("map shrink then map grow roundtrip");
  Vector(int) v3 = vector_init(int);
  for (int i = 1; i <= 4; i++) vector_push(int, v3, i * 10);
  vector_map(int, short, v3, half_fn);    // shrink: int->short
  ASSERT(vector_chunk_size(v3) == sizeof(short));
  vector_map(short, int, v3, widen_fn);   // grow: short->int
  ASSERT(vector_chunk_size(v3) == sizeof(int));
  ASSERT(vector_len(v3) == 4);
  ASSERT(v3[0]==5); ASSERT(v3[1]==10); ASSERT(v3[2]==15); ASSERT(v3[3]==20);
  PASS();

  TEST("push beyond capacity multiple times");
  Vector(int) v4 = vector_with_capcacity(int, 3);
  for (int i = 0; i < 100; i++) vector_push(int, v4, i);
  ASSERT(vector_len(v4) == 100);
  for (int i = 0; i < 100; i++) ASSERT(v4[i] == i);
  PASS();

  vector_destroy(v);
  vector_destroy(c);
  vector_destroy(evens);
  vector_destroy(odds);
  vector_destroy(v2);
  vector_destroy(v3);
  vector_destroy(v4);
}

/* ================================================================== */
/*  Test: Empty on all operations (no panic)                           */
/* ================================================================== */
static void test_empty_operations(void) {
  TEST_GROUP("Empty Vector Operations");

  Vector(int) v = vector_init(int);

  TEST("for_each on empty");
  _vector_for_each(v, inc_fn);
  ASSERT(vector_len(v) == 0);
  PASS();

  TEST("find on empty returns -1");
  ASSERT(_vector_find(v, (void*)&(int){0}) == -1);
  PASS();

  TEST("find_if on empty returns -1");
  ASSERT(_vector_find_if(v, is_even) == -1);
  PASS();

  TEST("count on empty returns 0");
  ASSERT(_vector_count(v, (void*)&(int){0}) == 0);
  PASS();

  TEST("count_if on empty returns 0");
  ASSERT(_vector_count_if(v, is_even) == 0);
  PASS();

  TEST("all_of on empty returns true");
  ASSERT(_vector_all_of(v, is_even) == true);
  PASS();

  TEST("any_of on empty returns false");
  ASSERT(_vector_any_of(v, is_even) == false);
  PASS();

  TEST("none_of on empty returns true");
  ASSERT(_vector_none_of(v, is_even) == true);
  PASS();

  TEST("copy of empty");
  Vector(int) c = vector_copy(v);
  ASSERT(vector_len(c) == 0);
  PASS();
  vector_destroy(c);

  TEST("filter of empty");
  Vector(int) f = vector_filter(int, v, is_even);
  ASSERT(vector_len(f) == 0);
  PASS();
  vector_destroy(f);

  TEST("clear on empty");
  vector_clear(v);
  ASSERT(vector_len(v) == 0);
  PASS();

  TEST("sort on empty (no crash)");
  _vector_sort(v, cmp_int);
  PASS();

  TEST("unique on empty (no crash)");
  _vector_unique(v);
  PASS();

  vector_destroy(v);
}

/* ================================================================== */
/*  Main: Run all tests                                                */
/* ================================================================== */
int main(void) {
  printf("===== CSTL Vector Unit Tests =====\n");

  test_lifecycle();
  test_push();
  test_pop();
  test_insert();
  test_remove();
  test_at_set();
  test_front_back();
  test_clear();
  test_shrink_to_fit();
  test_find();
  test_find_if();
  test_count();
  test_predicates();
  test_for_each();
  test_bin_search();
  test_sort();
  test_unique();
  test_copy();
  test_filter();
  test_map();
  test_edge_cases();
  test_display_debug();
  test_combined();
  test_empty_operations();
  test_panics();

  printf("\n===== %s: %d failure(s) =====\n",
      failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED", failures);
  return failures ? 1 : 0;
}
