#include <dolphin.h>
#include <dolphin/os.h>

#include "__os.h"

__declspec(section ".init") asm void __init_hardware(void) {
    nofralloc
    mfmsr r0
    ori r0, r0, 0x2000
    mtmsr r0
    mflr r31
    bl __OSPSInit
    bl __OSFPRInit
    bl __OSCacheInit
    mtlr r31
    blr
}

__declspec(section ".init") asm void __flush_cache(void* address, unsigned int size) {
    nofralloc
    lis r5, 0xFFFF
    ori r5, r5, 0xFFF1
    and r5, r5, r3
    subf r3, r5, r3
    add r4, r4, r3
_loop:
    dcbst 0, r5
    sync
    icbi 0, r5
    addic r5, r5, 8
    addic. r4, r4, -8
    bge _loop
    isync
    blr
}

void __init_user(void) {
    __init_cpp();
}

void __init_cpp(void) {
    void (**ctor)(void);

    for (ctor = _ctors; *ctor != NULL; ctor++) {
        (*ctor)();
    }
}

void _ExitProcess(void) {
    PPCHalt();
}
