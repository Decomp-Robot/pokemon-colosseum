#ifndef SYSDOLPHIN_BASELIB_MEMORY_H
#define SYSDOLPHIN_BASELIB_MEMORY_H

#include <dolphin/types.h>

typedef void* (*HSD_MemAllocFunc)(u32 size, u32 align, u32 param);
typedef void (*HSD_MemFreeFunc)(void* ptr);
typedef void (*HSD_MemResetHeapFunc)(void);
typedef s32 (*HSD_MemCheckHeapFunc)(void);
typedef BOOL (*HSD_MemIsHeapMemFunc)(void* ptr);

/* The allocator interface installed by the game's memory system. */
typedef struct __mem_cb {
    HSD_MemAllocFunc alloc;
    HSD_MemFreeFunc free;
    HSD_MemResetHeapFunc reset_heap;
    HSD_MemCheckHeapFunc check_heap;
    HSD_MemIsHeapMemFunc is_heap_mem;
} __mem_cb;

/* Allocate a size-byte block through the installed SysDolphin allocator. */
void* HSD_Alloc(u32 size);

/* Release a block through the installed SysDolphin allocator. */
void HSD_Free(void* ptr);

/* Test whether a block belongs to the currently installed heap. */
BOOL HSD_IsHeapMem(void* ptr);

/* Install the allocator callbacks and the size of their table. */
void HSD_SetMemCB(__mem_cb* cb, u32 size);

#endif
