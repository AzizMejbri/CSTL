#include <stl/collections/hashset.h>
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

static int sum = 0;
static void sum_int(void* p) { sum += *(int*)p; }

/* ================================================================== */
/*  Test: Lifecycle — init / destroy / with                            */
/* ================================================================== */
static void test_lifecycle(void) {
  TEST_GROUP("Lifecycle");

  TEST("hashset_init creates empty hashset");
  HashSet(int) s = hashset_init(int);
  ASSERT(hashset_len(s) == 0);
  ASSERT(hashset_empty(s));
  PASS();
  hashset_destroy(s);

  TEST("hashset_with custom capacity");
  HashSet(int) s2 = hashset_with(int, 32, NULL, NULL);
  ASSERT(hashset_len(s2) == 0);
  ASSERT(hashset_empty(s2));
  PASS();
  hashset_destroy(s2);

  TEST("hashset_with custom hash and eq");
  HashSet(int) s3 = hashset_with(int, 16, hash_mod_10, eq_abs);
  ASSERT(hashset_len(s3) == 0);
  PASS();
  hashset_destroy(s3);
}

/* ================================================================== */
/*  Test: Insert — basic, duplicates, growth                            */
/* ================================================================== */
static void test_insert(void) {
  TEST_GROUP("Insert");

  TEST("insert single element");
  HashSet(int) s = hashset_init(int);
  hashset_insert(int, s, 42);
  ASSERT(hashset_len(s) == 1);
  ASSERT(!hashset_empty(s));
  PASS();

  TEST("insert multiple distinct elements");
  hashset_insert(int, s, 1);
  hashset_insert(int, s, 2);
  hashset_insert(int, s, 3);
  ASSERT(hashset_len(s) == 4);
  PASS();

  TEST("insert duplicate is no-op / overwrite, length unchanged");
  hashset_insert(int, s, 42);
  ASSERT(hashset_len(s) == 4);
  PASS();

  TEST("insert triggers resize beyond load factor");
  HashSet(int) s2 = hashset_with(int, 4, NULL, NULL);
  for (int i = 0; i < 10; i++) hashset_insert(int, s2, i * 10);
  ASSERT(hashset_len(s2) == 10);
  for (int i = 0; i < 10; i++) ASSERT(hashset_contains(int, s2, i * 10));
  PASS();
  hashset_destroy(s);
  hashset_destroy(s2);

  TEST("insert many elements (1000)");
  HashSet(int) s3 = hashset_init(int);
  for (int i = 0; i < 1000; i++) hashset_insert(int, s3, i);
  ASSERT(hashset_len(s3) == 1000);
  PASS();
  hashset_destroy(s3);
}

/* ================================================================== */
/*  Test: Contains                                                      */
/* ================================================================== */
static void test_contains(void) {
  TEST_GROUP("Contains");

  TEST("contains on empty set returns false");
  HashSet(int) s = hashset_init(int);
  ASSERT(!hashset_contains(int, s, 0));
  PASS();

  TEST("contains finds inserted elements");
  hashset_insert(int, s, 10);
  hashset_insert(int, s, 20);
  hashset_insert(int, s, 30);
  ASSERT(hashset_contains(int, s, 10));
  ASSERT(hashset_contains(int, s, 20));
  ASSERT(hashset_contains(int, s, 30));
  PASS();

  TEST("contains returns false for missing element");
  ASSERT(!hashset_contains(int, s, 99));
  PASS();

  TEST("contains after resize (all elements still present)");
  for (int i = 0; i < 50; i++) hashset_insert(int, s, i * 100);
  for (int i = 0; i < 50; i++) ASSERT(hashset_contains(int, s, i * 100));
  ASSERT(hashset_contains(int, s, 10));
  ASSERT(hashset_contains(int, s, 20));
  ASSERT(hashset_contains(int, s, 30));
  PASS();
  hashset_destroy(s);
}

/* ================================================================== */
/*  Test: Remove                                                        */
/* ================================================================== */
static void test_remove(void) {
  TEST_GROUP("Remove");

  TEST("remove existing element");
  HashSet(int) s = hashset_init(int);
  hashset_insert(int, s, 1);
  hashset_insert(int, s, 2);
  hashset_insert(int, s, 3);
  ASSERT(hashset_len(s) == 3);
  hashset_remove(int, s, 2);
  ASSERT(hashset_len(s) == 2);
  ASSERT(!hashset_contains(int, s, 2));
  ASSERT(hashset_contains(int, s, 1));
  ASSERT(hashset_contains(int, s, 3));
  PASS();

  TEST("remove non-existent element is no-op");
  hashset_remove(int, s, 999);
  ASSERT(hashset_len(s) == 2);
  PASS();

  TEST("remove all elements leaves empty");
  hashset_remove(int, s, 1);
  hashset_remove(int, s, 3);
  ASSERT(hashset_len(s) == 0);
  ASSERT(hashset_empty(s));
  PASS();

  TEST("remove from empty set is no-op");
  hashset_remove(int, s, 42);
  ASSERT(hashset_len(s) == 0);
  PASS();

  TEST("insert after remove (tombstone reuse)");
  hashset_insert(int, s, 100);
  ASSERT(hashset_len(s) == 1);
  ASSERT(hashset_contains(int, s, 100));
  PASS();
  hashset_destroy(s);

  TEST("remove and re-insert cycle");
  HashSet(int) s2 = hashset_init(int);
  for (int i = 0; i < 10; i++) hashset_insert(int, s2, i);
  for (int i = 0; i < 10; i += 2) hashset_remove(int, s2, i);
  ASSERT(hashset_len(s2) == 5);
  for (int i = 0; i < 10; i += 2) ASSERT(!hashset_contains(int, s2, i));
  for (int i = 1; i < 10; i += 2) ASSERT(hashset_contains(int, s2, i));
  // re-insert into tombstone slots
  for (int i = 0; i < 10; i += 2) hashset_insert(int, s2, i + 100);
  ASSERT(hashset_len(s2) == 10);
  for (int i = 0; i < 10; i += 2) ASSERT(hashset_contains(int, s2, i + 100));
  PASS();
  hashset_destroy(s2);
}

/* ================================================================== */
/*  Test: Clear                                                         */
/* ================================================================== */
static void test_clear(void) {
  TEST_GROUP("Clear");

  TEST("clear empties the set");
  HashSet(int) s = hashset_init(int);
  for (int i = 0; i < 20; i++) hashset_insert(int, s, i);
  ASSERT(hashset_len(s) == 20);
  hashset_clear(s);
  ASSERT(hashset_len(s) == 0);
  ASSERT(hashset_empty(s));
  ASSERT(!hashset_contains(int, s, 0));
  PASS();

  TEST("insert after clear works");
  hashset_insert(int, s, 55);
  ASSERT(hashset_len(s) == 1);
  ASSERT(hashset_contains(int, s, 55));
  PASS();

  TEST("clear on empty set is no-op");
  hashset_clear(s);
  ASSERT(hashset_len(s) == 0);
  PASS();
  hashset_destroy(s);
}

/* ================================================================== */
/*  Test: For Each                                                      */
/* ================================================================== */
static void test_for_each(void) {
  TEST_GROUP("For Each");

  TEST("for_each visits all elements");
  HashSet(int) s = hashset_init(int);
  for (int i = 0; i < 5; i++) hashset_insert(int, s, i);
  sum = 0;
  hashset_for_each(int, s, sum_int);
  ASSERT(sum == 0 + 1 + 2 + 3 + 4);
  PASS();
  hashset_destroy(s);

  TEST("for_each on empty set (no crash)");
  HashSet(int) empty = hashset_init(int);
  sum = 0;
  hashset_for_each(int, empty, sum_int);
  ASSERT(sum == 0);
  PASS();
  hashset_destroy(empty);

  TEST("for_each after remove skips removed elements");
  HashSet(int) s2 = hashset_init(int);
  for (int i = 0; i < 5; i++) hashset_insert(int, s2, i);
  hashset_remove(int, s2, 2);
  hashset_remove(int, s2, 4);
  sum = 0;
  hashset_for_each(int, s2, sum_int);
  ASSERT(sum == 0 + 1 + 3);
  PASS();
  hashset_destroy(s2);
}

/* ================================================================== */
/*  Test: Custom hash and equality                                      */
/* ================================================================== */
static void test_custom_hash_eq(void) {
  TEST_GROUP("Custom Hash / Eq");

  TEST("custom hash (mod 10) groups keys by last digit");
  HashSet(int) s = hashset_with(int, 16, hash_mod_10, NULL);
  hashset_insert(int, s, 11);
  hashset_insert(int, s, 21);
  hashset_insert(int, s, 31);
  ASSERT(hashset_len(s) == 3);
  ASSERT(hashset_contains(int, s, 11));
  ASSERT(hashset_contains(int, s, 21));
  ASSERT(hashset_contains(int, s, 31));
  PASS();
  hashset_destroy(s);

  TEST("custom eq (absolute value) treats ±x as equal");
  HashSet(int) s2 = hashset_with(int, 16, hash_abs, eq_abs);
  hashset_insert(int, s2, 5);
  ASSERT(hashset_len(s2) == 1);
  // 5 and -5 are equal under eq_abs, so insert -5 should be a duplicate
  hashset_insert(int, s2, -5);
  ASSERT(hashset_len(s2) == 1);
  ASSERT(hashset_contains(int, s2, 5));
  ASSERT(hashset_contains(int, s2, -5));
  PASS();
  hashset_destroy(s2);

  TEST("custom hash and eq together");
  HashSet(int) s3 = hashset_with(int, 8, hash_abs, eq_abs);
  hashset_insert(int, s3, 7);
  hashset_insert(int, s3, -7);
  ASSERT(hashset_len(s3) == 1);
  hashset_insert(int, s3, 17);
  ASSERT(hashset_len(s3) == 2);
  PASS();
  hashset_destroy(s3);
}

/* ================================================================== */
/*  Test: Display / Debug                                               */
/* ================================================================== */
static void test_display_debug(void) {
  TEST_GROUP("Display / Debug");

  TEST("hashset_display on non-empty set");
  HashSet(int) s = hashset_init(int);
  for (int i = 0; i < 3; i++) hashset_insert(int, s, i);
  hashset_display(int, s);
  PASS();

  TEST("hashset_debug on non-empty set");
  hashset_debug(int, s);
  PASS();

  TEST("hashset_display on empty set");
  HashSet(int) e = hashset_init(int);
  hashset_display(int, e);
  PASS();

  TEST("hashset_debug on empty set");
  hashset_debug(int, e);
  PASS();
  hashset_destroy(s);
  hashset_destroy(e);
}

/* ================================================================== */
/*  Test: Edge Cases — struct, double, empty, single                   */
/* ================================================================== */
static void test_edge_cases(void) {
  TEST_GROUP("Edge Cases");

  TEST("struct type elements");
  HashSet(Pair) sp = hashset_init(Pair);
  Pair p1 = {1, 3.14}, p2 = {2, 2.71};
  _hashset_insert((void**)&sp, (void*)&p1);
  _hashset_insert((void**)&sp, (void*)&p2);
  ASSERT(hashset_len(sp) == 2);
  ASSERT(_hashset_contains(sp, (void*)&p1));
  ASSERT(_hashset_contains(sp, (void*)&p2));
  PASS();
  hashset_destroy(sp);

  TEST("double type elements");
  HashSet(double) sd = hashset_init(double);
  hashset_insert(double, sd, 3.14);
  hashset_insert(double, sd, 2.71);
  ASSERT(hashset_len(sd) == 2);
  ASSERT(hashset_contains(double, sd, 3.14));
  ASSERT(hashset_contains(double, sd, 2.71));
  PASS();
  hashset_destroy(sd);

  TEST("char type elements");
  HashSet(char) sc = hashset_init(char);
  hashset_insert(char, sc, 'a');
  hashset_insert(char, sc, 'b');
  hashset_insert(char, sc, 'c');
  ASSERT(hashset_len(sc) == 3);
  ASSERT(hashset_contains(char, sc, 'a'));
  ASSERT(hashset_contains(char, sc, 'b'));
  ASSERT(hashset_contains(char, sc, 'c'));
  ASSERT(!hashset_contains(char, sc, 'z'));
  PASS();
  hashset_destroy(sc);

  TEST("large number of elements (10k)");
  HashSet(int) vl = hashset_init(int);
  for (int i = 0; i < 10000; i++) hashset_insert(int, vl, i);
  ASSERT(hashset_len(vl) == 10000);
  for (int i = 0; i < 10000; i += 1000) ASSERT(hashset_contains(int, vl, i));
  PASS();
  hashset_destroy(vl);
}

/* ================================================================== */
/*  Test: Combined Operations                                           */
/* ================================================================== */
static void test_combined(void) {
  TEST_GROUP("Combined Operations");

  TEST("insert -> contains -> remove -> contains cycle");
  HashSet(int) s = hashset_init(int);
  for (int i = 0; i < 10; i++) hashset_insert(int, s, i * 2);
  for (int i = 0; i < 10; i++) ASSERT(hashset_contains(int, s, i * 2));
  for (int i = 0; i < 10; i += 2) hashset_remove(int, s, i * 2);
  for (int i = 0; i < 10; i += 2) ASSERT(!hashset_contains(int, s, i * 2));
  for (int i = 1; i < 10; i += 2) ASSERT(hashset_contains(int, s, i * 2));
  PASS();

  TEST("remove -> insert -> remove pattern (tombstone reuse)");
  hashset_remove(int, s, 2);
  ASSERT(!hashset_contains(int, s, 2));
  hashset_insert(int, s, 2);
  ASSERT(hashset_contains(int, s, 2));
  hashset_remove(int, s, 2);
  ASSERT(!hashset_contains(int, s, 2));
  PASS();

  TEST("clear then re-insert");
  hashset_clear(s);
  ASSERT(hashset_len(s) == 0);
  for (int i = 0; i < 5; i++) hashset_insert(int, s, i);
  ASSERT(hashset_len(s) == 5);
  for (int i = 0; i < 5; i++) ASSERT(hashset_contains(int, s, i));
  PASS();
  hashset_destroy(s);

  TEST("insert many then remove all then insert again");
  HashSet(int) s2 = hashset_init(int);
  for (int i = 0; i < 100; i++) hashset_insert(int, s2, i);
  ASSERT(hashset_len(s2) == 100);
  for (int i = 0; i < 100; i++) hashset_remove(int, s2, i);
  ASSERT(hashset_len(s2) == 0);
  for (int i = 0; i < 100; i++) hashset_insert(int, s2, i + 1000);
  ASSERT(hashset_len(s2) == 100);
  for (int i = 0; i < 100; i++) ASSERT(hashset_contains(int, s2, i + 1000));
  PASS();
  hashset_destroy(s2);
}

/* ================================================================== */
/*  Main: Run all tests                                                */
/* ================================================================== */
int main(void) {
  printf("===== CSTL HashSet Unit Tests =====\n");

  test_lifecycle();
  test_insert();
  test_contains();
  test_remove();
  test_clear();
  test_for_each();
  test_custom_hash_eq();
  test_display_debug();
  test_edge_cases();
  test_combined();

  printf("\n===== %s: %d failure(s) =====\n",
      failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED", failures);
  return failures ? 1 : 0;
}
