#include <stl/collections/hashset.h>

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

static double bench_hashset_insert(int n) {
  double start = now_us();
  HashSet(int) s = hashset_init(int);
  for (int i = 0; i < n; i++) hashset_insert(int, s, i);
  double elapsed = now_us() - start;
  hashset_destroy(s);
  return elapsed;
}

static double bench_hashset_contains(int n) {
  HashSet(int) s = hashset_init(int);
  for (int i = 0; i < n; i++) hashset_insert(int, s, i);
  volatile int found = 0;
  double start = now_us();
  for (int i = 0; i < n; i++) if (hashset_contains(int, s, i)) found++;
  double elapsed = now_us() - start;
  (void)found;
  hashset_destroy(s);
  return elapsed;
}

static double bench_hashset_remove(int n) {
  HashSet(int) s = hashset_init(int);
  for (int i = 0; i < n; i++) hashset_insert(int, s, i);
  double start = now_us();
  for (int i = 0; i < n; i++) hashset_remove(int, s, i);
  double elapsed = now_us() - start;
  hashset_destroy(s);
  return elapsed;
}

static size_t hash_mod_10007(const void* key, size_t sz) {
  (void)sz;
  return (size_t)(*(const int*)key % 10007);
}

static double bench_hashset_insert_collide(int n) {
  double start = now_us();
  HashSet(int) s = hashset_with(int, n * 2, hash_mod_10007, NULL);
  for (int i = 0; i < n; i++) hashset_insert(int, s, i);
  double elapsed = now_us() - start;
  hashset_destroy(s);
  return elapsed;
}

int main(void) {
  printf("============================================================\n");
  printf("  HashSet Benchmarks  (all times in microseconds)\n");
  printf("============================================================\n\n");

  printf("%-12s %-18s %-18s %-18s %-18s\n",
         "n", "insert", "contains", "remove", "insert(collide)");
  for (int i = 0; i < N_SIZES; i++) {
    int n = SIZES[i];
    double t_ins = bench_hashset_insert(n);
    double t_con = bench_hashset_contains(n);
    double t_rem = bench_hashset_remove(n);
    double t_col = bench_hashset_insert_collide(n);
    printf("%-12d %-10.0f (%-6.0f) %-10.0f (%-6.0f) %-10.0f (%-6.0f) %-10.0f (%-6.0f)\n",
           n,
           t_ins, t_ins / n,
           t_con, t_con / n,
           t_rem, t_rem / n,
           t_col, t_col / n);
  }

  printf("\n============================================================\n");
  return 0;
}
