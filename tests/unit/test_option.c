#include <stl/utils/option.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures = 0;

#define TEST_GROUP(name)  printf("\n=== %s ===\n", name)
#define TEST(name)        printf("  %-48s ", name); fflush(stdout)
#define PASS()            printf("PASSED\n")
#define FAIL(msg)         do { printf("FAILED: %s\n", msg); failures++; } while(0)
#define ASSERT(cond)      do { if (!(cond)) { FAIL(#cond); return; } } while(0)
#define ASSERT_EQ(a,b)    do { if ((a) != (b)) { FAIL(#a " == " #b); return; } } while(0)

typedef struct { int x; double y; } Pair;

static int dbl_eq(double a, double b) {
  double diff = a - b;
  return diff < 0 ? -diff < 1e-9 : diff < 1e-9;
}

/* ================================================================== */
/*  Option(T)  — struct-based, safe across function boundaries          */
/* ================================================================== */

static Option(int) fn_ret_some(void) { return option_some(int, 420); }
static Option(int) fn_ret_none(void) { return option_none(int); }
static void fn_mut_option(Option(int)* out) { *out = option_some(int, 69); }

static Pair fn_mut_pair(Pair p) { return p; }  /* identity, tests struct copy */

static void test_option_lifecycle(void) {
  TEST_GROUP("Option — Lifecycle");

  TEST("option_some returns some");
  Option(int) x = option_some(int, 42);
  ASSERT(option_is_some(x));
  ASSERT(!option_is_none(x));
  PASS();

  TEST("option_some contains the value");
  ASSERT_EQ(option_unwrap(int, x), 42);
  PASS();

  TEST("option_none returns none");
  Option(int) n = option_none(int);
  ASSERT(option_is_none(n));
  ASSERT(!option_is_some(n));
  PASS();

  TEST("option_some with zero value");
  Option(int) z = option_some(int, 0);
  ASSERT(option_is_some(z));
  ASSERT_EQ(option_unwrap(int, z), 0);
  PASS();
}

static void test_option_unwrap(void) {
  TEST_GROUP("Option — Unwrap");

  TEST("option_unwrap on some returns value");
  Option(int) x = option_some(int, 42);
  ASSERT_EQ(option_unwrap(int, x), 42);
  PASS();

  TEST("option_unwrap on negative");
  Option(int) y = option_some(int, -10);
  ASSERT_EQ(option_unwrap(int, y), -10);
  PASS();

  TEST("option_unwrap_or on some returns value");
  Option(int) x2 = option_some(int, 25);
  ASSERT_EQ(option_unwrap_or(int, x2, 0), 25);
  PASS();

  TEST("option_unwrap_or on none returns default");
  Option(int) n = option_none(int);
  ASSERT_EQ(option_unwrap_or(int, n, 99), 99);
  PASS();

  TEST("option_unwrap_or on none, negative default");
  ASSERT_EQ(option_unwrap_or(int, n, -1), -1);
  PASS();
}

static void test_option_cross_function(void) {
  TEST_GROUP("Option — Cross-Function Safety");

  TEST("return Option from function (Some)");
  Option(int) x = fn_ret_some();
  ASSERT(option_is_some(x));
  ASSERT_EQ(option_unwrap(int, x), 420);
  PASS();

  TEST("return Option from function (None)");
  Option(int) n = fn_ret_none();
  ASSERT(option_is_none(n));
  PASS();

  TEST("mutate Option through out-parameter");
  Option(int) y;
  fn_mut_option(&y);
  ASSERT(option_is_some(y));
  ASSERT_EQ(option_unwrap(int, y), 69);
  PASS();
}

static void test_option_types(void) {
  TEST_GROUP("Option — Types");

  TEST("Option(double)");
  Option(double) d = option_some(double, 3.14159);
  ASSERT(option_is_some(d));
  ASSERT(dbl_eq(option_unwrap(double, d), 3.14159));
  PASS();

  TEST("Option(double) none");
  Option(double) dn = option_none(double);
  ASSERT(option_is_none(dn));
  PASS();

  TEST("Option(char)");
  Option(char) c = option_some(char, 'A');
  ASSERT_EQ(option_unwrap(char, c), 'A');
  PASS();

  TEST("Option(Pair) struct");
  Pair p = {10, 2.718};
  Option(Pair) op = option_some(Pair, p);
  ASSERT(option_is_some(op));
  ASSERT_EQ(option_unwrap(Pair, op).x, 10);
  ASSERT(dbl_eq(option_unwrap(Pair, op).y, 2.718));
  PASS();

  TEST("Option(const char*) string pointer");
  const char* hello = "hello";
  Option(const char*) sp = option_some(const char*, hello);
  ASSERT(strcmp(option_unwrap(const char*, sp), "hello") == 0);
  PASS();

  TEST("Pair returned from function preserves value");
  Pair p2 = {42, 3.14};
  Pair p3 = fn_mut_pair(p2);
  ASSERT_EQ(p3.x, 42);
  ASSERT(dbl_eq(p3.y, 3.14));
  PASS();
}

static void test_option_edge_cases(void) {
  TEST_GROUP("Option — Edge Cases");

  TEST("int maximum");
  Option(int) x = option_some(int, 2147483647);
  ASSERT_EQ(option_unwrap(int, x), 2147483647);
  PASS();

  TEST("int minimum");
  Option(int) y = option_some(int, -2147483647 - 1);
  ASSERT_EQ(option_unwrap(int, y), -2147483647 - 1);
  PASS();

  TEST("unsigned char max");
  Option(unsigned char) uc = option_some(unsigned char, 255);
  ASSERT_EQ(option_unwrap(unsigned char, uc), 255);
  PASS();

  TEST("long long");
  Option(long long) ll = option_some(long long, 9223372036854775807LL);
  ASSERT_EQ(option_unwrap(long long, ll), 9223372036854775807LL);
  PASS();

  TEST("multiple independent values");
  Option(int) a = option_some(int, 1);
  Option(int) b = option_some(int, 2);
  Option(int) c = option_some(int, 3);
  ASSERT_EQ(option_unwrap(int, a), 1);
  ASSERT_EQ(option_unwrap(int, b), 2);
  ASSERT_EQ(option_unwrap(int, c), 3);
  PASS();

  TEST("unwrap_or with expression as default");
  Option(int) n = option_none(int);
  int fallback = 100;
  ASSERT_EQ(option_unwrap_or(int, n, fallback * 2), 200);
  PASS();
}

/* ================================================================== */
/*  OptionScoped(T)  — zero-overhead, scope-bound                       */
/* ================================================================== */

static void test_scoped_lifecycle(void) {
  TEST_GROUP("OptionScoped — Lifecycle");

  TEST("option_scoped_some returns non-null");
  OptionScoped(int) x = option_scoped_some(int, 42);
  ASSERT(option_scoped_is_some(x));
  ASSERT(!option_scoped_is_none(x));
  PASS();

  TEST("option_scoped_some contains value");
  ASSERT_EQ(option_scoped_unwrap(int, x), 42);
  PASS();

  TEST("option_scoped_none returns NULL");
  OptionScoped(int) n = option_scoped_none(int);
  ASSERT(option_scoped_is_none(n));
  ASSERT(!option_scoped_is_some(n));
  PASS();

  TEST("zero value");
  OptionScoped(int) z = option_scoped_some(int, 0);
  ASSERT(option_scoped_is_some(z));
  ASSERT_EQ(option_scoped_unwrap(int, z), 0);
  PASS();
}

static void test_scoped_unwrap(void) {
  TEST_GROUP("OptionScoped — Unwrap");

  TEST("unwrap on some");
  OptionScoped(int) x = option_scoped_some(int, 42);
  ASSERT_EQ(option_scoped_unwrap(int, x), 42);
  PASS();

  TEST("unwrap on negative");
  OptionScoped(int) y = option_scoped_some(int, -10);
  ASSERT_EQ(option_scoped_unwrap(int, y), -10);
  PASS();

  TEST("unwrap_or on some");
  OptionScoped(int) x2 = option_scoped_some(int, 25);
  ASSERT_EQ(option_scoped_unwrap_or(int, x2, 0), 25);
  PASS();

  TEST("unwrap_or on none returns default");
  OptionScoped(int) n = option_scoped_none(int);
  ASSERT_EQ(option_scoped_unwrap_or(int, n, 99), 99);
  PASS();
}

static void test_scoped_types(void) {
  TEST_GROUP("OptionScoped — Types");

  TEST("double");
  OptionScoped(double) d = option_scoped_some(double, 3.14159);
  ASSERT(dbl_eq(option_scoped_unwrap(double, d), 3.14159));
  PASS();

  TEST("char");
  OptionScoped(char) c = option_scoped_some(char, 'A');
  ASSERT_EQ(option_scoped_unwrap(char, c), 'A');
  PASS();

  TEST("Pair struct");
  Pair p = {10, 2.718};
  OptionScoped(Pair) op = option_scoped_some(Pair, p);
  ASSERT_EQ(option_scoped_unwrap(Pair, op).x, 10);
  PASS();

  TEST("const char* pointer");
  const char* hello = "hello";
  OptionScoped(const char*) sp = option_scoped_some(const char*, hello);
  ASSERT(strcmp(option_scoped_unwrap(const char*, sp), "hello") == 0);
  PASS();

  TEST("nested OptionScoped(OptionScoped(int))");
  OptionScoped(OptionScoped(int)) inner =
    option_scoped_some(OptionScoped(int), option_scoped_some(int, 42));
  ASSERT(option_scoped_is_some(inner));
  OptionScoped(int) iv = option_scoped_unwrap(OptionScoped(int), inner);
  ASSERT(option_scoped_is_some(iv));
  ASSERT_EQ(option_scoped_unwrap(int, iv), 42);
  PASS();
}

static void test_scoped_same_scope(void) {
  TEST_GROUP("OptionScoped — Same-Scope (safe)");

  TEST("pass to helper in same scope");
  OptionScoped(int) x = option_scoped_some(int, 7);
  ASSERT(option_scoped_is_some(x));
  ASSERT_EQ(option_scoped_unwrap(int, x), 7);
  PASS();

  TEST("modify through pointer in same scope");
  OptionScoped(int) y = option_scoped_some(int, 10);
  int* p = y;
  *p = 20;
  ASSERT_EQ(option_scoped_unwrap(int, y), 20);
  PASS();
}

/* ================================================================== */
/*  Main                                                               */
/* ================================================================== */
int main(void) {
  printf("===== CSTL Option Unit Tests =====\n");

  test_option_lifecycle();
  test_option_unwrap();
  test_option_cross_function();
  test_option_types();
  test_option_edge_cases();

  test_scoped_lifecycle();
  test_scoped_unwrap();
  test_scoped_types();
  test_scoped_same_scope();

  printf("\n===== %s: %d failure(s) =====\n",
      failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED", failures);
  return failures ? 1 : 0;
}
