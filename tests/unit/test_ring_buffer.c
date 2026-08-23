#include <stl/collections/ring_buffer.h>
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

static void expect_panic(const char* label, void (*fn)(void*), void* arg) {
  TEST(label);
  int pid = fork();
  if (pid == 0) { fn(arg); _exit(0); }
  int status;
  waitpid(pid, &status, 0);
  if (WIFEXITED(status) && WEXITSTATUS(status) == EXIT_FAILURE) PASS();
  else FAIL("expected panic did not occur");
}

static void panic_pop(void* rb)  { ringbuffer_pop(int, rb); }
static void panic_peek(void* rb) { ringbuffer_peek(int, rb); }

static void test_lifecycle(void) {
  TEST_GROUP("Lifecycle");

  TEST("ringbuffer_init creates empty buffer");
  RingBuffer(int) rb = ringbuffer_init(int, 4);
  ASSERT(ringbuffer_len(rb) == 0);
  ASSERT(ringbuffer_capacity(rb) == 4);
  ASSERT(ringbuffer_is_empty(rb));
  ASSERT(!ringbuffer_is_full(rb));
  PASS();
  ringbuffer_destroy(rb);

  TEST("ringbuffer_init with capacity 1");
  RingBuffer(int) rb2 = ringbuffer_init(int, 1);
  ASSERT(ringbuffer_capacity(rb2) == 1);
  ASSERT(ringbuffer_is_empty(rb2));
  PASS();
  ringbuffer_destroy(rb2);
}

static void test_push_pop(void) {
  TEST_GROUP("Push / Pop");

  TEST("push and pop single element");
  RingBuffer(int) rb = ringbuffer_init(int, 4);
  ringbuffer_push(int, rb, 42);
  ASSERT(!ringbuffer_is_empty(rb));
  ASSERT(ringbuffer_len(rb) == 1);
  int x = ringbuffer_pop(int, rb);
  ASSERT_EQ(x, 42);
  ASSERT(ringbuffer_is_empty(rb));
  PASS();
  ringbuffer_destroy(rb);

  TEST("push multiple, pop in FIFO order");
  RingBuffer(int) rb2 = ringbuffer_init(int, 4);
  ringbuffer_push(int, rb2, 10);
  ringbuffer_push(int, rb2, 20);
  ringbuffer_push(int, rb2, 30);
  ASSERT(ringbuffer_len(rb2) == 3);
  ASSERT_EQ(ringbuffer_pop(int, rb2), 10);
  ASSERT_EQ(ringbuffer_pop(int, rb2), 20);
  ASSERT_EQ(ringbuffer_pop(int, rb2), 30);
  ASSERT(ringbuffer_is_empty(rb2));
  PASS();
  ringbuffer_destroy(rb2);

  TEST("push up to capacity");
  RingBuffer(int) rb3 = ringbuffer_init(int, 3);
  ringbuffer_push(int, rb3, 1);
  ringbuffer_push(int, rb3, 2);
  ringbuffer_push(int, rb3, 3);
  ASSERT(ringbuffer_is_full(rb3));
  ASSERT_EQ(ringbuffer_pop(int, rb3), 1);
  ASSERT_EQ(ringbuffer_pop(int, rb3), 2);
  ASSERT_EQ(ringbuffer_pop(int, rb3), 3);
  PASS();
  ringbuffer_destroy(rb3);

  TEST("push overwrites oldest when full");
  RingBuffer(int) rb4 = ringbuffer_init(int, 3);
  ringbuffer_push(int, rb4, 1);
  ringbuffer_push(int, rb4, 2);
  ringbuffer_push(int, rb4, 3);
  ringbuffer_push(int, rb4, 4);
  ASSERT(ringbuffer_len(rb4) == 3);
  ASSERT_EQ(ringbuffer_pop(int, rb4), 2);
  ASSERT_EQ(ringbuffer_pop(int, rb4), 3);
  ASSERT_EQ(ringbuffer_pop(int, rb4), 4);
  PASS();
  ringbuffer_destroy(rb4);

  TEST("push overwrites multiple times");
  RingBuffer(int) rb5 = ringbuffer_init(int, 2);
  ringbuffer_push(int, rb5, 1);
  ringbuffer_push(int, rb5, 2);
  ringbuffer_push(int, rb5, 3);
  ringbuffer_push(int, rb5, 4);
  ASSERT_EQ(ringbuffer_pop(int, rb5), 3);
  ASSERT_EQ(ringbuffer_pop(int, rb5), 4);
  PASS();
  ringbuffer_destroy(rb5);
}

static void test_peek(void) {
  TEST_GROUP("Peek");

  TEST("peek returns first element without removing");
  RingBuffer(int) rb = ringbuffer_init(int, 4);
  ringbuffer_push(int, rb, 100);
  ringbuffer_push(int, rb, 200);
  ASSERT_EQ(ringbuffer_peek(int, rb), 100);
  ASSERT(ringbuffer_len(rb) == 2);
  PASS();
  ringbuffer_destroy(rb);
}

static void test_peek_pop_interleave(void) {
  TEST_GROUP("Peek / Pop Interleave");

  TEST("push, peek, pop, push, peek, pop cycle");
  RingBuffer(int) rb = ringbuffer_init(int, 3);
  ringbuffer_push(int, rb, 1);
  ASSERT_EQ(ringbuffer_peek(int, rb), 1);
  ASSERT_EQ(ringbuffer_pop(int, rb), 1);
  ringbuffer_push(int, rb, 2);
  ASSERT_EQ(ringbuffer_peek(int, rb), 2);
  ASSERT_EQ(ringbuffer_pop(int, rb), 2);
  PASS();
  ringbuffer_destroy(rb);

  TEST("pop until empty then push again");
  RingBuffer(int) rb2 = ringbuffer_init(int, 3);
  ringbuffer_push(int, rb2, 10);
  ringbuffer_push(int, rb2, 20);
  ringbuffer_pop(int, rb2); ringbuffer_pop(int, rb2);
  ASSERT(ringbuffer_is_empty(rb2));
  ringbuffer_push(int, rb2, 99);
  ASSERT_EQ(ringbuffer_pop(int, rb2), 99);
  PASS();
  ringbuffer_destroy(rb2);

  TEST("wrap around: fill, drain partially, fill again");
  RingBuffer(int) rb3 = ringbuffer_init(int, 4);
  ringbuffer_push(int, rb3, 1); ringbuffer_push(int, rb3, 2);
  ringbuffer_push(int, rb3, 3); ringbuffer_push(int, rb3, 4);
  ASSERT_EQ(ringbuffer_pop(int, rb3), 1); ASSERT_EQ(ringbuffer_pop(int, rb3), 2);
  ringbuffer_push(int, rb3, 5); ringbuffer_push(int, rb3, 6);
  ASSERT_EQ(ringbuffer_pop(int, rb3), 3); ASSERT_EQ(ringbuffer_pop(int, rb3), 4);
  ASSERT_EQ(ringbuffer_pop(int, rb3), 5); ASSERT_EQ(ringbuffer_pop(int, rb3), 6);
  ASSERT(ringbuffer_is_empty(rb3));
  PASS();
  ringbuffer_destroy(rb3);
}

static void test_types(void) {
  TEST_GROUP("Types");

  TEST("double type");
  RingBuffer(double) rb = ringbuffer_init(double, 3);
  ringbuffer_push(double, rb, 1.5);
  ringbuffer_push(double, rb, 2.5);
  ASSERT_EQ(ringbuffer_pop(double, rb), 1.5);
  ASSERT_EQ(ringbuffer_pop(double, rb), 2.5);
  PASS();
  ringbuffer_destroy(rb);

  TEST("char type");
  RingBuffer(char) rc = ringbuffer_init(char, 3);
  ringbuffer_push(char, rc, 'a');
  ringbuffer_push(char, rc, 'b');
  ringbuffer_push(char, rc, 'c');
  ringbuffer_push(char, rc, 'd');
  ASSERT_EQ(ringbuffer_pop(char, rc), 'b');
  ASSERT_EQ(ringbuffer_pop(char, rc), 'c');
  ASSERT_EQ(ringbuffer_pop(char, rc), 'd');
  PASS();
  ringbuffer_destroy(rc);

  TEST("struct type");
  RingBuffer(Pair) rp = ringbuffer_init(Pair, 3);
  Pair p1 = {1, 1.0}, p2 = {2, 2.0};
  _ringbuffer_push((void**)&rp, &p1);
  _ringbuffer_push((void**)&rp, &p2);
  Pair out;
  _ringbuffer_pop(rp, &out);
  ASSERT(out.x == 1 && out.y == 1.0);
  _ringbuffer_pop(rp, &out);
  ASSERT(out.x == 2 && out.y == 2.0);
  PASS();
  ringbuffer_destroy(rp);
}

static void test_panics(void) {
  TEST_GROUP("Panics");

  RingBuffer(int) empty = ringbuffer_init(int, 4);

  expect_panic("pop on empty", panic_pop, empty);
  expect_panic("peek on empty", panic_peek, empty);

  ringbuffer_destroy(empty);
}

static void test_edge_cases(void) {
  TEST_GROUP("Edge Cases");

  TEST("single element capacity, overwrite behavior");
  RingBuffer(int) rb = ringbuffer_init(int, 1);
  ringbuffer_push(int, rb, 1);
  ASSERT(ringbuffer_is_full(rb));
  ringbuffer_push(int, rb, 2);
  ASSERT_EQ(ringbuffer_pop(int, rb), 2);
  PASS();
  ringbuffer_destroy(rb);

  TEST("large number of operations");
  RingBuffer(int) rb2 = ringbuffer_init(int, 100);
  for (int i = 0; i < 100; i++) ringbuffer_push(int, rb2, i);
  ASSERT(ringbuffer_is_full(rb2));
  for (int i = 0; i < 100; i++) {
    int v = ringbuffer_pop(int, rb2);
    ASSERT_EQ(v, i);
  }
  ASSERT(ringbuffer_is_empty(rb2));
  PASS();
  ringbuffer_destroy(rb2);

  TEST("push/pop interleaved with wrap-around");
  RingBuffer(int) rb3 = ringbuffer_init(int, 4);
  for (int i = 0; i < 4; i++) ringbuffer_push(int, rb3, i);
  ASSERT_EQ(ringbuffer_pop(int, rb3), 0);
  ASSERT_EQ(ringbuffer_pop(int, rb3), 1);
  ringbuffer_push(int, rb3, 10);
  ringbuffer_push(int, rb3, 11);
  ASSERT_EQ(ringbuffer_pop(int, rb3), 2);
  ASSERT_EQ(ringbuffer_pop(int, rb3), 3);
  ASSERT_EQ(ringbuffer_pop(int, rb3), 10);
  ASSERT_EQ(ringbuffer_pop(int, rb3), 11);
  PASS();
  ringbuffer_destroy(rb3);
}

int main(void) {
  printf("===== CSTL RingBuffer Unit Tests =====\n");

  test_lifecycle();
  test_push_pop();
  test_peek();
  test_peek_pop_interleave();
  test_types();
  test_panics();
  test_edge_cases();

  printf("\n===== %s: %d failure(s) =====\n",
      failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED", failures);
  return failures ? 1 : 0;
}
