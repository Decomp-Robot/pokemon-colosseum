#include <libc/ansi_files.h>
#include <libc/stdlib.h>

#include "../../Runtime.PPCEABI.H/global_destructor_chain.h"
#include "../dolsdk2001/os/__os.h"
#include "critical_regions.h"

#define MAX_ATEXIT_FUNCS 64

void (*__console_exit)(void);
void (*__stdio_exit)(void);
void (*__atexit_funcs[MAX_ATEXIT_FUNCS])(void);
long __atexit_curr_func;
int __aborting;

static inline void __exit(void)
{
    __begin_critical_region(atexit_funcs_access);
    while (__atexit_curr_func > 0)
        (*__atexit_funcs[--__atexit_curr_func])();
    __end_critical_region(atexit_funcs_access);

    __kill_critical_regions();
    if (__console_exit != NULL) {
        (*__console_exit)();
        __console_exit = NULL;
    }

    _ExitProcess();
}

void exit(int status)
{
    void (**dtor)(void);

    if (!__aborting) {
        __begin_critical_region(atexit_funcs_access);
        __end_critical_region(atexit_funcs_access);

        __destroy_global_chain();
        for (dtor = _dtors; *dtor != NULL; ++dtor)
            (*dtor)();

        if (__stdio_exit != NULL) {
            (*__stdio_exit)();
            __stdio_exit = NULL;
        }
    }

    __exit();
}
