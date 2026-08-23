#include <stl/loggers/logger.h>
#include <stl/utils/config.h>

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

static int failures = 0;

#define TEST_GROUP(name)  printf("\n=== %s ===\n", name)
#define TEST(name)        printf("  %-44s ", name); fflush(stdout)
#define PASS()            printf(CSTL_LOGGER_GREEN "PASSED" CSTL_LOGGER_RESET CSTL_LOGGER_ENDL)
#define FAIL(msg)         do { printf("FAILED: %s\n", msg); failures++; } while(0)
#define ASSERT(cond)      do { if (!(cond)) { FAIL(#cond); return; } } while(0)
#define ASSERT_EQ(a,b)    do { if ((a) != (b)) { FAIL(#a " == " #b); return; } } while(0)

static void test_log_levels(void) {
  TEST_GROUP("Log Levels");

  TEST("debug");
  debug("hello %s", "world");
  PASS();

  TEST("log_");
  log_("test log message");
  PASS();

  TEST("info");
  info("info message");
  PASS();

  TEST("success");
  success("success message");
  PASS();

  TEST("warn");
  warn("warn message");
  PASS();

  TEST("error");
  error("error message");
  PASS();

  TEST("critical");
  critical("critical message");
  PASS();
}

static void test_formatting(void) {
  TEST_GROUP("Formatting");

  TEST("int formatting");
  info("int: %d", 42);
  PASS();

  TEST("float formatting");
  info("float: %f", 3.14);
  PASS();

  TEST("string formatting");
  info("string: %s", "test");
  PASS();

  TEST("multiple args");
  info("multi: %d %s %f", 1, "two", 3.0);
  PASS();
}

int main(void) {
  printf("===== CSTL Logger Unit Tests =====\n");

  test_log_levels();
  test_formatting();

  printf("\n===== %s: %d failure(s) =====\n",
      failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED", failures);
  return failures ? 1 : 0;
}
