#include <libc/limits.h>
#include <libc/stdlib.h>
#include <libc/string.h>

#define UTF8_ONE_BYTE_LIMIT 128
#define UTF8_TWO_BYTE_LIMIT 2048
#define UTF8_TWO_BYTE_MARK 0xC0
#define UTF8_THREE_BYTE_MARK 0xE0
#define UTF8_CONTINUATION_MARK 0x80
#define UTF8_CONTINUATION_BITS 6
#define UTF8_CONTINUATION_MASK ((1U << UTF8_CONTINUATION_BITS) - 1)
#define UTF8_SHIFTED_WIDE_MASK (USHRT_MAX >> UTF8_CONTINUATION_BITS)

size_t wcstombs(char *dest, const wchar_t *src, size_t max)
{
    char buffer[4];
    char *buffer_ptr;
    int num_bytes;
    unsigned int code_unit;
    int count = 0;
    const wchar_t *next_wide;

    if (dest == NULL || src == NULL) {
        return 0;
    }

    next_wide = src;
    while (count <= max) {
        code_unit = *next_wide;
        if (code_unit == 0) {
            dest[count] = 0;
            break;
        }
        {
            char first_byte_mark[4] = {
                0, 0, UTF8_TWO_BYTE_MARK, UTF8_THREE_BYTE_MARK
            };

            next_wide++;
            if (code_unit < UTF8_ONE_BYTE_LIMIT) {
                num_bytes = 1;
            } else if (code_unit < UTF8_TWO_BYTE_LIMIT) {
                num_bytes = 2;
            } else {
                num_bytes = 3;
            }
            buffer_ptr = buffer + num_bytes;
            switch (num_bytes) {
            case 3:
                *--buffer_ptr = (code_unit & UTF8_CONTINUATION_MASK) |
                                UTF8_CONTINUATION_MARK;
                code_unit = (code_unit >> UTF8_CONTINUATION_BITS) &
                            UTF8_SHIFTED_WIDE_MASK;
            case 2:
                *--buffer_ptr = (code_unit & UTF8_CONTINUATION_MASK) |
                                UTF8_CONTINUATION_MARK;
                code_unit = (code_unit >> UTF8_CONTINUATION_BITS) &
                            UTF8_SHIFTED_WIDE_MASK;
            case 1:
                *--buffer_ptr = code_unit | (first_byte_mark[num_bytes] & UCHAR_MAX);
                break;
            }
        }
        if (count + num_bytes > max) {
            break;
        }
        strncpy(&dest[count], buffer, num_bytes);
        count += num_bytes;
    }
    return count;
}
