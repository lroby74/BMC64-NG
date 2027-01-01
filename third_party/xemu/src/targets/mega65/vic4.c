/* A work-in-progess MEGA65 (Commodore 65 clone origins) emulator
   Part of the Xemu project, please visit: https://github.com/lgblgblgb/xemu
   Copyright (C)2016-2026 LGB (Gábor Lénárt) <lgblgblgb@gmail.com>
   Copyright (C)2020-2022 Hernán Di Pietro <hernan.di.pietro@gmail.com>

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
#include "mega65.h"
#include "xemu/cpu65.h"
#include "vic4.h"
#include "vic4_palette.h"
#include "memory_mapper.h"
#include "hypervisor.h"
#include "configdb.h"
#include "xemu/f011_core.h"
#include "xemu/emutools_files.h"
#include "xemu/basic_text.h"
#include "io_mapper.h"


// Do not enable DAT support, MEGA65 does not implement this, I shouldn't either ... [maybe enabled in the future when/if mega65-core supports it?]
// #define ENABLE_DAT_SUPPORT


const char *iomode_names[4] = { "VIC2", "VIC3", "VIC4ETH", "VIC4" };
const Uint8 iomode_hexdigitids[4] = { 2, 3, 0xE, 4 };	// identifier of IO modes uses with %X (hex digit print format), will result "E" when IO mode is VIC4-ETH, "E" meaning "Ethernet"

// crosshair stuff seems to have an unexpected X offset on real MEGA65 ...
#define DEBUG_X_OFFSET		8

// (SDL) target texture rendering pointers
static Uint32 *pixel_start;					// points to the end and start of the buffer
static Uint32 *pixel_raster_start;				// first pixel of current raster
Uint8 vic_registers[0x80];					// VIC4 registers
static int compare_raster;					// raster compare (9 bits width) data
static int logical_raster = 0;
static int interrupt_status;					// Interrupt status of VIC
static int blink_phase = 0;					// blinking attribute helper, state.
Uint8 c128_d030_reg;						// C128-like register can be only accessed in VIC2 mode but not in others, quite special!
static Uint8 reg_d018_screen_addr = 0;				// Legacy VIC2 $D018 screen address register
static int vic_hotreg_touched = 0;				// If any "legacy" registers were touched
static int vic4_sideborder_touched = 0;				// If side-border register were touched
static int border_x_left= 0;			 		// Side border left
static int border_x_right= 0;			 		// Side border right
static int ycounter = 0;					// physical raster line (displayy of viciv.vhdl)
/* BMC64-NG (28 dicembre 2026, voce 774): where the characters are, with the same counters of viciv.vhdl. "chargen_y" is the line of pixels (0...7) of the next line which will be painted,
   "chargen_y_hold" the one of the last which has been, "chargen_y_sub" counts the raster lines of every line of pixels ($D05B); "first_card" is the first byte of the row of characters. */
static Uint8 chargen_y = 0, chargen_y_next = 0, chargen_y_hold = 0, chargen_y_sub = 0;
static bool before_chargen = true, just_before_chargen = false;	// the characters have not begun yet ($D04E), or they have ended ($D07B); they begin in the next line
static bool bump_row = false;					// the next row of characters begins after the next line
static bool vertical_border = true;				// a switch, as on the VIC-II: closed by the line of $D04A, opened by the one of $D048
static bool short_line = false;					// this row of characters has ended with $FFFF ...
static unsigned int short_line_length = 0;			// ... after so many bytes
static unsigned int first_card = 0;
static int prev_first_card = -1;
static Uint8 display_row = 0;
static int stop_chargen = 0;
static unsigned int vic4_changes = 0;				// it grows when a register which can change the picture (sprites excluded) changes
static unsigned int vic4_paint_changes = 0;			// the same, but only for the ones which the VIC-IV uses when it paints the characters into its buffer
#define display_row_count vic_registers[0x7B]
static int max_rasters = PHYSICAL_RASTERS_DEFAULT;
static int visible_area_height = SCREEN_HEIGHT_VISIBLE_DEFAULT;
static int vicii_first_raster = 7;				// Default for NTSC
static Uint8 *bitplane_bank_p = main_ram;
static Uint8 *bitplane_p[8];
static Uint32 red_colour, black_colour;				// used by "drive LED", and crosshair (only the red) for debug pixel read
static unsigned int debug_x, debug_y, debug_x_real;		// the crosshair debug coordinates
static unsigned int debug_x_crosshair, debug_y_crosshair;
static Uint8 vic_pixel_readback_result[4];
static Uint8 bug_compat_vic_iii_d016_delta = 2;
static bool  bug_compat_char_attr = true;

// --- these things are altered by vic4_open_frame_access() ONLY at every fame ONLY based on PAL or NTSC selection
Uint8 videostd_id = 0xFF;			// 0=PAL, 1=NTSC [give some insane value by default to force the change at the fist frame after starting Xemu]
const char *videostd_name = "<UNDEF>";		// PAL or NTSC, however initially is not yet set
int videostd_frametime = NTSC_FRAME_TIME;	// time in microseconds for a frame to produce
float videostd_1mhz_cycles_per_scanline = 32.0;	// have some value to jumpstart emulation, it will be overriden sooner or later XXX FIXME: why it does not work with zero value when it's overriden anyway?!
int videostd_changed = 0;
static const char NTSC_STD_NAME[] = "NTSC";
static const char PAL_STD_NAME[] = "PAL";
int vic_readjust_sdl_viewport = 0;
int vic4_disallow_videostd_change = 0;		// Disallows programs to change video std via register D06F, bit 7 (emulator internally writing that bit still can change video std though!)
int vic4_registered_screenshot_request = 0;
unsigned int vic_frame_counter, vic_frame_counter_since_boot;
double cia_ticks_per_scanline;
int vic4_badlines = 0;				// BMC64-NG (28 dicembre 2026, voce 773): how many rows of characters the VIC-IV has begun to fetch: each of them stops the slow CPU for a while


// VIC4 Modeline Parameters
// ----------------------------------------------------
// BMC64-NG (28 dicembre 2026, voce 774): as in viciv.vhdl, a display of 603 lines in PAL and of 506 in NTSC, 400 of them for the text; the last raster of the VIC-II is the one of $D06F bits 6 and 7
#define TEXT_HEIGHT			400
#define SINGLE_TOP_BORDER		(((vic_registers[0x6F] & 0x80) ? 506 - TEXT_HEIGHT : 603 - TEXT_HEIGHT) >> 1)
#define VICII_LAST_RASTER		(((vic_registers[0x6F] >> 6) == 1 || (vic_registers[0x6F] >> 6) == 2) ? 262 : 312)
// TODO: move as many things as possible from vic4.h to here which is only used by vic4.c, to avoid confusion ...


static const Uint8 reverse_byte_table[] = {
	0x00, 0x80, 0x40, 0xc0, 0x20, 0xa0, 0x60, 0xe0,	//0
	0x10, 0x90, 0x50, 0xd0, 0x30, 0xb0, 0x70, 0xf0,	//8
	0x08, 0x88, 0x48, 0xc8, 0x28, 0xa8, 0x68, 0xe8,	//16
	0x18, 0x98, 0x58, 0xd8, 0x38, 0xb8, 0x78, 0xf8,	//24
	0x04, 0x84, 0x44, 0xc4, 0x24, 0xa4, 0x64, 0xe4,	//32
	0x14, 0x94, 0x54, 0xd4, 0x34, 0xb4, 0x74, 0xf4,	//40
	0x0c, 0x8c, 0x4c, 0xcc, 0x2c, 0xac, 0x6c, 0xec,	//48
	0x1c, 0x9c, 0x5c, 0xdc, 0x3c, 0xbc, 0x7c, 0xfc,	//56
	0x02, 0x82, 0x42, 0xc2, 0x22, 0xa2, 0x62, 0xe2,	//64
	0x12, 0x92, 0x52, 0xd2, 0x32, 0xb2, 0x72, 0xf2,	//72
	0x0a, 0x8a, 0x4a, 0xca, 0x2a, 0xaa, 0x6a, 0xea,	//80
	0x1a, 0x9a, 0x5a, 0xda, 0x3a, 0xba, 0x7a, 0xfa,	//88
	0x06, 0x86, 0x46, 0xc6, 0x26, 0xa6, 0x66, 0xe6,	//96
	0x16, 0x96, 0x56, 0xd6, 0x36, 0xb6, 0x76, 0xf6,	//104
	0x0e, 0x8e, 0x4e, 0xce, 0x2e, 0xae, 0x6e, 0xee,	//112
	0x1e, 0x9e, 0x5e, 0xde, 0x3e, 0xbe, 0x7e, 0xfe,	//120
	0x01, 0x81, 0x41, 0xc1, 0x21, 0xa1, 0x61, 0xe1,	//128
	0x11, 0x91, 0x51, 0xd1, 0x31, 0xb1, 0x71, 0xf1,
	0x09, 0x89, 0x49, 0xc9, 0x29, 0xa9, 0x69, 0xe9,
	0x19, 0x99, 0x59, 0xd9, 0x39, 0xb9, 0x79, 0xf9,
	0x05, 0x85, 0x45, 0xc5, 0x25, 0xa5, 0x65, 0xe5,
	0x15, 0x95, 0x55, 0xd5, 0x35, 0xb5, 0x75, 0xf5,
	0x0d, 0x8d, 0x4d, 0xcd, 0x2d, 0xad, 0x6d, 0xed,
	0x1d, 0x9d, 0x5d, 0xdd, 0x3d, 0xbd, 0x7d, 0xfd,
	0x03, 0x83, 0x43, 0xc3, 0x23, 0xa3, 0x63, 0xe3,
	0x13, 0x93, 0x53, 0xd3, 0x33, 0xb3, 0x73, 0xf3,
	0x0b, 0x8b, 0x4b, 0xcb, 0x2b, 0xab, 0x6b, 0xeb,
	0x1b, 0x9b, 0x5b, 0xdb, 0x3b, 0xbb, 0x7b, 0xfb,
	0x07, 0x87, 0x47, 0xc7, 0x27, 0xa7, 0x67, 0xe7,
	0x17, 0x97, 0x57, 0xd7, 0x37, 0xb7, 0x77, 0xf7,
	0x0f, 0x8f, 0x4f, 0xcf, 0x2f, 0xaf, 0x6f, 0xef,
	0x1f, 0x9f, 0x5f, 0xdf, 0x3f, 0xbf, 0x7f, 0xff,
};


/* BMC64-NG (28 dicembre 2026, voce 773): THE RASTER OF THE VIC-II ($D011, $D012 and the raster interrupt) STARTS FROM THE FIRST RASTER OF $D06F, which is 7 in NTSC (viciv.vhdl), and stops at the last
   one of the standard. Xemu always started from 0: in NTSC every raster was seven lines away from its place (and the sprites needed a "bug" of 7 lines to be where they had to). */
/* (voce 774) The raster as the VIC-IV counts it is one more than the one which is read, because the picture comes out one line later: "enable_raster_delay", $D05D.6, set after a reset. */
static inline int vic2_line_counter ( void )
{
	const int line = vicii_first_raster + ((ycounter + 1) >> 1), last = VICII_LAST_RASTER;
	return line > last ? last : line;
}


static inline int get_logical_raster ( void )
{
	const int line = vic2_line_counter();
	if (!(vic_registers[0x5D] & 0x40))
		return line;
	return line ? line - 1 : VICII_LAST_RASTER;
}


static inline void vic4_reset_display_counters ( void )
{
	ycounter = 0;
	chargen_y_sub = 0;
	first_card = 0;
	display_row = 0;
	logical_raster = get_logical_raster();
}


static void vic4_reset_picture ( void );
static void vic4_vertical_events ( void );
static Uint8 videostd_written = 0;	// (voce 774) bit 7 of the last write of $D06F: it can be the other video standard, if the one of the machine cannot change


void vic_reset ( void )
{
	vic_frame_counter = 0;
	vic_frame_counter_since_boot = 0;
	memory_set_io_mode(VIC2_IOMODE);
	interrupt_status = 0;
	compare_raster = 0;
	vic_hotreg_touched = 0;
	vic4_reset_picture();
	vic4_sideborder_touched = 0;
	vic_registers[0x5D] |= 0x80;	// set hotregs by default
	// *** Just a check to try all possible regs (in VIC2,VIC3 and VIC4 modes), it should not panic ...
	// It may also sets/initializes some internal variables sets by register writes, which would cause a crash on screen rendering without prior setup!
	for (int i = 0; i < 0x140; i++) {
		vic_write_reg(i, 0);
		(void)vic_read_reg(i);
	}
	vic_registers[0x5D] |= 0x80;	// set hotregs by default (again)
	// to deactivate the pixel readback crosshair by default, ie X/Y pos that never meet
	debug_x = 0x3FFE;	// %11111111111110 (according to VHDL)
	debug_x_real = debug_x;
	debug_y = 0x0FFE;	//   %111111111110 (-- "" --)
	debug_x_crosshair = TEXTURE_WIDTH;	// signal invalid
	// turn off possible remained sprite collision info
	vic_registers[0x1E] = 0;
	vic_registers[0x1F] = 0;
	vic_write_reg(0x56, 0x15);	// VHDL init value for "sprite_extended_height_size" signal
	vic_write_reg(0x5B, 0x01);	// VHDL init value for "chargen_y_scale" signal
	vic_write_reg(0x73, 0x11);	// VHDL init value for "vicii_ycounter_scale_minus_zero" signal (unknown for the reg_alpha_Delay part ...)
	vic_write_reg(0x75, 0x80);	// VHDL init value for "sprite_alpha_blend_value"
	/* BMC64-NG (28 dicembre 2026, voce 774): the others which have a value after a reset in viciv.vhdl (and which not every start-up code writes) */
	vic_write_reg(0x51, 0x80);	// no_raster_buffer_delay
	vic_write_reg(0x5A, 0x78);	// chargen_x_scale
	vic_write_reg(0x5C, 0x50);	// single_side_border
	vic_write_reg(0x5D, 0xC0);	// hot registers, enable_raster_delay
	vic_write_reg(0x7A, 0x88);	// vicii_is_raster_source, sprite_continuous_pointer_monitoring
	vic_write_reg(0x7C, 0xD0);	// it seems $D07C is initialized to $D0 (and then ROM to set lower bits to '2') on real MEGA65 by unknown mechanism. Let's do it here as a workaround
	/* ... and if the machine stays in NTSC (the zeros above have not changed it), its first raster and the place of the sprites */
	if (vic_registers[0x6F] & 0x80) {
		vic_registers[0x6F] |= 7;
		REG_SPRITE_Y_ADJUST = 24;
	}
	videostd_written = vic_registers[0x6F] & 0x80;
	vic4_reset_display_counters();
	SET_PHYSICAL_RASTER(0);
}


void vic_init ( void )
{
	vic_pixel_readback_result[0] = 0;	// "hyperram access count" or what, not so much emulated
	// Needed to render "drive LED" feature + debug pixel-read back crosshair (only the red colour)
	red_colour   = SDL_MapRGBA(sdl_pix_fmt, 0xFF, 0x00, 0x00, 0xFF);
	black_colour = SDL_MapRGBA(sdl_pix_fmt, 0x00, 0x00, 0x00, 0xFF);
	// Init VIC4 stuffs
	vic4_init_palette();
	vic_reset();
	c128_d030_reg = 0;	// make sure to set it to zero, FIXME: should we move this into vic_reset() which is also called from vic_init() but then would function only calling reset as well?!
	machine_set_speed(0);
	vic4_reset_display_counters();
	DEBUG("VIC4: has been initialized." NL);
}


// Pair of vic4_open_frame_access() and the place when screen is updated at SDL level, finally.
// Do NOT call this function from vic4.c! It must be used by the emulator's main loop!
void vic4_close_frame_access ( void )
{
	DEBUG("FRAME CLOSED" NL);
	if (debug_x_crosshair < TEXTURE_WIDTH) {
		Uint32 *p = xemu_frame_pixel_access_p + TEXTURE_WIDTH * debug_y_crosshair;
		for (int a = 0; a < TEXTURE_WIDTH; a++)
			*p++ = red_colour;
		p = xemu_frame_pixel_access_p + debug_x_crosshair;
		for (int a = 0; a < max_rasters; a++) {
			*p = red_colour;
			p+= TEXTURE_WIDTH;
		}
		debug_x_crosshair = TEXTURE_WIDTH;
	}
#ifdef	XEMU_FILES_SCREENSHOT_SUPPORT
	// Screenshot
	if (XEMU_UNLIKELY(vic4_registered_screenshot_request)) {
		unsigned int x1, y1, w, h;
		if (configdb.screenshot_and_exit) {
			// if it's "screenshot on exit" then we want the full NTSC/PAL frame (not the cropped viewport only)
			x1 = 0;
			y1 = 0;
			w  = TEXTURE_WIDTH;
			h  = max_rasters + 1;
		} else {
			// This function returns the viewport as "bounding box" ...
			xemu_get_viewport(&x1, &y1, &w, &h);
			// ... let's calculate the width/height instead
			w = w - x1 + 1;
			h = h - y1 + 1;
		}
		vic4_registered_screenshot_request = 0;
		if (!xemu_screenshot_png(
			NULL, configdb.screenshot_and_exit,
			1, 1,		// no ratio/zoom correction is applied
			pixel_start + y1 * TEXTURE_WIDTH + x1,	// pixel pointer corresponding to the top left corner of the viewport
			w,		// width of the viewport
			h,		// height of the viewport
			TEXTURE_WIDTH	// full width (ie, width of the texture)
		)) {
			const char *p = strrchr(xemu_screenshot_full_path, DIRSEP_CHR);
			if (p)
				OSD(-1, -1, "%s", p + 1);
		}
	}
#endif
	// Render "drive LED" if it was requested at all
	if (configdb.show_drive_led && fdc_get_led_state(16)) {
		unsigned int x_origin, y_origin;	// top right corner of the viewport
		xemu_get_viewport(NULL, &y_origin, &x_origin, NULL);
		for (unsigned int y = 0; y < 8; y++)
			for (unsigned int x = 0; x < 8; x++)
				*(pixel_start + x_origin - 10 + x + (y + 2 + y_origin) * (TEXTURE_WIDTH)) = (x > 1 && x < 7 && y > 1 && y < 7) ? red_colour : black_colour;
	}
	// FINALLY ....
	xemu_update_screen();
	vic_frame_counter++;
	vic_frame_counter_since_boot++;
}


// This is a hack! Should be only used, if hyppo-free RESET is done, otherwise normally HYPPO+ROM should do these kind of things.
void vic4_default_rom_register_values ( void )
{
	static const Uint8 vals[] = {
		// 0    1    2    3    4    5    6    7    8    9    A    B    C    D    E    F
		0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,	// 0X
		0x00,0x1B,0xFF,0x00,0x00,0x00,0xC9,0x00,0x24,0xE1,0x01,0x00,0x00,0x00,0x00,0x00,	// 1X
		0x06,0x06,0x01,0x02,0x03,0x01,0x02,0x01,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x53,	// 2X
		0x64,0xE0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,	// 3X
		0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x68,0x00,0xF8,0x01,0x50,0x00,0x68,0x00,	// 4X
		0x00,0x81,0x00,0x00,0x40,0x00,0x15,0x00,0x50,0x00,0x78,0x01,0x50,0xC0,0x50,0x00,	// 5X
		0x00,0x08,0x00,0x00,0x00,0x00,0x00,0x1F,0x00,0x10,0x00,0x00,0xF8,0x0F,0x00,0x00,	// 6X
		0xFF,0x00,0x00,0x11,0x00,0x80,0x00,0x00,0x00,0xFF,0x88,0x18,0xD2,0x00,0x00,0x7F		// 7X
	};
	for (int i = sizeof(vals) - 1; i >= 0; i--)
		if (i != 0x2F)
			vic_write_reg(i, vals[i]);
}


void vic4_freerun_until_frame_close ( void )
{
	if (!ycounter) {
		DEBUGPRINT("VIC4: forced open frame" NL);
		vic4_open_frame_access();
	}
	for (int scanlines = 0;;) {
		scanlines++;
		if (vic4_render_scanline()) {
			vic4_close_frame_access();
			DEBUGPRINT("VIC4: %d forced scanline updates to reach end of frame" NL, scanlines);
			break;
		}
	}
}


// The hardware allows a sideborder value of 16383 as a remnant of old MEGA65 design.
// In practical terms, any sideborder exceeding display_width / 2 will cover the entire
// character generator (effective 400 since since dw is fixed to 800px wide). Since our
// scanline renderer takes borders into account and any bizarre value will crash emulator
// due to offlimits pixel buffer access, we clamp the maximum practical sideborder value
// to TEXTURE_WIDTH/2, even when program code can set any of the 13-bit value range through
// the $D05C/$D05D registers.
static inline unsigned int vic4_single_side_border_clamped( void )
{
	return (SINGLE_SIDE_BORDER > (TEXTURE_WIDTH / 2)) ? (TEXTURE_WIDTH / 2) : SINGLE_SIDE_BORDER;
}


/* BMC64-NG (28 dicembre 2026, voce 774): the borders of viciv.vhdl: the right one begins at 800 - side, the lower one 400 lines after the upper one; 7 pixels (of 40 columns) less on the left and 9 on
   the right with 38 columns, 8 lines less above and below with 24 rows. */
static void vic4_update_sideborder_dimensions ( void )
{
	border_x_left  = FRAME_H_FRONT + vic4_single_side_border_clamped() + (REG_CSEL ? 0 : 14);
	border_x_right = FRAME_H_FRONT + TEXTURE_WIDTH - vic4_single_side_border_clamped() - (REG_CSEL ? 0 : 18);
	vic4_changes++;
	DEBUG("VIC4: set border left=%d, right=%d, textxpos=%d" NL, border_x_left, border_x_right, CHARGEN_X_START);
}


static void vic4_update_vertical_borders ( void )
{
	const int top = RASTER_CORRECTION + SINGLE_TOP_BORDER - 2 * (vic_registers[0x6F] & 0x3F), less = REG_RSEL ? 0 : 8;
	SET_CHARGEN_X_START(FRAME_H_FRONT + SINGLE_SIDE_BORDER + 2 * REG_VIC2_XSCROLL - (REG_H640 ? bug_compat_vic_iii_d016_delta : 0));
	SET_BORDER_Y_TOP(top + less);
	SET_BORDER_Y_BOTTOM(top + TEXT_HEIGHT - less);
	SET_CHARGEN_Y_START(top - 6 + 2 * REG_VIC2_YSCROLL);
	display_row_count = REG_V400 ? 49 : 24;
	REG_CHRYSCL = REG_V400 ? 0 : 1;
	vic4_changes++;
	DEBUG("VIC4: set border top=%d, bottom=%d, textypos=%d, display_row_count=%d vic_ii_first_raster=%d REG_V400=%d" NL, BORDER_Y_TOP, BORDER_Y_BOTTOM,
		CHARGEN_Y_START, display_row_count, vicii_first_raster, REG_V400);
}


// Called from set_hw_errata_level() in io_mapper.c
void  vic4_set_errata_level ( const Uint8 level )
{
	static Uint8 old_bug_compat_vic_iii_d016_delta = 2;
	bug_compat_vic_iii_d016_delta = level > 0 ? 0 : 2;	// if level > 0, no delta, if level == 0 then delta = 2 (VIC-III/C65 "buggy" default)
	bug_compat_char_attr = level > 1 ? false : true;
	DEBUGPRINT("VIC: errata level is set %u: d016_delta=%u, char_attr_buggy=%u" NL, level, bug_compat_vic_iii_d016_delta, bug_compat_char_attr);
	if (bug_compat_vic_iii_d016_delta != old_bug_compat_vic_iii_d016_delta) {
		old_bug_compat_vic_iii_d016_delta = bug_compat_vic_iii_d016_delta;
		if (REG_HOTREG)
			vic4_update_vertical_borders();	// so "bug_compat_vic_iii_d016_delta" will have effect ... However maybe this is FIXME in case of hot-register issue (?)
	}
}


static void vic4_interpret_legacy_mode_registers ( void )
{
	// See https://github.com/MEGA65/mega65-core/blob/257d78aa6a21638cb0120fd34bc0e6ab11adfd7c/src/vhdl/viciv.vhdl#L1277
	vic4_update_sideborder_dimensions();
	vic4_update_vertical_borders();
	vic4_paint_changes++;

	Uint8 width = REG_H640 ? 80 : 40;

	// Set all 10 bits of ChrCount
	vic_registers[0x5e] = width;
	vic_registers[0x63] &= 0xCF; // clearing bits 4 and 5, being MSB of CHRCOUNT

	SET_LINESTEP_BYTES(width);	// * (REG_16BITCHARSET ? 2 : 1));

	REG_SCRNPTR_B0 = 0;
	REG_SCRNPTR_B1 &= 0xC0;
	REG_SCRNPTR_B1 |= REG_H640 ? ((reg_d018_screen_addr & 14) << 2) : (reg_d018_screen_addr << 2);
	REG_SCRNPTR_B2 = 0;
	vic_registers[0x63] &= 0b11110000;	// clear VIC4 precise screen addr bits 31-24 (from post bits 3-0) as it does not make sense; MEGA65 does not have enough fast RAM to use it

	REG_SPRPTR_B0 = 0xF8;
	REG_SPRPTR_B1 = (reg_d018_screen_addr << 2) | 0x3;
	if (REG_H640 | REG_V400)
		REG_SPRPTR_B1 |= 4;
	vic_registers[0x6E] = 0;		// BMC64-NG (voce 774): viciv.vhdl, bits 27-16: the 16 bit pointers (bit 7) go off too

	REG_SPRPTR_B1  = (~last_dd00_bits << 6) | (REG_SPRPTR_B1 & 0x3F);
	REG_SCRNPTR_B1 = (~last_dd00_bits << 6) | (REG_SCRNPTR_B1 & 0x3F);
	REG_CHARPTR_B1 = (~last_dd00_bits << 6) | (REG_CHARPTR_B1 & 0x3F);

	SET_COLORRAM_BASE(0);
	DEBUG("VIC4: 16bit=%d, chrcount=%d, linestep=%d bytes, charxscale=%d, ras_src=%d "
		"screen_ram=$%06x, charset/bitmap=$%06x, sprite=$%06x" NL,
		REG_16BITCHARSET, REG_CHRCOUNT, LINESTEP_BYTES, REG_CHARXSCALE,
		REG_FNRST, SCREEN_ADDR, CHARSET_ADDR, SPRITE_POINTER_ADDR);
}


// Must be called before using the texture at all, otherwise crash will happen, or nothing at all.
// Access must be closed with vic4_close_frame_access().
// Do NOT call this function from vic4.c! It must be used by the emulator's main loop!
static void shown_picture_is_gone ( void );
void vic4_open_frame_access ( void )
{
	int tail_sdl;
	pixel_start = xemu_start_pixel_buffer_access(&tail_sdl);
	shown_picture_is_gone();
	if (XEMU_UNLIKELY(tail_sdl))
		FATAL("tail_sdl is not zero!");
	// Now check the video mode: NTSC or PAL
	// Though it can be changed any time, this kind of information really only can be applied
	// at frame level. Thus we check here, if during the previous frame there was change
	// and apply the video mode set for our just started new frame.
	const Uint8 new_mode = !!(vic_registers[0x6F] & 0x80);
	if (XEMU_UNLIKELY(new_mode != videostd_id)) {
		// We have video mode change!
		if (videostd_id > 1)			// (voce 774) the power on: after that it is the write of $D06F which does this
			REG_SPRITE_Y_ADJUST = new_mode ? 24 : 0;
		videostd_id = new_mode;
		// signal that video standard has been changed, it's handled in the main emulation stuff then (reacted with recalculated timing change, and such)
		// ... including the task of resetting this signal variable!
		videostd_changed = 1;
		const char *new_name;
		if (videostd_id) {
			// --- NTSC ---
			new_name = NTSC_STD_NAME;
			videostd_frametime = NTSC_FRAME_TIME;
			videostd_1mhz_cycles_per_scanline = 1000000.0 / (float)(NTSC_LINE_FREQ);
			max_rasters = PHYSICAL_RASTERS_NTSC;
			visible_area_height = SCREEN_HEIGHT_VISIBLE_NTSC;
			vicii_first_raster = 7;
			cia_ticks_per_scanline = 65.0 / 2.0;	// BMC64-NG (voce 773): frame_generator.vhdl, 65 clocks for two physical raster lines (it was 16568 for a frame, 3% less)
		} else {
			// --- PAL ---
			new_name = PAL_STD_NAME;
			videostd_frametime = PAL_FRAME_TIME;
			videostd_1mhz_cycles_per_scanline = 1000000.0 / (float)(PAL_LINE_FREQ);
			max_rasters = PHYSICAL_RASTERS_PAL;
			visible_area_height = SCREEN_HEIGHT_VISIBLE_PAL;
			vicii_first_raster = 0;
			cia_ticks_per_scanline = 63.0 / 2.0;	// (voce 773) 63 clocks for two physical raster lines, 19656 for a frame
		}
		DEBUGPRINT("VIC4: switching video standard from %s to %s (1MHz line cycle count is %f, CIA ticks per scanline is %f, frame time is %dusec, max raster is %d, visible area height is %d)" NL,
			videostd_name, new_name, videostd_1mhz_cycles_per_scanline, cia_ticks_per_scanline, videostd_frametime, max_rasters, visible_area_height
		);
		videostd_name = new_name;
		vic_readjust_sdl_viewport = 1;
		vicii_first_raster = vic_registers[0x6F] & 0x3F;
		if (!in_hypervisor) {
			// FIXME: later it can be a problem that a very brief transition to hypervisor mode and back (ie a quick trap) may be triggered within a single frame without
			// ever hitting this point (?!)
			vic4_update_sideborder_dimensions();
			vic4_update_vertical_borders();
		}
	}
	vicii_first_raster = vic_registers[0x6F] & 0x3F;	// (voce 773) at every frame: a program can change it without changing the standard
	logical_raster = get_logical_raster();
	// handle this via vic_readjust_sdl_viewport variable (not directly above) so external stuff (like UI) can also
	// force to adjust viewport, not just the PAL/NTSC change itself (ie: fullborder/clipped border change)
	if (XEMU_UNLIKELY(vic_readjust_sdl_viewport)) {
		vic_readjust_sdl_viewport = 0;
		if (configdb.fullborders)	// XXX FIXME what should be the correct values for full borders and without that?!
			xemu_set_viewport(0, 0, TEXTURE_WIDTH - 1, max_rasters - 1, XEMU_VIEWPORT_ADJUST_LOGICAL_SIZE);
		else
			xemu_set_viewport(48, 0, TEXTURE_WIDTH - 48, visible_area_height - 1, XEMU_VIEWPORT_ADJUST_LOGICAL_SIZE);
	}
}


/* BMC64-NG (28 dicembre 2026, voce 774): $DD00 has changed the 16K bank. viciv.vhdl ("last_dd00_bits"): it is the same as writing one of the hot registers. */
void vic4_bank_changed ( void )
{
	vic_hotreg_touched = 1;
	if (REG_HOTREG) {
		vic4_interpret_legacy_mode_registers();
		vic4_sideborder_touched = 0;
		vic_hotreg_touched = 0;
	}
}


// This works even if vic4_disallow_videostd_change is true!
void vic4_set_videostd ( const int mode, const char *comment )
{
	// other values are ignored, since the caller may have the policy that -1 means leave it as it was, etc
	if (mode == 0 || mode == 1) {
		if ((vic_registers[0x6F] >> 7) != mode) {
			vic_registers[0x6F] = (vic_registers[0x6F] & 0x40) | (mode ? 0x87 : 0x00);	// (voce 773) with the first raster of that standard, as in the VHDL
			REG_SPRITE_Y_ADJUST = mode ? 24 : 0;						// (voce 774) ... and where the sprites are: after a reset in NTSC they were 24 lines lower
			videostd_written = vic_registers[0x6F] & 0x80;
		}
		DEBUGPRINT("VIC4: setting %s mode (%s)" NL, mode ? "NTSC" : "PAL", comment ? comment : EMPTY_STR);
	}
}


static void interrupt_checker ( void )
{
	int vic_irq_old = cpu65.irqLevel & 2;
	int vic_irq_new;
	if ((interrupt_status & vic_registers[0x1A])) {
		interrupt_status |= 128;
		vic_irq_new = 2;
	} else {
		interrupt_status &= 127;
		vic_irq_new = 0;
	}
	if (vic_irq_old != vic_irq_new) {
		DEBUG("VIC4: interrupt change %s -> %s" NL, vic_irq_old ? "active" : "inactive", vic_irq_new ? "active" : "inactive");
		if (vic_irq_new)
			cpu65.irqLevel |= 2;
		else
			cpu65.irqLevel &= ~2;
	}
}


#ifdef ENABLE_DAT_SUPPORT
// FIXME: preliminary DAT support. For real, these should be mostly calculated at writing
// DAT X/Y registers, bitplane selection registers etc (also true for the actual renderer!),
// would give much better emulator performace. Though for now, that's a naive preliminary
// way to support DAT at all!
static XEMU_INLINE Uint8 *get_dat_addr ( unsigned int bpn )
{
	unsigned int x = vic_registers[0x3C];
	unsigned int y = vic_registers[0x3D] + ((x << 1) & 0x100);
	unsigned int h640 = (vic_registers[0x31] & 128);
	unsigned int and_mask, bit_shifter;
	x &= 0x7F;
	//DEBUGPRINT("VIC4: DAT: accessing DAT for bitplane #%u at X,Y of %u,%u in H%u mode" NL, bpn, x, y, h640 ? 640 : 320);
	// In V400 modes, odd/even scanlines should be considered as well!
	if (REG_V400) {
		if ((y & 1)) {
			and_mask = h640 ? 12 << 4 : 14 << 4;
			bit_shifter = 12 - 4;
		} else {
			and_mask = h640 ? 12      : 14     ;
			bit_shifter = 12;
		}
		y >>= 1;
	} else {
		and_mask = h640 ? 12 : 14;
		bit_shifter = 12;
	}
	return
		bitplane_bank_p +						// MEGA65 feature to support relocatable bitplane bank by the DAT! (this is a pointer, not an integer!)
		((vic_registers[0x33 + bpn] & and_mask) << bit_shifter) +	// bitplane address
		((bpn & 1) ? 0x10000 : 0) +					// odd/even bitplane selection
		(((y >> 3) * (h640 ? 640 : 320)) + (x << 3) + (y & 7))		// position within the bitplane given by the X/Y info
	;
}
#endif


/* DESIGN of vic_read_reg() and vic_write_reg() functions:
   addr = 00-7F, VIC4 registers 00-7F (ALWAYS, regardless of current I/O mode!)
   addr = 80-FF, VIC3 registers 00-7F (ALWAYS, regardless of current I/O mode!) [though for VIC3, many registers are ignored after the last one]
   addr = 100-13F, VIC2 registers 00-3F (ALWAYS, regardless of current I/O mode!)
   NOTES:
	* on a real VIC2 last used register is $2E. However we need the KEY register ($2F) and the C128-style 2MHz mode ($30) on MEGA65 too.
	* ALL cases must be handled!! from 000-13F for both of reading/writing funcs, otherwise Xemu will panic! this is a safety stuff
	* on write, later an MEGA65-alike solution is needed: ie "hot registers" for VIC2,VIC3 also writes VIC4 specific registers then
	* currently MANY things are not handled, it will be the task of "move to VIC4 internals" project ...
	* the purpose of ugly "tons of case" implementation that it should compile into a simple jump-table, which cannot be done faster too much ...
	* do not confuse these "vic reg mode" ranges with the vic_iomode variable, not so much direct connection between them! vic_iomode referred
	  for the I/O mode used on the "classic $D000 area" and DMA I/O access only
*/

static const char vic_registers_internal_mode_names[] = {'4', '3', '2'};

#define CASE_VIC_2(n)	case n+0x100
#define CASE_VIC_3(n)	case n+0x080
#define CASE_VIC_4(n)	case n
#define CASE_VIC_ALL(n)	CASE_VIC_2(n): CASE_VIC_3(n): CASE_VIC_4(n)
#define CASE_VIC_3_4(n)	CASE_VIC_3(n): CASE_VIC_4(n)


/* - If HOTREG register is enabled, VIC4 will trigger recalculation of border and such on next raster,
     on any "legacy" register write. For the VIC4 such "hot" registers are:

	  -- @IO:C64 $D011 VIC2 control register
	  -- @IO:C64 $D016 VIC2 control register
	  -- @IO:C64 $D018 VIC2 RAM addresses
	  -- @IO:C65 $D031 VIC3 Control Register B
*/
void vic_write_reg ( unsigned int addr, Uint8 data )
{
#if 0
	// Used during testing
	if (addr == 0x56)
		DEBUGPRINT("TEST: writing $D0%02X with data $%02X at PC $%04X in hypervisor_mode=%d and IO_mode=%X" NL, (addr & 0x7F), data, cpu65.old_pc, (int)in_hypervisor, iomode_hexdigitids[io_mode]);
#endif
	//DEBUGPRINT("VIC4: write VIC%c reg $%02X (internally $%03X) with data $%02X" NL, XEMU_LIKELY(addr < 0x180) ? vic_registers_internal_mode_names[addr >> 7] : '?', addr & 0x7F, addr, data);
	// IMPORTANT NOTE: writing of vic_registers[] happens only *AFTER* this switch/case construct! This means if you need to do this before, you must do it manually at the right "case"!!!!
	// if you do so, you can even use "return" instead of "break" to save the then-redundant write of the register
	/* BMC64-NG (28 dicembre 2026, voce 774): the picture of a raster line is copied from the one before only if nothing has changed: every register counts but the ones of the sprites, which are drawn
	   in every line ($D000-$D010, $D015, $D017, $D019-$D01F, $D025-$D02F, $D055-$D057, $D05F, $D06B-$D06E, $D072, $D074-$D079) and the raster to compare. */
	static const Uint32 not_in_the_picture[4] = { 0xFEA5FFFFU, 0x0000FFE0U, 0x80E00000U, 0x03F47800U };
	/* ... and these are the ones of the characters: $D011, $D016, $D018, $D021-$D024, $D031, $D051, $D053, $D054, $D058, $D059, $D05B, $D05D, $D05E, $D060-$D06A, $D07A, $D07C */
	static const Uint32 of_the_characters[4] = { 0x01420000U, 0x0002001EU, 0x6B1A0000U, 0x140007FFU };
	if (vic_registers[addr & 0x7F] != data) {
		if (!(not_in_the_picture[(addr >> 5) & 3] & (1U << (addr & 31))))
			vic4_changes++;
		if (of_the_characters[(addr >> 5) & 3] & (1U << (addr & 31)))
			vic4_paint_changes++;
	}
	switch (addr) {
		CASE_VIC_ALL(0x00): CASE_VIC_ALL(0x01): CASE_VIC_ALL(0x02): CASE_VIC_ALL(0x03): CASE_VIC_ALL(0x04): CASE_VIC_ALL(0x05): CASE_VIC_ALL(0x06): CASE_VIC_ALL(0x07):
		CASE_VIC_ALL(0x08): CASE_VIC_ALL(0x09): CASE_VIC_ALL(0x0A): CASE_VIC_ALL(0x0B): CASE_VIC_ALL(0x0C): CASE_VIC_ALL(0x0D): CASE_VIC_ALL(0x0E): CASE_VIC_ALL(0x0F):
		CASE_VIC_ALL(0x10):
			break;		// Sprite coordinates: simple write the VIC reg in all I/O modes.
		CASE_VIC_ALL(0x11):
			vic_hotreg_touched = 1;		// BMC64-NG (voce 774): with the same value too (viciv.vhdl)
			compare_raster = (compare_raster & 0xFF) | ((data & 0x80) << 1);
			vic_registers[0x7A] |= 0x80;	// ... and the raster to compare is one of the VIC-II again
			DEBUG("VIC4: compare raster is now %d" NL, compare_raster);
			break;
		CASE_VIC_ALL(0x12):
			compare_raster = (compare_raster & 0xFF00) | data;
			vic_registers[0x7A] |= 0x80;	// (voce 774)
			DEBUG("VIC4: compare raster is now %d" NL, compare_raster);
			break;
		CASE_VIC_ALL(0x13): CASE_VIC_ALL(0x14):
			return;		// FIXME: writing light-pen registers?????
		CASE_VIC_ALL(0x15):	// sprite enabled
			break;
		CASE_VIC_ALL(0x16):	// control-reg#2, we allow write even if non-used bits here
			vic_hotreg_touched = 1;
			break;
		CASE_VIC_ALL(0x17):	// sprite-Y expansion
			break;
		CASE_VIC_ALL(0x18):	// memory pointers.
			// (See vic4_interpret_legacy_mode_registers () for later REG_SCRNPTR_ adjustments)
			// Reads are mapped to extended registers.
			// So we just store the D018 Legacy Screen Address to be referenced elsewhere.
			// BMC64-NG (28 dicembre 2026, voce 774): viciv.vhdl, only the bits 13-0 of the character set address: the 64K bank ($D06A) and the 16K one stay as they are
			REG_CHARPTR_B1 = (REG_CHARPTR_B1 & 0xC0) | ((data & 14) << 2);
			REG_CHARPTR_B0 = 0;
			vic4_changes++;
			vic4_paint_changes++;
			REG_SCRNPTR_B2 &= 0xF0;
			reg_d018_screen_addr = (data & 0xF0) >> 4;
			vic_hotreg_touched = 1;
			//DEBUGPRINT("VIC4: $D018 is set to $%02X @ PC=$%04X" NL, data, cpu65.pc);
			break;
		CASE_VIC_ALL(0x19):
			interrupt_status = interrupt_status & (~data) & 0xF;
			interrupt_checker();
			break;
		CASE_VIC_ALL(0x1A):
			data &= 0xF;	// technically bit 4 is missing (raster-x interrupt), but Xemu can't support that anyway (same for D019?)
			break;
		CASE_VIC_ALL(0x1B):	// sprite data priority
		CASE_VIC_ALL(0x1C):	// sprite multicolour
		CASE_VIC_ALL(0x1D):	// sprite-X expansion
			break;
		CASE_VIC_ALL(0x1E):	// sprite-sprite collision
		CASE_VIC_ALL(0x1F):	// sprite-data collision
			/* BMC64-NG (26 dicembre 2026, voce 665): writing these has no effect on the VIC-II and the VIC-IV, here
			   it also dropped the $D019 flag and the pending IRQ. */
			return;
		CASE_VIC_2(0x20): CASE_VIC_2(0x21): CASE_VIC_2(0x22): CASE_VIC_2(0x23): CASE_VIC_2(0x24): CASE_VIC_2(0x25): CASE_VIC_2(0x26): CASE_VIC_2(0x27):
		CASE_VIC_2(0x28): CASE_VIC_2(0x29): CASE_VIC_2(0x2A): CASE_VIC_2(0x2B): CASE_VIC_2(0x2C): CASE_VIC_2(0x2D): CASE_VIC_2(0x2E):
			data &= 0xF;	// colour-related registers are 4 bit only for VIC2
			break;
		// Colour registers of VIC seems to be always 8 in VIC3. It's may be in conflict with c65manual.txt
		// But anyway, this seems to be MEGA65's way.
		// Previously this was "gated" with D031.5, however that was not correct!
		CASE_VIC_3(0x20): CASE_VIC_3(0x21): CASE_VIC_3(0x22): CASE_VIC_3(0x23): CASE_VIC_3(0x24): CASE_VIC_3(0x25): CASE_VIC_3(0x26): CASE_VIC_3(0x27):
		CASE_VIC_3(0x28): CASE_VIC_3(0x29): CASE_VIC_3(0x2A): CASE_VIC_3(0x2B): CASE_VIC_3(0x2C): CASE_VIC_3(0x2D): CASE_VIC_3(0x2E):
		CASE_VIC_4(0x20): CASE_VIC_4(0x21): CASE_VIC_4(0x22): CASE_VIC_4(0x23): CASE_VIC_4(0x24): CASE_VIC_4(0x25): CASE_VIC_4(0x26): CASE_VIC_4(0x27):
		CASE_VIC_4(0x28): CASE_VIC_4(0x29): CASE_VIC_4(0x2A): CASE_VIC_4(0x2B): CASE_VIC_4(0x2C): CASE_VIC_4(0x2D): CASE_VIC_4(0x2E):
			break;		// colour-related registers are full 8 bit for VIC4 and VIC3
		CASE_VIC_ALL(0x2F):	// the KEY register, it must be handled in ALL VIC modes, to be able to set VIC I/O mode
			// FIXME? in hypervisor mode, it's not possible to alter I/O mode?? Thus I just ignore write in that case.
			// This seems to make freezer actually starting in Xemu, first time ever :-O
			if (!in_hypervisor) {
				int vic_new_iomode;
				switch ((vic_registers[0x2F] << 8) | data) {
					default:     vic_new_iomode = VIC2_IOMODE;    break;
					case 0xA596: vic_new_iomode = VIC3_IOMODE;    break;
					case 0x4554: vic_new_iomode = VIC4ETH_IOMODE; break;
					case 0x4753: vic_new_iomode = VIC4_IOMODE;    break;
				}
				if (vic_new_iomode != io_mode) {
					DEBUG("VIC4: changing I/O mode %d(%s) -> %d(%s)" NL, io_mode, iomode_names[io_mode], vic_new_iomode, iomode_names[vic_new_iomode]);
					memory_set_io_mode(vic_new_iomode);
				}
			} else
				DEBUGPRINT("VIC4: warning: I/O mode KEY $D02F register wanted to be written (with $%02X) in hypervisor mode! PC=$%04X" NL, data, cpu65.old_pc);
			break;
		CASE_VIC_2(0x30):	// this register is _SPECIAL_, and exists only in VIC2 (C64) I/O mode: C128-style "2MHz fast" mode ...
			// NOTE: in theory it's NOT possible to write this reg in hypervisor mode anymore, as then **always** VIC4 I/O mode is assumed, if I'm right!
			DEBUGPRINT("VIC4: writing $D030 in VIC2 I/O mode with data $%02x @ PC=$%04X (hypervisor mode: %d)" NL, data, cpu65.old_pc, !!in_hypervisor);
			data &= 1;	// use only bit0
			c128_d030_reg = data;
			machine_set_speed(0);
			return;		// it IS important to have return here, since it's not a "real" VIC4 mode register's view in another mode!!
		/* --- NO MORE VIC2 REGS FROM HERE --- */
		CASE_VIC_3_4(0x30):
			memory_write_d030(data);
			check_if_rom_palette(!(data & 4));
			break;
		CASE_VIC_3_4(0x31):
			// (!) NOTE:
			// According to Paul, speed change should trigger "HOTREG" touched notification but no VIC legacy register "interpret"
			// So probably we need a separate (cpu_speed_hotreg) var?
			// NOTE/FIXME: it's seems this regsiter is always hotreg now! See mega65-core change 0f1a8b37186d17b6a8d6f89d8fb95d166704fcd4
			// Also this may invalidate the first (old!) "(!) NOTE"
			//if ((vic_registers[0x31] & 0xBF) ^ (data & 0xBF))
			//    vic_hotreg_touched = 1;
			vic_hotreg_touched = 1;
			vic_registers[0x31] = data;	// we need this work-around, since reg-write happens _after_ this switch statement, but machine_set_speed above needs it ...
			machine_set_speed(0);
			break;				// we did the write, but we need to trigger vichot_reg if should

		CASE_VIC_3_4(0x32): CASE_VIC_3_4(0x33): CASE_VIC_3_4(0x34): CASE_VIC_3_4(0x35): CASE_VIC_3_4(0x36): CASE_VIC_3_4(0x37): CASE_VIC_3_4(0x38):
		CASE_VIC_3_4(0x39): CASE_VIC_3_4(0x3A): CASE_VIC_3_4(0x3B): CASE_VIC_3_4(0x3C): CASE_VIC_3_4(0x3D): CASE_VIC_3_4(0x3E): CASE_VIC_3_4(0x3F):
			break;
		// DAT read/write bitplanes port
		CASE_VIC_3_4(0x40): CASE_VIC_3_4(0x41): CASE_VIC_3_4(0x42): CASE_VIC_3_4(0x43): CASE_VIC_3_4(0x44): CASE_VIC_3_4(0x45): CASE_VIC_3_4(0x46):
		CASE_VIC_3_4(0x47):
#ifdef			ENABLE_DAT_SUPPORT
			*get_dat_addr(addr & 7) = data;	// write pixels via the DAT!
#else
			data = 0xFF;			// DAT is not implemented
#endif
			break;
		/* --- NO MORE VIC3 REGS FROM HERE --- */
		CASE_VIC_4(0x48): CASE_VIC_4(0x49): CASE_VIC_4(0x4A): CASE_VIC_4(0x4B): CASE_VIC_4(0x4E): CASE_VIC_4(0x4F):
			// (voce 774) the VIC-IV compares them with the raster all the time: between the write of a register and the one of the other half there can be a line which matches
			vic_registers[addr & 0x7F] = data;
			vic4_vertical_events();
			break;
		CASE_VIC_4(0x4C): CASE_VIC_4(0x4D):
			break;
		CASE_VIC_4(0x50):
			// Writing to XPOS register is no-op
			return;
		CASE_VIC_4(0x51):
			// Writing to XPOS register (high bits) is no-op, BUT the two top bits are writable!
			vic_registers[0x51] = (data & 0xC0) | (vic_registers[0x51] & 0x3F);
			return;
		CASE_VIC_4(0x52):
			return;				// BMC64-NG (28 dicembre 2026, voce 774): the physical raster can only be read
		CASE_VIC_4(0x53):
			vic_registers[0x53] = (data & 0x70) | (vic_registers[0x53] & 0x0F);	// (voce 774) BOLDISALT and the scaler: they were lost at the next raster line
			return;
		CASE_VIC_4(0x54):
			vic_registers[0x54] = data;	// we need this work-around, since reg-write happens _after_ this switch statement, but machine_set_speed above needs it ...
			machine_set_speed(0);
			if (configdb.allow_scanlines && !in_hypervisor)	// FIXME: this is "do now allow to alter show-scanline setting by hypervisor"
				configdb.show_scanlines = !!(data & 32);
			return;				// since we DID the write, it's OK to return here and not using "break"
		CASE_VIC_4(0x55): CASE_VIC_4(0x56): CASE_VIC_4(0x57): break;
		CASE_VIC_4(0x58): CASE_VIC_4(0x59):
			DEBUG("VIC4: writing $%04X LINESTEP: $%02X" NL, addr, data);
			break;
		CASE_VIC_4(0x5A):
			break;
		CASE_VIC_4(0x5B):
			break;
		CASE_VIC_4(0x5C):
			vic4_sideborder_touched = 1;
			break;

		CASE_VIC_4(0x5D):
			DEBUG("VIC4: writing $%04X SIDEBORDER/HOTREG: $%02X" NL, addr, data);
			vic4_sideborder_touched = 1;
			if (!(data & 0x80))	// writing bit 7 as zero (hotreg disable) also clears any possible remembered "trigger"
				vic_hotreg_touched = 0;
			// NOTE: if bit 7 is one, hotreg=enabled feature will be set after the switch/case block, thus indeed, the
			// hotreg event will be triggered then (also in this function, below) as "should be"
			break;

		CASE_VIC_4(0x5E):
			DEBUG("VIC4: writing $%04X CHARCOUNT: $%02X" NL, addr, data);
			break;
		CASE_VIC_4(0x5F):
			break;
		CASE_VIC_4(0x60): CASE_VIC_4(0x61): CASE_VIC_4(0x62): CASE_VIC_4(0x63):
			DEBUG("VIC4: writing SCREENADDR byte $D0%02X: $%02X" NL, addr, data);
			break;
		CASE_VIC_4(0x64):
		CASE_VIC_4(0x65): CASE_VIC_4(0x66): CASE_VIC_4(0x67): /*CASE_VIC_4(0x68): CASE_VIC_4(0x69): CASE_VIC_4(0x6A):*/ CASE_VIC_4(0x6B): /*CASE_VIC_4(0x6C):
		CASE_VIC_4(0x6D): CASE_VIC_4(0x6E):*//*CASE_VIC_4(0x70):*/ CASE_VIC_4(0x71): CASE_VIC_4(0x73): CASE_VIC_4(0x74):
		CASE_VIC_4(0x75): CASE_VIC_4(0x76): CASE_VIC_4(0x77): CASE_VIC_4(0x78): /*CASE_VIC_4(0x79):*/ /*CASE_VIC_4(0x7A):*/ CASE_VIC_4(0x7B): /*CASE_VIC_4(0x7C):*/
			break;
		CASE_VIC_4(0x79):
			compare_raster = (compare_raster & 0x700) | data;	// BMC64-NG (28 dicembre 2026, voce 774): the raster to compare, in physical lines if $D07A.7 is clear
			break;
		CASE_VIC_4(0x7D):
			debug_x = (debug_x & 0xF00) | data;
			debug_x_real = debug_x - DEBUG_X_OFFSET;
			break;
		CASE_VIC_4(0x7E):
			debug_y = (debug_y & 0xF00) | data;
			break;
		CASE_VIC_4(0x7F):
			debug_x = (debug_x & 0x0FF) | ((data & 0x0F) << 8);
			debug_x_real = debug_x - DEBUG_X_OFFSET;
			debug_y = (debug_y & 0x0FF) | ((data & 0xF0) << 4);
			break;
		CASE_VIC_4(0x68): CASE_VIC_4(0x69): CASE_VIC_4(0x6A):
			break;
		CASE_VIC_4(0x6C): CASE_VIC_4(0x6D): CASE_VIC_4(0x6E):
			vic_registers[addr & 0x7F] = data;
			break;
		CASE_VIC_4(0x6F):
			/* BMC64-NG (28 dicembre 2026, voce 774): Hyppo writes $80, then the same with bit 7 clear, then the standard of the configuration of the SD card: on a real MEGA65 these changes leave in $D06F and
			   $D072 the first raster and the place of the sprites of the last one. If the video standard change was disallowed the writes for the other one have no effect, but the one which comes back is a
			   change all the same: before, in NTSC, the text was 14 lines lower, and the sprites 24 more. */
			{
				const bool change = (videostd_written ^ data) & 0x80;
				videostd_written = data & 0x80;
				if (vic4_disallow_videostd_change && ((vic_registers[0x6F] ^ data) & 0x80))
					return;
				// (voce 773) viciv.vhdl: a change of the standard sets its first raster too, whatever was written for that
				if (change)
					data = (data & 0xC0) | ((data & 0x80) ? 7 : 0);
				if (change || ((vic_registers[0x6F] ^ data) & 0x40))
					REG_SPRITE_Y_ADJUST = (data & 0x80) ? 24 : 0;	// (voce 774) now, not at the next frame: a program can write its own after that
			}
			// We trigger video setup at next frame automatically, no need do anything further here
			break;
		CASE_VIC_4(0x70):	// VIC4 palette selection register
			altpalette	= ((data & 0x03) << 8) + vic_palettes;
			spritepalette	= ((data & 0x0C) << 6) + vic_palettes;
			palette		= ((data & 0x30) << 4) + vic_palettes;
			palregaccofs	= ((data & 0xC0) << 2);
			check_if_rom_palette(!(vic_registers[0x30] & 4));
			break;
		CASE_VIC_4(0x72):
			if ((vic_registers[0x6F] ^ videostd_written) & 0x80)
				return;		// (voce 774) the one of the other standard
			break;
		CASE_VIC_4(0x7A):
			compare_raster = (compare_raster & 0xFF) | ((data & 7) << 8);	// BMC64-NG (28 dicembre 2026, voce 774)
			// GS $D07A.5 VIC-IV:NOBUGCOMPAT Disables VIC-III / C65 Bug Compatibility Mode if set
			if ((vic_registers[0x7A] ^ data) & 32)
				set_hw_errata_level(data & 32 ? HW_ERRATA_MAX_LEVEL : 0, "D07A.5 change");
			break;
		CASE_VIC_4(0x7C):
			if ((data & 7) <= 2) {
				// The lower 3 bits of $7C set's the number of "128K slice" of the main RAM to be used with bitplanes
				bitplane_bank_p = main_ram + ((data & 7) << 17);
				DEBUG("VIC4: bitmap bank offset is $%X" NL, (unsigned int)(bitplane_bank_p - main_ram));
			} else
				DEBUGPRINT("VIC4: bitplane selection 128K-bank tried to set over 2. Refused to do so." NL);
			break;
		/* --- NON-EXISTING REGISTERS --- */
		CASE_VIC_2(0x31): CASE_VIC_2(0x32): CASE_VIC_2(0x33): CASE_VIC_2(0x34): CASE_VIC_2(0x35): CASE_VIC_2(0x36): CASE_VIC_2(0x37): CASE_VIC_2(0x38):
		CASE_VIC_2(0x39): CASE_VIC_2(0x3A): CASE_VIC_2(0x3B): CASE_VIC_2(0x3C): CASE_VIC_2(0x3D): CASE_VIC_2(0x3E): CASE_VIC_2(0x3F):
			DEBUG("VIC4: this VIC2 register does not exist for this mode, ignoring write." NL);
			return;		// not existing VIC2 registers, do not write!
		CASE_VIC_3(0x48): CASE_VIC_3(0x49): CASE_VIC_3(0x4A): CASE_VIC_3(0x4B): CASE_VIC_3(0x4C): CASE_VIC_3(0x4D): CASE_VIC_3(0x4E): CASE_VIC_3(0x4F):
		CASE_VIC_3(0x50): CASE_VIC_3(0x51): CASE_VIC_3(0x52): CASE_VIC_3(0x53): CASE_VIC_3(0x54): CASE_VIC_3(0x55): CASE_VIC_3(0x56): CASE_VIC_3(0x57):
		CASE_VIC_3(0x58): CASE_VIC_3(0x59): CASE_VIC_3(0x5A): CASE_VIC_3(0x5B): CASE_VIC_3(0x5C): CASE_VIC_3(0x5D): CASE_VIC_3(0x5E): CASE_VIC_3(0x5F):
		CASE_VIC_3(0x60): CASE_VIC_3(0x61): CASE_VIC_3(0x62): CASE_VIC_3(0x63): CASE_VIC_3(0x64): CASE_VIC_3(0x65): CASE_VIC_3(0x66): CASE_VIC_3(0x67):
		CASE_VIC_3(0x68): CASE_VIC_3(0x69): CASE_VIC_3(0x6A): CASE_VIC_3(0x6B): CASE_VIC_3(0x6C): CASE_VIC_3(0x6D): CASE_VIC_3(0x6E): CASE_VIC_3(0x6F):
		CASE_VIC_3(0x70): CASE_VIC_3(0x71): CASE_VIC_3(0x72): CASE_VIC_3(0x73): CASE_VIC_3(0x74): CASE_VIC_3(0x75): CASE_VIC_3(0x76): CASE_VIC_3(0x77):
		CASE_VIC_3(0x78): CASE_VIC_3(0x79): CASE_VIC_3(0x7A): CASE_VIC_3(0x7B): CASE_VIC_3(0x7C): CASE_VIC_3(0x7D): CASE_VIC_3(0x7E): CASE_VIC_3(0x7F):
			DEBUG("VIC4: this VIC3 register does not exist for this mode, ignoring write." NL);
			return;		// not existing VIC3 registers, do not write!
		/* --- FINALLY, IF THIS IS HIT, IT MEANS A MISTAKE SOMEWHERE IN MY CODE --- */
		default:
			FATAL("Xemu: invalid VIC internal register numbering on write: $%X", addr);
	}
	vic_registers[addr & 0x7F] = data;	// if addr == 0x5D and data bit 7 is one, REG_HOTREG just below will be already true (REG_HOTREG actually tests reg $5D bit 7)
	if (vic_hotreg_touched && REG_HOTREG) {
		//DEBUGPRINT("VIC4: vic_hotreg_touched triggered (WRITE $D0%02x, $%02x)" NL, addr & 0x7F, data );
		vic4_interpret_legacy_mode_registers();	// this also calls vic4_update_sideborder_dimensions(), thus we reset vic4_sideborder_touched to avoid calling it again below
		vic4_sideborder_touched = 0;
		vic_hotreg_touched = 0;
	}
	if (vic4_sideborder_touched) {
		//DEBUGPRINT("VIC4: vic4_sideborder_touched triggered (WRITE $D0%02x, $%02x)" NL, addr & 0x7F, data );
		vic4_update_sideborder_dimensions();
		vic4_sideborder_touched = 0;
	}
}


Uint8 vic_read_reg ( int unsigned addr )
{
	Uint8 result = vic_registers[addr & 0x7F];	// read the answer by default (mostly this will be), allow to override/modify in the switch construct if needed
	switch (addr) {
		CASE_VIC_ALL(0x00): CASE_VIC_ALL(0x01): CASE_VIC_ALL(0x02): CASE_VIC_ALL(0x03): CASE_VIC_ALL(0x04): CASE_VIC_ALL(0x05): CASE_VIC_ALL(0x06): CASE_VIC_ALL(0x07):
		CASE_VIC_ALL(0x08): CASE_VIC_ALL(0x09): CASE_VIC_ALL(0x0A): CASE_VIC_ALL(0x0B): CASE_VIC_ALL(0x0C): CASE_VIC_ALL(0x0D): CASE_VIC_ALL(0x0E): CASE_VIC_ALL(0x0F):
		CASE_VIC_ALL(0x10):
			break;		// Sprite coordinates
		CASE_VIC_ALL(0x11):
			result = (result & 0x7F) | ((logical_raster & 0x100) >> 1);
			break;
		CASE_VIC_ALL(0x12):
			result = logical_raster & 0xFF;
			break;
		CASE_VIC_ALL(0x13): CASE_VIC_ALL(0x14):
			break;		// light-pen registers
		CASE_VIC_ALL(0x15):	// sprite enabled
			break;
		CASE_VIC_ALL(0x16):	// control-reg#2
			result = (result & 0x1F) | 0xC0;	// BMC64-NG (voce 774): bit 5 is always 0
			break;
		CASE_VIC_ALL(0x17):	// sprite-Y expansion
			break;
		CASE_VIC_ALL(0x18):	// memory pointers
			// Always mapped to VIC4 extended "precise" registers according to the VHDL!
			// That is, reading D018 does not read back what D018 was written with before, at least
			// NOT always, if someone alters the "precise" registers (REG_*PTR_*) then
			// not, even not when hotregs are disabled it seems!!
			result = ((REG_SCRNPTR_B1 << 2) & 0xF0) | ((REG_CHARPTR_B1 >> 2) & 0x0F);
			//DEBUGPRINT("VIC4: $D018 is read as $%02X @ PC=$%04X" NL, result, cpu65.pc);
			break;
		CASE_VIC_ALL(0x19):
			result = interrupt_status | (64 + 32);
			break;
		CASE_VIC_ALL(0x1A):
			result |= (128 + 64 + 32);
			break;
		CASE_VIC_ALL(0x1B):	// sprite data priority
		CASE_VIC_ALL(0x1C):	// sprite multicolour
		CASE_VIC_ALL(0x1D):	// sprite-X expansion
			break;
		/* BMC64-NG (26 dicembre 2026, voce 665): reading clears the collision register only, the $D019 flag stays
		   until the program writes it (viciv.vhdl). */
		CASE_VIC_ALL(0x1E):	// sprite-sprite collision
			vic_registers[0x1E] = 0;
			break;
		CASE_VIC_ALL(0x1F):	// sprite-data collision
			vic_registers[0x1F] = 0;
			break;
		CASE_VIC_2(0x20): CASE_VIC_2(0x21): CASE_VIC_2(0x22): CASE_VIC_2(0x23): CASE_VIC_2(0x24): CASE_VIC_2(0x25): CASE_VIC_2(0x26): CASE_VIC_2(0x27):
		CASE_VIC_2(0x28): CASE_VIC_2(0x29): CASE_VIC_2(0x2A): CASE_VIC_2(0x2B): CASE_VIC_2(0x2C): CASE_VIC_2(0x2D): CASE_VIC_2(0x2E):
			// XXX check this!!! I'm not sure if MEGA65 really does this, even though on C64, unused top 4 bits are read as '1'!
			result |= 0xF0;	// colour-related registers are 4 bit only for VIC2
			break;
		CASE_VIC_3(0x20): CASE_VIC_3(0x21): CASE_VIC_3(0x22): CASE_VIC_3(0x23): CASE_VIC_3(0x24): CASE_VIC_3(0x25): CASE_VIC_3(0x26): CASE_VIC_3(0x27):
		CASE_VIC_3(0x28): CASE_VIC_3(0x29): CASE_VIC_3(0x2A): CASE_VIC_3(0x2B): CASE_VIC_3(0x2C): CASE_VIC_3(0x2D): CASE_VIC_3(0x2E):
		CASE_VIC_4(0x20): CASE_VIC_4(0x21): CASE_VIC_4(0x22): CASE_VIC_4(0x23): CASE_VIC_4(0x24): CASE_VIC_4(0x25): CASE_VIC_4(0x26): CASE_VIC_4(0x27):
		CASE_VIC_4(0x28): CASE_VIC_4(0x29): CASE_VIC_4(0x2A): CASE_VIC_4(0x2B): CASE_VIC_4(0x2C): CASE_VIC_4(0x2D): CASE_VIC_4(0x2E):
			break;		// colour-related registers are full 8 bit for VIC4 and VIC3
		CASE_VIC_ALL(0x2F):	// the KEY register
			break;
		CASE_VIC_2(0x30):	// this register is _SPECIAL_, and exists only in VIC2 (C64) I/O mode: C128-style "2MHz fast" mode ...
			result = c128_d030_reg;	// ... so we override "result" read before the "switch" statement!
			break;
		/* --- NO MORE VIC2 REGS FROM HERE --- */
		CASE_VIC_3_4(0x30):
			break;
		CASE_VIC_3_4(0x31):
			break;
		CASE_VIC_3_4(0x32): CASE_VIC_3_4(0x33): CASE_VIC_3_4(0x34): CASE_VIC_3_4(0x35): CASE_VIC_3_4(0x36): CASE_VIC_3_4(0x37): CASE_VIC_3_4(0x38):
		CASE_VIC_3_4(0x39): CASE_VIC_3_4(0x3A): CASE_VIC_3_4(0x3B): CASE_VIC_3_4(0x3C): CASE_VIC_3_4(0x3D): CASE_VIC_3_4(0x3E): CASE_VIC_3_4(0x3F):
			break;
		// DAT read/write bitplanes port
		CASE_VIC_3_4(0x40): CASE_VIC_3_4(0x41): CASE_VIC_3_4(0x42): CASE_VIC_3_4(0x43): CASE_VIC_3_4(0x44): CASE_VIC_3_4(0x45): CASE_VIC_3_4(0x46):
		CASE_VIC_3_4(0x47):
#ifdef			ENABLE_DAT_SUPPORT
			result = *get_dat_addr(addr & 7);	// read pixels via the DAT!
#else
			result = 0xFF;				// DAT is not implemented
#endif
			break;
		/* --- NO MORE VIC3 REGS FROM HERE --- */
		CASE_VIC_4(0x48): CASE_VIC_4(0x49): CASE_VIC_4(0x4A): CASE_VIC_4(0x4B): CASE_VIC_4(0x4C): CASE_VIC_4(0x4D): CASE_VIC_4(0x4E): CASE_VIC_4(0x4F):
		CASE_VIC_4(0x50):
			// XPOS low byte
			break;
		CASE_VIC_4(0x51):
			// XPOS high bits + others
			// FIXME XXX super ugly hack to have something XPOS register changing. (some programs wait that to be changed)
			// Note, that bit 6 and 7 is different and not part of the XPOS info.
			result = (result & 0xC0) | ((result + 1) & 0x3F);
			vic_registers[0x51] = result;
			break;
		CASE_VIC_4(0x52):
			break;
		CASE_VIC_4(0x53):
			result = (result & 0x7F) | (vic_registers[0x7A] & 0x80);	// BMC64-NG (28 dicembre 2026, voce 774): which raster is compared
			break;
		CASE_VIC_4(0x54):
			break;
		CASE_VIC_4(0x55): CASE_VIC_4(0x56): CASE_VIC_4(0x57): CASE_VIC_4(0x58): CASE_VIC_4(0x59): CASE_VIC_4(0x5A): CASE_VIC_4(0x5B): CASE_VIC_4(0x5C):
		CASE_VIC_4(0x5D): CASE_VIC_4(0x5E): CASE_VIC_4(0x5F): CASE_VIC_4(0x60): CASE_VIC_4(0x61): CASE_VIC_4(0x62): CASE_VIC_4(0x63): CASE_VIC_4(0x64):
		CASE_VIC_4(0x65): CASE_VIC_4(0x66): CASE_VIC_4(0x67): CASE_VIC_4(0x68): CASE_VIC_4(0x69): CASE_VIC_4(0x6A): CASE_VIC_4(0x6B): CASE_VIC_4(0x6C):
		CASE_VIC_4(0x6D):
			break;
		CASE_VIC_4(0x6E):
			break;
		CASE_VIC_4(0x6F): CASE_VIC_4(0x70): CASE_VIC_4(0x71): CASE_VIC_4(0x72): CASE_VIC_4(0x73): CASE_VIC_4(0x74):
		CASE_VIC_4(0x75): CASE_VIC_4(0x76): CASE_VIC_4(0x77): CASE_VIC_4(0x78): CASE_VIC_4(0x7B):
			break;
		CASE_VIC_4(0x79):		// BMC64-NG (28 dicembre 2026, voce 774): the same raster to compare of $D011 and $D012
			result = compare_raster & 0xFF;
			break;
		CASE_VIC_4(0x7A):
			result = (result & 0xB8) | ((compare_raster >> 8) & 7);
			break;
		CASE_VIC_4(0x7C):
			result |= 0xC0;
			break;
		CASE_VIC_4(0x7D):
			result = in_hypervisor ?   debug_x & 0xFF : vic_pixel_readback_result[vic_registers[0x7C] >> 6];
			break;
		CASE_VIC_4(0x7E):
			result = in_hypervisor ?   debug_y & 0xFF : 0;
			break;
		CASE_VIC_4(0x7F):
			result = in_hypervisor ? ((debug_y >> 4) & 0xF0) | ((debug_x >> 8) & 0x0F) : 0;
			break;
		/* --- NON-EXISTING REGISTERS --- */
		CASE_VIC_2(0x31): CASE_VIC_2(0x32): CASE_VIC_2(0x33): CASE_VIC_2(0x34): CASE_VIC_2(0x35): CASE_VIC_2(0x36): CASE_VIC_2(0x37): CASE_VIC_2(0x38):
		CASE_VIC_2(0x39): CASE_VIC_2(0x3A): CASE_VIC_2(0x3B): CASE_VIC_2(0x3C): CASE_VIC_2(0x3D): CASE_VIC_2(0x3E): CASE_VIC_2(0x3F):
			DEBUG("VIC4: this VIC2 register does not exist for this mode, $FF for read answer." NL);
			result = 0xFF;		// not existing VIC2 registers
			break;
		CASE_VIC_3(0x48): CASE_VIC_3(0x49): CASE_VIC_3(0x4A): CASE_VIC_3(0x4B): CASE_VIC_3(0x4C): CASE_VIC_3(0x4D): CASE_VIC_3(0x4E): CASE_VIC_3(0x4F):
		CASE_VIC_3(0x50): CASE_VIC_3(0x51): CASE_VIC_3(0x52): CASE_VIC_3(0x53): CASE_VIC_3(0x54): CASE_VIC_3(0x55): CASE_VIC_3(0x56): CASE_VIC_3(0x57):
		CASE_VIC_3(0x58): CASE_VIC_3(0x59): CASE_VIC_3(0x5A): CASE_VIC_3(0x5B): CASE_VIC_3(0x5C): CASE_VIC_3(0x5D): CASE_VIC_3(0x5E): CASE_VIC_3(0x5F):
		CASE_VIC_3(0x60): CASE_VIC_3(0x61): CASE_VIC_3(0x62): CASE_VIC_3(0x63): CASE_VIC_3(0x64): CASE_VIC_3(0x65): CASE_VIC_3(0x66): CASE_VIC_3(0x67):
		CASE_VIC_3(0x68): CASE_VIC_3(0x69): CASE_VIC_3(0x6A): CASE_VIC_3(0x6B): CASE_VIC_3(0x6C): CASE_VIC_3(0x6D): CASE_VIC_3(0x6E): CASE_VIC_3(0x6F):
		CASE_VIC_3(0x70): CASE_VIC_3(0x71): CASE_VIC_3(0x72): CASE_VIC_3(0x73): CASE_VIC_3(0x74): CASE_VIC_3(0x75): CASE_VIC_3(0x76): CASE_VIC_3(0x77):
		CASE_VIC_3(0x78): CASE_VIC_3(0x79): CASE_VIC_3(0x7A): CASE_VIC_3(0x7B): CASE_VIC_3(0x7C): CASE_VIC_3(0x7D): CASE_VIC_3(0x7E): CASE_VIC_3(0x7F):
			DEBUG("VIC4: this VIC3 register does not exist for this mode, $FF for read answer." NL);
			result = 0xFF;
			break;			// not existing VIC3 registers
		/* --- FINALLY, IF THIS IS HIT, IT MEANS A MISTAKE SOMEWHERE IN MY CODE --- */
		default:
			FATAL("Xemu: invalid VIC internal register numbering on read: $%X", addr);
	}
	DEBUG("VIC4: read VIC%c reg $%02X (internally $%03X) with result $%02X" NL, XEMU_LIKELY(addr < 0x180) ? vic_registers_internal_mode_names[addr >> 7] : '?', addr & 0x7F, addr, result);
	return result;
}

#undef CASE_VIC_2
#undef CASE_VIC_3
#undef CASE_VIC_4
#undef CASE_VIC_ALL
#undef CASE_VIC_3_4


/* BMC64-NG (28 dicembre 2026, voce 774): THE PICTURE AS THE VIC-IV MAKES IT. From here to the end of vic4_render_scanline() everything follows viciv.vhdl, sprite.vhdl and bitplanes.vhdl of mega65-core.

   THE RASTER BUFFER. The VIC-IV does not draw the characters on the screen. At the end of every raster line it PAINTS the characters of the next one, from the left to the right, into a buffer of 1024
   cells: the colour of each pixel, if it is foreground, if it takes the alternate palette and its alpha. A GOTOX token only moves the place of the next character, and changes how the ones after it are
   painted. A cell which nobody paints keeps what it had, two lines before (there are two buffers, one for each line in turn). Then, while the line goes to the screen, the VIC-IV READS the buffer
   with the horizontal scale of $D05A and stops after the last cell painted; the palette, the borders, the screen colour and the sprites are the ones of that moment. */

#pragma GCC push_options
#pragma GCC optimize ("O3")	// these loops are most of the work of a frame: about 15% less instructions than with the -O2 of the rest

#define RB_SIZE		0x400
#define RB_FG		0x00000100U		// foreground: the sprites collide with it, and can stay behind it
#define RB_ALT		0x00000200U		// the colour is of the alternate palette
#define RB_SOLID	0x00FF0000U		// the alpha is in the bits 16-23
#define RB_FLAGS	(RB_FG | RB_ALT)
#define RASTER_LINE_END	((vic_registers[0x6F] & 0x80) ? 855 : 861)	// a raster line of the VIC-IV has more pixels than the ones which are shown: 858 or 864, but the counters stand still for the first three
#define CHIP_RAM_SIZE	0x60000U		// there is nothing after the 384K of the chip RAM: the VIC-IV reads the address 0

static Uint32 raster_buffer[2][RB_SIZE];
static struct {
	unsigned int id;			// buffers with the same number have the same contents
	unsigned int top;			// the last cell painted since the buffer has been "simple"
	bool special;				// there can be cells with the alternate palette or with alpha
} rb_info[2];
static int rb_half = 0;				// the buffer to read
static unsigned int rb_max = 0;			// the last cell painted ...
static unsigned int rb_max_hold = 0;		// ... by the paint before the last one ...
static unsigned int rb_max_shown = 0;		// ... and of the line which is shown: the VIC-IV stops there
static Uint8 rb_background = 0;			// background colour of the last character painted: the pixels with alpha are blended with it
static int paints_left = 0;			// outside of the text: how many paints can still leave something which is seen later
static bool row_ended = false;			// the $FFFF token was the last character of the count: the VIC-IV stops at the first one of the next paint, if it is of the same row
static struct {					// the last paint
	unsigned int change;
	int blink;
	bool valid, tokens, was_short;
	unsigned int cells;			// without tokens: the cells from the first one which it has painted
} painted;
static Uint32 in_hand = RB_SOLID;		// the last pixel painted
static Uint32 last_cell = RB_SOLID;		// the last cell which went to the screen: what comes after (screen colour, borders) keeps its flags
static Uint8 screen_row[RB_SIZE];		// the screen RAM of the row of characters: the VIC-IV reads it once, when the row begins
static Uint8 ecm_block = 0;			// the bits 7 and 6 of the character numbers with the extended colour mode: they are the ones of the last character read without it

static struct {					// the attributes of the last character read: in the bitmap modes the VIC-IV goes on using them
	bool hidden, reverse, bold, underline;
	bool from_rom;				// and the character ROM, as long as the bitmap is where the ROM is seen
} last_attributes;

static struct {					// the line just shown, without the sprites
	const Uint32 *pixels;
	unsigned int id, max, change, palette_change;
	Uint32 cell_before, cell_after;
	bool closed, characters, fg;
} shown;
static Uint32 line_without_sprites[TEXTURE_WIDTH];
static Uint32 line_cells[TEXTURE_WIDTH];	// only for the lines which need more than a colour for every pixel
static Uint16 line_sprites[TEXTURE_WIDTH];	// the sprite pixels of these lines: $100 + colour + $200 * number of the sprite
static Uint8 line_lit[TEXTURE_WIDTH];		// which sprites have a pixel here, even if the foreground hides it
static Uint8 is_fg[TEXTURE_WIDTH + 1];		// only between the borders: outside of them it is always clear
static Uint8 sprite_map[TEXTURE_WIDTH];		// which sprites have a pixel here

static struct {
	bool drawing, top, toggle, loaded;
	bool before;				// it was drawing when the line began: with the X register at 0 it is this which counts, since the X of the line is 0 before the VIC-IV knows which line it is
	bool collides;				// after its right edge a sprite does not collide any more, until its next row: in V200 only the first of the two raster lines counts (but both of the first row)
	int row;				// the row of the sprite in "bits"
	Uint32 base;				// where the data begins
	Uint8 data[8], bits[8], last[8];	// the bytes fetched for the next row, the ones of this line, the ones of the row before
} sprites[8];
static Uint8 sprites_stale = 0xFF;		// sprites which have been off: "last" is not up to date
static Uint8 sprites_alive = 0;			// sprites which are being drawn, or which start in this line
static Uint8 sprites_enabled_before = 0;	// $D015 at the beginning of the line
static int sprite_raster = 0;			// the raster of the sprites without V400
static bool bitplanes_drawing = false;		// from the raster 51 + $D03F, for 200 lines


static void shown_picture_is_gone ( void )	// the pixels of the next frame are somewhere else
{
	shown.pixels = NULL;
}


static XEMU_INLINE Uint8 chip_ram ( const Uint32 addr )
{
	return main_ram[XEMU_LIKELY(addr < CHIP_RAM_SIZE) ? addr : 0];
}


static void vic4_reset_picture ( void )
{
	memset(raster_buffer, 0, sizeof raster_buffer);
	memset(rb_info, 0, sizeof rb_info);
	memset(sprites, 0, sizeof sprites);
	memset(&painted, 0, sizeof painted);
	row_ended = false;
	paints_left = 0;
	sprites_stale = 0xFF;
	memset(&shown, 0, sizeof shown);
	rb_half = 0;
	rb_max = rb_max_hold = rb_max_shown = 0;
	last_cell = in_hand = RB_SOLID;
	sprites_alive = sprites_enabled_before = 0;
	ecm_block = 0;
	memset(&last_attributes, 0, sizeof last_attributes);
	bitplanes_drawing = false;
	vertical_border = true;
}


/* Can there be special cells in this buffer? The ones of a paint before stay there, where the last one has painted nothing */
static void vic4_note_paint ( const int half, const bool special )
{
	if (!painted.tokens && painted.cells > rb_info[half].top) {
		rb_info[half].special = special;
		rb_info[half].top = painted.cells - 1;
	} else {
		rb_info[half].special |= special;
		if (painted.tokens)
			rb_info[half].top = RB_SIZE - 1;
	}
}


/* Paint the characters (or the cells of the bitmap) of one line of pixels. "card" is the first of the row, in bytes. */
static bool vic4_paint_characters ( const int half, const unsigned int card, const bool second_line )
{
	Uint32 *const rb = raster_buffer[half];
	const bool wide = REG_16BITCHARSET, text = !REG_BMM, mcm = REG_MCM, ecm = REG_EBM, attributes = REG_VICIII_ATTRIBS, fcm_low = REG_FCLRLO, fcm_high = REG_FCLRHI;
	const bool mcm_8bit = vic_registers[0x63] & 0x40, bold_is_alt = vic_registers[0x53] & 0x10, wrap = !(vic_registers[0x7C] & 8), tall = vic_registers[0x7A] & 0x10, next_glyph = tall && second_line && wide;
	const bool nothing = row_ended;
	const int y = chargen_y_hold, count = nothing ? 0 : REG_CHRCOUNT ? REG_CHRCOUNT : RB_SIZE;
	// The bitmaps are on a boundary of 8K, or 16K with H640. Before the first line there is no "card of this row" yet, for the VIC-IV: the bitmap begins one cell before
	const Uint32 charset = CHARSET_ADDR, bitmap = (CHARSET_ADDR & (REG_H640 ? 0xFC000U : 0xFE000U)) + ((before_chargen && !just_before_chargen) ? 0xFFFF : card) * 8 + y;
	unsigned int addr = RB_SIZE - 1;	// the address grows before every pixel
	unsigned int last_painted = rb_max;	// a GOTOX with no characters after it does not count
	unsigned int screen = 0, colour = COLOUR_RAM_OFFSET + card;
	const Uint32 *hand = &in_hand;
	Uint32 hand_hole;
	bool special = false, around = false;
	// These are for the characters which follow a GOTOX token
	bool paint_background = true, force_fg = true, force_bg = false;
	Uint32 invert = 0;
	Uint8 rows = 0xFF;
	int y_offset = 0;
	painted.tokens = row_ended = false;
	for (int n = 0; n < count; n++) {
		const Uint32 bitmap_cell = bitmap + screen * 8;
		const Uint8 lo = screen_row[screen++ & (RB_SIZE - 1)];
		Uint8 hi = 0, attr = 0, col = colour_ram[colour++ & 0x7FFF];
		if (wide) {
			attr = col;
			hi = screen_row[screen++ & (RB_SIZE - 1)];
			col = colour_ram[colour++ & 0x7FFF];
		}
		bool full = (hi & 0x1F) ? fcm_high : fcm_low;
		int width = 8;
		bool nibbles = false, alpha = false, hflip = false;
		bool visible = text || !last_attributes.hidden, reverse = !text && last_attributes.reverse, bold = !text && last_attributes.bold, underline = !text && last_attributes.underline;
		Uint8 fg, bg;
		unsigned int id = 0;
		if (XEMU_LIKELY(text)) {
			id = (ecm ? (lo & 0x3F) | ecm_block : lo) | ((hi & 0x1F) << 8);
			if (XEMU_UNLIKELY(next_glyph && ((fcm_high && (hi & 0x1F)) || fcm_low) && !(attr & 0x10))) {	// the full colour characters of $D07A.4 are made of two characters
				id = (id + 1) & 0x1FFF;
				ecm_block = id & 0xC0;
			}
			if (wide) {
				if (XEMU_UNLIKELY(lo == 0xFF && hi == 0xFF)) {	// the end of the row, and the next one starts just after it
					short_line = true;
					short_line_length = screen;
					row_ended = (n == count - 1);
					break;
				}
				if (attr & 0x10) {		// GOTOX
					addr = (id - 1) & (RB_SIZE - 1);
					if (attr & 0x08)
						rows = col;	// which lines of the characters are painted
					else {
						rows = 0xFF;
						invert = (col & 0x60) == 0x60 ? RB_ALT : 0;
					}
					y_offset = (hi & 0x10) ? -(hi >> 5) : (hi >> 5);
					paint_background = !(attr & 0x80);
					force_fg = attr & 0x04;
					force_bg = attr & 0x40;
					painted.tokens = true;
					continue;
				}
				width -= hi >> 5;
				if (attr & 0x08) {		// sixteen pixels of four bits
					nibbles = full = true;
					width += (attr & 0x04) ? 0 : 8;
				}
				alpha = attr & 0x20;
				hflip = attr & 0x40;
			}
			bg = vic_registers[0x21 + (ecm ? lo >> 6 : 0)];
			if (mcm)
				fg = col;
			else if (attributes) {
				fg = col & 0x0F;
				if (col & 0xF0) {
					bool on = true;
					if (col & 0x10) {	// BLINK: alone it blinks the character, with other attributes it blinks them
						on = blink_phase;
						if (!(col & 0xE0))
							visible = blink_phase;
					}
					if (on) {
						reverse = col & 0x20;
						bold = col & 0x40;
						underline = (col & 0x80) && y == 7;
						if (bold && !bold_is_alt)
							fg |= 0x10;
					}
				}
			} else
				fg = full ? col : col & 0x0F;
		} else {
			fg = (attributes || full) ? col : col & 0x0F;
			bg = REG_SCREEN_COLOR;
		}
		const bool inverse = reverse && (!bold || bold_is_alt);
		const Uint32 alt = ((bold_is_alt ? bold : (reverse && bold)) ? RB_ALT : 0) ^ invert;
		const Uint32 lit = RB_SOLID | alt | (force_bg ? 0 : RB_FG);
		const unsigned int start = (addr + 1) & (RB_SIZE - 1);
		const bool direct = paint_background && start + width < RB_SIZE;
		Uint32 spare[16];
		Uint32 *const out = XEMU_LIKELY(direct) ? rb + start : spare;
		unsigned int holes = 0;			// the pixels which are not painted after a GOTOX with "transparent background"
		if (alt)
			special = true;
		if (full) {
			// ---- full colour: a byte, or four bits, for every pixel ----
			const Uint32 at = text ? ((id << 6) + (((attr & 0x80) ? 7 - y : y) + y_offset) * 8) & 0x7FFF8U : bitmap_cell & 0xFFFF8U;
			Uint8 bytes[8];
			const Uint8 *data = main_ram + at;
			const bool masked = !visible || !(rows & (1 << y)), exclusive = alpha && reverse;
			if (XEMU_UNLIKELY(at >= CHIP_RAM_SIZE || masked || exclusive || underline || !text)) {
				for (int i = 0; i < 8; i++) {
					bytes[i] = chip_ram(text ? at + i : at + ((y + i) & 7));
					if (exclusive)
						bytes[i] ^= 0xFF;
					else if (masked)
						bytes[i] = 0;
					if (underline)
						bytes[i] = 0xFF;
				}
				data = bytes;
			}
			const bool reversed = inverse && !alpha;	// the transparent pixels take the colour of the character
			const Uint32 zero = RB_SOLID | (force_fg ? RB_FG : 0) | (reversed ? fg : bg) | ((reversed && !nibbles) ? 0 : alt);
			rb_background = bg;
			if (XEMU_UNLIKELY(alpha)) {
				special = true;
				const Uint32 clear = alt | fg | ((force_fg && !force_bg) ? RB_FG : 0), solid = alt | fg | (force_bg ? 0 : RB_FG);
				for (int i = 0; i < width; i++) {
					Uint8 a;
					if (nibbles) {
						const Uint8 pair = data[hflip ? 7 - (i >> 1) : i >> 1];
						a = ((i & 1) != hflip) ? pair >> 4 : pair & 0x0F;
						a = (a << 4) | ((a & 1) ? 0x0F : 0);
					} else
						a = data[hflip ? 7 - i : i];
					out[i] = a ? ((Uint32)a << 16) | ((a & 0x80) ? solid : clear) : zero;
					if (!a)
						holes |= 1U << i;
				}
			} else if (nibbles) {
				const Uint32 high = lit | (fg & 0xF0), own = lit | fg;
				for (int i = 0; i < width; i++) {
					const Uint8 pair = data[hflip ? 7 - (i >> 1) : i >> 1];
					const Uint8 pixel = ((i & 1) != hflip) ? pair >> 4 : pair & 0x0F;
					out[i] = pixel ? (pixel == 0x0F ? own : high | pixel) : zero;
					if (!pixel)
						holes |= 1U << i;
				}
			} else {
				const Uint32 own = lit | fg;
				for (int i = 0; i < width; i++) {
					const Uint8 pixel = data[hflip ? 7 - i : i];
					out[i] = pixel ? (pixel == 0xFF ? own : lit | pixel) : zero;
					if (!pixel)
						holes |= 1U << i;
				}
			}
		} else {
			// ---- a bit, or two, for every pixel ----
			const Uint32 dark = RB_SOLID | alt | (force_fg ? 0 : RB_FG);
			Uint8 bits, colour_01 = 0, colour_10 = 0;
			bool from_rom = false;
			if (XEMU_LIKELY(text)) {
				const Uint32 at = (charset + id * 8 + ((attr & 0x80) ? 7 - y : y)) & 0xFFFFFU;
				if ((at >> 12) == 1 || (at >> 12) == 9) {	// the character ROM
					bits = char_ram[tall ? (at & 0x7FF) + (second_line ? 0x800 : 0) : at & 0xFFF];
					from_rom = true;
				} else
					bits = chip_ram(at);
			} else {
				const Uint32 at = bitmap_cell & 0xFFFFFU;
				if (XEMU_UNLIKELY(last_attributes.from_rom) && !((at >> 12) == 1 || (at >> 12) == 9)) {
					last_attributes.from_rom = false;
					painted.tokens = true;	// the next time the same line is all of the RAM
				}
				bits = last_attributes.from_rom ? char_ram[tall ? (at & 0x7FF) + (second_line ? 0x800 : 0) : at & 0xFFF] : chip_ram(at);
			}
			const Uint8 as_read = bits;
			if (inverse)
				bits = ~bits;
			if (!visible || !(rows & (1 << y)))
				bits = 0;
			if (underline)
				bits = 0xFF;
			if (hflip)
				bits = reverse_byte_table[bits];
			const bool multi = mcm && (!text || (col & 0x08));
			if (mcm) {
				if (ecm)
					fg = bg = 0;			// this mode does not exist: everything is black
				else if (text) {
					colour_01 = REG_MULTICOLOR_1;
					colour_10 = REG_MULTICOLOR_2;
					if (!mcm_8bit)
						fg &= 7;
				} else {
					colour_01 = wide ? lo : lo >> 4;
					colour_10 = wide ? hi : lo & 0x0F;
				}
			} else if (!text) {
				fg = ecm ? 0 : wide ? lo : lo >> 4;
				bg = ecm ? 0 : wide ? hi : lo & 0x0F;
			}
			rb_background = bg;
			if (XEMU_LIKELY(!multi)) {
				const Uint32 one = lit | fg, zero = dark | bg;
				if (XEMU_LIKELY(width == 8))
					for (int i = 0; i < 8; i++)
						out[i] = (bits & (0x80 >> i)) ? one : zero;
				else
					for (int i = 0; i < width; i++)
						out[i] = (bits & (0x80 >> i)) ? one : zero;
				if (!paint_background)
					holes = reverse_byte_table[(Uint8)~bits];
			} else {
				const Uint32 cells[4] = { dark | bg, lit | colour_01, lit | colour_10, lit | fg };
				if (XEMU_UNLIKELY(width == 1)) {	// there is no pair to paint: the VIC-IV writes again what it has in its hands
					out[0] = (hflip && !from_rom) ? cells[(as_read & 1) ? 3 : 0] : (*hand & ~RB_ALT) | alt;
					if (hand == &in_hand)
						painted.tokens = true;	// the next time it can be something else, even in the same line of pixels
				} else {
					width &= ~1;
					for (int i = 0; i < width; i++)
						out[i] = cells[(bits >> (6 - (i & 6))) & 3];
				}
				if (!paint_background) {	// the second pixel of a pair is painted, or not, looking at the pair after it
					if (width == 1)
						holes = !(bits & 0xC0);
					else
						for (int i = 0; i < width; i++)
							if (!(((bits << 2) >> (8 - ((i + 1) & 14))) & 3))
								holes |= 1U << i;
				}
			}
		}
		if (XEMU_LIKELY(direct)) {
			last_painted = addr = start + width - 1;
			hand = rb + addr;
			continue;
		}
		around = true;
		for (int i = 0; i < width; i++) {
			if (addr != RB_SIZE - 2 || wrap)
				addr = (addr + 1) & (RB_SIZE - 1);
			if (paint_background || !(holes & (1U << i)))
				rb[addr] = out[i];
		}
		last_painted = addr;
		hand_hole = out[width - 1];
		hand = &hand_hole;
	}
	in_hand = *hand;
	if (text && wide && !short_line && screen_row[screen & (RB_SIZE - 1)] == 0xFF && screen_row[(screen + 1) & (RB_SIZE - 1)] == 0xFF) {	// the $FFFF just after the last character counts
		short_line = true;
		short_line_length = screen + 2;
		screen += 2;
		colour += 2;
	}
	if (text) {				// the VIC-IV has read one character more, without painting it (or the $FFFF)
		const Uint8 col = colour_ram[(short_line ? colour - 1 : colour + (wide ? 1 : 0)) & 0x7FFF];
		const bool blinking = attributes && !mcm && (col & 0x10), on = attributes && !mcm && (!(col & 0x10) || blink_phase);
		const unsigned int extra = short_line ? screen - 2 : screen;
		const Uint8 lo = screen_row[extra & (RB_SIZE - 1)], hi = wide ? screen_row[(extra + 1) & (RB_SIZE - 1)] & 0x1F : 0;
		const unsigned int id = ((ecm ? (lo & 0x3F) | ecm_block : lo) | (hi << 8)) + ((next_glyph && ((fcm_high && hi) || fcm_low) && !(colour_ram[(short_line ? colour - 2 : colour) & 0x7FFF] & 0x10)) ? 1 : 0);
		ecm_block = id & 0xC0;
		const Uint32 from = ((charset + id * 8 + y) & 0xFFFFFU) >> 12;
		last_attributes.from_rom = !(hi ? fcm_high : fcm_low) && (from == 1 || from == 9);
		last_attributes.hidden = blinking && !(col & 0xE0) && !blink_phase;
		last_attributes.reverse = on && (col & 0x20);
		last_attributes.bold = on && (col & 0x40);
		last_attributes.underline = on && (col & 0x80) && y == 7;
	}
	painted.was_short = short_line;
	if (XEMU_UNLIKELY(nothing))
		return false;
	rb_max = last_painted;
	painted.cells = around ? RB_SIZE : (addr + 1) & (RB_SIZE - 1);
	vic4_note_paint(half, special);
	return true;
}


/* At the end of every raster line (of the even ones only, if $D051.6 is set): the characters of the next one */
static void vic4_fetch_next_line ( void )
{
	static unsigned int id_counter = 0;
	const int scale = REG_CHRYSCL, half = rb_half ^ ((vic_registers[0x51] & 0x80) ? 1 : 0);
	const unsigned int card = first_card;
	const bool second_line = (chargen_y_hold == chargen_y), new_row = (prev_first_card != (int)card), was_short = short_line;
	const unsigned int advance = was_short ? short_line_length : LINESTEP_BYTES;
	rb_half ^= 1;
	rb_max_hold = rb_max;
	chargen_y_hold = chargen_y;
	prev_first_card = card;
	short_line = false;
	/* Can the characters be seen in one of the next lines? If not, nothing is painted: the VIC-IV paints the same line of pixels again and again. (The buffer can be shown one paint later, $D051.7, and
	   there are paints in the even lines only with $D051.6.) But after the end of the text, at the beginning of the frame and when a register changes it is done once for each buffer: the first line of
	   the text can leave some of these cells as they are, or a program can move the text to the next line. */
	if (!before_chargen)
		paints_left = 4;
	else if (paints_left < 2 && painted.change != vic4_paint_changes)
		paints_left = 2;
	const bool useful = !before_chargen || (ycounter < CHARGEN_Y_START && ycounter + 5 >= CHARGEN_Y_START) || paints_left-- > 0;
	const bool bitplanes = vic_registers[0x31] & 0x10;
	if (new_row) {
		row_ended = false;
		/* (voce 773) badline_toggle: the VIC-IV stops the CPU, if it is slow, while it reads the screen RAM */
		const int line = vic2_line_counter();
		if (REG_DISPLAYENABLE && (!vertical_border || just_before_chargen) && line >= 40 && line < 248)
			vic4_badlines++;
		if (useful && !bitplanes) {
			const bool two_bytes = REG_16BITCHARSET;
			const Uint32 from = SCREEN_ADDR + ((two_bytes && REG_BMM) ? card * 2 : card);
			const unsigned int chars = REG_CHRCOUNT ? REG_CHRCOUNT : RB_SIZE, bytes = two_bytes ? chars * 2 : chars;
			const Uint32 at = from & 0xFFFFFU;
			if (XEMU_LIKELY(bytes <= RB_SIZE && at + bytes <= CHIP_RAM_SIZE))
				memcpy(screen_row, main_ram + at, bytes);
			else
				for (unsigned int i = 0; i < bytes; i++)
					screen_row[i & (RB_SIZE - 1)] = chip_ram((from + i) & 0xFFFFFU);
		}
	}
	if (bitplanes || !useful)
		painted.valid = false;
	else if (painted.valid && !new_row && second_line && !painted.tokens && !row_ended && painted.change == vic4_paint_changes && painted.blink == blink_phase && !(vic_registers[0x7A] & 0x10)) {
		// the same line of pixels again: a copy is the same as a paint
		if (XEMU_LIKELY(painted.cells)) {
			memcpy(raster_buffer[half], raster_buffer[half ^ 1], painted.cells * sizeof(Uint32));
			rb_info[half].id = (rb_max < painted.cells) ? rb_info[half ^ 1].id : ++id_counter;
			vic4_note_paint(half, rb_info[half ^ 1].special);
		}
		short_line = painted.was_short;
	} else {
		painted.valid = vic4_paint_characters(half, card, second_line);
		if (XEMU_LIKELY(painted.valid))
			rb_info[half].id = ++id_counter;
		painted.change = vic4_paint_changes;
		painted.blink = blink_phase;
	}
	// ---- the line of pixels after this one ----
	const bool bump_now = bump_row;
	const Uint8 y_now = chargen_y;
	bump_row = false;
	chargen_y = chargen_y_next;
	if (chargen_y_sub == scale) {
		// which line of the character should it be, counting from the first one of the screen? The VIC-IV starts a new character there, anyway
		const int from = CHARGEN_Y_START;
		int since = 0;
		if (REG_V400) {
			if (ycounter >= from)
				since = (ycounter - from + 1) & 7;
		} else if ((ycounter >> 1) >= from)
			since = ((ycounter >> 1) - from + ((from >> 1) & 7) + 1) & 7;
		if (chargen_y_next == 7)
			bump_row = true;
		chargen_y_next = (since == (scale ? 7 : 6)) ? 0 : (chargen_y_next + 1) & 7;
		chargen_y_sub = (scale == 2 && (y_now & 1)) ? 1 : 0;
	} else
		chargen_y_sub = (chargen_y_sub + 1) & 0x1F;
	if (bump_now) {
		bump_row = false;
		if (!before_chargen) {
			first_card = (first_card + advance) & 0xFFFF;
			if (display_row++ == display_row_count)
				stop_chargen = 3;	// the characters end in two lines
		}
	}
}


/* Before the characters begin (or after their end) the VIC-IV stays on the first line of pixels, and reads the screen RAM in every line */
static void vic4_hold_first_line ( void )
{
	if (before_chargen && !just_before_chargen) {
		chargen_y = 0;
		chargen_y_next = REG_CHRYSCL ? 0 : 1;
		chargen_y_sub  = REG_CHRYSCL ? 1 : 0;
		prev_first_card = -1;
	}
}


/* What happens when the raster is on some line. The registers can change during the line, so it is done at the beginning and at the end of it. */
static void vic4_vertical_events ( void )
{
	const int from = CHARGEN_Y_START, just_before = (from - 1) & 0xFFF;
	if (ycounter == BORDER_Y_BOTTOM)
		vertical_border = true;
	if (ycounter == BORDER_Y_TOP)
		vertical_border = false;
	if (!ycounter)
		before_chargen = true;
	else if (ycounter == from)
		before_chargen = false;
	if (ycounter < just_before)
		before_chargen = true;
	just_before_chargen = (ycounter == just_before);
	vic4_hold_first_line();
}


/* ---- SPRITES (sprite.vhdl) ----
   Once a sprite has started it goes on until its last row, whatever is written into its Y register and even if it is switched off for a while; its X register instead counts in every line. */

static void vic4_fetch_sprite ( const int n )
{
	const int bytes_per_row = SPRITE_EXTWIDTH(n) ? 8 : 3;
	const int offset = sprites[n].drawing ? ((sprites[n].row + 1) * bytes_per_row) & 0x3FF : 0;	// ten bits: after 128 rows of eight bytes it begins again
	const bool follow = vic_registers[0x7A] & 0x08;	// the pointer is read again for every row
	Uint32 at = sprites[n].base + offset;
	if (!sprites[n].drawing || follow) {
		const Uint32 list = SPRITE_POINTER_ADDR & 0xFFFFFU;
		if (SPRITE_16BITPOINTER) {
			const Uint32 pointer = (list & 0xFFFF0U) + n * 2;
			sprites[n].base = (((chip_ram(pointer + 1) & 0x3F) << 8) | chip_ram(pointer)) << 6;
			at = sprites[n].base + offset;
		} else {
			const Uint32 bank = list & 0xC000U;
			sprites[n].base = bank | (chip_ram((list & 0xFFFF8U) + n) << 6);
			at = bank | ((sprites[n].base + offset) & 0x3FFFU);
		}
	}
	for (int i = 0; i < 8; i++)
		sprites[n].data[i] = chip_ram((at + i) & 0xFFFFFU);
	sprites[n].loaded = true;
}


static void vic4_sprites_line_begins ( void )
{
	bool new_raster = false;
	if (ycounter && !(ycounter & 1)) {
		const int count = vicii_first_raster + (ycounter >> 1), last = VICII_LAST_RASTER;
		const int raster = ((count > last ? last : count) == last + 2 - REG_SPRITE_Y_ADJUST) ? 0 : (count - 2 + REG_SPRITE_Y_ADJUST) & 0x1FF;
		new_raster = (raster != sprite_raster);
		sprite_raster = raster;
	}
	sprites_enabled_before = REG_SPRITE_ENABLE;
	sprites_stale |= ~(REG_SPRITE_ENABLE | sprites_alive);
	const Uint8 mask = REG_SPRITE_ENABLE | sprites_alive;
	if (XEMU_LIKELY(!mask))
		return;
	for (int n = 0; n < 8; n++) {
		if (!(mask & (1 << n)))
			continue;
		sprites[n].before = sprites[n].drawing || sprites[n].top;
		if (!(SPRITE_V400(n) || new_raster)) {
			if (sprites[n].drawing)
				memcpy(sprites[n].bits, sprites[n].last, 8);
			continue;
		}
		const bool top = (SPRITE_POS_Y(n) == (SPRITE_V400(n) ? ycounter : sprite_raster));
		const bool go = sprites[n].drawing || sprites[n].top;
		sprites[n].collides = go || top;
		if (!top && !go)
			continue;
		sprites_stale &= ~(1 << n);
		if (!sprites[n].drawing || !sprites[n].loaded)
			vic4_fetch_sprite(n);		// the first row: the VIC-IV has read it at the end of the line before
		if (go) {
			if (sprites[n].toggle || !SPRITE_VERT_2X(n)) {
				sprites[n].row = (sprites[n].row + 1) & 0xFF;
				memcpy(sprites[n].bits, sprites[n].data, 8);
				memcpy(sprites[n].last, sprites[n].data, 8);
			} else {
				memcpy(sprites[n].bits, sprites[n].last, 8);
				if (top) {
					memcpy(sprites[n].last, sprites[n].data, 8);
					if (!sprites[n].top)
						sprites[n].row = 0;
				}
			}
			sprites[n].toggle = !sprites[n].toggle;
		} else {
			sprites[n].row = 0;
			sprites[n].toggle = false;
			memcpy(sprites[n].bits, sprites[n].data, 8);
			memcpy(sprites[n].last, sprites[n].data, 8);
		}
		sprites[n].top = top;
		if (top && (REG_SPRITE_ENABLE & (1 << n)) && (!SPRITE_EXTHEIGHT(n) || REG_SPRHGHT)) {	// it starts now: a program can move it to another line just after
			sprites[n].drawing = true;
			sprites_alive |= 1 << n;
		}
	}
}


/* Which sprites are in this line, with the registers as they are now */
static Uint8 vic4_sprites_of_line ( void )
{
	const Uint8 enabled = REG_SPRITE_ENABLE;
	Uint8 mask = enabled | sprites_alive, active = 0;
	if (XEMU_LIKELY(!mask))
		return 0;
	sprites_alive = 0;
	for (int n = 0; n < 8; n++) {
		const Uint8 bit = 1 << n;
		if (!(mask & bit))
			continue;
		const bool top = (SPRITE_POS_Y(n) == (SPRITE_V400(n) ? ycounter : sprite_raster));
		if (top && !sprites[n].top) {
			sprites[n].row = 0;
			sprites[n].toggle = false;
			if ((!(sprites_enabled_before & bit) || (sprites_stale & bit)) && !sprites[n].drawing) {	// switched on in its first line, or moved there: the VIC-IV has read its first row, even if it was off
				vic4_fetch_sprite(n);
				sprites_stale &= ~bit;
				memcpy(sprites[n].last, sprites[n].data, 8);
			}
			memcpy(sprites[n].bits, sprites[n].last, 8);
		}
		sprites[n].top = top;
		const int height = SPRITE_EXTHEIGHT(n) ? REG_SPRHGHT : 21;
		if (sprites[n].row == height) {
			sprites[n].drawing = false;
			sprites[n].row = 0;
		}
		if (top && (enabled & bit) && height)
			sprites[n].drawing = true;
		if (top)
			sprites[n].collides = true;
		const bool here = sprites[n].drawing || top;
		if (here)
			sprites_alive |= bit;
		if ((enabled & bit) && (XEMU_LIKELY(SPRITE_POS_X(n)) ? here : sprites[n].before))
			active |= bit;
	}
	return active;
}


/* Draw one sprite: into the picture, or into "line_cells" and "line_sprites" when the line needs more than that */
static void vic4_draw_sprite ( const int n, const int left, const int right, const bool special )
{
	const Uint8 *const bits = sprites[n].bits, mask = 1 << n;
	const bool sixteen = SPRITE_16COLOR(n), multi = !sixteen && SPRITE_MULTICOLOR(n), planes = !sixteen && SPRITE_BITPLANE_ENABLE(n), tiled = REG_SPRTILEN & mask, behind = SPRITE_IS_BACK(n);
	const int steps = sixteen ? 16 : SPRITE_EXTWIDTH(n) ? 64 : 24, step = (REG_SPR640 ? 1 : 2) * (SPRITE_HORZ_2X(n) ? 2 : 1);
	const Uint8 transparent = SPRITE_COLOR_4BIT(n), sixteen_base = (n << 4) | (SPRITE_BITPLANE_ENABLE(n) ? 0x80 : 0);
	const Uint8 colours[4] = { 0, SPRITE_MULTICOLOR_1, SPRITE_COLOR(n), SPRITE_MULTICOLOR_2 };
	int x = REG_SPR640 ? SPRITE_POS_X(n) + 1 : SPRITE_POS_X(n) * 2 + SPRITE_FIRST_X;
	const int end = x + steps * step;		// it can be after the last pixel of the picture
	const int start = SPRITE_POS_X(n) ? x : 0;	// at 0 the first pixel begins with the line
	const bool collides = sprites[n].collides;
	const Uint8 late = vic_registers[0x6F] >> 7;	// in NTSC the sprites are one clock (a third of a pixel) after the characters: they touch the next pixel too
	const int first = left && late ? left - 1 : left;
	Uint8 with_sprites = 0, with_characters = 0;
	for (int i = 0; x < TEXTURE_WIDTH && (tiled || i < steps); i++, x += step) {
		Uint8 colour, value;
		if (sixteen) {
			value = bits[(i >> 1) & 7];
			value = (i & 1) ? value & 0x0F : value >> 4;
			if (value == transparent)
				continue;
			colour = sixteen_base | value;
		} else {
			if (multi)
				value = (bits[(i >> 3) & 7] >> (6 - (i & 6))) & 3;
			else
				value = (bits[(i >> 3) & 7] & (0x80 >> (i & 7))) ? 2 : 0;
			if (!value)
				continue;
			colour = colours[value];
		}
		int p = i ? x : start;
		if (XEMU_LIKELY(!planes)) {
			const Uint32 pixel = spritepalette[colour];
			const int to = x + step < right ? x + step : right;
			for (p = p < first ? first : p; p < to; p++) {
				if (collides) {
					const Uint8 others = sprite_map[p];
					with_sprites |= others;
					sprite_map[p] = others | mask;
					with_characters |= is_fg[p] | (is_fg[p + 1] & late);
				}
				if (p >= left && (!behind || !is_fg[p])) {
					if (special)
						line_sprites[p] = 0x100 | colour | (n << 9);
					else
						pixel_raster_start[p] = pixel;
				}
				if (special)
					line_lit[p] |= mask;
			}
		} else {	// it does not cover: it inverts bits of the colour which is there, on the borders too
			const Uint8 flip = multi ? value << ((n & 3) * 2) : mask;
			for (; p < x + step && p < TEXTURE_WIDTH; p++) {
				if (collides && p >= first && p < right) {
					const Uint8 others = sprite_map[p];
					with_sprites |= others;
					sprite_map[p] = others | mask;
					with_characters |= is_fg[p] | (is_fg[p + 1] & late);
				}
				line_cells[p] ^= flip;
				line_sprites[p] ^= flip;
			}
		}
	}
	if (!tiled && end < RASTER_LINE_END)
		sprites[n].collides = sprites[n].top;
	if (with_sprites)
		vic_registers[0x1E] |= with_sprites | mask;
	if (with_characters)
		vic_registers[0x1F] |= mask;
}


/* ---- FROM THE CELLS TO THE COLOURS ---- */

static XEMU_INLINE Uint32 vic4_blend ( const Uint32 over, const Uint32 under, const unsigned int alpha )
{
	// ghdl_alpha_blend.vhdl: over * alpha + under * (256 - alpha), two channels at a time
	const Uint32 rb = (((over & 0x00FF00FFU) * alpha + (under & 0x00FF00FFU) * (256 - alpha)) >> 8) & 0x00FF00FFU;
	const Uint32 ag = (((over >> 8) & 0x00FF00FFU) * alpha + ((under >> 8) & 0x00FF00FFU) * (256 - alpha)) & 0xFF00FF00U;
	return rb | ag | black_colour;
}


/* The background which shows through a pixel: it always comes from the same palette bank, whatever the one of the character was */
static XEMU_INLINE Uint32 vic4_background_of ( const Uint8 colour, const unsigned int bank )
{
	return vic_palettes[((colour < 16 && !(vic_registers[0x30] & 4)) ? 0x300 : bank << 8) + rb_background];
}


static void vic4_show_cells ( const bool with_sprites, const int right )
{
	const bool blend = vic_registers[0x54] & 0x80;
	const Uint8 seen_through = (blend && vic_registers[0x75] != 0xFF) ? vic_registers[0x74] : 0;
	/* In NTSC the sprites are one clock after the characters, and so is the choice of the palette. With the blending on this can be seen: where in the first clock of a pixel there is still a sprite of the
	   one before, with the foreground and the border of the new one, the palette is always the main one */
	const bool late = with_sprites && blend && (vic_registers[0x6F] & 0x80);
	for (int x = 0; x < TEXTURE_WIDTH; x++) {
		const Uint32 cell = line_cells[x];
		if (with_sprites && (line_sprites[x] & 0x100)) {
			const Uint8 colour = line_sprites[x];
			const Uint32 pixel = spritepalette[colour];
			pixel_raster_start[x] = (seen_through & (1 << (line_sprites[x] >> 9))) ?
				vic4_blend(pixel, vic4_background_of(colour, (vic_registers[0x70] >> 2) & 3), vic_registers[0x75]) : pixel;
		} else {
			const bool after = late && x && x != right && (line_lit[x - 1] & ~(is_fg[x] ? vic_registers[0x1B] : 0));
			const Uint32 pixel = ((cell & RB_ALT) && !after ? altpalette : palette)[cell & 0xFF];
			const unsigned int alpha = (cell >> 16) & 0xFF;
			pixel_raster_start[x] = (blend && alpha != 0xFF) ?
				vic4_blend(pixel, vic4_background_of(cell & 0xFF, vic_registers[0x70] & 3), alpha) : pixel;
		}
	}
}


/* The eight bitplanes of the VIC-III: 320 or 640 pixels and 200 lines, always in the same place but for the offsets of $D03E and $D03F. They count the lines as the sprites do.
   (bitplanes.vhdl: they start in the raster line 51 + $D03F and end 200 lines after it.) */
static void vic4_bitplanes_line_begins ( void )
{
	if ((vic_registers[0x31] & 0x10) && sprite_raster == ((51 + vic_registers[0x3F]) & 0xFF))
		bitplanes_drawing = true;
	if (sprite_raster == 51 + (Sint8)vic_registers[0x3F] + 200)
		bitplanes_drawing = false;
}


static void vic4_bitplane_cells ( void )
{
	const int h640 = REG_H640 ? 1 : 0, width = h640 ? 640 : 320, scale = h640 ? 0 : 1;
	const int start = (h640 ? 85 : 77) + ((Sint8)vic_registers[0x3E] << scale);
	int line = sprite_raster - (51 + (Sint8)vic_registers[0x3F]);
	if (!bitplanes_drawing)
		return;
	if (line < 0)
		line = 0;
	const Uint32 offset = (line >> 3) * width + (line & 7);
	const int shift = (REG_V400 && (ycounter & 1)) ? 8 : 12;	// V400: the odd lines have their own addresses
	const Uint8 address_bits = (h640 ? 12 : 14) << (12 - shift), enabled = vic_registers[0x32], complement = vic_registers[0x3B];
	const Uint8 *plane[8];
	for (int n = 0; n < 8; n++)
		plane[n] = bitplane_bank_p + ((vic_registers[0x33 + n] & address_bits) << shift) + ((n & 1) ? 0x10000 : 0) + offset;
	for (int column = 0; column < width; column += 8) {
		const int x = start + (column << scale);
		if (x >= TEXTURE_WIDTH || x + (8 << scale) <= 0)
			continue;
		Uint64 t = 0, s;
		for (int n = 0; n < 8; n++)
			t |= (Uint64)plane[n][column] << (n * 8);
		s = (t ^ (t >>  7)) & 0x00AA00AA00AA00AAULL; t ^= s ^ (s <<  7);	// from a byte for each plane to a byte for each pixel
		s = (t ^ (t >> 14)) & 0x0000CCCC0000CCCCULL; t ^= s ^ (s << 14);
		s = (t ^ (t >> 28)) & 0x00000000F0F0F0F0ULL; t ^= s ^ (s << 28);
		for (int i = 0; i < 8; i++, t <<= 8) {
			const Uint8 colour = ((Uint8)(t >> 56) & enabled) ^ complement;
			const Uint32 cell = colour | RB_SOLID | ((colour & 4) ? RB_FG : 0) | (last_cell & RB_ALT);
			for (int p = x + (i << scale); p < x + ((i + 1) << scale); p++)
				if (p >= 0 && p < TEXTURE_WIDTH)
					line_cells[p] = cell;
		}
	}
}


/* The cell of every pixel of the line, before the sprites */
static void vic4_line_to_cells ( const int left, const int right, const bool characters )
{
	const Uint32 *const cells = raster_buffer[rb_half];
	const Uint32 border = REG_BORDER_COLOR | RB_SOLID, screen = REG_SCREEN_COLOR;
	Uint32 last = last_cell;
	int x = 0;
	if (XEMU_UNLIKELY(vic_registers[0x31] & 0x10)) {	// the bitplanes cover the borders too; everywhere else there is the colour of the border
		for (; x < TEXTURE_WIDTH; x++)
			line_cells[x] = border | (last & RB_FLAGS);
		vic4_bitplane_cells();
	} else {
		for (; x < left; x++)
			line_cells[x] = border | (last & RB_FLAGS);
		last = (last & RB_FLAGS) | RB_SOLID;
		if (characters) {
			const int from = CHARGEN_X_START, scale = REG_H640 ? REG_CHARXSCALE : REG_CHARXSCALE >> 1;
			unsigned int cell = 0;
			int part = scale;
			for (; x < right && x < from; x++)
				line_cells[x] = screen | last;
			for (int p = from; p < right && cell <= rb_max_shown; p++) {
				if (p >= x) {
					line_cells[p] = last = cells[cell];
					x = p + 1;
				}
				if (part >= 240) {
					part -= 240;
					cell += 2;
				} else if (part >= 120) {
					part -= 120;
					cell++;
				}
				part = (part + scale) & (RB_SIZE - 1);
				cell &= RB_SIZE - 1;
			}
		}
		for (; x < right; x++)
			line_cells[x] = screen | (last & ~0xFFU);
	}
	for (; x < TEXTURE_WIDTH; x++)
		line_cells[x] = border | (last & RB_FLAGS);
	last_cell = last;
}


static XEMU_INLINE void fill_pixels ( Uint32 *p, const Uint32 *const end, const Uint32 colour )
{
	while (p < end)
		*p++ = colour;
}


/* The picture of one raster line, with everything but the sprites when "special" is not set */
static void vic4_show_line ( const int left, const int right, const bool characters, const bool with_sprites, const bool special )
{
	Uint32 *const line = pixel_raster_start;
	const bool bitplanes = vic_registers[0x31] & 0x10, closed = (left >= right) && !(bitplanes && bitplanes_drawing);
	const unsigned int id = characters ? rb_info[rb_half].id : 0;
	if (XEMU_UNLIKELY(special)) {
		memset(line_sprites, 0, sizeof line_sprites);
		memset(line_lit, 0, sizeof line_lit);
		vic4_line_to_cells(left, right, characters);
		for (int x = left; x < right; x++)
			is_fg[x] = (line_cells[x] & RB_FG) ? 1 : 0;
		shown.pixels = NULL;
		return;
	}
	if (
		shown.pixels && shown.id == id && shown.characters == characters && shown.closed == closed && shown.change == vic4_changes && shown.palette_change == vic4_palette_changes &&
		shown.cell_before == last_cell && (!characters || shown.max == rb_max_shown) && (!with_sprites || shown.fg) && !bitplanes
	) {
		memcpy(line, shown.pixels, sizeof line_without_sprites);	// the same as the line before
		last_cell = shown.cell_after;
	} else {
		shown.id = id;
		shown.max = rb_max_shown;
		shown.characters = characters;
		shown.closed = closed;
		shown.change = vic4_changes;
		shown.palette_change = vic4_palette_changes;
		shown.cell_before = last_cell;
		shown.fg = with_sprites;
		const int scale = REG_CHARXSCALE, from = CHARGEN_X_START;
		if (closed)
			fill_pixels(line, line + TEXTURE_WIDTH, ((last_cell & RB_ALT) ? altpalette : palette)[REG_BORDER_COLOR]);
		else if (characters && scale == 120 && !bitplanes && !((vic_registers[0x54] & 0x80) && (rb_info[rb_half].special || (last_cell & RB_SOLID) != RB_SOLID))) {
			// the usual line: cells of one or two pixels, solid colours
			const Uint32 *const both[2] = { palette, altpalette }, *const pal = both[(last_cell / RB_ALT) & 1], *const cells = raster_buffer[rb_half];
			const bool one_palette = !rb_info[rb_half].special;
			const int twice = REG_H640 ? 0 : 1, start = from < left ? left : from > right ? right : from;
			int end = from + ((rb_max_shown + 1) << twice), x = start;
			if (end > right)
				end = right;
			if (with_sprites) {
				memset(is_fg + left, (last_cell & RB_FG) ? 1 : 0, start - left);
				const Uint32 *cell = cells + ((start - from) >> twice);
				int p = start;
				if (twice) {
					if ((p - from) & 1 && p < end)
						is_fg[p++] = (*cell++ / RB_FG) & 1;
					for (; p + 1 < end; p += 2)
						is_fg[p] = is_fg[p + 1] = (*cell++ / RB_FG) & 1;
					if (p < end)
						is_fg[p] = (*cell / RB_FG) & 1;
				} else
					while (p < end)
						is_fg[p++] = (*cell++ / RB_FG) & 1;
			}
			fill_pixels(line, line + left, pal[REG_BORDER_COLOR]);
			fill_pixels(line + left, line + start, pal[REG_SCREEN_COLOR]);
			if (end > start) {
				const Uint32 *cell = cells + ((x - from) >> twice);
				if (XEMU_UNLIKELY(!one_palette)) {
#define PIXEL_OF(c)	both[((c) / RB_ALT) & 1][(c) & 0xFF]
					if (twice) {
						if ((x - from) & 1) {
							line[x++] = PIXEL_OF(*cell);
							cell++;
						}
						for (; x + 1 < end; x += 2, cell++)
							line[x] = line[x + 1] = PIXEL_OF(*cell);
						if (x < end)
							line[x++] = PIXEL_OF(*cell);
					} else
						for (; x < end; cell++)
							line[x++] = PIXEL_OF(*cell);
#undef PIXEL_OF
				} else if (twice) {
					if ((x - from) & 1)
						line[x++] = palette[*cell++ & 0xFF];
					for (; x + 1 < end; x += 2)
						line[x] = line[x + 1] = palette[*cell++ & 0xFF];
					if (x < end)
						line[x++] = palette[*cell & 0xFF];
				} else
					while (x < end)
						line[x++] = palette[*cell++ & 0xFF];
				last_cell = cells[(end - 1 - from) >> twice];
			}
			const Uint32 *const after = both[(last_cell / RB_ALT) & 1];
			if (with_sprites && x < right)
				memset(is_fg + x, (last_cell & RB_FG) ? 1 : 0, right - x);
			fill_pixels(line + x, line + right, after[REG_SCREEN_COLOR]);
			fill_pixels(line + right, line + TEXTURE_WIDTH, after[REG_BORDER_COLOR]);
		} else {
			vic4_line_to_cells(left, right, characters);
			if (with_sprites)
				for (int x = left; x < right; x++)
					is_fg[x] = (line_cells[x] & RB_FG) ? 1 : 0;
			vic4_show_cells(false, right);
		}
		shown.cell_after = last_cell;
		shown.pixels = line;
	}
	if (XEMU_UNLIKELY(with_sprites && shown.pixels == line)) {
		memcpy(line_without_sprites, line, sizeof line_without_sprites);
		shown.pixels = line_without_sprites;
	} else if (!with_sprites)
		shown.pixels = line;
}


bool vic4_render_scanline ( void )
{
	pixel_raster_start = pixel_start + ycounter * TEXTURE_WIDTH;
	vic4_vertical_events();
	const Uint8 active = vic4_sprites_of_line();
	vic4_bitplanes_line_begins();
	const bool open = !vertical_border && REG_DISPLAYENABLE && border_x_left < border_x_right && border_x_left < TEXTURE_WIDTH;
	const int left = open ? border_x_left : TEXTURE_WIDTH, right = open && border_x_right < TEXTURE_WIDTH ? border_x_right : TEXTURE_WIDTH;
	const bool planes = active & ~vic_registers[0x6B] & (REG_SPRBPMEN_4_7 << 4 | REG_SPRBPMEN_0_3);
	const bool with_sprites = active && (open || planes);
	const bool alternate = (vic_registers[0x6F] & 0x80) && (rb_info[rb_half].special || (last_cell & RB_ALT));
	const bool special = with_sprites && (planes || (((active & vic_registers[0x74]) || alternate) && (vic_registers[0x54] & 0x80)));	// sprites which change what they cover, or which let it be seen
	vic4_show_line(left, right, !before_chargen || just_before_chargen, with_sprites, special);
	if (XEMU_UNLIKELY(with_sprites)) {
		memset(sprite_map, 0, sizeof sprite_map);
		is_fg[right] = 0;
		if (left)
			is_fg[left - 1] = 0;
		for (int n = 7; n >= 0; n--)
			if (active & (1 << n))
				vic4_draw_sprite(n, left, right, special);
		if (special)
			vic4_show_cells(true, right);
	}
	/* BMC64-NG (26 dicembre 2026, voce 665): these flags are only cleared by writing $D019 (viciv.vhdl) */
	if (vic_registers[0x1E])		// sprite-sprite collision
		interrupt_status |= 4;
	if (vic_registers[0x1F])		// sprite-foreground collision
		interrupt_status |= 2;
	if (XEMU_UNLIKELY(configdb.show_scanlines && (ycounter & 1) && !REG_V400)) {	// PALEMU: the odd lines are darker
		for (int x = 0; x < TEXTURE_WIDTH; x++)
			pixel_raster_start[x] = ((pixel_raster_start[x] >> 1) & 0x7F7F7F7FU) | black_colour;
		if (shown.pixels == pixel_raster_start)
			shown.pixels = NULL;
	}

	if (XEMU_UNLIKELY(ycounter == debug_y && debug_x_real < TEXTURE_WIDTH)) {
		const Uint32 pix = pixel_raster_start[debug_x_real];
		vic_pixel_readback_result[1] = (pix >> sdl_pix_fmt->Rshift) & 0xFF;	// red channel
		vic_pixel_readback_result[2] = (pix >> sdl_pix_fmt->Gshift) & 0xFF;	// green channel
		vic_pixel_readback_result[3] = (pix >> sdl_pix_fmt->Bshift) & 0xFF;	// blue channel
		debug_x_crosshair = debug_x_real;
		debug_y_crosshair = debug_y;
	}

	// ---- the end of the line: the characters and the sprites of the next one ----
	const bool two_lines = vic_registers[0x51] & 0x40;
	if (!two_lines || !(ycounter & 1)) {
		vic4_fetch_next_line();
		vic4_hold_first_line();
	}
	if (XEMU_UNLIKELY(sprites_alive) && (!two_lines || (ycounter & 1)))	// after the paint, which can take almost two lines with $D051.6
		for (int n = 0; n < 8; n++)
			if (sprites[n].drawing)
				vic4_fetch_sprite(n);

	// ---- the next line ----
	const int last_line_counter = vic2_line_counter();
	ycounter++;
	bool end_of_frame = false;
	if (XEMU_UNLIKELY(ycounter == max_rasters)) {
		vic4_reset_display_counters();
		if (paints_left < 2)
			paints_left = 2;
		static int blink_frame_counter = 0;
		blink_frame_counter++;
		if (blink_frame_counter == VIC4_BLINK_INTERVAL) {
			blink_frame_counter = 0;
			blink_phase = !blink_phase;
		}
		shown.pixels = NULL;
		end_of_frame = true;
	}
	if (stop_chargen && --stop_chargen == 1)
		before_chargen = true;
	rb_max_shown = rb_max_hold;
	vic4_vertical_events();
	vic4_sprites_line_begins();
	logical_raster = get_logical_raster();
	SET_PHYSICAL_RASTER(ycounter);
	/* The raster interrupt comes at the beginning of the line: of the VIC-II, or of the VIC-IV if $D07A.7 is clear (with $D05D.6 one line later, as $D012) */
	const int compare = (compare_raster + ((vic_registers[0x5D] & 0x40) ? 1 : 0)) & 0x7FF;
	if (vic_registers[0x7A] & 0x80) {
		const int line_counter = vic2_line_counter();
		if (line_counter != last_line_counter && line_counter == (compare & 0x1FF))
			interrupt_status |= 1;
	} else if (ycounter == compare)
		interrupt_status |= 1;
	interrupt_checker();	// manage possible IRQs (sprite collision, raster IRQ): was part of check_raster_interrupt(), now it's a separate stuff!
	return end_of_frame;
}

#pragma GCC pop_options


/* --- AUX FUNCTIONS FOR NON-ESSENTIAL THINGS (query current text screen parameters for other components, put/get screen content as ASCII) --- */


// BMC64-NG (28 dicembre 2026, voce 773)
int vic4_query_physical_raster ( void )
{
	return ycounter;
}


int vic4_query_screen_width ( void )
{
	return REG_H640 ? 80 : 40;
}


int vic4_query_screen_height ( void )
{
	return (REG_V400 && !(REG_CHRYSCL == 0 && (vic_registers[0x51] & 0x40))) ? 50 : 25;
}


Uint8 *vic4_query_screen_address ( void )
{
	return main_ram + (SCREEN_ADDR & 0x7FFFF);
}


Uint8 *vic4_query_colour_address ( void )
{
	return colour_ram + COLOUR_RAM_OFFSET;
}


char *vic4_textshot ( void )
{
	char text[8192];
	char *result = xemu_cbm_screen_to_text(
		text,
		sizeof text,
		vic4_query_screen_address(),
		vic4_query_screen_width(),
		vic4_query_screen_height(),
		(vic_registers[0x18] & 2)	// lowercase font? try to auto-detect by checking selected address chargen addr, LSB
	);
	return result ? xemu_strdup(result) : NULL;
}


int vic4_textinsert ( const char *text )
{
	return xemu_cbm_text_to_screen(
		vic4_query_screen_address(),
		vic4_query_screen_width(),
		vic4_query_screen_height(),
		text,				// text buffer as input
		(vic_registers[0x18] & 2)	// lowercase font? try to auto-detect by checking selected address chargen addr, LSB
	);
}


void vic4_set_emulation_colour_effect ( int val )
{
	if (configdb.colour_effect != val) {
		if (val < 0)
			val = -val;	// negative value: to allow to set anyway, even if it was the previous one
		DEBUGPRINT("VIC4: setting XEMU-specific colour effect to %d" NL, val);
		configdb.colour_effect = val;
		vic4_revalidate_all_palette();
	}
}
