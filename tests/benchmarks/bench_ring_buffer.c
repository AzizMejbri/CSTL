#include <stl/collections/ring_buffer.h>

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

static double bench_ringbuffer_push(int n) {
  RingBuffer(int) rb = ringbuffer_init(int, n);
  double start = now_us();
  for (int i = 0; i < n; i++) ringbuffer_push(int, rb, i);
  double elapsed = now_us() - start;
  ringbuffer_destroy(rb);
  return elapsed;
}

static double bench_ringbuffer_pop(int n) {
  RingBuffer(int) rb = ringbuffer_init(int, n);
  for (int i = 0; i < n; i++) ringbuffer_push(int, rb, i);
  double start = now_us();
  for (int i = 0; i < n; i++) ringbuffer_pop(int, rb);
  double elapsed = now_us() - start;
  ringbuffer_destroy(rb);
  return elapsed;
}

static double bench_ringbuffer_push_overwrite(int n) {
  RingBuffer(int) rb = ringbuffer_init(int, 1000);
  for (int i = 0; i < 1000; i++) ringbuffer_push(int, rb, i);
  double start = now_us();
  for (int i = 0; i < n; i++) ringbuffer_push(int, rb, i);
  double elapsed = now_us() - start;
  ringbuffer_destroy(rb);
  return elapsed;
}

int main(void) {
  printf("============================================================\n");
  printf("  RingBuffer Benchmarks  (all times in microseconds)\n");
  printf("============================================================\n\n");

  printf("%-12s %-18s %-18s %-18s\n",
         "n", "push", "pop", "push(overwrite)");
  for (int i = 0; i < N_SIZES; i++) {
    int n = SIZES[i];
    double t_push = bench_ringbuffer_push(n);
    double t_pop  = bench_ringbuffer_pop(n);
    double t_ovr  = bench_ringbuffer_push_overwrite(n);
    printf("%-12d %-10.0f (%-6.0f) %-10.0f (%-6.0f) %-10.0f (%-6.0f)\n",
           n,
           t_push, t_push / n,
           t_pop,  t_pop / n,
           t_ovr,  t_ovr / n);
  }

  printf("\n============================================================\n");
  return 0;
}
