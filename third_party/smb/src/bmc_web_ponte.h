#ifndef BMC_WEB_PONTE_H
#define BMC_WEB_PONTE_H








#ifdef __cplusplus
extern "C" {
#endif

#define BMC_WEB_PERCORSO 576


struct bmc_web_stato {
  const char *versione;
  const char *nome_rete;
  const char *modello;
  const char *macchina;
  const char *impostazioni;
  const char *avvio;
  const char *basic;
  const char *sezione_c64;
  int stacca_cart;
  int rete;
  char ip[32];
  int temperatura;
  unsigned alimentazione;
  char disco[4][BMC_WEB_PERCORSO];
  char cart[BMC_WEB_PERCORSO];
};


enum {
  BMC_WEB_AZ_AVVIA = 1,
  BMC_WEB_AZ_ATTACCA,
  BMC_WEB_AZ_STACCA,
  BMC_WEB_AZ_STACCA_CART,
  BMC_WEB_AZ_RESET,
  BMC_WEB_AZ_RIAVVIA,
  BMC_WEB_AZ_SPEGNI
};

struct bmc_web_azione {
  int tipo;
  int unita;
  char percorso[BMC_WEB_PERCORSO];
};



int bmc_web_prendi_azione(struct bmc_web_azione *a);


void menu_web_stato(struct bmc_web_stato *s);
void menu_web_azioni(void);

#ifdef __cplusplus
}
#endif

#endif
