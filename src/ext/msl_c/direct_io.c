#include <libc/stdio.h>
#include <libc/string.h>
#include <libc/wchar.h>

#include "critical_regions.h"

size_t __fwrite(const void *buffer, size_t size, size_t count, FILE *file)
{
    const unsigned char *src;
    size_t remaining;
    size_t written;
    const unsigned char *newline;
    size_t chunk;
    int buffered;
    unsigned char *saved_buffer;
    size_t saved_size;

    if (fwide(file, 0) == 0) {
        fwide(file, -1);
    }

    remaining = size * count;
    if (remaining == 0 || file->file_state.error != 0 ||
        file->file_mode.file_kind == __closed_file) {
        return 0;
    }

    if (file->file_mode.file_kind == __console_file) {
        __stdio_atexit();
    }

    buffered = !file->file_mode.binary_io || file->file_mode.buffer_mode == __full_buffering ||
               file->file_mode.buffer_mode == __line_buffering;

    if (file->file_state.io_state == __neutral) {
        if (file->file_mode.io_mode & __write) {
            if (file->file_mode.io_mode & __append) {
                if (fseek(file, 0, SEEK_END) != 0) {
                    return 0;
                }
            }
            file->file_state.io_state = __writing;
            __prep_buffer(file);
        }
    }

    if (file->file_state.io_state != __writing) {
        file->file_state.error = 1;
        file->buffer_length = 0;
        return 0;
    }

    src = buffer;
    written = 0;

    if (remaining != 0 && (file->buffer_ptr != file->buffer || buffered)) {
        file->buffer_length = file->buffer_size - (file->buffer_ptr - file->buffer);
        do {
            newline = NULL;
            chunk = file->buffer_length;
            if (chunk > remaining) {
                chunk = remaining;
            }

            if (file->file_mode.buffer_mode == __line_buffering && chunk != 0) {
                newline = __memrchr(src, '\n', chunk);
                if (newline != NULL) {
                    chunk = newline + 1 - src;
                }
            }

            if (chunk != 0) {
                memcpy(file->buffer_ptr, src, chunk);
                src += chunk;
                written += chunk;
                remaining -= chunk;
                file->buffer_ptr += chunk;
                file->buffer_length -= chunk;
            }

            if (file->buffer_length == 0 || newline != NULL ||
                file->file_mode.buffer_mode == __no_buffering) {
                if (__flush_buffer(file, NULL) != __no_io_error) {
                    file->file_state.error = 1;
                    remaining = 0;
                    file->buffer_length = 0;
                    break;
                }
            }
        } while (remaining != 0 && buffered);
    }

    if (remaining != 0 && !buffered) {
        unsigned char *direct_buffer = (unsigned char *)src;

        saved_buffer = file->buffer;
        saved_size = file->buffer_size;
        file->buffer = direct_buffer;
        file->buffer_size = remaining;
        file->buffer_ptr = direct_buffer + remaining;
        if (__flush_buffer(file, &chunk) != __no_io_error) {
            file->file_state.error = 1;
            file->buffer_length = 0;
        }
        written += chunk;
        file->buffer = saved_buffer;
        file->buffer_size = saved_size;
        __prep_buffer(file);
        file->buffer_length = 0;
    }

    if (file->file_mode.buffer_mode != __full_buffering) {
        file->buffer_length = 0;
    }

    return (written + size - 1) / size;
}

size_t fwrite(const void *buffer, size_t size, size_t count, FILE *file)
{
    size_t result;

    __begin_critical_region(stdin_access);
    result = __fwrite(buffer, size, count, file);
    __end_critical_region(stdin_access);
    return result;
}
