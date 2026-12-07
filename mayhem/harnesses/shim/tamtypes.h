/* Host stand-in for the PS2SDK <tamtypes.h> (integer typedefs only), so modules/isofs/zso.c and lz4.c
 * compile on the host. Part of the mayhem/ fuzzing layer, not upstream. */
#ifndef MAYHEM_TAMTYPES_SHIM_H
#define MAYHEM_TAMTYPES_SHIM_H
#include <stdint.h>
#include <string.h>
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t s8;
typedef int16_t s16;
typedef int32_t s32;
typedef int64_t s64;
#endif
