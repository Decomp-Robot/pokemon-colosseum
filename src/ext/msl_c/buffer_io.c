#include <libc/ansi_files.h>
#include <libc/stdio.h>

static inline void reset_buffer(FILE *file)
{
    file->buffer_ptr = file->buffer;
    file->buffer_length = file->buffer_size;
    file->buffer_length -= file->position & file->buffer_alignment_mask;
    file->buffer_position = file->position;
}

int __flush_buffer(FILE *file, size_t *count)
{
    int result;
    size_t length = file->buffer_ptr - file->buffer;

    if (length != 0) {
        file->buffer_length = length;
        result = file->write_fn(file->handle, file->buffer, &file->buffer_length, file->idle_fn);
        if (count != NULL) {
            *count = file->buffer_length;
        }
        if (result != __no_io_error) {
            return result;
        }
        file->position += file->buffer_length;
    }

    reset_buffer(file);
    return __no_io_error;
}

void __prep_buffer(FILE *file)
{
    reset_buffer(file);
}
