
#ifndef C64U_CFG_H
#define C64U_CFG_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif



enum {
  C64U_CFG_STANDARD,
  C64U_CFG_TURBO,
  C64U_CFG_VELOCITA,
  C64U_CFG_BADLINE,
  C64U_CFG_SCPU,
  C64U_CFG_REU,
  C64U_CFG_REU_MISURA,
  C64U_CFG_AUDIO,
  C64U_CFG_UCI,
  C64U_CFG_CARTUCCIA,
  C64U_CFG_KERNAL,
  C64U_CFG_SID1,
  C64U_CFG_SID2,
  C64U_CFG_SPLIT,
  C64U_CFG_SPECCHI,
  C64U_CFG_PAN1,
  C64U_CFG_PAN2,
  C64U_CFG_FILTRO,
  C64U_CFG_VOL_MASTER,
  C64U_CFG_VOL1,
  C64U_CFG_VOL2,
  C64U_CFG_VOL_SL,
  C64U_CFG_VOL_SR,
  C64U_CFG_PAN_SL,
  C64U_CFG_PAN_SR,
  C64U_CFG_FILTRO2,
  C64U_CFG_RISONANZA1,
  C64U_CFG_RISONANZA2,
  C64U_CFG_COMBINATE1,
  C64U_CFG_COMBINATE2,
  C64U_CFG_DIGI1,
  C64U_CFG_DIGI2,
  C64U_CFG_NET_IDENT,
  C64U_CFG_NET_DMA,
  C64U_CFG_NET_FTP,
  C64U_CFG_NET_WEB,
  C64U_CFG_VOL_D1,
  C64U_CFG_VOL_D2,
  C64U_CFG_VOL_TR,
  C64U_CFG_VOL_TW,
  C64U_CFG_PAN_D1,
  C64U_CFG_PAN_D2,
  C64U_CFG_PAN_TR,
  C64U_CFG_PAN_TW,
  C64U_CFG_REU_PRELOAD,
  C64U_CFG_REU_DA,
  C64U_CFG_MOUSE_MODO,
  C64U_CFG_MOUSE_SENS,
  C64U_CFG_DRIVE_A,
  C64U_CFG_TIPO_A,
  C64U_CFG_DRIVE_B,
  C64U_CFG_TIPO_B,
  C64U_CFG_PLAYER_AUTO,
  C64U_CFG_PLAYER_US,
  C64U_CFG_STAMPANTE,
  C64U_CFG_STAMPA,
  C64U_CFG_QUANTE
};

struct c64u_cfg {
  int valore[C64U_CFG_QUANTE];
  int messe;
  int altrove;
  int ignorate;
  int errori;
  int riga;
  int voce;
  int parola_c_e;
  char parola[32];
  int preload_c_e;
  char preload[256];
  const char *sezione;
};



typedef void (*c64u_cfg_riga)(int tipo, const char *testo, void *ctx);


int c64u_cfg_leggi(const char *percorso, struct c64u_cfg *c, c64u_cfg_riga riga, void *ctx);



int c64u_cfg_sezione_nostra(const char *sezione);
const char *c64u_cfg_che_cosa_e(const char *sezione, int italiano);


int c64u_cfg_associato(const char *programma, char *cfg, size_t max);


int c64u_cfg_e_cfg(const char *nome);



#define C64U_CFG_NON_SI_SA -2
#define C64U_CFG_NON_PRESA -3


const char *c64u_cfg_voce(int quale);


void c64u_cfg_scelta(int quale, int v, char *t, size_t max);


int c64u_cfg_a_posto(int quale, int chiesto, int riletto);



int c64u_cfg_registro(const char *registro, const char *cfg, const char *come, const int *chiesti, const int *riletti);


int c64u_cfg_registro_dopo(const char *registro, const char *cfg, int secondi, const int *chiesti, const int *riletti);


struct c64u_cfg_una {
  const char *sezione, *voce;
  const char *scelte;
  const char *fabbrica;
  const char *forma;
  char tipo;
  int minimo, massimo;
  int quale;
};
int c64u_cfg_sezioni(void);
const char *c64u_cfg_sezione(int i);
int c64u_cfg_quante(void);
void c64u_cfg_leggi_una(int i, struct c64u_cfg_una *v);


int c64u_cfg_scelta_n(const char *scelte, int n, char *t, size_t max);
int c64u_cfg_scelta_di(const char *scelte, const char *testo);

#ifdef __cplusplus
}
#endif

#endif
