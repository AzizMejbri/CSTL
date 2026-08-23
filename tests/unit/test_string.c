#include <stl/utils/span.h>
#include <stl/utils/either.h>
#include <stl/utils/error.h>
#include <stl/utils/result.h>
#include <stl/utils/string.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static int failures = 0;

#define TEST_GROUP(name)  printf("\n=== %s ===\n", name)
#define TEST(name)        printf("  %-48s ", name); fflush(stdout)
#define PASS()            printf("PASSED\n")
#define FAIL(msg)         do { printf("FAILED: %s\n", msg); failures++; } while(0)
#define ASSERT(cond)      do { if (!(cond)) { FAIL(#cond); return; } } while(0)
#define ASSERT_EQ(a,b)    do { if ((a) != (b)) { FAIL(#a " == " #b); return; } } while(0)

/* ================================================================== */
/*  Span(T)                                                            */
/* ================================================================== */

static void test_span_lifecycle(void) {
  TEST_GROUP("Span — Lifecycle");

  TEST("span_from_array on int[]");
  int arr[] = {10, 20, 30};
  Span(int) s = span_from_array(int, arr);
  ASSERT_EQ(span_len(s), 3);
  ASSERT(span_data(int, s) == arr);
  PASS();

  TEST("span_from_parts with explicit length");
  Span(int) s2 = span_from_parts(int, arr, 2);
  ASSERT_EQ(span_len(s2), 2);
  PASS();

  TEST("span_empty returns zero-length span");
  Span(int) e = span_empty(int);
  ASSERT_EQ(span_len(e), 0);
  ASSERT(span_data(int, e) == NULL);
  PASS();
}

static void test_span_access(void) {
  TEST_GROUP("Span — Access");

  int arr[] = {10, 20, 30, 40, 50};
  Span(int) s = span_from_array(int, arr);

  TEST("span_at bounds-checked access");
  ASSERT_EQ(span_at(int, s, 0), 10);
  ASSERT_EQ(span_at(int, s, 4), 50);
  PASS();
}

static void test_span_subslice(void) {
  TEST_GROUP("Span — Sub-slicing");

  int arr[] = {10, 20, 30, 40, 50};
  Span(int) s = span_from_array(int, arr);

  TEST("span_first n elements");
  Span(int) h = span_first(int, s, 3);
  ASSERT_EQ(span_len(h), 3);
  ASSERT_EQ(span_at(int, h, 0), 10);
  ASSERT_EQ(span_at(int, h, 2), 30);
  PASS();

  TEST("span_last n elements");
  Span(int) t = span_last(int, s, 2);
  ASSERT_EQ(span_len(t), 2);
  ASSERT_EQ(span_at(int, t, 0), 40);
  ASSERT_EQ(span_at(int, t, 1), 50);
  PASS();

  TEST("span_subspan mid slice");
  Span(int) m = span_subspan(int, s, 1, 3);
  ASSERT_EQ(span_len(m), 3);
  ASSERT_EQ(span_at(int, m, 0), 20);
  ASSERT_EQ(span_at(int, m, 2), 40);
  PASS();

  TEST("span_as_bytes reinterprets memory");
  Span(char) bytes = span_as_bytes(int, s);
  ASSERT_EQ(span_len(bytes), (size_t)5 * sizeof(int));
  PASS();
}

static void test_span_iteration(void) {
  TEST_GROUP("Span — Iteration");

  int arr[] = {1, 2, 3, 4, 5};
  Span(int) s = span_from_array(int, arr);
  int sum = 0;

  TEST("span_for_each visits all elements");
  span_for_each(int, it, s) { sum += *it; }
  ASSERT_EQ(sum, 15);
  PASS();

  TEST("span_begin / span_end pointers");
  ASSERT(span_begin(int, s) == arr);
  ASSERT(span_end(int, s) == arr + 5);
  PASS();
}

/* ================================================================== */
/*  Either(L,R)                                                       */
/* ================================================================== */

static Either(int, double) fn_either_left_val(void) {
  return either_left(int, double, 42);
}

static Either(int, double) fn_either_right_val(void) {
  return either_right(int, double, 3.14);
}

static void test_either_lifecycle(void) {
  TEST_GROUP("Either — Lifecycle");

  TEST("either_left creates Left variant");
  Either(int, double) e = either_left(int, double, 10);
  ASSERT(either_is_left(e));
  ASSERT(!either_is_right(e));
  PASS();

  TEST("either_right creates Right variant");
  Either(int, double) e2 = either_right(int, double, 2.71);
  ASSERT(either_is_right(e2));
  ASSERT(!either_is_left(e2));
  PASS();

  TEST("either_unwrap_left extracts value");
  Either(int, double) e3 = either_left(int, double, 99);
  ASSERT_EQ(either_unwrap_left(int, e3), 99);
  PASS();

  TEST("either_unwrap_right extracts value");
  Either(int, double) e4 = either_right(int, double, 1.61);
  double diff = either_unwrap_right(double, e4) - 1.61;
  ASSERT(diff < 1e-9 && diff > -1e-9);
  PASS();
}

static void test_either_cross_function(void) {
  TEST_GROUP("Either — Cross-Function");

  TEST("return Either Left from function");
  Either(int, double) el = fn_either_left_val();
  ASSERT(either_is_left(el));
  ASSERT_EQ(either_unwrap_left(int, el), 42);
  PASS();

  TEST("return Either Right from function");
  Either(int, double) er = fn_either_right_val();
  ASSERT(either_is_right(er));
  double d = either_unwrap_right(double, er);
  ASSERT(fabs(d - 3.14) < 1e-9);
  PASS();
}

static void test_either_scoped(void) {
  TEST_GROUP("EitherScoped");

  TEST("either_scoped_left returns non-null");
  EitherScoped(int, double) e = either_scoped_left(int, double, 42);
  ASSERT(e != NULL);
  ASSERT_EQ(either_scoped_unwrap_left(int, e), 42);
  PASS();

  TEST("either_scoped_right returns non-null");
  EitherScoped(int, double) e2 = either_scoped_right(int, double, 2.71);
  ASSERT(e2 != NULL);
  double d = either_scoped_unwrap_right(double, e2);
  ASSERT(fabs(d - 2.71) < 1e-9);
  PASS();
}

/* ================================================================== */
/*  Error                                                              */
/* ================================================================== */

static void test_error(void) {
  TEST_GROUP("Error");

  TEST("error_new creates Error with code and message");
  Error err = error_new(42, "something went wrong");
  ASSERT_EQ(error_code(err), 42);
  ASSERT(strcmp(error_message(err), "something went wrong") == 0);
  PASS();

  TEST("error captures file and line");
  Error err2 = error_new(0, "test");
  ASSERT(error_file(err2) != NULL);
  ASSERT(error_line(err2) > 0);
  PASS();

  TEST("error_display does not crash");
  Error err3 = error_new(1, "display test");
  error_display(err3);
  PASS();
}

/* ================================================================== */
/*  Result(T,E)                                                        */
/* ================================================================== */

static Result(int, const char*) fn_result_ok(void) {
  return result_ok(int, const char*, 100);
}

static Result(int, const char*) fn_result_err(void) {
  return result_err(int, const char*, "fail");
}

static void test_result_lifecycle(void) {
  TEST_GROUP("Result — Lifecycle");

  TEST("result_ok creates Ok variant");
  Result(int, const char*) r = result_ok(int, const char*, 42);
  ASSERT(result_is_ok(r));
  ASSERT(!result_is_err(r));
  PASS();

  TEST("result_err creates Err variant");
  Result(int, const char*) r2 = result_err(int, const char*, "error");
  ASSERT(result_is_err(r2));
  ASSERT(!result_is_ok(r2));
  PASS();

  TEST("result_unwrap extracts Ok value");
  ASSERT_EQ(result_unwrap(int, r), 42);
  PASS();

  TEST("result_unwrap_err extracts Err value");
  ASSERT(strcmp(result_unwrap_err(const char*, r2), "error") == 0);
  PASS();

  TEST("result_unwrap_or on Ok returns value");
  ASSERT_EQ(result_unwrap_or(int, r, 0), 42);
  PASS();

  TEST("result_unwrap_or on Err returns default");
  ASSERT_EQ(result_unwrap_or(int, r2, 99), 99);
  PASS();
}

static void test_result_cross_function(void) {
  TEST_GROUP("Result — Cross-Function");

  TEST("return Result Ok from function");
  Result(int, const char*) r = fn_result_ok();
  ASSERT(result_is_ok(r));
  ASSERT_EQ(result_unwrap(int, r), 100);
  PASS();

  TEST("return Result Err from function");
  Result(int, const char*) r2 = fn_result_err();
  ASSERT(result_is_err(r2));
  ASSERT(strcmp(result_unwrap_err(const char*, r2), "fail") == 0);
  PASS();
}

static void test_result_scoped(void) {
  TEST_GROUP("ResultScoped");

  TEST("result_scoped_ok returns non-null");
  ResultScoped(int, const char*) r = result_scoped_ok(int, const char*, 42);
  ASSERT(result_scoped_is_ok(r));
  ASSERT(!result_scoped_is_err(r));
  ASSERT_EQ(result_scoped_unwrap(r), 42);
  PASS();

  TEST("result_scoped_err returns NULL");
  ResultScoped(int, const char*) r2 = result_scoped_err(int, const char*);
  ASSERT(result_scoped_is_err(r2));
  ASSERT(!result_scoped_is_ok(r2));
  PASS();

  TEST("result_scoped_unwrap_or on Ok");
  ResultScoped(int, const char*) r3 = result_scoped_ok(int, const char*, 25);
  ASSERT_EQ(result_scoped_unwrap_or(r3, 0), 25);
  PASS();

  TEST("result_scoped_unwrap_or on Err returns default");
  ResultScoped(int, const char*) r4 = result_scoped_err(int, const char*);
  ASSERT_EQ(result_scoped_unwrap_or(r4, 99), 99);
  PASS();
}

/* ================================================================== */
/*  String                                                             */
/* ================================================================== */

static void test_string_lifecycle(void) {
  TEST_GROUP("String — Lifecycle");

  TEST("string_init creates empty string");
  String s = string_init();
  ASSERT(string_empty(s));
  ASSERT_EQ(string_len(s), 0);
  ASSERT(string_capacity(s) > 0);
  ASSERT(strcmp(string_cstr(s), "") == 0);
  string_destroy(s);
  PASS();

  TEST("string_from_cstr creates string from literal");
  String s2 = string_from_cstr("hello");
  ASSERT_EQ(string_len(s2), 5);
  ASSERT(strcmp(string_cstr(s2), "hello") == 0);
  string_destroy(s2);
  PASS();

  TEST("string_from_slice creates string from bytes");
  String s3 = string_from_slice("world!", 5);
  ASSERT_EQ(string_len(s3), 5);
  ASSERT(strcmp(string_cstr(s3), "world") == 0);
  string_destroy(s3);
  PASS();

  TEST("string_copy creates independent deep copy");
  String orig = string_from_cstr("clone me");
  String copy = string_copy(orig);
  ASSERT(strcmp(string_cstr(copy), "clone me") == 0);
  string_destroy(orig);
  ASSERT(strcmp(string_cstr(copy), "clone me") == 0);
  string_destroy(copy);
  PASS();
}

static void test_string_mutation(void) {
  TEST_GROUP("String — Mutation");

  TEST("string_push_char appends");
  String s = string_from_cstr("hel");
  string_push_char(s, 'l');
  string_push_char(s, 'o');
  ASSERT_EQ(string_len(s), 5);
  ASSERT(strcmp(string_cstr(s), "hello") == 0);
  string_destroy(s);
  PASS();

  TEST("string_append concatenates");
  String s2 = string_from_cstr("foo");
  string_append(s2, "bar");
  ASSERT(strcmp(string_cstr(s2), "foobar") == 0);
  string_destroy(s2);
  PASS();

  TEST("string_push_str appends");
  String s3 = string_from_cstr("a");
  string_push_str(s3, "bc");
  ASSERT(strcmp(string_cstr(s3), "abc") == 0);
  string_destroy(s3);
  PASS();

  TEST("string_append_n appends only n bytes");
  String s4 = string_from_cstr("ab");
  string_append_n(s4, "cdefg", 2);
  ASSERT(strcmp(string_cstr(s4), "abcd") == 0);
  string_destroy(s4);
  PASS();

  TEST("string_insert inserts at position");
  String s5 = string_from_cstr("ab");
  string_insert(s5, 1, "xyz");
  ASSERT(strcmp(string_cstr(s5), "axyzb") == 0);
  string_destroy(s5);
  PASS();

  TEST("string_remove removes range");
  String s6 = string_from_cstr("hello");
  string_remove(s6, 1, 2);
  ASSERT(strcmp(string_cstr(s6), "hlo") == 0);
  string_destroy(s6);
  PASS();

  TEST("string_clear empties string");
  String s7 = string_from_cstr("clear me");
  string_clear(s7);
  ASSERT(string_empty(s7));
  ASSERT_EQ(string_len(s7), 0);
  string_destroy(s7);
  PASS();

  TEST("string_reserve increases capacity");
  String s8 = string_init();
  string_reserve(s8, 100);
  ASSERT(string_capacity(s8) >= 100);
  string_destroy(s8);
  PASS();

  TEST("string_resize grows and fills");
  String s9 = string_init();
  string_resize(s9, 5, 'x');
  ASSERT_EQ(string_len(s9), 5);
  ASSERT(strcmp(string_cstr(s9), "xxxxx") == 0);
  string_destroy(s9);
  PASS();
}

static void test_string_query(void) {
  TEST_GROUP("String — Query");

  String s = string_from_cstr("Hello, World!");

  TEST("string_at bounds-checked char access");
  ASSERT_EQ(string_at(s, 0), 'H');
  ASSERT_EQ(string_at(s, 7), 'W');
  ASSERT_EQ(string_at(s, 12), '!');
  PASS();

  TEST("string_find finds substring");
  ASSERT_EQ(string_find(s, "World"), 7);
  PASS();

  TEST("string_find returns -1 for missing");
  ASSERT_EQ(string_find(s, "xyz"), -1);
  PASS();

  TEST("string_rfind finds from end");
  String s2 = string_from_cstr("ababa");
  ASSERT_EQ(string_rfind(s2, "aba"), 2);
  string_destroy(s2);
  PASS();

  TEST("string_starts_with");
  ASSERT(string_starts_with(s, "Hello"));
  ASSERT(!string_starts_with(s, "World"));
  PASS();

  TEST("string_ends_with");
  ASSERT(string_ends_with(s, "World!"));
  ASSERT(!string_ends_with(s, "Hello"));
  PASS();

  string_destroy(s);
}

static void test_string_transform(void) {
  TEST_GROUP("String — Transform");

  TEST("string_trim removes leading/trailing whitespace");
  String s = string_from_cstr("  \thello  ");
  string_trim(s);
  ASSERT(strcmp(string_cstr(s), "hello") == 0);
  string_destroy(s);
  PASS();

  TEST("string_to_lower converts case");
  String s2 = string_from_cstr("HeLLo");
  string_to_lower(s2);
  ASSERT(strcmp(string_cstr(s2), "hello") == 0);
  string_destroy(s2);
  PASS();

  TEST("string_to_upper converts case");
  String s3 = string_from_cstr("HeLLo");
  string_to_upper(s3);
  ASSERT(strcmp(string_cstr(s3), "HELLO") == 0);
  string_destroy(s3);
  PASS();

  TEST("string_substring extracts range");
  String s4 = string_from_cstr("hello world");
  String sub = string_substring(s4, 0, 5);
  ASSERT(strcmp(string_cstr(sub), "hello") == 0);
  string_destroy(sub);
  string_destroy(s4);
  PASS();
}

static void test_string_combine(void) {
  TEST_GROUP("String — Combine");

  TEST("string_concat joins two strings");
  String a = string_from_cstr("foo");
  String b = string_from_cstr("bar");
  String c = string_concat(a, b);
  ASSERT(strcmp(string_cstr(c), "foobar") == 0);
  string_destroy(a);
  string_destroy(b);
  string_destroy(c);
  PASS();

  TEST("string_compare ordering");
  String x = string_from_cstr("a");
  String y = string_from_cstr("b");
  String z = string_from_cstr("a");
  ASSERT(string_compare(x, y) < 0);
  ASSERT(string_compare(y, x) > 0);
  ASSERT(string_compare(x, z) == 0);
  string_destroy(x);
  string_destroy(y);
  string_destroy(z);
  PASS();

  TEST("string_swap exchanges two strings");
  String p = string_from_cstr("first");
  String q = string_from_cstr("second");
  string_swap(p, q);
  ASSERT(strcmp(string_cstr(p), "second") == 0);
  ASSERT(strcmp(string_cstr(q), "first") == 0);
  string_destroy(p);
  string_destroy(q);
  PASS();
}

static void test_string_edge_cases(void) {
  TEST_GROUP("String — Edge Cases");

  TEST("empty string operations");
  String s = string_init();
  ASSERT(string_empty(s));
  string_push_char(s, 'a');
  ASSERT_EQ(string_len(s), 1);
  string_clear(s);
  ASSERT(string_empty(s));
  string_destroy(s);
  PASS();

  TEST("large string append");
  String s2 = string_init();
  for (int i = 0; i < 1000; i++) string_push_char(s2, 'x');
  ASSERT_EQ(string_len(s2), 1000);
  string_destroy(s2);
  PASS();

  TEST("append to empty string");
  String s3 = string_init();
  string_append(s3, "hello");
  ASSERT(strcmp(string_cstr(s3), "hello") == 0);
  string_destroy(s3);
  PASS();
}

/* ================================================================== */
/*  StringBuilder                                                      */
/* ================================================================== */

static void test_stringbuilder(void) {
  TEST_GROUP("StringBuilder");

  TEST("init creates empty builder");
  StringBuilder sb = stringbuilder_init();
  ASSERT_EQ(stringbuilder_len(&sb), 0);
  ASSERT(strcmp(stringbuilder_cstr(&sb), "") == 0);
  stringbuilder_destroy(&sb);
  PASS();

  TEST("push appends C string");
  StringBuilder sb2 = stringbuilder_init();
  stringbuilder_push(&sb2, "hello");
  stringbuilder_push(&sb2, " world");
  ASSERT(strcmp(stringbuilder_cstr(&sb2), "hello world") == 0);
  stringbuilder_destroy(&sb2);
  PASS();

  TEST("push_char appends single char");
  StringBuilder sb3 = stringbuilder_init();
  stringbuilder_push_char(&sb3, 'a');
  stringbuilder_push_char(&sb3, 'b');
  ASSERT(strcmp(stringbuilder_cstr(&sb3), "ab") == 0);
  stringbuilder_destroy(&sb3);
  PASS();

  TEST("push_int formats integer");
  StringBuilder sb4 = stringbuilder_init();
  stringbuilder_push_int(&sb4, 42);
  ASSERT(strcmp(stringbuilder_cstr(&sb4), "42") == 0);
  stringbuilder_push_int(&sb4, -1);
  ASSERT(strcmp(stringbuilder_cstr(&sb4), "42-1") == 0);
  stringbuilder_destroy(&sb4);
  PASS();

  TEST("push_float formats double");
  StringBuilder sb5 = stringbuilder_init();
  stringbuilder_push_float(&sb5, 3.14);
  ASSERT(strlen(stringbuilder_cstr(&sb5)) > 0);
  stringbuilder_destroy(&sb5);
  PASS();

  TEST("push_hex formats hex");
  StringBuilder sb6 = stringbuilder_init();
  stringbuilder_push_hex(&sb6, 255);
  ASSERT(strcmp(stringbuilder_cstr(&sb6), "0xff") == 0);
  stringbuilder_destroy(&sb6);
  PASS();

  TEST("clear resets builder");
  StringBuilder sb7 = stringbuilder_init();
  stringbuilder_push(&sb7, "clear me");
  stringbuilder_clear(&sb7);
  ASSERT_EQ(stringbuilder_len(&sb7), 0);
  ASSERT(strcmp(stringbuilder_cstr(&sb7), "") == 0);
  stringbuilder_destroy(&sb7);
  PASS();

  TEST("to_string transfers ownership");
  StringBuilder sb8 = stringbuilder_init();
  stringbuilder_push(&sb8, "owned");
  String s = stringbuilder_to_string(&sb8);
  ASSERT(strcmp(string_cstr(s), "owned") == 0);
  ASSERT(stringbuilder_len(&sb8) == 0);
  string_destroy(s);
  stringbuilder_destroy(&sb8);
  PASS();

  TEST("reserve pre-allocates capacity");
  StringBuilder sb9 = stringbuilder_init();
  stringbuilder_reserve(&sb9, 100);
  ASSERT(stringbuilder_capacity(&sb9) >= 100);
  stringbuilder_destroy(&sb9);
  PASS();
}

/* ================================================================== */
/*  Main                                                               */
/* ================================================================== */

int main(void) {
  printf("===== CSTL New Components Unit Tests =====\n");

  test_span_lifecycle();
  test_span_access();
  test_span_subslice();
  test_span_iteration();

  test_either_lifecycle();
  test_either_cross_function();
  test_either_scoped();

  test_error();

  test_result_lifecycle();
  test_result_cross_function();
  test_result_scoped();

  test_string_lifecycle();
  test_string_mutation();
  test_string_query();
  test_string_transform();
  test_string_combine();
  test_string_edge_cases();
  test_stringbuilder();

  printf("\n===== %s: %d failure(s) =====\n",
      failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED", failures);
  return failures ? 1 : 0;
}
