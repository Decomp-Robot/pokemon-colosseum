#ifndef METROTRK_TARGIMPL_H
#define METROTRK_TARGIMPL_H

#include <stddef.h>
#include <dolphin/types.h>

#include "dserror.h"
#include "nubevent.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum MemoryAccessOptions {
    kUserMemory,
    kDebuggerMemory
} MemoryAccessOptions;

#define PPC_GPR_COUNT 32
#define PPC_FPR_COUNT 32
#define PPC_SR_COUNT 16
#define PPC_GQR_COUNT 8
#define PPC_PSR_COUNT 32
#define PPC_PSR_WORDS 2

#define SPR_FPECR 1022

typedef struct Default_PPC {
    u32 GPR[PPC_GPR_COUNT];
    u32 PC;
    u32 lr;
    u32 cr;
    u32 ctr;
    u32 xer;
} Default_PPC;

typedef struct Float_PPC {
    u64 FPR[PPC_FPR_COUNT];
    u64 FPSCR;
    u64 FPECR;
} Float_PPC;

typedef struct Extended1_PPC_6xx_7xx {
    u32 sr[PPC_SR_COUNT];
    u32 tbl;
    u32 tbu;
    u32 hid0;
    u32 hid1;
    u32 msr;
    u32 pvr;
    u32 ibat0u;
    u32 ibat0l;
    u32 ibat1u;
    u32 ibat1l;
    u32 ibat2u;
    u32 ibat2l;
    u32 ibat3u;
    u32 ibat3l;
    u32 dbat0u;
    u32 dbat0l;
    u32 dbat1u;
    u32 dbat1l;
    u32 dbat2u;
    u32 dbat2l;
    u32 dbat3u;
    u32 dbat3l;
    u32 dmiss;
    u32 dcmp;
    u32 hash1;
    u32 hash2;
    u32 imiss;
    u32 icmp;
    u32 rpa;
    u32 sdr1;
    u32 dar;
    u32 dsisr;
    u32 sprg0;
    u32 sprg1;
    u32 sprg2;
    u32 sprg3;
    u32 dec;
    u32 iabr;
    u32 ear;
    u32 dabr;
    u32 pmc1;
    u32 pmc2;
    u32 pmc3;
    u32 pmc4;
    u32 sia;
    u32 mmcr0;
    u32 mmcr1;
    u32 thrm1;
    u32 thrm2;
    u32 thrm3;
    u32 ictc;
    u32 l2cr;
    u32 ummcr2;
    u32 ubamr;
    u32 ummcr0;
    u32 upmc1;
    u32 upmc2;
    u32 usia;
    u32 ummcr1;
    u32 upmc3;
    u32 upmc4;
    u32 usda;
    u32 mmcr2;
    u32 bamr;
    u32 sda;
    u32 msscr0;
    u32 msscr1;
    u32 pir;
    u32 exceptionID;
    u32 gqr[PPC_GQR_COUNT];
    u32 hid_g;
    u32 wpar;
    u32 dma_u;
    u32 dma_l;
} Extended1_PPC_6xx_7xx;

typedef struct Extended2_PPC_6xx_7xx {
    u32 PSR[PPC_PSR_COUNT][PPC_PSR_WORDS];
} Extended2_PPC_6xx_7xx;

typedef struct ProcessorState_PPC_6xx_7xx {
    Default_PPC Default;
    Float_PPC Float;
    Extended1_PPC_6xx_7xx Extended1;
    Extended2_PPC_6xx_7xx Extended2;
    u32 transport_handler_saved_ra;
} ProcessorState_PPC_6xx_7xx;

typedef ProcessorState_PPC_6xx_7xx ProcessorState_PPC;
extern ProcessorState_PPC gTRKCPUState;

typedef struct TRKState_PPC {
    u32 GPR[PPC_GPR_COUNT];
    u32 lr;
    u32 ctr;
    u32 xer;
    u32 msr;
    u32 dar;
    u32 dsisr;
    BOOL isStopped;
    BOOL inputActivated;
    volatile u8* inputPendingPtr;
} TRKState_PPC;

typedef struct ProcessorRestoreFlags_PPC {
    u8 tbr;
    u8 dec;
    u8 reserved[7];
} ProcessorRestoreFlags_PPC;

extern TRKState_PPC gTRKState;
extern ProcessorRestoreFlags_PPC gTRKRestoreFlags;

u32 __TRK_get_MSR(void);
void __TRK_set_MSR(u32 msr);
void TRKSaveExtended1Block(void);
void TRKRestoreExtended1Block(void);
void TRKInterruptHandler(void);
void TRKSwapAndGo(void);
void TRKInterruptHandlerEnableInterrupts(void);
void TRKPostInterruptEvent(void);

DSError TRKInitializeTarget(void);
DSError TRKTargetContinue(void);
DSError TRKTargetInterrupt(TRKEvent* event);
BOOL TRKTargetStopped(void);
void TRKTargetSetStopped(BOOL stopped);
DSError TRKTargetStop(void);
u32 TRKTargetGetPC(void);
DSError TRKTargetStepOutOfRange(u32 rangeStart, u32 rangeEnd, BOOL stepOver);
DSError TRKTargetSingleStep(u32 count, BOOL stepOver);
DSError TRKTargetAddStopInfo(TRKBuffer* buffer);
void TRKTargetAddExceptionInfo(TRKBuffer* buffer);
DSError TRKTargetAccessARAM(u32 mainAddress, u32 aramAddress, u32* length, BOOL read);
DSError TRKTargetAccessMemory(void* data, u32 start, size_t* length,
                              MemoryAccessOptions accessOptions, BOOL read);
DSError TRKTargetReadInstruction(void* data, u32 start);
DSError TRKTargetAccessDefault(u32 firstRegister, u32 lastRegister, TRKBuffer* buffer,
                               size_t* length, BOOL read);
DSError TRKTargetAccessFP(u32 firstRegister, u32 lastRegister, TRKBuffer* buffer,
                          size_t* length, BOOL read);
DSError TRKTargetAccessExtended1(u32 firstRegister, u32 lastRegister, TRKBuffer* buffer,
                                 size_t* length, BOOL read);
DSError TRKTargetAccessExtended2(u32 firstRegister, u32 lastRegister, TRKBuffer* buffer,
                                 size_t* length, BOOL read);
DSError TRKTargetSupportRequest(void);
void TRKTargetSetInputPendingPtr(volatile u8* inputPendingPtr);

#ifdef __cplusplus
}
#endif

#endif
