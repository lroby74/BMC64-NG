








#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "xemu/emutools.h"
#include "cart.h"

extern void bmc_m65_reset(int soft);


int bmc_m65_338_attacca(const char *file) {
  const int r = cart_attach(file);
  unsigned a;
  if (r > 0) {
    bmc_m65_reset(0);
  }
  printf("[M65CART] Attach %s: %d (%s); $4008000:", file != NULL ? file : "-", r,
         r > 0 ? "M65 a $8007, hard reset" : (r == 0 ? "senza M65 a $8007, nessun reset" : "non attaccata"));
  for (a = 0x8000; a < 0x8010; a++) {
    printf(" %02X", cart_read_byte(a));
  }
  printf("\n");
  return r;
}

void bmc_m65_338_stacca(void) {
  const bool c_era = cart_is_attached();
  cart_detach();
  printf("[M65CART] Detach: %s\n", c_era ? "staccata, nessun reset (come Xemu)" : "non c'era nessuna cartuccia");
}

const char *bmc_m65_338_nome(void) {
  return cart_is_attached() ? cart_get_fn() : NULL;
}
