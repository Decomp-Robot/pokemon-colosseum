#ifndef _MSL_ANSI_FILES_H_
#define _MSL_ANSI_FILES_H_

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned long __file_handle;
typedef void (*__idle_proc)(void);

enum __io_results {
    __no_io_error,
    __io_error,
    __io_EOF
};

int __read_console(__file_handle handle, unsigned char* buffer, size_t* count, __idle_proc idleProc);
int __write_console(__file_handle handle, unsigned char* buffer, size_t* count, __idle_proc idleProc);

#ifdef __cplusplus
}
#endif

#endif
