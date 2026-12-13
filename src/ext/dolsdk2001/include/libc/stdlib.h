#ifndef _STDLIB_H_
#define _STDLIB_H_

#include <stddef.h>
#include <wchar.h>

#define RAND_MAX 32767

void srand(unsigned int seed);
int rand(void);
void abort(void);

#ifdef __cplusplus
extern "C" {
#endif

void exit(int status);
void free(void *ptr);

#ifdef __cplusplus
}
#endif

size_t wcstombs(char *dest, const wchar_t *src, size_t max);
void qsort(void *base, size_t count, size_t elementSize,
           int (*compare)(const void *, const void *));

#ifdef __MWERKS__
#define abs(x) __abs(x)
#else
static inline int abs(int x)
{
    int mask = x >> 31;
    return (x + mask) ^ mask;
}
#endif

#endif
