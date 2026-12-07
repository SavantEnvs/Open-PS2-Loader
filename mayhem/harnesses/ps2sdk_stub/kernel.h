/* Host stand-in for PS2SDK <kernel.h>: only the _io_driver type src/util.c names. */
#ifndef MAYHEM_PS2SDK_KERNEL_H
#define MAYHEM_PS2SDK_KERNEL_H
typedef struct
{
    int (*open)(const char *, int, ...);
    int (*close)(int);
    int (*read)(int, void *, int);
    int mode;
} _io_driver;
typedef struct
{
    int count, max_count, init_count, wait_threads;
    unsigned int attr, option;
} ee_sema_t;
int CreateSema(ee_sema_t *sema);
/* the PS2SDK libc headers OPL relies on declare mkdir() via <sys/stat.h> */
#include <sys/stat.h>
#endif
