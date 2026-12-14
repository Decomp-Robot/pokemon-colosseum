#ifndef _STDIO_H_
#define _STDIO_H_

#include <stdarg.h>
#include <stddef.h>
#include "ansi_files.h"

#define EOF (-1)

#define _IONBF __no_buffering
#define _IOLBF __line_buffering
#define _IOFBF __full_buffering

#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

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
int fflush(FILE *stream);
int fclose(FILE *stream);
int fseek(FILE *stream, long offset, int whence);
long ftell(FILE *stream);

#ifdef __cplusplus
}
#endif

#endif
