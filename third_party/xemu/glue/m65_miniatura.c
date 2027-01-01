/* The thumbnail of the screen at $FFD4000 for the Freezer, as framepacker.vhdl of
 * mega65-core makes it (https://github.com/MEGA65/mega65-core, LGPL v3). */







#include <stdbool.h>
#include <stdint.h>

extern bool in_hypervisor;
extern uint8_t videostd_id;
extern uint8_t memory_dma_source_mreader(const uint32_t addr32);

static uint8_t m334_miniatura[4096];

void bmc_m65_334_quadro(const uint32_t *pixels, int pitch, int w, int h) {
  int r, k;
  const int inizio = videostd_id == 1 ? 10 : 40;
  const int ultima = videostd_id == 1 ? 526 - 20 - 1 : 623 - 20 - 1;
  if (in_hypervisor || pixels == 0 || w <= 0 || h <= 0) {
    return;
  }
  for (r = 0; r < 50; r++) {
    int y = r == 49 ? ultima : (inizio * 100 + 960 * r) / 100;
    const uint32_t *riga;
    if (y > h - 1) {
      y = h - 1;
    }
    riga = (const uint32_t *)((const uint8_t *)pixels + y * pitch);
    for (k = 0; k < 80; k++) {
      int x = k == 79 ? 799 : 10 * k + 1;
      uint32_t p;
      if (x > w - 1) {
        x = w - 1;
      }
      p = riga[x];
      m334_miniatura[r * 80 + k] = (uint8_t)(((p >> 16) & 0xE0) | ((p >> 11) & 0x1C) | ((p >> 6) & 0x03));
    }
  }
}

uint8_t bmc_m65_334_dma_source_mreader(const uint32_t addr32) {
  if ((addr32 & 0x0FFFF000U) == 0x0FFD4000U) {
    return m334_miniatura[addr32 & 0xFFFU];
  }
  return memory_dma_source_mreader(addr32);
}
