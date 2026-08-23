#include <stl/ptr/box.h>
#include <stl/utils/config.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures = 0;

#define TEST_GROUP(name)  printf("\n=== %s ===\n", name)
#define TEST(name)        printf("  %-44s ", name); fflush(stdout)
#define PASS()            printf(CSTL_LOGGER_GREEN "PASSED" CSTL_LOGGER_RESET CSTL_LOGGER_ENDL)
#define FAIL(msg)         do { printf("FAILED: %s\n", msg); failures++; } while(0)
#define ASSERT(cond)      do { if (!(cond)) { FAIL(#cond); return; } } while(0)
#define ASSERT_EQ(a,b)    do { if ((a) != (b)) { FAIL(#a " == " #b); return; } } while(0)

typedef struct { int x; double y; } Pair;

static void test_lifecycle(void) {
  TEST_GROUP("Lifecycle");

  TEST("box_new creates heap-allocated int");
  Box(int) b = box_new(int, 42);
  ASSERT(b != NULL);
  ASSERT(box_deref(int, b) == 42);
  PASS();
  box_delete(b);

  TEST("box_new with zero value");
  Box(int) b2 = box_new(int, 0);
  ASSERT(box_deref(int, b2) == 0);
  PASS();
  box_delete(b2);
}

static void test_types(void) {
  TEST_GROUP("Types");

  TEST("double");
  Box(double) b = box_new(double, 3.14);
  ASSERT(box_deref(double, b) == 3.14);
  PASS();
  box_delete(b);

  TEST("char");
  Box(char) c = box_new(char, 'Z');
  ASSERT(box_deref(char, c) == 'Z');
  PASS();
  box_delete(c);

  TEST("struct type");
  Pair pval = {1, 2.5};
  Box(Pair) p = box_new(Pair, pval);
  ASSERT(box_deref(Pair, p).x == 1);
  ASSERT(box_deref(Pair, p).y == 2.5);
  PASS();
  box_delete(p);

  TEST("pointer type (const char*)");
  const char* msg = "hello";
  Box(const char*) s = box_new(const char*, msg);
  ASSERT(box_deref(const char*, s) == msg);
  PASS();
  box_delete(s);
}

static void test_mutation(void) {
  TEST_GROUP("Mutation");

  TEST("modify through deref");
  Box(int) b = box_new(int, 10);
  box_deref(int, b) = 99;
  ASSERT(box_deref(int, b) == 99);
  PASS();
  box_delete(b);

  TEST("modify struct field");
  Pair pval2 = {1, 2.0};
  Box(Pair) p = box_new(Pair, pval2);
  box_deref(Pair, p).x = 777;
  box_deref(Pair, p).y = 888.0;
  ASSERT(box_deref(Pair, p).x == 777);
  ASSERT(box_deref(Pair, p).y == 888.0);
  PASS();
  box_delete(p);
}

static void test_edge_cases(void) {
  TEST_GROUP("Edge Cases");

  TEST("negative values");
  Box(int) b = box_new(int, -42);
  ASSERT(box_deref(int, b) == -42);
  PASS();
  box_delete(b);

  TEST("large values");
  Box(int) b2 = box_new(int, 2147483647);
  ASSERT(box_deref(int, b2) == 2147483647);
  PASS();
  box_delete(b2);
}

int main(void) {
  printf("===== CSTL Box Unit Tests =====\n");

  test_lifecycle();
  test_types();
  test_mutation();
  test_edge_cases();

  printf("\n===== %s: %d failure(s) =====\n",
      failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED", failures);
  return failures ? 1 : 0;
}
