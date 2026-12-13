#ifndef METROTRK_MWTRACE_H
#define METROTRK_MWTRACE_H

#include <dolphin/types.h>

typedef enum TRKTraceLevel {
    kTRKTraceGeneral = 1,
    kTRKTraceDetail = 4,
    kTRKTraceVerbose = 8
} TRKTraceLevel;

#ifdef __cplusplus
extern "C" {
#endif

void MWTRACE(int level, const char* format, ...);
void OutputData(const u8* data, int length);

#ifdef __cplusplus
}
#endif

#endif
