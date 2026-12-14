#include <libc/ctype.h>
#include <libc/limits.h>
#include <libc/stdio.h>

#define ASCII_DEL 127

#define ASCII_CLASS(c) \
    ((c) >= '\t' && (c) <= '\r' ? __control_space : \
     (c) < ' ' || (c) == ASCII_DEL ? __control : \
     (c) == ' ' ? __space : \
     (c) >= '0' && (c) <= '9' ? __digit | __hex_digit : \
     (c) >= 'A' && (c) <= 'Z' ? __upper_case | ((c) <= 'F' ? __hex_digit : 0) : \
     (c) >= 'a' && (c) <= 'z' ? __lower_case | ((c) <= 'f' ? __hex_digit : 0) : \
     __punctuation)

#define ASCII_CLASSES_8(first) \
    ASCII_CLASS(first),       ASCII_CLASS((first) + 1), \
    ASCII_CLASS((first) + 2), ASCII_CLASS((first) + 3), \
    ASCII_CLASS((first) + 4), ASCII_CLASS((first) + 5), \
    ASCII_CLASS((first) + 6), ASCII_CLASS((first) + 7)

unsigned char ctype_map[UCHAR_MAX + 1] = {
    ASCII_CLASSES_8(0),   ASCII_CLASSES_8(8),
    ASCII_CLASSES_8(16),  ASCII_CLASSES_8(24),
    ASCII_CLASSES_8(' '), ASCII_CLASSES_8('('),
    ASCII_CLASSES_8('0'), ASCII_CLASSES_8('8'),
    ASCII_CLASSES_8('@'), ASCII_CLASSES_8('H'),
    ASCII_CLASSES_8('P'), ASCII_CLASSES_8('X'),
    ASCII_CLASSES_8('`'), ASCII_CLASSES_8('h'),
    ASCII_CLASSES_8('p'), ASCII_CLASSES_8('x'),
};

#define ASCII_UPPER_TO_LOWER(c) ((c) + ('a' - 'A'))

static unsigned char lower_map[UCHAR_MAX + 1] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
    16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
    ' ', '!', '"', '#', '$', '%', '&', '\'', '(', ')', '*', '+', ',', '-', '.', '/',
    '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', ':', ';', '<', '=', '>', '?',
    '@',
    ASCII_UPPER_TO_LOWER('A'), ASCII_UPPER_TO_LOWER('B'), ASCII_UPPER_TO_LOWER('C'),
    ASCII_UPPER_TO_LOWER('D'), ASCII_UPPER_TO_LOWER('E'), ASCII_UPPER_TO_LOWER('F'),
    ASCII_UPPER_TO_LOWER('G'), ASCII_UPPER_TO_LOWER('H'), ASCII_UPPER_TO_LOWER('I'),
    ASCII_UPPER_TO_LOWER('J'), ASCII_UPPER_TO_LOWER('K'), ASCII_UPPER_TO_LOWER('L'),
    ASCII_UPPER_TO_LOWER('M'), ASCII_UPPER_TO_LOWER('N'), ASCII_UPPER_TO_LOWER('O'),
    ASCII_UPPER_TO_LOWER('P'), ASCII_UPPER_TO_LOWER('Q'), ASCII_UPPER_TO_LOWER('R'),
    ASCII_UPPER_TO_LOWER('S'), ASCII_UPPER_TO_LOWER('T'), ASCII_UPPER_TO_LOWER('U'),
    ASCII_UPPER_TO_LOWER('V'), ASCII_UPPER_TO_LOWER('W'), ASCII_UPPER_TO_LOWER('X'),
    ASCII_UPPER_TO_LOWER('Y'), ASCII_UPPER_TO_LOWER('Z'),
    '[', '\\', ']', '^', '_',
    '`', 'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i', 'j', 'k', 'l', 'm', 'n', 'o',
    'p', 'q', 'r', 's', 't', 'u', 'v', 'w', 'x', 'y', 'z', '{', '|', '}', '~', ASCII_DEL,
    128, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143,
    144, 145, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158, 159,
    160, 161, 162, 163, 164, 165, 166, 167, 168, 169, 170, 171, 172, 173, 174, 175,
    176, 177, 178, 179, 180, 181, 182, 183, 184, 185, 186, 187, 188, 189, 190, 191,
    192, 193, 194, 195, 196, 197, 198, 199, 200, 201, 202, 203, 204, 205, 206, 207,
    208, 209, 210, 211, 212, 213, 214, 215, 216, 217, 218, 219, 220, 221, 222, 223,
    224, 225, 226, 227, 228, 229, 230, 231, 232, 233, 234, 235, 236, 237, 238, 239,
    240, 241, 242, 243, 244, 245, 246, 247, 248, 249, 250, 251, 252, 253, 254, 255,
};

int tolower(int c)
{
    if (c == EOF) {
        return EOF;
    }
    return lower_map[(unsigned char)c];
}
