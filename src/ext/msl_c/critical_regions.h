#ifndef _MSL_CRITICAL_REGIONS_H_
#define _MSL_CRITICAL_REGIONS_H_

enum critical_regions {
    atexit_funcs_access,
    malloc_pool_access,
    stdin_access,
    stdout_access,
    stderr_access,
    files_access,
    console_status_access,
    signal_funcs_access,
    thread_access,
    num_critical_regions
};

#ifdef __cplusplus
extern "C" {
#endif

void __begin_critical_region(int region);
void __end_critical_region(int region);
void __kill_critical_regions(void);

#ifdef __cplusplus
}
#endif

#endif
