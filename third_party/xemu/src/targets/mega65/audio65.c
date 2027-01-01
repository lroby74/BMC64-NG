/* A work-in-progess MEGA65 (Commodore 65 clone origins) emulator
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

/* BMC64-NG (28 dicembre 2026, voce 772): THE SOUND OF THE MEGA65 ON TIME, AND LIKE THE REAL ONE. This file has been rewritten for a good part.

   ON TIME. Xemu rendered the sound in blocks of 1024 samples, and whatever the CPU had written meanwhile got into the chips all together at the start of the next
   block: the notes moved by up to 23 ms, an arpeggio of one step per frame lost steps, the samples played by writing to $D418 or to $D6F8-$D6FB were gone. Now the
   emulation and the sound are two halves with a queue between them. The CPU half puts every write to a sound register into the queue with its own time (resolution:
   one physical raster line, 32 microseconds). The sound half renders the samples following the emulated time, and does every write at its own sample. The two halves can
   run on two cores: the queue has one writer and one reader, and only the sound half touches the chips (but for a reset, under the locks).

   LIKE THE REAL ONE. Sources: mega65-core (src/vhdl/gs4510.vhdl, audio_complex.vhdl, audio_mixer.vhdl, multisid.vhdl, sid_6581.vhdl, sid_voice.vhdl, sdcardio.vhdl,
   iomapper.vhdl, frame_generator.vhdl) and the MEGA65 chipset reference, edition of 20 October 2026:
   - audio DMA: the volume on the opposite side ($D71C-$D71F), the 32 steps sine wave, the channel swap ($D712), the enable bit which goes off at the end of a sample, the
     current address which changes when its last byte is written, the interrupts ($D713-$D717); without $D711.7 the $D6F8-$D6FB registers are heard instead;
   - mixer: the even register of a coefficient is its low byte; the SIDs at $D400 and $D420 are the right ones, those at $D440 and $D460 the left ones;
   - SIDs: volume to the left and to the right of each one ($D41D, $D41E, with $D63C.4), oscillator and envelope of the third voice ($D41B, $D41C), the last value on the bus,
     the paddles of the other port on the left SIDs; 63 clocks for two raster lines in PAL and 65 in NTSC, not 1 MHz. */

#define SID_USES_LOCK
#define OPL_USES_LOCK
#define NEED_SID_H

#include "xemu/emutools.h"
#include "xemu/opl3.h"
#include "audio65.h"
// For D7XX (audio DMA):
#include "io_mapper.h"
// For accessing memory (audio DMA):
#include "memory_mapper.h"
#include "configdb.h"
#include "xemu/cpu65.h"
#include "input_devices.h"
#include "vic4.h"


struct SidEmulation sid[NUMBER_OF_SIDS];

static opl3_chip opl3;

static SDL_AudioDeviceID audio = 0;		// SDL audio device
static int system_sound_mix_freq = 44100;	// playback sample rate (in Hz) of the emulator itself
static int system_sid_cycles_per_sec = SID_CLOCK_PAL;

Uint8 mixer_register = 0x00;
static int output_selection;			// $00 = HDMI/speakers, $C0 = headphones
static int xemu_volume_int;
static float xemu_volume_float;
static bool mono_downmix;

#if NUMBER_OF_SIDS != 4
#	error "Currently NUMBER_OF_SIDS macro must be set to 4!"
#endif

// --- choose one only, normally you want the last (no debug), especially in RELEASEs. Debugging is spammy and expensive in CPU time! ---
//#define DEBUG_AUDIO_LOCKS(...) DEBUGPRINT(__VA_ARGS__)
//#define DEBUG_AUDIO_LOCKS(...) DEBUG(__VA_ARGS__)
#define DEBUG_AUDIO_LOCKS(...)


#ifdef OPL_USES_LOCK
static SDL_SpinLock opl3_lock;
static XEMU_INLINE void LOCK_OPL ( const char *m )
{
	DEBUG_AUDIO_LOCKS("%s: Waiting for OPL3 lock (%d)" NL, m, opl3_lock);
	SDL_AtomicLock(&opl3_lock);
	DEBUG_AUDIO_LOCKS("%s: Got OPL3 lock (%d)" NL, m, opl3_lock);
}
static XEMU_INLINE void UNLOCK_OPL ( const char *m )
{
	SDL_AtomicUnlock(&opl3_lock);
	DEBUG_AUDIO_LOCKS("%s: Released OPL3 lock (%d)" NL, m, opl3_lock);
}
#else
#	define LOCK_OPL(m)
#	define UNLOCK_OPL(m)
#	warning "Disabled LOCK for OPL3, you may experience Xemu crashes and/or sound anomalies!"
#endif


#ifdef SID_USES_LOCK
static XEMU_INLINE void LOCK_SID ( const char *m, const int i )
{
	DEBUG_AUDIO_LOCKS("%s: Waiting for SID#%d lock (%d)" NL, m, i, sid[i].spinlock);
	SDL_AtomicLock(&sid[i].spinlock);
	DEBUG_AUDIO_LOCKS("%s: Got SID#%d lock (%d)" NL, m, i, sid[i].spinlock);
}
static XEMU_INLINE void UNLOCK_SID ( const char *m, const int i )
{
	SDL_AtomicUnlock(&sid[i].spinlock);
	DEBUG_AUDIO_LOCKS("%s: Released SID#%d lock (%d)" NL, m, i, sid[i].spinlock);
}
#else
#	define LOCK_SID(m,i)
#	define UNLOCK_SID(m,i)
#	warning "Disabled LOCK for SID, you may experience Xemu crashes and/or sound anomalies!"
#endif


/* ----------------------------------------------------- BETWEEN THE TWO HALVES: THE TIME AND THE QUEUE ----------------------------------------------------- */


#define DMA_AUDIO_CLOCK	40500000.0	// Hz: the counters of the audio DMA always run at the full speed clock

enum audio_event_types {
	EVENT_SID,		// unit: which SID, reg: 0-31
	EVENT_OPL,
	EVENT_DMA,		// reg: $11-$5F, the registers at $D7xx
	EVENT_PCM,		// reg: 0-3, the registers at $D6F8-$D6FB
	EVENT_MIXER,		// reg: the coefficient register
	EVENT_SID_PAN_RESET,
	EVENT_FRAME,		// a frame has passed: nothing to do, but after a full queue it is the one which brings the EVENT_RESYNC
	EVENT_RESYNC		// some writes got lost since the queue was full: take everything from the copies of the CPU half
};

struct audio_event_st {
	Uint32 time;
	Uint8  type, unit, reg, data;
};

#define AUDIO_EVENTS	0x4000U		// must be a power of 2

static struct audio_event_st events[AUDIO_EVENTS];
static unsigned int events_head = 0;	// written by the CPU half only
static unsigned int events_tail = 0;	// written by the sound half only
static bool events_lost = false;	// CPU half only

// The emulated time in 1/256 of an output sample, it wraps around: only the differences count. Written by the CPU half only.
static Uint32 time_now = 0;

// Emulated samples for one output sample (16.16 fixed point): 1.0, but for the little that keeps the emulation and the sound card together
static Uint32 pace = 0x10000U;
static int mixer_changed = 1;		// the user has changed volume, output or the mono mode


static void push_event ( const Uint8 type, const Uint8 unit, const Uint8 reg, const Uint8 data )
{
	const unsigned int head = events_head;
	const unsigned int used = head - __atomic_load_n(&events_tail, __ATOMIC_ACQUIRE);
	struct audio_event_st *const event = &events[head & (AUDIO_EVENTS - 1U)];
	event->time = time_now;
	if (XEMU_UNLIKELY(events_lost)) {
		// nobody renders the sound (or it is late): wait for some room, then only one event tells to take the registers from our copies
		if (used > AUDIO_EVENTS / 2)
			return;
		events_lost = false;
		event->type = EVENT_RESYNC;
	} else if (XEMU_UNLIKELY(used >= AUDIO_EVENTS - 1U)) {
		events_lost = true;
		return;
	} else {
		event->type = type;
		event->unit = unit;
		event->reg  = reg;
		event->data = data;
	}
	__atomic_store_n(&events_head, head + 1U, __ATOMIC_RELEASE);
}


/* ----------------------------------------------------- AUDIO DMA CHANNELS: WHAT THE TWO HALVES HAVE IN COMMON ----------------------------------------------------- */


struct dma_audio_st {
	Uint8  control;			// $D7x0 as it was written
	Uint8  volume, pan_volume;	// $D7x9, $D71C-$D71F
	Uint8  addr_set[2], counter_set[2];
	Uint16 top;			// $D7x7-$D7x8
	Uint32 base, rate, addr;	// 24 bits
	Uint32 counter;			// 24 bits, CPU half only
	bool   enabled, stopped;
};

#define DMA_AUDIO_LOOP		0x40U
#define DMA_AUDIO_UNSIGNED	0x20U
#define DMA_AUDIO_SINE		0x10U
#define DMA_AUDIO_BYTES(ch)	((((ch)->control & 3) == 3 && !((ch)->control & DMA_AUDIO_SINE)) ? 2 : 1)


// To be called when the lower 16 bits of the current address meet the top address: back to the base or the end of the sample
static void dma_audio_top ( struct dma_audio_st *const ch )
{
	if (ch->control & DMA_AUDIO_LOOP) {
		ch->addr = ch->base;
	} else {
		ch->stopped = true;
		ch->enabled = false;
	}
}


static void dma_audio_write ( struct dma_audio_st *const ch, const int reg, const Uint8 data )
{
	switch (reg) {
		case 0x0:
			ch->control = data;
			ch->stopped = (data & 0x08);
			ch->enabled = (data & 0x80) && !ch->stopped;
			break;
		case 0x1: ch->base = (ch->base & 0xFFFF00U) +  data;		break;
		case 0x2: ch->base = (ch->base & 0xFF00FFU) + (data <<  8);	break;
		case 0x3: ch->base = (ch->base & 0x00FFFFU) + (data << 16);	break;
		case 0x4: ch->rate = (ch->rate & 0xFFFF00U) +  data;		break;
		case 0x5: ch->rate = (ch->rate & 0xFF00FFU) + (data <<  8);	break;
		case 0x6: ch->rate = (ch->rate & 0x00FFFFU) + (data << 16);	break;
		case 0x7: ch->top  = (ch->top  & 0xFF00U)   +  data;		break;
		case 0x8: ch->top  = (ch->top  & 0x00FFU)   + (data <<  8);	break;
		case 0x9: ch->volume = data;	break;
		// the current address and the timing counter: the last byte puts in all the three
		case 0xA: case 0xB: ch->addr_set[reg - 0xA] = data;		break;
		case 0xC: ch->addr = ch->addr_set[0] + (ch->addr_set[1] << 8) + (data << 16);	break;
		case 0xD: case 0xE: ch->counter_set[reg - 0xD] = data;		break;
		case 0xF: ch->counter = ch->counter_set[0] + (ch->counter_set[1] << 8) + (data << 16);	break;
	}
	// the two addresses are compared at every clock, not only when the current one moves
	if (ch->enabled && (ch->addr & 0xFFFFU) == ch->top)
		dma_audio_top(ch);
}


// Moves the current address by "bytes" without reading. Returns with true if the top address was met.
static bool dma_audio_skip ( struct dma_audio_st *const ch, unsigned int bytes )
{
	bool met = false;
	if ((ch->addr & 0xFFFFU) == ch->top)
		return true;		// base and top are the same: the address does not move anymore
	while (bytes && ch->enabled) {
		const unsigned int left = ((ch->top - ch->addr - 1U) & 0xFFFFU) + 1U;	// how many bytes to the top address
		if (bytes < left) {
			ch->addr = (ch->addr + bytes) & 0xFFFFFFU;
			break;
		}
		bytes -= left;
		ch->addr = (ch->addr + left) & 0xFFFFFFU;
		dma_audio_top(ch);
		met = true;
	}
	return met;
}


/* ----------------------------------------------------- THE CPU HALF ----------------------------------------------------- */


static Uint64 time_fp = 0, time_step = 0;	// the emulated time with 32 more bits, and how much of it a raster line takes
static int time_standard = -1;			// the video standard of time_step

static Uint8 sid_copy[NUMBER_OF_SIDS][0x20], sid_bus[NUMBER_OF_SIDS];
static Uint8 opl_copy[0x100];
static Uint8 mixer_bytes[0x100];

static struct dma_audio_st cpu_dma[4];
static unsigned int dma_clocks_per_line = 1296;

// The third voice of the SIDs, for $D41B and $D41C only: its phase accumulator, its noise generator and its envelope as in sid_voice.vhdl
enum voice3_phases { ENV_IDLE, ENV_ATTACK, ENV_DECAY, ENV_SUSTAIN, ENV_RELEASE };
static struct voice3_st {
	Uint32 time;		// when it was updated
	Uint64 rest;		// part of a clock which was not used yet
	Uint32 phase;		// 24 bits
	Uint32 noise;		// 23 bits
	Uint32 divider;		// clocks before the one of the next step of the envelope: a change of the gate does not touch it
	Uint8  envelope;
	enum voice3_phases state;
} voice3[NUMBER_OF_SIDS];


static Uint32 voice3_envelope_period ( const Uint8 *const regs, const struct voice3_st *const v )
{
	static const Uint16 attack[16] = { 8, 31, 63, 94, 150, 220, 268, 315, 394, 984, 1968, 3150, 3937, 11811, 19685, 31496 };
	static const Uint16 decay_release[16] = { 3, 15, 29, 44, 70, 103, 125, 147, 184, 459, 919, 1471, 1838, 5515, 9191, 14706 };
	if (v->state == ENV_ATTACK)
		return attack[regs[0x13] >> 4];
	const Uint32 period = decay_release[v->state == ENV_RELEASE ? regs[0x14] & 15 : regs[0x13] & 15];
	return period * (v->envelope < 52 ? 16 : v->envelope < 102 ? 8 : v->envelope < 153 ? 4 : v->envelope < 204 ? 2 : 1);
}


static void voice3_update ( const int unit )
{
	struct voice3_st *const v = &voice3[unit];
	const Uint8 *const regs = sid_copy[unit];
	const Uint64 divisor = (Uint64)system_sound_mix_freq * 256U;
	const Uint64 passed = (Uint64)(Uint32)(time_now - v->time) * (Uint64)system_sid_cycles_per_sec + v->rest;
	Uint64 clocks = passed / divisor;
	v->rest = passed % divisor;
	v->time = time_now;
	if (!clocks)
		return;
	// the oscillator
	if (regs[0x12] & 0x08) {
		v->phase = 0;			// test bit
		v->noise = 0x7FFFFFU;
	} else {
		const Uint64 phase = (Uint64)v->phase + clocks * (Uint64)(regs[0x0E] + (regs[0x0F] << 8));
		Uint64 shifts = ((phase + 0x80000U) >> 20) - ((v->phase + 0x80000U) >> 20);	// how many times bit 19 went high
		if (shifts > 0x400U)
			shifts = 0x400U + (shifts & 0x1FU);
		while (shifts--)
			v->noise = ((v->noise << 1) | (((v->noise >> 22) ^ (v->noise >> 17)) & 1U)) & 0x7FFFFFU;
		v->phase = phase & 0xFFFFFFU;
	}
	// the envelope
	for (;;) {
		if (v->state == ENV_DECAY && (v->envelope >> 4) == (regs[0x14] >> 4))
			v->state = ENV_SUSTAIN;
		else if (v->state == ENV_SUSTAIN && (v->envelope >> 4) != (regs[0x14] >> 4))
			v->state = ENV_DECAY;
		if (clocks <= v->divider) {
			v->divider -= clocks;
			break;
		}
		if (v->state == ENV_IDLE || v->state == ENV_SUSTAIN || (v->state == ENV_DECAY && !v->envelope)) {
			v->divider = 0;
			break;
		}
		clocks -= v->divider + 1U;
		v->divider = voice3_envelope_period(regs, v);
		if (v->state == ENV_ATTACK) {
			if (++v->envelope == 0xFF)
				v->state = ENV_DECAY;
		} else if (v->envelope) {
			v->envelope--;
		} else {
			v->state = ENV_IDLE;	// end of the release
		}
	}
}


static void voice3_write ( const int unit, const int reg, const Uint8 data )
{
	voice3_update(unit);	// with the old values, up to now
	if (reg == 0x12) {
		struct voice3_st *const v = &voice3[unit];
		const Uint8 change = data ^ sid_copy[unit][0x12];
		if (change & 1)
			v->state = (data & 1) ? ENV_ATTACK : ENV_RELEASE;
		if (data & 0x08) {
			v->phase = 0;
			v->noise = 0x7FFFFFU;
		}
	}
}


static Uint8 voice3_oscillator ( const int unit )
{
	const struct voice3_st *const v = &voice3[unit];
	const Uint8 *const regs = sid_copy[unit];
	const Uint8 control = regs[0x12];
	const Uint32 upper = v->phase >> 12;		// 12 bits
	Uint32 out = 0xFFFU;
	if (!(control & 0xF0))
		return 0;
	if (control & 0x10)
		out &= (((upper & 0x800U) && !(control & 0x20)) ? ~(upper << 1) : (upper << 1)) & 0xFFEU;
	if (control & 0x20)
		out &= upper;
	if ((control & 0x40) && !(control & 0x08) && upper < (Uint32)(regs[0x10] + ((regs[0x11] & 15) << 8)))
		out = 0;
	if (control & 0x80) {
		const Uint32 n = v->noise;
		out &= (((n >> 20) & 1) << 11) | (((n >> 18) & 1) << 10) | (((n >> 14) & 1) << 9) | (((n >> 11) & 1) << 8) |
			(((n >> 9) & 1) << 7) | (((n >> 5) & 1) << 6) | (((n >> 2) & 1) << 5) | ((n & 1) << 4);
	}
	return out >> 4;
}


void audio65_sid_write ( const int addr, const Uint8 data )
{
	// SIDs are separated by $20 bytes from each others, 4 SIDs (0-3), instance number
	// figured out from address
	const int unit = (addr >> 5) & 3;
	const int reg  = addr & 0x1F;
	if (reg >= 0x0E && reg <= 0x14)
		voice3_write(unit, reg, data);
	else if ((reg == 0x1D || reg == 0x1E) && !(D6XX_registers[0x3C] & 0x10))
		return;			// the two volumes of the SID can be written only with that bit
	sid_copy[unit][reg] = data;
	push_event(EVENT_SID, unit, reg, data);
}


Uint8 audio65_sid_read ( const int addr )
{
	const int unit = (addr >> 5) & 3;
	switch (addr & 0x1F) {
		case 0x19:
			sid_bus[unit] = get_paddle_potx(unit < 2 ? 0 : -1);	// 0 = let's CIA decide, -1 = the other port
			break;
		case 0x1A:
			sid_bus[unit] = get_paddle_poty(unit < 2 ? 0 : -1);
			break;
		case 0x1B:
			voice3_update(unit);
			sid_bus[unit] = voice3_oscillator(unit);
			break;
		case 0x1C:
			voice3_update(unit);
			sid_bus[unit] = voice3[unit].envelope;
			break;
		case 0x1D:
		case 0x1E:
			if (D6XX_registers[0x3C] & 0x10)
				sid_bus[unit] = sid_copy[unit][addr & 0x1F];
			break;
	}
	return sid_bus[unit];	// any other register: what was on the data bus of the SID
}


void audio65_opl3_write ( Uint8 reg, Uint8 data )
{
	if (XEMU_UNLIKELY(configdb.noopl3))
		return;
	opl_copy[reg] = data;
	push_event(EVENT_OPL, 0, reg, data);
}


void audio65_sid_inc_framecount ( void )
{
	push_event(EVENT_FRAME, 0, 0, 0);
}


// $D711-$D75F. The value itself is already in D7XX.
void audio65_dma_write_reg ( const int reg, const Uint8 data )
{
	if (reg >= 0x20 && reg <= 0x5F)
		dma_audio_write(&cpu_dma[(reg >> 4) - 2], reg & 15, data);
	else if (reg < 0x11 || reg > 0x5F)
		return;
	push_event(EVENT_DMA, 0, reg, data);
}


Uint8 audio65_dma_read_reg ( const int reg )
{
	if (reg == 0x11)
		return D7XX[0x11] & 0xB8;
	if (reg == 0x12)
		return D7XX[0x12] & 0x02;
	if (reg < 0x20 || reg > 0x5F)
		return D7XX[reg];
	const struct dma_audio_st *const ch = &cpu_dma[(reg >> 4) - 2];
	switch (reg & 15) {
		case 0x0: return (ch->control & 0x73) | (ch->enabled ? 0x80 : 0) | (ch->stopped ? 0x08 : 0);
		case 0xA: return  ch->addr           & 0xFF;
		case 0xB: return (ch->addr    >>  8) & 0xFF;
		case 0xC: return  ch->addr    >> 16;
		case 0xD: return  ch->counter        & 0xFF;
		case 0xE: return (ch->counter >>  8) & 0xFF;
		case 0xF: return  ch->counter >> 16;
		default:  return D7XX[reg];
	}
}


// $D6F8-$D6FB
void audio65_pcm_write_reg ( const int reg, const Uint8 data )
{
	push_event(EVENT_PCM, 0, reg, data);
}


// A raster line of one audio DMA channel: the current address for the registers, and the interrupt when it goes over its threshold
static void dma_audio_line ( const int unit )
{
	struct dma_audio_st *const ch = &cpu_dma[unit];
	const Uint64 counter = ch->counter + (Uint64)ch->rate * dma_clocks_per_line;
	ch->counter = counter & 0xFFFFFFU;
	const bool met = dma_audio_skip(ch, (unsigned int)(counter >> 24) * DMA_AUDIO_BYTES(ch));
	if (XEMU_UNLIKELY(D7XX[0x13] & (0x08 >> unit))) {
		const unsigned int threshold = (((ch->top >> 8) - D7XX[0x14 + unit]) & 0xFFU) << 8;
		if (met || (ch->addr & 0xFFFFU) >= threshold) {
			D7XX[0x13] = (D7XX[0x13] & ~(0x08 >> unit)) | (0x80 >> unit);
			// the request does not wait: with the interrupts disabled it is gone, and only the flag stays
			if (!cpu65.pf_i && !cpu65.cpu_inhibit_interrupts)
				cpu65.irqLevel |= AUDIO65_IRQ_LEVEL;
		}
	}
}


static void set_time_base ( void )
{
	const bool ntsc = (videostd_id == 1);
	const double line_freq = ntsc ? NTSC_LINE_FREQ : PAL_LINE_FREQ;
	for (int i = 0; i < NUMBER_OF_SIDS; i++)
		voice3_update(i);
	time_standard = videostd_id;
	time_step = (Uint64)((double)system_sound_mix_freq * 256.0 * 4294967296.0 / line_freq);
	dma_clocks_per_line = (unsigned int)(DMA_AUDIO_CLOCK / line_freq + 0.5);
	const int clock = ntsc ? SID_CLOCK_NTSC : SID_CLOCK_PAL;
	if (clock != system_sid_cycles_per_sec) {
		system_sid_cycles_per_sec = clock;
		if (audio65_sid_clock_changed)		/* BMC64-NG (31 dicembre 2026, voce 871): the SIDs are those of reSID, which takes the new clock from here */
			audio65_sid_clock_changed(clock);
	}
}


// Must be called by the main loop at every physical raster line
void audio65_next_scanline ( void )
{
	static Uint32 last_call = 0;
	if (XEMU_UNLIKELY(time_standard != videostd_id))
		set_time_base();
	time_fp += time_step;
	const Uint32 now = time_fp >> 32;
	__atomic_store_n(&time_now, now, __ATOMIC_RELEASE);
	for (int i = 0; i < 4; i++)
		if (cpu_dma[i].enabled)
			dma_audio_line(i);
	if (now - last_call >= AUDIO_PIECE_SAMPLES * 256U) {
		last_call = now;
		if (audio65_sound_due)
			audio65_sound_due();		// the sound half has something to do
	}
}


Uint32 audio65_get_time ( void )
{
	return time_now;
}


/* ----------------------------------------------------- THE SOUND HALF ----------------------------------------------------- */


#define STREAM_PCM_LEFT		0
#define STREAM_PCM_RIGHT	1
#define STREAM_SID		2
#define STREAM_OPL		6
#define MIXED_STREAMS		8

static Sint16 streams[MIXED_STREAMS][AUDIO_PIECE_SAMPLES];
static float gain_left[MIXED_STREAMS], gain_right[MIXED_STREAMS];

static Uint64 play_fp = 0;		// emulated time of the next sample to render (32.32, the integer part is as time_now)
static struct dma_audio_st snd_dma[4];
static Sint16 snd_dma_sample[4];
static Uint64 snd_dma_counter[4];	// 24.16 fixed point
static Uint8  snd_dma_enable = 0, snd_dma_swap = 0;
static Uint8  snd_pcm[4];
static Uint8  snd_sid_pan[NUMBER_OF_SIDS][2] = { { 0x00, 0xFF }, { 0x00, 0xFF }, { 0xFF, 0x00 }, { 0xFF, 0x00 } };
static Uint8  snd_mixer_bytes[0x100];
static Sint16 loopback[24];		// what $D6FC-$D6FD can read: the 16 inputs and the 8 outputs of the mixer


#define COEFFICIENT(bytes, n)	((bytes)[n] + ((bytes)[(n) + 1] << 8))


static float mixer_gain ( const int reg )
{
	const int value = COEFFICIENT(snd_mixer_bytes, (reg + output_selection) & 0xFE);
	return value ? (float)(value + 1) / 65536.0f : 0.0f;
}


static void recalculate_gains ( void )
{
	const float master_left  = mixer_gain(0x1E) * xemu_volume_float;
	const float master_right = mixer_gain(0x3E) * xemu_volume_float;
	gain_left [STREAM_PCM_LEFT]  = mixer_gain(0x10) * master_left;
	gain_right[STREAM_PCM_LEFT]  = mixer_gain(0x30) * master_right;
	gain_left [STREAM_PCM_RIGHT] = mixer_gain(0x12) * master_left;
	gain_right[STREAM_PCM_RIGHT] = mixer_gain(0x32) * master_right;
	// the first input of the mixer has the "left" SIDs and the second one the "right" SIDs; each SID goes to both of them with its own two volumes
	for (int i = 0; i < NUMBER_OF_SIDS; i++) {
		const float to_left  = snd_sid_pan[i][0] ? (float)(snd_sid_pan[i][0] + 1) / 256.0f : 0.0f;
		const float to_right = snd_sid_pan[i][1] ? (float)(snd_sid_pan[i][1] + 1) / 256.0f : 0.0f;
		gain_left [STREAM_SID + i] = (to_left * mixer_gain(0x00) + to_right * mixer_gain(0x02)) * master_left;
		gain_right[STREAM_SID + i] = (to_left * mixer_gain(0x20) + to_right * mixer_gain(0x22)) * master_right;
	}
	// OPL FM volume. NOTE: Xemu uses NukedOPL which emulates OPL3 [stereo], but MEGA65's OPL2(-ish?) implementation has only mono as OPL source
	gain_left [STREAM_OPL] = gain_left [STREAM_OPL + 1] = mixer_gain(0x1C) * master_left;
	gain_right[STREAM_OPL] = gain_right[STREAM_OPL + 1] = mixer_gain(0x3C) * master_right;
	if (XEMU_UNLIKELY(mono_downmix))
		for (int c = 0; c < MIXED_STREAMS; c++)
			gain_left[c] = gain_right[c] = (gain_left[c] + gain_right[c]) / 2.0f;
}


static Uint8 dma_audio_fetch_byte ( struct dma_audio_st *const ch )
{
	const Uint8 data = XEMU_LIKELY(ch->addr < sizeof(main_ram)) ? main_ram[ch->addr] : 0;	// 24 bit address, but only the fast RAM can be reached
	dma_audio_skip(ch, 1);
	return data;
}


static Sint16 dma_audio_fetch ( struct dma_audio_st *const ch )
{
	static const Sint8 sine[32] = {
		0, 24, 48, 70, 89, 105, 117, 124, 127, 124, 117, 105, 89, 70, 48, 24,
		0, -25, -49, -71, -90, -106, -118, -125, -127, -125, -118, -106, -90, -71, -49, -25
	};
	Uint16 value;
	if (ch->control & DMA_AUDIO_SINE) {
		value = (Uint8)sine[ch->addr & 31];
		value |= value << 8;
		dma_audio_skip(ch, 1);
		return (Sint16)value;		// the sign bit of the control register is only for the bytes from the memory
	}
	value = dma_audio_fetch_byte(ch);
	switch (ch->control & 3) {
		case 0:	value = (value & 0x0F) << 12;	break;	// lower nybble only
		case 1:	value = (value & 0xF0) <<  8;	break;	// high nybble only
		case 2:	value <<= 8;			break;	// 8 bit sample
		case 3:						// 16 bit sample
			if (ch->enabled)
				value |= dma_audio_fetch_byte(ch) << 8;
			break;
	}
	return (Sint16)((ch->control & DMA_AUDIO_UNSIGNED) ? value ^ 0x8000U : value);
}


static inline Sint16 clip16 ( const int value )
{
	return value > 0x7FFF ? 0x7FFF : value < -0x8000 ? -0x8000 : value;
}


// The two digital audio channels: from the audio DMA or from $D6F8-$D6FB
static void render_pcm ( Sint16 *left, Sint16 *right, int len )
{
	const Sint16 pcm_left  = (Sint16)(snd_pcm[0] + (snd_pcm[1] << 8));
	const Sint16 pcm_right = (Sint16)(snd_pcm[2] + (snd_pcm[3] << 8));
	Uint64 step[4] = { 0, 0, 0, 0 };
	bool active = false;
	const double clocks = DMA_AUDIO_CLOCK / (double)system_sound_mix_freq * (double)pace;	// clocks per sample, with 16 more bits
	for (int c = 0; c < 4; c++) {
		if (snd_dma[c].enabled) {
			active = true;
			step[c] = (Uint64)((double)snd_dma[c].rate * clocks);
		}
	}
	for (; len > 0; len--) {
		int l = 0, r = 0;
		if (active) {
			for (int c = 0; c < 4; c++) {
				struct dma_audio_st *const ch = &snd_dma[c];
				if (!ch->enabled)
					continue;
				snd_dma_counter[c] += step[c];
				unsigned int samples = snd_dma_counter[c] >> 40;
				if (samples) {
					snd_dma_counter[c] &= 0xFFFFFFFFFFULL;
					if (--samples)
						dma_audio_skip(ch, samples * DMA_AUDIO_BYTES(ch));
					if (ch->enabled)
						snd_dma_sample[c] = dma_audio_fetch(ch);
					if (!ch->enabled)
						continue;
				}
				const int own   = (snd_dma_sample[c] * ch->volume) >> 8;
				const int other = (snd_dma_sample[c] * ch->pan_volume) >> 8;
				if (c < 2) {
					l += own;
					r += other;
				} else {
					l += other;
					r += own;
				}
			}
		}
		if (snd_dma_enable) {
			*left++  = clip16(snd_dma_swap ? r : l);
			*right++ = clip16(snd_dma_swap ? l : r);
		} else {
			*left++  = pcm_left;
			*right++ = pcm_right;
		}
	}
}


static void render_sid ( const int unit, Sint16 *buffer, const int len )
{
	if (len <= 0)
		return;
	if (XEMU_UNLIKELY(!(configdb.sidmask & (1 << unit)))) {
		memset(buffer, 0, len * sizeof(Sint16));
		return;
	}
	LOCK_SID("RENDER", unit);
	sid_render(&sid[unit], buffer, len, 1);
	UNLOCK_SID("RENDER", unit);
}


static void render_opl ( const int from, const int len )
{
	if (len <= 0)
		return;
	if (XEMU_UNLIKELY(configdb.noopl3)) {
		memset(&streams[STREAM_OPL][from], 0, len * sizeof(Sint16));
		memset(&streams[STREAM_OPL + 1][from], 0, len * sizeof(Sint16));
		return;
	}
	LOCK_OPL("RENDER");
	OPL3_GenerateStream(&opl3, &streams[STREAM_OPL][from], &streams[STREAM_OPL + 1][from], len, 1, 1);
	UNLOCK_OPL("RENDER");
}


static void do_dma_event ( const int reg, const Uint8 data )
{
	if (reg == 0x11)
		snd_dma_enable = data & 0x80;
	else if (reg == 0x12)
		snd_dma_swap = data & 0x02;
	else if (reg >= 0x1C && reg <= 0x1F)
		snd_dma[reg - 0x1C].pan_volume = data;
	else if (reg >= 0x20) {
		const int c = (reg >> 4) - 2;
		dma_audio_write(&snd_dma[c], reg & 15, data);
		if ((reg & 15) == 15)
			snd_dma_counter[c] = (Uint64)snd_dma[c].counter << 16;
	}
}


static void do_sid_event ( const int unit, const int reg, const Uint8 data )
{
	if (reg == 0x1D || reg == 0x1E) {
		snd_sid_pan[unit][reg - 0x1D] = data;
		mixer_changed = 1;
		return;
	}
	LOCK_SID("WRITER", unit);
	sid_write_reg(&sid[unit], reg, data);
	UNLOCK_SID("WRITER", unit);
}


static void do_opl_event ( const Uint8 reg, const Uint8 data )
{
	LOCK_OPL("WRITER");
	OPL3_WriteRegBuffered(&opl3, reg, data);
	UNLOCK_OPL("WRITER");
}


static void do_resync ( void )
{
	for (int i = 0; i < NUMBER_OF_SIDS; i++)
		for (int reg = 0; reg < 0x19; reg++)
			do_sid_event(i, reg, sid_copy[i][reg]);
	for (int i = 0; i < NUMBER_OF_SIDS; i++)
		for (int side = 0; side < 2; side++)
			snd_sid_pan[i][side] = sid_copy[i][0x1D + side];
	if (!configdb.noopl3)
		for (int reg = 0; reg < 0x100; reg++)
			do_opl_event(reg, opl_copy[reg]);
	for (int reg = 0x11; reg < 0x20; reg++)
		do_dma_event(reg, D7XX[reg]);
	for (int c = 0; c < 4; c++) {
		const Uint8 pan_volume = snd_dma[c].pan_volume;
		snd_dma[c] = cpu_dma[c];
		snd_dma[c].pan_volume = pan_volume;
		snd_dma_counter[c] = (Uint64)snd_dma[c].counter << 16;
	}
	for (int reg = 0; reg < 4; reg++)
		snd_pcm[reg] = D6XX_registers[0xF8 + reg];
	memcpy(snd_mixer_bytes, mixer_bytes, sizeof snd_mixer_bytes);
	mixer_changed = 1;
}


static void render_piece ( Sint16 *out, const int len )
{
	int sid_done[NUMBER_OF_SIDS] = { 0, 0, 0, 0 }, pcm_done = 0, opl_done = 0;
	const Uint32 pace_now = __atomic_load_n(&pace, __ATOMIC_RELAXED);
	const Uint32 start = play_fp >> 32;
	const unsigned int head = __atomic_load_n(&events_head, __ATOMIC_ACQUIRE);
	unsigned int tail = events_tail;
	// every write at its own sample: only the chip which gets it must be rendered up to there
	while (tail != head) {
		const struct audio_event_st *const event = &events[tail & (AUDIO_EVENTS - 1U)];
		const Sint32 ahead = (Sint32)(event->time - start);
		const int at = ahead <= 0 ? 0 : (int)(((Uint64)ahead << 8) / pace_now);
		if (at >= len)
			break;
		switch ((enum audio_event_types)event->type) {
			case EVENT_SID:
				render_sid(event->unit, &streams[STREAM_SID + event->unit][sid_done[event->unit]], at - sid_done[event->unit]);
				sid_done[event->unit] = at;
				do_sid_event(event->unit, event->reg, event->data);
				break;
			case EVENT_OPL:
				render_opl(opl_done, at - opl_done);
				opl_done = at;
				do_opl_event(event->reg, event->data);
				break;
			case EVENT_DMA:
			case EVENT_PCM:
				render_pcm(&streams[STREAM_PCM_LEFT][pcm_done], &streams[STREAM_PCM_RIGHT][pcm_done], at - pcm_done);
				pcm_done = at;
				if (event->type == EVENT_PCM)
					snd_pcm[event->reg & 3] = event->data;
				else
					do_dma_event(event->reg, event->data);
				break;
			case EVENT_MIXER:
				snd_mixer_bytes[event->reg] = event->data;
				mixer_changed = 1;
				break;
			case EVENT_SID_PAN_RESET:
				for (int i = 0; i < NUMBER_OF_SIDS; i++) {
					snd_sid_pan[i][0] = i < 2 ? 0x00 : 0xFF;
					snd_sid_pan[i][1] = i < 2 ? 0xFF : 0x00;
				}
				mixer_changed = 1;
				break;
			case EVENT_FRAME:
				break;
			case EVENT_RESYNC:
				do_resync();
				break;
		}
		tail++;
	}
	__atomic_store_n(&events_tail, tail, __ATOMIC_RELEASE);
	for (int i = 0; i < NUMBER_OF_SIDS; i++)
		render_sid(i, &streams[STREAM_SID + i][sid_done[i]], len - sid_done[i]);
	render_opl(opl_done, len - opl_done);
	render_pcm(&streams[STREAM_PCM_LEFT][pcm_done], &streams[STREAM_PCM_RIGHT][pcm_done], len - pcm_done);
	play_fp += (Uint64)len * pace_now << 24;		// 256 units for a sample, times 32.32, over 16.16
	if (__atomic_exchange_n(&mixer_changed, 0, __ATOMIC_ACQ_REL))
		recalculate_gains();
	// Now mix the result ...
	for (int i = 0; i < len; i++) {
		// do the mixing stuff. NOTE: it seems on modern CPUs, using float/doubles can be even faster than integer math where I also need a division ...
		float fl_left = 0, fl_right = 0;
		for (int c = 0; c < MIXED_STREAMS; c++) {
			const float sample = (float)streams[c][i];
			fl_left  += sample * gain_left[c];
			fl_right += sample * gain_right[c];
		}
		// write the output stereo stream for SDL (it's an interlaved left-right-left-right kind of thing)
		*out++ = clip16((int)fl_left);
		*out++ = clip16((int)fl_right);
	}
	// the last sample of everything, for $D6FC-$D6FD
	int sids[2] = { 0, 0 };
	for (int i = 0; i < NUMBER_OF_SIDS; i++)
		for (int side = 0; side < 2; side++)
			if (snd_sid_pan[i][side])
				sids[side] += (streams[STREAM_SID + i][len - 1] * (snd_sid_pan[i][side] + 1)) >> 8;
	loopback[0] = clip16(sids[0]);
	loopback[1] = clip16(sids[1]);
	loopback[8] = streams[STREAM_PCM_LEFT][len - 1];
	loopback[9] = streams[STREAM_PCM_RIGHT][len - 1];
	loopback[15] = clip16(streams[STREAM_OPL][len - 1] + streams[STREAM_OPL + 1][len - 1]);
	loopback[16 + (output_selection >> 5)] = out[-2];
	loopback[17 + (output_selection >> 5)] = out[-1];
}


// How many samples can be rendered now without going over the emulated time. To be called by the one who calls the audio callback.
int audio65_get_due_samples ( void )
{
	const Uint32 now = __atomic_load_n(&time_now, __ATOMIC_ACQUIRE);
	const Sint32 late = (Sint32)(now - (Uint32)(play_fp >> 32));
	if (XEMU_UNLIKELY(late < 0 || late > (Sint32)system_sound_mix_freq * 64)) {	// more than a quarter of second: nobody rendered (warp ...)
		play_fp = (Uint64)(Uint32)(now - AUDIO_PIECE_SAMPLES * 256U) << 32;	// the old writes are done all together
		return 0;
	}
	return (int)(((Uint64)late << 8) / __atomic_load_n(&pace, __ATOMIC_RELAXED));
}


void audio65_set_pace ( const double samples )
{
	const double limited = samples < 0.02 ? 0.02 : samples > 8.0 ? 8.0 : samples;
	__atomic_store_n(&pace, (Uint32)(limited * 65536.0 + 0.5), __ATOMIC_RELAXED);
}


#ifdef AUDIO_EMULATION
static void audio_callback ( void *userdata, Uint8 *stereo_out_stream, int len )
{
	len >>= 2;	// the size in *SAMPLES* (not in bytes) is /4, since it's a stereo stream, and 2 bytes/sample, we want to render
	for (Sint16 *out = (Sint16*)stereo_out_stream; len > 0;) {
		const int piece = len > AUDIO_PIECE_SAMPLES ? AUDIO_PIECE_SAMPLES : len;
		render_piece(out, piece);
		if (XEMU_UNLIKELY(configdb.nosound))
			memset(out, 0, piece * 4);
		out += piece * 2;
		len -= piece;
	}
}
#endif


/* ----------------------------------------------------- THE REST: RESET, MIXER, USER INTERFACE ----------------------------------------------------- */


static void write_mixer_register ( const int reg, const Uint8 data )
{
	mixer_bytes[reg] = data;
	push_event(EVENT_MIXER, 0, reg, data);
}


void audio65_clear_regs ( void )
{
	// OPL and SIDs lock are implemented by the sound half, no need to take care here
	for (int i = 0; i < 0x100; i++)
		audio65_opl3_write(i, 0);
	for (int i = 0; i < NUMBER_OF_SIDS * 0x20; i++)
		/* BMC64-NG (26 dicembre 2026, voce 665): i, not i << i, or most SID registers were not cleared */
		audio65_sid_write(i, 0);
	push_event(EVENT_SID_PAN_RESET, 0, 0, 0);
	memset(voice3, 0, sizeof voice3);
	for (int i = 0; i < NUMBER_OF_SIDS; i++) {
		sid_copy[i][0x1D] = i < 2 ? 0x00 : 0xFF;
		sid_copy[i][0x1E] = i < 2 ? 0xFF : 0x00;
		sid_bus[i] = 0;
		voice3[i].time = time_now;
		voice3[i].noise = 0x7FFFFFU;
	}
	for (int i = 0x11; i <= 0x5F; i++) {	// DMA audio related registers
		D7XX[i] = 0;
		audio65_dma_write_reg(i, 0);
	}
	for (int i = 0; i < 4; i++) {
		D6XX_registers[0xF8 + i] = 0;
		audio65_pcm_write_reg(i, 0);
	}
	cpu65.irqLevel &= ~AUDIO65_IRQ_LEVEL;
	DEBUGPRINT("AUDIO: clearing audio related registers." NL);
}


void audio65_reset ( void )
{
	// We always initialize SIDs/OPL, even if no audio emulation is compiled in
	// Since there can be problem to write SID registers otherwise?
	for (int i = 0; i < NUMBER_OF_SIDS; i++) {
		LOCK_SID("RESET", i);
		sid_init(&sid[i], system_sid_cycles_per_sec, system_sound_mix_freq);
		UNLOCK_SID("RESET", i);
	}
	LOCK_OPL("RESET");
	OPL3_Reset(&opl3, system_sound_mix_freq);
	UNLOCK_OPL("RESET");
	DEBUGPRINT("AUDIO: reset for %d SIDs (%d cycles per sec) and 1 OPL3 chip for %dHz sampling rate." NL, NUMBER_OF_SIDS, system_sid_cycles_per_sec, system_sound_mix_freq);
	audio65_clear_regs();
}


void audio65_start ( void )
{
	static volatile int started = 0;
	if (started) {
		ERROR_WINDOW("Trying to restart audio??\nRefuseing to do so!!");
		return;
	}
	started = 1;
	if (!audio)
		return;
	DEBUGPRINT("AUDIO: start mixing." NL);
	SDL_PauseAudioDevice(audio, 0);
}


Uint8 audio65_read_mixer_register ( void )
{
	return mixer_bytes[mixer_register];
}


void audio65_write_mixer_register ( const Uint8 data )
{
	if (mixer_bytes[mixer_register] != data)
		write_mixer_register(mixer_register, data);
}


// $D6FC and $D6FD: the input (0-15) or the output (16-23) of the mixer selected by $D6F4
Uint8 audio65_read_loopback ( const int upper )
{
	const Uint16 value = mixer_register < 24 ? (Uint16)loopback[mixer_register] : 0xDEAD;
	return upper ? value >> 8 : value & 0xFF;
}


static void set_coefficient ( const int reg, const Uint16 value )
{
	// the same for the headphones output too
	write_mixer_register(reg,        value & 0xFF);
	write_mixer_register(reg + 1,    value >> 8);
	write_mixer_register(reg + 0xC0, value & 0xFF);
	write_mixer_register(reg + 0xC1, value >> 8);
}


static void print_audio_info ( const char *msg )
{
	DEBUGPRINT("AUDIO: emu-setup [%s] event; emu-volume = %d%%, mono-downmix = %s, output-reg-shift = $%02X" NL,
		msg ? msg : "-",
		xemu_volume_int,
		mono_downmix ? "ON" : "off",
		output_selection
	);
}


// The values Hyppo (src/hyppo/audiomix.asm, audiomix_setup) leaves at the power-on: every SID and the two digital channels are the same on the two sides
void audio65_reset_mixer ( void )
{
	mixer_register = 0;
	for (int i = 0; i < 0x100; i++)
		write_mixer_register(i, 0);
	for (int side = 0; side <= 0x20; side += 0x20) {
		set_coefficient(side + 0x00, 0xBEBE);	// SID-L input
		set_coefficient(side + 0x02, 0xBEBE);	// SID-R input
		set_coefficient(side + 0x10, 0xBEBE);	// DIGI-L input
		set_coefficient(side + 0x12, 0xBEBE);	// DIGI-R input
		set_coefficient(side + 0x1E, 0xFFFF);	// master volume
	}
	audio65_after_hyppo();
	print_audio_info("reset-mixer");
}


// Hyppo raises the wrong input for the FM sound (the sixth one, the FM chip is on the fifteenth with the volume of the fourteenth). The real MEGA65 has no working FM chip for now;
// here there is one, and it can be heard without touching the mixer, as in Xemu.
void audio65_after_hyppo ( void )
{
	if (COEFFICIENT(mixer_bytes, 0x1C) == 0 && COEFFICIENT(mixer_bytes, 0x3C) == 0) {
		set_coefficient(0x1C, 0xBEBE);
		set_coefficient(0x3C, 0xBEBE);
	}
}


static void set_volume ( int vol )
{
	if (vol < 0) vol = 0;
	else if (vol > 100) vol = 100;
	xemu_volume_int = vol;
	xemu_volume_float = (float)vol / (float)100.0;
	__atomic_store_n(&mixer_changed, 1, __ATOMIC_RELEASE);
}


void audio65_set_volume ( int vol )
{
	set_volume(vol);
	print_audio_info("set-volume");
}


int audio65_get_volume ( void )
{
	return xemu_volume_int;
}


void audio65_set_mono_downmix ( const bool status )
{
	mono_downmix = status;
	__atomic_store_n(&mixer_changed, 1, __ATOMIC_RELEASE);
	print_audio_info("mono-downmix");
}


bool audio65_get_mono_downmix ( void )
{
	return mono_downmix;
}


void audio65_set_output ( const int val )
{
	output_selection = val;
	__atomic_store_n(&mixer_changed, 1, __ATOMIC_RELEASE);
	print_audio_info("set-output");
}


int audio65_get_output ( void )
{
	return output_selection;
}


#define GETMIXPCNT(n)  (int)(COEFFICIENT(mixer_bytes, ((n) + output_selection) & 0xFE) * 100 / 0xFFFF)


size_t audio65_get_description ( char *buffer, const size_t buffer_size )
{
	const char *output_name;
	switch (output_selection) {
		case AUDIO_OUTPUT_SPEAKERS:
			output_name = "HDMI/speakers";
			break;
		case AUDIO_OUTPUT_HEADPHONES:
			output_name = "heaphones";
			break;
		default:
			output_name = "UNKNOWN";
			break;
	}
	return snprintf(
		buffer, buffer_size,
		"Sampling: %dHz, emulation volume: %d%%, emulated output: %s\n"
		"SIDL   L=%03d%% R=%03d%%     SIDR   L=%03d%% R=%03d%%\n"
		"DIGL   L=%03d%% R=%03d%%     DIGR   L=%03d%% R=%03d%%\n"
		"OPLFM  L=%03d%% R=%03d%%     MASTER L=%03d%% R=%03d%%"
		,
		system_sound_mix_freq, xemu_volume_int, output_name,
		GETMIXPCNT(0x00), GETMIXPCNT(0x20), GETMIXPCNT(0x02), GETMIXPCNT(0x22),
		GETMIXPCNT(0x10), GETMIXPCNT(0x30), GETMIXPCNT(0x12), GETMIXPCNT(0x32),
		GETMIXPCNT(0x1C), GETMIXPCNT(0x3C), GETMIXPCNT(0x1E), GETMIXPCNT(0x3E)
	);
}


void audio65_init ( int sid_cycles_per_sec, int sound_mix_freq, int volume, unsigned int buffer_size )
{
	static volatile int initialized = 0;
	if (initialized) {
		ERROR_WINDOW("Trying to reinitialize audio??\nRefusing to do so!!");
		return;
	}
	initialized = 1;
	output_selection = AUDIO_OUTPUT_SPEAKERS;
	mono_downmix = false;
	set_volume(volume);
	for (int i = 0; i < NUMBER_OF_SIDS; i++)
		UNLOCK_SID("INIT", i);
	UNLOCK_OPL("INIT");
	system_sound_mix_freq = sound_mix_freq;
	system_sid_cycles_per_sec = sid_cycles_per_sec;
	audio65_reset_mixer();
	audio65_reset();
#ifdef AUDIO_EMULATION
	SDL_AudioSpec audio_want, audio_got;
	SDL_memset(&audio_want, 0, sizeof(audio_want));
	audio_want.freq = sound_mix_freq;
	audio_want.format = AUDIO_S16SYS;	// used format by SID emulation (ie: signed short, with native endianness)
	audio_want.channels = 2;		// that is: stereo, for the two SIDs
	audio_want.samples = buffer_size;	// Sample size suggested (?) for the callback to render once
	audio_want.callback = audio_callback;	// Audio render callback function, called periodically by SDL on demand
	audio_want.userdata = NULL;		// Not used, "userdata" parameter passed to the callback by SDL
	if (audio)
		ERROR_WINDOW("audio was not zero before calling SDL_OpenAudioDevice!");
	audio = SDL_OpenAudioDevice(NULL, 0, &audio_want, &audio_got, 0);
	if (audio) {
		for (int i = 0; i < SDL_GetNumAudioDevices(0); i++)
			DEBUG("AUDIO: audio device is #%d: %s" NL, i, SDL_GetAudioDeviceName(i, 0));
		// Sanity check that we really got the same audio specification we wanted
		if (audio_want.freq != audio_got.freq || audio_want.format != audio_got.format || audio_want.channels != audio_got.channels || audio_got.samples > AUDIO_BUFFER_SAMPLES_MAX) {
			SDL_CloseAudioDevice(audio);	// forget audio, if it's not our expected format :(
			audio = 0;
			ERROR_WINDOW("Audio parameter mismatches.");
		}
		DEBUGPRINT("AUDIO: initialized (#%d), %d Hz, %d channels, %d buffer sample size." NL, audio, audio_got.freq, audio_got.channels, audio_got.samples);
	} else
		ERROR_WINDOW("Cannot open audio device!");
#else
	DEBUGPRINT("AUDIO: has been disabled at compilation time." NL);
#endif
}
