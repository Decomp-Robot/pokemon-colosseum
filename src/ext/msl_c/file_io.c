#include <libc/ansi_files.h>
#include <libc/stdio.h>
#include <libc/errno.h>
#include <libc/stdlib.h>

int fflush(FILE *file)
{
    long position;

    if (file == NULL) {
        return __flush_all();
    }

    if (file->file_state.error != 0 || file->file_mode.file_kind == __closed_file) {
        return EOF;
    }

    if (file->file_mode.io_mode == __read) {
        return 0;
    }

    if (file->file_state.io_state >= __rereading) {
        file->file_state.io_state = __reading;
    }

    if (file->file_state.io_state == __reading) {
        file->buffer_length = 0;
    }

    if (file->file_state.io_state != __writing) {
        file->file_state.io_state = __neutral;
        return 0;
    }

    if (file->file_mode.file_kind != __disk_file) {
        position = 0;
    } else {
        position = ftell(file);
    }

    if (__flush_buffer(file, NULL) != __no_io_error) {
        file->file_state.error = 1;
        file->buffer_length = 0;
        return EOF;
    }

    file->file_state.io_state = __neutral;
    file->position = position;
    file->buffer_length = 0;
    return 0;
}

int fclose(FILE *file)
{
    int result;
    int close_result;

    if (file == NULL) {
        return EOF;
    }

    if (file->file_mode.file_kind == __closed_file) {
        return 0;
    }

    result = fflush(file);

    close_result = file->close_fn(file->handle);

    file->file_mode.file_kind = __closed_file;
    file->handle = 0;

    if (file->file_state.free_buffer) {
        free(file->buffer);
    }

    return (result != 0 || close_result != 0) ? EOF : 0;
}
