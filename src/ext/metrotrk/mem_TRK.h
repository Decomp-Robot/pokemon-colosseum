#ifndef METROTRK_MEM_TRK_H
#define METROTRK_MEM_TRK_H

#ifdef __cplusplus
extern "C" {
#endif

void TRK_fill_mem(void* dest, int val, unsigned int length);
void* TRK_memset(void* dest, int val, unsigned int length);
void* TRK_memcpy(void* dest, const void* src, unsigned int length);

#ifdef __cplusplus
}
#endif

#endif
