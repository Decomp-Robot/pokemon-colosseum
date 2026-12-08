#include "error.h"
#include "pokemon/types.h"
#include <dolphin/os.h>
#include <dolphin/base/PPCArch.h>
#include <dolphin/db.h>
#include "__os.h"
#include <libc/stdio.h>
#include <libc/string.h>

#define ERROR_STACK_SIZE 8192
#define ERROR_REPORT_SIZE 4096

void ErrorHandler(OSError error, OSContext *context, ...);
void ResumeErrorHandler(__OSException exception, OSContext *context);
void *ErrorReportThread(void *arg);

extern u32 errorCode;
extern u32 errorDsisr;
extern u32 errorDar;
extern char errorReport[ERROR_REPORT_SIZE];
extern OSContext errorContext;

char *errorNames[__OS_ERROR_MAX + 1] = {
    /*  0 */ "OS_ERROR_SYSTEM_RESET",
    /*  1 */ "OS_ERROR_MACHINE_CHECK",
    /*  2 */ "OS_ERROR_DSI",
    /*  3 */ "OS_ERROR_ISI",
    /*  4 */ "OS_ERROR_EXTERNAL_INTERRUPT",
    /*  5 */ "OS_ERROR_ALIGNMENT",
    /*  6 */ "OS_ERROR_PROGRAM",
    /*  7 */ "OS_ERROR_FLOATING_POINT",
    /*  8 */ "OS_ERROR_DECREMENTER",
    /*  9 */ "OS_ERROR_SYSTEM_CALL",
    /* 10 */ "OS_ERROR_TRACE",
    /* 11 */ "OS_ERROR_PERFORMACE_MONITOR",
    /* 12 */ "OS_ERROR_BREAKPOINT",
    /* 13 */ "OS_ERROR_SYSTEM_INTERRUPT",
    /* 14 */ "OS_ERROR_THERMAL_INTERRUPT",
    /* 15 */ "OS_ERROR_PROTECTION",
    /* 16 */ "OS_ERROR_FPE", /* __OS_ERROR_FPU_EXCEPTION */
    /* 17 */ NULL,           /* __OS_ERROR_MAX */
};

void OSPanic(char *file, int line, char *msg, ...)
{
    va_list marker;
    u32 i;
    u32 *p;
    int len;

    va_start(marker, msg);
    len = vsprintf(errorReport, msg, marker);
    va_end(marker);
    len += sprintf(errorReport + len, " in \"%s\" on line %d.\n", file, line);
    len += sprintf(errorReport + len, "\nAddress:    Back Chain LR Save\n");

    for (i = 0, p = (u32 *)OSGetStackPointer(); p && (u32)p != 0xffffffff && i++ < 32;
         p = (u32 *)*p) {
        len += sprintf(errorReport + len, "0x%08x: 0x%08x 0x%08x\n", p, p[0], p[1]);
    }

    OSPanic(__FILE__, 406, errorReport);
}

void OSInitDebug(void)
{
    const u32 lowRangeSize = 2u * 1024 * 1024 * 1024;
    const u32 retailMemSize = 24 * 1024 * 1024;

    OSProtectRange(0, NULL, lowRangeSize, OS_PROTECT_CONTROL_RDWR);
    OSProtectRange(1, OSPhysicalToCached(retailMemSize), retailMemSize, OS_PROTECT_CONTROL_RDWR);

    OSSetErrorHandler(OS_ERROR_SYSTEM_RESET, ErrorHandler);
    OSSetErrorHandler(OS_ERROR_MACHINE_CHECK, ErrorHandler);
    OSSetErrorHandler(OS_ERROR_DSI, ErrorHandler);
    OSSetErrorHandler(OS_ERROR_ISI, ErrorHandler);
    OSSetErrorHandler(OS_ERROR_ALIGNMENT, ErrorHandler);
    OSSetErrorHandler(OS_ERROR_PERFORMACE_MONITOR, ErrorHandler);
    OSSetErrorHandler(OS_ERROR_SYSTEM_INTERRUPT, ErrorHandler);
    OSSetErrorHandler(OS_ERROR_THERMAL_INTERRUPT, ErrorHandler);
    OSSetErrorHandler(OS_ERROR_PROTECTION, ErrorHandler);

    __OSFpscrEnableBits = FPSCR_ZE;
    OSSetErrorHandler(__OS_ERROR_FPU_EXCEPTION, ErrorHandler);

    if (!DBIsDebuggerPresent()) {
        OSSetErrorHandler(OS_ERROR_PROGRAM, ErrorHandler);
        OSSetErrorHandler(OS_ERROR_TRACE, ErrorHandler);
        OSSetErrorHandler(OS_ERROR_BREAKPOINT, ErrorHandler);
    }
}

u8 errorStack[ERROR_STACK_SIZE];

void ErrorHandler(OSError error, OSContext *context, ...)
{
    va_list marker;
    OSThread thread;

    va_start(marker, context);
    errorDsisr = va_arg(marker, u32);
    errorDar = va_arg(marker, u32);

    memcpy(&errorContext, context, sizeof(OSContext));
    errorCode = error;

    __OSSetExceptionHandler(__OS_EXCEPTION_DECREMENTER, ResumeErrorHandler);
    OSEnableScheduler();

    OSCreateThread(&thread, ErrorReportThread, NULL, errorStack + ERROR_STACK_SIZE - 4,
                   ERROR_STACK_SIZE, 1, 0);
    OSResumeThread(&thread);
    OSJoinThread(&thread, NULL);
}

void ResumeErrorHandler(__OSException exception, OSContext *context)
{
    OSLoadContext(context);
}

char errorReport[ERROR_REPORT_SIZE];
OSContext errorContext;

void *ErrorReportThread(void *arg)
{
    u32 i;
    u32 *p;
    int len;

    len = sprintf(errorReport, "%s:\n", errorNames[errorCode]);
    len += sprintf(errorReport + len, "LR   = 0x%08x  CR   = 0x%08x\n", errorContext.lr,
                   errorContext.cr);
    len += sprintf(errorReport + len, "SRR0 = 0x%08x  SRR1 = 0x%08x\n", errorContext.srr0,
                   errorContext.srr1);
    len += sprintf(errorReport + len, "DSISR= 0x%08x  DAR  = 0x%08x\n", errorDsisr, errorDar);
    len += sprintf(errorReport + len, "\nAddress:    Back Chain LR Save\n");

    for (i = 0, p = (u32 *)errorContext.gpr[1]; p && (u32)p != 0xffffffff && i++ < 32;
         p = (u32 *)*p) {
        len += sprintf(errorReport + len, "0x%08x: 0x%08x 0x%08x\n", p, p[0], p[1]);
    }

    OSPanic(__FILE__, 213, errorReport);
    return NULL;
}
