#include <stl/loggers/logger.h>

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static double now_us(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return t.tv_sec * 1e6 + t.tv_nsec / 1e3;
}

static const int SIZES[] = {10, 100, 1000, 10000};
static const int N_SIZES = 4;

static double bench_log_debug(int n) {
  double start = now_us();
  for (int i = 0; i < n; i++) debug("benchmark log message %d", i);
  return now_us() - start;
}

static double bench_log_info(int n) {
  double start = now_us();
  for (int i = 0; i < n; i++) info("benchmark log message %d", i);
  return now_us() - start;
}

static double bench_log_error(int n) {
  double start = now_us();
  for (int i = 0; i < n; i++) error("benchmark log message %d", i);
  return now_us() - start;
}

int main(void) {
  printf("============================================================\n");
  printf("  Logger Benchmarks  (all times in microseconds)\n");
  printf("============================================================\n\n");

  printf("%-12s %-18s %-18s %-18s\n",
         "n", "debug", "info", "error");
  for (int i = 0; i < N_SIZES; i++) {
    int n = SIZES[i];
    double t_dbg = bench_log_debug(n);
    double t_info = bench_log_info(n);
    double t_err = bench_log_error(n);
    printf("%-12d %-10.0f (%-6.0f) %-10.0f (%-6.0f) %-10.0f (%-6.0f)\n",
           n,
           t_dbg, t_dbg / n,
           t_info, t_info / n,
           t_err, t_err / n);
  }

  printf("\n============================================================\n");
  return 0;
}
