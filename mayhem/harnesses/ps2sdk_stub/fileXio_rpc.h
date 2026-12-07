/* Host stand-in for PS2SDK <fileXio_rpc.h>: the iox_stat_t type src/config.c names. */
#ifndef MAYHEM_FILEXIO_RPC_H
#define MAYHEM_FILEXIO_RPC_H
typedef struct
{
    unsigned int mode, attr, size;
    unsigned char ctime[8], atime[8], mtime[8];
    unsigned int hisize;
    unsigned int private_0, private_1, private_2, private_3, private_4, private_5;
} iox_stat_t;
int fileXioGetStat(const char *name, iox_stat_t *stat);
int fileXioMount(const char *mountpoint, const char *blockdev, int flag);
int fileXioUmount(const char *mountpoint);
#endif
