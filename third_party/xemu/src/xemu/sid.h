/* The four SIDs of the MEGA65 as audio65.c sees them, in BMC64-NG (31 December 2026).

   This file takes the place of the one of Xemu. The SID engine of Xemu (xemu/sid.c and xemu/sid.h, from WebSid and TinySid) is not used here: the SIDs are played by
   the reSID of VICE. The calls of audio65.c go to glue/m65_resid.c, and from there to m65_resid.cpp.

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details. */

#ifndef XEMU_SID_H_INCLUDED
#define XEMU_SID_H_INCLUDED

#include <SDL_atomic.h>

struct SidEmulation {
	SDL_SpinLock spinlock;		// audio65.c holds it around every call; which SID it is, its place in the array tells
};

extern void sid_write_reg ( struct SidEmulation *sidemu, int reg, unsigned char val );
extern void sid_init      ( struct SidEmulation *sidemu, unsigned long cyclesPerSec, unsigned long mixfrq );
extern void sid_render    ( struct SidEmulation *sidemu, short *buffer, unsigned long len, int step );

#endif
