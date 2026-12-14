#ifndef _DOLPHIN_LIBC_CTYPE_H_
#define _DOLPHIN_LIBC_CTYPE_H_

#ifdef __cplusplus
extern "C" {
#endif

extern unsigned char ctype_map[];

enum ctype_flags {
    __control = 0x01,
    __control_space = 0x02,
    __space = 0x04,
    __punctuation = 0x08,
    __digit = 0x10,
    __hex_digit = 0x20,
    __lower_case = 0x40,
    __upper_case = 0x80
};

static inline int isdigit(int c) {
    return ctype_map[(unsigned char)c] & __digit;
}

static inline int isupper(int c) {
    return ctype_map[(unsigned char)c] & __upper_case;
}

int tolower(int c);

#ifdef __cplusplus
}
#endif

#endif // _DOLPHIN_LIBC_CTYPE_H_
