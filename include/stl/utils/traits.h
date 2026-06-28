#ifndef CSTL_TRAITS
#define CSTL_TRAITS

#include <stdio.h>
#include <stdbool.h>

// DISPLAY trait 


typedef void (*display_fn)(const void*);
typedef bool (*predicate_fn)(const void*);
typedef int  (*cmp_fn)(const void*, const void*);

static inline void display_char(char *x) { printf("%c", *x); }
static inline void display_schar(signed char *x) { printf("%hhd", *x); }
static inline void display_uchar(unsigned char *x) { printf("%hhu", *x); }
static inline void display_short(short *x) { printf("%hd", *x); }
static inline void display_ushort(unsigned short *x) { printf("%hu", *x); }
static inline void display_int(int *x) { printf("%d", *x); }
static inline void display_uint(unsigned int *x) { printf("%u", *x); }
static inline void display_long(long *x) { printf("%ld", *x); }
static inline void display_ulong(unsigned long *x) { printf("%lu", *x); }
static inline void display_llong(long long *x) { printf("%lld", *x); }
static inline void display_ullong(unsigned long long *x) { printf("%llu", *x); }
static inline void display_float(float *x) { printf("%f", *x); }
static inline void display_double(double *x) { printf("%f", *x); }
static inline void display_ldouble(long double *x) { printf("%Lf", *x); }
static inline void display_bool(bool *x) { printf("%s", *x ? "true" : "false"); }
static inline void display_str(const char* x) { printf("%s", x); }
static inline void display_ptr(const void* x) { printf("%p", x); }

#define DISPLAY(T) ((display_fn)_DISPLAY(T))

#define _DISPLAY(T) _Generic((T)0, \
    char:                   display_char,   \
    signed char:            display_schar,  \
    unsigned char:          display_uchar,  \
    short:                  display_short,  \
    unsigned short:         display_ushort, \
    int:                    display_int,    \
    unsigned int:           display_uint,   \
    long:                   display_long,   \
    unsigned long:          display_ulong,  \
    long long:              display_llong,  \
    unsigned long long:     display_ullong, \
    float:                  display_float,  \
    double:                 display_double, \
    long double:            display_ldouble, \
    bool:                   display_bool,   \
    default:                display_ptr     \
)

#endif
