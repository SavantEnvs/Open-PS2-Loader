/* Host stand-in for the IOP <irx.h>: no module header on the host. */
#ifndef MAYHEM_IRX_H
#define MAYHEM_IRX_H
#define IRX_ID(name, major, minor) static const char mayhem_irx_name[] __attribute__((unused)) = name
#endif
