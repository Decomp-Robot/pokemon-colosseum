#ifndef SYSDOLPHIN_BASELIB_PERF_H
#define SYSDOLPHIN_BASELIB_PERF_H

#include <dolphin/types.h>

typedef struct _HSD_PerfStat {
    u32 unknown[3];
    u32 matrix_load_count;
    u32 count[32];
} HSD_PerfStat;

extern HSD_PerfStat HSD_PerfCurrentStat;

void HSD_PerfCountUp(s32 n);

#endif
