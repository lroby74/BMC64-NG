










#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "xemu/emutools.h"
#include "xemu/d81access.h"
#include "sdcard.h"
#include "sdcontent.h"
#include "memcontent.h"

extern int bmc_m65_335_immagine, bmc_m65_335_nuova;
extern ssize_t xemu_safe_read(int fd, void *buffer, size_t length);
extern int bmc_m65_335_elenco_uguale(void);
extern void bmc_m65_335_elenco_scrivi(void);
extern void bmc_m65_d81_attach_fd(int which, int fd, off_t offset, int mode);
extern void bmc_m65_reset(int soft);

static int m335_visto = 0, m335_formattata = 0, m335_sistema = 0;




static const char m335_firma_id[] = "XemuInfoBlock_PleaseDoNotDeleteOrModifyThanks";

static void m335_metti_firma(void) {
  Uint8 b[512];
  const int r = (int)strlen(m335_firma_id) + 1;
  memset(b, 0, sizeof b);
  strcpy((char *)b, m335_firma_id);
  b[r + 0] = (Uint8)((MEMCONTENT_VERSION_ID) & 0xFF);
  b[r + 1] = (Uint8)(((MEMCONTENT_VERSION_ID) >> 8) & 0xFF);
  b[r + 2] = (Uint8)(((MEMCONTENT_VERSION_ID) >> 16) & 0xFF);
  b[r + 3] = (Uint8)(((MEMCONTENT_VERSION_ID) >> 24) & 0xFF);
  printf("[M65] SD: la firma di Xemu nella SD.IMG (versione %d): %d\n", MEMCONTENT_VERSION_ID,
         sdcard_write_block(XEMU_INFO_SDCARD_BLOCK_NO, b));
}

static int m335_tutto_zero(const Uint8 *b) {
  int i;
  for (i = 0; i < 512; i++) {
    if (b[i] != 0) {
      return 0;
    }
  }
  return 1;
}





extern int bmc_m65_443_versa(const char *da);
int bmc_m65_443_fd = -1;

ssize_t bmc_m65_443_safe_read(int fd, void *buffer, size_t length) {
  bmc_m65_443_fd = fd;
  return xemu_safe_read(fd, buffer, length);
}


extern void overlay_avviso(const char *testo);
extern void bmc_m65_443_conta(void);
extern unsigned long long bmc_m65_443_byte;
extern unsigned long bmc_m65_443_portati, bmc_m65_443_saltati;
static Uint32 m443_ultimo = 0;
static int m443_detto = 0;

void bmc_m65_443_passo(unsigned long long fatti) {
  const Uint32 ora = SDL_GetTicks();
  char t[48];
  if ((Sint32)(ora - m443_ultimo) < 500 || bmc_m65_443_byte == 0) {
    return;
  }
  m443_ultimo = ora;
  m443_detto = 1;
  snprintf(t, sizeof t, "MEGA65/SD: COPYING %d%%", (int)(fatti * 100 / bmc_m65_443_byte));
  overlay_avviso(t);
  SDL_RenderPresent(sdl_ren);
}

static int m443_porta(Uint32 size_in_blocks, const char *da, int options) {
  char t[48];
  int r = sdcontent_handle(size_in_blocks, NULL, options);
  if (r) {
    return r;
  }
  bmc_m65_443_conta();
  m443_detto = 0;
  m443_ultimo = SDL_GetTicks() + 200;
  r = bmc_m65_443_versa(da);
  if (r > 0) {
    snprintf(t, sizeof t, "MEGA65 SD FULL: %lu FILES LEFT OUT", bmc_m65_443_saltati);
    overlay_avviso(t);
  } else if (r == 0 && m443_detto) {
    snprintf(t, sizeof t, "MEGA65/SD: %lu FILES COPIED", bmc_m65_443_portati);
    overlay_avviso(t);
  } else if (r < 0) {
    overlay_avviso("MEGA65/SD: FILES NOT COPIED");
  }
  return r;
}

int bmc_m65_335_sdcontent_handle(Uint32 size_in_blocks, const char *update_dir_path, int options) {
  int r;
  if (!bmc_m65_335_immagine) {
    if (update_dir_path != NULL && options == 0) {
      return m443_porta(size_in_blocks, update_dir_path, 0);
    }
    return sdcontent_handle(size_in_blocks, update_dir_path, options);
  }
  if (!m335_visto) {
    Uint8 b[512];
    m335_visto = 1;
    if (sdcard_read_block(0, b) == 0 && m335_tutto_zero(b)) {
      r = m443_porta(size_in_blocks, "/MEGA65/SD", SDCONTENT_FORCE_FDISK);
      m335_formattata = 1;
      printf("[M65] SD: /MEGA65/SD.IMG formattata (MBR, FAT32, partizione di sistema) coi file di MEGA65/SD: %d; hard reset\n", r);
      bmc_m65_reset(0);
    }
  }
  if (update_dir_path == NULL && (options & SDCONTENT_DO_FILES)) {
    const int firma = sdcontent_check_xemu_signature();
    if (!m335_formattata && firma == MEMCONTENT_VERSION_ID) {
      printf("[M65] SD: i file di sistema di Xemu ci sono gia' (firma %d): non si riscrivono\n", firma);
      return 0;
    }
    m335_sistema = 1;
    r = sdcontent_handle(size_in_blocks, update_dir_path, options);
    if (sdcontent_check_xemu_signature() != MEMCONTENT_VERSION_ID) {
      m335_metti_firma();
    }
    return r;
  }
  if (update_dir_path != NULL && options == 0) {
    if (!m335_formattata && !m335_sistema && bmc_m65_335_elenco_uguale()) {
      printf("[M65] SD: i file di MEGA65/SD sono quelli dell'ultima volta: non si riscrivono\n");
      return 0;
    }
    r = m443_porta(size_in_blocks, update_dir_path, 0);
    if (r == 0) {
      bmc_m65_335_elenco_scrivi();
    }
    return r;
  }
  return sdcontent_handle(size_in_blocks, update_dir_path, options);
}

void bmc_m65_335_d81_attach_fd(int which, int fd, off_t offset, int mode) {
  if (bmc_m65_335_immagine && fd >= 0) {
    printf("[M65] SD: la D81 dell'unita' %d dentro SD.IMG (settore %lu) va al file vero di MEGA65/SD\n", which,
           (unsigned long)(offset >> 9));
    bmc_m65_d81_attach_fd(which, -1, offset, mode);
    return;
  }
  d81access_attach_fd(which, fd, offset, mode);
}



int bmc_m65_335_configure_valida(void) {
  Uint8 b[512];
  if (!bmc_m65_335_immagine) {
    return 0;
  }
  if (sdcard_get_size() == 0) {
    return -1;
  }
  if (sdcard_read_block(1, b) != 0) {
    return 0;
  }
  return b[0] == 1 && b[1] == 1 && (b[0x0E] & 0x80) != 0;
}
