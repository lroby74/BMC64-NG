/*
 * bmc_pixfilter.c - the pixel filters of BMC64-NG: HQ2X and Scale2x.
 *
 * HQ2X is the algorithm by Maxim Stepin, ported to C from sys/hq2x.sv of the
 * MiSTer project, Copyright (c) 2012-2013 Ludvig Strigeus, Copyright (c)
 * 2017,2018 Sorgelig, GPL. Scale2x is the algorithm by Andrea Mazzoleni.
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation; either version 2 of the License, or (at your option)
 * any later version.
 */
#include "bmc_pixfilter.h"

#include <string.h>




static const uint8_t hq_tabella[256] = {
    19, 19, 26, 11, 19, 19, 26, 11, 23, 15, 47, 35, 23, 15, 55, 39,
    19, 19, 26, 58, 19, 19, 26, 58, 23, 15, 35, 35, 23, 15, 7,  35,
    19, 19, 26, 11, 19, 19, 26, 11, 23, 15, 55, 39, 23, 15, 51, 43,
    19, 19, 26, 58, 19, 19, 26, 58, 23, 15, 51, 35, 23, 15, 7,  43,
    19, 19, 26, 11, 19, 19, 26, 11, 23, 61, 35, 35, 23, 61, 51, 35,
    19, 19, 26, 11, 19, 19, 26, 11, 23, 15, 51, 35, 23, 15, 51, 35,
    19, 19, 26, 11, 19, 19, 26, 11, 23, 61, 7,  35, 23, 61, 7,  43,
    19, 19, 26, 11, 19, 19, 26, 58, 23, 15, 51, 35, 23, 61, 7,  43,
    19, 19, 26, 11, 19, 19, 26, 11, 23, 15, 47, 35, 23, 15, 55, 39,
    19, 19, 26, 11, 19, 19, 26, 11, 23, 15, 51, 35, 23, 15, 51, 35,
    19, 19, 26, 11, 19, 19, 26, 11, 23, 15, 55, 39, 23, 15, 51, 43,
    19, 19, 26, 11, 19, 19, 26, 11, 23, 15, 51, 39, 23, 15, 7,  43,
    19, 19, 26, 11, 19, 19, 26, 11, 23, 15, 51, 35, 23, 15, 51, 39,
    19, 19, 26, 11, 19, 19, 26, 11, 23, 15, 51, 35, 23, 15, 7,  35,
    19, 19, 26, 11, 19, 19, 26, 11, 23, 15, 51, 35, 23, 15, 7,  43,
    19, 19, 26, 11, 19, 19, 26, 11, 23, 15, 7,  35, 23, 15, 7,  43
};



enum { OP_E = 0, OP_A = 1, OP_B = 2, OP_D = 3 };
typedef struct {
    uint8_t we, wx, wy, xs, ys;
} hq_fusione_t;

static const hq_fusione_t hq_fusioni[32] = {
      {16, 0, 0, OP_E, OP_E},   {12, 4, 0, OP_A, OP_E},   {12, 4, 0, OP_D, OP_E},   {12, 4, 0, OP_B, OP_E},
      { 8, 4, 4, OP_D, OP_B},   { 8, 4, 4, OP_A, OP_B},   { 8, 4, 4, OP_A, OP_D},   {16, 0, 0, OP_E, OP_E},
      {16, 0, 0, OP_E, OP_E},   {16, 0, 0, OP_E, OP_E},   {16, 0, 0, OP_E, OP_E},   {12, 4, 0, OP_A, OP_E},
      {12, 4, 0, OP_A, OP_E},   {12, 4, 0, OP_A, OP_E},   {12, 4, 0, OP_D, OP_E},   {12, 4, 0, OP_B, OP_E},
      {16, 0, 0, OP_E, OP_E},   {12, 4, 0, OP_A, OP_E},   {12, 4, 0, OP_D, OP_E},   {12, 4, 0, OP_B, OP_E},
      { 8, 4, 4, OP_D, OP_B},   { 8, 4, 4, OP_A, OP_B},   { 8, 4, 4, OP_A, OP_D},   {16, 0, 0, OP_E, OP_E},
      { 8, 4, 4, OP_D, OP_B},   { 4, 6, 6, OP_D, OP_B},   {14, 1, 1, OP_D, OP_B},   { 8, 4, 4, OP_D, OP_B},
      {12, 2, 2, OP_D, OP_B},   { 4, 6, 6, OP_D, OP_B},   {10, 4, 2, OP_B, OP_D},   {10, 4, 2, OP_D, OP_B},
};

static uint8_t s_diff[256 * 256];
static uint64_t s_lane[256];
static uint16_t s_pal[256];
static uint8_t s_ruota[256];


static int hq_diverso(uint32_t c1, uint32_t c2)
{
    int r = (int)((c1 >> 1) & 0x7f) - (int)((c2 >> 1) & 0x7f);
    int g = (int)((c1 >> 9) & 0x7f) - (int)((c2 >> 9) & 0x7f);
    int b = (int)((c1 >> 17) & 0x7f) - (int)((c2 >> 17) & 0x7f);
    int t = r + b;
    int y = t + g;
    int u = r - b;
    int v = 2 * g - t;
    int dentro = (y >= -96 && y < 96) && (u >= -16 && u < 16) && (v >= -24 && v < 24);

    return !dentro;
}

static uint32_t rgb888_da_565(uint16_t c)
{
    uint32_t r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;

    r = (r << 3) | (r >> 2);
    g = (g << 2) | (g >> 4);
    b = (b << 3) | (b >> 2);
    return r | (g << 8) | (b << 16);
}

void bmc_pixfilter_prepara(const uint16_t *pal565, int n)
{
    uint32_t rgb[256];
    int a, b, i;

    if (n > 256) {
        n = 256;
    }
    for (i = 0; i < 256; i++) {

        s_ruota[i] = (uint8_t)((((i >> 5) & 1) << 7) | (((i >> 3) & 1) << 6) | (((i >> 0) & 1) << 5) | (((i >> 6) & 1) << 4) |
                               (((i >> 1) & 1) << 3) | (((i >> 7) & 1) << 2) | (((i >> 4) & 1) << 1) | (((i >> 2) & 1) << 0));
    }
    memset(s_diff, 0, sizeof s_diff);
    for (i = 0; i < n; i++) {
        s_pal[i] = pal565[i];
        rgb[i] = rgb888_da_565(pal565[i]);
        s_lane[i] = (uint64_t)(rgb[i] & 0xff) | ((uint64_t)((rgb[i] >> 8) & 0xff) << 16) | ((uint64_t)((rgb[i] >> 16) & 0xff) << 32);
    }
    for (i = n; i < 256; i++) {
        s_pal[i] = 0;
        s_lane[i] = 0;
    }
    for (a = 0; a < n; a++) {
        for (b = 0; b < n; b++) {
            s_diff[a * 256 + b] = (uint8_t)hq_diverso(rgb[a], rgb[b]);
        }
    }
}

static inline uint16_t hq_fondi(int sel, unsigned e, unsigned a, unsigned b, unsigned d)
{
    const hq_fusione_t *f = &hq_fusioni[sel];
    unsigned op[4];
    uint64_t s;
    unsigned rr, gg, bb;

    op[OP_E] = e;
    op[OP_A] = a;
    op[OP_B] = b;
    op[OP_D] = d;
    s = s_lane[e] * f->we + s_lane[op[f->xs]] * f->wx + s_lane[op[f->ys]] * f->wy;
    rr = (unsigned)(s >> 4) & 0xff;
    gg = (unsigned)(s >> 20) & 0xff;
    bb = (unsigned)(s >> 36) & 0xff;
    return (uint16_t)(((rr >> 3) << 11) | ((gg >> 2) << 5) | (bb >> 3));
}


static inline uint16_t hq_punto(unsigned p, unsigned e, unsigned x, unsigned b, unsigned d, unsigned f, unsigned h)
{
    unsigned regola = hq_tabella[p];
    unsigned primo = (regola & 2) ? b : h;
    unsigned secondo = (regola & 1) ? d : f;
    unsigned sel = ((s_diff[primo * 256 + secondo] ? 0u : 1u) << 4) | (regola >> 2);

    return hq_fondi((int)sel, e, x, b, d);
}

static inline int tieni(int v, int lo, int hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

void bmc_pixfilter_hq2x(const uint8_t *src, int w, int h, int pitch, int cx, int cy, int cw, int ch, uint16_t *dst, int dst_pitch)
{
    int x, y;

    for (y = cy; y < cy + ch; y++) {
        const uint8_t *r0 = src + (long)tieni(y - 1, 0, h - 1) * pitch;
        const uint8_t *r1 = src + (long)y * pitch;
        const uint8_t *r2 = src + (long)tieni(y + 1, 0, h - 1) * pitch;
        uint16_t *o0 = dst + (long)(2 * (y - cy)) * dst_pitch;
        uint16_t *o1 = o0 + dst_pitch;

        for (x = cx; x < cx + cw; x++) {
            int xs = (x > 0) ? x - 1 : 0;
            int xd = (x < w - 1) ? x + 1 : w - 1;
            unsigned w1 = r0[xs], w2 = r0[x], w3 = r0[xd];
            unsigned w4 = r1[xs], e = r1[x], w6 = r1[xd];
            unsigned w7 = r2[xs], w8 = r2[x], w9 = r2[xd];
            int k = 2 * (x - cx);

            if (w1 == e && w2 == e && w3 == e && w4 == e && w6 == e && w7 == e && w8 == e && w9 == e) {
                uint16_t c = s_pal[e];
                o0[k] = c;
                o0[k + 1] = c;
                o1[k] = c;
                o1[k + 1] = c;
            } else {
                const uint8_t *dr = s_diff + e * 256;
                unsigned p = (unsigned)dr[w1] | ((unsigned)dr[w2] << 1) | ((unsigned)dr[w3] << 2) | ((unsigned)dr[w4] << 3) |
                             ((unsigned)dr[w6] << 4) | ((unsigned)dr[w7] << 5) | ((unsigned)dr[w8] << 6) | ((unsigned)dr[w9] << 7);

                o0[k] = hq_punto(p, e, w1, w2, w4, w6, w8);
                p = s_ruota[p];
                o0[k + 1] = hq_punto(p, e, w3, w6, w2, w8, w4);
                p = s_ruota[p];
                o1[k + 1] = hq_punto(p, e, w9, w8, w6, w4, w2);
                p = s_ruota[p];
                o1[k] = hq_punto(p, e, w7, w4, w8, w2, w6);
            }
        }
    }
}

void bmc_pixfilter_scale2x(const uint8_t *src, int w, int h, int pitch, int cx, int cy, int cw, int ch, uint16_t *dst, int dst_pitch)
{
    int x, y;

    for (y = cy; y < cy + ch; y++) {
        const uint8_t *r0 = src + (long)tieni(y - 1, 0, h - 1) * pitch;
        const uint8_t *r1 = src + (long)y * pitch;
        const uint8_t *r2 = src + (long)tieni(y + 1, 0, h - 1) * pitch;
        uint16_t *o0 = dst + (long)(2 * (y - cy)) * dst_pitch;
        uint16_t *o1 = o0 + dst_pitch;

        for (x = cx; x < cx + cw; x++) {
            int xs = (x > 0) ? x - 1 : 0;
            int xd = (x < w - 1) ? x + 1 : w - 1;
            uint16_t e = s_pal[r1[x]];
            uint16_t b = s_pal[r0[x]], hh = s_pal[r2[x]], d = s_pal[r1[xs]], f = s_pal[r1[xd]];
            int k = 2 * (x - cx);

            if (b != hh && d != f) {
                o0[k] = (d == b) ? d : e;
                o0[k + 1] = (b == f) ? f : e;
                o1[k] = (d == hh) ? d : e;
                o1[k + 1] = (hh == f) ? f : e;
            } else {
                o0[k] = e;
                o0[k + 1] = e;
                o1[k] = e;
                o1[k + 1] = e;
            }
        }
    }
}
