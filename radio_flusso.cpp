























#include <circle/logger.h>
#include <circle/machineinfo.h>
#include <circle/net/dnsclient.h>
#include <circle/net/error.h>
#include <circle/net/in.h>
#include <circle/net/ipaddress.h>
#include <circle/net/netsubsystem.h>
#include <circle/net/socket.h>
#include <circle/sched/scheduler.h>
#include <circle/sched/task.h>

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern "C" {
#include "third_party/common/radio_json.h"
#include "third_party/common/radio_mp3.h"
}

CNetSubSystem *ViceNetworkGetSubsystem(void);
extern "C" int circle_get_network_ip_address(char *address, unsigned int address_size);
extern "C" unsigned long bmc_tempo_us(void);
extern "C" int circle_get_local_time(unsigned *secs);
extern "C" {

extern unsigned bmc_finestra_tcp;
extern int bmc_rete_wlan;
}

#define RF_URL_MAX 4
#define RF_URL_LUNGO 512
#define RF_NP_OGNI_US (15UL * 1000000UL)










#define RF_METEO_OGNI_US (60UL * 1000000UL)
#define RF_METEO_RIPROVA_US (60UL * 1000000UL)

#define RF_METEO_CITTA_NO_US (15UL * 60UL * 1000000UL)
#define RF_METEO_SENZA_RETE_US (2UL * 1000000UL)
#define RF_FERMO_US (10UL * 1000000UL)

static const char DaRadio[] = "radio-sid";


static volatile unsigned rf_gen;
static volatile int rf_aperto;
static char rf_url[RF_URL_MAX][RF_URL_LUNGO];
static int rf_n_url;
static char rf_np[RF_URL_LUNGO];
static char rf_citta[64];
static volatile unsigned rf_citta_gen;


static char rf_np_testo[160];
static volatile int rf_np_durata = -1, rf_np_passati = -1;
static volatile unsigned long rf_np_quando;
static volatile int rf_meteo_ok;
static volatile int rf_meteo_decimi;
static char rf_meteo_nome[48];
static char rf_meteo_guasto[48];
static char rf_guasto[64];
static volatile int rf_url_ora;
static unsigned rf_connessioni, rf_cadute, rf_dns_no, rf_tcp_no, rf_np_fatti, rf_meteo_fatti;


#define RF_LETTURE_GIRO 32
static volatile unsigned long rf_sessione_da;
static unsigned rf_giri, rf_letture_max;
static unsigned long rf_pausa_max_us;
static unsigned rf_dns_chiesti, rf_dns_memoria, rf_dns_vecchi;
static unsigned long rf_dns_ms_max;
static char rf_dns_ultimo_no[64];













#define RL_BYTE (128u * 1024u)
#define RL_TIENI (16u * 1024u)
#define RL_FILE "/RADIO-LOG.TXT"
#define RL_OGNI_US (10UL * 1000000UL)
#define RL_SCRIVI_US (3UL * 1000000UL)
#define RL_SECONDI 10

static char rl_anello[RL_BYTE];
static unsigned long rl_scritti;
static unsigned long rl_su_scheda;
static unsigned long rl_scritto_quando;
static int rl_avviato, rl_letti;
static char rl_tenuti[RL_TIENI + 1];
static unsigned rl_n_tenuti;

static unsigned long rl_byte_rete;
static unsigned long rl_ultimo_dato;
static unsigned long rl_apre_us, rl_apre_byte;
static unsigned rl_apre_connessioni, rl_apre_cadute;
static int rl_aperta;
static int rl_stato_visto = -1;
static unsigned long rl_suona_da;
static const char *rl_perche = "dall'apertura";
static unsigned long rl_perche_us;
static unsigned rl_vuoti_visti, rl_risposte_viste;
static char rl_guasto_visto[64];

static unsigned long rl_f_da, rl_f_byte, rl_f_chiesti, rl_f_dec_n, rl_f_dec_us, rl_f_buco_max, rl_f_pausa_max;
static unsigned long rl_f_buttati, rl_f_saltati;
static unsigned rl_f_letture, rl_f_anello_min, rl_f_vuoti;

static unsigned long rl_sec_byte[RL_SECONDI], rl_sec_us[RL_SECONDI], rl_sec_ultimo;
static unsigned rl_sec_i;

static void rl_metti(const char *s, unsigned n) {
  while (n > 0) {
    const unsigned da = (unsigned)(rl_scritti % RL_BYTE);
    unsigned k = RL_BYTE - da;
    if (k > n) {
      k = n;
    }
    memcpy(rl_anello + da, s, k);
    rl_scritti += k;
    s += k;
    n -= k;
  }
}


static void rl_testa(FILE *f, const char *come) {
  char r[320], ip[32];
  CMachineInfo *info = CMachineInfo::Get();
  int k;

  if (!circle_get_network_ip_address(ip, sizeof(ip))) {
    snprintf(ip, sizeof(ip), "nessuno (ancora)");
  }
  k = snprintf(r, sizeof(r), "\n==== avvio%s: %s (revisione %06x), IP %s, %s, finestra TCP %u segmenti ====\n", come,
               info != nullptr ? info->GetMachineName() : "?", info != nullptr ? (unsigned)info->GetRevisionRaw() : 0u, ip,
               bmc_finestra_tcp == 0 ? "rete non accesa" : (bmc_rete_wlan ? "Wi-Fi" : "cavo"), bmc_finestra_tcp);
  if (k <= 0) {
    return;
  }
  if ((unsigned)k >= sizeof(r)) {
    k = (int)sizeof(r) - 1;
  }
  if (f != nullptr) {
    fwrite(r, 1, (unsigned)k, f);
  } else {
    rl_metti(r, (unsigned)k);
  }
}

static void rl_riga(const char *formato, ...) __attribute__((format(printf, 1, 2)));
static void rl_riga(const char *formato, ...) {
  char r[560];
  const unsigned long us = bmc_tempo_us();
  unsigned locale = 0;
  int k;
  va_list ap;

  if (!rl_avviato) {
    rl_avviato = 1;
    rl_testa(nullptr, "");
  }
  if (circle_get_local_time(&locale)) {
    k = snprintf(r, sizeof(r), "%02u:%02u:%02u ", (locale % 86400U) / 3600U, (locale / 60U) % 60U, locale % 60U);
  } else {
    k = snprintf(r, sizeof(r), "--:--:-- ");
  }
  k += snprintf(r + k, sizeof(r) - (unsigned)k, "%6lu.%lu  ", us / 1000000UL, (us / 100000UL) % 10UL);
  va_start(ap, formato);
  vsnprintf(r + k, sizeof(r) - (unsigned)k - 1, formato, ap);
  va_end(ap);
  k = (int)strlen(r);
  r[k++] = '\n';
  rl_metti(r, (unsigned)k);
}


static void rl_scrivi(const char *motivo) {
  FILE *f;
  unsigned long da;

  if (rl_scritti == rl_su_scheda) {
    return;
  }
  if (!rl_letti) {
    FILE *v = fopen(RL_FILE, "r");
    rl_letti = 1;
    rl_n_tenuti = 0;
    if (v != nullptr) {
      long dim = 0, inizio = 0;
      if (fseek(v, 0, SEEK_END) == 0) {
        dim = ftell(v);
      }
      inizio = dim > (long)RL_TIENI ? dim - (long)RL_TIENI : 0;
      if (dim > 0 && fseek(v, inizio, SEEK_SET) == 0) {
        rl_n_tenuti = (unsigned)fread(rl_tenuti, 1, RL_TIENI, v);
      }
      fclose(v);
      rl_tenuti[rl_n_tenuti] = '\0';
      if (inizio > 0) {
        const char *a = strstr(rl_tenuti, "\n==== avvio");
        if (a != nullptr) {
          const unsigned salta = (unsigned)(a - rl_tenuti);
          memmove(rl_tenuti, rl_tenuti + salta, rl_n_tenuti - salta + 1);
          rl_n_tenuti -= salta;
        } else {
          rl_n_tenuti = 0;
        }
      }
    }
  }
  f = fopen(RL_FILE, "w");
  if (f == nullptr) {
    return;
  }
  if (rl_n_tenuti > 0) {
    fwrite(rl_tenuti, 1, rl_n_tenuti, f);
  }
  da = rl_scritti > RL_BYTE ? rl_scritti - RL_BYTE : 0;
  if (da > 0) {

    while (da < rl_scritti && rl_anello[da % RL_BYTE] != '\n') {
      da++;
    }
    da++;
    rl_testa(f, " (continua: le righe piu' vecchie di questo avvio non ci stanno piu')");
  }
  while (da < rl_scritti) {
    const unsigned i = (unsigned)(da % RL_BYTE);
    unsigned k = RL_BYTE - i;
    if ((unsigned long)k > rl_scritti - da) {
      k = (unsigned)(rl_scritti - da);
    }
    fwrite(rl_anello + i, 1, k, f);
    da += k;
  }
  fprintf(f, "---- scritto %s ----\n", motivo);
  fclose(f);
  rl_su_scheda = rl_scritti;
  rl_scritto_quando = bmc_tempo_us();



}

static void rl_guasto(const char *testo) {
  if (testo[0] != '\0' && strcmp(testo, rl_guasto_visto) != 0) {
    snprintf(rl_guasto_visto, sizeof(rl_guasto_visto), "%s", testo);
    rl_riga("GUASTO: %s", testo);
  }
}

static const char *rl_nome_stato(int st) {
  switch (st) {
    case RADIO_MP3_FERMO:
      return "FERMO";
    case RADIO_MP3_COLLEGA:
      return "COLLEGA";
    case RADIO_MP3_RIEMPIE:
      return "RIEMPIE";
    case RADIO_MP3_SUONA:
      return "SUONA";
    case RADIO_MP3_PAUSA:
      return "PAUSA";
    case RADIO_MP3_GUASTO:
      return "GUASTO";
    default:
      return "?";
  }
}


static unsigned long rl_decimi(unsigned n) {
  int k = radio_mp3_kbps();

  if (k <= 0) {
    k = 128;
  }
  return (unsigned long)((unsigned long long)n * 80ULL / ((unsigned long long)k * 1000ULL));
}

static unsigned long rl_kbps(unsigned long long byte, unsigned long us) {
  return us > 0 ? (unsigned long)(byte * 8000ULL / us) : 0UL;
}

static void rl_sec_campiona(unsigned long ora) {
  if (rl_sec_i == 0 || ora - rl_sec_ultimo >= 1000000UL) {
    rl_sec_ultimo = ora;
    rl_sec_byte[rl_sec_i % RL_SECONDI] = rl_byte_rete;
    rl_sec_us[rl_sec_i % RL_SECONDI] = ora;
    rl_sec_i++;
  }
}


static unsigned long rl_kbps_ultimi(unsigned long ora, unsigned long *secondi) {
  const unsigned j = rl_sec_i > RL_SECONDI ? rl_sec_i % RL_SECONDI : 0;

  if (rl_sec_i == 0) {
    *secondi = 0;
    return 0;
  }
  *secondi = (ora - rl_sec_us[j]) / 1000000UL;
  return rl_kbps(rl_byte_rete - rl_sec_byte[j], ora - rl_sec_us[j]);
}

static void rl_finestra_da(unsigned long ora) {
  unsigned long q, c, ch, dm;
  unsigned v;
  int fr;

  radio_mp3_conti(&q, &c, &v, &rl_f_buttati, &rl_f_saltati);
  radio_mp3_conti_registro(&ch, &fr, &rl_f_dec_n, &rl_f_dec_us, &dm);
  rl_f_da = ora;
  rl_f_byte = rl_byte_rete;
  rl_f_chiesti = ch;
  rl_f_buco_max = 0;
  rl_f_pausa_max = 0;
  rl_f_letture = 0;
  rl_f_anello_min = ~0u;
  rl_f_vuoti = v;
}


static void rl_finestra_fine(unsigned long ora) {
  unsigned long q, c, b, s, ch, dn, du, dm;
  unsigned v;
  int fr;
  const unsigned long dt = ora - rl_f_da;
  const unsigned an = radio_mp3_nell_anello();
  const unsigned mi = rl_f_anello_min == ~0u ? an : rl_f_anello_min;

  if (dt == 0) {
    return;
  }
  radio_mp3_conti(&q, &c, &v, &b, &s);
  radio_mp3_conti_registro(&ch, &fr, &dn, &du, &dm);
  rl_riga("OGNI %lu s: rete %lu kbps (%lu KB in %u letture, il buco piu' lungo %lu ms), la stazione %d kbps; il compito: la pausa "
          "piu' lunga %lu ms; anello %lu.%lu s (il minimo mentre suona %lu.%lu s); il suono chiede %lu quadri/s (uscita %d Hz), %s; "
          "il decodificatore %lu per mille del tempo (%lu chiamate, la piu' lunga %lu us); vuoti %u, buttati %lu byte, saltati %lu",
          dt / 1000000UL, rl_kbps(rl_byte_rete - rl_f_byte, dt), (rl_byte_rete - rl_f_byte) / 1024UL, rl_f_letture,
          rl_f_buco_max / 1000UL, radio_mp3_kbps(), rl_f_pausa_max / 1000UL, rl_decimi(an) / 10UL, rl_decimi(an) % 10UL,
          rl_decimi(mi) / 10UL, rl_decimi(mi) % 10UL,
          (unsigned long)((unsigned long long)(ch - rl_f_chiesti) * 1000000ULL / dt), fr, rl_nome_stato(radio_mp3_stato()),
          (unsigned long)((unsigned long long)(du - rl_f_dec_us) * 1000ULL / dt), dn - rl_f_dec_n, dm, v - rl_f_vuoti,
          b - rl_f_buttati, s - rl_f_saltati);
  rl_finestra_da(ora);
}


static void rl_aspetta_suono(const char *perche, unsigned long ora) {
  rl_perche = perche;
  rl_perche_us = ora;
}


static void rl_inizio_sessione(unsigned long ora) {
  rl_stato_visto = radio_mp3_stato();
  rl_vuoti_visti = 0;
  rl_risposte_viste = radio_mp3_risposte();
  rl_guasto_visto[0] = '\0';
  rl_aspetta_suono("dall'apertura", rl_apre_us != 0 ? rl_apre_us : ora);
  rl_sec_i = 0;
  rl_sec_campiona(ora);
  rl_finestra_da(ora);
}


static void rl_giro(unsigned long ora) {
  const int st = radio_mp3_stato();
  unsigned long q, c, b, s;
  unsigned v;

  rl_sec_campiona(ora);
  if (st == RADIO_MP3_SUONA) {
    const unsigned an = radio_mp3_nell_anello();
    if (an < rl_f_anello_min) {
      rl_f_anello_min = an;
    }
  }
  if (radio_mp3_risposte() != rl_risposte_viste) {
    rl_risposte_viste = radio_mp3_risposte();
    rl_riga("RISPOSTA %s", radio_mp3_risposta());
  }
  radio_mp3_conti(&q, &c, &v, &b, &s);
  if (v != rl_vuoti_visti) {
    unsigned long sec = 0, via_us = 0, vuoto_us = 0;
    unsigned via_anello = 0;
    const unsigned long kb = rl_kbps_ultimi(ora, &sec);
    radio_mp3_momenti(&via_us, &via_anello, &vuoto_us);
    if (vuoto_us == 0 || vuoto_us > ora) {
      vuoto_us = ora;
    }
    const unsigned long musica = vuoto_us > rl_suona_da ? vuoto_us - rl_suona_da : 0;
    const unsigned long senza = rl_ultimo_dato != 0 && vuoto_us > rl_ultimo_dato ? vuoto_us - rl_ultimo_dato : 0;
    rl_vuoti_visti = v;
    rl_riga("VUOTO n. %u: l'anello si e' vuotato dopo %lu.%lu s di musica; l'ultimo pezzo dalla rete %lu ms prima; la rete negli "
            "ultimi %lu s %lu kbps (la stazione %d kbps), il buco piu' lungo di questa finestra %lu ms, la pausa piu' lunga del "
            "compito %lu ms; silenzio finche' l'anello non ha %u KB", v, musica / 1000000UL, (musica / 100000UL) % 10UL,
            senza / 1000UL, sec, kb, radio_mp3_kbps(), rl_f_buco_max / 1000UL, rl_f_pausa_max / 1000UL,
            radio_mp3_soglia() / 1024u);
    rl_aspetta_suono("dopo il vuoto", vuoto_us);
  }
  if (st != rl_stato_visto) {
    if (st == RADIO_MP3_SUONA && rl_stato_visto == RADIO_MP3_PAUSA) {

      const unsigned an = radio_mp3_nell_anello();
      rl_riga("RIPRENDE SUBITO: l'anello ha %u KB = %lu.%lu s (la soglia %u KB)%s", an / 1024u, rl_decimi(an) / 10UL,
              rl_decimi(an) % 10UL, radio_mp3_soglia() / 1024u,
              radio_mp3_pausa_saltata() ? ", la musica piu' vecchia saltata (la meta' piu' nuova dell'anello)" : "");
      rl_suona_da = ora;
      rl_guasto_visto[0] = '\0';
    } else if (st == RADIO_MP3_SUONA) {

      unsigned long via_us = 0, vuoto_us = 0;
      unsigned an = 0;
      radio_mp3_momenti(&via_us, &an, &vuoto_us);
      if (via_us == 0 || via_us > ora || via_us < rl_perche_us) {
        via_us = ora;
        an = radio_mp3_nell_anello();
      }
      rl_riga("SUONA %s, %lu.%lu s dopo (anello %u KB = %lu.%lu s, la soglia %u KB; %d Hz, %d canali, %d kbps)", rl_perche,
              (via_us - rl_perche_us) / 1000000UL, ((via_us - rl_perche_us) / 100000UL) % 10UL, an / 1024u, rl_decimi(an) / 10UL,
              rl_decimi(an) % 10UL, radio_mp3_soglia() / 1024u, radio_mp3_hz(), radio_mp3_canali(), radio_mp3_kbps());
      rl_suona_da = via_us;
      rl_guasto_visto[0] = '\0';
    } else if (st == RADIO_MP3_PAUSA) {
      rl_riga("PAUSA (la musica che arriva resta nell'anello: alla ripresa suona subito)");
    } else if (rl_stato_visto == RADIO_MP3_PAUSA) {

      rl_riga("RIPRENDE: l'anello ha %u KB, suona a %u KB", radio_mp3_nell_anello() / 1024u, radio_mp3_soglia() / 1024u);
      rl_aspetta_suono("dopo la pausa", ora);
    }
    rl_stato_visto = st;
  }
  if (ora - rl_f_da >= RL_OGNI_US) {
    rl_finestra_fine(ora);
  }
}


static void rl_chiudi(unsigned long ora) {
  unsigned long q, c, b, s;
  unsigned v;

  if (!rl_aperta) {
    return;
  }
  rl_aperta = 0;
  radio_mp3_conti(&q, &c, &v, &b, &s);
  rl_riga("CHIUDE dopo %lu s: dalla rete %lu KB (in media %lu kbps), connessioni %u, cadute %u, vuoti %u, buttati %lu byte",
          (ora - rl_apre_us) / 1000000UL, (rl_byte_rete - rl_apre_byte) / 1024UL,
          rl_kbps(rl_byte_rete - rl_apre_byte, ora - rl_apre_us), rf_connessioni - rl_apre_connessioni,
          rf_cadute - rl_apre_cadute, v, b);
}

class RadioTask : public CTask {
public:
  RadioTask() : CTask(32 * 1024) { SetName("radio-sid"); }
  void Run() override;
};


class RadioInfoTask : public CTask {
public:
  RadioInfoTask() : CTask(32 * 1024) { SetName("radio-sid-info"); }
  void Run() override;
};

static RadioTask *rf_compito;
static RadioInfoTask *rf_info;



static volatile unsigned rf_fermo_gen;
static unsigned rf_abbandonati;
#define RF_ABBANDONATI_MAX 3

static void guasto(const char *testo) {
  snprintf(rf_guasto, sizeof(rf_guasto), "%s", testo);
  radio_mp3_metti_stato(RADIO_MP3_GUASTO);
  rl_guasto(testo);
}


static void attendi(unsigned ms, unsigned gen) {
  while (ms > 0 && gen == rf_gen) {
    unsigned k = ms > 100 ? 100 : ms;
    CScheduler::Get()->MsSleep(k);
    ms -= k;
  }
}









#define RF_NOMI_MAX 96
#define RF_NOME_VALE_US (30UL * 60UL * 1000000UL)
struct rf_nome {
  char nome[96];
  u8 ip[4];
  unsigned long quando;
};
static rf_nome rf_nomi[RF_NOMI_MAX];
static unsigned rf_nomi_prossimo;

static rf_nome *nome_tenuto(const char *nome) {
  for (unsigned i = 0; i < RF_NOMI_MAX; i++) {
    if (rf_nomi[i].nome[0] != '\0' && strcmp(rf_nomi[i].nome, nome) == 0) {
      return &rf_nomi[i];
    }
  }
  return nullptr;
}

static bool risolvi(CNetSubSystem *rete, const char *nome, CIPAddress *ip) {
  rf_nome *t = nome_tenuto(nome);
  int k;

  if (t != nullptr && t->quando != 0 && bmc_tempo_us() - t->quando < RF_NOME_VALE_US) {
    rf_dns_memoria++;
    ip->Set(t->ip);
    return true;
  }
  for (k = 0; k < 2; k++) {
    unsigned long da = bmc_tempo_us(), ms;
    bool ok;
    {
      CDNSClient dns(rete);
      rf_dns_chiesti++;
      ok = dns.Resolve(nome, ip);
    }
    ms = (bmc_tempo_us() - da) / 1000UL;
    if (ms > rf_dns_ms_max) {
      rf_dns_ms_max = ms;
    }
    if (ok) {
      if (t == nullptr && strlen(nome) < sizeof(t->nome)) {
        t = &rf_nomi[rf_nomi_prossimo++ % RF_NOMI_MAX];
        snprintf(t->nome, sizeof(t->nome), "%s", nome);
      }
      if (t != nullptr) {
        ip->CopyTo(t->ip);
        t->quando = bmc_tempo_us();
      }
      return true;
    }
  }
  rf_dns_no++;
  snprintf(rf_dns_ultimo_no, sizeof(rf_dns_ultimo_no), "%s", nome);
  if (t != nullptr) {
    rf_dns_vecchi++;
    ip->Set(t->ip);
    return true;
  }
  return false;
}


static void dimentica(const char *nome) {
  rf_nome *t = nome_tenuto(nome);

  if (t != nullptr) {
    t->quando = 0;
  }
}


static char rf_da_chiedere[RF_NOMI_MAX][96];
static volatile unsigned rf_da_chiedere_n, rf_chiesti_n;




















































































































































static int get_breve(const char *url, char *buf, unsigned max, const char **corpo) {



  CNetSubSystem *rete = ViceNetworkGetSubsystem();
  char ip[32], nome[128], perc[300], dom[600];
  int porta, n = 0, st = -4;

  *corpo = buf;
  buf[0] = '\0';
  if (rete == nullptr || !circle_get_network_ip_address(ip, sizeof(ip))) {
    return -1;
  }
  if (!radio_url_dividi(url, nome, sizeof(nome), &porta, perc, sizeof(perc))) {
    return -3;
  }
  CIPAddress indirizzo;
  if (!risolvi(rete, nome, &indirizzo)) {
    return -2;
  }
  CSocket s(rete, IPPROTO_TCP);
  if (s.Connect(indirizzo, (u16)porta) < 0) {
    rf_tcp_no++;
    dimentica(nome);
    return -3;
  }
  int l = snprintf(dom, sizeof(dom), "GET %s HTTP/1.0\r\nHost: %s\r\nUser-Agent: BMC64-NG\r\nAccept: application/json\r\n"
                   "Connection: close\r\n\r\n", perc, nome);
  if (l <= 0 || l >= (int)sizeof(dom) || s.Send(dom, (unsigned)l, 0) != l) {
    return -3;
  }
  unsigned long da = bmc_tempo_us();
  for (;;) {
    int k = s.Receive(buf + n, max - 1 - (unsigned)n, MSG_DONTWAIT);
    if (k > 0) {
      n += k;
      if ((unsigned)n >= max - 1) {
        break;
      }
      continue;
    }
    if (k < 0) {
      break;
    }
    if (bmc_tempo_us() - da > 6000000UL) {
      break;
    }
    CScheduler::Get()->MsSleep(10);
  }
  buf[n] = '\0';
  if (n > 12 && strncmp(buf, "HTTP/1.", 7) == 0) {
    st = atoi(buf + 9);
  }
  char *c = strstr(buf, "\r\n\r\n");
  *corpo = c != nullptr ? c + 4 : buf + n;
  return st;
}

static char rf_buf[16384];

static void prendi_np(void) {
  const char *corpo;
  char t[160], url[RF_URL_LUNGO];
  int d, p;
  const unsigned gen = rf_gen;

  if (rf_np[0] == '\0') {
    return;
  }
  snprintf(url, sizeof(url), "%s", rf_np);
  int st = get_breve(url, rf_buf, sizeof(rf_buf), &corpo);
  rf_np_fatti++;
  if (gen != rf_gen) {
    return;
  }
  if (st == 200 && radio_np_leggi(corpo, t, sizeof(t), &d, &p)) {
    snprintf(rf_np_testo, sizeof(rf_np_testo), "%s", t);
    rf_np_durata = d;
    rf_np_passati = p;
    rf_np_quando = bmc_tempo_us();
  }
}


static unsigned meteo_gen_vista = ~0u;
static int meteo_luogo;
static long meteo_lat, meteo_lon;
static unsigned long meteo_ultimo, meteo_attesa = 0;

static void prendi_meteo(void) {
  char url[400], perc[300], citta[64], nome[48];
  const char *corpo;
  int dec;

  if (meteo_gen_vista != rf_citta_gen) {
    meteo_gen_vista = rf_citta_gen;
    meteo_luogo = 0;
    rf_meteo_ok = 0;
    rf_meteo_guasto[0] = '\0';
    meteo_ultimo = 0;
    meteo_attesa = 0;
  }
  snprintf(citta, sizeof(citta), "%s", rf_citta);
  if (citta[0] == '\0') {
    return;
  }
  if (meteo_ultimo != 0 && bmc_tempo_us() - meteo_ultimo < meteo_attesa) {
    return;
  }
  meteo_ultimo = bmc_tempo_us();
  meteo_attesa = RF_METEO_RIPROVA_US;
  if (!meteo_luogo) {
    if (!radio_meteo_domanda_citta(citta, perc, sizeof(perc))) {
      snprintf(rf_meteo_guasto, sizeof(rf_meteo_guasto), "CITY?");
      return;
    }
    snprintf(url, sizeof(url), "http://geocoding-api.open-meteo.com%s", perc);
    int st = get_breve(url, rf_buf, sizeof(rf_buf), &corpo);
    if (st != 200) {
      snprintf(rf_meteo_guasto, sizeof(rf_meteo_guasto), "WEATHER %d", st);
      if (st == -1) {
        meteo_attesa = RF_METEO_SENZA_RETE_US;
      }
      return;
    }
    if (!radio_meteo_leggi_citta(corpo, citta, &meteo_lat, &meteo_lon, nome, sizeof(nome))) {
      snprintf(rf_meteo_guasto, sizeof(rf_meteo_guasto), "CITY NOT FOUND");
      meteo_attesa = RF_METEO_CITTA_NO_US;
      return;
    }
    meteo_luogo = 1;
  }
  radio_meteo_domanda_tempo(meteo_lat, meteo_lon, perc, sizeof(perc));
  snprintf(url, sizeof(url), "http://api.open-meteo.com%s", perc);
  int st = get_breve(url, rf_buf, sizeof(rf_buf), &corpo);
  if (st == -1) {
    snprintf(rf_meteo_guasto, sizeof(rf_meteo_guasto), "WEATHER %d", st);
    meteo_attesa = RF_METEO_SENZA_RETE_US;
    return;
  }
  rf_meteo_fatti++;
  if (st == 200 && radio_meteo_leggi_tempo(corpo, &dec)) {
    rf_meteo_decimi = dec;
    rf_meteo_ok = 1;
    rf_meteo_guasto[0] = '\0';
    meteo_attesa = RF_METEO_OGNI_US;
  } else {
    snprintf(rf_meteo_guasto, sizeof(rf_meteo_guasto), "WEATHER %d", st);
  }
}































static void sessione(void) {
  const unsigned gen = rf_gen;
  char url[RF_URL_LUNGO];
  static u8 buf[4096];
  int k = 0, rimandi = 0, falliti = 0;

  int tentativi = 0;

  radio_mp3_azzera();
  rf_np_testo[0] = '\0';
  rf_np_durata = rf_np_passati = -1;
  rf_guasto[0] = '\0';
  rf_sessione_da = bmc_tempo_us();
  rl_inizio_sessione(rf_sessione_da);
  snprintf(url, sizeof(url), "%s", rf_url[0]);
  rf_url_ora = 0;
  while (gen == rf_gen) {
    CNetSubSystem *rete = ViceNetworkGetSubsystem();
    char ip[32], nome[128], perc[RF_URL_LUNGO], dom[RF_URL_LUNGO + 400];
    int porta, esito = -1;
    unsigned long t0;







    if (rete == nullptr || !circle_get_network_ip_address(ip, sizeof(ip))) {
      guasto("NO NETWORK: SEE THE NETWORK MENU");
      attendi(1000, gen);
      continue;
    }
    if (falliti >= 2 && rf_n_url > 0) {
      k = (k + 1) % rf_n_url;
      rf_url_ora = k;
      snprintf(url, sizeof(url), "%s", rf_url[k]);
      falliti = 0;
      rimandi = 0;
    }
    if (!radio_url_dividi(url, nome, sizeof(nome), &porta, perc, sizeof(perc))) {
      guasto("BAD STATION ADDRESS");
      falliti = 2;
      attendi(2000, gen);
      continue;
    }
    radio_mp3_metti_stato(RADIO_MP3_COLLEGA);

    if (tentativi++ > 0) {
      rl_aspetta_suono("dopo la ricollegata", bmc_tempo_us());
    }
    rl_riga("COLLEGA %s porta %d %s (indirizzo %d di %d, tentativo %d; il Raspberry ha l'IP %s)", nome, porta, perc, k + 1,
            rf_n_url, tentativi, ip);
    CIPAddress indirizzo;
    t0 = bmc_tempo_us();
    if (!risolvi(rete, nome, &indirizzo)) {
      rl_riga("NOME %s non trovato (%lu ms)", nome, (bmc_tempo_us() - t0) / 1000UL);
      guasto("STATION NAME NOT FOUND");
      falliti++;
      attendi(3000, gen);
      continue;
    }
    {
      u8 a[4];
      indirizzo.CopyTo(a);
      rl_riga("NOME %s: %u.%u.%u.%u (%lu ms)", nome, a[0], a[1], a[2], a[3], (bmc_tempo_us() - t0) / 1000UL);
    }
    if (gen != rf_gen) {
      break;
    }
    {
      CSocket s(rete, IPPROTO_TCP);
      t0 = bmc_tempo_us();
      rf_fermo_gen = gen;
      const int collegata = s.Connect(indirizzo, (u16)porta);
      if (rf_fermo_gen == gen) {
        rf_fermo_gen = 0;
      }
      if (gen != rf_gen) {
        return;
      }
      if (collegata < 0) {
        rl_riga("TCP non collegato (%lu ms)", (bmc_tempo_us() - t0) / 1000UL);
        rf_tcp_no++;
        dimentica(nome);
        guasto("NO CONNECTION TO THE STATION");
        falliti++;
        attendi(3000, gen);
        continue;
      }
      rl_riga("TCP collegato (%lu ms)", (bmc_tempo_us() - t0) / 1000UL);
      int l = snprintf(dom, sizeof(dom), "GET %s HTTP/1.0\r\nHost: %s\r\nUser-Agent: BMC64-NG\r\nIcy-MetaData: 1\r\n"
                       "Accept: */*\r\nConnection: close\r\n\r\n", perc, nome);
      if (l <= 0 || l >= (int)sizeof(dom) || s.Send(dom, (unsigned)l, 0) != l) {
        rl_riga("DOMANDA non mandata");
        guasto("THE STATION DOES NOT ANSWER");
        falliti++;
        attendi(2000, gen);
        continue;
      }
      radio_mp3_nuova_risposta();
      rf_connessioni++;
      CLogger::Get()->Write(DaRadio, LogNotice, "%s:%d%s", nome, porta, perc);
      unsigned long ultimo_dato = bmc_tempo_us(), ultimo_giro = 0;
      const unsigned long domanda_us = ultimo_dato, byte_da = rl_byte_rete;
      bool primo = true;
      for (;;) {
        if (gen != rf_gen) {
          return;
        }


        unsigned long ora_us = bmc_tempo_us();
        if (ultimo_giro != 0 && ora_us - ultimo_giro > rf_pausa_max_us) {
          rf_pausa_max_us = ora_us - ultimo_giro;
        }
        if (ultimo_giro != 0 && ora_us - ultimo_giro > rl_f_pausa_max) {
          rl_f_pausa_max = ora_us - ultimo_giro;
        }
        ultimo_giro = ora_us;
        rf_giri++;
        unsigned letture = 0;
        bool fuori = false;
        int n = 0;
        while (letture < RF_LETTURE_GIRO) {
          n = s.Receive(buf, sizeof(buf), MSG_DONTWAIT);
          if (n <= 0) {
            break;
          }
          letture++;

          const unsigned long adesso = bmc_tempo_us();
          if (primo) {
            primo = false;
            rl_riga("PRIMI BYTE %lu ms dopo la domanda", (adesso - domanda_us) / 1000UL);
          } else if (adesso - ultimo_dato > rl_f_buco_max) {
            rl_f_buco_max = adesso - ultimo_dato;
          }
          rl_byte_rete += (unsigned long)n;
          rl_f_letture++;
          rl_ultimo_dato = adesso;
          int r = radio_mp3_ricevuti(buf, (unsigned)n);
          ultimo_dato = adesso;
          if (r == 1) {
            esito = 1;
            fuori = true;
            break;
          }
          if (r < 0) {
            snprintf(rf_guasto, sizeof(rf_guasto), "%s", radio_mp3_guasto());
            rl_guasto(rf_guasto);
            esito = -1;
            fuori = true;
            break;
          }
          falliti = 0;
          rimandi = 0;
        }
        if (letture > rf_letture_max) {
          rf_letture_max = letture;
        }
        rl_giro(bmc_tempo_us());
        if (fuori) {
          break;
        }
        if (letture > 0) {
          CScheduler::Get()->Yield();
          continue;
        }
        if (n < 0) {
          rf_cadute++;
          rl_riga("CADUTA: la stazione ha chiuso il flusso dopo %lu s (%lu KB da questa connessione)",
                  (bmc_tempo_us() - domanda_us) / 1000000UL, (rl_byte_rete - byte_da) / 1024UL);
          guasto("STATION CLOSED THE STREAM");
          break;
        }
        if (bmc_tempo_us() - ultimo_dato > RF_FERMO_US) {
          rf_cadute++;
          rl_riga("CADUTA: niente dalla stazione da %lu s (%lu KB da questa connessione)",
                  (bmc_tempo_us() - ultimo_dato) / 1000000UL, (rl_byte_rete - byte_da) / 1024UL);
          guasto("THE STREAM STOPPED");
          break;
        }
        CScheduler::Get()->MsSleep(5);
      }
    }
    if (esito == 1) {
      if (++rimandi > 3) {
        rl_riga("RIMANDI: troppi (piu' di 3)");
        guasto("TOO MANY REDIRECTS");
        falliti = 2;
        attendi(2000, gen);
        continue;
      }
      {
        char nuovo[RF_URL_LUNGO];
        if (!radio_url_unisci(url, radio_mp3_rimando(), nuovo, sizeof(nuovo))) {
          rl_riga("RIMANDO a %.300s: non si puo' seguire", radio_mp3_rimando());
          guasto(strncmp(radio_mp3_rimando(), "https:", 6) == 0 ?"HTTPS STATION: CANNOT PLAY" : "BAD STATION ADDRESS");
          falliti = 2;
          attendi(2000, gen);
          continue;
        }
        snprintf(url, sizeof(url), "%s", nuovo);
      }
      rl_riga("RIMANDO a %.300s", url);
      continue;
    }
    falliti++;
    attendi(2000, gen);
  }
}

void RadioTask::Run() {
  for (;;) {
    if (rf_compito != this) {
      rf_abbandonati--;
      return;
    }
    if (rf_aperto) {
      sessione();
      continue;
    }
    CScheduler::Get()->MsSleep(200);
  }
}




void RadioInfoTask::Run() {
  unsigned long ultimo_np = 0;
  unsigned np_gen = ~0u;

  for (;;) {
    const unsigned g = rf_gen;
    if (rf_aperto && rf_np[0] != '\0') {
      if (np_gen != g) {
        np_gen = g;
        ultimo_np = 0;
      }
      if (ultimo_np == 0 || bmc_tempo_us() - ultimo_np > RF_NP_OGNI_US ||
          (rf_np_durata > 0 && rf_np_passati >= 0 &&
           bmc_tempo_us() - rf_np_quando > (unsigned long)(rf_np_durata - rf_np_passati + 2) * 1000000UL)) {
        ultimo_np = bmc_tempo_us();
        prendi_np();
      }
    }
    prendi_meteo();
    if (rf_chiesti_n < rf_da_chiedere_n) {
      CNetSubSystem *rete = ViceNetworkGetSubsystem();
      char ip[32];
      if (rete != nullptr && circle_get_network_ip_address(ip, sizeof(ip))) {
        CIPAddress indirizzo;
        char nome[96];
        snprintf(nome, sizeof(nome), "%s", rf_da_chiedere[rf_chiesti_n]);
        rf_chiesti_n++;
        if (nome_tenuto(nome) == nullptr) {
          risolvi(rete, nome, &indirizzo);
        }
      }
    }
    CScheduler::Get()->MsSleep(200);
  }
}

static void avvia_compito(void) {
  if (rf_compito == nullptr) {
    rf_compito = new RadioTask;
  }
  if (rf_info == nullptr) {
    rf_info = new RadioInfoTask;
  }
}



extern "C" void radio_flusso_nomi(const char *const *url, int n) {
  int i;

  for (i = 0; i < n && rf_da_chiedere_n < RF_NOMI_MAX; i++) {
    char nome[128], perc[300];
    int porta;
    unsigned j;
    bool gia = false;

    if (url[i] == nullptr || !radio_url_dividi(url[i], nome, sizeof(nome), &porta, perc, sizeof(perc)) ||
        strlen(nome) >= sizeof(rf_da_chiedere[0])) {
      continue;
    }
    for (j = 0; j < rf_da_chiedere_n; j++) {
      if (strcmp(rf_da_chiedere[j], nome) == 0) {
        gia = true;
      }
    }
    if (!gia) {
      snprintf(rf_da_chiedere[rf_da_chiedere_n], sizeof(rf_da_chiedere[0]), "%s", nome);
      rf_da_chiedere_n++;
    }
  }
  avvia_compito();
}

extern "C" int radio_flusso_c_e(void) {
  return 1;
}

extern "C" void radio_flusso_apri(const char *const *url, int n, const char *np) {
  int i;

  if (n > RF_URL_MAX) {
    n = RF_URL_MAX;
  }
  for (i = 0; i < n; i++) {
    snprintf(rf_url[i], sizeof(rf_url[i]), "%s", url[i]);
  }
  rf_n_url = n;
  snprintf(rf_np, sizeof(rf_np), "%s", np != nullptr ? np : "");
  rl_chiudi(bmc_tempo_us());
  radio_mp3_azzera();
  rf_np_testo[0] = '\0';
  rf_guasto[0] = '\0';
  rf_gen++;
  rf_aperto = n > 0;
  if (rf_aperto) {

    if (rf_fermo_gen != 0 && rf_abbandonati < RF_ABBANDONATI_MAX) {
      rf_fermo_gen = 0;
      rf_abbandonati++;
      rf_compito = nullptr;
    }
    radio_mp3_metti_stato(RADIO_MP3_COLLEGA);

    rl_apre_us = bmc_tempo_us();
    rl_apre_byte = rl_byte_rete;
    rl_apre_connessioni = rf_connessioni;
    rl_apre_cadute = rf_cadute;
    rl_aperta = 1;
    rl_riga("APRE %s (%d indirizzi)", rf_url[0], n);
  }
  avvia_compito();
}

extern "C" void radio_flusso_chiudi(void) {
  rl_chiudi(bmc_tempo_us());
  rf_aperto = 0;
  rf_gen++;
  radio_mp3_azzera();
  rf_np_testo[0] = '\0';
  rf_guasto[0] = '\0';
}




extern "C" void radio_flusso_stazione(int i, int n, const char *nome, const char *tipo) {
  const unsigned long ora = bmc_tempo_us();

  rl_chiudi(ora);
  if (rl_scritto_quando == 0 || ora - rl_scritto_quando >= RL_SCRIVI_US) {
    rl_scrivi("al cambio di stazione");
  }
  rl_riga("STAZIONE %d di %d: %s (%s)", i, n, nome != nullptr ? nome : "", tipo != nullptr ? tipo : "");
}


extern "C" void bmc_radio_menu_aperto(void) {
  if (rl_scritti == 0) {
    return;
  }
  rl_riga("MENU aperto: il suono si ferma finche' resta aperto");
  rl_scrivi("all'apertura del menu");
}

extern "C" void radio_flusso_pausa(int si) {
  radio_mp3_pausa(si);
}

extern "C" int radio_flusso_stato(void) {
  return rf_aperto ? radio_mp3_stato() : RADIO_MP3_FERMO;
}

extern "C" const char *radio_flusso_guasto(void) {
  return rf_guasto;
}

extern "C" int radio_flusso_kbps(void) {
  return radio_mp3_kbps();
}



extern "C" int radio_flusso_titolo(char *t, unsigned n, int *secondi) {
  const char *icy = radio_mp3_titolo_icy();

  if (secondi != nullptr) {
    *secondi = -1;
  }
  if (n == 0) {
    return 0;
  }
  if (icy[0] != '\0') {
    snprintf(t, n, "%s", icy);
    return 1;
  }
  if (rf_np_testo[0] != '\0') {
    snprintf(t, n, "%s", rf_np_testo);
    if (secondi != nullptr && rf_np_passati >= 0) {
      *secondi = rf_np_passati + (int)((bmc_tempo_us() - rf_np_quando) / 1000000UL);
      if (rf_np_durata > 0 && *secondi > rf_np_durata) {
        *secondi = rf_np_durata;
      }
    }
    return 1;
  }
  t[0] = '\0';
  return 0;
}

extern "C" void radio_flusso_picchi(int *sx, int *dx) {
  radio_mp3_picchi(sx, dx);
}

extern "C" void radio_flusso_citta(const char *citta) {
  if (citta == nullptr) {
    citta = "";
  }
  if (strcmp(citta, rf_citta) != 0) {
    snprintf(rf_citta, sizeof(rf_citta), "%s", citta);
    rf_citta_gen++;
    rf_meteo_ok = 0;
  }
  if (rf_citta[0] != '\0') {
    avvia_compito();
  }
}

extern "C" int radio_flusso_meteo(int *decimi, char *nome, unsigned n) {
  if (nome != nullptr && n > 0) {
    snprintf(nome, n, "%s", rf_meteo_ok ? rf_citta : rf_meteo_guasto);
  }
  if (!rf_meteo_ok) {
    return 0;
  }
  *decimi = rf_meteo_decimi;
  return 1;
}


extern "C" void radio_flusso_meteo_diag(FILE *fp) {
  if (fp == nullptr) {
    return;
  }
  fprintf(fp, "   temperatura       citta' '%s': %s %d decimi %s (%u volte), ogni %lu s\n", rf_citta, rf_meteo_ok ? "si'" : "no",
          rf_meteo_decimi, rf_meteo_guasto, rf_meteo_fatti, (unsigned long)(RF_METEO_OGNI_US / 1000000UL));
}




extern "C" int radio_flusso_riempi(int16_t *pbuf, unsigned nr, int canali, unsigned frequenza) {
  if (!rf_aperto) {
    return 0;
  }
  radio_mp3_riempi(pbuf, nr, canali, (int)frequenza);
  return 1;
}

extern "C" void radio_flusso_diag(FILE *fp) {
  unsigned long q, c, b, s;
  unsigned v;

  radio_mp3_conti(&q, &c, &v, &b, &s);
  fprintf(fp, "   flusso            %s (indirizzo %d di %d), stato %d %s\n", rf_aperto ? rf_url[rf_url_ora] : "chiuso",
          rf_url_ora + 1, rf_n_url, radio_flusso_stato(), rf_guasto);
  fprintf(fp, "   MP3               %d kbps, %d Hz, %d canali, nome '%s', guadagno %d/256\n", radio_mp3_kbps(), radio_mp3_hz(),
          radio_mp3_canali(), radio_mp3_nome_icy(), radio_mp3_guadagno());
  fprintf(fp, "   conti             quadri %lu, campioni %lu, vuoti %u, buttati %lu, saltati %lu, anello %u byte\n", q, c, v, b,
          s, radio_mp3_nell_anello());
  fprintf(fp, "   rete              connessioni %u, cadute %u, nomi non trovati %u, connessioni rifiutate %u\n", rf_connessioni,
          rf_cadute, rf_dns_no, rf_tcp_no);



  unsigned long ms = rf_aperto && rf_sessione_da != 0 ? (bmc_tempo_us() - rf_sessione_da) / 1000UL : 0;
  unsigned long arrivati = (unsigned long)radio_mp3_scritti() + b;
  fprintf(fp, "   rete del flusso   %lu kbps in %lu s (%lu byte di musica), la stazione %d kbps, soglia %u byte, giri %u, pausa "
          "piu' lunga fra due giri %lu ms, letture in un giro al massimo %u di %u\n", ms > 0 ? arrivati * 8UL / ms : 0UL,
          ms / 1000UL, arrivati, radio_mp3_kbps(), radio_mp3_soglia(), rf_giri, rf_pausa_max_us / 1000UL, rf_letture_max,
          (unsigned)RF_LETTURE_GIRO);


  fprintf(fp, "   nomi              chiesti %u, tenuti %u, vecchi %u, la domanda piu' lunga %lu ms, l'ultimo non trovato '%s', "
          "da chiedere prima %u (chiesti %u)\n", rf_dns_chiesti, rf_dns_memoria, rf_dns_vecchi, rf_dns_ms_max, rf_dns_ultimo_no,
          rf_da_chiedere_n, rf_chiesti_n);
  fprintf(fp, "   titolo            ICY '%s', now playing '%s' (%u volte)\n", radio_mp3_titolo_icy(), rf_np_testo, rf_np_fatti);
  fprintf(fp, "   temperatura       citta' '%s': %s %d decimi %s (%u volte)\n", rf_citta, rf_meteo_ok ? "si'" : "no",
          rf_meteo_decimi, rf_meteo_guasto, rf_meteo_fatti);
}
