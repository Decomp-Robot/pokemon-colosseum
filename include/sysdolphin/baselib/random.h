#ifndef SYSDOLPHIN_BASELIB_RANDOM_H
#define SYSDOLPHIN_BASELIB_RANDOM_H

#define HSD_RAND_SAMPLE_BITS 16

extern unsigned int* HSD_RandSeedPtr;

void HSD_RandForgetMemory(void);
int HSD_RandI(int range);
float HSD_RandF(void);
unsigned int HSD_Rand(void);

#endif
