#ifndef BMC_WEB_H
#define BMC_WEB_H














#include <sys/select.h>

#include "bmc_web_ponte.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*bmc_web_log_t)(const char *testo);
typedef int (*bmc_web_in_uso_t)(const char *path, int is_dir);



int bmc_web_apri(const unsigned char ip[4], unsigned short porta, const char *volume, const char *utente, const char *parola,
                 bmc_web_log_t log, bmc_web_in_uso_t in_uso);
void bmc_web_fdset(fd_set *rfds, fd_set *wfds, int *maxfd);
void bmc_web_servi(fd_set *rfds, fd_set *wfds);
void bmc_web_chiudi(void);
int bmc_web_in_ascolto(void);
int bmc_web_tiene(const char *fat, int cartella);


struct bmc_web_pagina {
  const char *percorso;
  const char *tipo;
  const unsigned char *dati;
  unsigned lunghezza;
};
extern const struct bmc_web_pagina bmc_web_pagine[];
extern const unsigned bmc_web_pagine_quante;

#ifdef __cplusplus
}
#endif

#endif
