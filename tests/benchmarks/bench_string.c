#include <stl/utils/string.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static double now_us(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return t.tv_sec * 1e6 + t.tv_nsec / 1e3;
}

static const int SIZES[] = {10, 100, 1000, 10000, 100000};
static const int N_SIZES = 5;

static double bench_string_from_cstr(int n) {
  const char* src = "hello world";
  double start = now_us();
  for (int i = 0; i < n; i++) {
    String s = string_from_cstr(src);
    string_destroy(s);
  }
  return now_us() - start;
}

static double bench_string_append(int n) {
  String s = string_init();
  double start = now_us();
  for (int i = 0; i < n; i++) string_append(s, "x");
  double elapsed = now_us() - start;
  string_destroy(s);
  return elapsed;
}

static double bench_string_find(int n) {
  String s = string_init();
  for (int i = 0; i < n; i++) string_append(s, "abc ");
  double start = now_us();
  for (int i = 0; i < 1000 && i < n; i++) string_find(s, "abc");
  double elapsed = now_us() - start;
  string_destroy(s);
  return elapsed;
}

static double bench_stringbuilder(int n) {
  double start = now_us();
  StringBuilder sb = stringbuilder_init();
  for (int i = 0; i < n; i++) stringbuilder_push_int(&sb, i);
  stringbuilder_destroy(&sb);
  return now_us() - start;
}

int main(void) {
  printf("============================================================\n");
  printf("  String Benchmarks  (all times in microseconds)\n");
  printf("============================================================\n\n");

  printf("%-12s %-18s %-18s %-18s %-18s\n",
         "n", "from_cstr", "append", "find", "builder_push_int");
  for (int i = 0; i < N_SIZES; i++) {
    int n = SIZES[i];
    double t_cstr = bench_string_from_cstr(n);
    double t_app  = bench_string_append(n);
    double t_find = bench_string_find(n);
    double t_bld  = bench_stringbuilder(n);
    printf("%-12d %-10.0f (%-6.0f) %-10.0f (%-6.0f) %-10.0f (%-6.0f) %-10.0f (%-6.0f)\n",
           n,
           t_cstr, t_cstr / n,
           t_app,  t_app / n,
           t_find, t_find / 1000.0,
           t_bld,  t_bld / n);
  }

  printf("\n============================================================\n");
  return 0;
}
