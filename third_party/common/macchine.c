
#include "macchine.h"

#include <strings.h>

static const char *const nomi[MAC_N] = {"C64", "C128", "C64 DTV", "VIC-20", "C16-Plus4", "C65-MEGA65", "PET"};
static int accesa = MAC_C64;
static int attive = 1;

const char *mac_cartella(int m) {
  return m >= 0 && m < MAC_N ? nomi[m] : "";
}

int mac_di(const char *nome) {
  int m;

  if (nome == 0) {
    return -1;
  }
  for (m = 0; m < MAC_N; m++) {
    if (strcasecmp(nome, nomi[m]) == 0) {
      return m;
    }
  }
  if (strcasecmp(nome, "C16") == 0) {
    return MAC_PLUS4;
  }
  if (strcasecmp(nome, "VIC20") == 0) {
    return MAC_VIC20;
  }
  return -1;
}

void mac_imposta(int a, int con) {
  if (a >= 0 && a < MAC_N) {
    accesa = a;
  }
  attive = con != 0;
}

int mac_accesa(void) {
  return accesa;
}

int mac_attive(void) {
  return attive;
}

int mac_ordine(unsigned quali, int *ordine) {
  int n = 0, m;

  if (quali & (1u << accesa)) {
    ordine[n++] = accesa;
  }
  for (m = 0; m < MAC_N; m++) {
    if (m != accesa && (quali & (1u << m))) {
      ordine[n++] = m;
    }
  }
  return n;
}
