/*
 * vicii-draw-cycle.c - Cycle based rendering for the VIC-II emulation.
 *
 * Written by
 *  Daniel Kahlin <daniel@kahlin.net>
 *
 * This file is part of VICE, the Versatile Commodore Emulator.
 * See README for copyright notice.
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA
 *  02111-1307  USA.
 *
 */

#include "vice.h"



#ifdef VICII_TUTTO_INSIEME

#include <string.h>

#include "types.h"
#include "snapshot.h"
#include "vicii-chip-model.h"
#include "vicii-draw-cycle.h"
#include "viciitypes.h"

/* FIXME: this should probably happen at a different place */
/* enable patch proposed in bug #2164 */
#define SPRITESPLITPATCH 1

/* disable for debugging */
#define DRAW_INLINE inline

/* colors */
#define COL_NONE     0x10
#define COL_VBUF_L   0x11
#define COL_VBUF_H   0x12
#define COL_CBUF     0x13
#define COL_CBUF_MC  0x14
#define COL_D02X_EXT 0x15
#define COL_D020     0x20
#define COL_D021     0x21
#define COL_D022     0x22
#define COL_D023     0x23
#define COL_D024     0x24
#define COL_D025     0x25
#define COL_D026     0x26
#define COL_D027     0x27
#define COL_D028     0x28
#define COL_D029     0x29
#define COL_D02A     0x2a
#define COL_D02B     0x2b
#define COL_D02C     0x2c
#define COL_D02D     0x2d
#define COL_D02E     0x2e

/* foreground/background graphics */

static uint8_t gbuf_pipe0_reg = 0;
static uint8_t cbuf_pipe0_reg = 0;
static uint8_t vbuf_pipe0_reg = 0;
static uint8_t gbuf_pipe1_reg = 0;
static uint8_t cbuf_pipe1_reg = 0;
static uint8_t vbuf_pipe1_reg = 0;

static uint8_t xscroll_pipe = 0;
static uint8_t vmode11_pipe = 0;
static uint8_t vmode16_pipe = 0;
static uint8_t vmode16_pipe2 = 0;

/* gbuf shift register */
static uint8_t gbuf_reg = 0;
static uint8_t gbuf_mc_flop = 0;
static uint8_t gbuf_pixel_reg = 0;

/* cbuf and vbuf registers */
static uint8_t cbuf_reg = 0;
static uint8_t vbuf_reg = 0;

static uint8_t dmli = 0;

/* sprites */
static int sprite_x_pipe[8];
static uint8_t sprite_pri_bits = 0;
static uint8_t sprite_mc_bits = 0;
static uint8_t sprite_expx_bits = 0;

static uint8_t sprite_pending_bits = 0;
static uint8_t sprite_active_bits = 0;
static uint8_t sprite_halt_bits = 0;

/* sbuf shift registers */
static uint32_t sbuf_reg[8];
static uint8_t sbuf_pixel_reg[8];
static uint8_t sbuf_expx_flops;
static uint8_t sbuf_mc_flops;

/* border */
static int border_state = 0;

/* pixel buffer */
static uint8_t render_buffer[8];
static uint8_t pri_buffer[8];

static uint8_t pixel_buffer[8];

/* color resolution registers */
static uint8_t cregs[0x2f];
static uint8_t last_color_reg;
static uint8_t last_color_value;

static int bordo_fermo = 0;

void vicii_monitor_colreg_store(int reg, int value)
{
    bordo_fermo = 0;
    cregs[reg] = value;
    last_color_reg = reg;
    last_color_value = value;
}

/**************************************************************************
 *
 * SECTION  draw_graphics()
 *
 ******/

static const uint8_t colors[] = {
    COL_D021, COL_D021, COL_CBUF, COL_CBUF,         /* ECM=0 BMM=0 MCM=0 */
    COL_D021, COL_D022, COL_D023, COL_CBUF_MC,      /* ECM=0 BMM=0 MCM=1 */
    COL_VBUF_L, COL_VBUF_L, COL_VBUF_H, COL_VBUF_H, /* ECM=0 BMM=1 MCM=0 */
    COL_D021, COL_VBUF_H, COL_VBUF_L, COL_CBUF,     /* ECM=0 BMM=1 MCM=1 */
    COL_D02X_EXT, COL_D02X_EXT, COL_CBUF, COL_CBUF, /* ECM=1 BMM=0 MCM=0 */
    COL_NONE, COL_NONE, COL_NONE, COL_NONE,         /* ECM=1 BMM=0 MCM=1 */
    COL_NONE, COL_NONE, COL_NONE, COL_NONE,         /* ECM=1 BMM=1 MCM=0 */
    COL_NONE, COL_NONE, COL_NONE, COL_NONE          /* ECM=1 BMM=1 MCM=1 */
};

static DRAW_INLINE void draw_graphics(int i)
{
    uint8_t px;
    uint8_t cc;
    uint8_t pixel_pri;
    uint8_t vmode;

    /* Load new gbuf/vbuf/cbuf values at offset == xscroll */
    if (i == xscroll_pipe) {
        /* latch values at time xs */
        vbuf_reg = vbuf_pipe1_reg;
        cbuf_reg = cbuf_pipe1_reg;
        gbuf_reg = gbuf_pipe1_reg;
        gbuf_mc_flop = 1;
    }

    /*
     * read pixels depending on video mode
     * mc pixels if MCM=1 and BMM=1, or MCM=1 and cbuf bit 3 = 1
     */
    if (vmode16_pipe2) {
        if ((vmode11_pipe & 0x08) || (cbuf_reg & 0x08)) {
            /* mc pixels */
            if (gbuf_mc_flop) {
                gbuf_pixel_reg = gbuf_reg >> 6;
            }
        } else {
            /* hires pixels */
            gbuf_pixel_reg = (gbuf_reg & 0x80) ? 3 : 0;
        }
    } else {
        /*
         * some kludge magic to fix $d023 glitch at MCM=0 -> 1 during
         * MC and non-MC chars.
         * This is rather ugly. There must be a simpler solution.
         */
        if ((vmode11_pipe & 0x08) || (cbuf_reg & 0x08)) {
            /* hires pixels */
            gbuf_pixel_reg = (gbuf_reg & 0x80) ? 2 : 0;
        } else {
            /* hires pixels */
            gbuf_pixel_reg = (gbuf_reg & 0x80) ? 3 : 0;
        }
    }
    px = gbuf_pixel_reg;

    /* shift the graphics buffer */
    gbuf_reg <<= 1;
    gbuf_mc_flop ^= 1;

    /* Determine pixel color and priority */
    vmode = vmode11_pipe | vmode16_pipe;
    pixel_pri = (px & 0x2);
    cc = colors[vmode | px];

    /* lookup colors and render pixel */
    switch (cc) {
        case COL_NONE:
            cc = 0;
            break;
        case COL_VBUF_L:
            cc = vbuf_reg & 0x0f;
            break;
        case COL_VBUF_H:
            cc = vbuf_reg >> 4;
            break;
        case COL_CBUF:
            cc = cbuf_reg;
            break;
        case COL_CBUF_MC:
            cc = cbuf_reg & 0x07;
            break;
        case COL_D02X_EXT:
            cc = COL_D021 + (vbuf_reg >> 6);
            break;
        default:
            break;
    }

    render_buffer[i] = cc;
    pri_buffer[i] = pixel_pri;
}







static uint64_t otto_uguali[0x30];
static uint64_t otto_bit[0x100];
static uint64_t otto_coppie[0x100];

static void otto_tabelle(void)
{
    int i, k;

    for (i = 0; i < 0x30; i++) {
        otto_uguali[i] = 0x0101010101010101ULL * (unsigned int)i;
    }
    for (i = 0; i < 0x100; i++) {
        uint64_t b = 0, c = 0;
        for (k = 0; k < 8; k++) {
            if (i & (0x80 >> k)) {
                b |= 0xffULL << (8 * k);
            }
            c |= (uint64_t)((i >> (6 - (k & 6))) & 3) << (8 * k);
        }
        otto_bit[i] = b;
        otto_coppie[i] = c;
    }
}


static DRAW_INLINE void otto_colori(unsigned int vmode, unsigned int c, unsigned int v, uint64_t *c0, uint64_t *c1, uint64_t *c2, uint64_t *c3)
{
    switch (vmode) {
        case 0x00:
            *c0 = *c1 = otto_uguali[COL_D021];
            *c2 = *c3 = otto_uguali[c];
            break;
        case 0x04:
            *c0 = otto_uguali[COL_D021];
            *c1 = otto_uguali[COL_D022];
            *c2 = otto_uguali[COL_D023];
            *c3 = otto_uguali[c & 0x07];
            break;
        case 0x08:
            *c0 = *c1 = otto_uguali[v & 0x0f];
            *c2 = *c3 = otto_uguali[v >> 4];
            break;
        case 0x0c:
            *c0 = otto_uguali[COL_D021];
            *c1 = otto_uguali[v >> 4];
            *c2 = otto_uguali[v & 0x0f];
            *c3 = otto_uguali[c];
            break;
        case 0x10:
            *c0 = *c1 = otto_uguali[COL_D021 + (v >> 6)];
            *c2 = *c3 = otto_uguali[c];
            break;
        default:
            *c0 = *c1 = *c2 = *c3 = 0;
            break;
    }
}


static DRAW_INLINE int draw_graphics_otto(void)
{
    const unsigned int m16 = (vicii.regs[0x16] & 0x10) >> 2;
    const unsigned int m11 = (vicii.regs[0x11] & 0x60) >> 2;
    const unsigned int xs = xscroll_pipe;
    const unsigned int g = gbuf_pipe1_reg;
    const unsigned int c = cbuf_pipe1_reg;
    const unsigned int v = vbuf_pipe1_reg;
    const unsigned int j = 7 - xs;
    const unsigned int gbuf_pixel_vecchio = gbuf_pixel_reg;
    uint64_t c0, c1, c2, c3, punti, pri;

    if (m16 != vmode16_pipe || m16 != vmode16_pipe2 || m11 != vmode11_pipe) {
        return 0;
    }
    if (xs == 0 && g == 0) {
        otto_colori(m11 | m16, c, v, &c0, &c1, &c2, &c3);
        punti = c0;
        pri = 0;
        gbuf_pixel_reg = 0;
    } else {
        const int mc = (m11 & 0x08) || (c & 0x08);
        otto_colori(m11 | m16, c, v, &c0, &c1, &c2, &c3);
        if (m16 && mc) {
            const uint64_t e = otto_coppie[g];
            const uint64_t basso = (e & 0x0101010101010101ULL) * 0xff;
            const uint64_t alto = ((e >> 1) & 0x0101010101010101ULL) * 0xff;
            const uint64_t a = c0 ^ ((c0 ^ c1) & basso);
            const uint64_t b = c2 ^ ((c2 ^ c3) & basso);
            punti = a ^ ((a ^ b) & alto);
            pri = e & 0x0202020202020202ULL;
            gbuf_pixel_reg = (g >> (6 - (j & 6))) & 3;
        } else {
            const uint64_t e = otto_bit[g];
            punti = c0 ^ ((c0 ^ c3) & e);
            pri = e & 0x0202020202020202ULL;
            gbuf_pixel_reg = (g & (0x80 >> j)) ? (m16 || !mc ? 3 : 2) : 0;
        }
        if (xs) {
            const uint64_t prima = ~0ULL >> (64 - 8 * xs);
            const unsigned int cp = cbuf_reg;
            const unsigned int vp = vbuf_reg;
            uint64_t p, q;

            otto_colori(m11 | m16, cp, vp, &c0, &c1, &c2, &c3);
            if (m16 && ((m11 & 0x08) || (cp & 0x08))) {
                const uint64_t e = gbuf_mc_flop ? otto_coppie[gbuf_reg] : (otto_coppie[(uint8_t)(gbuf_reg << 1)] << 8) | gbuf_pixel_vecchio;
                const uint64_t basso = (e & 0x0101010101010101ULL) * 0xff;
                const uint64_t alto = ((e >> 1) & 0x0101010101010101ULL) * 0xff;
                const uint64_t a = c0 ^ ((c0 ^ c1) & basso);
                const uint64_t b = c2 ^ ((c2 ^ c3) & basso);
                p = a ^ ((a ^ b) & alto);
                q = e & 0x0202020202020202ULL;
            } else {
                const uint64_t e = otto_bit[gbuf_reg];
                p = c0 ^ ((c0 ^ c3) & e);
                q = e & 0x0202020202020202ULL;
            }
            punti = (p & prima) | (punti << (8 * xs));
            pri = (q & prima) | (pri << (8 * xs));
        }
    }
    gbuf_reg = (uint8_t)(g << (8 - xs));
    gbuf_mc_flop = 1 ^ (xs & 1);
    cbuf_reg = (uint8_t)c;
    vbuf_reg = (uint8_t)v;
    __builtin_memcpy(render_buffer, &punti, 8);
    __builtin_memcpy(pri_buffer, &pri, 8);
    return 1;
}

static DRAW_INLINE void draw_graphics8(unsigned int cycle_flags)
{
    int vis_en;

    vis_en = cycle_is_visible(cycle_flags);

    if (draw_graphics_otto()) {
        goto fatti;
    }

    /* render pixels */
    /* pixel 0 */
    draw_graphics(0);
    /* pixel 1 */
    draw_graphics(1);
    /* pixel 2 */
    draw_graphics(2);
    /* pixel 3 */
    draw_graphics(3);
    /* pixel 4 */
    vmode16_pipe = ( vicii.regs[0x16] & 0x10 ) >> 2;
    if (vicii.color_latency) {
        /* handle rising edge of internal signal */
        vmode11_pipe |= ( vicii.regs[0x11] & 0x60 ) >> 2;
    }
    draw_graphics(4);
    /* pixel 5 */
    draw_graphics(5);
    /* pixel 6 */
    if (vicii.color_latency) {
        /* handle falling edge of internal signal */
        vmode11_pipe &= ( vicii.regs[0x11] & 0x60 ) >> 2;
    }
    draw_graphics(6);
    /* pixel 7 */
    if (vmode16_pipe && !vmode16_pipe2) {
        gbuf_mc_flop = 0;
    }
    vmode16_pipe2 = vmode16_pipe;
    draw_graphics(7);

    if (!vicii.color_latency) {
        vmode11_pipe = ( vicii.regs[0x11] & 0x60 ) >> 2;
    }

fatti:
    /* shift and put the next data into the pipe. */
    vbuf_pipe1_reg = vbuf_pipe0_reg;
    cbuf_pipe1_reg = cbuf_pipe0_reg;
    gbuf_pipe1_reg = gbuf_pipe0_reg;

    /* this makes sure gbuf is 0 outside the visible area
       It should probably be done somewhere around the fetch instead */
    if (vis_en && vicii.vborder == 0) {
        gbuf_pipe0_reg = vicii.gbuf;
        xscroll_pipe = vicii.regs[0x16] & 0x07;
    } else {
        gbuf_pipe0_reg = 0;
    }

    /* Only update vbuf and cbuf registers in the display state. */
    if (vis_en && vicii.vborder == 0) {
        if (!vicii.idle_state) {
            vbuf_pipe0_reg = vicii.vbuf[dmli];
            cbuf_pipe0_reg = vicii.cbuf[dmli];
            dmli++;
        } else {
            vbuf_pipe0_reg = 0;
            cbuf_pipe0_reg = 0;
        }
    } else {
        dmli = 0;
    }
}



/**************************************************************************
 *
 * SECTION  draw_sprites()
 *
 ******/
static DRAW_INLINE uint8_t get_trigger_candidates(int xpos)
{
    int s;
    uint8_t candidate_bits = 0;

    /* check for partial xpos match */
    for (s = 0; s < 8; s++) {
        if ((xpos & 0x1f8) == (sprite_x_pipe[s] & 0x1f8)) {
            candidate_bits |= 1 << s;
        }
    }
    return candidate_bits;
}

static DRAW_INLINE void trigger_sprites(int xpos, uint8_t candidate_bits)
{
    int s;

    /* do nothing if no sprites are candidates or pending */
    if (!candidate_bits || !sprite_pending_bits) {
        return;
    }

    /* check for pending */
    for (s = 0; s < 8; s++) {
        uint8_t m = 1 << s;

        /* start rendering on position match */
        if ((candidate_bits & m) && (sprite_pending_bits & m) && !(sprite_active_bits & m) && !(sprite_halt_bits & m)) {
            if (xpos == sprite_x_pipe[s]) {
                sbuf_expx_flops |= m;
                sbuf_mc_flops |= m;
                sprite_active_bits |= m;
            }
        }
    }
}

static DRAW_INLINE void draw_sprites(int i)
{
    int s;
    int active_sprite;
    uint8_t collision_mask;

    /* do nothing if all sprites are inactive */
    if (!sprite_active_bits) {
        return;
    }

    /* check for active sprites */
    active_sprite = -1;
    collision_mask = 0;
    for (s = 7; s >= 0; --s) {
        uint8_t m = 1 << s;

        if (sprite_active_bits & m) {
            /* render pixels if shift register or pixel reg still contains data */
            if (sbuf_reg[s] || sbuf_pixel_reg[s]) {
                if (!(sprite_halt_bits & m)) {
                    if (sbuf_expx_flops & m) {
                        if (sprite_mc_bits & m) {
                            if (sbuf_mc_flops & m) {
                                /* fetch 2 bits */
                                sbuf_pixel_reg[s] = (uint8_t)((sbuf_reg[s] >> 22) & 0x03);
                            }
                            sbuf_mc_flops ^= m;
#if SPRITESPLITPATCH
                        } else if ((sbuf_mc_flops & m) || vicii.color_latency) {
                            /* fetch 1 bit and make it 0 or 2 */
                            sbuf_pixel_reg[s] = (uint8_t)(((sbuf_reg[s] >> 23) & 0x01 ) << 1);
                        } else {
                            sbuf_mc_flops |= m;
                        }
#else
                        } else {
                            /* fetch 1 bit and make it 0 or 2 */
                            sbuf_pixel_reg[s] = (uint8_t)(((sbuf_reg[s] >> 23) & 0x01 ) << 1);
                        }
#endif
                    }

                    /* shift the sprite buffer and handle expansion flags */
                    if (sbuf_expx_flops & m) {
                        sbuf_reg[s] <<= 1;
                    }
                    if (sprite_expx_bits & m) {
                        sbuf_expx_flops ^= m;
                    } else {
                        sbuf_expx_flops |= m;
                    }
                }

                /*
                 * set collision mask bits and determine the highest
                 * priority sprite number that has a pixel.
                 */
                if (sbuf_pixel_reg[s]) {
                    active_sprite = s;
                    collision_mask |= m;
                }
            } else {
                sprite_active_bits &= ~m;
            }
        }
    }

    if (collision_mask) {
        uint8_t pixel_pri = pri_buffer[i];
        int as = active_sprite;
        uint8_t spri = sprite_pri_bits & (1 << as);
        if (!(pixel_pri && spri)) {
            switch (sbuf_pixel_reg[as]) {
                case 1:
                    render_buffer[i] = COL_D025;
                    break;
                case 2:
                    render_buffer[i] = COL_D027 + as;
                    break;
                case 3:
                    render_buffer[i] = COL_D026;
                    break;
                default:
                    break;
            }
        }
        /* if there was a foreground pixel, trigger collision */
        if (pixel_pri) {
            vicii.sprite_background_collisions |= collision_mask;
        }
    }

    /* if 2 or more bits are set, trigger collisions */
    if (collision_mask & (collision_mask - 1)) {
        vicii.sprite_sprite_collisions |= collision_mask;
    }
}


static DRAW_INLINE void update_sprite_mc_bits_6569(void)
{
    uint8_t next_mc_bits = vicii.regs[0x1c];
    uint8_t toggled = next_mc_bits ^ sprite_mc_bits;

    sbuf_mc_flops &= ~toggled;
    sprite_mc_bits = next_mc_bits;
}

static DRAW_INLINE void update_sprite_mc_bits_8565(void)
{
    uint8_t next_mc_bits = vicii.regs[0x1c];
    uint8_t toggled = next_mc_bits ^ sprite_mc_bits;

    sbuf_mc_flops ^= toggled & (~sbuf_expx_flops);
#if SPRITESPLITPATCH
    sbuf_mc_flops |= toggled & (~sbuf_expx_flops) & (~next_mc_bits);
#endif
    sprite_mc_bits = next_mc_bits;
}

static DRAW_INLINE void update_sprite_data(unsigned int cycle_flags)
{
    if (cycle_is_sprite_dma1_dma2(cycle_flags)) {
        int s = cycle_get_sprite_num(cycle_flags);
        sbuf_reg[s] = vicii.sprite[s].data;
    }
}

static DRAW_INLINE void update_sprite_xpos(void)
{
    int s;
    for (s = 0; s < 8; s++) {
        sprite_x_pipe[s] = vicii.sprite[s].x;
    }
}





static DRAW_INLINE int draw_sprites8_nessuno(unsigned int cycle_flags)
{
    const int spr_en = cycle_is_check_spr_disp(cycle_flags);
    const uint8_t possono = sprite_pending_bits | (spr_en ? vicii.sprite_display_bits : 0);

    if (sprite_active_bits) {
        return 0;
    }
    if (possono && (possono & get_trigger_candidates(cycle_get_xpos(cycle_flags)))) {
        return 0;
    }
    if (cycle_is_sprite_ptr_dma0(cycle_flags)) {
        sprite_halt_bits |= 1 << cycle_get_sprite_num(cycle_flags);
    }
    if (spr_en) {
        sprite_pending_bits = vicii.sprite_display_bits;
    }
    if (cycle_is_sprite_dma1_dma2(cycle_flags)) {
        const int s = cycle_get_sprite_num(cycle_flags);
        sbuf_reg[s] = vicii.sprite[s].data;
        sprite_halt_bits &= ~(1 << s);
    }
    if (vicii.color_latency) {
        sprite_pri_bits = vicii.regs[0x1b];
        sprite_expx_bits = vicii.regs[0x1d];
        update_sprite_mc_bits_6569();
    } else {
        update_sprite_mc_bits_8565();
        sprite_pri_bits = vicii.regs[0x1b];
        sprite_expx_bits = vicii.regs[0x1d];
    }
    update_sprite_xpos();
    return 1;
}




static int sprite_fermi = 0;

static DRAW_INLINE void sprite_riprendi(void)
{
    int s;

    for (s = 0; s < 8; s++) {
        sbuf_reg[s] = vicii.sprite[s].data;
    }
    if (vicii.color_latency) {
        update_sprite_mc_bits_6569();
    } else {
        update_sprite_mc_bits_8565();
    }
    sprite_pri_bits = vicii.regs[0x1b];
    sprite_expx_bits = vicii.regs[0x1d];
    update_sprite_xpos();
}

static DRAW_INLINE int sprite_spenti(void)
{
    return (sprite_active_bits | sprite_pending_bits | sprite_halt_bits | vicii.sprite_dma | vicii.sprite_display_bits) == 0;
}

static DRAW_INLINE void draw_sprites8(unsigned int cycle_flags)
{
    uint8_t candidate_bits;
    uint8_t dma_cycle_0 = 0;
    uint8_t dma_cycle_2 = 0;
    int xpos;
    int spr_en;

    if (sprite_spenti()) {
        sprite_fermi = 1;
        return;
    }
    if (sprite_fermi) {
        sprite_fermi = 0;
        sprite_riprendi();
    }

    if (draw_sprites8_nessuno(cycle_flags)) {
        return;
    }

    xpos = cycle_get_xpos(cycle_flags);

    spr_en = cycle_is_check_spr_disp(cycle_flags);

    if (cycle_is_sprite_ptr_dma0(cycle_flags)) {
        dma_cycle_0 = 1 << cycle_get_sprite_num(cycle_flags);
    }
    if (cycle_is_sprite_dma1_dma2(cycle_flags)) {
        dma_cycle_2 = 1 << cycle_get_sprite_num(cycle_flags);
    }
    candidate_bits = get_trigger_candidates(xpos);

    /* process and render sprites */
    /* pixel 0 */
    trigger_sprites(xpos + 0, candidate_bits);
    draw_sprites(0);
    /* pixel 1 */
    trigger_sprites(xpos + 1, candidate_bits);
    draw_sprites(1);
    /* pixel 2 */
    sprite_active_bits &= ~dma_cycle_2;
    trigger_sprites(xpos + 2, candidate_bits);
    draw_sprites(2);
    /* pixel 3 */
    sprite_halt_bits |= dma_cycle_0;
    trigger_sprites(xpos + 3, candidate_bits);
    draw_sprites(3);
    /* pixel 4 */
    if (spr_en) {
        sprite_pending_bits = vicii.sprite_display_bits;
    }
    update_sprite_data(cycle_flags);
    trigger_sprites(xpos + 4, candidate_bits);
    draw_sprites(4);
    /* pixel 5 */
    trigger_sprites(xpos + 5, candidate_bits);
    draw_sprites(5);
    /* pixel 6 */
    if (!vicii.color_latency) {
        update_sprite_mc_bits_8565();
    }
    sprite_pri_bits = vicii.regs[0x1b];
    sprite_expx_bits = vicii.regs[0x1d];
    trigger_sprites(xpos + 6, candidate_bits);
    draw_sprites(6);
    /* pixel 7 */
    if (vicii.color_latency) {
        update_sprite_mc_bits_6569();
    }
    sprite_halt_bits &= ~dma_cycle_2;
    trigger_sprites(xpos + 7, candidate_bits);
    draw_sprites(7);

    /* pipe xpos */
    update_sprite_xpos();
}


/**************************************************************************
 *
 * SECTION  draw_border()
 *
 ******/



static DRAW_INLINE void draw_border8(void)
{
    uint8_t csel = vicii.regs[0x16] & 0x8;

#if 1
    /* early exit for the no border case */
    if (!(border_state || vicii.main_border)) {
        return;
    }
    /* early exit for the continuous border case */
    if (border_state && vicii.main_border) {
        __builtin_memset(render_buffer, COL_D020, 8);
        return;
    }
#endif

    /*
     * normal border handling in case there was a transition
     * (the code below can handle all border logic)
     */
    if (csel) {
        if (border_state) {
            __builtin_memset(render_buffer, COL_D020, 8);
        }
        border_state = vicii.main_border;
    } else {
        if (border_state) {
            __builtin_memset(render_buffer, COL_D020, 7);
        }
        border_state = vicii.main_border;
        if (border_state) {
            render_buffer[7] = COL_D020;
        }
    }
}


/**************************************************************************
 *
 * SECTION  draw_colors()
 *
 ******/







#define C64U_COLORI 64


static uint32_t c64u_file[2][C64U_COLORI];
extern uint32_t *vicii_c64u_fila;
extern int vicii_c64u_quanti;
uint32_t *vicii_c64u_fila = c64u_file[0];
int vicii_c64u_quanti = 0;
static uint32_t *c64u_disegna = c64u_file[1];
static int c64u_da_disegnare = 0;

void vicii_c64u_colore(uint8_t reg, uint8_t value, int posto)
{
    const int n = vicii_c64u_quanti;

    if (n < C64U_COLORI) {
        vicii_c64u_fila[n] = reg | (uint32_t)value << 8 | (uint32_t)(posto & 7) << 16;
        vicii_c64u_quanti = n + 1;
    }
}


void vicii_colore_in_attesa(void);
void vicii_colore_in_attesa(void)
{
    if (vicii.last_color_reg < sizeof(cregs)) {
        cregs[vicii.last_color_reg] = vicii.last_color_value;
    }
}

/* used by draw_colors8() */
static DRAW_INLINE void update_cregs(void)
{
    last_color_reg = vicii.last_color_reg;
    last_color_value = vicii.last_color_value;
    vicii.last_color_reg = 0xff;
    if (vicii_c64u_quanti | c64u_da_disegnare) {
        uint32_t *const piena = vicii_c64u_fila;

        vicii_c64u_fila = c64u_disegna;
        c64u_disegna = piena;
        c64u_da_disegnare = vicii_c64u_quanti;
        vicii_c64u_quanti = 0;
    }
}

static DRAW_INLINE void draw_colors_6569(int offs, int i)
{
    int lookup_index;

    /* resolve any unresolved colors */
    lookup_index = (i + 1) & 0x07;
    pixel_buffer[lookup_index] = cregs[pixel_buffer[lookup_index]];

    /* draw pixel to buffer */
    vicii.dbuf[offs + i] = pixel_buffer[i];

    pixel_buffer[i] = render_buffer[i];
}

static DRAW_INLINE void draw_colors_8565(int offs, int i)
{
    int lookup_index;

    lookup_index = i;
    /* resolve any unresolved colors */

    /* special case for grey dot handling */
    if (i == 0 && pixel_buffer[lookup_index] == last_color_reg) {
        pixel_buffer[lookup_index] = 0x0f;
    } else {
        pixel_buffer[lookup_index] = cregs[pixel_buffer[lookup_index]];
    }

    /* draw pixel to buffer */
    vicii.dbuf[offs + i] = pixel_buffer[i];

    pixel_buffer[i] = render_buffer[i];
}










static void draw_colors8_c64u(int offs)
{
    const uint32_t *s = c64u_disegna;
    const uint32_t *const fine = s + c64u_da_disegnare;
    const int tardi = vicii.color_latency ? 8 : 0;
    uint64_t prima, nuovi, fuori;
    unsigned int uno;
    int i, prossimo;

    __builtin_memcpy(&prima, pixel_buffer, 8);
    uno = (unsigned int)(prima >> 8) & 0xff;
    if (((prima ^ otto_uguali[uno]) >> 8) == 0 && (tardi || (prima & 0xff) == uno)) {
        unsigned int adesso = cregs[uno], da = 0;

        fuori = otto_uguali[adesso];
        do {
            const uint32_t w = *s++;
            const unsigned int r = w & 0xff, v = (w >> 8) & 0xff, q = (w >> 16) * 8;

            da = q > da ? q : da;
            cregs[r] = (uint8_t)v;
            if (r == uno) {
                fuori ^= (otto_uguali[adesso ^ v] << da) << tardi;
                adesso = v;
            }
        } while (s < fine);
        __builtin_memcpy(&nuovi, render_buffer, 8);
        if (tardi) {
            fuori = (fuori & ~0xffULL) | (prima & 0xff);
            nuovi = (nuovi & ~0xffULL) | cregs[nuovi & 0xff];
        } else if ((prima & 0xff) == last_color_reg) {
            fuori = (fuori & ~0xffULL) | 0x0f;
        }
        __builtin_memcpy(vicii.dbuf + offs, &fuori, 8);
        __builtin_memcpy(pixel_buffer, &nuovi, 8);
        return;
    }
    prossimo = (int)(*s >> 16);
    for (i = 0; i < 8; i++) {
        while (prossimo <= i) {
            cregs[*s & 0xff] = (uint8_t)(*s >> 8);
            s++;
            prossimo = s < fine ? (int)(*s >> 16) : 8;
        }
        if (tardi) {
            draw_colors_6569(offs, i);
        } else {
            draw_colors_8565(offs, i);
        }
    }
}



static DRAW_INLINE void draw_colors_otto(int offs)
{
    uint64_t prima, nuovi, fuori;
    unsigned int uno;

    __builtin_memcpy(&prima, pixel_buffer, 8);
    __builtin_memcpy(&nuovi, render_buffer, 8);
    uno = (unsigned int)(prima >> 8) & 0xff;
    if (((prima ^ otto_uguali[uno]) >> 8) == 0) {
        fuori = otto_uguali[cregs[uno]];
    } else {
        const uint32_t bassi = (uint32_t)cregs[uno] << 8 | (uint32_t)cregs[(prima >> 16) & 0xff] << 16 | (uint32_t)cregs[(prima >> 24) & 0xff] << 24;
        const uint32_t alti = (uint32_t)cregs[(prima >> 32) & 0xff] | (uint32_t)cregs[(prima >> 40) & 0xff] << 8 | (uint32_t)cregs[(prima >> 48) & 0xff] << 16
                              | (uint32_t)cregs[prima >> 56] << 24;
        fuori = (uint64_t)alti << 32 | bassi;
    }
    if (vicii.color_latency) {
        fuori = (fuori & ~0xffULL) | (prima & 0xff);
        nuovi = (nuovi & ~0xffULL) | cregs[nuovi & 0xff];
    } else {
        fuori = (fuori & ~0xffULL) | ((prima & 0xff) == last_color_reg ? 0x0f : cregs[prima & 0xff]);
    }
    __builtin_memcpy(vicii.dbuf + offs, &fuori, 8);
    __builtin_memcpy(pixel_buffer, &nuovi, 8);
}

static DRAW_INLINE void draw_colors8(void)
{
    int offs = vicii.dbuf_offset;

    /* guard (could possibly be removed) */
    if (offs > VICII_DRAW_BUFFER_SIZE - 8) {
        return;
    }

    /* update color register (if written) */
    if (last_color_reg != 0xff) {
        cregs[last_color_reg] = last_color_value;
    }

    /* render pixels */
    if (c64u_da_disegnare != 0) {
        draw_colors8_c64u(offs);
    } else {
        draw_colors_otto(offs);
    }
    vicii.dbuf_offset += 8;

    update_cregs();
}


/**************************************************************************
 *
 * SECTION  vicii_draw_cycle()
 *
 ******/





static uint64_t bordo_otto;

static __attribute__((noinline)) void bordo_prova(void)
{
    const unsigned int m16 = (vicii.regs[0x16] & 0x10) >> 2;
    const unsigned int m11 = (vicii.regs[0x11] & 0x60) >> 2;
    uint64_t punti, davanti, disegnati;

    if ((last_color_reg & vicii.last_color_reg) != 0xff || (vicii_c64u_quanti | c64u_da_disegnare)) {
        return;
    }
    if ((gbuf_pipe0_reg | gbuf_pipe1_reg | gbuf_reg | gbuf_pixel_reg | dmli) || !sprite_spenti()) {
        return;
    }
    if (m16 != vmode16_pipe || m16 != vmode16_pipe2 || m11 != vmode11_pipe || gbuf_mc_flop != (1 ^ (xscroll_pipe & 1))) {
        return;
    }
    if (cbuf_reg != cbuf_pipe1_reg || cbuf_reg != cbuf_pipe0_reg || vbuf_reg != vbuf_pipe1_reg || vbuf_reg != vbuf_pipe0_reg) {
        return;
    }
    __builtin_memcpy(&punti, pixel_buffer, 8);
    __builtin_memcpy(&davanti, pri_buffer, 8);
    __builtin_memcpy(&disegnati, render_buffer, 8);
    if (davanti != 0 || disegnati != otto_uguali[COL_D020]) {
        return;
    }
    if (vicii.color_latency) {
        if (punti != ((otto_uguali[COL_D020] & ~0xffULL) | cregs[COL_D020])) {
            return;
        }
    } else if (punti != otto_uguali[COL_D020]) {
        return;
    }
    bordo_otto = 0x0101010101010101ULL * cregs[COL_D020];
    bordo_fermo = 1;
    sprite_fermi = 1;
}


static void disegno_da_capo(void)
{
    bordo_fermo = 0;
    sprite_fermi = 0;
}


#ifndef DISEGNA_COME
#define DISEGNA_COME __attribute__((noinline))
#endif
static DISEGNA_COME void disegna_tutto(unsigned int cycle_flags)
{
    draw_graphics8(cycle_flags);

    draw_sprites8(cycle_flags);

    draw_border8();

    draw_colors8();

    if (border_state & vicii.main_border) {
        bordo_prova();
    }
}


void vicii_draw_cycle_init(void)
{
    int i;

    /* initialize the draw buffer */
    memset(vicii.dbuf, 0, VICII_DRAW_BUFFER_SIZE);
    vicii.dbuf_offset = 0;

    /* initialize the pixel ring buffer. */
    memset(pixel_buffer, 0, sizeof(pixel_buffer));

    otto_tabelle();

    /* clear cregs and fill 0x00-0x0f with 1:1 mapping */
    memset(cregs, 0, sizeof(cregs));
    for (i = 0; i < 0x10; i++) {
        cregs[i] = i;
    }
    vicii.last_color_reg = 0xff;
    last_color_reg = 0xff;
    vicii_c64u_quanti = c64u_da_disegnare = 0;
    vicii_cycle_da_capo();
}


/**************************************************************************
 *
 * SECTION  snapshot
 *
 ******/

/* FIXME this is likely way more state than needed */

int vicii_draw_cycle_snapshot_write(snapshot_module_t *m)
{
    int i;

    if (sprite_fermi) {
        sprite_riprendi();
    }

    if (0
        || SMW_B(m, gbuf_pipe0_reg) < 0
        || SMW_B(m, cbuf_pipe0_reg) < 0
        || SMW_B(m, vbuf_pipe0_reg) < 0
        || SMW_B(m, gbuf_pipe1_reg) < 0
        || SMW_B(m, cbuf_pipe1_reg) < 0
        || SMW_B(m, vbuf_pipe1_reg) < 0
        || SMW_B(m, xscroll_pipe) < 0
        || SMW_B(m, vmode11_pipe) < 0
        || SMW_B(m, vmode16_pipe) < 0
        || SMW_B(m, vmode16_pipe2) < 0
        || SMW_B(m, gbuf_reg) < 0
        || SMW_B(m, gbuf_mc_flop) < 0
        || SMW_B(m, gbuf_pixel_reg) < 0
        || SMW_B(m, cbuf_reg) < 0
        || SMW_B(m, vbuf_reg) < 0
        || SMW_B(m, dmli) < 0) {
        return -1;
    }

    for (i = 0; i < 8; i++) {
        if (SMW_DW(m, (uint32_t)sprite_x_pipe[i]) < 0) {
            return -1;
        }
    }

    if (0
        || SMW_B(m, sprite_pri_bits) < 0
        || SMW_B(m, sprite_mc_bits) < 0
        || SMW_B(m, sprite_expx_bits) < 0
        || SMW_B(m, sprite_pending_bits) < 0
        || SMW_B(m, sprite_active_bits) < 0
        || SMW_B(m, sprite_halt_bits) < 0) {
        return -1;
    }

    for (i = 0; i < 8; i++) {
        if (SMW_DW(m, sbuf_reg[i]) < 0) {
            return -1;
        }
    }

    if (0
        || SMW_BA(m, sbuf_pixel_reg, 8) < 0
        || SMW_B(m, sbuf_expx_flops) < 0
        || SMW_B(m, sbuf_mc_flops) < 0
        || SMW_B(m, (uint8_t)border_state) < 0
        || SMW_BA(m, render_buffer, 8) < 0
        || SMW_BA(m, pri_buffer, 8) < 0
        || SMW_BA(m, pixel_buffer, 8) < 0
        || SMW_BA(m, cregs, 0x2f) < 0
        || SMW_B(m, last_color_reg) < 0
        || SMW_B(m, last_color_value) < 0
        || SMW_DW(m, (uint32_t)vicii.cycle_flags) < 0) {
        return -1;
    }

    return 0;
}

int vicii_draw_cycle_snapshot_read(snapshot_module_t *m)
{
    int i;
    unsigned int cycle_flags_pipe;

    vicii_cycle_da_capo();
    vicii_c64u_quanti = 0;
    c64u_da_disegnare = 0;

    if (0
        || SMR_B(m, &gbuf_pipe0_reg) < 0
        || SMR_B(m, &cbuf_pipe0_reg) < 0
        || SMR_B(m, &vbuf_pipe0_reg) < 0
        || SMR_B(m, &gbuf_pipe1_reg) < 0
        || SMR_B(m, &cbuf_pipe1_reg) < 0
        || SMR_B(m, &vbuf_pipe1_reg) < 0
        || SMR_B(m, &xscroll_pipe) < 0
        || SMR_B(m, &vmode11_pipe) < 0
        || SMR_B(m, &vmode16_pipe) < 0
        || SMR_B(m, &vmode16_pipe2) < 0
        || SMR_B(m, &gbuf_reg) < 0
        || SMR_B(m, &gbuf_mc_flop) < 0
        || SMR_B(m, &gbuf_pixel_reg) < 0
        || SMR_B(m, &cbuf_reg) < 0
        || SMR_B(m, &vbuf_reg) < 0
        || SMR_B(m, &dmli) < 0) {
        return -1;
    }

    for (i = 0; i < 8; i++) {
        if (SMR_DW_INT(m, &sprite_x_pipe[i]) < 0) {
            return -1;
        }
    }

    if (0
        || SMR_B(m, &sprite_pri_bits) < 0
        || SMR_B(m, &sprite_mc_bits) < 0
        || SMR_B(m, &sprite_expx_bits) < 0
        || SMR_B(m, &sprite_pending_bits) < 0
        || SMR_B(m, &sprite_active_bits) < 0
        || SMR_B(m, &sprite_halt_bits) < 0) {
        return -1;
    }

    for (i = 0; i < 8; i++) {
        if (SMR_DW(m, &sbuf_reg[i]) < 0) {
            return -1;
        }
    }

    if (0
        || SMR_BA(m, sbuf_pixel_reg, 8) < 0
        || SMR_B(m, &sbuf_expx_flops) < 0
        || SMR_B(m, &sbuf_mc_flops) < 0
        || SMR_B_INT(m, &border_state) < 0
        || SMR_BA(m, render_buffer, 8) < 0
        || SMR_BA(m, pri_buffer, 8) < 0
        || SMR_BA(m, pixel_buffer, 8) < 0
        || SMR_BA(m, cregs, 0x2f) < 0
        || SMR_B(m, &last_color_reg) < 0
        || SMR_B(m, &last_color_value) < 0
        || SMR_DW_UINT(m, &cycle_flags_pipe) < 0) {
        return -1;
    }

    return 0;
}

#else
typedef int vicii_draw_cycle_sta_in_vicii_cycle;
#endif
