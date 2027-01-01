



















#include <circle/sched/scheduler.h>
#include <circle/sched/task.h>

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

extern "C" {
unsigned long bmc_tempo_us(void);
int bmc_rete_leggi_tutto(const char *percorso, char **dati, unsigned *dim);
int bmc_e_di_rete(const char *percorso);
int bmc_nas_firma(const char *percorso, unsigned long long *dim, unsigned long long *data) __attribute__((weak));
int sid_vicini_cartella(const char *percorso, char *prima, char *dopo, int max);
char **sid_cartella_tutti(const char *percorso, int *n, int *qui);
void sid_cartella_libera(char **v, int n);
extern unsigned long video_frame_count;
extern volatile int ui_enabled;
}

#define PRE_POSTI 192
#define PRE_PERCORSO 512
#define PRE_MASSIMO (1024u * 1024u)
#if defined(RASPPI) && RASPPI <= 3
#define PRE_TETTO (8u * 1024u * 1024u)
#else
#define PRE_TETTO (32u * 1024u * 1024u)
#endif
#define PRE_VOLUTI 160
#define PRE_RADIO 3
#define PRE_PRIMI PRE_RADIO
#define PRE_LONTANO (PRE_PRIMI + 3)
#define PRE_ATTESA_US 1500000UL
#define PRE_PAUSA_US 300000UL
#define PRE_NON_VOLUTO 0x7fffffff

enum { PRE_VUOTO = 0, PRE_CHIESTO, PRE_IN_VOLO, PRE_PRONTO, PRE_FALLITO };

struct PrePosto {
  char percorso[PRE_PERCORSO];
  char *dati;
  unsigned n;
  int stato;
  int ordine;
  int buttare;
  unsigned long uso;

  int firma_vista;
  unsigned long long nas_dim, nas_data;
};

static PrePosto pre_posti[PRE_POSTI];
static unsigned pre_byte;
static unsigned long pre_orologio;
static volatile int pre_acceso;
static volatile int pre_tutta = 1;
static volatile unsigned pre_gen;
static unsigned long pre_chiesto_us;
static unsigned long pre_fine_us;
static int pre_limite = PRE_NON_VOLUTO;
static char pre_cartella_di[PRE_PERCORSO];
static volatile int pre_cartella_da_fare;
static char pre_aperto[PRE_PERCORSO];
static unsigned long pre_aperto_us;
static unsigned long pre_aperto_quadro;


static char pre_radio[PRE_RADIO][PRE_PERCORSO];
static int pre_n_radio;
static char pre_voluti[PRE_VOLUTI][PRE_PERCORSO];
static int pre_n_voluti;


static int (*volatile pre_lavoro)(void *);
static void *pre_lavoro_arg;



class SidPreloadTask : public CTask {
public:
  SidPreloadTask() : CTask(128 * 1024) { SetName("sid-preload"); }
  void Run() override;
};

static SidPreloadTask *pre_compito;

static void crea_compito(void) {
  if (pre_compito == nullptr) {
    pre_compito = new SidPreloadTask;
  }
}



static CTask *rete_padrone;
static int rete_dentro;

static CTask *chi_sono(void) {
  CScheduler *s = CScheduler::Get();
  return s != nullptr ? s->GetCurrentTask() : nullptr;
}

extern "C" void sid_preload_rete_entra(void) {
  CScheduler *s = CScheduler::Get();
  CTask *io = chi_sono();

  while (s != nullptr && rete_dentro > 0 && rete_padrone != io) {
    s->Yield();
  }
  rete_padrone = io;
  rete_dentro++;
}

extern "C" void sid_preload_rete_esci(void) {
  if (rete_dentro > 0 && --rete_dentro == 0) {
    rete_padrone = nullptr;
  }
}



static int finisce_sid(const char *p) {
  size_t l = strlen(p);
  return l > 4 && strcasecmp(p + l - 4, ".sid") == 0;
}


static int da_prendere(const char *p) {
  return p != nullptr && p[0] != '\0' && strlen(p) < PRE_PERCORSO && finisce_sid(p) && bmc_e_di_rete(p);
}



static int firma_di(const char *p, unsigned long long *dim, unsigned long long *data) {
  *dim = 0;
  *data = 0;
  if (bmc_nas_firma == nullptr || strncasecmp(p, "NAS:", 4) != 0) {
    return 1;
  }
  return bmc_nas_firma(p, dim, data);
}

static int trova(const char *p) {
  for (int i = 0; i < PRE_POSTI; i++) {
    if (pre_posti[i].stato != PRE_VUOTO && !pre_posti[i].buttare && strcmp(pre_posti[i].percorso, p) == 0) {
      return i;
    }
  }
  return -1;
}

static void libera(PrePosto &p) {
  if (p.stato == PRE_PRONTO && pre_byte >= p.n) {
    pre_byte -= p.n;
  }
  free(p.dati);
  p.dati = nullptr;
  p.n = 0;
  p.stato = PRE_VUOTO;
  p.percorso[0] = '\0';
  p.buttare = 0;
  p.ordine = PRE_NON_VOLUTO;
  p.uso = 0;
}


static int posto_libero(void) {
  int scelto = -1;

  for (int i = 0; i < PRE_POSTI; i++) {
    if (pre_posti[i].stato == PRE_VUOTO) {
      return i;
    }
  }
  for (int i = 0; i < PRE_POSTI; i++) {
    PrePosto &p = pre_posti[i];
    if (p.ordine == PRE_NON_VOLUTO && (p.stato == PRE_PRONTO || p.stato == PRE_FALLITO) &&
        (scelto < 0 || p.uso < pre_posti[scelto].uso)) {
      scelto = i;
    }
  }
  if (scelto >= 0) {
    printf("[PRELOAD] cache: esce '%s' (il meno usato, %u byte)\n", pre_posti[scelto].percorso, pre_posti[scelto].n);
    libera(pre_posti[scelto]);
  }
  return scelto;
}

static const char *voluto(int k, int *ordine) {
  if (k < pre_n_radio) {
    *ordine = k;
    return pre_radio[k];
  }
  *ordine = PRE_PRIMI + (k - pre_n_radio);
  return pre_voluti[k - pre_n_radio];
}




static void applica(void) {
  const int n = pre_n_radio + pre_n_voluti;
  int k, i, o;

  pre_limite = PRE_NON_VOLUTO;
  for (i = 0; i < PRE_POSTI; i++) {
    if (pre_posti[i].stato != PRE_VUOTO) {
      pre_posti[i].ordine = PRE_NON_VOLUTO;
    }
  }
  for (k = 0; k < n; k++) {
    const char *v = voluto(k, &o);
    if (!da_prendere(v) || (i = trova(v)) < 0) {
      continue;
    }
    if (pre_posti[i].ordine > o) {
      pre_posti[i].ordine = o;
    }
    if (pre_posti[i].stato == PRE_FALLITO) {
      pre_posti[i].stato = PRE_CHIESTO;
    }
  }
  for (i = 0; i < PRE_POSTI; i++) {
    if (pre_posti[i].stato == PRE_CHIESTO && pre_posti[i].ordine == PRE_NON_VOLUTO) {
      libera(pre_posti[i]);
    }
  }
  for (k = 0; k < n; k++) {
    const char *v = voluto(k, &o);
    if (!da_prendere(v) || trova(v) >= 0) {
      continue;
    }
    if ((i = posto_libero()) < 0) {
      break;
    }
    PrePosto &p = pre_posti[i];
    snprintf(p.percorso, sizeof(p.percorso), "%s", v);
    p.dati = nullptr;
    p.n = 0;
    p.stato = PRE_CHIESTO;
    p.ordine = o;
    p.buttare = 0;
    p.uso = 0;
  }
}


static void svuota(void) {
  pre_n_voluti = 0;
  for (int i = 0; i < PRE_POSTI; i++) {
    PrePosto &p = pre_posti[i];
    if (p.stato == PRE_VUOTO || p.ordine < PRE_PRIMI) {
      continue;
    }
    if (p.stato == PRE_IN_VOLO) {
      p.buttare = 1;
    } else {
      libera(p);
    }
  }
}



static void rientra_nel_tetto(void) {
  while (pre_byte > PRE_TETTO) {
    int scelto = -1;
    for (int i = 0; i < PRE_POSTI; i++) {
      PrePosto &p = pre_posti[i];
      if (p.stato == PRE_PRONTO && p.ordine == PRE_NON_VOLUTO && (scelto < 0 || p.uso < pre_posti[scelto].uso)) {
        scelto = i;
      }
    }
    if (scelto < 0) {
      for (int i = 0; i < PRE_POSTI; i++) {
        PrePosto &p = pre_posti[i];
        if (p.stato == PRE_PRONTO && p.ordine >= PRE_LONTANO && p.ordine != PRE_NON_VOLUTO &&
            (scelto < 0 || p.ordine > pre_posti[scelto].ordine)) {
          scelto = i;
        }
      }
      if (scelto < 0) {
        break;
      }
      if (pre_posti[scelto].ordine < pre_limite) {
        pre_limite = pre_posti[scelto].ordine;
      }
      printf("[PRELOAD] tetto di %u byte: tolto '%s' (ordine %d), i lontani si fermano li'\n", PRE_TETTO,
             pre_posti[scelto].percorso, pre_posti[scelto].ordine);
    } else {
      printf("[PRELOAD] tetto di %u byte: esce '%s' (il meno usato)\n", PRE_TETTO, pre_posti[scelto].percorso);
    }
    libera(pre_posti[scelto]);
  }
}


static void aggiungi(const char *p) {
  if (pre_n_voluti >= PRE_VOLUTI || p == nullptr || p[0] == '\0' || strlen(p) >= PRE_PERCORSO) {
    return;
  }
  for (int k = 0; k < pre_n_voluti; k++) {
    if (strcmp(pre_voluti[k], p) == 0) {
      return;
    }
  }
  snprintf(pre_voluti[pre_n_voluti++], PRE_PERCORSO, "%s", p);
}

static void in_ordine(const char *const *v, int n, int ora, int tutti) {
  pre_n_voluti = 0;
  if (v == nullptr || n <= 0 || ora < 0 || ora >= n) {
    return;
  }
  if (n > 1) {
    aggiungi(v[(ora + 1) % n]);
    aggiungi(v[(ora - 1 + n) % n]);
  }
  aggiungi(v[ora]);
  for (int d = 2; tutti && d <= n / 2 + 1 && pre_n_voluti < PRE_VOLUTI; d++) {
    aggiungi(v[(ora + d) % n]);
    aggiungi(v[((ora - d) % n + n) % n]);
  }
}



static int prossimo(void) {
  int scelto = -1;
  for (int i = 0; i < PRE_POSTI; i++) {
    PrePosto &p = pre_posti[i];
    if (p.stato == PRE_CHIESTO && !p.buttare && p.ordine < pre_limite &&
        (scelto < 0 || p.ordine < pre_posti[scelto].ordine)) {
      scelto = i;
    }
  }
  return scelto;
}

static void leggi(int i) {
  PrePosto &p = pre_posti[i];
  char percorso[PRE_PERCORSO];
  char *dati = nullptr;
  unsigned n = 0;
  const unsigned long t0 = bmc_tempo_us();
  const unsigned long q0 = video_frame_count;
  const int ordine = p.ordine;

  unsigned long long nas_dim = 0, nas_data = 0;

  snprintf(percorso, sizeof(percorso), "%s", p.percorso);
  p.stato = PRE_IN_VOLO;
  sid_preload_rete_entra();
  const int firma = firma_di(percorso, &nas_dim, &nas_data);
  int r = bmc_rete_leggi_tutto(percorso, &dati, &n);
  sid_preload_rete_esci();
  const unsigned long ms = (bmc_tempo_us() - t0) / 1000UL;
  const unsigned long quadri = video_frame_count - q0;
  pre_fine_us = bmc_tempo_us();
  if (p.buttare) {
    free(dati);
    libera(p);
    printf("[PRELOAD] buttato '%s': non serve piu' (%lu ms)\n", percorso, ms);
    return;
  }
  if (r == 0 && dati != nullptr && n <= PRE_MASSIMO) {
    p.dati = dati;
    p.n = n;
    p.firma_vista = firma == 0;
    p.nas_dim = nas_dim;
    p.nas_data = nas_data;
    p.stato = PRE_PRONTO;
    p.uso = ++pre_orologio;
    pre_byte += n;
    printf("[PRELOAD] pronto '%s': %u byte in %lu ms, quadri del VICE intanto %lu (ordine %d, cache %u byte)\n", percorso, n,
           ms, quadri, ordine, pre_byte);
    rientra_nel_tetto();
  } else {
    free(dati);
    p.stato = PRE_FALLITO;
    printf("[PRELOAD] fallito '%s': %d (%u byte) in %lu ms\n", percorso, r, n, ms);
  }
}

static void cartella(void) {


  const unsigned gen = pre_gen;
  const int tutta = pre_tutta;
  char corrente[PRE_PERCORSO], prima[PRE_PERCORSO], dopo[PRE_PERCORSO];
  const unsigned long t0 = bmc_tempo_us();
  char **v = nullptr;
  int n = 0, qui = -1, r;

  snprintf(corrente, sizeof(corrente), "%s", pre_cartella_di);
  prima[0] = dopo[0] = '\0';
  sid_preload_rete_entra();
  if (tutta) {
    v = sid_cartella_tutti(corrente, &n, &qui);
    r = (v != nullptr && qui >= 0 && n > 1) ? 0 : -1;
    if (r == 0) {
      snprintf(prima, sizeof(prima), "%s", v[(qui - 1 + n) % n]);
      snprintf(dopo, sizeof(dopo), "%s", v[(qui + 1) % n]);
    }
  } else {
    r = sid_vicini_cartella(corrente, prima, dopo, PRE_PERCORSO);
  }
  sid_preload_rete_esci();
  if (gen != pre_gen) {
    sid_cartella_libera(v, n);
    return;
  }
  pre_cartella_da_fare = 0;
  printf("[PRELOAD] la cartella di '%s': %s, prima '%s', dopo '%s' (%lu ms)\n", corrente, r == 0 ? "ok" : "niente",
         r == 0 ? prima : "", r == 0 ? dopo : "", (bmc_tempo_us() - t0) / 1000UL);
  if (r == 0) {
    if (v != nullptr) {
      in_ordine((const char *const *)v, n, qui, 1);
      printf("[PRELOAD] tutta la cartella: %d file, %d voluti in ordine di distanza\n", n, pre_n_voluti);
    } else {
      pre_n_voluti = 0;
      aggiungi(dopo);
      aggiungi(prima);
      aggiungi(corrente);
    }
    applica();
  }
  sid_cartella_libera(v, n);
}

void SidPreloadTask::Run() {
  for (;;) {
    CScheduler::Get()->MsSleep(100);
    if (ui_enabled) {
      continue;
    }
    if (pre_lavoro != nullptr) {
      int (*f)(void *) = pre_lavoro;
      void *a = pre_lavoro_arg;
      const unsigned long t0 = bmc_tempo_us();
      const unsigned long q0 = video_frame_count;
      sid_preload_rete_entra();
      const int r = f(a);
      sid_preload_rete_esci();
      pre_lavoro = nullptr;
      printf("[PRELOAD] lavoro fatto: %d in %lu ms, quadri del VICE intanto %lu\n", r, (bmc_tempo_us() - t0) / 1000UL,
             video_frame_count - q0);
      continue;
    }
    if ((!pre_acceso && pre_n_radio == 0) || bmc_tempo_us() - pre_chiesto_us < PRE_ATTESA_US) {
      continue;
    }
    if (pre_cartella_da_fare && pre_acceso) {
      cartella();
      continue;
    }
    int i = prossimo();
    if (i < 0) {
      continue;
    }
    if (pre_posti[i].ordine >= PRE_LONTANO && bmc_tempo_us() - pre_fine_us < PRE_PAUSA_US) {
      continue;
    }
    leggi(i);
  }
}





extern "C" void sid_preload_chiedi(int acceso, const char *corrente, const char *prima, const char *dopo, int cartella) {
  if (corrente != nullptr && pre_aperto[0] != '\0' && strcmp(pre_aperto, corrente) == 0) {


    printf("[PRELOAD] '%s' caricato in %lu ms dalla prima apertura, quadri del VICE intanto %lu\n", corrente,
           (bmc_tempo_us() - pre_aperto_us) / 1000UL, video_frame_count - pre_aperto_quadro);
    pre_aperto[0] = '\0';
  }
  pre_gen++;
  if (!acceso) {
    if (pre_acceso) {
      printf("[PRELOAD] spento: via i file presi prima\n");
    }
    pre_acceso = 0;
    pre_cartella_da_fare = 0;
    svuota();
    return;
  }
  pre_acceso = 1;
  pre_chiesto_us = bmc_tempo_us();
  crea_compito();
  if (cartella) {

    if (corrente != nullptr && da_prendere(corrente)) {
      snprintf(pre_cartella_di, sizeof(pre_cartella_di), "%s", corrente);
      pre_cartella_da_fare = 1;
    } else {
      pre_cartella_da_fare = 0;
      pre_n_voluti = 0;
      applica();
    }
  } else {
    pre_cartella_da_fare = 0;
    pre_n_voluti = 0;
    aggiungi(dopo);
    aggiungi(prima);
    aggiungi(corrente);
    applica();
  }
  printf("[PRELOAD] chiesto: '%s', %s\n", corrente != nullptr ? corrente : "",
         cartella ? "i vicini dalla cartella" : "i vicini dalla play list");
}


extern "C" void sid_preload_tutta(int on) {
  if ((on != 0) != (pre_tutta != 0)) {
    printf("[PRELOAD] tutta la cartella: %s\n", on ? "On" : "Off");
  }
  pre_tutta = on != 0;
}



extern "C" void sid_preload_lista(const char *base, int passo, int n, int ora) {
  if (!pre_acceso || !pre_tutta || base == nullptr || passo <= 0 || n <= 1 || ora < 0 || ora >= n) {
    return;
  }
  const char **v = (const char **)malloc((size_t)n * sizeof(char *));
  if (v == nullptr) {
    return;
  }
  for (int k = 0; k < n; k++) {
    v[k] = base + (size_t)k * (size_t)passo;
  }
  in_ordine(v, n, ora, 1);
  free(v);
  applica();
  printf("[PRELOAD] tutta la play list: %d file, %d voluti in ordine di distanza\n", n, pre_n_voluti);
}



extern "C" void sid_preload_radio(const char *const *percorsi, int n) {
  pre_n_radio = 0;
  for (int k = 0; k < n && pre_n_radio < PRE_RADIO; k++) {
    if (percorsi[k] != nullptr && da_prendere(percorsi[k])) {
      snprintf(pre_radio[pre_n_radio++], PRE_PERCORSO, "%s", percorsi[k]);
    }
  }
  if (pre_n_radio > 0) {
    crea_compito();
    pre_chiesto_us = bmc_tempo_us();
  }
  applica();
  if (pre_n_radio > 0) {
    printf("[PRELOAD] la radio: %d file da avere prima, il primo '%s'\n", pre_n_radio, pre_radio[0]);
  } else {
    printf("[PRELOAD] la radio: nessun file\n");
  }
}


extern "C" int sid_preload_lavoro(int (*f)(void *), void *arg) {
  if (f == nullptr || pre_lavoro != nullptr) {
    return -1;
  }
  crea_compito();
  pre_lavoro_arg = arg;
  pre_lavoro = f;
  return 0;
}



extern "C" int sid_preload_prendi(const char *percorso, char **dati, unsigned *dim) {
  CScheduler *s = CScheduler::Get();
  CTask *io = chi_sono();
  int i, atteso = 0;

  if (s == nullptr || percorso == nullptr || (pre_compito != nullptr && io == pre_compito)) {
    return 0;
  }


  if (finisce_sid(percorso) && strcmp(pre_aperto, percorso) != 0) {
    snprintf(pre_aperto, sizeof(pre_aperto), "%s", percorso);
    pre_aperto_us = bmc_tempo_us();
    pre_aperto_quadro = video_frame_count;
  }
  if (pre_compito == nullptr) {
    return 0;
  }
  if (rete_dentro > 0 && rete_padrone == io) {
    return 0;
  }
  i = trova(percorso);
  if (i < 0) {
    return 0;
  }
  while (pre_posti[i].stato == PRE_IN_VOLO && !pre_posti[i].buttare && strcmp(pre_posti[i].percorso, percorso) == 0) {
    atteso = 1;
    s->Yield();
  }
  if (pre_posti[i].stato != PRE_PRONTO || strcmp(pre_posti[i].percorso, percorso) != 0) {
    if (atteso) {
      printf("[PRELOAD] aspettato '%s', ma non c'e'\n", percorso);
    }
    return 0;
  }



  {
    unsigned long long d = 0, t = 0;
    const int r = firma_di(percorso, &d, &t);
    if (r != 1) {
      i = trova(percorso);
      if (i < 0 || pre_posti[i].stato != PRE_PRONTO) {
        return 0;
      }
      if (r == -ENOENT || (r == 0 && pre_posti[i].firma_vista && (d != pre_posti[i].nas_dim || t != pre_posti[i].nas_data))) {
        printf("[PRELOAD] '%s' sul NAS e' cambiato: via la copia\n", percorso);
        libera(pre_posti[i]);
        return 0;
      }
    }
  }
  char *c = (char *)malloc((size_t)pre_posti[i].n + 1);
  if (c == nullptr) {
    return 0;
  }
  memcpy(c, pre_posti[i].dati, pre_posti[i].n);
  c[pre_posti[i].n] = '\0';
  *dati = c;
  *dim = pre_posti[i].n;
  pre_posti[i].uso = ++pre_orologio;
  printf("[PRELOAD] preso '%s' (%u byte)%s\n", percorso, pre_posti[i].n, atteso ? " dopo l'attesa" : "");
  return 1;
}


extern "C" int sid_preload_posto(int i, const char **percorso, int *stato, unsigned *n) {
  if (i < 0 || i >= PRE_POSTI) {
    return 0;
  }
  *percorso = pre_posti[i].percorso;
  *stato = pre_posti[i].stato;
  *n = pre_posti[i].n;
  return 1;
}


extern "C" void sid_preload_conti(int *pronti, unsigned *byte, unsigned *tetto) {
  int k = 0;
  for (int i = 0; i < PRE_POSTI; i++) {
    if (pre_posti[i].stato == PRE_PRONTO) {
      k++;
    }
  }
  *pronti = k;
  *byte = pre_byte;
  *tetto = PRE_TETTO;
}
