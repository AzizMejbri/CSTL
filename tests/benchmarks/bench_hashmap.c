#include <stl/collections/hashmap.h>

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

static double bench_hashmap_insert(int n) {
  double start = now_us();
  HashMap(int, int) m = hashmap_init(int, int);
  for (int i = 0; i < n; i++) hashmap_insert(int, int, m, i, i * 2);
  double elapsed = now_us() - start;
  hashmap_destroy(m);
  return elapsed;
}

static double bench_hashmap_get(int n) {
  HashMap(int, int) m = hashmap_init(int, int);
  for (int i = 0; i < n; i++) hashmap_insert(int, int, m, i, i * 2);
  volatile int sink = 0;
  double start = now_us();
  for (int i = 0; i < n; i++) sink += hashmap_get(int, int, m, i);
  double elapsed = now_us() - start;
  (void)sink;
  hashmap_destroy(m);
  return elapsed;
}

static double bench_hashmap_contains(int n) {
  HashMap(int, int) m = hashmap_init(int, int);
  for (int i = 0; i < n; i++) hashmap_insert(int, int, m, i, i * 2);
  volatile int found = 0;
  double start = now_us();
  for (int i = 0; i < n; i++) if (hashmap_contains(int, m, i)) found++;
  double elapsed = now_us() - start;
  (void)found;
  hashmap_destroy(m);
  return elapsed;
}

static double bench_hashmap_remove(int n) {
  HashMap(int, int) m = hashmap_init(int, int);
  for (int i = 0; i < n; i++) hashmap_insert(int, int, m, i, i * 2);
  double start = now_us();
  for (int i = 0; i < n; i++) hashmap_remove(int, m, i);
  double elapsed = now_us() - start;
  hashmap_destroy(m);
  return elapsed;
}

int main(void) {
  printf("============================================================\n");
  printf("  HashMap Benchmarks  (all times in microseconds)\n");
  printf("============================================================\n\n");

  printf("%-12s %-18s %-18s %-18s %-18s\n",
         "n", "insert", "get", "contains", "remove");
  for (int i = 0; i < N_SIZES; i++) {
    int n = SIZES[i];
    double t_ins = bench_hashmap_insert(n);
    double t_get = bench_hashmap_get(n);
    double t_con = bench_hashmap_contains(n);
    double t_rem = bench_hashmap_remove(n);
    printf("%-12d %-10.0f (%-6.0f) %-10.0f (%-6.0f) %-10.0f (%-6.0f) %-10.0f (%-6.0f)\n",
           n,
           t_ins, t_ins / n,
           t_get, t_get / n,
           t_con, t_con / n,
           t_rem, t_rem / n);
  }

  printf("\n============================================================\n");
  return 0;
}
