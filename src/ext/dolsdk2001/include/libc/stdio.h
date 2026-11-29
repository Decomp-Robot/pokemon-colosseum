#ifndef _STDIO_H_
#define _STDIO_H_

#include <stdarg.h>
#include <stddef.h>
#include "ansi_files.h"

#define stdout (&__files._stdout)

#ifdef __cplusplus
extern "C" {
#endif

int puts(const char *s);
int printf(const char *, ...);
int sprintf(char *s, const char *format, ...);
int vprintf(const char *format, va_list arg);
int vsprintf(char *s, const char *format, va_list arg);
size_t fwrite(const void *buffer, size_t size, size_t count, FILE *stream);

#ifdef __cplusplus
}
#endif

#endif
