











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
