#include "flush_cache.h"

#define TRK_CACHE_FLUSH_START_MASK 0xFFFFFFF1
#define TRK_CACHE_FLUSH_STEP 8

asm void TRK_flush_cache(u32 address, int length) {
    nofralloc
    lis r5, TRK_CACHE_FLUSH_START_MASK@h
    ori r5, r5, TRK_CACHE_FLUSH_START_MASK@l
    and r5, r5, r3
    subf r3, r5, r3
    add r4, r4, r3
_loop:
    dcbst 0, r5
    dcbf 0, r5
    sync
    icbi 0, r5
    addic r5, r5, TRK_CACHE_FLUSH_STEP
    addic. r4, r4, -TRK_CACHE_FLUSH_STEP
    bge _loop
    isync
    blr
}
