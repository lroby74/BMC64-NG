/*
 * bmc_nib.c - .nib disk images converted to G64 for BMC64-NG.
 *
 * The conversion is the one of nibconv, from nibtools by Pete Rittwage
 * (GPL v3, in nibtools/): its globals and the NIB -> G64 path of its
 * main(), with its default options, made into a function.
 */





#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "mnibarch.h"
#include "gcr.h"
#include "nibtools.h"
#include "prot.h"
#include "bmc_nib.h"




extern void bmc_nib_cartella(void);



BYTE track_density[MAX_HALFTRACKS_1541 + 2];
BYTE track_alignment[MAX_HALFTRACKS_1541 + 2];
size_t track_length[MAX_HALFTRACKS_1541 + 2];
int file_buffer_size;
int start_track, end_track, track_inc;
int reduce_sync, reduce_badgcr, reduce_gap;
int fix_gcr, align, force_align;
int gap_match_length;
int cap_min_ignore;
int skip_halftracks;
int verbose;
int rpm_real;
int auto_capacity_adjust;
int skew;
int align_disk;
int ihs;
int mode;
int unformat_passes;
int capacity_margin;
int align_delay;
int increase_sync = 0;
int presync = 0;
BYTE fillbyte = 0x55;
BYTE drive = 8;
char * cbm_adapter = "";
int use_floppycode_srq = 0;
int override_srq = 0;
int extra_capacity_margin=5;
int sync_align_buffer=0;
int fattrack=0;
int track_match=0;
int old_g64=0;
int read_killer=1;
int backwards=0;
int nb2cycle=0;


void usage(void) {
}

#define DIM_BUFFER ((size_t)(MAX_HALFTRACKS_1541 + 2) * NIB_TRACK_LENGTH)


static BYTE sector_map_0[MAX_TRACKS_1541 + 1], sector_gap_length_0[MAX_TRACKS_1541 + 1];
static BYTE speed_map_0[MAX_TRACKS_1541 + 1], align_map_0[MAX_TRACKS_1541 + 1];
static BYTE reduce_map_0[MAX_TRACKS_1541 + 1];
static size_t capacity_0[4], capacity_min_0[4], capacity_max_0[4];
static int tabelle_fotografate = 0;

static void come_un_nibconv_appena_lanciato(void) {
  if (!tabelle_fotografate) {
    memcpy(sector_map_0, sector_map, sizeof sector_map_0);
    memcpy(sector_gap_length_0, sector_gap_length, sizeof sector_gap_length_0);
    memcpy(speed_map_0, speed_map, sizeof speed_map_0);
    memcpy(align_map_0, align_map, sizeof align_map_0);
    memcpy(reduce_map_0, reduce_map, sizeof reduce_map_0);
    memcpy(capacity_0, capacity, sizeof capacity_0);
    memcpy(capacity_min_0, capacity_min, sizeof capacity_min_0);
    memcpy(capacity_max_0, capacity_max, sizeof capacity_max_0);
    tabelle_fotografate = 1;
  } else {
    memcpy(sector_map, sector_map_0, sizeof sector_map_0);
    memcpy(sector_gap_length, sector_gap_length_0, sizeof sector_gap_length_0);
    memcpy(speed_map, speed_map_0, sizeof speed_map_0);
    memcpy(align_map, align_map_0, sizeof align_map_0);
    memcpy(reduce_map, reduce_map_0, sizeof reduce_map_0);
    memcpy(capacity, capacity_0, sizeof capacity_0);
    memcpy(capacity_min, capacity_min_0, sizeof capacity_min_0);
    memcpy(capacity_max, capacity_max_0, sizeof capacity_max_0);
  }
  memset(track_density, 0, sizeof track_density);
  memset(track_alignment, 0, sizeof track_alignment);
  memset(track_length, 0, sizeof track_length);
  file_buffer_size = 0;
  start_track = end_track = track_inc = 0;
  reduce_sync = reduce_badgcr = reduce_gap = 0;
  fix_gcr = align = force_align = 0;
  gap_match_length = cap_min_ignore = skip_halftracks = verbose = rpm_real = 0;
  auto_capacity_adjust = skew = align_disk = ihs = mode = 0;
  unformat_passes = capacity_margin = align_delay = 0;
  increase_sync = 0;
  presync = 0;
  fillbyte = 0x55;
  drive = 8;
  cbm_adapter = "";
  use_floppycode_srq = 0;
  override_srq = 0;
  extra_capacity_margin = 5;
  sync_align_buffer = 0;
  fattrack = 0;
  track_match = 0;
  old_g64 = 0;
  read_killer = 1;
  backwards = 0;
  nb2cycle = 0;
}

static long misura_del_file(const char *path) {
  FILE *f = fopen(path, "rb");
  long n;
  if (f == NULL) {
    return -1;
  }
  if (fseek(f, 0, SEEK_END) != 0) {
    fclose(f);
    return -1;
  }
  n = ftell(f);
  fclose(f);
  return n;
}


static int intestazione_buona(const BYTE *b, long misura) {
  int h, t = 0;
  if (memcmp(b, "MNIB-1541-RAW", 13) != 0) {
    return 0;
  }
  for (h = 0; 0x10 + h + 1 < 0x100; h += 2) {
    int traccia = b[0x10 + h];
    if (traccia == 0) {
      return t > 0;
    }
    if (traccia > MAX_HALFTRACKS_1541 + 1) {
      return 0;
    }
    if ((long)(t + 1) * NIB_TRACK_LENGTH + 0x100 > misura) {
      return 0;
    }
    t++;
  }
  return 0;
}

int bmc_nib_in_g64(const char *nib_path, const char *g64_path) {
  BYTE *file_buffer = NULL, *track_buffer = NULL;
  char in[256], out[256];
  long misura;
  int t, fatto = 0;

  if (strlen(nib_path) >= sizeof in || strlen(g64_path) >= sizeof out) {
    return 0;
  }
  strcpy(in, nib_path);
  strcpy(out, g64_path);
  misura = misura_del_file(in);
  if (misura < 0x100 || misura > (long)DIM_BUFFER) {
    printf("bmc_nib: %s: misura %ld, non e' un .NIB\n", in, misura);
    return 0;
  }

  come_un_nibconv_appena_lanciato();

  start_track = 1 * 2;
  end_track = 42 * 2;
  track_inc = 1;
  fix_gcr = 1;
  reduce_sync = 4;
  skip_halftracks = 0;
  align = ALIGN_NONE;
  force_align = ALIGN_NONE;
  gap_match_length = 7;
  cap_min_ignore = 0;
  verbose = 0;
  rpm_real = 295;
  memset(reduce_map, REDUCE_SYNC, MAX_TRACKS_1541+1);
  for (t = 0; t < MAX_TRACKS_1541+1; t++) {
    track_length[t] = NIB_TRACK_LENGTH;
  }
  file_buffer = malloc(DIM_BUFFER);
  track_buffer = malloc(DIM_BUFFER);
  if (file_buffer == NULL || track_buffer == NULL) {
    goto fine;
  }
  memset(file_buffer, 0x00, DIM_BUFFER);
  memset(track_buffer, 0x00, DIM_BUFFER);


  if (!(file_buffer_size = load_file(in, file_buffer))) {
    goto fine;
  }
  if (!intestazione_buona(file_buffer, file_buffer_size)) {
    printf("bmc_nib: %s: intestazione del .NIB non valida\n", in);
    goto fine;
  }
  if (!(read_nib(file_buffer, file_buffer_size, track_buffer, track_density, track_length))) {
    goto fine;
  }
  align_tracks(track_buffer, track_density, track_length, track_alignment);
  search_fat_tracks(track_buffer, track_density, track_length);
  if (skip_halftracks) {
    track_inc = 2;
  }
  if (!(write_g64(out, track_buffer, track_density, track_length))) {
    goto fine;
  }
  fatto = 1;

fine:
  free(file_buffer);
  free(track_buffer);
  return fatto;
}

int bmc_nib_e_nib(const char *path) {
  size_t n = strlen(path);
  return n > 4 && path[n - 4] == '.' && tolower((unsigned char)path[n - 3]) == 'n' &&
         tolower((unsigned char)path[n - 2]) == 'i' && tolower((unsigned char)path[n - 1]) == 'b';
}






#define NIB_ELENCO BMC_NIB_DIR "/NIB-LIST.TXT"

static unsigned long somma_del_file(const char *path) {
  FILE *f = fopen(path, "rb");
  unsigned char *pezzo = malloc(65536);
  unsigned long c = 0xffffffffUL;
  size_t n, i;
  int k;

  if (f == NULL || pezzo == NULL) {
    if (f != NULL) {
      fclose(f);
    }
    free(pezzo);
    return 0;
  }
  while ((n = fread(pezzo, 1, 65536, f)) > 0) {
    for (i = 0; i < n; i++) {
      c ^= pezzo[i];
      for (k = 0; k < 8; k++) {
        c = (c >> 1) ^ ((c & 1) ? 0xedb88320UL : 0);
      }
    }
  }
  fclose(f);
  free(pezzo);
  c = (c ^ 0xffffffffUL) & 0xffffffffUL;
  return c != 0 ? c : 1;
}

static const char *senza_sd(const char *p) {
  return (p[0] == 'S' || p[0] == 's') && (p[1] == 'D' || p[1] == 'd') && p[2] == ':' ? p + 3 : p;
}

static int file_c_e(const char *p) {
  FILE *f = fopen(p, "rb");
  int c;
  if (f == NULL) {
    return 0;
  }
  c = fgetc(f);
  fclose(f);
  return c != EOF;
}


static int nib_nell_elenco(const char *nib_path, unsigned long somma, char *nome, size_t max) {
  FILE *f = fopen(NIB_ELENCO, "r");
  char riga[900];
  int trovato = 0;

  if (f == NULL) {
    return 0;
  }
  while (fgets(riga, sizeof(riga), f) != NULL) {
    char *b1 = strchr(riga, '|'), *b2 = b1 != NULL ? strchr(b1 + 1, '|') : NULL;
    if (b2 == NULL) {
      continue;
    }
    b2[1 + strcspn(b2 + 1, "\r\n")] = '\0';
    *b1 = '\0';
    if (strtoul(b1 + 1, NULL, 16) == somma && strcasecmp(b2 + 1, senza_sd(nib_path)) == 0 && strlen(riga) < max) {
      strcpy(nome, riga);
      trovato = 1;
    }
  }
  fclose(f);
  return trovato;
}

static int file_uguali(const char *a, const char *b) {
  FILE *fa = fopen(a, "rb"), *fb = fopen(b, "rb");
  int ca = 0, cb = 0;

  if (fa != NULL && fb != NULL) {
    do {
      ca = fgetc(fa);
      cb = fgetc(fb);
    } while (ca == cb && ca != EOF);
  }
  if (fa != NULL) {
    fclose(fa);
  }
  if (fb != NULL) {
    fclose(fb);
  }
  return fa != NULL && fb != NULL && ca == cb;
}

int bmc_nib_prepara(const char *nib_path, char *out, unsigned int out_len) {
  const char *nome = strrchr(nib_path, '/');
  size_t n;
  nome = nome ? nome + 1 : nib_path;
  if (strchr(nome, ':') != NULL) {
    nome = strchr(nome, ':') + 1;
  }
  n = strlen(nome);
  if (n <= 4 || strlen(BMC_NIB_DIR) + 1 + (n - 4) + 10 + 1 > out_len) {
    return -1;
  }

  bmc_nib_cartella();

  {
    char g64[300], primo[320];
    unsigned long somma = somma_del_file(nib_path);
    FILE *f;
    int k;

    if (somma != 0 && nib_nell_elenco(nib_path, somma, g64, sizeof(g64)) && strlen(BMC_NIB_DIR) + 1 + strlen(g64) < out_len) {
      snprintf(out, out_len, "%s/%s", BMC_NIB_DIR, g64);
      if (file_c_e(out)) {
        printf("bmc_nib: %s -> %s, quello di prima coi suoi salvataggi\n", nib_path, out);
        return 0;
      }
    }
    for (k = 1; k < 100; k++) {
      if (k == 1) {
        snprintf(g64, sizeof(g64), "%.*s.g64", (int)(n - 4), nome);
      } else {
        snprintf(g64, sizeof(g64), "%.*s (%d).g64", (int)(n - 4), nome, k);
      }
      snprintf(out, out_len, "%s/%s", BMC_NIB_DIR, g64);
      if (!file_c_e(out)) {
        break;
      }
    }
    printf("bmc_nib: %s -> %s\n", nib_path, out);
    if (!bmc_nib_in_g64(nib_path, out)) {
      remove(out);
      return -1;
    }

    if (k == 2) {
      snprintf(primo, sizeof(primo), "%s/%.*s.g64", BMC_NIB_DIR, (int)(n - 4), nome);
      if (file_uguali(primo, out)) {
        remove(out);
        snprintf(g64, sizeof(g64), "%.*s.g64", (int)(n - 4), nome);
        snprintf(out, out_len, "%s", primo);
      }
    }
    f = somma != 0 ? fopen(NIB_ELENCO, "a") : NULL;
    if (f != NULL) {
      fprintf(f, "%s|%08lx|%s\n", g64, somma, senza_sd(nib_path));
      if (fclose(f) != 0) {
        printf("bmc_nib: %s non si scrive: la prossima volta il G64 si rifa' con un altro nome\n", NIB_ELENCO);
      }
    }
  }
  return 0;
}
