#include <libc/ansi_files.h>
#include <libc/stdio.h>
#include <libc/errno.h>

#include "critical_regions.h"

static inline long buffered_file_position(FILE *file)
{
    long position;
    long count;
    unsigned int io_state;
    long adjustment = 0;
    unsigned char *scan;
    long bytes_left;

    if ((file->file_mode.file_kind != __disk_file &&
         file->file_mode.file_kind != __console_file) ||
        file->file_state.error != 0) {
        errno = ESPIPE;
        position = -1;
    } else if ((io_state = file->file_state.io_state) == __neutral) {
        position = file->position;
    } else {
        position = file->buffer_position + (count = file->buffer_ptr - file->buffer);
        if (io_state >= __rereading) {
            adjustment = io_state - __reading;
            position -= adjustment;
        }
        if (!file->file_mode.binary_io) {
            for (scan = file->buffer, bytes_left = count - adjustment;
                 bytes_left != 0; bytes_left--) {
                if (*scan++ == '\n') {
                    position++;
                }
            }
        }
    }

    return position;
}

int fseek(FILE *file, long offset, int whence)
{
    int result;

    __begin_critical_region(stdin_access);
    result = _fseek(file, offset, whence);
    __end_critical_region(stdin_access);

    return result;
}

int _fseek(FILE *file, long offset, int whence)
{
    fpos_t target;

    target = offset;

    if (file->file_mode.file_kind != __disk_file || file->file_state.error != 0) {
        errno = ESPIPE;
        return -1;
    }

    if (file->file_state.io_state == __writing) {
        if (__flush_buffer(file, NULL) != __no_io_error) {
            file->file_state.error = 1;
            file->buffer_length = 0;
            errno = ESPIPE;
            return -1;
        }
    }

    if (whence == SEEK_CUR) {
        whence = SEEK_SET;
        target += buffered_file_position(file);
    }

    if (whence != SEEK_END && file->file_mode.io_mode != __read_write &&
        (file->file_state.io_state == __reading || file->file_state.io_state == __rereading)) {
        if (!(target < file->position && target >= file->buffer_position)) {
            file->file_state.io_state = __neutral;
        } else {
            file->buffer_ptr = file->buffer + (target - file->buffer_position);
            file->buffer_length = file->position - target;
            file->file_state.io_state = __reading;
        }
    } else {
        file->file_state.io_state = __neutral;
    }

    if (file->file_state.io_state == __neutral) {
        if (file->position_fn != NULL) {
            if (file->position_fn(file->handle, &target, whence, file->idle_fn) != 0) {
                file->file_state.error = 1;
                file->buffer_length = 0;
                errno = ESPIPE;
                return -1;
            }
        }

        file->file_state.eof = 0;
        file->position = target;
        file->buffer_length = 0;
    }

    return 0;
}

long ftell(FILE *file)
{
    long position;

    __begin_critical_region(stdin_access);
    position = buffered_file_position(file);
    __end_critical_region(stdin_access);

    return position;
}
