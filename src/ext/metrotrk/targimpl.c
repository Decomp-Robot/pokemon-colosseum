#include "targimpl.h"

#include <dolphin/base/PPCArch.h>
#include <string.h>

#include "MWTrace.h"
#include "dispatch.h"
#include "dolphin_trk.h"
#include "dolphin_trk_glue.h"
#include "flush_cache.h"
#include "notify.h"
#include "packet.h"
#include "support.h"

typedef struct MemoryRange {
    u8* start;
    u8* end;
    BOOL readable;
    BOOL writeable;
} MemoryRange;

typedef enum ValidMemoryOptions {
    kMemoryReadable,
    kMemoryWriteable
} ValidMemoryOptions;

const MemoryRange gTRKMemMap[] = {{NULL, (u8*)-1, TRUE, TRUE}};

typedef struct StopInfo_PPC {
    u32 PC;
    u32 PCInstruction;
    u16 exceptionID;
} StopInfo_PPC;

typedef struct TRKExceptionStatus {
    StopInfo_PPC exceptionInfo;
    u8 inTRK;
    u8 exceptionDetected;
} TRKExceptionStatus;

typedef struct TRKStepStatus {
    BOOL active;
    DSMessageStepOptions type;
    u32 count;
    u32 rangeStart;
    u32 rangeEnd;
} TRKStepStatus;

typedef enum PPCExceptionVector {
    kPPCMachineCheck = 0x200,
    kPPCDataStorage = 0x300,
    kPPCInstructionStorage = 0x400,
    kPPCExternalInterrupt = 0x500,
    kPPCAlignment = 0x600,
    kPPCProgramException = 0x700,
    kPPCFloatingPointUnavailable = 0x800,
    kPPCTraceException = 0xD00,
    kPPCInstructionTLBMiss = 0x1000,
    kPPCDataLoadTLBMiss = 0x1100,
    kPPCDataStoreTLBMiss = 0x1200,
    kPPCInstructionBreakpoint = 0x1300
} PPCExceptionVector;

#define PPC_INSTRUCTION_SIZE (sizeof(u32))
#define PPC_CR_ALL_FIELDS 0xFF
#define PPC_MSR_INTERRUPT_BITS (MSR_EE | MSR_RI)

ProcessorRestoreFlags_PPC gTRKRestoreFlags = {FALSE, FALSE, {0}};
static TRKExceptionStatus gTRKExceptionStatus = {{0, 0, 0}, TRUE, FALSE};
static TRKStepStatus gTRKStepStatus = {FALSE, kDSStepIntoCount, 0, 0, 0};

static u16 TRK_saved_exceptionID = 0;
TRKState_PPC gTRKState;
ProcessorState_PPC gTRKCPUState;
Default_PPC gTRKSaveState;
typedef u8 RegisterValue128[16];
static RegisterValue128 TRKvalue128_temp;

static asm void TRKExceptionHandler(u16 exceptionID);
DSError TRKValidMemory32(const void* address, size_t length, ValidMemoryOptions access);

asm u32 __TRK_get_MSR(void) {
    nofralloc
    mfmsr r3
    blr
}

asm void __TRK_set_MSR(register u32 msr) {
    nofralloc
    mtmsr msr
    blr
}

static asm void TRK_ppc_memcpy(register void* dest, register const void* src,
                               register size_t length, register u32 destMSR, register u32 srcMSR) {
    nofralloc
    mfmsr r8
    li r10, 0
copyByte:
    cmpw r10, length
    beq copyDone
    mtmsr srcMSR
    sync
    lbzx r9, r10, src
    mtmsr destMSR
    sync
    stbx r9, r10, dest
    addi r10, r10, 1
    b copyByte
copyDone:
    mtmsr r8
    sync
    blr
}

asm void TRKInterruptHandler(void) {
    nofralloc
    mtsrr0 r2
    mtsrr1 r4
    mfsprg r4, 3
    mfcr r2
    mtsprg 3, r2
    lis r2, gTRKState@h
    ori r2, r2, gTRKState@l
    lwz r2, TRKState_PPC.msr(r2)
    ori r2, r2, PPC_MSR_INTERRUPT_BITS
    xori r2, r2, PPC_MSR_INTERRUPT_BITS
    sync
    mtmsr r2
    sync
    lis r2, TRK_saved_exceptionID@h
    ori r2, r2, TRK_saved_exceptionID@l
    sth r3, 0x0(r2)
    cmpwi r3, kPPCExternalInterrupt
    bne saveTargetState
    lis r2, gTRKCPUState@h
    ori r2, r2, gTRKCPUState@l
    mflr r3
    stw r3, ProcessorState_PPC.transport_handler_saved_ra(r2)
    bl TRKUARTInterruptHandler
    lis r2, gTRKCPUState@h
    ori r2, r2, gTRKCPUState@l
    lwz r3, ProcessorState_PPC.transport_handler_saved_ra(r2)
    mtlr r3
    lis r2, gTRKState@h
    ori r2, r2, gTRKState@l
    lwz r2, TRKState_PPC.inputPendingPtr(r2)
    lbz r2, 0x0(r2)
    cmpwi r2, FALSE
    beq returnFromInterrupt
    lis r2, gTRKExceptionStatus@h
    ori r2, r2, gTRKExceptionStatus@l
    lbz r2, TRKExceptionStatus.inTRK(r2)
    cmpwi r2, TRUE
    beq returnFromInterrupt
    lis r2, gTRKState@h
    ori r2, r2, gTRKState@l
    li r3, TRUE
    stb r3, TRKState_PPC.inputActivated(r2)
    b saveTargetState
returnFromInterrupt:
    lis r2, gTRKSaveState@h
    ori r2, r2, gTRKSaveState@l
    lwz r3, Default_PPC.cr(r2)
    mtcrf PPC_CR_ALL_FIELDS, r3
    lwz r3, Default_PPC.GPR[3](r2)
    lwz r2, Default_PPC.GPR[2](r2)
    rfi
saveTargetState:
    lis r2, TRK_saved_exceptionID@h
    ori r2, r2, TRK_saved_exceptionID@l
    lhz r3, 0x0(r2)
    lis r2, gTRKExceptionStatus@h
    ori r2, r2, gTRKExceptionStatus@l
    lbz r2, TRKExceptionStatus.inTRK(r2)
    cmpwi r2, FALSE
    bne TRKExceptionHandler
    lis r2, gTRKCPUState@h
    ori r2, r2, gTRKCPUState@l
    stw r0, ProcessorState_PPC.Default.GPR[0](r2)
    stw r1, ProcessorState_PPC.Default.GPR[1](r2)
    mfsprg r0, 1
    stw r0, ProcessorState_PPC.Default.GPR[2](r2)
    sth r3, ProcessorState_PPC.Extended1.exceptionID(r2)
    sth r3, (ProcessorState_PPC.Extended1.exceptionID + sizeof(u16))(r2)
    mfsprg r0, 2
    stw r0, ProcessorState_PPC.Default.GPR[3](r2)
    stmw r4, ProcessorState_PPC.Default.GPR[4](r2)
    mfsrr0 r27
    mflr r28
    mfsprg r29, 3
    mfctr r30
    mfxer r31
    stmw r27, ProcessorState_PPC.Default.PC(r2)
    bl TRKSaveExtended1Block
    lis r2, gTRKExceptionStatus@h
    ori r2, r2, gTRKExceptionStatus@l
    li r3, TRUE
    stb r3, TRKExceptionStatus.inTRK(r2)
    lis r2, gTRKState@h
    ori r2, r2, gTRKState@l
    lwz r0, TRKState_PPC.msr(r2)
    sync
    mtmsr r0
    sync
    lwz r0, TRKState_PPC.lr(r2)
    mtlr r0
    lwz r0, TRKState_PPC.ctr(r2)
    mtctr r0
    lwz r0, TRKState_PPC.xer(r2)
    mtxer r0
    lwz r0, TRKState_PPC.dsisr(r2)
    mtdsisr r0
    lwz r0, TRKState_PPC.dar(r2)
    mtdar r0
    lmw r3, TRKState_PPC.GPR[3](r2)
    lwz r0, TRKState_PPC.GPR[0](r2)
    lwz r1, TRKState_PPC.GPR[1](r2)
    lwz r2, TRKState_PPC.GPR[2](r2)
    b TRKPostInterruptEvent
}

static asm void TRKExceptionHandler(register u16 exceptionID) {
    nofralloc
    lis r2, gTRKExceptionStatus@h
    ori r2, r2, gTRKExceptionStatus@l
    sth r3, TRKExceptionStatus.exceptionInfo.exceptionID(r2)
    mfsrr0 r3
    stw r3, TRKExceptionStatus.exceptionInfo.PC(r2)
    lhz r3, TRKExceptionStatus.exceptionInfo.exceptionID(r2)
    cmpwi r3, kPPCMachineCheck
    beq skipInstruction
    cmpwi r3, kPPCDataStorage
    beq skipInstruction
    cmpwi r3, kPPCInstructionStorage
    beq skipInstruction
    cmpwi r3, kPPCAlignment
    beq skipInstruction
    cmpwi r3, kPPCProgramException
    beq skipInstruction
    cmpwi r3, kPPCFloatingPointUnavailable
    beq skipInstruction
    cmpwi r3, kPPCInstructionTLBMiss
    beq skipInstruction
    cmpwi r3, kPPCDataLoadTLBMiss
    beq skipInstruction
    cmpwi r3, kPPCDataStoreTLBMiss
    beq skipInstruction
    cmpwi r3, kPPCInstructionBreakpoint
    beq skipInstruction
    b returnFromException
skipInstruction:
    mfsrr0 r3
    addi r3, r3, PPC_INSTRUCTION_SIZE
    mtsrr0 r3
returnFromException:
    lis r2, gTRKExceptionStatus@h
    ori r2, r2, gTRKExceptionStatus@l
    li r3, TRUE
    stb r3, TRKExceptionStatus.exceptionDetected(r2)
    mfsprg r3, 3
    mtcrf PPC_CR_ALL_FIELDS, r3
    mfsprg r2, 1
    mfsprg r3, 2
    rfi
}

asm void TRKSwapAndGo(void) {
    nofralloc
    lis r3, gTRKState@h
    ori r3, r3, gTRKState@l
    stmw r0, TRKState_PPC.GPR[0](r3)
    mfmsr r0
    stw r0, TRKState_PPC.msr(r3)
    mflr r0
    stw r0, TRKState_PPC.lr(r3)
    mfctr r0
    stw r0, TRKState_PPC.ctr(r3)
    mfxer r0
    stw r0, TRKState_PPC.xer(r3)
    mfdsisr r0
    stw r0, TRKState_PPC.dsisr(r3)
    mfdar r0
    stw r0, TRKState_PPC.dar(r3)
    li r1, PPC_MSR_INTERRUPT_BITS
    nor r1, r1, r1
    mfmsr r3
    and r3, r3, r1
    mtmsr r3
    lis r2, gTRKState@h
    ori r2, r2, gTRKState@l
    lwz r2, TRKState_PPC.inputPendingPtr(r2)
    lbz r2, 0x0(r2)
    cmpwi r2, FALSE
    beq resumeTarget
    lis r2, gTRKState@h
    ori r2, r2, gTRKState@l
    li r3, TRUE
    stb r3, TRKState_PPC.inputActivated(r2)
    b TRKInterruptHandlerEnableInterrupts
resumeTarget:
    lis r2, gTRKExceptionStatus@h
    ori r2, r2, gTRKExceptionStatus@l
    li r3, FALSE
    stb r3, TRKExceptionStatus.inTRK(r2)
    bl TRKRestoreExtended1Block
    lis r2, gTRKCPUState@h
    ori r2, r2, gTRKCPUState@l
    lmw r27, ProcessorState_PPC.Default.PC(r2)
    mtsrr0 r27
    mtlr r28
    mtcrf PPC_CR_ALL_FIELDS, r29
    mtctr r30
    mtxer r31
    lmw r3, ProcessorState_PPC.Default.GPR[3](r2)
    lwz r0, ProcessorState_PPC.Default.GPR[0](r2)
    lwz r1, ProcessorState_PPC.Default.GPR[1](r2)
    lwz r2, ProcessorState_PPC.Default.GPR[2](r2)
    rfi
}

asm void TRKInterruptHandlerEnableInterrupts(void) {
    nofralloc
    lis r2, gTRKState@h
    ori r2, r2, gTRKState@l
    lwz r0, TRKState_PPC.msr(r2)
    sync
    mtmsr r0
    sync
    lwz r0, TRKState_PPC.lr(r2)
    mtlr r0
    lwz r0, TRKState_PPC.ctr(r2)
    mtctr r0
    lwz r0, TRKState_PPC.xer(r2)
    mtxer r0
    lwz r0, TRKState_PPC.dsisr(r2)
    mtdsisr r0
    lwz r0, TRKState_PPC.dar(r2)
    mtdar r0
    lmw r3, TRKState_PPC.GPR[3](r2)
    lwz r0, TRKState_PPC.GPR[0](r2)
    lwz r1, TRKState_PPC.GPR[1](r2)
    lwz r2, TRKState_PPC.GPR[2](r2)
    b TRKPostInterruptEvent
}

#define PPC_FPSCR_ALL_FIELDS 0xFF
#define PSQ_BOTH_ELEMENTS 0
#define PSQ_GQR_INDEX_0 0

static asm void ReadFPSCR(register f64* value) {
    nofralloc
    stwu r1, -0x40(r1)
    stfd f31, 0x10(r1)
    psq_st f31, 0x20(r1), PSQ_BOTH_ELEMENTS, PSQ_GQR_INDEX_0
    mffs f31
    stfd f31, 0(value)
    psq_l f31, 0x20(r1), PSQ_BOTH_ELEMENTS, PSQ_GQR_INDEX_0
    lfd f31, 0x10(r1)
    addi r1, r1, 0x40
    blr
}

static asm void WriteFPSCR(register const f64* value) {
    nofralloc
    stwu r1, -0x40(r1)
    stfd f31, 0x10(r1)
    psq_st f31, 0x20(r1), PSQ_BOTH_ELEMENTS, PSQ_GQR_INDEX_0
    lfd f31, 0(value)
    mtfsf PPC_FPSCR_ALL_FIELDS, f31
    psq_l f31, 0x20(r1), PSQ_BOTH_ELEMENTS, PSQ_GQR_INDEX_0
    lfd f31, 0x10(r1)
    addi r1, r1, 0x40
    blr
}

DSError TRKTargetAccessARAM(u32 mainAddress, u32 aramAddress, u32* length, BOOL read) {
    DSError error = kNoError;
    TRKExceptionStatus savedStatus = gTRKExceptionStatus;
    u8* buffer = (u8*)mainAddress;

    gTRKExceptionStatus.exceptionDetected = FALSE;
    if (read) {
        TRK__read_aram(buffer, aramAddress, length);
    } else {
        TRK__write_aram(buffer, aramAddress, length);
    }

    if (gTRKExceptionStatus.exceptionDetected) {
        *length = 0;
        error = kCWDSException;
    }
    gTRKExceptionStatus = savedStatus;
    return error;
}

void TRKTargetSetInputPendingPtr(volatile u8* inputPendingPtr) {
    gTRKState.inputPendingPtr = inputPendingPtr;
}

DSError TRKTargetStop(void) {
    gTRKState.isStopped = TRUE;
    return kNoError;
}

void TRKTargetSetStopped(BOOL stopped) {
    gTRKState.isStopped = stopped;
}

BOOL TRKTargetStopped(void) {
    return gTRKState.isStopped;
}

typedef enum TRKSupportRegister {
    kSupportCommandResultRegister = 3,
    kSupportArg1Register,
    kSupportArg2Register,
    kSupportArg3Register
} TRKSupportRegister;

DSError TRKTargetSupportRequest(void) {
    DSIOResult ioResult;
    size_t* length;
    TRKCommand command;
    DSError error;
    u32 position;
    TRKEvent event;

    command = (TRKCommand)gTRKCPUState.Default.GPR[kSupportCommandResultRegister];
    if (command != TRK_CMD_ReadFile && command != TRK_CMD_WriteFile &&
        command != TRK_CMD_OpenFile && command != TRK_CMD_CloseFile &&
        command != TRK_CMD_PositionFile) {
        TRKConstructEvent(&event, kExceptionEvent);
        TRKPostEvent(&event);
        return kNoError;
    } else if (command == TRK_CMD_OpenFile) {
        error = HandleOpenFileSupportRequest(
            (const char*)gTRKCPUState.Default.GPR[kSupportArg1Register],
            (u8)gTRKCPUState.Default.GPR[kSupportArg2Register],
            (u32*)gTRKCPUState.Default.GPR[kSupportArg3Register], &ioResult);

        if (ioResult == kDSIONoError && error != kNoError) {
            ioResult = kDSIOError;
        }
        gTRKCPUState.Default.GPR[kSupportCommandResultRegister] = ioResult;
    } else if (command == TRK_CMD_CloseFile) {
        error = HandleCloseFileSupportRequest(
            gTRKCPUState.Default.GPR[kSupportArg1Register], &ioResult);

        if (ioResult == kDSIONoError && error != kNoError) {
            ioResult = kDSIOError;
        }
        gTRKCPUState.Default.GPR[kSupportCommandResultRegister] = ioResult;
    } else if (command == TRK_CMD_PositionFile) {
        position = *(u32*)gTRKCPUState.Default.GPR[kSupportArg2Register];
        error = HandlePositionFileSupportRequest(
            gTRKCPUState.Default.GPR[kSupportArg1Register], &position,
            (u8)gTRKCPUState.Default.GPR[kSupportArg3Register], &ioResult);

        if (ioResult == kDSIONoError && error != kNoError) {
            ioResult = kDSIOError;
        }
        gTRKCPUState.Default.GPR[kSupportCommandResultRegister] = ioResult;
        *(u32*)gTRKCPUState.Default.GPR[kSupportArg2Register] = position;
    } else {
        length = (size_t*)gTRKCPUState.Default.GPR[kSupportArg2Register];
        error = TRKSuppAccessFile(gTRKCPUState.Default.GPR[kSupportArg1Register],
            (u8*)gTRKCPUState.Default.GPR[kSupportArg3Register], length,
            &ioResult, TRUE, command == TRK_CMD_ReadFile);

        if (ioResult == kDSIONoError && error != kNoError) {
            ioResult = kDSIOError;
        }
        gTRKCPUState.Default.GPR[kSupportCommandResultRegister] = ioResult;
        if (command == TRK_CMD_ReadFile) {
            TRK_flush_cache(gTRKCPUState.Default.GPR[kSupportArg3Register], *length);
        }
    }

    gTRKCPUState.Default.PC += PPC_INSTRUCTION_SIZE;
    return error;
}

u32 TRKTargetGetPC(void) {
    return gTRKCPUState.Default.PC;
}

typedef enum FPRegister {
    kFpscrRegister = PPC_FPR_COUNT,
    kFpecrRegister
} FPRegister;

#define REGISTER_ACCESS_INSTRUCTION_COUNT 10
#define REGISTER_ACCESS_BUFFER_GPR 3
#define REGISTER_ACCESS_SCRATCH_GPR 4

#define INSTR_NOP 0x60000000
#define INSTR_BLR 0x4E800020
#define INSTR_PSQ_ST(psr, offset, rDest, w, gqr)                                                   \
    (0xF0000000 | (psr << 21) | (rDest << 16) | (w << 15) | (gqr << 12) | offset)
#define INSTR_PSQ_L(psr, offset, rSrc, w, gqr)                                                     \
    (0xE0000000 | (psr << 21) | (rSrc << 16) | (w << 15) | (gqr << 12) | offset)
#define INSTR_STW(rSrc, offset, rDest) (0x90000000 | (rSrc << 21) | (rDest << 16) | offset)
#define INSTR_LWZ(rDest, offset, rSrc) (0x80000000 | (rDest << 21) | (rSrc << 16) | offset)
#define INSTR_STFD(fprSrc, offset, rDest) (0xD8000000 | (fprSrc << 21) | (rDest << 16) | offset)
#define INSTR_LFD(fprDest, offset, rSrc) (0xC8000000 | (fprDest << 21) | (rSrc << 16) | offset)
#define INSTR_MFSPR(rDest, spr)                                                                    \
    (0x7C000000 | (rDest << 21) | ((spr & 0xFE0) << 6) | ((spr & 0x1F) << 16) | 0x2A6)
#define INSTR_MTSPR(spr, rSrc)                                                                     \
    (0x7C000000 | (rSrc << 21) | ((spr & 0xFE0) << 6) | ((spr & 0x1F) << 16) | 0x3A6)

static inline DSError TRKPPCAccessSpecialReg(void* value, u32* instructions) {
    typedef void (*AsmAccess)(void*, void*);
    AsmAccess access;
    instructions[REGISTER_ACCESS_INSTRUCTION_COUNT - 1] = INSTR_BLR;
    access = (AsmAccess)instructions;
    TRK_flush_cache((u32)instructions, REGISTER_ACCESS_INSTRUCTION_COUNT * sizeof(*instructions));
    access(value, TRKvalue128_temp);
    return kNoError;
}

static inline DSError TRKPPCAccessSPR(u32* value, u32 spr, BOOL read) {
    u32 instructions[REGISTER_ACCESS_INSTRUCTION_COUNT] = {
        INSTR_NOP, INSTR_NOP, INSTR_NOP, INSTR_NOP, INSTR_NOP,
        INSTR_NOP, INSTR_NOP, INSTR_NOP, INSTR_NOP, INSTR_NOP
    };

    if (read) {
        instructions[0] = INSTR_MFSPR(REGISTER_ACCESS_SCRATCH_GPR, spr);
        instructions[1] = INSTR_STW(REGISTER_ACCESS_SCRATCH_GPR, 0, REGISTER_ACCESS_BUFFER_GPR);
    } else {
        instructions[0] = INSTR_LWZ(REGISTER_ACCESS_SCRATCH_GPR, 0, REGISTER_ACCESS_BUFFER_GPR);
        instructions[1] = INSTR_MTSPR(spr, REGISTER_ACCESS_SCRATCH_GPR);
    }

    return TRKPPCAccessSpecialReg(value, instructions);
}

static inline DSError TRKPPCAccessPairedSingleRegister(void* value, u32 psr, BOOL read) {
    u32 instructions[REGISTER_ACCESS_INSTRUCTION_COUNT] = {
        INSTR_NOP, INSTR_NOP, INSTR_NOP, INSTR_NOP, INSTR_NOP,
        INSTR_NOP, INSTR_NOP, INSTR_NOP, INSTR_NOP, INSTR_NOP
    };

    if (read) {
        instructions[0] = INSTR_PSQ_ST(psr, 0, REGISTER_ACCESS_BUFFER_GPR,
                                      PSQ_BOTH_ELEMENTS, PSQ_GQR_INDEX_0);
    } else {
        instructions[0] = INSTR_PSQ_L(psr, 0, REGISTER_ACCESS_BUFFER_GPR,
                                     PSQ_BOTH_ELEMENTS, PSQ_GQR_INDEX_0);
    }

    return TRKPPCAccessSpecialReg(value, instructions);
}

typedef union FPRegisterValue {
    u64 bits;
    f64 fp;
    struct {
        u32 high;
        u32 low;
    } words;
} FPRegisterValue;

static inline DSError TRKPPCAccessFPRegister(FPRegisterValue* value, u32 reg, BOOL read) {
    const u32 lowWordMask = 0xFFFFFFFF;
    DSError error = kNoError;
    u32 instructions[REGISTER_ACCESS_INSTRUCTION_COUNT] = {
        INSTR_NOP, INSTR_NOP, INSTR_NOP, INSTR_NOP, INSTR_NOP,
        INSTR_NOP, INSTR_NOP, INSTR_NOP, INSTR_NOP, INSTR_NOP
    };

    if (reg < kFpscrRegister) {
        if (read) {
            instructions[0] = INSTR_STFD(reg, 0, REGISTER_ACCESS_BUFFER_GPR);
        } else {
            instructions[0] = INSTR_LFD(reg, 0, REGISTER_ACCESS_BUFFER_GPR);
        }

        error = TRKPPCAccessSpecialReg(value, instructions);
    } else if (reg == kFpscrRegister) {
        if (read) {
            ReadFPSCR(&value->fp);
        } else {
            WriteFPSCR(&value->fp);
        }

        value->bits &= lowWordMask;
    } else if (reg == kFpecrRegister) {
        if (!read) {
            value->words.high = value->words.low;
        }

        error = TRKPPCAccessSPR(&value->words.high, SPR_FPECR, read);
        if (read) {
            value->bits = value->words.high & (u64)lowWordMask;
        }
    }

    return error;
}

#define PPC_SUPPORT_TRAP 0x0FE00000

static inline DSError TRKTargetEnableTrace(BOOL enable) {
    if (enable) {
        gTRKCPUState.Extended1.msr |= MSR_SE;
    } else {
        gTRKCPUState.Extended1.msr &= ~MSR_SE;
    }
    return kNoError;
}

static inline BOOL TRKTargetStepDone(void) {
    BOOL done = TRUE;

    if (gTRKStepStatus.active && (u16)gTRKCPUState.Extended1.exceptionID == kPPCTraceException) {
        switch (gTRKStepStatus.type) {
        case kDSStepIntoCount:
            if (gTRKStepStatus.count > 0) {
                done = FALSE;
            }
            break;
        case kDSStepIntoRange:
            if (gTRKCPUState.Default.PC >= gTRKStepStatus.rangeStart &&
                gTRKCPUState.Default.PC <= gTRKStepStatus.rangeEnd) {
                done = FALSE;
            }
            break;
        default:
            break;
        }
    }
    return done;
}

static inline DSError TRKTargetDoStep(void) {
    gTRKStepStatus.active = TRUE;
    MWTRACE(kTRKTraceGeneral, "TargetDoStep()\n");
    TRKTargetEnableTrace(TRUE);
    if (gTRKStepStatus.type == kDSStepIntoCount || gTRKStepStatus.type == kDSStepOverCount) {
        gTRKStepStatus.count--;
    }
    TRKTargetSetStopped(FALSE);
    return kNoError;
}

static inline BOOL TRKTargetCheckStep(void) {
    if (gTRKStepStatus.active) {
        TRKTargetEnableTrace(FALSE);
        if (TRKTargetStepDone()) {
            gTRKStepStatus.active = FALSE;
        } else {
            TRKTargetDoStep();
        }
    }
    return gTRKStepStatus.active;
}

DSError TRKTargetStepOutOfRange(u32 rangeStart, u32 rangeEnd, BOOL stepOver) {
    DSError error;

    if (stepOver) {
        error = kUnsupportedError;
    } else {
        gTRKStepStatus.rangeStart = rangeStart;
        gTRKStepStatus.rangeEnd = rangeEnd;
        gTRKStepStatus.type = kDSStepIntoRange;
        error = TRKTargetDoStep();
    }
    return error;
}

DSError TRKTargetSingleStep(u32 count, BOOL stepOver) {
    DSError error;

    if (stepOver) {
        error = kUnsupportedError;
    } else {
        gTRKStepStatus.count = count;
        gTRKStepStatus.type = kDSStepIntoCount;
        error = TRKTargetDoStep();
    }
    return error;
}

typedef struct TRKStopInfoPacket {
    TRKPacketPrefix prefix;
    u32 pc;
    u32 instruction;
    u32 exceptionID;
    u8 reserved[TRK_PACKET_HEADER_SIZE - sizeof(TRKPacketPrefix) - 3 * sizeof(u32)];
} TRKStopInfoPacket;

void TRKTargetAddExceptionInfo(TRKBuffer* buffer) {
    u32 instruction;
    TRKStopInfoPacket packet;

    memset(&packet, 0, sizeof(packet));
    packet.prefix.size = sizeof(packet);
    packet.prefix.command = TRK_CMD_NotifyException;
    packet.pc = gTRKExceptionStatus.exceptionInfo.PC;
    TRKTargetReadInstruction(&instruction, gTRKExceptionStatus.exceptionInfo.PC);
    packet.instruction = instruction;
    packet.exceptionID = gTRKExceptionStatus.exceptionInfo.exceptionID;
    TRKAppendBuffer_ui8(buffer, (const u8*)&packet, sizeof(packet));
}

DSError TRKTargetAddStopInfo(TRKBuffer* buffer) {
    u32 instruction;
    TRKStopInfoPacket packet;

    memset(&packet, 0, sizeof(packet));
    packet.prefix.size = sizeof(packet);
    packet.prefix.command = TRK_CMD_NotifyStopped;
    packet.pc = gTRKCPUState.Default.PC;
    TRKTargetReadInstruction(&instruction, gTRKCPUState.Default.PC);
    packet.instruction = instruction;
    packet.exceptionID = (u16)gTRKCPUState.Extended1.exceptionID;
    return TRKAppendBuffer_ui8(buffer, (const u8*)&packet, sizeof(packet));
}

DSError TRKTargetInterrupt(TRKEvent* event) {
    DSError error = kNoError;

    switch (event->type) {
    case kBreakpointEvent:
    case kExceptionEvent:
        if (!TRKTargetCheckStep()) {
            TRKTargetSetStopped(TRUE);
            error = TRKDoNotifyStopped(TRK_CMD_NotifyStopped);
        }
        break;
    default:
        break;
    }
    return error;
}

void TRKPostInterruptEvent(void) {
    NubEventType eventType;
    TRKEvent event;
    u32 instruction;

    if (gTRKState.inputActivated) {
        gTRKState.inputActivated = FALSE;
    } else {
        switch ((u16)gTRKCPUState.Extended1.exceptionID) {
        case kPPCTraceException:
        case kPPCProgramException:
            TRKTargetReadInstruction(&instruction, gTRKCPUState.Default.PC);
            if (instruction == PPC_SUPPORT_TRAP) {
                eventType = kSupportEvent;
            } else {
                eventType = kBreakpointEvent;
            }
            break;
        default:
            eventType = kExceptionEvent;
            break;
        }
        TRKConstructEvent(&event, eventType);
        TRKPostEvent(&event);
    }
}

DSError TRKTargetAccessExtended2(u32 firstRegister, u32 lastRegister, TRKBuffer* b,
                                 size_t* registerStorageSize, BOOL read) {
    TRKExceptionStatus savedException;
    u32 i;
    u32 sprValue;
    u32 pairedValue[PPC_PSR_WORDS];
    DSError err;

    if (lastRegister > PPC_PSR_COUNT - 1)
        return kInvalidRegister;

    savedException = gTRKExceptionStatus;
    gTRKExceptionStatus.exceptionDetected = FALSE;

    TRKPPCAccessSPR(&sprValue, HID2, TRUE);

    sprValue |= (HID2_PSE | HID2_LSQE);
    TRKPPCAccessSPR(&sprValue, HID2, FALSE);

    sprValue = 0;
    TRKPPCAccessSPR(&sprValue, GQR0, FALSE);

    *registerStorageSize = 0;
    err = kNoError;

    for (i = firstRegister; (i <= lastRegister) && (err == kNoError); i++) {
        if (read) {
            const u64* bits = (const u64*)pairedValue;
            TRKPPCAccessPairedSingleRegister(pairedValue, i, read);
            err = TRKAppendBuffer1_ui64(b, *bits);
        } else {
            u64* bits = (u64*)pairedValue;
            TRKReadBuffer1_ui64(b, bits);
            err = TRKPPCAccessPairedSingleRegister(pairedValue, i, read);
        }

        *registerStorageSize += sizeof(u64);
    }

    if (gTRKExceptionStatus.exceptionDetected) {
        *registerStorageSize = 0;
        err = kCWDSException;
    }

    gTRKExceptionStatus = savedException;

    return err;
}

DSError TRKTargetAccessExtended1(u32 firstRegister, u32 lastRegister, TRKBuffer* buffer,
                                 size_t* length, BOOL read) {
    TRKExceptionStatus savedStatus;
    DSError error;
    u32* registers;
    int count;

    if (lastRegister > sizeof(gTRKCPUState.Extended1) / sizeof(u32) - 1) {
        return kInvalidRegister;
    }

    savedStatus = gTRKExceptionStatus;
    gTRKExceptionStatus.exceptionDetected = FALSE;
    *length = 0;

    if (firstRegister <= lastRegister) {
        registers = (u32*)&gTRKCPUState.Extended1 + firstRegister;
        count = lastRegister - firstRegister + 1;
        *length += count * sizeof(u32);

        if (read) {
            error = TRKAppendBuffer_ui32(buffer, registers, count);
        } else {
            if (registers <= &gTRKCPUState.Extended1.tbu &&
                registers + count - 1 >= &gTRKCPUState.Extended1.tbl) {
                gTRKRestoreFlags.tbr = TRUE;
            }

            if (registers <= &gTRKCPUState.Extended1.dec &&
                registers + count - 1 >= &gTRKCPUState.Extended1.dec) {
                gTRKRestoreFlags.dec = TRUE;
            }
            error = TRKReadBuffer_ui32(buffer, registers, count);
        }
    }

    if (gTRKExceptionStatus.exceptionDetected) {
        *length = 0;
        error = kCWDSException;
    }
    gTRKExceptionStatus = savedStatus;
    return error;
}

DSError TRKTargetAccessFP(u32 firstRegister, u32 lastRegister, TRKBuffer* buffer,
                          size_t* length, BOOL read) {
    FPRegisterValue value;
    DSError error;
    TRKExceptionStatus tempExceptionStatus;
    u32 current;

    if (lastRegister > kFpecrRegister) {
        return kInvalidRegister;
    }

    tempExceptionStatus = gTRKExceptionStatus;
    gTRKExceptionStatus.exceptionDetected = FALSE;

    __TRK_set_MSR(__TRK_get_MSR() | MSR_FP);

    *length = 0;
    error = kNoError;

    for (current = firstRegister; (current <= lastRegister) && (error == kNoError); current++) {
        if (read) {
            TRKPPCAccessFPRegister(&value, current, read);
            error = TRKAppendBuffer1_ui64(buffer, value.bits);
        } else {
            TRKReadBuffer1_ui64(buffer, &value.bits);
            error = TRKPPCAccessFPRegister(&value, current, read);
        }
        *length += sizeof(f64);
    }

    if (gTRKExceptionStatus.exceptionDetected) {
        *length = 0;
        error = kCWDSException;
    }

    gTRKExceptionStatus = tempExceptionStatus;
    return error;
}

DSError TRKTargetAccessDefault(u32 firstRegister, u32 lastRegister, TRKBuffer* buffer,
                               size_t* length, BOOL read) {
    DSError error;
    int count;
    u32* registers;
    TRKExceptionStatus savedStatus;

    if (lastRegister > sizeof(gTRKCPUState.Default) / sizeof(u32) - 1) {
        return kInvalidRegister;
    }

    savedStatus = gTRKExceptionStatus;
    gTRKExceptionStatus.exceptionDetected = FALSE;

    registers = gTRKCPUState.Default.GPR + firstRegister;
    count = lastRegister - firstRegister + 1;
    *length = count * sizeof(u32);

    if (read) {
        error = TRKAppendBuffer_ui32(buffer, registers, count);
    } else {
        error = TRKReadBuffer_ui32(buffer, registers, count);
    }

    if (gTRKExceptionStatus.exceptionDetected) {
        *length = 0;
        error = kCWDSException;
    }
    gTRKExceptionStatus = savedStatus;
    return error;
}

DSError TRKTargetReadInstruction(void* data, u32 start) {
    DSError error;
    size_t length = PPC_INSTRUCTION_SIZE;

    error = TRKTargetAccessMemory(data, start, &length, kUserMemory, TRUE);
    if (error == kNoError && length != PPC_INSTRUCTION_SIZE) {
        error = kInvalidMemory;
    }
    return error;
}

DSError TRKTargetAccessMemory(void* data, u32 start, size_t* length,
                              MemoryAccessOptions accessOptions, BOOL read) {
    DSError error;
    u32 monitorMSR;
    u32 targetMSR;
    void* address;
    TRKExceptionStatus savedStatus = gTRKExceptionStatus;

    gTRKExceptionStatus.exceptionDetected = FALSE;
    address = (void*)TRKTargetTranslate(start);
    error = TRKValidMemory32(address, *length, read ? kMemoryReadable : kMemoryWriteable);
    if (error != kNoError) {
        *length = 0;
    } else {
        monitorMSR = __TRK_get_MSR();
        targetMSR = monitorMSR | (gTRKCPUState.Extended1.msr & MSR_DR);

        if (read) {
            TRK_ppc_memcpy(data, address, *length, monitorMSR, targetMSR);
        } else {
            TRK_ppc_memcpy(address, data, *length, targetMSR, monitorMSR);
            TRK_flush_cache((u32)address, *length);
            if (start != (u32)address) {
                TRK_flush_cache(start, *length);
            }
        }
    }

    if (gTRKExceptionStatus.exceptionDetected) {
        *length = 0;
        error = kCWDSException;
    }
    gTRKExceptionStatus = savedStatus;
    return error;
}

DSError TRKValidMemory32(const void* addr, size_t length, ValidMemoryOptions access) {
    DSError err = kInvalidMemory;
    const u8* start = addr;
    const u8* end = start + (length - 1);
    size_t i;

    if (end < start) {
        return kInvalidMemory;
    }

    for (i = 0; i < sizeof(gTRKMemMap) / sizeof(gTRKMemMap[0]); i++) {
        if (start <= gTRKMemMap[i].end && end >= gTRKMemMap[i].start) {
            if ((access == kMemoryReadable && !gTRKMemMap[i].readable) ||
                (access == kMemoryWriteable && !gTRKMemMap[i].writeable)) {
                err = kInvalidMemory;
            } else {
                err = kNoError;
                if (start < gTRKMemMap[i].start) {
                    err = TRKValidMemory32(start, gTRKMemMap[i].start - start, access);
                }
                if (err == kNoError && end > gTRKMemMap[i].end) {
                    err = TRKValidMemory32(gTRKMemMap[i].end, end - gTRKMemMap[i].end, access);
                }
            }
            break;
        }
    }
    return err;
}
