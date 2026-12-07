/* Host stand-in for the IOP <iomanX.h> (mayhem/ fuzzing layer): the device/file types and the device-ops
 * table layout modules/isofs/isofs.c fills, with open/read/lseek/close mapped to POSIX (same names). */
#ifndef MAYHEM_IOMANX_H
#define MAYHEM_IOMANX_H
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <tamtypes.h>

#define IOP_DT_FS    0x10
#define IOP_DT_FSEXT 0x10000000

struct _iop_device;
typedef struct _iop_file
{
    int mode;
    int unit;
    struct _iop_device *device;
    void *privdata;
} iop_file_t;

typedef struct _iop_device_ops iop_device_ops_t;
typedef struct _iop_device
{
    const char *name;
    unsigned int type;
    unsigned int version;
    const char *desc;
    iop_device_ops_t *ops;
} iop_device_t;

struct _iop_device_ops
{
    int (*init)(iop_device_t *);
    int (*deinit)(iop_device_t *);
    void *format;
    int (*open)(iop_file_t *, const char *, int, int);
    int (*close)(iop_file_t *);
    int (*read)(iop_file_t *, void *, int);
    void *write;
    int (*lseek)(iop_file_t *, int, int);
    void *ioctl, *remove, *mkdir, *rmdir, *dopen, *dclose, *dread, *getstat, *chstat, *rename, *chdir, *sync;
    int (*mount)(iop_file_t *, const char *, const char *, int, void *, int);
    int (*umount)(iop_file_t *, const char *);
    void *lseek64, *devctl, *symlink, *readlink, *ioctl2;
};

int AddDrv(iop_device_t *device);
#endif
