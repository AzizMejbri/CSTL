#include <stl/collections/vector.h>

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static double now_us(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return t.tv_sec * 1e6 + t.tv_nsec / 1e3;
}

static int cmp_int(const void* a, const void* b) {
  int x = *(const int*)a, y = *(const int*)b;
  return (x > y) - (x < y);
}

static const int SIZES[] = {10, 100, 1000, 10000, 100000};
static const int N_SIZES = 5;

static double bench_vector_push(int n) {
  double start = now_us();
  Vector(int) v = vector_init(int);
  for (int i = 0; i < n; i++) vector_push(int, v, i);
  double elapsed = now_us() - start;
  vector_destroy(v);
  return elapsed;
}

static double bench_vector_at(int n) {
  Vector(int) v = vector_init(int);
  for (int i = 0; i < n; i++) vector_push(int, v, i);
  volatile int sink = 0;
  double start = now_us();
  for (int i = 0; i < n; i++) sink += vector_at(int, v, i);
  double elapsed = now_us() - start;
  (void)sink;
  vector_destroy(v);
  return elapsed;
}

static double bench_vector_find(int n) {
  Vector(int) v = vector_init(int);
  for (int i = 0; i < n; i++) vector_push(int, v, i);
  double start = now_us();
  long idx = _vector_find(v, (void*)&(int){n - 1});
  double elapsed = now_us() - start;
  (void)idx;
  vector_destroy(v);
  return elapsed;
}

static double bench_vector_sort(int n) {
  Vector(int) v = vector_init(int);
  for (int i = 0; i < n; i++) vector_push(int, v, rand() % (n * 10));
  double start = now_us();
  _vector_sort(v, cmp_int);
  double elapsed = now_us() - start;
  vector_destroy(v);
  return elapsed;
}

int main(void) {
  printf("============================================================\n");
  printf("  Vector Benchmarks  (all times in microseconds)\n");
  printf("============================================================\n\n");

  printf("%-12s %-16s %-16s %-16s %-16s\n",
         "n", "push", "at", "find", "sort");
  for (int i = 0; i < N_SIZES; i++) {
    int n = SIZES[i];
    double t_push = bench_vector_push(n);
    double t_at   = bench_vector_at(n);
    double t_find = bench_vector_find(n);
    double t_sort = bench_vector_sort(n);
    printf("%-12d %-10.0f (%-5.0f) %-10.0f (%-5.0f) %-10.0f (%-5.0f) %-10.0f (%-5.0f)\n",
           n,
           t_push, t_push / n,
           t_at,   t_at / n,
           t_find, t_find / n,
           t_sort, t_sort / n);
  }

  printf("\n============================================================\n");
  return 0;
}
