#include "mem_TRK.h"

__declspec(section ".init") void* TRK_memset(void* dest, int val, unsigned int length) {
    TRK_fill_mem(dest, val, length);
    return dest;
}

void TRK_fill_mem(void* dest, int val, unsigned int length) {
    unsigned char* byteDest = (unsigned char*)dest - 1;
    unsigned long* wordDest;
    unsigned int lead;
    unsigned int blocks;
    unsigned int words;
    unsigned int v = (unsigned char)val;

    if (length >= 32) {
        if ((lead = (~(unsigned long)byteDest) & 3) != 0) {
            length -= lead;

            do
                *++byteDest = v;
            while (--lead);
        }

        if (v)
            v |= v << 24 | v << 16 | v << 8;

        wordDest = (unsigned long*)(byteDest + 1) - 1;

        if ((blocks = length >> 5) != 0)
            do {
                *++wordDest = v;
                *++wordDest = v;
                *++wordDest = v;
                *++wordDest = v;
                *++wordDest = v;
                *++wordDest = v;
                *++wordDest = v;
                *++wordDest = v;
            } while (--blocks);

        if ((words = (length & 31) >> 2) != 0)
            do
                *++wordDest = v;
            while (--words);

        byteDest = (unsigned char*)(wordDest + 1) - 1;

        length &= 3;
    }

    if (length)
        do
            *++byteDest = v;
        while (--length);
}

__declspec(section ".init") void* TRK_memcpy(void* dest, const void* src, unsigned int length) {
    const unsigned char* s = (const unsigned char*)src - 1;
    unsigned char* d = (unsigned char*)dest - 1;
    unsigned int count = length + 1;

    while (--count) {
        *++d = *++s;
    }

    return dest;
}
