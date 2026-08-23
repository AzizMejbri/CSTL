#include <stl/ptr/box.h>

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

static double bench_box_new_delete(int n) {
  double start = now_us();
  for (int i = 0; i < n; i++) {
    Box(int) b = box_new(int, i);
    box_delete(b);
  }
  return now_us() - start;
}

int main(void) {
  printf("============================================================\n");
  printf("  Box Benchmarks  (all times in microseconds)\n");
  printf("============================================================\n\n");

  printf("%-12s %-18s\n", "n", "new+delete");
  for (int i = 0; i < N_SIZES; i++) {
    int n = SIZES[i];
    double t = bench_box_new_delete(n);
    printf("%-12d %-10.0f (%-6.0f)\n", n, t, t / n);
  }

  printf("\n============================================================\n");
  return 0;
}
