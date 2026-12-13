#ifndef METROTRK_DOLPHIN_TRK_H
#define METROTRK_DOLPHIN_TRK_H

#include <stddef.h>

#include <dolphin/types.h>

#ifdef __cplusplus
extern "C" {
#endif

void __TRK_copy_vectors(void);
void __TRK_reset(void);
u32 TRKTargetTranslate(u32 address);
void TRK__read_aram(u8* dest, u32 aramAddress, size_t* length);
void TRK__write_aram(u8* source, u32 aramAddress, size_t* length);

#ifdef __cplusplus
}
#endif

#endif
