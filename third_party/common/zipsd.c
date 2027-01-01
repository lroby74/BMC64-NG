



#include "zipsd.h"

#include <errno.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>

#define MINIZ_NO_STDIO
#define MINIZ_NO_TIME
#define MINIZ_NO_MALLOC
#define MINIZ_NO_ARCHIVE_APIS
#define MINIZ_NO_ZLIB_APIS
#define MINIZ_NO_ZLIB_COMPATIBLE_NAMES
#include "../miniz/miniz.h"

#include "lzma/7z.h"
#include "lzma/7zCrc.h"
#include "lzma/LzmaEnc.h"

#define ZS_TENUTI 2
#define ZS_PERCORSO 1024
#define ZS_NOME 128
#define ZS_LOOK (64u * 1024u)

enum { ZS_ZIP = 1, ZS_7Z = 2 };

struct zs_voce {
  char *nome;
  int cartella;
  unsigned long long dim;

  uint32_t metodo, crc, csize, usize, loff, bandiere, cd;

  uint32_t indice;
};

typedef struct {
  ISeekInStream vt;
  const Byte *dati;
  size_t n;
  size_t pos;
} ZsFlusso;

struct zs_arch {
  int usato;
  char percorso[ZS_PERCORSO];
  int tipo;
  unsigned char *dati;
  unsigned n;
  unsigned long long firma;
  unsigned orologio;
  struct zs_voce *voci;
  int nvoci;

  unsigned eocd;

  CSzArEx db;
  int db_ok;
  ZsFlusso flusso;
  CLookToRead2 look;
  UInt32 blocco;
  Byte *blocco_dati;
  size_t blocco_dim;
};

struct zs_cartella {
  char (*nomi)[ZS_NOME];
  unsigned char *cart;
  int n;
  int i;
};

static struct zs_arch tenuti[ZS_TENUTI];
static unsigned zs_orologio;
static char zs_err[240];
static int zs_crc_pronto;
static tinfl_decompressor zs_infl;
static tdefl_compressor *zs_defl;

static void sbaglio(const char *fmt, ...) {
  va_list ap;

  va_start(ap, fmt);
  vsnprintf(zs_err, sizeof(zs_err), fmt, ap);
  va_end(ap);
  printf("[ZIPSD] %s\n", zs_err);
}

const char *zipsd_errore(void) {
  return zs_err;
}

static void *zs_alloc(ISzAllocPtr p, size_t n) {
  (void)p;
  return n == 0 ? NULL : malloc(n);
}

static void zs_free(ISzAllocPtr p, void *a) {
  (void)p;
  free(a);
}

static const ISzAlloc zs_mem = {zs_alloc, zs_free};

static void crc_pronto(void) {
  if (!zs_crc_pronto) {
    CrcGenerateTable();
    zs_crc_pronto = 1;
  }
}

static uint32_t crc32_di(const void *p, size_t n) {
  crc_pronto();
  return CrcCalc(p, n);
}

static unsigned leggi16(const unsigned char *p) {
  return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

static uint32_t leggi32(const unsigned char *p) {
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}



static int volume_locale(const char *p, size_t *lv) {
  static const char *const v[] = {"SD:", "USB:", "USB2:", "USB3:", "NAS:"};
  size_t i;

  for (i = 0; i < sizeof(v) / sizeof(v[0]); i++) {
    size_t l = strlen(v[i]);
    if (strncasecmp(p, v[i], l) == 0) {
      *lv = l;
      return 1;
    }
  }
  if (p[0] == '/') {
    *lv = 0;
    return 1;
  }
  return 0;
}

static int finisce_contenitore(const char *s, size_t l) {
  return (l > 4 && strncasecmp(s + l - 4, ".zip", 4) == 0) || (l > 3 && strncasecmp(s + l - 3, ".7z", 3) == 0);
}

int zipsd_e_contenitore(const char *nome) {
  return nome != NULL && finisce_contenitore(nome, strlen(nome));
}

int zipsd_volume_locale(const char *p) {
  size_t lv;

  return p != NULL && volume_locale(p, &lv);
}

int zipsd_nel_nome(const char *p) {
  size_t lv, i, inizio;

  if (p == NULL || !volume_locale(p, &lv)) {
    return 0;
  }
  for (i = lv;;) {
    while (p[i] == '/') {
      i++;
    }
    inizio = i;
    while (p[i] != '\0' && p[i] != '/') {
      i++;
    }
    if (p[i] == '\0') {
      return 0;
    }
    if (i > inizio && finisce_contenitore(p + inizio, i - inizio)) {
      size_t j = i;
      while (p[j] == '/') {
        j++;
      }
      return p[j] != '\0';
    }
  }
}

static int contenitore_tenuto(const char *c) {
  int i;

  for (i = 0; i < ZS_TENUTI; i++) {
    if (tenuti[i].usato && strcasecmp(tenuti[i].percorso, c) == 0) {
      return 1;
    }
  }
  return 0;
}



static int dividi(const char *p, char *cont, size_t maxc, const char **dentro) {
  size_t lv, i, inizio;

  if (p == NULL || !volume_locale(p, &lv)) {
    return 0;
  }
  i = lv;
  while (p[i] == '/') {
    i++;
  }
  for (;;) {
    inizio = i;
    while (p[i] != '\0' && p[i] != '/') {
      i++;
    }
    if (i > inizio && finisce_contenitore(p + inizio, i - inizio) && i < maxc) {
      unsigned long long firma = 0;
      int cartella = 0;
      memcpy(cont, p, i);
      cont[i] = '\0';
      if (contenitore_tenuto(cont) || (bmc_zipsd_firma(cont, &firma, &cartella) == 0 && !cartella)) {
        const char *d = p + i;
        while (*d == '/') {
          d++;
        }
        *dentro = d;
        return *d == '\0' ? 2 : 1;
      }
    }
    if (p[i] == '\0') {
      return 0;
    }
    while (p[i] == '/') {
      i++;
    }
    if (p[i] == '\0') {
      return 0;
    }
  }
}

int zipsd_di(const char *p) {
  char cont[ZS_PERCORSO];
  const char *dentro;

  return dividi(p, cont, sizeof(cont), &dentro);
}





static char *nome_pulito(const char *s, size_t l, int *cartella) {
  char *n = malloc(l + 1);
  size_t i, j = 0;

  if (n == NULL) {
    return NULL;
  }
  for (i = 0; i < l; i++) {
    unsigned char c = (unsigned char)s[i];
    if (c == '\\') {
      c = '/';
    } else if (c < 32 || c >= 127 || strchr(":*?\"<>|", c) != NULL) {
      c = '_';
    }
    if (c == '/' && (j == 0 || n[j - 1] == '/')) {
      continue;
    }
    n[j++] = (char)c;
  }
  *cartella = j > 0 && n[j - 1] == '/';
  while (j > 0 && n[j - 1] == '/') {
    j--;
  }
  n[j] = '\0';
  return n;
}

static void libera_voci(struct zs_arch *a) {
  int i;

  for (i = 0; i < a->nvoci; i++) {
    free(a->voci[i].nome);
  }
  free(a->voci);
  a->voci = NULL;
  a->nvoci = 0;
}



static int nomi_doppi(struct zs_arch *a) {
  int i, j, k;

  for (i = 1; i < a->nvoci; i++) {
    const char *n = a->voci[i].nome, *barra, *punto;
    size_t taglio;
    char *nuovo;

    if (a->voci[i].cartella || n[0] == '\0') {
      continue;
    }
    for (j = 0; j < i && (a->voci[j].cartella || strcasecmp(a->voci[j].nome, n) != 0); j++) {
    }
    if (j == i) {
      continue;
    }
    barra = strrchr(n, '/');
    barra = barra != NULL ? barra + 1 : n;
    punto = strrchr(barra, '.');
    taglio = punto != NULL && punto != barra ? (size_t)(punto - n) : strlen(n);
    nuovo = malloc(strlen(n) + 16);
    if (nuovo == NULL) {
      return -ENOMEM;
    }
    for (k = 2;; k++) {
      sprintf(nuovo, "%.*s (%d)%s", (int)taglio, n, k, n + taglio);
      for (j = 0; j < a->nvoci && strcasecmp(a->voci[j].nome, nuovo) != 0; j++) {
      }
      if (j == a->nvoci) {
        break;
      }
    }
    free(a->voci[i].nome);
    a->voci[i].nome = nuovo;
  }
  return 0;
}

static void libera_arch(struct zs_arch *a) {
  libera_voci(a);
  if (a->db_ok) {
    SzArEx_Free(&a->db, &zs_mem);
    a->db_ok = 0;
  }
  free(a->look.buf);
  a->look.buf = NULL;
  free(a->blocco_dati);
  a->blocco_dati = NULL;
  a->blocco_dim = 0;
  free(a->dati);
  a->dati = NULL;
  a->n = 0;
  a->usato = 0;
  a->percorso[0] = '\0';
}




static int zip_inizio(const unsigned char *z, unsigned n, unsigned *p, unsigned *voci, unsigned *fine) {
  long e;

  if (n < 22) {
    return -EIO;
  }
  for (e = (long)n - 22; e >= 0 && (long)n - e <= 65557; e--) {
    if (leggi32(z + e) == 0x06054b50u) {
      break;
    }
  }
  if (e < 0 || (long)n - e > 65557) {
    return -EIO;
  }
  if (leggi16(z + e + 4) != 0 || leggi16(z + e + 6) != 0 || leggi16(z + e + 8) != leggi16(z + e + 10) ||
      leggi16(z + e + 10) == 0xFFFFu || leggi32(z + e + 16) == 0xFFFFFFFFu) {
    return -ENOTSUP;
  }
  *fine = (unsigned)e;
  *voci = leggi16(z + e + 10);
  *p = leggi32(z + e + 16);
  return *p <= (unsigned)e ? 0 : -EIO;
}

static int zip_carica(struct zs_arch *a) {
  unsigned p, voci, fine, k;
  int r = zip_inizio(a->dati, a->n, &p, &voci, &fine);

  if (r == -ENOTSUP) {
    sbaglio("%s: zip64 or multi-disk zip, not supported", a->percorso);
    return r;
  }
  if (r < 0) {
    sbaglio("%s: not a zip (no central directory)", a->percorso);
    return r;
  }
  a->eocd = fine;
  a->voci = calloc((size_t)voci + 1, sizeof(struct zs_voce));
  if (a->voci == NULL) {
    return -ENOMEM;
  }
  for (k = 0; k < voci; k++) {
    struct zs_voce *v = &a->voci[a->nvoci];
    unsigned nl, el, cl;
    if (p > fine || fine - p < 46 || leggi32(a->dati + p) != 0x02014b50u) {
      sbaglio("%s: broken central directory (entry %u)", a->percorso, k);
      return -EIO;
    }
    nl = leggi16(a->dati + p + 28);
    el = leggi16(a->dati + p + 30);
    cl = leggi16(a->dati + p + 32);
    if (fine - p - 46 < nl + el + cl) {
      sbaglio("%s: broken central directory (entry %u)", a->percorso, k);
      return -EIO;
    }
    v->cd = p;
    v->bandiere = leggi16(a->dati + p + 8);
    v->metodo = leggi16(a->dati + p + 10);
    v->crc = leggi32(a->dati + p + 16);
    v->csize = leggi32(a->dati + p + 20);
    v->usize = leggi32(a->dati + p + 24);
    v->loff = leggi32(a->dati + p + 42);
    if (v->csize == 0xFFFFFFFFu || v->usize == 0xFFFFFFFFu || v->loff == 0xFFFFFFFFu) {
      sbaglio("%s: zip64 entry, not supported", a->percorso);
      return -ENOTSUP;
    }
    v->dim = v->usize;
    v->nome = nome_pulito((const char *)a->dati + p + 46, nl, &v->cartella);
    if (v->nome == NULL) {
      return -ENOMEM;
    }
    a->nvoci++;
    p += 46 + nl + el + cl;
  }
  return nomi_doppi(a);
}


static int zip_dati_da(const struct zs_arch *a, const struct zs_voce *v, unsigned *inizio) {
  const unsigned char *z = a->dati;

  if (v->loff > a->n || a->n - v->loff < 30 || leggi32(z + v->loff) != 0x04034b50u) {
    return -EIO;
  }
  *inizio = v->loff + 30 + leggi16(z + v->loff + 26) + leggi16(z + v->loff + 28);
  if (*inizio > a->n || v->csize > a->n - *inizio) {
    return -EIO;
  }
  return 0;
}

static int zip_scompatta(const unsigned char *in, uint32_t csize, uint32_t metodo, char *out, uint32_t usize) {
  if (metodo == 0) {
    if (csize != usize) {
      return -EIO;
    }
    if (usize > 0) {
      memcpy(out, in, usize);
    }
    return 0;
  }
  if (metodo == 8) {
    size_t in_n = csize, out_n = usize;
    tinfl_status st;
    tinfl_init(&zs_infl);
    st = tinfl_decompress(&zs_infl, in, &in_n, (mz_uint8 *)out, (mz_uint8 *)out, &out_n,
                          TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF);
    return st == TINFL_STATUS_DONE && out_n == usize ? 0 : -EIO;
  }
  return -ENOTSUP;
}

static int zip_leggi(struct zs_arch *a, const struct zs_voce *v, char **dati, unsigned *dim) {
  unsigned inizio;
  char *out;
  int r;

  if (v->bandiere & 1) {
    sbaglio("%s: '%s' is encrypted (password), not supported", a->percorso, v->nome);
    return -EACCES;
  }
  if (v->metodo != 0 && v->metodo != 8) {
    sbaglio("%s: '%s' uses compression method %u, only stored and deflate", a->percorso, v->nome, (unsigned)v->metodo);
    return -EIO;
  }
  if (v->usize > ZIPSD_VOCE_MASSIMO) {
    sbaglio("%s: '%s' is %u bytes, more than %u", a->percorso, v->nome, (unsigned)v->usize, ZIPSD_VOCE_MASSIMO);
    return -EFBIG;
  }
  if (zip_dati_da(a, v, &inizio) < 0) {
    sbaglio("%s: '%s': broken local header", a->percorso, v->nome);
    return -EIO;
  }
  out = malloc((size_t)v->usize + 1);
  if (out == NULL) {
    return -ENOMEM;
  }
  r = zip_scompatta(a->dati + inizio, v->csize, v->metodo, out, v->usize);
  if (r == 0 && crc32_di(out, v->usize) != v->crc) {
    r = -EIO;
  }
  if (r < 0) {
    free(out);
    sbaglio("%s: '%s' does not unpack (CRC or data)", a->percorso, v->nome);
    return -EIO;
  }
  out[v->usize] = '\0';
  *dati = out;
  *dim = v->usize;
  return 0;
}



static SRes flusso_leggi(ISeekInStreamPtr pp, void *buf, size_t *size) {
  Z7_CONTAINER_FROM_VTBL_TO_DECL_VAR_pp_vt_p(ZsFlusso)
  size_t resto = p->pos < p->n ? p->n - p->pos : 0;

  if (*size > resto) {
    *size = resto;
  }
  if (*size > 0) {
    memcpy(buf, p->dati + p->pos, *size);
    p->pos += *size;
  }
  return SZ_OK;
}

static SRes flusso_cerca(ISeekInStreamPtr pp, Int64 *pos, ESzSeek origin) {
  Z7_CONTAINER_FROM_VTBL_TO_DECL_VAR_pp_vt_p(ZsFlusso)
  Int64 base = origin == SZ_SEEK_SET ? 0 : (origin == SZ_SEEK_CUR ? (Int64)p->pos : (Int64)p->n);
  Int64 nuovo = base + *pos;

  if (nuovo < 0 || nuovo > (Int64)p->n) {
    return SZ_ERROR_READ;
  }
  p->pos = (size_t)nuovo;
  *pos = nuovo;
  return SZ_OK;
}

static int sz_errno(SRes r) {
  return r == SZ_ERROR_MEM ? -ENOMEM : (r == SZ_ERROR_UNSUPPORTED ? -ENOTSUP : -EIO);
}


static SRes sz_apri(const unsigned char *dati, unsigned n, CSzArEx *db, ZsFlusso *fl, CLookToRead2 *look) {
  crc_pronto();
  fl->vt.Read = flusso_leggi;
  fl->vt.Seek = flusso_cerca;
  fl->dati = dati;
  fl->n = n;
  fl->pos = 0;
  {
    Byte *b = look->buf;
    LookToRead2_CreateVTable(look, False);
    look->buf = b;
  }
  if (look->buf == NULL) {
    look->buf = malloc(ZS_LOOK);
    if (look->buf == NULL) {
      return SZ_ERROR_MEM;
    }
  }
  look->bufSize = ZS_LOOK;
  look->realStream = &fl->vt;
  LookToRead2_INIT(look)
  SzArEx_Init(db);
  return SzArEx_Open(db, &look->vt, &zs_mem, &zs_mem);
}

static char *nome_utf16(const CSzArEx *db, UInt32 i, int *cartella) {
  size_t l;
  UInt16 *w;
  char *s, *n;
  size_t k;


  if (db->FileNameOffsets == NULL) {
    char senza[24];
    snprintf(senza, sizeof(senza), "file%u", (unsigned)i + 1);
    *cartella = 0;
    return strdup(senza);
  }
  l = SzArEx_GetFileNameUtf16(db, i, NULL);
  w = malloc((l + 1) * sizeof(UInt16));
  s = malloc(l + 1);
  if (w == NULL || s == NULL) {
    free(w);
    free(s);
    return NULL;
  }
  SzArEx_GetFileNameUtf16(db, i, w);
  for (k = 0; k + 1 < l && w[k] != 0; k++) {
    s[k] = w[k] < 128 ? (char)w[k] : '_';
  }
  s[k] = '\0';
  free(w);
  n = nome_pulito(s, k, cartella);
  free(s);
  return n;
}

static int sz_carica(struct zs_arch *a) {
  UInt32 i;
  SRes r = sz_apri(a->dati, a->n, &a->db, &a->flusso, &a->look);

  if (r != SZ_OK) {
    SzArEx_Free(&a->db, &zs_mem);
    sbaglio("%s: the 7z does not open (%d%s)", a->percorso, (int)r,
            r == SZ_ERROR_UNSUPPORTED ? ": method or encryption not supported" : "");
    return sz_errno(r);
  }
  a->db_ok = 1;
  a->blocco = 0xFFFFFFFFu;
  a->voci = calloc((size_t)a->db.NumFiles + 1, sizeof(struct zs_voce));
  if (a->voci == NULL) {
    return -ENOMEM;
  }
  for (i = 0; i < a->db.NumFiles; i++) {
    struct zs_voce *v = &a->voci[a->nvoci];
    int c = 0;
    v->nome = nome_utf16(&a->db, i, &c);
    if (v->nome == NULL) {
      return -ENOMEM;
    }
    v->cartella = c || SzArEx_IsDir(&a->db, i);
    v->dim = SzArEx_GetFileSize(&a->db, i);
    v->indice = i;
    a->nvoci++;
  }
  return nomi_doppi(a);
}

static int sz_leggi(struct zs_arch *a, const struct zs_voce *v, char **dati, unsigned *dim) {
  size_t off = 0, quanti = 0;
  UInt32 fo = a->db.FileToFolder[v->indice];
  char *out;
  SRes r;

  if (v->dim > ZIPSD_VOCE_MASSIMO) {
    sbaglio("%s: '%s' is too big (%llu bytes)", a->percorso, v->nome, v->dim);
    return -EFBIG;
  }
  if (fo != (UInt32)-1 && SzAr_GetFolderUnpackSize(&a->db.db, fo) > ZIPSD_VOCE_MASSIMO) {
    sbaglio("%s: the solid block of '%s' is bigger than %u bytes", a->percorso, v->nome, ZIPSD_VOCE_MASSIMO);
    return -EFBIG;
  }
  r = SzArEx_Extract(&a->db, &a->look.vt, v->indice, &a->blocco, &a->blocco_dati, &a->blocco_dim, &off, &quanti, &zs_mem,
                     &zs_mem);
  if (r != SZ_OK) {
    free(a->blocco_dati);
    a->blocco_dati = NULL;
    a->blocco_dim = 0;
    a->blocco = 0xFFFFFFFFu;
    sbaglio("%s: '%s' does not unpack (%d%s)", a->percorso, v->nome, (int)r,
            r == SZ_ERROR_UNSUPPORTED ? ": method or encryption not supported" : (r == SZ_ERROR_CRC ? ": CRC" : ""));
    return sz_errno(r);
  }
  out = malloc(quanti + 1);
  if (out == NULL) {
    return -ENOMEM;
  }
  if (quanti > 0) {
    memcpy(out, a->blocco_dati + off, quanti);
  }
  out[quanti] = '\0';
  *dati = out;
  *dim = (unsigned)quanti;
  return 0;
}



static int analizza(struct zs_arch *a) {
  static const unsigned char firma7z[6] = {'7', 'z', 0xBC, 0xAF, 0x27, 0x1C};

  if (a->n >= 32 && memcmp(a->dati, firma7z, 6) == 0) {
    a->tipo = ZS_7Z;
    return sz_carica(a);
  }
  a->tipo = ZS_ZIP;
  return zip_carica(a);
}


static struct zs_arch *archivio(const char *cont, int *r) {
  unsigned long long firma = 0;
  int cartella = 0, i, scelto = -1;
  struct zs_arch *a;
  char *dati = NULL;
  unsigned n = 0;

  if (bmc_zipsd_firma(cont, &firma, &cartella) != 0 || cartella) {
    *r = -ENOENT;
    return NULL;
  }
  for (i = 0; i < ZS_TENUTI; i++) {
    if (tenuti[i].usato && strcasecmp(tenuti[i].percorso, cont) == 0) {
      if (tenuti[i].firma == firma) {
        tenuti[i].orologio = ++zs_orologio;
        return &tenuti[i];
      }
      libera_arch(&tenuti[i]);
      scelto = i;
    }
  }
  if (scelto < 0) {
    for (i = 0; i < ZS_TENUTI; i++) {
      if (!tenuti[i].usato) {
        scelto = i;
        break;
      }
    }
  }
  if (scelto < 0) {
    scelto = 0;
    for (i = 1; i < ZS_TENUTI; i++) {
      if (tenuti[i].orologio < tenuti[scelto].orologio) {
        scelto = i;
      }
    }
    libera_arch(&tenuti[scelto]);
  }
  a = &tenuti[scelto];
  *r = bmc_zipsd_carica(cont, &dati, &n, &firma);
  if (*r < 0) {
    sbaglio("%s: it does not load (%d)", cont, *r);
    return NULL;
  }
  memset(a, 0, sizeof(*a));
  snprintf(a->percorso, sizeof(a->percorso), "%s", cont);
  a->dati = (unsigned char *)dati;
  a->n = n;
  a->firma = firma;
  a->usato = 1;
  a->orologio = ++zs_orologio;
  *r = analizza(a);
  if (*r < 0) {
    libera_arch(a);
    return NULL;
  }
  printf("[ZIPSD] %s: %s, %u bytes, %d entries\n", cont, a->tipo == ZS_7Z ? "7z" : "zip", a->n, a->nvoci);
  return a;
}


static int trova(const struct zs_arch *a, const char *dentro) {
  size_t l = strlen(dentro);
  int i, implicita = 0;

  while (l > 0 && dentro[l - 1] == '/') {
    l--;
  }
  for (i = 0; i < a->nvoci; i++) {
    const char *n = a->voci[i].nome;
    if (strncasecmp(n, dentro, l) == 0 && n[l] == '\0') {
      return i;
    }
    if (!implicita && strncasecmp(n, dentro, l) == 0 && n[l] == '/') {
      implicita = 1;
    }
  }
  return implicita ? -2 : -1;
}



unsigned zipsd_misura_contenitore(const char *p) {
  char cont[ZS_PERCORSO];
  const char *dentro;
  int i;

  if (dividi(p, cont, sizeof(cont), &dentro) == 0) {
    return 0;
  }
  for (i = 0; i < ZS_TENUTI; i++) {
    if (tenuti[i].usato && strcasecmp(tenuti[i].percorso, cont) == 0) {
      return tenuti[i].n;
    }
  }
  return 0;
}

int zipsd_stat(const char *p, unsigned long long *dim, int *cartella) {
  char cont[ZS_PERCORSO];
  const char *dentro;
  struct zs_arch *a;
  int r, k;

  if (dividi(p, cont, sizeof(cont), &dentro) == 0) {
    return -ENOENT;
  }
  a = archivio(cont, &r);
  if (a == NULL) {
    return r;
  }
  if (*dentro == '\0') {
    *dim = 0;
    *cartella = 1;
    return 0;
  }
  k = trova(a, dentro);
  if (k == -1) {
    return -ENOENT;
  }
  *cartella = k == -2 || a->voci[k].cartella;
  *dim = k >= 0 && !a->voci[k].cartella ? a->voci[k].dim : 0;
  return 0;
}



int zipsd_data(const char *p, unsigned *fat, long long *utc) {
  char cont[ZS_PERCORSO];
  const char *dentro;
  struct zs_arch *a;
  int r, k;

  *fat = 0;
  *utc = 0;
  if (dividi(p, cont, sizeof(cont), &dentro) == 0 || *dentro == '\0') {
    return -ENOENT;
  }
  a = archivio(cont, &r);
  if (a == NULL || (k = trova(a, dentro)) < 0) {
    return -ENOENT;
  }
  if (a->db_ok) {
    const UInt32 i = a->voci[k].indice;

    if (SzBitWithVals_Check(&a->db.MTime, i)) {
      const unsigned long long t = (unsigned long long)a->db.MTime.Vals[i].High << 32 | a->db.MTime.Vals[i].Low;
      *utc = (long long)(t / 10000000ull) - 11644473600ll;
    }
  } else {
    *fat = leggi32(a->dati + a->voci[k].cd + 12);
  }
  return 0;
}

static int confronta_nomi(const void *x, const void *y) {
  int r = strcasecmp((const char *)x, (const char *)y);
  return r != 0 ? r : strcmp((const char *)x, (const char *)y);
}

void *zipsd_apri_cartella(const char *p) {
  char cont[ZS_PERCORSO];
  const char *dentro;
  struct zs_arch *a;
  struct zs_cartella *c;
  size_t ld;
  int r, i, j, c_e;

  if (dividi(p, cont, sizeof(cont), &dentro) == 0) {
    return NULL;
  }
  a = archivio(cont, &r);
  if (a == NULL) {
    return NULL;
  }
  ld = strlen(dentro);
  while (ld > 0 && dentro[ld - 1] == '/') {
    ld--;
  }
  c_e = ld == 0;
  c = calloc(1, sizeof(*c));
  if (c == NULL) {
    return NULL;
  }
  c->nomi = malloc(((size_t)a->nvoci + 1) * ZS_NOME);
  c->cart = malloc((size_t)a->nvoci + 1);
  if (c->nomi == NULL || c->cart == NULL) {
    zipsd_chiudi_cartella(c);
    return NULL;
  }
  for (i = 0; i < a->nvoci; i++) {
    const char *n = a->voci[i].nome, *resto;
    size_t lp;
    int cart, gia = 0;
    if (ld > 0) {
      if (strncasecmp(n, dentro, ld) != 0 || (n[ld] != '/' && n[ld] != '\0')) {
        continue;
      }
      if (n[ld] == '\0') {
        c_e = c_e || a->voci[i].cartella;
        continue;
      }
      resto = n + ld + 1;
    } else {
      resto = n;
    }
    c_e = 1;
    for (lp = 0; resto[lp] != '\0' && resto[lp] != '/'; lp++) {
    }
    if (lp == 0 || lp >= ZS_NOME - 12) {
      continue;
    }
    if (resto[0] == '.' || (lp == 8 && strncasecmp(resto, "__MACOSX", 8) == 0)) {
      continue;
    }
    cart = resto[lp] == '/' || a->voci[i].cartella;
    memcpy(c->nomi[c->n], resto, lp);
    c->nomi[c->n][lp] = '\0';
    {
      const unsigned long long dim = cart ? 0 : a->voci[i].dim;
      memcpy(&c->nomi[c->n][ZS_NOME - 1 - sizeof(dim)], &dim, sizeof(dim));
    }
    for (j = 0; j < c->n && !gia; j++) {
      gia = strcasecmp(c->nomi[j], c->nomi[c->n]) == 0;
      if (gia && cart) {
        c->cart[j] = 1;
      }
    }
    if (!gia) {
      c->cart[c->n++] = (unsigned char)cart;
    }
  }
  if (!c_e) {
    zipsd_chiudi_cartella(c);
    return NULL;
  }
  if (c->n > 1) {
    for (i = 0; i < c->n; i++) {
      c->nomi[i][ZS_NOME - 1] = (char)c->cart[i];
    }
    qsort(c->nomi, (size_t)c->n, ZS_NOME, confronta_nomi);
    for (i = 0; i < c->n; i++) {
      c->cart[i] = (unsigned char)c->nomi[i][ZS_NOME - 1];
      c->nomi[i][ZS_NOME - 1] = '\0';
    }
  }
  return c;
}

int zipsd_leggi_cartella(void *cp, char *nome, int max, int *cartella) {
  struct zs_cartella *c = cp;

  if (c == NULL || c->i >= c->n) {
    return 0;
  }
  snprintf(nome, (size_t)max, "%s", c->nomi[c->i]);
  *cartella = c->cart[c->i];
  c->i++;
  return 1;
}


unsigned long long zipsd_misura_voce(void *cp) {
  const struct zs_cartella *c = cp;
  unsigned long long dim = 0;

  if (c != NULL && c->i > 0) {
    memcpy(&dim, &c->nomi[c->i - 1][ZS_NOME - 1 - sizeof(dim)], sizeof(dim));
  }
  return dim;
}

void zipsd_riavvolgi_cartella(void *cp) {
  struct zs_cartella *c = cp;

  if (c != NULL) {
    c->i = 0;
  }
}

void zipsd_chiudi_cartella(void *cp) {
  struct zs_cartella *c = cp;

  if (c != NULL) {
    free(c->nomi);
    free(c->cart);
    free(c);
  }
}

int zipsd_leggi_tutto(const char *p, char **dati, unsigned *dim) {
  char cont[ZS_PERCORSO];
  const char *dentro;
  struct zs_arch *a;
  int r, k, d;

  *dati = NULL;
  *dim = 0;
  d = dividi(p, cont, sizeof(cont), &dentro);
  if (d != 1) {
    return d == 2 ? -EISDIR : -ENOENT;
  }
  a = archivio(cont, &r);
  if (a == NULL) {
    return r;
  }
  k = trova(a, dentro);
  if (k == -1) {
    return -ENOENT;
  }
  if (k == -2 || a->voci[k].cartella) {
    return -EISDIR;
  }
  r = a->tipo == ZS_7Z ? sz_leggi(a, &a->voci[k], dati, dim) : zip_leggi(a, &a->voci[k], dati, dim);
  if (r == 0) {
    printf("[ZIPSD] '%s' unpacked from %s: %u bytes\n", a->voci[k].nome, cont, *dim);
  }
  return r;
}



struct zs_buf {
  unsigned char *d;
  size_t n, cap;
  int guasto;
};

static void b_metti(struct zs_buf *b, const void *p, size_t n) {
  if (b->guasto) {
    return;
  }
  if (b->n + n > b->cap) {
    size_t c = b->cap ? b->cap : 4096;
    unsigned char *d;
    while (c < b->n + n) {
      c *= 2;
    }
    d = realloc(b->d, c);
    if (d == NULL) {
      b->guasto = 1;
      return;
    }
    b->d = d;
    b->cap = c;
  }
  if (n > 0) {
    memcpy(b->d + b->n, p, n);
  }
  b->n += n;
}

static void b_byte(struct zs_buf *b, unsigned v) {
  unsigned char c = (unsigned char)v;
  b_metti(b, &c, 1);
}

static void b_16(struct zs_buf *b, unsigned v) {
  unsigned char c[2];
  c[0] = (unsigned char)v;
  c[1] = (unsigned char)(v >> 8);
  b_metti(b, c, 2);
}

static void b_32(struct zs_buf *b, uint32_t v) {
  unsigned char c[4];
  c[0] = (unsigned char)v;
  c[1] = (unsigned char)(v >> 8);
  c[2] = (unsigned char)(v >> 16);
  c[3] = (unsigned char)(v >> 24);
  b_metti(b, c, 4);
}

static void b_64(struct zs_buf *b, uint64_t v) {
  b_32(b, (uint32_t)v);
  b_32(b, (uint32_t)(v >> 32));
}


static void b_num(struct zs_buf *b, uint64_t v) {
  unsigned char primo = 0, maschera = 0x80;
  int i;

  for (i = 0; i < 8; i++) {
    if (v < ((uint64_t)1 << (7 * (i + 1)))) {
      primo |= (unsigned char)(v >> (8 * i));
      break;
    }
    primo |= maschera;
    maschera >>= 1;
  }
  b_byte(b, primo);
  for (; i > 0; i--) {
    b_byte(b, (unsigned)(v & 0xFF));
    v >>= 8;
  }
}


static void b_bit(struct zs_buf *b, const unsigned char *v, unsigned n) {
  unsigned char cur = 0, maschera = 0x80;
  unsigned i;

  for (i = 0; i < n; i++) {
    if (v[i]) {
      cur |= maschera;
    }
    maschera >>= 1;
    if (maschera == 0) {
      b_byte(b, cur);
      cur = 0;
      maschera = 0x80;
    }
  }
  if (maschera != 0x80) {
    b_byte(b, cur);
  }
}



static void ora_dos(unsigned *tempo, unsigned *data) {
  time_t t = time(NULL);
  struct tm *tm = localtime(&t);

  if (tm == NULL || tm->tm_year < 80 || tm->tm_year > 207) {
    return;
  }
  *tempo = ((unsigned)tm->tm_hour << 11) | ((unsigned)tm->tm_min << 5) | ((unsigned)tm->tm_sec / 2);
  *data = ((unsigned)(tm->tm_year - 80) << 9) | ((unsigned)(tm->tm_mon + 1) << 5) | (unsigned)tm->tm_mday;
}


static unsigned char *deflate_di(const char *dati, unsigned dim, uint32_t *csize) {
  size_t in_n = dim, out_n = (size_t)dim + dim / 8 + 1024;
  unsigned char *out;
  tdefl_status st;

  if (dim == 0) {
    return NULL;
  }
  if (zs_defl == NULL) {
    zs_defl = malloc(sizeof(tdefl_compressor));
    if (zs_defl == NULL) {
      return NULL;
    }
  }
  out = malloc(out_n);
  if (out == NULL) {
    return NULL;
  }

  if (tdefl_init(zs_defl, NULL, NULL, 32 | TDEFL_GREEDY_PARSING_FLAG) != TDEFL_STATUS_OKAY) {
    free(out);
    return NULL;
  }
  st = tdefl_compress(zs_defl, dati, &in_n, out, &out_n, TDEFL_FINISH);
  if (st != TDEFL_STATUS_DONE || in_n != dim || out_n >= dim) {
    free(out);
    return NULL;
  }
  *csize = (uint32_t)out_n;
  return out;
}




static unsigned extra_di(struct zs_buf *b, const unsigned char *p, unsigned n) {
  unsigned fatti = 0;

  while (n >= 4) {
    unsigned lungo = 4 + leggi16(p + 2);
    if (lungo > n) {
      break;
    }
    if (leggi16(p) != 0x0001) {
      if (b != NULL) {
        b_metti(b, p, lungo);
      }
      fatti += lungo;
    }
    p += lungo;
    n -= lungo;
  }
  return fatti;
}

static int zip_rifai(struct zs_arch *a, int k, const char *dati, unsigned dim, struct zs_buf *b) {
  uint32_t *nuovo_loff;
  unsigned char *compresso;
  uint32_t csize = dim, crc = crc32_di(dati, dim), metodo = 0;
  unsigned i, cd, lcom;
  const unsigned char *z = a->dati;

  compresso = deflate_di(dati, dim, &csize);
  if (compresso != NULL) {
    metodo = 8;
  } else {
    csize = dim;
  }
  nuovo_loff = malloc(((size_t)a->nvoci + 1) * sizeof(uint32_t));
  if (nuovo_loff == NULL) {
    free(compresso);
    return -ENOMEM;
  }
  for (i = 0; i < (unsigned)a->nvoci; i++) {
    const struct zs_voce *v = &a->voci[i];
    const unsigned char *c = z + v->cd;
    unsigned nl = leggi16(c + 28), inizio = 0;
    unsigned tempo = leggi16(c + 12), data = leggi16(c + 14);
    unsigned bandiere = v->bandiere & ~0x0008u;
    unsigned serve = leggi16(c + 6);
    if (zip_dati_da(a, v, &inizio) < 0) {
      free(nuovo_loff);
      free(compresso);
      sbaglio("%s: '%s': broken local header, not rewritten", a->percorso, v->nome);
      return -EIO;
    }
    nuovo_loff[i] = (uint32_t)b->n;
    if ((int)i == k) {
      ora_dos(&tempo, &data);
      bandiere &= ~0x0006u;
      if (serve < 20) {
        serve = 20;
      }
    }


    const unsigned char *lx = z + v->loff + 30 + leggi16(z + v->loff + 26);
    unsigned lxn = (int)i == k ? 0 : leggi16(z + v->loff + 28);
    const int descrittore = (int)i != k && (v->bandiere & 0x0009u) == 0x0009u;
    if (descrittore) {
      bandiere |= 0x0008u;
    }
    b_32(b, 0x04034b50u);
    b_16(b, serve);
    b_16(b, bandiere);
    b_16(b, (int)i == k ? metodo : v->metodo);
    b_16(b, tempo);
    b_16(b, data);
    b_32(b, (int)i == k ? crc : v->crc);
    b_32(b, (int)i == k ? csize : v->csize);
    b_32(b, (int)i == k ? dim : v->usize);
    b_16(b, nl);
    b_16(b, extra_di(NULL, lx, lxn));
    b_metti(b, c + 46, nl);
    extra_di(b, lx, lxn);
    if ((int)i == k) {
      b_metti(b, compresso != NULL ? (const void *)compresso : (const void *)dati, csize);
    } else {
      b_metti(b, z + inizio, v->csize);
      if (descrittore) {
        b_32(b, 0x08074b50u);
        b_32(b, v->crc);
        b_32(b, v->csize);
        b_32(b, v->usize);
      }
    }
  }
  free(compresso);
  cd = (unsigned)b->n;
  for (i = 0; i < (unsigned)a->nvoci; i++) {
    const struct zs_voce *v = &a->voci[i];
    const unsigned char *c = z + v->cd;
    unsigned nl = leggi16(c + 28), el = leggi16(c + 30), cl = leggi16(c + 32);
    unsigned tempo = leggi16(c + 12), data = leggi16(c + 14);
    unsigned bandiere = v->bandiere & ~0x0008u;
    unsigned serve = leggi16(c + 6);
    if ((int)i == k) {
      ora_dos(&tempo, &data);
      bandiere &= ~0x0006u;
      if (serve < 20) {
        serve = 20;
      }
    } else if ((v->bandiere & 0x0009u) == 0x0009u) {
      bandiere |= 0x0008u;
    }
    b_32(b, 0x02014b50u);
    b_16(b, leggi16(c + 4));
    b_16(b, serve);
    b_16(b, bandiere);
    b_16(b, (int)i == k ? metodo : v->metodo);
    b_16(b, tempo);
    b_16(b, data);
    b_32(b, (int)i == k ? crc : v->crc);
    b_32(b, (int)i == k ? csize : v->csize);
    b_32(b, (int)i == k ? dim : v->usize);
    b_16(b, nl);
    b_16(b, (int)i == k ? 0 : extra_di(NULL, c + 46 + nl, el));
    b_16(b, cl);
    b_16(b, 0);
    b_16(b, leggi16(c + 36));
    b_32(b, leggi32(c + 38));
    b_32(b, nuovo_loff[i]);
    b_metti(b, c + 46, nl);
    if ((int)i != k) {
      extra_di(b, c + 46 + nl, el);
    }
    b_metti(b, c + 46 + nl + el, cl);
  }
  free(nuovo_loff);
  lcom = leggi16(z + a->eocd + 20);
  if (a->eocd + 22 + lcom > a->n) {
    lcom = 0;
  }
  {
    uint32_t cd_dim = (uint32_t)(b->n - cd);
    b_32(b, 0x06054b50u);
    b_16(b, 0);
    b_16(b, 0);
    b_16(b, (unsigned)a->nvoci);
    b_16(b, (unsigned)a->nvoci);
    b_32(b, cd_dim);
    b_32(b, cd);
    b_16(b, lcom);
    b_metti(b, z + a->eocd + 22, lcom);
  }
  return b->guasto ? -ENOMEM : 0;
}



struct sz_piano {
  int vuoto;
  int copia_blocco;
  UInt32 fo;
  unsigned char *pacco;
  size_t pacco_n;
  int lzma;
  Byte props[LZMA_PROPS_SIZE];
  uint64_t dim;
  uint32_t crc;
  int crc_def;
};

static unsigned char *lzma_di(const unsigned char *dati, size_t dim, size_t *out_n, Byte *props) {
  CLzmaEncProps pr;
  SizeT on = dim + dim / 3 + 256, ps = LZMA_PROPS_SIZE;
  unsigned char *out;
  UInt32 dict = 1u << 16;
  SRes r;

  if (dim == 0) {
    return NULL;
  }
  while (dict < dim && dict < (1u << 22)) {
    dict <<= 1;
  }
  out = malloc(on);
  if (out == NULL) {
    return NULL;
  }
  LzmaEncProps_Init(&pr);
  pr.level = 3;
  pr.dictSize = dict;
  pr.numThreads = 1;
  pr.reduceSize = dim;
  r = LzmaEncode(out, &on, dati, dim, &pr, props, &ps, 0, NULL, &zs_mem, &zs_mem);
  if (r != SZ_OK || ps != LZMA_PROPS_SIZE || on >= dim) {
    free(out);
    return NULL;
  }
  *out_n = on;
  return out;
}


static void sz_definiti(struct zs_buf *h, const unsigned char *def, unsigned n, unsigned nd) {
  if (nd == n) {
    b_byte(h, 1);
  } else {
    b_byte(h, 0);
    b_bit(h, def, n);
  }
}

static int sz_rifai(struct zs_arch *a, int k, const char *dati, unsigned dim, struct zs_buf *b) {
  const CSzArEx *db = &a->db;
  const CSzAr *ar = &db->db;
  UInt32 nf = db->NumFiles, i, fo;
  struct sz_piano *pi;
  unsigned *nel_blocco;
  unsigned char *vuoti, *vuoti_file, *def;
  unsigned nvuoti = 0, npacchi = 0, nblocchi = 0, j, nd;
  struct zs_buf h = {0};
  int r = 0, tutti_crc = 1, con_tempo = 0, con_attr = 0;
  uint32_t crc_h, crc_s;
  unsigned char inizio[32];
  const UInt32 indice_k = a->voci[k].indice;
  time_t ora = time(NULL);
  const uint64_t ft_ora = ora > 315532800 ? ((uint64_t)ora + 11644473600ULL) * 10000000ULL : 0;

  pi = calloc((size_t)nf + 1, sizeof(*pi));
  nel_blocco = calloc((size_t)ar->NumFolders + 1, sizeof(unsigned));
  vuoti = calloc((size_t)nf + 1, 1);
  vuoti_file = calloc((size_t)nf + 1, 1);
  def = calloc((size_t)nf + 1, 1);
  if (pi == NULL || nel_blocco == NULL || vuoti == NULL || vuoti_file == NULL || def == NULL) {
    r = -ENOMEM;
    goto fine;
  }
  for (i = 0; i < nf; i++) {
    fo = db->FileToFolder[i];
    if (fo != (UInt32)-1 && fo < ar->NumFolders) {
      nel_blocco[fo]++;
    }
  }

  memset(inizio, 0, sizeof(inizio));
  b_metti(b, inizio, sizeof(inizio));
  for (i = 0; i < nf; i++) {
    struct sz_piano *p = &pi[i];
    const uint64_t d = i == indice_k ? dim : SzArEx_GetFileSize(db, i);
    fo = db->FileToFolder[i];
    p->dim = d;
    if (SzArEx_IsDir(db, i) || d == 0) {
      p->vuoto = 1;
      vuoti[i] = 1;
      vuoti_file[i] = (unsigned char)!SzArEx_IsDir(db, i);
      nvuoti++;
      continue;
    }
    p->crc_def = 1;
    if (i != indice_k && fo != (UInt32)-1 && nel_blocco[fo] == 1 && SzAr_GetFolderUnpackSize(ar, fo) == d) {

      UInt32 ps;
      p->copia_blocco = 1;
      p->fo = fo;
      if (SzBitWithVals_Check(&db->CRCs, i)) {
        p->crc = db->CRCs.Vals[i];
      } else {
        p->crc_def = 0;
        tutti_crc = 0;
      }
      for (ps = ar->FoStartPackStreamIndex[fo]; ps < ar->FoStartPackStreamIndex[fo + 1]; ps++) {
        const uint64_t da = db->dataPos + ar->PackPositions[ps];
        const uint64_t quanto = ar->PackPositions[ps + 1] - ar->PackPositions[ps];
        if (da > a->n || quanto > a->n - da) {
          r = -EIO;
          goto fine;
        }
        b_metti(b, a->dati + da, (size_t)quanto);
        npacchi++;
      }
    } else {
      const unsigned char *src;
      char *estratto = NULL;
      unsigned en = 0;
      if (i == indice_k) {
        src = (const unsigned char *)dati;
      } else {

        r = sz_leggi(a, &a->voci[i], &estratto, &en);
        if (r < 0) {
          goto fine;
        }
        if ((uint64_t)en != d) {
          free(estratto);
          r = -EIO;
          goto fine;
        }
        src = (const unsigned char *)estratto;
      }
      p->crc = crc32_di(src, (size_t)d);
      p->pacco = lzma_di(src, (size_t)d, &p->pacco_n, p->props);
      if (p->pacco != NULL) {
        p->lzma = 1;
        b_metti(b, p->pacco, p->pacco_n);
      } else {
        p->pacco_n = (size_t)d;
        b_metti(b, src, (size_t)d);
      }
      free(estratto);
      npacchi++;
    }
    nblocchi++;
  }
  if (b->guasto) {
    r = -ENOMEM;
    goto fine;
  }
  for (i = 0; i < nf; i++) {
    if (SzBitWithVals_Check(&db->MTime, i)) {
      con_tempo = 1;
    }
    if (SzBitWithVals_Check(&db->Attribs, i)) {
      con_attr = 1;
    }
  }

  b_byte(&h, 0x01);
  if (nblocchi > 0) {
    b_byte(&h, 0x04);
    b_byte(&h, 0x06);
    b_num(&h, 0);
    b_num(&h, npacchi);
    b_byte(&h, 0x09);
    for (i = 0; i < nf; i++) {
      if (pi[i].vuoto) {
        continue;
      }
      if (pi[i].copia_blocco) {
        UInt32 ps;
        fo = pi[i].fo;
        for (ps = ar->FoStartPackStreamIndex[fo]; ps < ar->FoStartPackStreamIndex[fo + 1]; ps++) {
          b_num(&h, ar->PackPositions[ps + 1] - ar->PackPositions[ps]);
        }
      } else {
        b_num(&h, pi[i].pacco_n);
      }
    }
    b_byte(&h, 0x00);
    b_byte(&h, 0x07);
    b_byte(&h, 0x0B);
    b_num(&h, nblocchi);
    b_byte(&h, 0x00);
    for (i = 0; i < nf; i++) {
      if (pi[i].vuoto) {
        continue;
      }
      if (pi[i].copia_blocco) {
        fo = pi[i].fo;
        b_metti(&h, ar->CodersData + ar->FoCodersOffsets[fo], ar->FoCodersOffsets[fo + 1] - ar->FoCodersOffsets[fo]);
      } else if (pi[i].lzma) {
        static const unsigned char lz[5] = {0x01, 0x23, 0x03, 0x01, 0x01};
        b_metti(&h, lz, sizeof(lz));
        b_num(&h, LZMA_PROPS_SIZE);
        b_metti(&h, pi[i].props, LZMA_PROPS_SIZE);
      } else {
        static const unsigned char copia[3] = {0x01, 0x01, 0x00};
        b_metti(&h, copia, sizeof(copia));
      }
    }
    b_byte(&h, 0x0C);
    for (i = 0; i < nf; i++) {
      if (pi[i].vuoto) {
        continue;
      }
      if (pi[i].copia_blocco) {
        UInt32 c;
        fo = pi[i].fo;
        for (c = ar->FoToCoderUnpackSizes[fo]; c < ar->FoToCoderUnpackSizes[fo + 1]; c++) {
          b_num(&h, ar->CoderUnpackSizes[c]);
        }
      } else {
        b_num(&h, pi[i].dim);
      }
    }
    b_byte(&h, 0x00);
    b_byte(&h, 0x08);
    b_byte(&h, 0x0A);
    for (i = 0, j = 0, nd = 0; i < nf; i++) {
      if (!pi[i].vuoto) {
        def[j++] = (unsigned char)pi[i].crc_def;
        nd += (unsigned)pi[i].crc_def;
      }
    }
    sz_definiti(&h, def, nblocchi, tutti_crc ? nblocchi : nd);
    for (i = 0; i < nf; i++) {
      if (!pi[i].vuoto && pi[i].crc_def) {
        b_32(&h, pi[i].crc);
      }
    }
    b_byte(&h, 0x00);
    b_byte(&h, 0x00);
  }
  b_byte(&h, 0x05);
  b_num(&h, nf);
  if (nvuoti > 0) {
    unsigned nef = 0;
    b_byte(&h, 0x0E);
    b_num(&h, (nf + 7) / 8);
    b_bit(&h, vuoti, nf);
    for (i = 0, j = 0; i < nf; i++) {
      if (vuoti[i]) {
        def[j++] = vuoti_file[i];
        nef += vuoti_file[i];
      }
    }
    if (nef > 0) {
      b_byte(&h, 0x0F);
      b_num(&h, (nvuoti + 7) / 8);
      b_bit(&h, def, nvuoti);
    }
  }


  if (db->FileNameOffsets != NULL) {

    size_t tot = 1;
    for (i = 0; i < nf; i++) {
      tot += SzArEx_GetFileNameUtf16(db, i, NULL) * 2;
    }
    b_byte(&h, 0x11);
    b_num(&h, tot);
    b_byte(&h, 0);
    for (i = 0; i < nf; i++) {
      size_t l = SzArEx_GetFileNameUtf16(db, i, NULL), q;
      UInt16 *w = malloc((l + 1) * sizeof(UInt16));
      if (w == NULL) {
        r = -ENOMEM;
        goto fine;
      }
      SzArEx_GetFileNameUtf16(db, i, w);
      for (q = 0; q < l; q++) {
        b_16(&h, w[q]);
      }
      free(w);
    }
  }
  if (con_tempo || ft_ora != 0) {

    for (i = 0, nd = 0; i < nf; i++) {
      def[i] = (unsigned char)(SzBitWithVals_Check(&db->MTime, i) || (i == indice_k && ft_ora != 0));
      nd += def[i];
    }
    if (nd > 0) {
      b_byte(&h, 0x14);
      b_num(&h, (uint64_t)(1 + (nd == nf ? 0 : (nf + 7) / 8) + 1 + 8 * nd));
      sz_definiti(&h, def, nf, nd);
      b_byte(&h, 0);
      for (i = 0; i < nf; i++) {
        if (!def[i]) {
          continue;
        }
        if (i == indice_k && ft_ora != 0) {
          b_64(&h, ft_ora);
        } else {
          b_32(&h, db->MTime.Vals[i].Low);
          b_32(&h, db->MTime.Vals[i].High);
        }
      }
    }
  }
  if (con_attr) {
    for (i = 0, nd = 0; i < nf; i++) {
      def[i] = (unsigned char)SzBitWithVals_Check(&db->Attribs, i);
      nd += def[i];
    }
    b_byte(&h, 0x15);
    b_num(&h, (uint64_t)(1 + (nd == nf ? 0 : (nf + 7) / 8) + 1 + 4 * nd));
    sz_definiti(&h, def, nf, nd);
    b_byte(&h, 0);
    for (i = 0; i < nf; i++) {
      if (def[i]) {
        b_32(&h, db->Attribs.Vals[i]);
      }
    }
  }
  b_byte(&h, 0x00);
  b_byte(&h, 0x00);
  if (h.guasto || b->guasto) {
    r = -ENOMEM;
    goto fine;
  }

  {
    const uint64_t dopo = b->n - 32;
    unsigned char sh[20];
    crc_h = crc32_di(h.d, h.n);
    b_metti(b, h.d, h.n);
    if (b->guasto) {
      r = -ENOMEM;
      goto fine;
    }
    for (j = 0; j < 8; j++) {
      sh[j] = (unsigned char)(dopo >> (8 * j));
      sh[8 + j] = (unsigned char)((uint64_t)h.n >> (8 * j));
    }
    for (j = 0; j < 4; j++) {
      sh[16 + j] = (unsigned char)(crc_h >> (8 * j));
    }
    crc_s = crc32_di(sh, sizeof(sh));
    b->d[0] = '7';
    b->d[1] = 'z';
    b->d[2] = 0xBC;
    b->d[3] = 0xAF;
    b->d[4] = 0x27;
    b->d[5] = 0x1C;
    b->d[6] = 0;
    b->d[7] = 4;
    for (j = 0; j < 4; j++) {
      b->d[8 + j] = (unsigned char)(crc_s >> (8 * j));
    }
    memcpy(b->d + 12, sh, sizeof(sh));
  }
fine:
  if (pi != NULL) {
    for (i = 0; i < nf; i++) {
      free(pi[i].pacco);
    }
  }
  free(pi);
  free(nel_blocco);
  free(vuoti);
  free(vuoti_file);
  free(def);
  free(h.d);
  return r;
}



static int prova_nuovo(const struct zs_arch *a, int k, unsigned char *nuovo, unsigned nn, const char *dati, unsigned dim) {
  struct zs_arch t;
  int r, j;
  char *letti = NULL;
  unsigned ln = 0;

  memset(&t, 0, sizeof(t));
  snprintf(t.percorso, sizeof(t.percorso), "%.1000s (new)", a->percorso);
  t.dati = nuovo;
  t.n = nn;
  r = analizza(&t);
  if (r == 0 && t.nvoci != a->nvoci) {
    sbaglio("%s: the new archive has %d entries instead of %d", a->percorso, t.nvoci, a->nvoci);
    r = -EIO;
  }
  if (r == 0) {
    j = trova(&t, a->voci[k].nome);
    if (j < 0) {
      r = -EIO;
    } else {
      r = t.tipo == ZS_7Z ? sz_leggi(&t, &t.voci[j], &letti, &ln) : zip_leggi(&t, &t.voci[j], &letti, &ln);
    }
    if (r == 0 && (ln != dim || (dim > 0 && memcmp(letti, dati, dim) != 0))) {
      sbaglio("%s: the new archive gives back '%s' different", a->percorso, a->voci[k].nome);
      r = -EIO;
    }
  }
  free(letti);
  t.dati = NULL;
  libera_voci(&t);
  if (t.db_ok) {
    SzArEx_Free(&t.db, &zs_mem);
  }
  free(t.look.buf);
  free(t.blocco_dati);
  return r;
}

int zipsd_scrivi(const char *p, const char *dati, unsigned dim) {
  char cont[ZS_PERCORSO];
  char nome_voce[ZS_NOME];
  const char *dentro;
  struct zs_arch *a;
  struct zs_buf b = {0};
  unsigned long long firma = 0;
  int r, k;

  if (dividi(p, cont, sizeof(cont), &dentro) != 1) {
    return -ENOENT;
  }
  a = archivio(cont, &r);
  if (a == NULL) {
    return r;
  }
  k = trova(a, dentro);
  if (k < 0 || a->voci[k].cartella) {
    sbaglio("%s: '%s' is not an entry of the archive (new entries are not added)", cont, dentro);
    return -ENOENT;
  }
  if (dim > ZIPSD_VOCE_MASSIMO) {
    return -EFBIG;
  }
  snprintf(nome_voce, sizeof(nome_voce), "%s", a->voci[k].nome);
  r = a->tipo == ZS_7Z ? sz_rifai(a, k, dati, dim, &b) : zip_rifai(a, k, dati, dim, &b);
  if (r == 0 && (b.guasto || b.n > ZIPSD_MASSIMO)) {
    r = b.guasto ? -ENOMEM : -EFBIG;
  }
  if (r == 0) {
    r = prova_nuovo(a, k, b.d, (unsigned)b.n, dati, dim);
  }
  if (r == 0) {
    r = bmc_zipsd_salva(cont, (const char *)b.d, (unsigned)b.n, &firma);
    if (r < 0) {
      sbaglio("%s: the new archive did not reach the card (%d), the old one is still there", cont, r);
    }
  }
  if (r < 0) {
    free(b.d);
    return r;
  }

  libera_voci(a);
  if (a->db_ok) {
    SzArEx_Free(&a->db, &zs_mem);
    a->db_ok = 0;
  }
  free(a->blocco_dati);
  a->blocco_dati = NULL;
  a->blocco_dim = 0;
  free(a->dati);
  a->dati = b.d;
  a->n = (unsigned)b.n;
  a->firma = firma;
  r = analizza(a);
  if (r < 0) {
    libera_arch(a);
    return r;
  }
  printf("[ZIPSD] %s rewritten with '%s' (%u bytes): %u bytes\n", cont, nome_voce, dim, a->n);
  return 0;
}
