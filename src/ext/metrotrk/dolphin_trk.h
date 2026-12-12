#ifndef METROTRK_DOLPHIN_TRK_H
#define METROTRK_DOLPHIN_TRK_H

#include <dolphin/types.h>

#ifdef __cplusplus
extern "C" {
#endif

u32 TRKTargetTranslate(u32 address);
void TRK__read_aram(u8* dest, u32 aramAddress, u32* length);
void TRK__write_aram(u8* source, u32 aramAddress, u32* length);

#ifdef __cplusplus
}
#endif

#endif
