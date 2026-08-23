#include <stl/collections/hashmap.h>
#include <stl/utils/config.h>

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

typedef struct { int x; double y; } Pair;

static size_t hash_mod_10(const void* key, size_t sz) {
  (void)sz;
  return *(const int*)key % 10;
}

static int eq_abs(const void* a, const void* b) {
  int x = *(const int*)a, y = *(const int*)b;
  return (x < 0 ? -x : x) - (y < 0 ? -y : y);
}

static size_t hash_abs(const void* key, size_t sz) {
  (void)sz;
  int v = *(const int*)key;
  return (size_t)(v < 0 ? -v : v);
}

static int sum_keys = 0;
static double sum_vals = 0.0;
static void sum_key_val(void* k, void* v) {
  sum_keys += *(int*)k;
  sum_vals += *(double*)v;
}

/* ================================================================== */
/*  Test: Lifecycle — init / destroy / with                            */
/* ================================================================== */
static void test_lifecycle(void) {
  TEST_GROUP("Lifecycle");

  TEST("hashmap_init creates empty hashmap");
  HashMap(int, double) m = hashmap_init(int, double);
  ASSERT(hashmap_len(m) == 0);
  ASSERT(hashmap_empty(m));
  PASS();
  hashmap_destroy(m);

  TEST("hashmap_with custom capacity");
  HashMap(int, double) m2 = hashmap_with(int, double, 32, NULL, NULL);
  ASSERT(hashmap_len(m2) == 0);
  ASSERT(hashmap_empty(m2));
  PASS();
  hashmap_destroy(m2);

  TEST("hashmap_with custom hash and eq");
  HashMap(int, double) m3 = hashmap_with(int, double, 16, hash_mod_10, eq_abs);
  ASSERT(hashmap_len(m3) == 0);
  PASS();
  hashmap_destroy(m3);
}

/* ================================================================== */
/*  Test: Insert / Get                                                  */
/* ================================================================== */
static void test_insert_get(void) {
  TEST_GROUP("Insert / Get");

  TEST("insert and get single entry");
  HashMap(int, double) m = hashmap_init(int, double);
  hashmap_insert(int, double, m, 1, 3.14);
  ASSERT(hashmap_len(m) == 1);
  double v = hashmap_get(int, double, m, 1);
  ASSERT_EQ(v, 3.14);
  PASS();

  TEST("insert multiple entries");
  hashmap_insert(int, double, m, 2, 2.71);
  hashmap_insert(int, double, m, 3, 1.41);
  ASSERT(hashmap_len(m) == 3);
  ASSERT_EQ(hashmap_get(int, double, m, 2), 2.71);
  ASSERT_EQ(hashmap_get(int, double, m, 3), 1.41);
  PASS();

  TEST("insert overwrites existing key");
  hashmap_insert(int, double, m, 1, 100.0);
  ASSERT(hashmap_len(m) == 3);
  ASSERT_EQ(hashmap_get(int, double, m, 1), 100.0);
  PASS();

  hashmap_destroy(m);

  TEST("insert triggers resize beyond load factor");
  HashMap(int, int) m2 = hashmap_with(int, int, 4, NULL, NULL);
  for (int i = 0; i < 10; i++) hashmap_insert(int, int, m2, i, i * 10);
  ASSERT(hashmap_len(m2) == 10);
  for (int i = 0; i < 10; i++) ASSERT_EQ(hashmap_get(int, int, m2, i), i * 10);
  PASS();
  hashmap_destroy(m2);

  TEST("insert many elements (1000)");
  HashMap(int, int) m3 = hashmap_init(int, int);
  for (int i = 0; i < 1000; i++) hashmap_insert(int, int, m3, i, i + 1000);
  ASSERT(hashmap_len(m3) == 1000);
  for (int i = 0; i < 1000; i++) ASSERT_EQ(hashmap_get(int, int, m3, i), i + 1000);
  PASS();
  hashmap_destroy(m3);
}

/* ================================================================== */
/*  Test: Contains                                                      */
/* ================================================================== */
static void test_contains(void) {
  TEST_GROUP("Contains");

  TEST("contains on empty map returns false");
  HashMap(int, double) m = hashmap_init(int, double);
  ASSERT(!hashmap_contains(int, m, 0));
  PASS();

  TEST("contains finds inserted keys");
  hashmap_insert(int, double, m, 10, 1.0);
  hashmap_insert(int, double, m, 20, 2.0);
  hashmap_insert(int, double, m, 30, 3.0);
  ASSERT(hashmap_contains(int, m, 10));
  ASSERT(hashmap_contains(int, m, 20));
  ASSERT(hashmap_contains(int, m, 30));
  PASS();

  TEST("contains returns false for missing key");
  ASSERT(!hashmap_contains(int, m, 99));
  PASS();

  TEST("contains after resize");
  for (int i = 0; i < 50; i++) hashmap_insert(int, double, m, i * 100, (double)i);
  for (int i = 0; i < 50; i++) ASSERT(hashmap_contains(int, m, i * 100));
  ASSERT(hashmap_contains(int, m, 10));
  PASS();
  hashmap_destroy(m);
}

/* ================================================================== */
/*  Test: Remove                                                        */
/* ================================================================== */
static void test_remove(void) {
  TEST_GROUP("Remove");

  TEST("remove existing key");
  HashMap(int, double) m = hashmap_init(int, double);
  hashmap_insert(int, double, m, 1, 10.0);
  hashmap_insert(int, double, m, 2, 20.0);
  hashmap_insert(int, double, m, 3, 30.0);
  ASSERT(hashmap_len(m) == 3);
  hashmap_remove(int, m, 2);
  ASSERT(hashmap_len(m) == 2);
  ASSERT(!hashmap_contains(int, m, 2));
  ASSERT(hashmap_contains(int, m, 1));
  ASSERT(hashmap_contains(int, m, 3));
  PASS();

  TEST("remove non-existent key is no-op");
  hashmap_remove(int, m, 999);
  ASSERT(hashmap_len(m) == 2);
  PASS();

  TEST("remove all keys leaves empty");
  hashmap_remove(int, m, 1);
  hashmap_remove(int, m, 3);
  ASSERT(hashmap_len(m) == 0);
  ASSERT(hashmap_empty(m));
  PASS();

  TEST("remove from empty map is no-op");
  hashmap_remove(int, m, 42);
  ASSERT(hashmap_len(m) == 0);
  PASS();

  TEST("insert after remove (tombstone reuse)");
  hashmap_insert(int, double, m, 100, 999.0);
  ASSERT(hashmap_len(m) == 1);
  ASSERT(hashmap_contains(int, m, 100));
  ASSERT_EQ(hashmap_get(int, double, m, 100), 999.0);
  PASS();
  hashmap_destroy(m);

  TEST("remove and re-insert cycle");
  HashMap(int, double) m2 = hashmap_init(int, double);
  for (int i = 0; i < 10; i++) hashmap_insert(int, double, m2, i, (double)i);
  for (int i = 0; i < 10; i += 2) hashmap_remove(int, m2, i);
  ASSERT(hashmap_len(m2) == 5);
  for (int i = 0; i < 10; i += 2) ASSERT(!hashmap_contains(int, m2, i));
  for (int i = 1; i < 10; i += 2) ASSERT(hashmap_contains(int, m2, i));
  for (int i = 0; i < 10; i += 2) hashmap_insert(int, double, m2, i + 100, (double)(i + 100));
  ASSERT(hashmap_len(m2) == 10);
  for (int i = 0; i < 10; i += 2) ASSERT_EQ(hashmap_get(int, double, m2, i + 100), (double)(i + 100));
  PASS();
  hashmap_destroy(m2);
}

/* ================================================================== */
/*  Test: Clear                                                         */
/* ================================================================== */
static void test_clear(void) {
  TEST_GROUP("Clear");

  TEST("clear empties the map");
  HashMap(int, double) m = hashmap_init(int, double);
  for (int i = 0; i < 20; i++) hashmap_insert(int, double, m, i, (double)i);
  ASSERT(hashmap_len(m) == 20);
  hashmap_clear(m);
  ASSERT(hashmap_len(m) == 0);
  ASSERT(hashmap_empty(m));
  ASSERT(!hashmap_contains(int, m, 0));
  PASS();

  TEST("insert after clear works");
  hashmap_insert(int, double, m, 55, 555.0);
  ASSERT(hashmap_len(m) == 1);
  ASSERT_EQ(hashmap_get(int, double, m, 55), 555.0);
  PASS();

  TEST("clear on empty map is no-op");
  hashmap_clear(m);
  ASSERT(hashmap_len(m) == 0);
  PASS();
  hashmap_destroy(m);
}

/* ================================================================== */
/*  Test: For Each                                                      */
/* ================================================================== */
static void test_for_each(void) {
  TEST_GROUP("For Each");

  TEST("for_each visits all entries");
  HashMap(int, double) m = hashmap_init(int, double);
  hashmap_insert(int, double, m, 1, 10.0);
  hashmap_insert(int, double, m, 2, 20.0);
  hashmap_insert(int, double, m, 3, 30.0);
  sum_keys = 0; sum_vals = 0.0;
  hashmap_for_each(int, double, m, sum_key_val);
  ASSERT(sum_keys == 1 + 2 + 3);
  ASSERT_EQ(sum_vals, 10.0 + 20.0 + 30.0);
  PASS();
  hashmap_destroy(m);

  TEST("for_each on empty map (no crash)");
  HashMap(int, double) empty = hashmap_init(int, double);
  sum_keys = 0;
  hashmap_for_each(int, double, empty, sum_key_val);
  ASSERT(sum_keys == 0);
  PASS();
  hashmap_destroy(empty);

  TEST("for_each after remove skips removed entries");
  HashMap(int, double) m2 = hashmap_init(int, double);
  for (int i = 0; i < 5; i++) hashmap_insert(int, double, m2, i, (double)i);
  hashmap_remove(int, m2, 2);
  hashmap_remove(int, m2, 4);
  sum_keys = 0;
  hashmap_for_each(int, double, m2, sum_key_val);
  ASSERT(sum_keys == 0 + 1 + 3);
  PASS();
  hashmap_destroy(m2);
}

/* ================================================================== */
/*  Test: Custom hash and equality                                      */
/* ================================================================== */
static void test_custom_hash_eq(void) {
  TEST_GROUP("Custom Hash / Eq");

  TEST("custom hash (mod 10)");
  HashMap(int, double) m = hashmap_with(int, double, 16, hash_mod_10, NULL);
  hashmap_insert(int, double, m, 11, 1.0);
  hashmap_insert(int, double, m, 21, 2.0);
  hashmap_insert(int, double, m, 31, 3.0);
  ASSERT(hashmap_len(m) == 3);
  ASSERT_EQ(hashmap_get(int, double, m, 11), 1.0);
  ASSERT_EQ(hashmap_get(int, double, m, 21), 2.0);
  ASSERT_EQ(hashmap_get(int, double, m, 31), 3.0);
  PASS();
  hashmap_destroy(m);

  TEST("custom eq (absolute value) treats ±key as equal");
  HashMap(int, double) m2 = hashmap_with(int, double, 16, hash_abs, eq_abs);
  hashmap_insert(int, double, m2, 5, 50.0);
  ASSERT(hashmap_len(m2) == 1);
  hashmap_insert(int, double, m2, -5, 100.0);
  ASSERT(hashmap_len(m2) == 1);
  ASSERT_EQ(hashmap_get(int, double, m2, 5), 100.0);
  ASSERT_EQ(hashmap_get(int, double, m2, -5), 100.0);
  PASS();
  hashmap_destroy(m2);

  TEST("custom hash and eq together");
  HashMap(int, double) m3 = hashmap_with(int, double, 8, hash_abs, eq_abs);
  hashmap_insert(int, double, m3, 7, 7.0);
  hashmap_insert(int, double, m3, -7, 77.0);
  ASSERT(hashmap_len(m3) == 1);
  ASSERT_EQ(hashmap_get(int, double, m3, 7), 77.0);
  hashmap_insert(int, double, m3, 17, 17.0);
  ASSERT(hashmap_len(m3) == 2);
  PASS();
  hashmap_destroy(m3);
}

/* ================================================================== */
/*  Test: Display / Debug                                               */
/* ================================================================== */
static void test_display_debug(void) {
  TEST_GROUP("Display / Debug");

  TEST("hashmap_display on non-empty map");
  HashMap(int, double) m = hashmap_init(int, double);
  hashmap_insert(int, double, m, 1, 1.5);
  hashmap_insert(int, double, m, 2, 2.5);
  hashmap_display(int, double, m);
  PASS();

  TEST("hashmap_debug on non-empty map");
  hashmap_debug(int, double, m);
  PASS();

  TEST("hashmap_display on empty map");
  HashMap(int, double) e = hashmap_init(int, double);
  hashmap_display(int, double, e);
  PASS();

  TEST("hashmap_debug on empty map");
  hashmap_debug(int, double, e);
  PASS();
  hashmap_destroy(m);
  hashmap_destroy(e);
}

/* ================================================================== */
/*  Test: String keys / struct values                                   */
/* ================================================================== */
static void test_string_pair(void) {
  TEST_GROUP("String / Struct");

  TEST("int -> Pair struct");
  HashMap(int, Pair) m = hashmap_init(int, Pair);
  Pair p1 = {1, 3.14}, p2 = {2, 2.71};
  _hashmap_insert((void**)&m, (void*)&(int){10}, (void*)&p1);
  _hashmap_insert((void**)&m, (void*)&(int){20}, (void*)&p2);
  ASSERT(hashmap_len(m) == 2);
  Pair out = hashmap_get(int, Pair, m, 10);
  ASSERT(out.x == 1 && out.y == 3.14);
  out = hashmap_get(int, Pair, m, 20);
  ASSERT(out.x == 2 && out.y == 2.71);
  PASS();
  hashmap_destroy(m);
}

/* ================================================================== */
/*  Test: Edge Cases                                                    */
/* ================================================================== */
static void test_edge_cases(void) {
  TEST_GROUP("Edge Cases");

  TEST("get on empty map panics");
  pid_t pid = fork();
  if (pid == 0) {
    HashMap(int, double) m = hashmap_init(int, double);
    hashmap_get(int, double, m, 1);
    exit(0);
  }
  int wstatus;
  waitpid(pid, &wstatus, 0);
  ASSERT(WIFEXITED(wstatus) && WEXITSTATUS(wstatus) == EXIT_FAILURE);
  PASS();

  TEST("large number of entries (10k)");
  HashMap(int, int) m = hashmap_init(int, int);
  for (int i = 0; i < 10000; i++) hashmap_insert(int, int, m, i, i * 2);
  ASSERT(hashmap_len(m) == 10000);
  for (int i = 0; i < 10000; i += 1000) ASSERT_EQ(hashmap_get(int, int, m, i), i * 2);
  PASS();
  hashmap_destroy(m);
}

/* ================================================================== */
/*  Test: Combined Operations                                           */
/* ================================================================== */
static void test_combined(void) {
  TEST_GROUP("Combined Operations");

  TEST("insert -> get -> contains -> remove -> contains cycle");
  HashMap(int, int) m = hashmap_init(int, int);
  for (int i = 0; i < 10; i++) hashmap_insert(int, int, m, i * 2, i);
  for (int i = 0; i < 10; i++) ASSERT_EQ(hashmap_get(int, int, m, i * 2), i);
  for (int i = 0; i < 10; i += 2) hashmap_remove(int, m, i * 2);
  for (int i = 0; i < 10; i += 2) ASSERT(!hashmap_contains(int, m, i * 2));
  for (int i = 1; i < 10; i += 2) ASSERT(hashmap_contains(int, m, i * 2));
  PASS();

  TEST("remove -> insert -> remove pattern (tombstone reuse)");
  hashmap_remove(int, m, 2);
  ASSERT(!hashmap_contains(int, m, 2));
  hashmap_insert(int, int, m, 2, 99);
  ASSERT_EQ(hashmap_get(int, int, m, 2), 99);
  hashmap_remove(int, m, 2);
  ASSERT(!hashmap_contains(int, m, 2));
  PASS();

  TEST("clear then re-insert");
  hashmap_clear(m);
  ASSERT(hashmap_len(m) == 0);
  for (int i = 0; i < 5; i++) hashmap_insert(int, int, m, i, i * 10);
  ASSERT(hashmap_len(m) == 5);
  for (int i = 0; i < 5; i++) ASSERT_EQ(hashmap_get(int, int, m, i), i * 10);
  PASS();
  hashmap_destroy(m);

  TEST("insert many then remove all then insert again");
  HashMap(int, int) m2 = hashmap_init(int, int);
  for (int i = 0; i < 100; i++) hashmap_insert(int, int, m2, i, i);
  ASSERT(hashmap_len(m2) == 100);
  for (int i = 0; i < 100; i++) hashmap_remove(int, m2, i);
  ASSERT(hashmap_len(m2) == 0);
  for (int i = 0; i < 100; i++) hashmap_insert(int, int, m2, i + 1000, i);
  ASSERT(hashmap_len(m2) == 100);
  for (int i = 0; i < 100; i++) ASSERT_EQ(hashmap_get(int, int, m2, i + 1000), i);
  PASS();
  hashmap_destroy(m2);
}

/* ================================================================== */
/*  Main: Run all tests                                                */
/* ================================================================== */
int main(void) {
  printf("===== CSTL HashMap Unit Tests =====\n");

  test_lifecycle();
  test_insert_get();
  test_contains();
  test_remove();
  test_clear();
  test_for_each();
  test_custom_hash_eq();
  test_display_debug();
  test_string_pair();
  test_edge_cases();
  test_combined();

  printf("\n===== %s: %d failure(s) =====\n",
      failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED", failures);
  return failures ? 1 : 0;
}
