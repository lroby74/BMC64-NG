


#ifndef C64U_SERVIZI_H
#define C64U_SERVIZI_H

#ifdef __cplusplus
extern "C" {
#endif

enum {
  C64U_FA_RESET = 1,
  C64U_FA_PAUSA,
  C64U_FA_MENU,
  C64U_FA_SPEGNI,
  C64U_FA_SCRIVI,
  C64U_FA_LEGGI,
  C64U_FA_REU,
  C64U_FA_AVVIA,
  C64U_FA_SID,
  C64U_FA_MONTA,
  C64U_FA_STACCA,
  C64U_FA_DRIVE,
  C64U_FA_DRIVE_CHI,
  C64U_FA_CREA,
  C64U_FA_IN_USO,
  C64U_FA_CFG_LEGGI,
  C64U_FA_CFG_METTI,
  C64U_FA_CFG_PAROLA,
  C64U_FA_CFG_SALVA
};

#define C64U_FA_NOME 640

struct c64u_fa {
  int cosa;
  unsigned a, b, n;
  unsigned char *dati;
  char nome[C64U_FA_NOME];
  int esito;
  volatile int fatta;
  int via;
  struct c64u_fa *dopo;
};




void bmc_c64u_servizi_avvia(void);


void c64u_servizi_imposta(int ident, int dma, int ftp, int web, const char *parola);


struct c64u_fa *c64u_servizi_prendi(void);
void c64u_servizi_fatta(struct c64u_fa *f);
int c64u_servizi_in_fila(void);


const char *menu_c64u_reu_immagine(void);

#ifdef __cplusplus
}
#endif

#endif
