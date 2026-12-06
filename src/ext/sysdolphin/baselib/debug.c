#include <dolphin/os.h>

#include <sysdolphin/baselib/debug.h>

static OSContext panic_context;
static void (*panic_cb)(OSContext*, ...);

static asm void CaptureContext(void)
{
    nofralloc
    mtsprg 0, r3
    lis r3, panic_context@ha
    addi r3, r3, panic_context@l
    stmw r0, OS_CONTEXT_R0(r3)
    mfsprg r4, 0
    stw r4, OS_CONTEXT_R3(r3)
    mfspr r4, GQR0
    stw r4, OS_CONTEXT_GQR0(r3)
    mfspr r4, GQR1
    stw r4, OS_CONTEXT_GQR1(r3)
    mfspr r4, GQR2
    stw r4, OS_CONTEXT_GQR2(r3)
    mfspr r4, GQR3
    stw r4, OS_CONTEXT_GQR3(r3)
    mfspr r4, GQR4
    stw r4, OS_CONTEXT_GQR4(r3)
    mfspr r4, GQR5
    stw r4, OS_CONTEXT_GQR5(r3)
    mfspr r4, GQR6
    stw r4, OS_CONTEXT_GQR6(r3)
    mfspr r4, GQR7
    stw r4, OS_CONTEXT_GQR7(r3)
    mfcr r4
    stw r4, OS_CONTEXT_CR(r3)
    mflr r4
    stw r4, OS_CONTEXT_LR(r3)
    mfctr r4
    stw r4, OS_CONTEXT_CTR(r3)
    mfxer r4
    stw r4, OS_CONTEXT_XER(r3)
    mfsrr0 r4
    stw r4, OS_CONTEXT_SRR0(r3)
    mfsrr1 r4
    stw r4, OS_CONTEXT_SRR1(r3)
    lhz r4, OS_CONTEXT_STATE(r3)
    ori r4, r4, OS_CONTEXT_STATE_FPSAVED
    sth r4, OS_CONTEXT_STATE(r3)
    b OSFillFPUContext
}

void HSD_Panic(const char* file, int line, const char* msg)
{
    if (panic_cb != NULL) {
        CaptureContext();
        OSReport("%s in %s on line %d.\n", msg, file, line);
        panic_cb(&panic_context);
    }
    OSPanic((char*) file, line, (char*) msg);
}

void HSD_AssertFail(const char* file, int line, const char* cond)
{
    OSReport("assertion \"%s\" failed", cond);
    HSD_Panic(file, line, "");
}
