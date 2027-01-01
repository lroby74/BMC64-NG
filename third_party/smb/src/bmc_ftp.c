/*
 * bmc_ftp.c - the FTP server of the card, only while SD Card Sharing is open.
 *
 * The set of commands follows ftpd.cc of the 1541 Ultimate-II+, the FTP
 * daemon for lwIP by Florian Schulze.
 */



#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "ff.h"
#include "bmc_sock.h"
#include "bmc_ftp.h"

extern time_t bmc_smb_monotonic_seconds(void);

#define FTP_CLIENTI 4
#define FTP_RIGA 640
#define FTP_PERCORSO 520
#define FTP_BLOCCO 8192
#define FTP_PASV_PRIMA 50000
#define FTP_PASV_QUANTE 500
#define FTP_BLOCCHI_PER_GIRO 8


#ifndef FTP_ATTESA_DATI
#define FTP_ATTESA_DATI 30
#endif
#ifndef FTP_ATTESA_COMANDO
#define FTP_ATTESA_COMANDO 300
#endif

enum { LAV_NIENTE, LAV_LIST, LAV_NLST, LAV_MLSD, LAV_RETR, LAV_STOR };

struct ftp_cliente {
  int ctl;
  char riga[FTP_RIGA];
  unsigned n_riga;
  int fase;
  int utente_giusto;
  char cwd[FTP_PERCORSO];
  int pasv;
  int dati;
  int attivo;
  unsigned char attivo_ip[4];
  unsigned short attivo_porta;
  int lavoro;
  FIL fil;
  int fil_aperto;
  char *testo;
  size_t testo_n, testo_pos;
  char blocco[FTP_BLOCCO];
  unsigned blocco_n, blocco_pos;
  char rnfr[FTP_PERCORSO];
  FSIZE_t rest;
  unsigned long long contati;
  char nome[FTP_PERCORSO];
  char fat[FTP_PERCORSO + 16];
  int da_tagliare;
  FSIZE_t taglia_a;
  int nato;
  time_t ultimo;
};

static int ascolto = -1;
static int pronti;
static struct ftp_cliente clienti[FTP_CLIENTI];
static unsigned char ip_nostro[4];
static char volume_ftp[16] = "SD:";
static char utente_ftp[32] = "bmc64";
static char parola_ftp[64] = "bmc64";
static bmc_ftp_log_t log_ftp;
static bmc_ftp_in_uso_t in_uso_ftp;
static unsigned prossima_pasv;

static void registra(const char *fmt, ...) {
  char riga[700];
  va_list ap;
  int n;

  if (log_ftp == NULL) {
    return;
  }
  n = snprintf(riga, sizeof(riga), "ftp ");
  va_start(ap, fmt);
  vsnprintf(riga + n, sizeof(riga) - (size_t)n, fmt, ap);
  va_end(ap);
  log_ftp(riga);
}

static void chiudi_presa(int *fd) {
  if (*fd >= 0) {
    bmc_sock_close(*fd);
    *fd = -1;
  }
}

static int manda_tutto(int fd, const char *p, size_t n) {
  while (n > 0) {
    ssize_t k = send(fd, p, n, 0);
    if (k <= 0) {
      return -1;
    }
    p += k;
    n -= (size_t)k;
  }
  return 0;
}




static int taglia(struct ftp_cliente *c) {
  if (!c->da_tagliare) {
    return 0;
  }
  c->da_tagliare = 0;
  return f_lseek(&c->fil, c->taglia_a) == FR_OK && f_truncate(&c->fil) == FR_OK ? 0 : -1;
}

static void fine_lavoro(struct ftp_cliente *c) {
  if (c->fil_aperto) {
    f_close(&c->fil);
    c->fil_aperto = 0;
    if (c->nato && c->contati == 0) {
      f_unlink(c->fat);
    }
  }
  c->nato = c->da_tagliare = 0;
  free(c->testo);
  c->testo = NULL;
  c->testo_n = c->testo_pos = 0;
  c->blocco_n = c->blocco_pos = 0;
  c->lavoro = LAV_NIENTE;
  chiudi_presa(&c->dati);
  chiudi_presa(&c->pasv);
  c->attivo = 0;
}

static void chiudi_cliente(struct ftp_cliente *c) {
  if (c->ctl < 0) {
    return;
  }
  fine_lavoro(c);
  chiudi_presa(&c->ctl);
  registra("cliente chiuso");
}

static void rispondi(struct ftp_cliente *c, const char *fmt, ...) {
  char riga[FTP_RIGA + 64];
  va_list ap;
  int n;

  va_start(ap, fmt);
  n = vsnprintf(riga, sizeof(riga) - 3, fmt, ap);
  va_end(ap);
  if (n < 0) {
    return;
  }
  if ((size_t)n > sizeof(riga) - 3) {
    n = (int)(sizeof(riga) - 3);
  }
  riga[n++] = '\r';
  riga[n++] = '\n';
  if (c->ctl >= 0 && manda_tutto(c->ctl, riga, (size_t)n) != 0) {
    chiudi_cliente(c);
  }
}

static int presa_in_ascolto(unsigned short porta) {
  struct sockaddr_in a;
  int fd = socket(AF_INET, SOCK_STREAM, 0);

  if (fd < 0) {
    return -1;
  }
#ifndef BMC_SOCK_CIRCLE
  {
    int si = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &si, sizeof(si));
  }
#endif
  memset(&a, 0, sizeof(a));
  a.sin_family = AF_INET;
  a.sin_port = htons(porta);
  a.sin_addr.s_addr = htonl(INADDR_ANY);
  if (bind(fd, (struct sockaddr *)&a, sizeof(a)) != 0 || listen(fd, 2) != 0) {
    bmc_sock_close(fd);
    return -1;
  }
  return fd;
}


static int risolvi(const struct ftp_cliente *c, const char *arg, char *out, size_t max) {
  char tmp[FTP_PERCORSO * 2];
  char *pezzo, *resto;
  size_t k = 0;

  if (arg == NULL || arg[0] == '\0') {
    snprintf(tmp, sizeof(tmp), "%s", c->cwd);
  } else if (arg[0] == '/' || arg[0] == '\\') {
    snprintf(tmp, sizeof(tmp), "%s", arg);
  } else if (snprintf(tmp, sizeof(tmp), "%s/%s", c->cwd, arg) >= (int)sizeof(tmp)) {
    return -1;
  }
  for (char *p = tmp; *p != '\0'; p++) {
    if (*p == '\\') {
      *p = '/';
    }
  }
  out[0] = '\0';
  for (pezzo = strtok_r(tmp, "/", &resto); pezzo != NULL; pezzo = strtok_r(NULL, "/", &resto)) {
    size_t l = strlen(pezzo);
    if (strcmp(pezzo, ".") == 0) {
      continue;
    }
    if (strcmp(pezzo, "..") == 0) {
      while (k > 0 && out[k - 1] != '/') {
        k--;
      }
      if (k > 0) {
        k--;
      }
      out[k] = '\0';
      continue;
    }
    if (k + 1 + l + 1 > max) {
      return -1;
    }
    out[k++] = '/';
    memcpy(out + k, pezzo, l);
    k += l;
    out[k] = '\0';
  }
  if (k == 0) {
    snprintf(out, max, "/");
  }
  return 0;
}





static const char *const usb_cartella[3] = {"USB1", "USB2", "USB3"};
static const char *const usb_volume[3] = {"USB:", "USB2:", "USB3:"};


static int usb_montata(int k) {
  DIR d;
  char radice[16];
  snprintf(radice, sizeof(radice), "%s/", usb_volume[k]);
  if (f_opendir(&d, radice) != FR_OK) {
    return 0;
  }
  f_closedir(&d);
  return 1;
}


static int usb_nome(const char *nome) {
  for (int k = 0; k < 3; k++) {
    if (strcasecmp(nome, usb_cartella[k]) == 0) {
      return usb_montata(k) ? k : -1;
    }
  }
  return -1;
}


static int usb_di(const char *ftp) {
  for (int k = 0; k < 3; k++) {
    const size_t n = strlen(usb_cartella[k]);
    if (ftp[0] == '/' && strncasecmp(ftp + 1, usb_cartella[k], n) == 0 && (ftp[n + 1] == '\0' || ftp[n + 1] == '/')) {
      return usb_montata(k) ? k : -1;
    }
  }
  return -1;
}

static void di_fatfs(const char *ftp, char *out, size_t max) {
  const int k = usb_di(ftp);
  if (k >= 0) {
    const char *resto = ftp + 1 + strlen(usb_cartella[k]);
    snprintf(out, max, "%s%s", usb_volume[k], resto[0] != '\0' ? resto : "/");
    return;
  }
  snprintf(out, max, "%s%s", volume_ftp, ftp);
}


static int percorso_di(struct ftp_cliente *c, const char *arg, char *ftp, char *fat) {
  if (risolvi(c, arg, ftp, FTP_PERCORSO) != 0) {
    rispondi(c, "553 Path too long");
    return -1;
  }
  di_fatfs(ftp, fat, FTP_PERCORSO + 16);
  return 0;
}

static int e_cartella(const char *fat, const char *ftp) {
  FILINFO fi;
  if (strcmp(ftp, "/") == 0) {
    return 1;
  }
  const char *dp = strchr(fat, ':');
  if (dp != NULL && dp[1] == '/' && dp[2] == '\0') {
    return 1;
  }
  return f_stat(fat, &fi) == FR_OK && (fi.fattrib & AM_DIR);
}

static int in_uso(const char *fat, int cartella) {
  return in_uso_ftp != NULL && in_uso_ftp(fat, cartella);
}

static void ora_di(const FILINFO *fi, int *a, int *me, int *g, int *o, int *mi, int *s) {
  *a = 1980 + (fi->fdate >> 9);
  *me = (fi->fdate >> 5) & 15;
  *g = fi->fdate & 31;
  *o = fi->ftime >> 11;
  *mi = (fi->ftime >> 5) & 63;
  *s = (fi->ftime & 31) * 2;
  if (*me < 1 || *me > 12) {
    *me = 1;
  }
  if (*g < 1) {
    *g = 1;
  }
}

static int riga_di(const FILINFO *fi, int modo, char *out, size_t max) {
  static const char *const mesi[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
  int a, me, g, o, mi, s, n;
  const int cartella = (fi->fattrib & AM_DIR) != 0;

  ora_di(fi, &a, &me, &g, &o, &mi, &s);
  if (modo == LAV_NLST) {
    n = snprintf(out, max, "%s\r\n", fi->fname);
  } else if (modo == LAV_MLSD) {
    if (cartella) {
      n = snprintf(out, max, "type=dir;modify=%04d%02d%02d%02d%02d%02d; %s\r\n", a, me, g, o, mi, s, fi->fname);
    } else {
      n = snprintf(out, max, "type=file;size=%llu;modify=%04d%02d%02d%02d%02d%02d; %s\r\n", (unsigned long long)fi->fsize, a, me,
                   g, o, mi, s, fi->fname);
    }
  } else {
    time_t adesso = time(NULL);
    struct tm t;
    int quest_anno = 0;
    if (adesso > 1600000000 && gmtime_r(&adesso, &t) != NULL) {
      quest_anno = t.tm_year + 1900 == a;
    }
    if (quest_anno) {
      n = snprintf(out, max, "%s 1 bmc64 bmc64 %12llu %s %2d %02d:%02d %s\r\n", cartella ? "drwxr-xr-x" : "-rw-r--r--",
                   cartella ? 0ULL : (unsigned long long)fi->fsize, mesi[me - 1], g, o, mi, fi->fname);
    } else {
      n = snprintf(out, max, "%s 1 bmc64 bmc64 %12llu %s %2d  %4d %s\r\n", cartella ? "drwxr-xr-x" : "-rw-r--r--",
                   cartella ? 0ULL : (unsigned long long)fi->fsize, mesi[me - 1], g, a, fi->fname);
    }
  }
  return n < 0 ? 0 : (n >= (int)max ? (int)max - 1 : n);
}

static int metti_testo(struct ftp_cliente *c, size_t *max, const char *p, size_t n) {
  if (c->testo_n + n > *max) {
    size_t m = *max * 2 + n;
    char *t = realloc(c->testo, m);
    if (t == NULL) {
      return -1;
    }
    c->testo = t;
    *max = m;
  }
  memcpy(c->testo + c->testo_n, p, n);
  c->testo_n += n;
  return 0;
}


static int fai_elenco(struct ftp_cliente *c, const char *fat, const char *ftp, int modo) {
  DIR d;
  FILINFO fi;
  size_t max = 16384;
  char riga[FF_MAX_LFN * 3 + 160];

  c->testo = malloc(max);
  c->testo_n = c->testo_pos = 0;
  if (c->testo == NULL) {
    return -1;
  }
  if (e_cartella(fat, ftp)) {
    if (f_opendir(&d, fat) != FR_OK) {
      return -1;
    }
    for (;;) {
      if (f_readdir(&d, &fi) != FR_OK || fi.fname[0] == '\0') {
        break;
      }
      if (strcmp(ftp, "/") == 0 && usb_nome(fi.fname) >= 0) {
        continue;
      }
      int n = riga_di(&fi, modo, riga, sizeof(riga));
      if (metti_testo(c, &max, riga, (size_t)n) != 0) {
        f_closedir(&d);
        return -1;
      }
    }
    f_closedir(&d);
    if (strcmp(ftp, "/") == 0) {
      for (int k = 0; k < 3; k++) {
        if (usb_montata(k)) {
          const DWORD t = get_fattime();
          memset(&fi, 0, sizeof(fi));
          snprintf(fi.fname, sizeof(fi.fname), "%s", usb_cartella[k]);
          fi.fattrib = AM_DIR;
          fi.fdate = (WORD)(t >> 16);
          fi.ftime = (WORD)(t & 0xFFFF);
          int n = riga_di(&fi, modo, riga, sizeof(riga));
          if (metti_testo(c, &max, riga, (size_t)n) != 0) {
            return -1;
          }
        }
      }
    }
    return 0;
  }
  if (f_stat(fat, &fi) != FR_OK) {
    return -1;
  }
  {
    int n = riga_di(&fi, modo, riga, sizeof(riga));
    return metti_testo(c, &max, riga, (size_t)n);
  }
}


static int avvia_dati(struct ftp_cliente *c, int lavoro, const char *cosa) {
  if (!c->attivo && c->pasv < 0 && c->dati < 0) {
    rispondi(c, "425 Use PASV or PORT first");
    return -1;
  }
  c->lavoro = lavoro;
  c->contati = 0;
  if (c->attivo && c->dati < 0) {
    struct sockaddr_in a;
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    memset(&a, 0, sizeof(a));
    a.sin_family = AF_INET;
    a.sin_port = htons(c->attivo_porta);
    memcpy(&a.sin_addr.s_addr, c->attivo_ip, 4);
    if (fd < 0 || connect(fd, (struct sockaddr *)&a, sizeof(a)) != 0) {
      if (fd >= 0) {
        bmc_sock_close(fd);
      }
      fine_lavoro(c);
      rispondi(c, "425 Cannot open the data connection");
      return -1;
    }
    c->dati = fd;
    c->ultimo = bmc_smb_monotonic_seconds();
  }
  rispondi(c, "150 Opening BINARY mode data connection for %s", cosa);
  return 0;
}

static void lavoro_finito(struct ftp_cliente *c, int esito) {
  const int stor = c->lavoro == LAV_STOR, retr = c->lavoro == LAV_RETR;
  unsigned long long n = c->contati;
  if (stor && c->fil_aperto && esito == 0 && taglia(c) != 0) {
    esito = 2;
  }
  if ((stor || retr) && c->fil_aperto && !(stor && esito != 0 && c->nato && n == 0)) {
    FRESULT fr = f_close(&c->fil);
    c->fil_aperto = 0;
    if (fr != FR_OK && esito == 0) {
      esito = 2;
    }
  }
  fine_lavoro(c);
  c->ultimo = bmc_smb_monotonic_seconds();
  if (stor || retr) {
    registra("%s %s: %llu byte, esito %d", stor ? "STOR" : "RETR", c->nome, n, esito);
  }
  if (esito == 0) {
    rispondi(c, "226 Transfer complete");
  } else if (esito == 2) {
    rispondi(c, "451 Local error in processing (the card)");
  } else {
    rispondi(c, "426 Connection closed; transfer aborted");
  }
}

static void comando(struct ftp_cliente *c, char *riga) {
  char ftp[FTP_PERCORSO], fat[FTP_PERCORSO + 16];
  char *arg = strchr(riga, ' ');
  FILINFO fi;
  FRESULT fr;

  if (arg != NULL) {
    *arg++ = '\0';
    while (*arg == ' ') {
      arg++;
    }
  } else {
    arg = riga + strlen(riga);
  }
  for (char *p = riga; *p != '\0'; p++) {
    if (*p >= 'a' && *p <= 'z') {
      *p = (char)(*p - 32);
    }
  }
  if (strcmp(riga, "USER") == 0) {
    c->fase = 1;
    c->utente_giusto = strcmp(arg, utente_ftp) == 0;
    rispondi(c, "331 Password required for %s", arg);
    return;
  }
  if (strcmp(riga, "PASS") == 0) {
    if (c->fase == 1 && c->utente_giusto && strcmp(arg, parola_ftp) == 0) {
      c->fase = 2;
      registra("dentro");
      rispondi(c, "230 Logged in, the card of BMC64-NG");
    } else {
      c->fase = 0;
      registra("parola sbagliata");
      rispondi(c, "530 Login incorrect");
    }
    return;
  }
  if (strcmp(riga, "QUIT") == 0) {
    rispondi(c, "221 Goodbye");
    chiudi_cliente(c);
    return;
  }
  if (strcmp(riga, "SYST") == 0) {
    rispondi(c, "215 UNIX Type: L8");
    return;
  }
  if (strcmp(riga, "FEAT") == 0) {
    rispondi(c, "211-Features:\r\n MDTM\r\n MLST type*;size*;modify*;\r\n PASV\r\n EPSV\r\n REST STREAM\r\n SIZE\r\n UTF8\r\n211 End");
    return;
  }
  if (strcmp(riga, "OPTS") == 0) {
    if (strncasecmp(arg, "UTF8", 4) == 0) {
      rispondi(c, "200 UTF8 set to on");
    } else {
      rispondi(c, "501 Option not understood");
    }
    return;
  }
  if (strcmp(riga, "AUTH") == 0 || strcmp(riga, "PBSZ") == 0 || strcmp(riga, "PROT") == 0) {
    rispondi(c, "502 TLS is not supported");
    return;
  }
  if (strcmp(riga, "NOOP") == 0) {
    rispondi(c, "200 OK");
    return;
  }
  if (c->fase != 2) {
    rispondi(c, "530 Please login with USER and PASS");
    return;
  }


  const FSIZE_t da_rest = c->rest;
  if (strcmp(riga, "RETR") == 0 || strcmp(riga, "STOR") == 0 || strcmp(riga, "APPE") == 0 || strcmp(riga, "LIST") == 0 || strcmp(riga, "NLST") == 0 ||
      strcmp(riga, "MLSD") == 0) {
    c->rest = 0;
  }
  if (strcmp(riga, "PWD") == 0 || strcmp(riga, "XPWD") == 0) {
    rispondi(c, "257 \"%s\" is the current directory", c->cwd);
  } else if (strcmp(riga, "CWD") == 0 || strcmp(riga, "XCWD") == 0 || strcmp(riga, "CDUP") == 0 || strcmp(riga, "XCUP") == 0) {
    if (percorso_di(c, riga[1] == 'D' || riga[2] == 'U' ? ".." : arg, ftp, fat) != 0) {
      return;
    }
    if (!e_cartella(fat, ftp)) {
      rispondi(c, "550 No such directory");
      return;
    }
    snprintf(c->cwd, sizeof(c->cwd), "%s", ftp);
    rispondi(c, "250 Directory changed to %s", c->cwd);
  } else if (strcmp(riga, "TYPE") == 0) {
    rispondi(c, "200 Type set to %c", arg[0] != '\0' ? arg[0] : 'I');
  } else if (strcmp(riga, "MODE") == 0) {
    rispondi(c, (arg[0] == 'S' || arg[0] == 's') ? "200 Mode set to S" : "504 Only stream mode");
  } else if (strcmp(riga, "STRU") == 0) {
    rispondi(c, (arg[0] == 'F' || arg[0] == 'f') ? "200 Structure set to F" : "504 Only file structure");
  } else if (strcmp(riga, "PASV") == 0 || strcmp(riga, "EPSV") == 0) {
    int fd = -1;
    unsigned porta = 0;
    fine_lavoro(c);
    for (unsigned i = 0; i < 20 && fd < 0; i++) {
      porta = FTP_PASV_PRIMA + (prossima_pasv++ % FTP_PASV_QUANTE);
      fd = presa_in_ascolto((unsigned short)porta);
    }
    if (fd < 0) {
      rispondi(c, "425 Cannot open a passive port");
      return;
    }
    c->pasv = fd;
    if (riga[0] == 'E') {
      rispondi(c, "229 Entering Extended Passive Mode (|||%u|)", porta);
    } else {
      rispondi(c, "227 Entering Passive Mode (%u,%u,%u,%u,%u,%u)", ip_nostro[0], ip_nostro[1], ip_nostro[2], ip_nostro[3],
               porta >> 8, porta & 255);
    }
  } else if (strcmp(riga, "PORT") == 0) {
    unsigned h[6];
    fine_lavoro(c);
    if (sscanf(arg, "%u,%u,%u,%u,%u,%u", &h[0], &h[1], &h[2], &h[3], &h[4], &h[5]) != 6 || h[0] > 255 || h[1] > 255 ||
        h[2] > 255 || h[3] > 255 || h[4] > 255 || h[5] > 255) {
      rispondi(c, "501 Bad PORT");
      return;
    }
    for (int i = 0; i < 4; i++) {
      c->attivo_ip[i] = (unsigned char)h[i];
    }
    c->attivo_porta = (unsigned short)(h[4] * 256 + h[5]);
    c->attivo = 1;
    rispondi(c, "200 PORT command successful");
  } else if (c->lavoro != LAV_NIENTE &&
             (strcmp(riga, "LIST") == 0 || strcmp(riga, "NLST") == 0 || strcmp(riga, "MLSD") == 0 || strcmp(riga, "RETR") == 0 ||
              strcmp(riga, "STOR") == 0 || strcmp(riga, "APPE") == 0)) {

    rispondi(c, "450 Another transfer is in progress");
  } else if (strcmp(riga, "LIST") == 0 || strcmp(riga, "NLST") == 0 || strcmp(riga, "MLSD") == 0) {
    const int modo = riga[0] == 'N' ? LAV_NLST : (riga[0] == 'M' ? LAV_MLSD : LAV_LIST);
    while (arg[0] == '-') {
      while (*arg != '\0' && *arg != ' ') {
        arg++;
      }
      while (*arg == ' ') {
        arg++;
      }
    }
    if (percorso_di(c, arg, ftp, fat) != 0) {
      return;
    }
    if (fai_elenco(c, fat, ftp, modo) != 0) {
      free(c->testo);
      c->testo = NULL;
      rispondi(c, "550 No such file or directory");
      return;
    }
    snprintf(c->nome, sizeof(c->nome), "%s", ftp);
    if (avvia_dati(c, modo, "the list") != 0) {
      free(c->testo);
      c->testo = NULL;
    }
  } else if (strcmp(riga, "MLST") == 0) {
    if (percorso_di(c, arg, ftp, fat) != 0) {
      return;
    }
    if (strcmp(ftp, "/") == 0) {
      rispondi(c, "250-Listing /\r\n type=dir; /\r\n250 End");
    } else if (usb_di(ftp) >= 0 && strchr(ftp + 1, '/') == NULL) {
      rispondi(c, "250-Listing %s\r\n type=dir; %s\r\n250 End", ftp, ftp);
    } else if (f_stat(fat, &fi) == FR_OK) {
      char r[FF_MAX_LFN * 3 + 160];
      riga_di(&fi, LAV_MLSD, r, sizeof(r));
      rispondi(c, "250-Listing %s\r\n %.*s%s\r\n250 End", ftp, (int)(strchr(r, ' ') - r + 1), r, ftp);
    } else {
      rispondi(c, "550 No such file or directory");
    }
  } else if (strcmp(riga, "RETR") == 0) {
    if (percorso_di(c, arg, ftp, fat) != 0) {
      return;
    }
    fr = f_open(&c->fil, fat, FA_READ | FA_OPEN_EXISTING);
    if (fr != FR_OK) {
      rispondi(c, "550 No such file (%d)", (int)fr);
      return;
    }
    c->fil_aperto = 1;
    snprintf(c->fat, sizeof(c->fat), "%s", fat);
    if (da_rest > 0 && f_lseek(&c->fil, da_rest) != FR_OK) {
      fine_lavoro(c);
      rispondi(c, "554 Bad restart point");
      return;
    }
    snprintf(c->nome, sizeof(c->nome), "%s", ftp);
    if (avvia_dati(c, LAV_RETR, ftp) != 0 && c->fil_aperto) {
      f_close(&c->fil);
      c->fil_aperto = 0;
    }
  } else if (strcmp(riga, "STOR") == 0 || strcmp(riga, "APPE") == 0) {
    if (percorso_di(c, arg, ftp, fat) != 0) {
      return;
    }
    if (in_uso(fat, 0)) {
      rispondi(c, "550 In use: %s", ftp);
      return;
    }


    const FSIZE_t da = riga[0] == 'S' ? da_rest : 0;
    const int c_era = f_stat(fat, &fi) == FR_OK;
    fr = f_open(&c->fil, fat, FA_WRITE | (riga[0] == 'A' ? FA_OPEN_APPEND : da > 0 ? FA_OPEN_EXISTING : FA_OPEN_ALWAYS));
    if (fr != FR_OK) {
      rispondi(c, "553 Cannot create the file (%d)", (int)fr);
      return;
    }
    c->fil_aperto = 1;
    c->nato = !c_era;
    c->contati = 0;
    c->da_tagliare = riga[0] == 'S';
    c->taglia_a = da;
    snprintf(c->fat, sizeof(c->fat), "%s", fat);
    if (da > f_size(&c->fil)) {
      c->da_tagliare = 0;
      fine_lavoro(c);
      rispondi(c, "554 Bad restart point");
      return;
    }
    snprintf(c->nome, sizeof(c->nome), "%s", ftp);
    if (avvia_dati(c, LAV_STOR, ftp) != 0 && c->fil_aperto) {
      f_close(&c->fil);
      c->fil_aperto = 0;
    }
  } else if (strcmp(riga, "SIZE") == 0 || strcmp(riga, "MDTM") == 0) {
    if (percorso_di(c, arg, ftp, fat) != 0) {
      return;
    }
    if (strcmp(ftp, "/") == 0 || f_stat(fat, &fi) != FR_OK || (riga[0] == 'S' && (fi.fattrib & AM_DIR))) {
      rispondi(c, "550 No such file");
    } else if (riga[0] == 'S') {
      rispondi(c, "213 %llu", (unsigned long long)fi.fsize);
    } else {
      int a, me, g, o, mi, s;
      ora_di(&fi, &a, &me, &g, &o, &mi, &s);
      rispondi(c, "213 %04d%02d%02d%02d%02d%02d", a, me, g, o, mi, s);
    }
  } else if (strcmp(riga, "DELE") == 0 || strcmp(riga, "RMD") == 0 || strcmp(riga, "XRMD") == 0) {
    const int cartella = riga[0] != 'D';
    if (percorso_di(c, arg, ftp, fat) != 0) {
      return;
    }
    if (strcmp(ftp, "/") == 0 || f_stat(fat, &fi) != FR_OK || ((fi.fattrib & AM_DIR) != 0) != cartella) {
      rispondi(c, "550 No such %s", cartella ? "directory" : "file");
      return;
    }
    if (in_uso(fat, cartella)) {
      rispondi(c, "550 In use: %s", ftp);
      return;
    }
    fr = f_unlink(fat);
    registra("%s %s: %d", riga, ftp, (int)fr);
    if (fr == FR_OK) {
      rispondi(c, "250 %s deleted", cartella ? "Directory" : "File");
    } else {
      rispondi(c, "550 Cannot delete (%s)", fr == FR_DENIED ? "not empty or read only" : "card error");
    }
  } else if (strcmp(riga, "MKD") == 0 || strcmp(riga, "XMKD") == 0) {
    if (percorso_di(c, arg, ftp, fat) != 0) {
      return;
    }
    fr = f_mkdir(fat);
    registra("MKD %s: %d", ftp, (int)fr);
    if (fr == FR_OK) {
      rispondi(c, "257 \"%s\" created", ftp);
    } else {
      rispondi(c, "550 Cannot create the directory (%d)", (int)fr);
    }
  } else if (strcmp(riga, "RNFR") == 0) {
    if (percorso_di(c, arg, ftp, fat) != 0) {
      return;
    }
    if (strcmp(ftp, "/") == 0 || f_stat(fat, &fi) != FR_OK) {
      rispondi(c, "550 No such file or directory");
      return;
    }
    snprintf(c->rnfr, sizeof(c->rnfr), "%s", ftp);
    rispondi(c, "350 Ready for RNTO");
  } else if (strcmp(riga, "RNTO") == 0) {
    char da[FTP_PERCORSO + 16];
    if (c->rnfr[0] == '\0') {
      rispondi(c, "503 RNFR first");
      return;
    }
    if (percorso_di(c, arg, ftp, fat) != 0) {
      return;
    }
    di_fatfs(c->rnfr, da, sizeof(da));

    if (usb_di(c->rnfr) != usb_di(ftp)) {
      rispondi(c, "553 The SD card and a USB stick are two volumes: copy it instead");
      c->rnfr[0] = '\0';
      return;
    }

    if (strncasecmp(ftp, c->rnfr, strlen(c->rnfr)) == 0 && ftp[strlen(c->rnfr)] == '/') {
      rispondi(c, "553 A folder cannot go inside itself");
      c->rnfr[0] = '\0';
      return;
    }
    if (in_uso(da, e_cartella(da, c->rnfr))) {
      rispondi(c, "550 In use: %s", c->rnfr);
      c->rnfr[0] = '\0';
      return;
    }
    fr = f_rename(da, fat);
    registra("RNTO %s -> %s: %d", c->rnfr, ftp, (int)fr);
    c->rnfr[0] = '\0';
    if (fr == FR_OK) {
      rispondi(c, "250 Renamed");
    } else {
      rispondi(c, "550 Cannot rename (%d)", (int)fr);
    }
  } else if (strcmp(riga, "REST") == 0) {
    c->rest = (FSIZE_t)strtoull(arg, NULL, 10);
    rispondi(c, "350 Restarting at %llu", (unsigned long long)c->rest);
  } else if (strcmp(riga, "ABOR") == 0) {
    if (c->lavoro != LAV_NIENTE) {
      fine_lavoro(c);
      rispondi(c, "426 Transfer aborted");
    }
    rispondi(c, "226 ABOR command successful");
  } else {
    rispondi(c, "502 Command not implemented: %s", riga);
  }
}


int bmc_ftp_tiene(const char *fat, int cartella) {
  const size_t n = strlen(fat);
  int i;
  for (i = 0; i < FTP_CLIENTI && pronti; i++) {
    const struct ftp_cliente *c = &clienti[i];
    if (c->ctl >= 0 && c->fil_aperto && strncasecmp(c->fat, fat, n) == 0 && (c->fat[n] == '\0' || (cartella && c->fat[n] == '/'))) {
      return 1;
    }
  }
  return 0;
}

int bmc_ftp_apri(const unsigned char ip[4], unsigned short porta, const char *volume, const char *utente, const char *parola,
                 bmc_ftp_log_t log, bmc_ftp_in_uso_t in_uso_cb) {
  bmc_ftp_chiudi();
  pronti = 1;
  memcpy(ip_nostro, ip, 4);
  snprintf(volume_ftp, sizeof(volume_ftp), "%s", volume != NULL ? volume : "SD:");
  snprintf(utente_ftp, sizeof(utente_ftp), "%s", utente != NULL ? utente : "bmc64");
  snprintf(parola_ftp, sizeof(parola_ftp), "%s", parola != NULL ? parola : "bmc64");
  log_ftp = log;
  in_uso_ftp = in_uso_cb;
  for (int i = 0; i < FTP_CLIENTI; i++) {
    memset(&clienti[i], 0, sizeof(clienti[i]));
    clienti[i].ctl = clienti[i].pasv = clienti[i].dati = -1;
  }
  ascolto = presa_in_ascolto(porta);
  if (ascolto < 0) {
    registra("la porta %u non si apre (%d)", porta, errno);
    return -1;
  }
  registra("in ascolto sulla porta %u, utente %s", porta, utente_ftp);
  return 0;
}

int bmc_ftp_in_ascolto(void) {
  return ascolto >= 0;
}

static void metti(int fd, fd_set *s, int *maxfd) {
  if (fd >= 0) {
    FD_SET(fd, s);
    if (fd > *maxfd) {
      *maxfd = fd;
    }
  }
}

void bmc_ftp_fdset(fd_set *rfds, fd_set *wfds, int *maxfd) {
  if (ascolto < 0) {
    return;
  }
  metti(ascolto, rfds, maxfd);
  for (int i = 0; i < FTP_CLIENTI; i++) {
    struct ftp_cliente *c = &clienti[i];
    if (c->ctl < 0) {
      continue;
    }
    metti(c->ctl, rfds, maxfd);
    if (c->dati < 0) {
      metti(c->pasv, rfds, maxfd);
    } else if (c->lavoro == LAV_STOR) {
      metti(c->dati, rfds, maxfd);
    } else if (c->lavoro != LAV_NIENTE) {
      metti(c->dati, wfds, maxfd);
    }
  }
}




static int manda_un_po(struct ftp_cliente *c) {
  for (int b = 0; b < FTP_BLOCCHI_PER_GIRO; b++) {
    const char *p;
    size_t n;
    ssize_t k;
    if (c->lavoro != LAV_RETR) {
      p = c->testo + c->testo_pos;
      n = c->testo_n - c->testo_pos;
      if (n == 0) {
        return 1;
      }
      if (n > FTP_BLOCCO) {
        n = FTP_BLOCCO;
      }
    } else {
      if (c->blocco_pos == c->blocco_n) {
        UINT letti = 0;
        if (f_read(&c->fil, c->blocco, FTP_BLOCCO, &letti) != FR_OK) {
          return -2;
        }
        if (letti == 0) {
          return 1;
        }
        c->blocco_pos = 0;
        c->blocco_n = letti;
      }
      p = c->blocco + c->blocco_pos;
      n = c->blocco_n - c->blocco_pos;
    }
    k = send(c->dati, p, n, MSG_DONTWAIT);
    if (k <= 0) {
      return k < 0 && (errno == EAGAIN || errno == EWOULDBLOCK) ? 0 : -1;
    }
    if (c->lavoro != LAV_RETR) {
      c->testo_pos += (size_t)k;
    } else {
      c->blocco_pos += (unsigned)k;
      c->contati += (unsigned long long)k;
    }
    c->ultimo = bmc_smb_monotonic_seconds();
  }
  return 0;
}


static int prendi_un_po(struct ftp_cliente *c) {
  for (int b = 0; b < FTP_BLOCCHI_PER_GIRO; b++) {
    ssize_t k = recv(c->dati, c->blocco, FTP_BLOCCO, MSG_DONTWAIT);
    UINT scritti = 0;
    if (k == 0) {
      return 1;
    }
    if (k < 0) {
      return (errno == EAGAIN || errno == EWOULDBLOCK) ? 0 : -1;
    }
    if (taglia(c) != 0 || f_write(&c->fil, c->blocco, (UINT)k, &scritti) != FR_OK || scritti != (UINT)k) {
      return -2;
    }
    c->contati += (unsigned long long)k;
    c->ultimo = bmc_smb_monotonic_seconds();
  }
  return 0;
}

void bmc_ftp_servi(fd_set *rfds, fd_set *wfds) {
  if (ascolto < 0) {
    return;
  }
  if (FD_ISSET(ascolto, rfds)) {
    struct sockaddr_in a;
    socklen_t l = sizeof(a);
    int fd = accept(ascolto, (struct sockaddr *)&a, &l);
    if (fd >= 0) {
      int i;
      for (i = 0; i < FTP_CLIENTI && clienti[i].ctl >= 0; i++) {
      }
      if (i == FTP_CLIENTI) {
        manda_tutto(fd, "421 Too many users\r\n", 20);
        bmc_sock_close(fd);
      } else {
        struct ftp_cliente *c = &clienti[i];
        memset(c, 0, sizeof(*c));
        c->pasv = c->dati = -1;
        c->ctl = fd;
        c->ultimo = bmc_smb_monotonic_seconds();
        snprintf(c->cwd, sizeof(c->cwd), "/");
        registra("cliente %d arrivato", i);
        rispondi(c, "220 BMC64-NG FTP: the SD card (closing SD Card Sharing stops it)");
      }
    }
  }
  for (int i = 0; i < FTP_CLIENTI; i++) {
    struct ftp_cliente *c = &clienti[i];
    if (c->ctl < 0) {
      continue;
    }
    if (c->pasv >= 0 && c->dati < 0 && FD_ISSET(c->pasv, rfds)) {
      struct sockaddr_in a;
      socklen_t l = sizeof(a);
      int fd = accept(c->pasv, (struct sockaddr *)&a, &l);
      if (fd >= 0) {
        c->dati = fd;
        c->ultimo = bmc_smb_monotonic_seconds();
        chiudi_presa(&c->pasv);
      }
    }
    if (c->dati >= 0 && c->lavoro != LAV_NIENTE) {
      int r = 0;
      if (c->lavoro == LAV_STOR) {



        r = prendi_un_po(c);
      } else if (FD_ISSET(c->dati, wfds)) {
        r = manda_un_po(c);
      }
      if (r == 1) {
        lavoro_finito(c, 0);
      } else if (r < 0) {
        lavoro_finito(c, r == -2 ? 2 : 1);
      }
    }
    if (c->ctl >= 0 && FD_ISSET(c->ctl, rfds)) {
      ssize_t k = recv(c->ctl, c->riga + c->n_riga, sizeof(c->riga) - 1 - c->n_riga, MSG_DONTWAIT);
      if (k == 0 || (k < 0 && errno != EAGAIN && errno != EWOULDBLOCK)) {
        chiudi_cliente(c);
        continue;
      }
      if (k > 0) {
        c->ultimo = bmc_smb_monotonic_seconds();
        c->n_riga += (unsigned)k;
        c->riga[c->n_riga] = '\0';
        for (;;) {
          char *a_capo = strchr(c->riga, '\n');
          if (a_capo == NULL) {
            break;
          }
          *a_capo = '\0';
          if (a_capo > c->riga && a_capo[-1] == '\r') {
            a_capo[-1] = '\0';
          }
          {
            char riga[FTP_RIGA];
            size_t resto = c->n_riga - (size_t)(a_capo + 1 - c->riga);
            snprintf(riga, sizeof(riga), "%s", c->riga);
            memmove(c->riga, a_capo + 1, resto + 1);
            c->n_riga = (unsigned)resto;
            if (riga[0] != '\0') {
              comando(c, riga);
            }
          }
          if (c->ctl < 0) {
            break;
          }
        }
        if (c->ctl >= 0 && c->n_riga >= sizeof(c->riga) - 1) {
          rispondi(c, "500 Line too long");
          c->n_riga = 0;
        }
      }
    }

    if (c->ctl >= 0 && bmc_smb_monotonic_seconds() - c->ultimo > (c->lavoro != LAV_NIENTE ? FTP_ATTESA_DATI : FTP_ATTESA_COMANDO)) {
      registra("cliente %d muto: chiuso", i);
      rispondi(c, "421 Timeout, closing the connection");
      chiudi_cliente(c);
    }
  }
}

void bmc_ftp_chiudi(void) {
  if (!pronti) {
    return;
  }
  for (int i = 0; i < FTP_CLIENTI; i++) {
    if (clienti[i].ctl >= 0 || clienti[i].pasv >= 0 || clienti[i].dati >= 0) {
      fine_lavoro(&clienti[i]);
      chiudi_presa(&clienti[i].ctl);
    }
  }
  if (ascolto >= 0) {
    chiudi_presa(&ascolto);
    registra("chiuso");
  }
}
