/* Host stand-in for PS2SDK <tamtypes.h>: integer typedefs + ALIGNED (mayhem/ fuzzing layer, not upstream). */
#ifndef MAYHEM_PS2SDK_TAMTYPES_H
#define MAYHEM_PS2SDK_TAMTYPES_H
#include <stdint.h>
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t s8;
typedef int16_t s16;
typedef int32_t s32;
typedef int64_t s64;
#define ALIGNED(x) __attribute__((aligned(x)))
#endif
