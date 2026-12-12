#include <sysdolphin/baselib/memory.h>
#include <sysdolphin/baselib/random.h>

static const unsigned int HSD_RAND_MULTIPLIER = 214013;
static const unsigned int HSD_RAND_INCREMENT = 2531011;
static const int HSD_RAND_SAMPLE_COUNT = 1 << HSD_RAND_SAMPLE_BITS;

static unsigned int HSD_RandSeed = 1;
unsigned int* HSD_RandSeedPtr = &HSD_RandSeed;

void HSD_RandForgetMemory(void)
{
    if (HSD_IsHeapMem(HSD_RandSeedPtr)) {
        HSD_RandSeedPtr = &HSD_RandSeed;
    }
}

static inline unsigned int RandSample(void)
{
    *HSD_RandSeedPtr = *HSD_RandSeedPtr * HSD_RAND_MULTIPLIER + HSD_RAND_INCREMENT;
    return *HSD_RandSeedPtr >> HSD_RAND_SAMPLE_BITS;
}

int HSD_RandI(int range)
{
    return range * (int) RandSample() / HSD_RAND_SAMPLE_COUNT;
}

float HSD_RandF(void)
{
    return RandSample() / (float) HSD_RAND_SAMPLE_COUNT;
}

unsigned int HSD_Rand(void)
{
    return RandSample();
}
