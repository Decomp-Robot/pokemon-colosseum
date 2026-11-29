#ifndef METROTRK_MSLSUPP_H
#define METROTRK_MSLSUPP_H

#include "../msl_c/ansi_files.h"

#ifdef __cplusplus
extern "C" {
#endif

int __TRK_write_console(__file_handle handle, unsigned char* buffer, size_t* count,
                        __idle_proc idleProc);

#ifdef __cplusplus
}
#endif

#endif
