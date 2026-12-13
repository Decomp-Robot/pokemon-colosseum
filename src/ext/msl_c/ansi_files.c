#include <libc/stdio.h>
#include <libc/stdlib.h>

#include "critical_regions.h"

#define CONSOLE_BUFFER_SIZE 256

enum __console_handles {
    __stdin_handle,
    __stdout_handle,
    __stderr_handle
};

static unsigned char stdin_buff[CONSOLE_BUFFER_SIZE];
static unsigned char stdout_buff[CONSOLE_BUFFER_SIZE];
static unsigned char stderr_buff[CONSOLE_BUFFER_SIZE];

files __files = {
    {
        __stdin_handle,
        {__must_exist, __read, _IOLBF, __console_file, __unoriented, 0},
        {__neutral, 0, 0},
        0,
        0,
        0,
        {0},
        {0},
        0,
        stdin_buff,
        sizeof(stdin_buff),
        stdin_buff,
        0,
        0,
        0,
        0,
        NULL,
        __read_console,
        __write_console,
        __close_file,
        NULL,
        &__files._stdout
    },
    {
        __stdout_handle,
        {__must_exist, __write, _IOLBF, __console_file, __unoriented, 0},
        {__neutral, 0, 0},
        0,
        0,
        0,
        {0},
        {0},
        0,
        stdout_buff,
        sizeof(stdout_buff),
        stdout_buff,
        0,
        0,
        0,
        0,
        NULL,
        __read_console,
        __write_console,
        __close_file,
        NULL,
        &__files._stderr
    },
    {
        __stderr_handle,
        {__must_exist, __write, _IONBF, __console_file, __unoriented, 0},
        {__neutral, 0, 0},
        0,
        0,
        0,
        {0},
        {0},
        0,
        stderr_buff,
        sizeof(stderr_buff),
        stderr_buff,
        0,
        0,
        0,
        0,
        NULL,
        __read_console,
        __write_console,
        __close_file,
        NULL,
        &__files.empty
    }
};

int __flush_all(void)
{
    int result = 0;
    FILE *file = &__files._stdin;

    while (file != NULL) {
        if (file->file_mode.file_kind != __closed_file && fflush(file) != 0)
            result = EOF;
        file = file->next_file;
    }
    return result;
}

void __close_all(void)
{
    FILE *file;
    FILE *last_file;

    file = &__files._stdin;
    __begin_critical_region(stdin_access);
    while (file != NULL) {
        if (file->file_mode.file_kind != __closed_file)
            fclose(file);

        last_file = file;
        file = file->next_file;
        if (last_file->is_dynamically_allocated) {
            free(last_file);
        } else {
            last_file->file_mode.file_kind = __unavailable_file;
            if (file != NULL && file->is_dynamically_allocated)
                last_file->next_file = NULL;
        }
    }
    __end_critical_region(stdin_access);
}
