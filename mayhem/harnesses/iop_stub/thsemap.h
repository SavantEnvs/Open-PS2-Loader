/* Host stand-in for the IOP <thsemap.h>: semaphore API (single-threaded host: no-ops in the harness). */
#ifndef MAYHEM_THSEMAP_H
#define MAYHEM_THSEMAP_H
typedef struct
{
    unsigned int attr;
    unsigned int option;
    int initial;
    int max;
} iop_sema_t;
int CreateSema(iop_sema_t *sema);
int DeleteSema(int semid);
int WaitSema(int semid);
int SignalSema(int semid);
#endif
