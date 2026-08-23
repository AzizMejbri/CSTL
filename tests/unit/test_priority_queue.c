#include <stl/collections/priority_queue.h>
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

static int cmp_int_desc(const void* a, const void* b) {
  int x = *(const int*)a, y = *(const int*)b;
  return (x > y) - (x < y);
}

static int cmp_double_desc(const void* a, const void* b) {
  double x = *(const double*)a, y = *(const double*)b;
  return (x > y) - (x < y);
}

static int cmp_char_desc(const void* a, const void* b) {
  char x = *(const char*)a, y = *(const char*)b;
  return (x > y) - (x < y);
}

static void expect_panic(const char* label, void (*fn)(void*), void* arg) {
  TEST(label);
  int pid = fork();
  if (pid == 0) { fn(arg); _exit(0); }
  int status;
  waitpid(pid, &status, 0);
  if (WIFEXITED(status) && WEXITSTATUS(status) == EXIT_FAILURE) PASS();
  else FAIL("expected panic did not occur");
}

static void panic_pop(void* pq)  { priority_queue_pop(int, pq); }
static void panic_peek(void* pq) { priority_queue_peek(int, pq); }

static void test_lifecycle(void) {
  TEST_GROUP("Lifecycle");

  TEST("priority_queue_init creates empty queue");
  PriorityQueue(int) pq = priority_queue_init(int, 16, cmp_int_desc);
  ASSERT(priority_queue_len(pq) == 0);
  ASSERT(priority_queue_is_empty(pq));
  PASS();
  priority_queue_destroy(pq);

  TEST("priority_queue_init with capacity 1");
  PriorityQueue(int) pq2 = priority_queue_init(int, 1, cmp_int_desc);
  ASSERT(priority_queue_is_empty(pq2));
  PASS();
  priority_queue_destroy(pq2);
}

static void test_push_pop(void) {
  TEST_GROUP("Push / Pop");

  TEST("push and pop single element");
  PriorityQueue(int) pq = priority_queue_init(int, 4, cmp_int_desc);
  priority_queue_push(int, pq, 42);
  ASSERT(!priority_queue_is_empty(pq));
  ASSERT(priority_queue_len(pq) == 1);
  int x = priority_queue_pop(int, pq);
  ASSERT_EQ(x, 42);
  ASSERT(priority_queue_is_empty(pq));
  PASS();
  priority_queue_destroy(pq);

  TEST("push multiple, pop in descending order");
  PriorityQueue(int) pq2 = priority_queue_init(int, 4, cmp_int_desc);
  priority_queue_push(int, pq2, 10);
  priority_queue_push(int, pq2, 30);
  priority_queue_push(int, pq2, 20);
  ASSERT(priority_queue_len(pq2) == 3);
  ASSERT_EQ(priority_queue_pop(int, pq2), 30);
  ASSERT_EQ(priority_queue_pop(int, pq2), 20);
  ASSERT_EQ(priority_queue_pop(int, pq2), 10);
  ASSERT(priority_queue_is_empty(pq2));
  PASS();
  priority_queue_destroy(pq2);

  TEST("push with duplicates");
  PriorityQueue(int) pq3 = priority_queue_init(int, 4, cmp_int_desc);
  priority_queue_push(int, pq3, 5);
  priority_queue_push(int, pq3, 5);
  priority_queue_push(int, pq3, 3);
  ASSERT_EQ(priority_queue_pop(int, pq3), 5);
  ASSERT_EQ(priority_queue_pop(int, pq3), 5);
  ASSERT_EQ(priority_queue_pop(int, pq3), 3);
  PASS();
  priority_queue_destroy(pq3);

  TEST("push triggers growth beyond initial capacity");
  PriorityQueue(int) pq4 = priority_queue_init(int, 2, cmp_int_desc);
  for (int i = 0; i < 100; i++) priority_queue_push(int, pq4, i);
  ASSERT(priority_queue_len(pq4) == 100);
  int prev = priority_queue_pop(int, pq4);
  for (int i = 1; i < 100; i++) {
    int cur = priority_queue_pop(int, pq4);
    ASSERT(cur <= prev);
    prev = cur;
  }
  PASS();
  priority_queue_destroy(pq4);

  TEST("pop all after many pushes");
  PriorityQueue(int) pq5 = priority_queue_init(int, 4, cmp_int_desc);
  for (int i = 0; i < 1000; i++) priority_queue_push(int, pq5, i * 3);
  ASSERT(priority_queue_len(pq5) == 1000);
  int expected = 999 * 3;
  for (int i = 0; i < 1000; i++) {
    int v = priority_queue_pop(int, pq5);
    ASSERT_EQ(v, expected);
    expected -= 3;
  }
  ASSERT(priority_queue_is_empty(pq5));
  PASS();
  priority_queue_destroy(pq5);
}

static void test_peek(void) {
  TEST_GROUP("Peek");

  TEST("peek returns max element without removing");
  PriorityQueue(int) pq = priority_queue_init(int, 4, cmp_int_desc);
  priority_queue_push(int, pq, 100);
  priority_queue_push(int, pq, 200);
  ASSERT_EQ(priority_queue_peek(int, pq), 200);
  ASSERT(priority_queue_len(pq) == 2);
  PASS();
  priority_queue_destroy(pq);

  TEST("peek after pop returns next max");
  PriorityQueue(int) pq2 = priority_queue_init(int, 4, cmp_int_desc);
  priority_queue_push(int, pq2, 1);
  priority_queue_push(int, pq2, 5);
  priority_queue_push(int, pq2, 3);
  ASSERT_EQ(priority_queue_peek(int, pq2), 5);
  priority_queue_pop(int, pq2);
  ASSERT_EQ(priority_queue_peek(int, pq2), 3);
  priority_queue_pop(int, pq2);
  ASSERT_EQ(priority_queue_peek(int, pq2), 1);
  PASS();
  priority_queue_destroy(pq2);
}

static void test_types(void) {
  TEST_GROUP("Types");

  TEST("double type");
  PriorityQueue(double) pq = priority_queue_init(double, 4, cmp_double_desc);
  priority_queue_push(double, pq, 1.5);
  priority_queue_push(double, pq, 3.5);
  priority_queue_push(double, pq, 2.5);
  ASSERT_EQ(priority_queue_pop(double, pq), 3.5);
  ASSERT_EQ(priority_queue_pop(double, pq), 2.5);
  ASSERT_EQ(priority_queue_pop(double, pq), 1.5);
  PASS();
  priority_queue_destroy(pq);

  TEST("char type with ordinal comparison");
  PriorityQueue(char) pc = priority_queue_init(char, 4, cmp_char_desc);
  priority_queue_push(char, pc, 'a');
  priority_queue_push(char, pc, 'c');
  priority_queue_push(char, pc, 'b');
  ASSERT_EQ(priority_queue_pop(char, pc), 'c');
  ASSERT_EQ(priority_queue_pop(char, pc), 'b');
  ASSERT_EQ(priority_queue_pop(char, pc), 'a');
  PASS();
  priority_queue_destroy(pc);
}

static void test_panics(void) {
  TEST_GROUP("Panics");

  PriorityQueue(int) empty = priority_queue_init(int, 4, cmp_int_desc);

  expect_panic("pop on empty", panic_pop, empty);
  expect_panic("peek on empty", panic_peek, empty);

  priority_queue_destroy(empty);
}

static void test_edge_cases(void) {
  TEST_GROUP("Edge Cases");

  TEST("single element, push then pop then push");
  PriorityQueue(int) pq = priority_queue_init(int, 4, cmp_int_desc);
  priority_queue_push(int, pq, 99);
  ASSERT_EQ(priority_queue_pop(int, pq), 99);
  priority_queue_push(int, pq, 42);
  ASSERT_EQ(priority_queue_pop(int, pq), 42);
  PASS();
  priority_queue_destroy(pq);

  TEST("descending input (already a heap)");
  PriorityQueue(int) pq2 = priority_queue_init(int, 4, cmp_int_desc);
  for (int i = 5; i >= 1; i--) priority_queue_push(int, pq2, i);
  for (int i = 5; i >= 1; i--) ASSERT_EQ(priority_queue_pop(int, pq2), i);
  PASS();
  priority_queue_destroy(pq2);

  TEST("ascending input (worst case)");
  PriorityQueue(int) pq3 = priority_queue_init(int, 4, cmp_int_desc);
  for (int i = 1; i <= 100; i++) priority_queue_push(int, pq3, i);
  for (int i = 100; i >= 1; i--) ASSERT_EQ(priority_queue_pop(int, pq3), i);
  PASS();
  priority_queue_destroy(pq3);
}

int main(void) {
  printf("===== CSTL PriorityQueue Unit Tests =====\n");

  test_lifecycle();
  test_push_pop();
  test_peek();
  test_types();
  test_panics();
  test_edge_cases();

  printf("\n===== %s: %d failure(s) =====\n",
      failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED", failures);
  return failures ? 1 : 0;
}
