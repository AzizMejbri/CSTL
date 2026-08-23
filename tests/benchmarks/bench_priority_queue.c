#include <stl/collections/priority_queue.h>

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static double now_us(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return t.tv_sec * 1e6 + t.tv_nsec / 1e3;
}

static const int SIZES[] = {10, 100, 1000, 10000, 100000};
static const int N_SIZES = 5;

static int cmp_int_desc(const void* a, const void* b) {
  int x = *(const int*)a, y = *(const int*)b;
  return (x > y) - (x < y);
}

static double bench_pq_push(int n) {
  double start = now_us();
  PriorityQueue(int) pq = priority_queue_init(int, 16, cmp_int_desc);
  for (int i = 0; i < n; i++) priority_queue_push(int, pq, i);
  double elapsed = now_us() - start;
  priority_queue_destroy(pq);
  return elapsed;
}

static double bench_pq_pop(int n) {
  PriorityQueue(int) pq = priority_queue_init(int, n, cmp_int_desc);
  for (int i = 0; i < n; i++) priority_queue_push(int, pq, i);
  double start = now_us();
  for (int i = 0; i < n; i++) priority_queue_pop(int, pq);
  double elapsed = now_us() - start;
  priority_queue_destroy(pq);
  return elapsed;
}

static double bench_pq_push_pop(int n) {
  double start = now_us();
  PriorityQueue(int) pq = priority_queue_init(int, 16, cmp_int_desc);
  for (int i = 0; i < n; i++) {
    priority_queue_push(int, pq, i);
    priority_queue_pop(int, pq);
  }
  double elapsed = now_us() - start;
  priority_queue_destroy(pq);
  return elapsed;
}

int main(void) {
  printf("============================================================\n");
  printf("  PriorityQueue Benchmarks  (all times in microseconds)\n");
  printf("============================================================\n\n");

  printf("%-12s %-18s %-18s %-18s\n",
         "n", "push", "pop", "push+pop");
  for (int i = 0; i < N_SIZES; i++) {
    int n = SIZES[i];
    double t_push = bench_pq_push(n);
    double t_pop  = bench_pq_pop(n);
    double t_both = bench_pq_push_pop(n);
    printf("%-12d %-10.0f (%-6.0f) %-10.0f (%-6.0f) %-10.0f (%-6.0f)\n",
           n,
           t_push, t_push / n,
           t_pop,  t_pop / n,
           t_both, t_both / n);
  }

  printf("\n============================================================\n");
  return 0;
}
