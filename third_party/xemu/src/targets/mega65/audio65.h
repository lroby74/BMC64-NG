/* A work-in-progess MEGA65 (Commodore-65 clone origins) emulator
   Part of the Xemu project, please visit: https://github.com/lgblgblgb/xemu
   Copyright (C)2016-2025 LGB (Gábor Lénárt) <lgblgblgb@gmail.com>

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, write to the Free Software
Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA */

#ifndef XEMU_MEGA65_AUDIO65_H_INCLUDED
#define XEMU_MEGA65_AUDIO65_H_INCLUDED

#define NUMBER_OF_SIDS	4

/* BMC64-NG (28 dicembre 2026, voce 772): the clocks, the piece and the interrupt here below, and the functions of the new audio65.c */

// Clocks of the SIDs: 63 of them take two physical raster lines in PAL, 65 in NTSC (mega65-core, src/vhdl/frame_generator.vhdl)
#define SID_CLOCK_PAL	984375
#define SID_CLOCK_NTSC	1022726

// How many samples are rendered in one go
#define AUDIO_PIECE_SAMPLES	64

// The interrupt request of the audio DMA in cpu65.irqLevel
#define AUDIO65_IRQ_LEVEL	0x200

#define AUDIO_BUFFER_SAMPLES_MIN	1024
#define AUDIO_BUFFER_SAMPLES_MAX	32768
#define AUDIO_BUFFER_SAMPLES_DEFAULT	1024

#ifdef NEED_SID_H
#include "xemu/sid.h"
extern struct SidEmulation sid[NUMBER_OF_SIDS];
#endif

// You may want to disable audio emulation since it can disturb non-real-time emulation
#define AUDIO_EMULATION

#define AUDIO_OUTPUT_SPEAKERS	0x00
#define AUDIO_OUTPUT_HEADPHONES	0xC0

extern Uint8 mixer_register;

extern void audio65_init ( int sid_cycles_per_sec, int sound_mix_freq, int volume, unsigned int buffer_size );
extern void audio65_reset ( void );
extern void audio65_clear_regs ( void );
extern void audio65_start ( void );
extern void audio65_opl3_write ( Uint8 reg, Uint8 data );
extern void audio65_sid_write ( const int addr, const Uint8 data );
extern Uint8 audio65_sid_read ( const int addr );
extern void audio65_sid_inc_framecount ( void );
extern void audio_set_stereo_parameters ( int vol, int sep );

extern void  audio65_dma_write_reg ( const int reg, const Uint8 data );
extern Uint8 audio65_dma_read_reg  ( const int reg );
extern void  audio65_pcm_write_reg ( const int reg, const Uint8 data );

extern Uint8 audio65_read_mixer_register  ( void );
extern void  audio65_write_mixer_register ( const Uint8 data );
extern Uint8 audio65_read_loopback ( const int upper );
extern void  audio65_reset_mixer ( void );
extern void  audio65_after_hyppo ( void );
extern void  audio65_set_volume ( int vol );
extern int   audio65_get_volume ( void );
extern void  audio65_set_mono_downmix ( const bool status );
extern bool  audio65_get_mono_downmix ( void );
extern void  audio65_set_output ( const int val );
extern int   audio65_get_output ( void );
extern size_t audio65_get_description ( char *buffer, const size_t buffer_size );

// The time of the sound, see audio65.c: the main loop calls the first one at every raster line, the one who calls the audio callback uses the others
extern void   audio65_next_scanline ( void );
extern Uint32 audio65_get_time ( void );
extern int    audio65_get_due_samples ( void );
extern void   audio65_set_pace ( const double samples );

// Optional, they belong to the one who calls the audio callback: there is something to render, the clock of the SIDs has changed
extern void   audio65_sound_due ( void ) __attribute__((weak));
extern void   audio65_sid_clock_changed ( const int clock ) __attribute__((weak));

#endif
