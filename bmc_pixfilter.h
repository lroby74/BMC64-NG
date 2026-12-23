/*
 * bmc_pixfilter.h - the pixel filters of BMC64-NG: HQ2X and Scale2x.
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
#ifndef BMC_PIXFILTER_H
#define BMC_PIXFILTER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BMC_PIXFILTER_OFF     0
#define BMC_PIXFILTER_SCALE2X 1
#define BMC_PIXFILTER_HQ2X    2


void bmc_pixfilter_prepara(const uint16_t *pal565, int n);



void bmc_pixfilter_scale2x(const uint8_t *src, int w, int h, int pitch, int cx, int cy, int cw, int ch, uint16_t *dst, int dst_pitch);
void bmc_pixfilter_hq2x(const uint8_t *src, int w, int h, int pitch, int cx, int cy, int cw, int ch, uint16_t *dst, int dst_pitch);

#ifdef __cplusplus
}
#endif

#endif
