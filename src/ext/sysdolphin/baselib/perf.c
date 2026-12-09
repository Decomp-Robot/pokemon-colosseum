#include <sysdolphin/baselib/debug.h>
#include <sysdolphin/baselib/perf.h>

HSD_PerfStat HSD_PerfCurrentStat = { 0 };

void HSD_PerfCountUp(s32 n)
{
    HSD_ASSERT(164, n < 32);
    HSD_PerfCurrentStat.count[n]++;
}
