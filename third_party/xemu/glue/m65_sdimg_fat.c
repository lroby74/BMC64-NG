








#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <fatfs/ff.h>

int bmc_m65_335_immagine = 0;
int bmc_m65_335_nuova = 0;
unsigned long bmc_m65_335_mib = 0;

#define M335_IMG "SD:/MEGA65/SD.IMG"
#define M335_TMP "SD:/MEGA65/SD.TMP"
#define M335_LST "SD:/MEGA65/SD.LST"
#define M335_MIN (64ULL << 20)
#define M335_MAX 0x7F000000ULL

static BYTE m335_zeri[32768];
static char m335_buf[2][128];

static int m335_crea(FSIZE_t misura) {
  FIL f;
  FRESULT r;
  UINT w = 0;
  unsigned i;
  f_unlink(M335_TMP);
  r = f_open(&f, M335_TMP, FA_CREATE_ALWAYS | FA_WRITE);
  if (r != FR_OK) {
    printf("[M65] SD: non si crea %s (FatFs %d)\n", M335_TMP, (int)r);
    return -1;
  }
  r = f_lseek(&f, misura);
  if (r != FR_OK || f_size(&f) != misura) {
    printf("[M65] SD: %s non arriva a %llu byte (FatFs %d, %llu)\n", M335_TMP, (unsigned long long)misura, (int)r,
           (unsigned long long)f_size(&f));
    f_close(&f);
    f_unlink(M335_TMP);
    return -2;
  }
  r = f_lseek(&f, 0);
  for (i = 0; r == FR_OK && i < (1U << 20) / sizeof m335_zeri; i++) {
    r = f_write(&f, m335_zeri, sizeof m335_zeri, &w);
    if (r == FR_OK && w != sizeof m335_zeri) {
      r = FR_DENIED;
    }
  }
  if (f_close(&f) != FR_OK || r != FR_OK) {
    printf("[M65] SD: il primo MiB di %s non si scrive (FatFs %d)\n", M335_TMP, (int)r);
    f_unlink(M335_TMP);
    return -3;
  }
  r = f_rename(M335_TMP, M335_IMG);
  if (r != FR_OK) {
    printf("[M65] SD: %s non diventa %s (FatFs %d)\n", M335_TMP, M335_IMG, (int)r);
    f_unlink(M335_TMP);
    return -4;
  }
  return 0;
}

int bmc_m65_335_prepara(void) {
  FILINFO fno;
  FATFS *fs = NULL;
  DWORD libere = 0;
  unsigned long long libero;
  FSIZE_t misura;
  bmc_m65_335_immagine = 0;
  bmc_m65_335_nuova = 0;
  if (f_stat(M335_IMG, &fno) == FR_OK) {
    if ((unsigned long long)fno.fsize >= M335_MIN && (unsigned long long)fno.fsize < M335_MAX && (fno.fsize & 511) == 0) {
      bmc_m65_335_immagine = 1;
      bmc_m65_335_mib = (unsigned long)(fno.fsize >> 20);
      printf("[M65] SD: /MEGA65/SD.IMG, %lu MiB: la SD del MEGA65 che resta\n", bmc_m65_335_mib);
      return 1;
    }
    printf("[M65] SD: /MEGA65/SD.IMG ha una misura che Xemu non prende (%llu byte): la SD in memoria di prima\n",
           (unsigned long long)fno.fsize);
    return 0;
  }
  if (f_getfree("SD:", &libere, &fs) != FR_OK || fs == NULL) {
    printf("[M65] SD: lo spazio libero della scheda non si legge: la SD in memoria di prima\n");
    return 0;
  }
  libero = (unsigned long long)libere * fs->csize * 512ULL;
  if (libero >= (1536ULL << 20)) {
    misura = (FSIZE_t)1024 << 20;
  } else if (libero >= (768ULL << 20)) {
    misura = (FSIZE_t)512 << 20;
  } else if (libero >= (384ULL << 20)) {
    misura = (FSIZE_t)256 << 20;
  } else {
    printf("[M65] SD: sulla scheda solo %llu MiB liberi: la SD in memoria di prima\n", libero >> 20);
    return 0;
  }
  if (m335_crea(misura)) {
    printf("[M65] SD: la SD in memoria di prima\n");
    return 0;
  }
  bmc_m65_335_immagine = 1;
  bmc_m65_335_nuova = 1;
  bmc_m65_335_mib = (unsigned long)(misura >> 20);
  printf("[M65] SD: creata /MEGA65/SD.IMG, %lu MiB (la scheda ne aveva %llu liberi): si formatta al primo giro degli eventi\n",
         bmc_m65_335_mib, libero >> 20);
  return 1;
}



static DIR m443_d;
static char m443_p[1100];

static const char *m443_fatfs(const char *dove) {
  snprintf(m443_p, sizeof m443_p, "SD:%s", dove);
  return m443_p;
}

int bmc_m65_443_cartella_apri(const char *dove) {
  return f_opendir(&m443_d, m443_fatfs(dove)) == FR_OK ? 0 : -1;
}

int bmc_m65_443_cartella_voce(char *nome, size_t max, unsigned long long *misura, unsigned long *ora, int *cartella) {
  FILINFO fno;
  if (f_readdir(&m443_d, &fno) != FR_OK) {
    return -1;
  }
  if (fno.fname[0] == '\0') {
    return 0;
  }
  snprintf(nome, max, "%s", fno.fname);
  *misura = (unsigned long long)fno.fsize;
  *ora = ((unsigned long)fno.fdate << 16) | fno.ftime;
  *cartella = (fno.fattrib & AM_DIR) != 0;
  return 1;
}

void bmc_m65_443_cartella_chiudi(void) {
  f_closedir(&m443_d);
}


void bmc_m65_443_cartelle_fai(const char *percorso) {
  char *b;
  m443_fatfs(percorso);
  for (b = strchr(m443_p + 4, '/'); b != NULL; b = strchr(b + 1, '/')) {
    *b = '\0';
    f_mkdir(m443_p);
    *b = '/';
  }
}






#define M805_MISURA 131072UL
static const char *const m805_dove[2] = {"/MEGA65/MEGA65.ROM", "/MEGA65/SD/MEGA65.ROM"};

const char *bmc_m65_805_rom(int *c_e) {
  char p[40];
  FILINFO fno;
  int k;
  if (c_e != NULL) {
    *c_e = 0;
  }
  for (k = 0; k < 2; k++) {
    snprintf(p, sizeof p, "SD:%s", m805_dove[k]);
    if (f_stat(p, &fno) == FR_OK && !(fno.fattrib & AM_DIR)) {
      if (c_e != NULL) {
        *c_e = 1;
      }
      if (fno.fsize == M805_MISURA) {
        return m805_dove[k];
      }
    }
  }
  return NULL;
}


int bmc_m65_805_di_fuori(const char **dove, unsigned long long *misura, unsigned long *ora) {
  FILINFO fno;
  if (bmc_m65_805_rom(NULL) != m805_dove[0] || f_stat("SD:/MEGA65/MEGA65.ROM", &fno) != FR_OK) {
    return 0;
  }
  *dove = m805_dove[0];
  *misura = (unsigned long long)fno.fsize;
  *ora = ((unsigned long)fno.fdate << 16) | fno.ftime;
  return 1;
}


static unsigned long long m443_h;
static unsigned long m443_file, m443_cartelle;
unsigned long long bmc_m65_443_byte = 0;

static void m443_mescola(const char *s) {
  do {
    m443_h = (m443_h ^ (unsigned char)*s) * 1099511628211ULL;
  } while (*s++ != '\0');
}

static int m443_impronta(char *p, size_t n, int livello) {
  DIR d;
  FILINFO fno;
  const size_t l = strlen(p);
  int r = 0;
  if (f_opendir(&d, p) != FR_OK) {
    return -1;
  }
  while (r == 0 && f_readdir(&d, &fno) == FR_OK && fno.fname[0] != '\0') {
    const char *q = strrchr(fno.fname, '.');
    char numeri[48];
    if (fno.fname[0] == '.' || ((fno.fattrib & AM_DIR) && livello >= 8) || l + strlen(fno.fname) + 2 > n) {
      continue;
    }
    p[l] = '/';
    strcpy(p + l + 1, fno.fname);
    m443_mescola(p);
    if (fno.fattrib & AM_DIR) {
      m443_cartelle++;
      r = m443_impronta(p, n, livello + 1);
    } else {
      const int disco = q != NULL && (strcasecmp(q, ".d81") == 0 || strcasecmp(q, ".d64") == 0 || strcasecmp(q, ".d65") == 0 || strcasecmp(q, ".d71") == 0);
      snprintf(numeri, sizeof numeri, "|%llu|%lu", (unsigned long long)fno.fsize, disco ? 0UL : (((unsigned long)fno.fdate << 16) | fno.ftime));
      m443_mescola(numeri);
      m443_file++;
      bmc_m65_443_byte += fno.fsize;
    }
    p[l] = '\0';
  }
  f_closedir(&d);
  return r;
}


static void m805_mescola_file(const char *percorso) {
  static BYTE b[8192];
  FIL f;
  UINT letti = 0, i;
  if (f_open(&f, percorso, FA_READ) != FR_OK) {
    return;
  }
  while (f_read(&f, b, sizeof b, &letti) == FR_OK && letti != 0) {
    for (i = 0; i < letti; i++) {
      m443_h = (m443_h ^ b[i]) * 1099511628211ULL;
    }
  }
  f_close(&f);
}

static int m335_elenco(char *buf, size_t n) {
  m443_h = 14695981039346656037ULL;
  m443_file = m443_cartelle = 0;
  bmc_m65_443_byte = 0;
  strcpy(m443_p, "SD:/MEGA65/SD");
  if (m443_impronta(m443_p, sizeof m443_p, 0)) {
    return -1;
  }
  {
    const char *dove;
    unsigned long long misura;
    unsigned long ora;
    if (bmc_m65_805_di_fuori(&dove, &misura, &ora)) {
      m443_mescola(dove);
      m805_mescola_file("SD:/MEGA65/MEGA65.ROM");
      bmc_m65_443_byte += misura;
    }
  }

  return snprintf(buf, n, "854|%016llx|%lu file|%lu cartelle\n", m443_h, m443_file, m443_cartelle);
}

void bmc_m65_443_conta(void) {
  m335_elenco(m335_buf[0], sizeof m335_buf[0]);
}

int bmc_m65_335_elenco_uguale(void) {
  FIL f;
  UINT letti = 0;
  const int k = m335_elenco(m335_buf[0], sizeof m335_buf[0]);
  if (k < 0 || f_open(&f, M335_LST, FA_READ) != FR_OK) {
    return 0;
  }
  if (f_read(&f, m335_buf[1], sizeof m335_buf[1] - 1, &letti) != FR_OK) {
    letti = 0;
  }
  f_close(&f);
  return (int)letti == k && memcmp(m335_buf[0], m335_buf[1], (size_t)k) == 0;
}

void bmc_m65_335_elenco_scrivi(void) {
  FIL f;
  UINT w = 0;
  const int k = m335_elenco(m335_buf[0], sizeof m335_buf[0]);
  if (k < 0 || f_open(&f, M335_LST, FA_CREATE_ALWAYS | FA_WRITE) != FR_OK) {
    return;
  }
  f_write(&f, m335_buf[0], (UINT)k, &w);
  f_close(&f);
}
