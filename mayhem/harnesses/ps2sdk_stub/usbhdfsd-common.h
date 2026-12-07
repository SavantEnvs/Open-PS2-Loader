/* Host stand-in for PS2SDK <usbhdfsd-common.h>: the fragment type modules/iopcore/common/cdvd_config.h uses. */
#ifndef MAYHEM_USBHDFSD_COMMON_H
#define MAYHEM_USBHDFSD_COMMON_H
#include <tamtypes.h>
typedef struct
{
    u64 sector;
    u32 count;
} __attribute__((packed)) bd_fragment_t;
#endif
