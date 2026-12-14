#ifndef _MSL_ANSI_FILES_H_
#define _MSL_ANSI_FILES_H_

#include "stddef.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned long __file_handle;
typedef unsigned long fpos_t;

enum __file_kinds {
    __closed_file,
    __disk_file,
    __console_file,
    __unavailable_file
};

enum __open_modes {
    __must_exist,
    __create_if_necessary,
    __create_or_truncate
};

enum __file_orientation {
    __unoriented,
    __char_oriented,
    __wide_oriented
};

enum __io_modes {
    __read = 1,
    __write = 2,
    __read_write = __read | __write,
    __append = 4
};

enum __io_states {
    __neutral,
    __writing,
    __reading,
    __rereading
};

enum __buffer_modes {
    __no_buffering,
    __line_buffering,
    __full_buffering
};

typedef struct _file_modes {
    unsigned int open_mode : 2;
    unsigned int io_mode : 3;
    unsigned int buffer_mode : 2;
    unsigned int file_kind : 3;
    unsigned int file_orientation : 2;
    unsigned int binary_io : 1;
} file_modes;

typedef struct _file_states {
    unsigned int io_state : 3;
    unsigned int free_buffer : 1;
    unsigned char eof;
    unsigned char error;
} file_states;

typedef void (*__idle_proc)(void);
typedef int (*__pos_proc)(__file_handle file, fpos_t *position, int mode, __idle_proc idle_proc);
typedef int (*__io_proc)(__file_handle file, unsigned char *buffer, size_t *count,
                         __idle_proc idle_proc);
typedef int (*__close_proc)(__file_handle file);

typedef struct _FILE {
    __file_handle handle;
    file_modes file_mode;
    file_states file_state;
    unsigned char is_dynamically_allocated;
    char char_buffer;
    char char_buffer_overflow;
    char ungetc_buffer[2];
    wchar_t ungetc_wide_buffer[2];
    unsigned long position;
    unsigned char *buffer;
    size_t buffer_size;
    unsigned char *buffer_ptr;
    size_t buffer_length;
    unsigned long buffer_alignment_mask;
    unsigned long save_buffer_length;
    unsigned long buffer_position;
    __pos_proc position_fn;
    __io_proc read_fn;
    __io_proc write_fn;
    __close_proc close_fn;
    __idle_proc idle_fn;
    struct _FILE *next_file;
} FILE;

typedef struct _files {
    FILE _stdin;
    FILE _stdout;
    FILE _stderr;
    FILE empty;
} files;

extern files __files;

int __flush_all(void);
void __close_all(void);
extern void (*__stdio_exit)(void);
int __flush_buffer(FILE *file, size_t *count);
void __prep_buffer(FILE *file);
size_t __fwrite(const void *buffer, size_t size, size_t count, FILE *file);
int _fseek(FILE *file, long offset, int whence);
void __stdio_atexit(void);

enum __io_results {
    __no_io_error,
    __io_error,
    __io_EOF
};

int __read_console(__file_handle handle, unsigned char* buffer, size_t* count, __idle_proc idleProc);
int __write_console(__file_handle handle, unsigned char* buffer, size_t* count, __idle_proc idleProc);
int __close_file(__file_handle handle);

#ifdef __cplusplus
}
#endif

#endif
