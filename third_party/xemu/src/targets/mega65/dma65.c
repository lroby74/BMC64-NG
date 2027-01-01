/* F018 DMA core emulation for MEGA65
   Part of the Xemu project.  https://github.com/lgblgblgb/xemu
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

#include "xemu/emutools.h"
#include "dma65.h"
#include "memory_mapper.h"
#include "io_mapper.h"
#include "xemu/cpu65.h"
#include "rom.h"
#include "vic4.h"
#include "hypervisor.h"


//#define DO_DEBUG_DMA

#ifdef DO_DEBUG_DMA
#	define DEBUGDMA(...) DEBUGPRINT(__VA_ARGS__)
#else
#	define DEBUGDMA(...)   DEBUG(__VA_ARGS__)
#endif

Uint8 in_dma;	// DMA session is in progress if non-zero. Also used by the main emu loop to tell if it needs to call DMA or CPU emu.

// Hacky stuff:
// low byte: the transparent byte value
// bit 8: zero = transprent mode is used, 1 = no DMA transparency is in used
// This is done this way to have a single 'if' to check both of enabled transparency and the transparent value,
// since the value (being 8 bit) to be written would never match values > $FF
static unsigned int transparency;

/* BMC64-NG (28 dicembre 2026, voce 770): the DMA controller like the real one. Sources: mega65-core, src/vhdl/gs4510.vhdl (states DMAgicTrigger,
   DMAgicReadOptions, DMAgicGetReady, DMAgicFill, DMAgicCopyRead and DMAgicCopyWrite) and the MEGA65 chipset reference, edition of 20 October 2026.
   - line drawing: the test for leaving an 8x8 card is made on the address before the step, on both axes and in both directions; the major axis
     follows the direction of the job; bit 4 of the slope type turns on the scaling by the skip rate; a line crosses the megabytes;
   - option $53, the "Shallan spiral" of FILL;
   - COPY reads one byte ahead (R0, R1 W0, R2 W1, ...): from A to A+1 it moves the bytes, it does not repeat the first one;
   - FILL does not look at the transparent value;
   - SWAP and MIX do not exist: the job is not done and the list ends;
   - in a chained list the length above 64K is only for its own job, the fractional part of the addresses stays;
   - $D703 also reads its bit 1. */
enum dma_op_types {
	COPY_OP,
	MIX_OP,
	SWAP_OP,
	FILL_OP
};

static int   default_revision;		// DMA chip revision if non-enhanced DMA mode is used
static int   session_revision;		// Current DMA revision throughout a DMA job (initialized from default_revision, unless if overridden in an enhanced mode DMA job)
static int   length;			// DMA operation length
static Uint8 length_byte3;		// extra high byte of DMA length (bits 23-16) to allow to have >64K DMA (during optlist read, combined into length during the actual DMA execution)
static int   command;			// DMA command (-1, no command yet) byte of DMA list reading
static enum  dma_op_types dma_op;	// two lower bits of "command"
static int   chained;			// 1 = chained (read next DMA operation "descriptor")
static int   list_addr;			// Current address for the DMA controller to read from, when reading/processing the DMA list
static int   list_addr_policy;		// 0 = normal, 1 = list addr by CPU addr, 2 = list addr by CPU addr WITH PC-writeback (3=temporary signal to fetch CPU-PC then go back to '2')
static Uint8 filler_byte;		// byte used for FILL DMA command only
static bool  copy_ahead_valid;		// COPY: the first byte of the job has already been read
static Uint8 copy_ahead;		// COPY: the byte read ahead
static struct {				// FILL: the "Shallan spiral" (option $53)
	bool enabled;
	int  phase, len, remaining;
} spiral;
static int   enhanced_mode;		// MEGA65 enhanced mode DMA
static int   with_io;			// legacy MEGA65 stuff, should be removed? 0x80 or 0
static unsigned int list_entry_pos = 0;
static bool  mb_cross_global = false;	// allow to cross megabyte boundary
static bool  mb_cross;			// (same as above, for the current session though)

// On C65, DMA cannot cross 64K boundaries, so the right mask is 0xFFFF
// On MEGA65 it seems to be 1Mbyte, thus the mask should be 0xFFFFF
// channel.addr is a fixed-point value, with the lower 8 bits being the fractional part
#define DMA_ADDRESSING(channel)		(((channel.addr >> 8) & 0xFFFFF) + channel.base)

struct ldm_st {
	Uint32 x_col, y_col;	// what to add (in bytes) when a step leaves the 8x8 card horizontally / vertically
	Uint32 slope;
	Uint32 slope_accu;	// 17 bits: when bit 16 changes, the minor axis moves
	Uint32 skip_accu;	// 18 bits: with the scaling on, the major axis moves only when it is over $FFFF
	Uint8  slope_type;	// bit 7: line mode on, bit 6: the major axis (0: X, 1: Y), bit 5: the minor axis goes backwards, bit 4: scaling
	Uint8  slope_toggle;	// the last bit 16 of slope_accu seen
	bool   skip_set;	// the skip rate was given in the options of this job
};

// source and target DMA "channels":
static struct dma_channel_st {
	int   addr;		// address of the current operation, it's a fixed-point math value
	Uint8 addr_fract;	// address fractional part, used during transition from DMA info fetch and starting the actual DMA, but not during the DMA (will be low byte of "addr", fixed point math!)
	int   base;		// base address for "addr", always a "pure" number! It also contains the "megabyte selection", pre-shifted by << 20
	int   step;		// step value, zero(HOLD)/negative/positive, this is a fixed point arithmetic value!!
	Uint8 step_fract;	// step value during option read, fractional part only
	Uint8 step_int;		// step value during option read, integer part only
	Uint8 mbyte;		// megabyte slice selected during option read
	int   is_modulo;	// modulo mode, if it's non-zero
	int   is_backwards;	// the address goes backwards, if it's non-zero (the line drawing mode needs it: it does not use "step")
	int   also_io;		// channel access I/O instead of memory, if it's non-zero
	struct ldm_st ldm;	// LDM = Line Drawing Mode
} source, target;

static struct {
	int enabled, used, col_counter, col_limit, row_counter, row_limit, value;
} modulo;


static inline Uint8 io_dma_reader ( const unsigned int addr )
{
	return io_read((addr & 0xFFFU) + (io_mode << 12));
}


static inline void  io_dma_writer ( const unsigned int addr, Uint8 data )
{
	io_write((addr & 0xFFFU) + (io_mode << 12), data);
}


// Calculates step rate as a positive/negative fixed-point-math value from input values, used by dma_update() at processing (after reading the whole) DMA list
// is_hold and is_dec(rement) are from the C65-style DMA list, step_int and step_fract are from MEGA65 enhanced mode options (if any)
static inline int calculate_skip_rate ( const int is_hold, const int is_dec, const Uint8 step_int, const Uint8 step_fract )
{
	// TODO/FIXME: what is the exact algorithm to calulcate step rate based on C65 and M65 sources of info on a real MEGA65?
	if (is_hold)
		return 0;
	const int ret = (step_int << 8) | step_fract;
	return XEMU_UNLIKELY(is_dec) ? -ret : ret;
}


static XEMU_INLINE Uint8 dma_read_source ( void )
{
	const int addr = DMA_ADDRESSING(source);
	return (XEMU_UNLIKELY(source.also_io && ((addr & 0xF000) == 0xD000))) ?
		io_dma_reader(addr) : memory_dma_source_mreader(addr);
}

static XEMU_INLINE void dma_write_target ( const Uint8 data )
{
	const int addr = DMA_ADDRESSING(target);
	if (XEMU_UNLIKELY(target.also_io && ((addr & 0xF000) == 0xD000)))
		io_dma_writer(addr, data);
	else
		memory_dma_target_mwriter(addr, data);
}


static Uint8 dma_read_list_next_byte ( void )
{
	Uint8 data;
	list_addr &= 0xFFFFFFFU;		// 28 bit addr space of MEGA65
	if (list_addr_policy)
		// BMC64-NG (30 December 2026, voce 845): only the low 16 bits say where to read, but the register keeps the others (reg_dmagic_addr of gs4510.vhdl is 28 bits wide in every mode):
		// after an inline DMA ($D707, $D706) $D702 and $D704 read zero, and the next list started with $D701 and $D705 alone came from bank 0
		data = cpu65_read_callback(list_addr & 0xFFFF);
	else
		data = memory_dma_list_reader(list_addr);
#ifdef	DO_DEBUG_DMA
	DEBUGPRINT("DMA: reading DMA (rev#%d) list from $%08X [%s] [#%d]: $%02X" NL, session_revision, list_addr, list_addr_policy ? "CPU-addr" : "linear-addr", list_entry_pos, data);
#endif
	list_entry_pos++;
	list_addr++;
	return data;
}


// Moves the address of a channel, "step" is a fixed-point value; "cross" tells if the address can go into the next (previous) megabyte
static XEMU_INLINE void address_move ( struct dma_channel_st *const channel, const int step, const bool cross )
{
	const int addr = channel->addr + step;
	if (XEMU_UNLIKELY(cross && (unsigned)addr > 0xFFFFFFFU)) {	// addr: 1 mbyte range + 8 bit fractional part
		// base: pure number, no fractional part but 256 mbyte range. The megabyte given by the options does not change: the next chained job starts from that
		channel->base = (channel->base + (step >= 0 ? 0x100000 : -0x100000)) & 0xFFFFFFFU;
	}
	channel->addr = addr & 0xFFFFFFFU;
}


// Line drawing mode, before the first step of a job (gs4510.vhdl, DMAgicGetReady)
static void line_drawing_start ( struct ldm_st *const ldm )
{
	ldm->slope_toggle = (ldm->slope_accu >> 16) & 1;
	ldm->slope_accu = (ldm->slope_accu + ldm->slope) & 0x1FFFFU;
}


// Line drawing mode, one step
static void line_drawing_step ( struct dma_channel_st *const channel )
{
	struct ldm_st *const ldm = &channel->ldm;
	const Uint32 skip = (channel->step_int << 8) | channel->step_fract;
	const Uint8 bit16 = (ldm->slope_accu >> 16) & 1;	// the value from before this step: the VHDL sees its signals one clock later
	int x = 0, y = 0;
	if (ldm->skip_set && skip && (ldm->slope_type & 0x10))
		ldm->skip_accu = (ldm->skip_accu + skip) & 0x3FFFFU;
	else
		ldm->skip_accu = 0x10000U;
	const bool advance = (ldm->skip_accu > 0xFFFFU);
	if (advance)
		ldm->slope_accu = (ldm->slope_accu + ldm->slope) & 0x1FFFFU;
	if (bit16 != ldm->slope_toggle) {
		const int minor = (ldm->slope_type & 0x20) ? -1 : 1;
		ldm->slope_toggle = bit16;
		if (ldm->slope_type & 0x40)
			x = minor;
		else
			y = minor;
	}
	if (advance) {
		const int major = channel->is_backwards ? -1 : 1;
		if (ldm->slope_type & 0x40)
			y = major;
		else
			x = major;
		ldm->skip_accu &= 0xFFFFU;
	}
	const int in_card = (channel->addr >> 8) & 0x3F;	// where we are in the 64 bytes of the 8x8 card, BEFORE the step
	int step = 0;
	if (x > 0)
		step += 1 + (((in_card & 0x07) == 0x07) ? (int)ldm->x_col : 0);
	else if (x < 0)
		step -= 1 + (((in_card & 0x07) == 0x00) ? (int)ldm->x_col : 0);
	if (y > 0)
		step += 8 + (((in_card & 0x38) == 0x38) ? (int)ldm->y_col : 0);
	else if (y < 0)
		step -= 8 + (((in_card & 0x38) == 0x00) ? (int)ldm->y_col : 0);
	address_move(channel, step * 0x100, true);
}


static XEMU_INLINE void address_stepping ( struct dma_channel_st *const channel )
{
	if (XEMU_LIKELY(!(channel->ldm.slope_type & 0x80)))
		address_move(channel, channel->step, mb_cross);	// normal, non-LDM (line drawning mode) method
	else
		line_drawing_step(channel);
}


// The "Shallan spiral": 40 columns, one byte per character, from the outside of a 40x25 screen to its centre
static void spiral_step ( void )
{
	static const int steps[4] = { 1, 40, -1, -40 };
	address_move(&target, steps[spiral.phase] * 0x100, mb_cross);
	if (spiral.remaining) {
		spiral.remaining--;
	} else {
		spiral.remaining = (spiral.phase & 1) ? spiral.len : (spiral.len - 16) & 0x3F;
		if (spiral.len)
			spiral.len--;
		spiral.phase = (spiral.phase + 1) & 3;
	}
}


static XEMU_INLINE void copy_next ( void )
{
	if (XEMU_UNLIKELY(!copy_ahead_valid)) {
		copy_ahead_valid = true;
		copy_ahead = dma_read_source();
		address_stepping(&source);
	}
	const Uint8 data = copy_ahead;
	copy_ahead = dma_read_source();		// the byte of the next step is read before this one is written
	address_stepping(&source);
	if (XEMU_LIKELY((unsigned int)data != transparency))
		dma_write_target(data);
	address_stepping(&target);
}

static XEMU_INLINE void fill_next ( void )
{
	dma_write_target(filler_byte);
	if (XEMU_UNLIKELY(spiral.enabled))
		spiral_step();
	else
		address_stepping(&target);
}


void dma_write_reg ( int addr, Uint8 data )
{
	// The following condition is commented out for now. FIXME: how it is handled for real?!
	//if (!VIC4_LIKE_IO_MODE())
	//	addr &= 3;
	if (XEMU_UNLIKELY(in_dma)) {
		// this is just an emergency stuff to disallow DMA to update its own registers ... FIXME: what would be the correct policy?
		// NOTE: without this, issuing a DMA transfer updating DMA registers would affect an on-going DMA transfer!
		static bool do_warn = true;
		if (do_warn) {
			do_warn = false;
			ERROR_WINDOW("DMA writes its own registers, ignoring!\nThere will be no more warning on this!");
		}
		DEBUG("DMA: WARNING: tries to write own register by DMA reg#%d with value of $%02X" NL, addr, data);
		return;
	}
	// The rule here: every cases in the "switch" statement MUST return from the function, UNLESS the DMA register
	// write is about to initiate a new DMA session!
	switch (addr) {
		case 0x1:
			list_addr = (list_addr & 0xFFF00FF) + (data << 8);	// setting bits 8-15
			return;
		case 0x2:	// for compatibility with C65, MEGA65 here resets the MB part of the DMA list address
			list_addr = (list_addr & 0xFFFF) + ((data & 0x7F) << 16);	// setting bits 16-22, clearing out bits >= 23
			with_io = (data & 0x80);
			return;
		case 0x3:
			if (default_revision != (data & 1)) {
				DEBUGPRINT("DMA: default DMA chip revision change %d -> %d because of writing DMA register 3" NL, default_revision, data & 1);
				default_revision = data & 1;
			}
			mb_cross_global = !!(data & 2);
			return;
		case 0x4:
			list_addr = (list_addr & 0xFFFFF) + (data << 20);	// setting bits 27-20
			return;
		case 0xE:	// Set low order bits of DMA list address, without starting (MEGA65 feature, but without VIC4 new mode, this reg will never addressed here anyway)
			list_addr = (list_addr & 0xFFFFF00) + data;		// setting bits 7-0
			return;
		default:
			DEBUGDMA("DMA: unknown DMA register (#%d) is written with data $%02X @ PC = $%04X" NL, addr, data, cpu65.pc);
			return;
		// Writing the following registers triggers DMA job, so no "return" but "break" from this point!
		case 0x0:
			// Normal mode DMA session
			enhanced_mode = 0;
			list_addr_policy = 0;
			list_addr = (list_addr & 0x7FFF00) + data;		// setting bits 7-0, also clearing out bits >= 23 (voce 845: bit 23 stayed)
			break;	// Do NOT return but continue the function!
		case 0x5:
			// Enhanced mode DMA session
			enhanced_mode = 1;
			list_addr_policy = 0;
			list_addr = (list_addr & 0xFFFFF00) + data;		// setting bits 7-0
			break;	// Do NOT return but continue the function!
		case 0x6:
			// Enhanced DMA session, list by CPU address
			// TODO/FIXME:
			// 1. really, it seems this mode would need to map out I/O (only/too?) ... Currently Xemu uses CPU's view of 64K as-is, which is maybe BAD!
			// 2. I am not sure if only DMA list reading is meant by "CPU view" or even read/write ops! If the second, then my implementation is TOTALLY WRONG!
			enhanced_mode = 1;
			list_addr_policy = 1;
			list_addr = (list_addr & 0xFFFFF00) + data;		// setting bits 7-0; the bits above 15 stay (voce 845)
			break;	// Do NOT return but continue the function!
		case 0x7:
			// Enhanced DMA session, list by CPU address _AND_ using CPU's PC register! ("inline-DMA")
			// TODO/FIXME:
			// 1. I am not sure if only DMA list reading is meant by "CPU view" or even read/write ops! If the second, then my implementation is TOTALLY WRONG!
			// 2. if the second, then the same problem as with "6", I/O mapping out etc?
			enhanced_mode = 1;
			list_addr_policy = 3;	// 3 signals to pick up CPU's PC in dma_update() then using '2'!! So list_addr will be set there.
			break;	// Do NOT return but continue the function!
	}
	/* --- FROM THIS POINT, THERE IS A NEW DMA SESSION WAS INITAITED BY SOME REGISTER WRITE --- */
	// Initial values, enhanced mode DMA may overrides this later during reading enhanced option list
	session_revision = default_revision;	// initialize current revision from default revision
	transparency = 0x100;			// no DMA transparency by default
	source.step_fract = 0;			// source skip rate, fraction part
	source.step_int = 1;			// source skip rate, integer part
	target.step_fract = 0;			// target skip rate, fraction part
	target.step_int = 1;			// target skip rate, integer part
	source.mbyte = 0;			// source MB
	target.mbyte = 0;			// target MB
	length_byte3 = 0;			// length byte for >=64K DMA sessions
	source.addr_fract = 0;
	target.addr_fract = 0;
	// zero out LDM-specific options by default
	memset(&source.ldm, 0, sizeof source.ldm);
	memset(&target.ldm, 0, sizeof target.ldm);
	spiral.enabled = false;
	mb_cross = mb_cross_global;		// allow to cross megabyte boundaries
	if (enhanced_mode)
		DEBUGDMA("DMA: initiation of ENCHANCED MODE DMA!!!!\n");
	else
		DEBUGDMA("DMA: initiation of normal mode DMA\n");
	DEBUGDMA("DMA: list address is $%07X (%s) now, just written to register %d value $%02X @ PC=$%04X" NL, list_addr, list_addr_policy ? "CPU-addr" : "linear-addr", addr, data, cpu65.pc);
	in_dma = 0x80;		// DMA is busy now, also to signal the emulator core to call dma_update() in its main loop
	command = -1;		// signal dma_update() that it's needed to fetch the DMA command, no command is fetched yet
	cpu65.multi_step_stop_trigger = 1;	// trigger stopping multi-op CPU emulation mode, otherwise DMA wouldn't be started when it should be, right after triggering!
}


int dma_get_revision ( void )
{
	return default_revision;
}


/* Main emulation loop should call this function regularly, if in_dma is non-zero.
   This way we have 'real' DMA, ie works while the rest of the machine is emulated too.
   Please note, that the "exact" timing of DMA and eg the CPU is still incorrect, but it's far
   better than the previous version where DMA was "blocky", ie the whole machine was "halted" while DMA worked ...
   Note, the whole topic of the DMA is a bit large for this comment, here is a quite outdated
   description from me though: http://c65.lgb.hu/dma.html */
int dma_update ( void )
{
	int cycles = 0;
	if (XEMU_UNLIKELY(!in_dma))
		FATAL("dma_update() called without in_dma being set!");
	if (XEMU_UNLIKELY(command == -1)) {
		if (XEMU_UNLIKELY(list_addr_policy == 3)) {
			list_addr = (list_addr & 0xFFF0000) | cpu65.pc;		// "reg_dmagic_addr(15 downto 0) <= reg_pc" (voce 845)
			DEBUGDMA("DMA: adjusting list addr to CPU PC: $%04X" NL, list_addr);
			list_addr_policy = 2;
		}
		source.ldm.skip_accu = target.ldm.skip_accu = 0x10000U;
		source.ldm.skip_set  = target.ldm.skip_set  = false;
		if (enhanced_mode) {
			list_entry_pos = 0;
			for (;;) {
				const Uint8 opt = dma_read_list_next_byte();
				DEBUGDMA("DMA: enhanced option byte $%02X read" NL, opt);
				cycles++;
				if (!opt) {
					DEBUGDMA("DMA: end of enhanced options" NL);
					break;
				}
				Uint8 optval;
				if ((opt & 0x80)) {	// all options >= 0x80 have an extra bytes as option parameter
					optval = dma_read_list_next_byte();
					DEBUGDMA("DMA: enhanced option byte parameter $%02X read" NL, optval);
					cycles++;
				}
				switch (opt) {
					// case 0x00 (end of enhanced option list) is already handled
					case 0x01:	// enable megabyte crossing
						mb_cross = true;
						break;
					case 0x06:	// disable transparency (setting high byte of transparency, thus will never match)
						transparency |= 0x100;
						break;
					case 0x07:	// enable transparency
						transparency &= 0xFF;
						break;
					case 0x0A:
					case 0x0B:
						DEBUGDMA("DMA: per-session changing DMA revision during enhanced list %d -> %d" NL, session_revision, opt - 0x0A);
						session_revision = opt - 0x0A;
						break;
					case 0x53:	// "Shallan spiral" for the FILL command
						spiral.enabled = true;
						spiral.phase = 0;
						spiral.len = 39;
						spiral.remaining = 38;
						break;
					case 0x80:	// set MB of source
						source.mbyte = optval;
						break;
					case 0x81:	// set MB of target
						target.mbyte = optval;
						break;
					case 0x82:	// set source skip rate, fraction part
						source.step_fract = optval;
						source.ldm.skip_set = true;
						break;
					case 0x83:	// set source skip rate, integer part
						source.step_int = optval;
						source.ldm.skip_set = true;
						break;
					case 0x84:	// set target skip rate, fraction part
						target.step_fract = optval;
						target.ldm.skip_set = true;
						break;
					case 0x85:	// set target skip rate, integer part
						target.step_int = optval;
						target.ldm.skip_set = true;
						break;
					case 0x86:	// byte value to be treated as "transparent" (ie: skip writing that data), if enabled
						transparency = (transparency & 0x100) | (unsigned int)optval;
						break;
					case 0x87:	// DMA line drawing mode TARGET - X col (LSB)
						target.ldm.x_col = (target.ldm.x_col & 0xFF00U) + optval;
						break;
					case 0x88:	// DMA line drawing mode TARGET - X col (MSB)
						target.ldm.x_col = (target.ldm.x_col & 0x00FFU) + (optval << 8);
						break;
					case 0x89:	// DMA line drawing mode TARGET - Row Y col (LSB)
						target.ldm.y_col = (target.ldm.y_col & 0xFF00U) + optval;
						break;
					case 0x8A:	// DMA line drawing mode TARGET - Row Y col (MSB)
						target.ldm.y_col = (target.ldm.y_col & 0x00FFU) + (optval << 8);
						break;
					case 0x8B:	// DMA line drawing mode TARGET - Slope (LSB)
						target.ldm.slope = (target.ldm.slope & 0xFF00U) + optval;
						break;
					case 0x8C:	// DMA line drawing mode TARGET - Slope (MSB)
						target.ldm.slope = (target.ldm.slope & 0x00FFU) + (optval << 8);
						break;
					case 0x8D:	// DMA line drawing mode TARGET - Slope init value (LSB)
						target.ldm.slope_accu = (target.ldm.slope_accu & 0x1FF00U) + optval;
						break;
					case 0x8E:	// DMA line drawing mode TARGET - Slope init value (MSB)
						target.ldm.slope_accu = (target.ldm.slope_accu & 0x100FFU) + (optval << 8);
						break;
					case 0x8F:	// DMA line drawing mode TARGET - Slope type
						target.ldm.slope_type = optval;
						break;
					case 0x90:	// extra high byte of DMA length (bits 23-16) to allow to have >64K DMA
						length_byte3 = optval;
						break;
					case 0x91:	// set initial fractional part of the source
						source.addr_fract = optval;
						break;
					case 0x92:	// set initial fractional part of the target
						target.addr_fract = optval;
						break;
					case 0x97:	// DMA line drawing mode SOURCE - X col (LSB)
						source.ldm.x_col = (source.ldm.x_col & 0xFF00U) + optval;
						break;
					case 0x98:	// DMA line drawing mode SOURCE - X col (MSB)
						source.ldm.x_col = (source.ldm.x_col & 0x00FFU) + (optval << 8);
						break;
					case 0x99:	// DMA line drawing mode SOURCE - Row Y col (LSB)
						source.ldm.y_col = (source.ldm.y_col & 0xFF00U) + optval;
						break;
					case 0x9A:	// DMA line drawing mode SOURCE - Row Y col (MSB)
						source.ldm.y_col = (source.ldm.y_col & 0x00FFU) + (optval << 8);
						break;
					case 0x9B:	// DMA line drawing mode SOURCE - Slope (LSB)
						source.ldm.slope = (source.ldm.slope & 0xFF00U) + optval;
						break;
					case 0x9C:	// DMA line drawing mode SOURCE - Slope (MSB)
						source.ldm.slope = (source.ldm.slope & 0x00FFU) + (optval << 8);
						break;
					case 0x9D:	// DMA line drawing mode SOURCE - Slope init value (LSB)
						source.ldm.slope_accu = (source.ldm.slope_accu & 0x1FF00U) + optval;
						break;
					case 0x9E:	// DMA line drawing mode SOURCE - Slope init value (MSB)
						source.ldm.slope_accu = (source.ldm.slope_accu & 0x100FFU) + (optval << 8);
						break;
					case 0x9F:	// DMA line drawing mode SOURCE - Slope type
						source.ldm.slope_type = optval;
						break;
					default:
						// maybe later we should keep this quiet ...
						if ((opt & 0x80))
							DEBUGPRINT("DMA: *unknown* enhanced option: $%02X (parameter $%02X) @ PC=$%04X" NL, opt, optval, cpu65.pc);
						else
							DEBUGPRINT("DMA: *unknown* enhanced option: $%02X @ PC=$%04X" NL, opt, cpu65.pc);
						break;
				}
				if (XEMU_UNLIKELY(list_entry_pos > 255)) {
					// FIXME: current design of DMA emulation uses a blocking loop to fetch enhanced mode options
					// This is bad, if there is a very long list (which shouldn't be valid anyway though ...)
					// Thus I abort the whole DMA session in case of a problem like that.
					static bool do_warn = true;
					if (do_warn) {
						do_warn = false;
						ERROR_WINDOW("DMA: Enhanced mode DMA option list is abnormally long (%u bytes).\nAborting DMA session! Buggy software running?\nNo more reports will be produced by Xemu." NL, list_entry_pos);
					}
					in_dma = 0;
					command = -1;
					return cycles;
				}
			}
		}
		list_entry_pos = 0;
		// command == -1 signals the situation, that the (next) DMA command should be read!
		// This part is highly incorrect, ie fetching so many bytes in one step only of dma_update()
		// NOTE: in case of MEGA65: dma_read_list_next_byte() uses the "megabyte" part already (taken from reg#4, in case if that reg is written)
		command            = dma_read_list_next_byte();
		dma_op             = (enum dma_op_types)(command & 3);
		modulo.col_limit   = dma_read_list_next_byte();
		modulo.row_limit   = dma_read_list_next_byte();
		length             = modulo.col_limit | (modulo.row_limit << 8) | (length_byte3 << 16);
		source.addr        = dma_read_list_next_byte();
		filler_byte        = source.addr;					// source low byte is also the filler byte in case of FILL command
		source.addr       |=(dma_read_list_next_byte() <<  8);
		source.addr       |= dma_read_list_next_byte() << 16;
		target.addr        = dma_read_list_next_byte();
		target.addr       |= dma_read_list_next_byte() <<  8;
		target.addr       |= dma_read_list_next_byte() << 16;
		Uint8 subcommand;
		if (session_revision)	// for F018B we have an extra byte fetch here! used later in this function [making DMA list one byte longer, indeed]
			subcommand = dma_read_list_next_byte();
		else
			subcommand = 0;	// just make gcc happy not to generate warning later
		// On MEGA65, modulo is used as a fixed point arithmetic value
		modulo.value       = dma_read_list_next_byte() <<  8;
		modulo.value      |= dma_read_list_next_byte() << 16;
		if (session_revision) {
			cycles += 12;	// FIXME: correct timing?
			// F018B ("new") behaviour
			source.is_backwards = (command & 16);
			target.is_backwards = (command & 32);
			source.step = calculate_skip_rate(subcommand & 2, source.is_backwards, source.step_int, source.step_fract);
			target.step = calculate_skip_rate(subcommand & 8, target.is_backwards, target.step_int, target.step_fract);
			source.is_modulo = (subcommand & 1);
			target.is_modulo = (subcommand & 4);
		} else {
			cycles += 11;	// FIXME: correct timing?
			// F018A ("old") behaviour
			source.is_backwards = (source.addr & 0x400000);
			target.is_backwards = (target.addr & 0x400000);
			source.step = calculate_skip_rate(source.addr & 0x100000, source.is_backwards, source.step_int, source.step_fract);
			target.step = calculate_skip_rate(target.addr & 0x100000, target.is_backwards, target.step_int, target.step_fract);
			source.is_modulo = (source.addr & 0x200000);
			target.is_modulo = (target.addr & 0x200000);
		}
		// use modulo mode if:
		//   * dma_init() is used with this feature to be enabled
		//   * any of source or target has the MODulo bit set
		// FIXME: logically, in case of FILL command, source uses modulo setting does not make sense, and we don't want to use modulo length counting at all
		if (XEMU_UNLIKELY(source.is_modulo || target.is_modulo)) {
			if (modulo.enabled) {
				modulo.used = 1;
				modulo.col_counter = 0;
				modulo.row_counter = 0;
				// GUESSING/FIXME/TODO: with modulo, col/row counters = 0 means $100 for real, as with non-modulo mode counter = 0 means $10000 (16 bit counter there, 8 bit wides here!)
				if (!modulo.col_limit)
					modulo.col_limit = 0x100;
				if (!modulo.row_limit)
					modulo.row_limit = 0x100;
			} else {
				modulo.used = 0;
				DEBUGPRINT("DMA: warning, MODulo mode wanted to be used, but not enabled by you!" NL);
			}
		} else
			modulo.used = 0;
		// if modulo.used is zero, source.is_modulo and target.is_modulo is never used (but maybe for logging)
		// so commenting the part below:
#if 0
		if (!modulo.used) {
			if (source.is_modulo || target.is_modulo)
				DEBUG("DMA: denying using MODulo ..." NL);
			source.is_modulo = 0;
			target.is_modulo = 0;
		}
#endif
		// It *seems* I/O stuff is still in the place even with F018B. FIXME: is it true?
		source.also_io = (source.addr & 0x800000);
		target.also_io = (target.addr & 0x800000);
		/* -- source selection -- */
		// base selection for M65
		// M65 has an "mbyte part" register for source (and target too)
		// however, with F018B there are 3 bits over 1Mbyte as well, and it seems M65 (see VHDL code) add these together then. Interesting.
		if (session_revision)
		    source.base = ((source.mbyte << 20) + (source.addr & 0x700000)) & 0xFF00000;
		else
		    source.base = source.mbyte << 20;
		source.addr	= ((source.addr & 0x0FFFFF) << 8) + source.addr_fract;	// offset from base, for M65 this *IS* fixed point arithmetic!
		/* -- target selection -- see similar lines with comments above, for source ... */
		if (session_revision)
		    target.base = ((target.mbyte << 20) + (target.addr & 0x700000)) & 0xFF00000;
		else
		    target.base = target.mbyte << 20;
		target.addr	= ((target.addr & 0x0FFFFF) << 8) + target.addr_fract;
		/* other stuff */
		chained = (command & 4);
		// FIXME: this is a debug mesg, yeah, but with fractional step on M65, the step values needs to be interpreted with keep in mind the fixed point math ...
		DEBUG("DMA: READ COMMAND: $%07X[%s%s %d:%d] -> $%07X[%s%s %d:%d] (L=$%04X) CMD=%d (%s)" NL,
			DMA_ADDRESSING(source), source.also_io ? "I/O" : "MEM", source.is_modulo ? " MOD" : "", source.step >> 8, source.step & 0xFF,
			DMA_ADDRESSING(target), target.also_io ? "I/O" : "MEM", target.is_modulo ? " MOD" : "", target.step >> 8, target.step & 0xFF,
			length, dma_op, chained ? "CHAINED" : "LAST"
		);
		if (!length)
			length = 0x10000;			// I *think* length of zero means 64K. Probably it's not true!!
		if (in_hypervisor)
			mb_cross = false;			// Megabyte-crossing is disabled in hypervisor mode!
		copy_ahead_valid = false;
		if (source.ldm.slope_type & 0x80)
			line_drawing_start(&source.ldm);
		if (target.ldm.slope_type & 0x80)
			line_drawing_start(&target.ldm);
		if (XEMU_UNLIKELY(dma_op == MIX_OP || dma_op == SWAP_OP)) {
			// the real MEGA65 goes back to the CPU at once: no job, no chained list, and no PC adjustment with the inline lists
			DEBUGPRINT("DMA: %s is not implemented on the MEGA65, ignoring @ PC=$%04X" NL, dma_op == MIX_OP ? "MIX" : "SWAP", cpu65.pc);
			in_dma = 0;
			command = -1;
		}
		return cycles;
	}
	// We have valid command to be executed, or continue to execute
	//DEBUG("DMA: EXECUTING: command=%d length=$%04X" NL, command & 3, length);
	switch (dma_op) {
		case COPY_OP:		// COPY command (0)
			cycles = copy_ahead_valid ? 2 : 4;	// one clock to read and one to write; the first byte is read ahead
			copy_next();
			break;
		case FILL_OP:		// FILL command (3)
			fill_next();
			cycles = 1;
			break;
		default:		// MIX and SWAP never get here
			break;
	}
	// Maintain length counter or modulo-related counters (in the second case, also add modulo value if needed)
	if (XEMU_UNLIKELY(modulo.used)) {
		// modulo mode. we don't use the usual "length" but own counters.
		// but we DO reset "length" to zero if modulo transfer is done, so
		// it will be detected by the 'if' at the bottom of this huge function as the end of the DMA op
		if (modulo.col_counter == modulo.col_limit) {
			if (modulo.row_counter == modulo.row_limit) {
				length = 0;	// just to fulfill end-of-operation condition
			} else {
				// end of modulo "columns", but there are "rows" left, reset columns counter, increment row counter,
				// also add the modulo value to source and/or target channels, if the given channel is in modulo mode
				modulo.col_counter = 0;
				modulo.row_counter++;
				if (source.is_modulo)
					source.addr += modulo.value;
				if (target.is_modulo)
					target.addr += modulo.value;
			}
		} else {
			modulo.col_counter++;
		}
	} else {
		length--;	// non-MODulo mode, we simply decrement length counter ...
	}
	if (length <= 0) {			// end of DMA operation for the current DMA list entry?
		if (chained) {			// chained?
			DEBUGDMA("DMA: end of operation, but chained!" NL);
			in_dma = 0x81;	// still busy then, with also bit0 set (chained)
			// The options remain for the chained jobs, the fractional part of the addresses ($91, $92) too. Only the high byte of the length does not:
			// the VHDL has it in the counter itself, and that is zero at the end of a job.
			length_byte3 = 0;
		} else {
			DEBUGDMA("DMA: end of operation, no chained next one." NL);
			in_dma = 0;		// end of DMA command
			if (list_addr_policy == 2) {
				DEBUGDMA("DMA: adjusting CPU PC from $%04X to $%04X" NL, cpu65.pc, list_addr & 0xFFFF);
				cpu65.pc = list_addr & 0xFFFF;
			}
		}
		command = -1;	// signal for next DMA command fetch
	}
	return cycles;
}


int dma_update_multi_steps ( const int do_for_cycles )
{
	int cycles = 0;
	while (cycles <= do_for_cycles && in_dma) {
		cycles += dma_update();
	}
	return cycles;
}


void dma_init_set_rev ( const Uint8 *rom )
{
	if (!rom)
		FATAL("%s(): rom == NULL", __func__);
	rom_detect_date(rom);
	const int rom_suggested_dma_revision = (rom_date < 900000 || rom_date > 910522 || rom_is_openroms);
	if (rom_date <= 0)
		WARNING_WINDOW("ROM version cannot be detected.\nDefaulting to revision %d.\nWarning, this may cause incorrect behaviour!", rom_suggested_dma_revision);
	DEBUGPRINT("DMA: default DMA chip revision change %d -> %d based on ROM version (%d %s)" NL, default_revision, rom_suggested_dma_revision, rom_date, rom_name);
	default_revision = rom_suggested_dma_revision;
}


void dma_init ( void )
{
	modulo.enabled = 0;		// FIXME: make it configurable (real MEGA65 does not support modulo)
	default_revision = 1;	// FIXME: what should be the power-on default revision?
	DEBUGPRINT("DMA: initializing DMA engine for chip revision %d (initially, may be modified later!), modulo_support=%s." NL,
		default_revision,
		modulo.enabled ? "ENABLED" : "DISABLED"
	);
	dma_reset();
}


void dma_reset ( void )
{
	command = -1;	// no command is fetched yet
	in_dma = 0;
	source.base = 0;
	target.base = 0;
	list_addr = 0;
	with_io = 0;
	mb_cross_global = false;
}


Uint8 dma_read_reg ( int addr )
{
	Uint8 data;
	switch (addr) {
		case 0:
		case 5:
			data = list_addr & 0xFF;
			break;
		case 1:
			data = (list_addr >> 8) & 0xFF;
			break;
		case 2:
			data = with_io + ((list_addr >> 16) & 0x7F);
			break;
		case 3:
			data = (in_dma & 0xFC) | (mb_cross_global ? 2 : 0) | default_revision;	// reg_dmagic_status(7 downto 2) & reg_dmagic_no_default_mb_wrap & support_f018b
			break;
		case 4:
			data = (list_addr >> 20) & 0xFF;	// reg_dmagic_addr(27 downto 20);
			break;
		default:
			DEBUGDMA("DMA: unknown DMA register (#%d) is read @ PC = $%04X" NL, addr, cpu65.pc);
			data = 0xFF;	// FIXME: the right choice of reading "unknown" DMA register?
			break;
	}
	DEBUGDMA("DMA: register reading at addr of %d as $%02X" NL, addr, data);
	return data;
}


void dma_get_list_addr_as_bytes ( Uint8 *p )
{
	p[0] =  list_addr        & 0xFF;
	p[1] = (list_addr >>  8) & 0xFF;
	p[2] = (list_addr >> 16) & 0xFF;
	p[3] = (list_addr >> 24) & 0x0F;
}


void dma_set_list_addr_from_bytes ( const Uint8 *p )
{
	list_addr = p[0] + (p[1] << 8) + (p[2] << 16) + ((p[3] & 0x0F) << 24);
	DEBUGDMA("DMA: list address is set 'externally' to $%X" NL, list_addr);
}
