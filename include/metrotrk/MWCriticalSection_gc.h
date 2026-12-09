#ifndef METROTRK_MWCRITICALSECTION_GC_H
#define METROTRK_MWCRITICALSECTION_GC_H

#include <dolphin/types.h>

#ifdef __cplusplus
extern "C" {
#endif

void MWInitializeCriticalSection(BOOL* section);
void MWEnterCriticalSection(BOOL* section);
void MWExitCriticalSection(BOOL* section);

#ifdef __cplusplus
}
#endif

#endif
