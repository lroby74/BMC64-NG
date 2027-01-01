











































#include "radio_sid.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "circle.h"
#include "emux_api.h"
#include "hvsc.h"
#include "radio_json.h"
#include "radio_mp3.h"
#include "ui.h"

int cmdline_cifra(const char *chiave);
int circle_https_get(const char *host, const char *percorso, char *dati, unsigned *lunghezza);



__attribute__((weak)) int radio_flusso_c_e(void) { return 0; }
__attribute__((weak)) void radio_flusso_apri(const char *const *url, int n, const char *np) { (void)url; (void)n; (void)np; }
__attribute__((weak)) void radio_flusso_chiudi(void) {}
__attribute__((weak)) void radio_flusso_pausa(int si) { (void)si; }
__attribute__((weak)) int radio_flusso_stato(void) { return RADIO_MP3_FERMO; }
__attribute__((weak)) const char *radio_flusso_guasto(void) { return ""; }
__attribute__((weak)) int radio_flusso_kbps(void) { return 0; }
__attribute__((weak)) int radio_flusso_titolo(char *t, unsigned n, int *secondi) {
  if (n > 0) {
    t[0] = '\0';
  }
  if (secondi != NULL) {
    *secondi = -1;
  }
  return 0;
}
__attribute__((weak)) void radio_flusso_picchi(int *sx, int *dx) { *sx = 0; *dx = 0; }
__attribute__((weak)) void radio_flusso_citta(const char *citta) { (void)citta; }
__attribute__((weak)) int radio_flusso_meteo(int *decimi, char *nome, unsigned n) {
  (void)decimi;
  if (n > 0) {
    nome[0] = '\0';
  }
  return 0;
}
__attribute__((weak)) void radio_flusso_diag(FILE *fp) { (void)fp; }
__attribute__((weak)) void radio_flusso_meteo_diag(FILE *fp) { (void)fp; }

__attribute__((weak)) void radio_flusso_nomi(const char *const *url, int n) { (void)url; (void)n; }

__attribute__((weak)) void radio_flusso_stazione(int i, int n, const char *nome, const char *tipo) {
  (void)i;
  (void)n;
  (void)nome;
  (void)tipo;
}

extern int sid_lettore_stereo __attribute__((weak));
extern void emux_sid_uscita_come_i_chip(void) __attribute__((weak));




#define RADIO_MAX 88
#define RADIO_URL 4
#define DEEPSID_SITO "deepsid.chordian.net"
#define DEEPSID_A_CASO "/php/radio_random_file.php"

struct stazione {
  char nome[40];
  int tipo;
  char url[RADIO_URL][320];
  int n_url;
  char np[160];
};

static const struct {
  const char *nome;
  int tipo;
  const char *url[RADIO_URL];
  const char *np;
} di_serie[] = {

  {"THE SID STATION", RADIO_TIPO_MP3,
   {"http://c64radio.com/listen/the_sid_station/radio.mp3", "http://stream.dosradio.com/listen/the_sid_station/radio.mp3"},
   "http://c64radio.com/api/nowplaying/the_sid_station"},
  {"DEEPSID INFINITY RADIO", RADIO_TIPO_DEEPSID, {NULL}, NULL},
  {"SLAY RADIO", RADIO_TIPO_MP3,
   {"http://relay1.slayradio.org:8000/", "http://relay3.slayradio.org:8000/", "http://relay4.slayradio.org:8000/"}, NULL},
  {"NECTARINE DEMOSCENE RADIO", RADIO_TIPO_MP3,
   {"http://nectarine.from-de.com/necta192", "http://necta.burn.net:8000/nectarine"}, NULL},
  {"SCENESAT RADIO", RADIO_TIPO_MP3, {"http://streams.scenesat.com/main/hq.mp3"}, NULL},

  {"CVGM.NET", RADIO_TIPO_MP3, {"http://slacker.cvgm.net/cvgm192"}, NULL},
  {"CGM UK DEMOSCENE RADIO", RADIO_TIPO_MP3, {"http://www.lmp.d2g.com:8040/"}, NULL},
  {"MODFM", RADIO_TIPO_MP3, {"http://radio.modules.pl:8500/"}, NULL},
  {"KAAOSRADIO CHIPTUNE", RADIO_TIPO_MP3, {"http://stream.kaaosradio.fi:8000/chip"}, NULL},
  {"RADIO PARALAX", RADIO_TIPO_MP3, {"http://radio-paralax.de:8000/"}, NULL},

  {"HVSC: GAMES", RADIO_TIPO_HVSC, {"/GAMES/"}, NULL},
  {"HVSC: DEMOS", RADIO_TIPO_HVSC, {"/DEMOS/"}, NULL},
  {"HVSC: ROB HUBBARD", RADIO_TIPO_HVSC, {"/MUSICIANS/H/Hubbard_Rob/"}, NULL},
  {"HVSC: MARTIN GALWAY", RADIO_TIPO_HVSC, {"/MUSICIANS/G/Galway_Martin/"}, NULL},
  {"HVSC: BEN DAGLISH", RADIO_TIPO_HVSC, {"/MUSICIANS/D/Daglish_Ben/"}, NULL},
  {"HVSC: DAVID WHITTAKER", RADIO_TIPO_HVSC, {"/MUSICIANS/W/Whittaker_David/"}, NULL},
  {"HVSC: CHRIS HUELSBECK", RADIO_TIPO_HVSC, {"/MUSICIANS/H/Huelsbeck_Chris/"}, NULL},
  {"HVSC: TIM FOLLIN", RADIO_TIPO_HVSC, {"/MUSICIANS/F/Follin_Tim/"}, NULL},
  {"HVSC: JEROEN TEL", RADIO_TIPO_HVSC, {"/MUSICIANS/T/Tel_Jeroen/"}, NULL},
  {"HVSC: MATT GRAY", RADIO_TIPO_HVSC, {"/MUSICIANS/G/Gray_Matt/"}, NULL},
  {"HVSC: JONATHAN DUNN", RADIO_TIPO_HVSC, {"/MUSICIANS/D/Dunn_Jonathan/"}, NULL},
  {"HVSC: REYN OUWEHAND", RADIO_TIPO_HVSC, {"/MUSICIANS/O/Ouwehand_Reyn/"}, NULL},
  {"HVSC: LAXITY", RADIO_TIPO_HVSC, {"/MUSICIANS/L/Laxity/"}, NULL},
  {"HVSC: JCH", RADIO_TIPO_HVSC, {"/MUSICIANS/J/JCH/"}, NULL},
};







static const char *const capitali[] = {
    "Abu Dhabi, AE", "Abuja, NG", "Accra, GH", "Addis Ababa, ET", "Algiers, DZ", "Amman, JO", "Amsterdam, NL",
    "Andorra la Vella, AD", "Ankara, TR", "Antananarivo, MG", "Apia, WS", "Ashgabat, TM", "Asmara, ER", "Astana, KZ",
    "Asuncion, PY", "Athens, GR", "Baghdad, IQ", "Baku, AZ", "Bamako, ML", "Bandar Seri Begawan, BN", "Bangkok, TH",
    "Bangui, CF", "Banjul, GM", "Basseterre, KN", "Beijing, CN", "Beirut, LB", "Belgrade, RS", "Belmopan, BZ", "Berlin, DE",
    "Bern, CH", "Bishkek, KG", "Bissau, GW", "Bogota, CO", "Brasilia, BR", "Bratislava, SK", "Brazzaville, CG",
    "Bridgetown, BB", "Brussels, BE", "Bucharest, RO", "Budapest, HU", "Buenos Aires, AR", "Cairo, EG", "Canberra, AU",
    "Caracas, VE", "Castries, LC", "Chisinau, MD", "Colombo, LK", "Conakry, GN", "Copenhagen, DK", "Dakar, SN", "Damascus, SY",
    "Dhaka, BD", "Dili, TL", "Djibouti, DJ", "Dodoma, TZ", "Doha, QA", "Dublin, IE", "Dushanbe, TJ", "Freetown, SL",
    "Funafuti, TV", "Gaborone, BW", "Georgetown, GY", "Gitega, BI", "Guatemala City, GT", "Hanoi, VN", "Harare, ZW",
    "Havana, CU", "Helsinki, FI", "Honiara, SB", "Islamabad, PK", "Jakarta, ID", "Jerusalem, IL", "Juba, SS", "Kabul, AF",
    "Kampala, UG", "Kathmandu, NP", "Khartoum, SD", "Kigali, RW", "Kingston, JM", "Kingstown, VC", "Kinshasa, CD",
    "Kuala Lumpur, MY", "Kuwait City, KW", "Kyiv, UA", "Libreville, GA", "Lilongwe, MW", "Lima, PE", "Lisbon, PT",
    "Ljubljana, SI", "Lome, TG", "London, GB", "Luanda, AO", "Lusaka, ZM", "Luxembourg, LU", "Madrid, ES", "Majuro, MH",
    "Malabo, GQ", "Male, MV", "Managua, NI", "Manama, BH", "Manila, PH", "Maputo, MZ", "Maseru, LS", "Mbabane, SZ",
    "Mexico City, MX", "Minsk, BY", "Mogadishu, SO", "Monaco, MC", "Monrovia, LR", "Montevideo, UY", "Moroni, KM", "Moscow, RU",
    "Muscat, OM", "N'Djamena, TD", "Nairobi, KE", "Nassau, BS", "Nay Pyi Taw, MM", "New Delhi, IN", "Ngerulmud, PW",
    "Niamey, NE", "Nicosia, CY", "Nouakchott, MR", "Nuku'alofa, TO", "Oslo, NO", "Ottawa, CA", "Ouagadougou, BF", "Palikir, FM",
    "Panama City, PA", "Paramaribo, SR", "Paris, FR", "Phnom Penh, KH", "Podgorica, ME", "Port Louis, MU", "Port Moresby, PG",
    "Port of Spain, TT", "Port Vila, VU", "Port-au-Prince, HT", "Porto-Novo, BJ", "Prague, CZ", "Praia, CV", "Pretoria, ZA",
    "Pyongyang, KP", "Quito, EC", "Rabat, MA", "Reykjavik, IS", "Riga, LV", "Riyadh, SA", "Rome, IT", "Roseau, DM",
    "Saint George's, GD", "Saint John's, AG", "San Jose, CR", "San Marino, SM", "San Salvador, SV", "Sanaa, YE", "Santiago, CL",
    "Santo Domingo, DO", "Sao Tome, ST", "Sarajevo, BA", "Seoul, KR", "Singapore, SG", "Skopje, MK", "Sofia, BG",
    "Stockholm, SE", "Sucre, BO", "Suva, FJ", "Tallinn, EE", "Tarawa, KI", "Tashkent, UZ", "Tbilisi, GE", "Tegucigalpa, HN",
    "Tehran, IR", "Thimphu, BT", "Tirana, AL", "Tokyo, JP", "Tripoli, LY", "Tunis, TN", "Ulan Bator, MN", "Vaduz, LI",
    "Valletta, MT", "Vatican City, VA", "Victoria, SC", "Vienna, AT", "Vientiane, LA", "Vilnius, LT", "Warsaw, PL",
    "Washington, US", "Wellington, NZ", "Windhoek, NA", "Yamoussoukro, CI", "Yaounde, CM", "Yaren, NR", "Yerevan, AM",
    "Zagreb, HR",
};

static struct stazione stazioni[RADIO_MAX];
static int n_stazioni;
static int ora;
static int ora_diag = -1;
static int avviata;
static int attiva = -1;
static unsigned versione = 1;
static char citta[64];
static int citta_data;
static void nomi_da_chiedere(void);


#define DS_FERMO 0
#define DS_CHIEDI 1
#define DS_CHIEDI_ORA 2
#define DS_CARICA 3
#define DS_SUONA 4
#define DS_ASPETTA 5
static int ds_stato;
static int ds_tentativi;
static unsigned long ds_da;
static char ds_percorso[400];
static int ds_brano;
static int ds_durate[64];
static int ds_n_durate;
static char ds_guasto[48];
static unsigned ds_brani, ds_domande, ds_guasti;









#define PR_VUOTO 0
#define PR_IN_CORSO 1
#define PR_PRONTO 2
#define PR_GUASTO 3
struct radio_prossimo {
  int stazione;
  char percorso[400];
  int brano;
  volatile int stato;
  unsigned long da;
};
static struct radio_prossimo pr[3];
static struct radio_prossimo pr_ds;
static int pr_fatte;
static int pr_spento;
extern void sid_preload_radio(const char *const *percorsi, int n) __attribute__((weak));
extern int sid_preload_lavoro(int (*f)(void *), void *arg) __attribute__((weak));


static char titolo_visto[160];
static char stato_visto[64];
static char meteo_visto[48];

unsigned long bmc_tempo_us(void);

static unsigned long adesso_us(void) {
  return bmc_tempo_us();
}

static void testo(char *d, unsigned n, const char *s) {
  if (n > 0) {
    snprintf(d, n, "%s", s != NULL ? s : "");
  }
}

static void metti(int k, const char *nome, int tipo, const char *const *url, int n_url, const char *np) {
  struct stazione *s = &stazioni[k];
  int i;

  testo(s->nome, sizeof(s->nome), nome);
  s->tipo = tipo;
  s->n_url = 0;
  for (i = 0; i < n_url && i < RADIO_URL; i++) {
    if (url[i] != NULL && strlen(url[i]) >= sizeof(s->url[0])) {
      printf("[RADIO] %s: un indirizzo di %u caratteri non ci sta (al piu' %u)\n", s->nome, (unsigned)strlen(url[i]), (unsigned)sizeof(s->url[0]) - 1);
      continue;
    }
    if (url[i] != NULL && url[i][0] != '\0') {
      testo(s->url[s->n_url++], sizeof(s->url[0]), url[i]);
    }
  }
  testo(s->np, sizeof(s->np), np);
}


static void leggi_file_stazioni(void) {
  char riga[600];
  FILE *fp = fopen("/radio-sid.txt", "r");

  if (fp == NULL) {
    return;
  }
  while (n_stazioni < RADIO_MAX && fgets(riga, sizeof(riga), fp) != NULL) {
    const char *url[RADIO_URL];
    char nome_h[128], perc[300];
    char *campo[1 + RADIO_URL];
    int nc = 0, porta, nu = 0, i;
    char *p = riga, *e;
    const char *hvsc_cartella = NULL;

    e = riga + strlen(riga);
    while (e > riga && (e[-1] == '\n' || e[-1] == '\r' || e[-1] == ' ')) {
      *--e = '\0';
    }
    while (*p == ' ' || *p == '\t') {
      p++;
    }
    if (*p == '\0' || *p == '#') {
      continue;
    }
    while (nc < 1 + RADIO_URL) {
      campo[nc++] = p;
      p = strchr(p, '|');
      if (p == NULL) {
        break;
      }
      *p++ = '\0';
    }
    for (i = 1; i < nc; i++) {
      while (*campo[i] == ' ') {
        campo[i]++;
      }

      if (i == 1 && strncasecmp(campo[1], "HVSC:/", 6) == 0 && strstr(campo[1], "..") == NULL && strlen(campo[1]) > 6) {
        hvsc_cartella = campo[1] + 5;
        break;
      }
      if (radio_url_dividi(campo[i], nome_h, sizeof(nome_h), &porta, perc, sizeof(perc))) {
        url[nu++] = campo[i];
      }
    }
    if ((nu == 0 && hvsc_cartella == NULL) || campo[0][0] == '\0') {
      printf("[RADIO] /radio-sid.txt: riga saltata (ci vogliono il nome e un indirizzo http:// o una cartella HVSC:/)\n");
      continue;
    }
    for (p = campo[0]; *p; p++) {
      if (*p >= 'a' && *p <= 'z') {
        *p = (char)(*p - 32);
      }
    }
    if (hvsc_cartella != NULL) {
      url[0] = hvsc_cartella;
      metti(n_stazioni++, campo[0], RADIO_TIPO_HVSC, url, 1, NULL);
      continue;
    }
    metti(n_stazioni++, campo[0], RADIO_TIPO_MP3, url, nu, NULL);
  }
  fclose(fp);
}

static void prepara_stazioni(void) {
  int i;

  if (n_stazioni > 0) {
    return;
  }
  for (i = 0; i < (int)(sizeof(di_serie) / sizeof(di_serie[0])); i++) {
    metti(n_stazioni++, di_serie[i].nome, di_serie[i].tipo, di_serie[i].url, RADIO_URL, di_serie[i].np);
  }
  leggi_file_stazioni();
  printf("[RADIO] %d stazioni (%d di serie)\n", n_stazioni, (int)(sizeof(di_serie) / sizeof(di_serie[0])));
}

int radio_sid_attiva(void) {
  if (attiva >= 0) {
    return attiva;
  }
  if (emux_machine_class == BMC64_MACHINE_CLASS_UNKNOWN) {
    return 0;
  }
  attiva = emux_machine_class == BMC64_MACHINE_CLASS_C64 && radio_flusso_c_e() && cmdline_cifra("radio_sid") == 1 &&
           cmdline_cifra("lettore_sid") == 1;
  if (attiva) {
    printf("[RADIO] la macchina e' la Radio SID\n");
  }
  return attiva;
}



static void lettore_stereo(int si) {
  if (&sid_lettore_stereo != NULL) {
    sid_lettore_stereo = si;
  }
  if (emux_sid_uscita_come_i_chip != NULL) {
    emux_sid_uscita_come_i_chip();
  }
}

static void accendi(int i) {
  struct stazione *s;
  char avv[64];
  const int prima = ora;

  if (n_stazioni <= 0) {
    return;
  }
  i = ((i % n_stazioni) + n_stazioni) % n_stazioni;
  s = &stazioni[i];

  radio_flusso_stazione(i + 1, n_stazioni, s->nome,
                        s->tipo == RADIO_TIPO_MP3 ? "MP3" : (s->tipo == RADIO_TIPO_HVSC ? "HVSC" : "DeepSID"));
  ora = i;
  versione++;
  titolo_visto[0] = '\0';
  ds_guasto[0] = '\0';
  emu_sid_in_pausa = 0;
  if (bmc_velocita_sid_imposta != NULL) {
    bmc_velocita_sid_imposta(100);
  }
  if (s->tipo == RADIO_TIPO_MP3) {
    const char *u[RADIO_URL];
    int k;
    if (ds_stato != DS_FERMO || emux_sid_quanti_brani() > 0) {


      ora_diag = prima;
      menu_radio_ferma_sid();
      ora_diag = -1;
    }
    ds_stato = DS_FERMO;
    lettore_stereo(1);
    for (k = 0; k < s->n_url; k++) {
      u[k] = s->url[k];
    }
    radio_flusso_apri(u, s->n_url, s->np);
  } else {

    radio_flusso_chiudi();
    lettore_stereo(0);
    ds_stato = DS_CHIEDI;
    ds_tentativi = 0;
  }
  pr_fatte = 0;
  snprintf(avv, sizeof(avv), "STATION %d OF %d", i + 1, n_stazioni);
  ui_lettore_sid_avviso(avv);
  printf("[RADIO] stazione %d di %d: %s\n", i + 1, n_stazioni, s->nome);
}

void radio_sid_cambia(int passo) {
  if (!radio_sid_attiva()) {
    return;
  }
  prepara_stazioni();
  accendi(ora + (passo > 0 ? 1 : -1));
}

int radio_sid_pausa(void) {
  if (!radio_sid_attiva() || n_stazioni <= 0 || stazioni[ora].tipo != RADIO_TIPO_MP3) {
    return 0;
  }
  radio_flusso_pausa(radio_flusso_stato() != RADIO_MP3_PAUSA);
  versione++;
  ui_lettore_sid_avviso(radio_flusso_stato() == RADIO_MP3_PAUSA ? "PAUSE" : "PLAY");
  return 1;
}

int radio_sid_mp3(void) {
  return radio_sid_attiva() && n_stazioni > 0 && stazioni[ora].tipo == RADIO_TIPO_MP3;
}

int radio_sid_in_pausa(void) {
  return radio_sid_mp3() && radio_flusso_stato() == RADIO_MP3_PAUSA;
}

int radio_sid_quante(void) {
  return n_stazioni;
}

int radio_sid_quale(void) {
  return ora;
}

const char *radio_sid_nome(void) {
  return n_stazioni > 0 ? stazioni[ora].nome : "";
}





int radio_sid_quante_tutte(void) {
  if (radio_sid_attiva()) {
    prepara_stazioni();
  }
  return n_stazioni;
}

const char *radio_sid_nome_di(int i) {
  return i >= 0 && i < n_stazioni ? stazioni[i].nome : "";
}

void radio_sid_scegli(int i) {
  if (!radio_sid_attiva()) {
    return;
  }
  prepara_stazioni();
  if (i < 0 || i >= n_stazioni) {
    return;
  }
  if (!avviata) {
    avviata = 1;
    nomi_da_chiedere();
  }
  emu_sid_in_pausa = 0;
  accendi(i);
}


int radio_sid_capitali(void) {
  return (int)(sizeof(capitali) / sizeof(capitali[0]));
}

const char *radio_sid_capitale(int i) {
  return i >= 0 && i < radio_sid_capitali() ? capitali[i] : "";
}



















static int deepsid_get(char *dati, unsigned *n) {
  return circle_https_get(DEEPSID_SITO, DEEPSID_A_CASO, dati, n);
}



static void ds_prendi_durate(void) {
  ds_n_durate = hvsc_durate(ds_percorso, ds_durate, (int)(sizeof(ds_durate) / sizeof(ds_durate[0])));
  if (ds_n_durate < 0) {
    ds_n_durate = 0;
  }
}





static unsigned caso_seme;

static unsigned caso(void) {
  caso_seme = caso_seme * 1103515245u + 12345u + (unsigned)adesso_us();
  return caso_seme >> 7;
}

static void hvsc_chiedi(void) {
  char rel[400];
  int n = 0, k;

  ds_domande++;
  if (hvsc_pronto() != 0) {
    const char *e = hvsc_errore();
    ds_tentativi += 5;
    if (ds_tentativi >= 5) {
      ds_guasti++;
      snprintf(ds_guasto, sizeof(ds_guasto), "%s", strncmp(e, "No network", 10) == 0 ? "NO NETWORK: SEE THE NETWORK MENU" :
               strstr(e, "(NTP)") != NULL ? "WAITING FOR NETWORK TIME" : "HVSC DOES NOT ANSWER");
      printf("[RADIO] HVSC: %s (%s)\n", ds_guasto, e);
      ds_stato = DS_ASPETTA;
      ds_da = adesso_us();
      versione++;
    }
    return;
  }
  for (k = 0; k < 3; k++) {
    n = hvsc_a_caso(stazioni[ora].url[0], rel, sizeof(rel), caso());
    if (n <= 1 || strncmp(ds_percorso, "HVSC:", 5) != 0 || strcmp(ds_percorso + 5, rel) != 0) {
      break;
    }
  }
  if (n <= 0) {
    ds_guasti++;
    snprintf(ds_guasto, sizeof(ds_guasto), "HVSC: NO TUNES IN THE FOLDER");
    printf("[RADIO] HVSC: nessun .sid in %s\n", stazioni[ora].url[0]);
    ds_stato = DS_ASPETTA;
    ds_da = adesso_us();
    versione++;
    return;
  }
  snprintf(ds_percorso, sizeof(ds_percorso), "HVSC:%s", rel);
  ds_brano = 0;
  printf("[RADIO] HVSC: %s (%d nella cartella %s)\n", ds_percorso, n, stazioni[ora].url[0]);
  menu_radio_carica(ds_percorso, 0, "HVSC: WAIT UP TO 20S");
  ds_stato = DS_CARICA;
  ds_da = adesso_us();
}


static void pr_alla_cache(void) {
  const char *v[3];
  int k, n = 0;

  if (sid_preload_radio == NULL) {
    return;
  }
  for (k = 0; k < 3; k++) {
    if (pr[k].stato == PR_PRONTO && pr[k].percorso[0] != '\0') {
      v[n++] = pr[k].percorso;
    }
  }
  sid_preload_radio(v, n);
}


static int pr_deepsid(void *arg) {
  static char risposta[2048];
  struct radio_prossimo *d = (struct radio_prossimo *)arg;
  char percorso[400];
  int brano = 0, k;
  unsigned n = sizeof(risposta) - 1;
  const int st = deepsid_get(risposta, &n);

  d->stato = PR_GUASTO;
  if (st == 200) {
    risposta[n < sizeof(risposta) ? n : sizeof(risposta) - 1] = '\0';
    if (radio_deepsid_leggi(risposta, percorso, sizeof(percorso), &brano)) {
      snprintf(d->percorso, sizeof(d->percorso), "%s", percorso);
      d->brano = brano;
      d->stato = PR_PRONTO;
    }
  }
  for (k = 0; k < 3; k++) {
    if (pr[k].stazione == d->stazione && pr[k].stato == PR_IN_CORSO) {
      pr[k] = *d;
    }
  }
  printf("[RADIO] il brano dopo della stazione %d (DeepSID), dal compito: %s (%d)\n", d->stazione + 1,
         d->stato == PR_PRONTO ? d->percorso : "la domanda non e' andata", st);
  pr_alla_cache();
  return d->stato == PR_PRONTO ? 0 : -1;
}




static void pr_prepara(int nuovo) {
  struct radio_prossimo vecchi[3];
  int st[3], k, j;

  if (sid_preload_radio == NULL || n_stazioni <= 0 || pr_spento) {
    return;
  }
  memcpy(vecchi, pr, sizeof(pr));
  st[0] = stazioni[ora].tipo != RADIO_TIPO_MP3 ? ora : -1;
  st[1] = n_stazioni > 1 ? (ora + 1) % n_stazioni : -1;
  st[2] = n_stazioni > 2 ? (ora - 1 + n_stazioni) % n_stazioni : -1;
  for (k = 1; k < 3; k++) {
    if (st[k] >= 0 && stazioni[st[k]].tipo == RADIO_TIPO_MP3) {
      st[k] = -1;
    }
  }
  for (k = 0; k < 3; k++) {
    memset(&pr[k], 0, sizeof(pr[k]));
    pr[k].stazione = st[k];
    if (st[k] < 0) {
      continue;
    }
    if (k > 0 || !nuovo) {
      for (j = 0; j < 3; j++) {
        if (vecchi[j].stazione == st[k] && (vecchi[j].stato == PR_PRONTO || vecchi[j].stato == PR_IN_CORSO)) {
          pr[k] = vecchi[j];
          break;
        }
      }
      if (pr[k].stato != PR_VUOTO) {
        continue;
      }
    }
    if (stazioni[st[k]].tipo == RADIO_TIPO_HVSC) {
      char rel[400];
      int t, n = 0;
      if (hvsc_quanti() <= 0) {
        continue;
      }
      for (t = 0; t < 3; t++) {
        n = hvsc_a_caso(stazioni[st[k]].url[0], rel, sizeof(rel), caso());
        if (n <= 1 || strncmp(ds_percorso, "HVSC:", 5) != 0 || strcmp(ds_percorso + 5, rel) != 0) {
          break;
        }
      }
      if (n > 0) {
        snprintf(pr[k].percorso, sizeof(pr[k].percorso), "HVSC:%s", rel);
        pr[k].stato = PR_PRONTO;
      }
    } else if (sid_preload_lavoro != NULL && pr_ds.stato != PR_IN_CORSO) {

      memset(&pr_ds, 0, sizeof(pr_ds));
      pr_ds.stazione = st[k];
      pr_ds.stato = PR_IN_CORSO;
      pr_ds.da = adesso_us();
      pr[k].stato = PR_IN_CORSO;
      pr[k].da = pr_ds.da;
      if (sid_preload_lavoro(pr_deepsid, &pr_ds) != 0) {
        pr_ds.stato = PR_VUOTO;
        pr[k].stato = PR_VUOTO;
      }
    }
  }
  pr_alla_cache();
  printf("[RADIO] il brano dopo: stazione %d '%s' (%d), accanto %d '%s' (%d) e %d '%s' (%d)\n", pr[0].stazione + 1,
         pr[0].percorso, pr[0].stato, pr[1].stazione + 1, pr[1].percorso, pr[1].stato, pr[2].stazione + 1, pr[2].percorso,
         pr[2].stato);
}


static int pr_usa(void) {
  int k;

  for (k = 0; k < 3; k++) {
    if (pr[k].stazione == ora && pr[k].stato == PR_PRONTO && pr[k].percorso[0] != '\0') {
      const int hvsc = stazioni[ora].tipo == RADIO_TIPO_HVSC;
      snprintf(ds_percorso, sizeof(ds_percorso), "%s", pr[k].percorso);
      ds_brano = pr[k].brano;
      pr[k].stato = PR_VUOTO;
      ds_domande++;
      printf("[RADIO] %s: %s brano %d, gia' scelto (la cache)\n", hvsc ? "HVSC" : "DeepSID", ds_percorso, ds_brano);
      menu_radio_carica(ds_percorso, ds_brano, hvsc ? "HVSC: WAIT UP TO 20S" : "DEEPSID: WAIT UP TO 20S");
      ds_stato = DS_CARICA;
      ds_da = adesso_us();
      return 1;
    }
  }
  return 0;
}


static int pr_aspetta(void) {
  int k;

  for (k = 0; k < 3; k++) {
    if (pr[k].stazione == ora && pr[k].stato == PR_IN_CORSO) {
      if (adesso_us() - pr[k].da < 15000000UL) {
        return 1;
      }
      pr[k].stato = PR_VUOTO;
    }
  }
  return 0;
}































static void ds_quadro(void) {
  static char risposta[2048];
  unsigned n;
  int st;
  const int hvsc = stazioni[ora].tipo == RADIO_TIPO_HVSC;

  switch (ds_stato) {
    case DS_CHIEDI:
      ui_lettore_sid_avviso(hvsc ? "HVSC: NEXT TUNE..." : "DEEPSID: NEXT TUNE...");
      ds_stato = DS_CHIEDI_ORA;
      versione++;
      break;
    case DS_CHIEDI_ORA:
      if (pr_usa() || pr_aspetta()) {
        break;
      }
      if (hvsc) {
        hvsc_chiedi();
        break;
      }
      n = sizeof(risposta) - 1;
      ds_domande++;
      st = deepsid_get(risposta, &n);
      if (st == 200) {
        risposta[n < sizeof(risposta) ? n : sizeof(risposta) - 1] = '\0';
        if (radio_deepsid_leggi(risposta, ds_percorso, sizeof(ds_percorso), &ds_brano)) {
          printf("[RADIO] DeepSID: %s brano %d\n", ds_percorso, ds_brano);
          menu_radio_carica(ds_percorso, ds_brano, "DEEPSID: WAIT UP TO 20S");
          ds_stato = DS_CARICA;
          ds_da = adesso_us();
          break;
        }
      }

      ds_tentativi += st < 0 ? 5 : st == 408 || st == 550 ? 3 : 1;
      if (ds_tentativi >= 5) {
        ds_guasti++;
        snprintf(ds_guasto, sizeof(ds_guasto), "%s", st == -1 ? "NO NETWORK: SEE THE NETWORK MENU" :
                 st == -2 ? "DEEPSID NAME NOT FOUND" : st == -5 ? "WAITING FOR NETWORK TIME" : "DEEPSID DOES NOT ANSWER");
        printf("[RADIO] DeepSID: %s (%d)\n", ds_guasto, st);
        ds_stato = DS_ASPETTA;
        ds_da = adesso_us();
        versione++;
      }
      break;
    case DS_CARICA:
      if (adesso_us() - ds_da > 60000000UL) {
        ds_stato = DS_CHIEDI;
      }
      break;
    case DS_ASPETTA:
      if (adesso_us() - ds_da > 10000000UL) {
        ds_tentativi = 0;
        ds_stato = DS_CHIEDI;
      }
      break;
    default:
      break;
  }
}

void radio_sid_caricato(int suona) {
  if (!radio_sid_attiva() || ds_stato != DS_CARICA) {
    return;
  }
  if (suona) {
    ds_stato = DS_SUONA;
    ds_tentativi = 0;
    ds_brani++;
    ds_da = adesso_us();
    ds_prendi_durate();
    pr_prepara(1);
    versione++;
    return;
  }
  ds_stato = ++ds_tentativi >= 5 ? DS_ASPETTA : DS_CHIEDI;
  ds_da = adesso_us();
  if (ds_stato == DS_ASPETTA) {
    snprintf(ds_guasto, sizeof(ds_guasto), "THE TUNE DOES NOT LOAD");
  }
}

void radio_sid_fine_brano(int secondi, int durata_lettore) {
  int b, d;

  if (!radio_sid_attiva() || ds_stato != DS_SUONA || secondi < 0) {
    return;
  }


  if (adesso_us() - ds_da < 3000000UL) {
    return;
  }
  b = emux_sid_quale_brano();
  if (b < 1) {
    b = ds_brano > 0 ? ds_brano : 1;
  }
  d = (b <= ds_n_durate && ds_durate[b - 1] > 0) ? ds_durate[b - 1] : durata_lettore;
  if (d > 0 && secondi >= d) {
    printf("[RADIO] DeepSID: %d s su %d, il prossimo\n", secondi, d);
    ds_stato = DS_CHIEDI;
  }
}





static void nomi_da_chiedere(void) {
  const char *u[RADIO_MAX * (RADIO_URL + 1) + 2];
  int i, k, n = 0;

  for (i = 0; i < n_stazioni; i++) {
    if (stazioni[i].tipo != RADIO_TIPO_MP3) {
      continue;
    }
    for (k = 0; k < stazioni[i].n_url; k++) {
      u[n++] = stazioni[i].url[k];
    }
    if (stazioni[i].np[0] != '\0') {
      u[n++] = stazioni[i].np;
    }
  }
  u[n++] = "http://geocoding-api.open-meteo.com/";
  u[n++] = "http://api.open-meteo.com/";
  radio_flusso_nomi(u, n);
}

void radio_sid_quadro(void) {
  char t[160];
  const char *s;

  if (!radio_sid_attiva()) {
    return;
  }
  if (!citta_data) {
    citta_data = 1;
    radio_flusso_citta(citta);
  }
  if (!avviata) {
    avviata = 1;
    prepara_stazioni();
    nomi_da_chiedere();
    accendi(0);
  }
  if (stazioni[ora].tipo != RADIO_TIPO_MP3) {
    ds_quadro();
  } else {
    if (!pr_fatte && radio_flusso_stato() == RADIO_MP3_SUONA) {
      pr_fatte = 1;
      pr_prepara(0);
    }
    radio_flusso_titolo(t, sizeof(t), NULL);
    if (strcmp(t, titolo_visto) != 0) {
      testo(titolo_visto, sizeof(titolo_visto), t);
      versione++;
    }
  }
  s = radio_sid_stato();
  if (strcmp(s, stato_visto) != 0) {
    testo(stato_visto, sizeof(stato_visto), s);
    versione++;
    printf("[RADIO] stato: '%s'\n", stato_visto);
  }
  radio_sid_meteo(t, sizeof(t));
  if (strcmp(t, meteo_visto) != 0) {
    testo(meteo_visto, sizeof(meteo_visto), t);
    versione++;
  }
}

void radio_sid_brano(char *t, unsigned n) {
  if (n == 0) {
    return;
  }
  t[0] = '\0';
  if (!radio_sid_attiva() || n_stazioni <= 0) {
    return;
  }
  if (stazioni[ora].tipo == RADIO_TIPO_MP3) {
    radio_flusso_titolo(t, n, NULL);
    return;
  }
  if (ds_stato == DS_SUONA && emux_sid_quanti_brani() > 0) {
    const char *titolo = emux_sid_chi_suona(0), *autore = emux_sid_chi_suona(1);
    if (autore != NULL && autore[0] != '\0' && titolo != NULL && titolo[0] != '\0') {
      snprintf(t, n, "%s - %s", autore, titolo);
    } else {
      testo(t, n, titolo);
    }
  }
}

const char *radio_sid_stato(void) {
  if (!radio_sid_attiva() || n_stazioni <= 0) {
    return "";
  }
  if (stazioni[ora].tipo != RADIO_TIPO_MP3) {
    if (emu_sid_in_pausa) {
      return "PAUSE";
    }
    switch (ds_stato) {
      case DS_CHIEDI:
      case DS_CHIEDI_ORA:
      case DS_CARICA:
        return stazioni[ora].tipo == RADIO_TIPO_HVSC ? "HVSC: NEXT TUNE..." : "DEEPSID: NEXT TUNE...";
      case DS_ASPETTA:
        return ds_guasto;
      default:
        return "";
    }
  }
  switch (radio_flusso_stato()) {
    case RADIO_MP3_COLLEGA:
      return "CONNECTING...";
    case RADIO_MP3_RIEMPIE:
      return "BUFFERING...";
    case RADIO_MP3_PAUSA:
      return "PAUSE";
    case RADIO_MP3_GUASTO:
      return radio_flusso_guasto();
    default:
      return "";
  }
}




int radio_sid_secondi(void) {
  return -1;
}

void radio_sid_formato(char *t, unsigned n) {
  int k = radio_flusso_kbps();

  if (n == 0) {
    return;
  }
  t[0] = '\0';
  if (!radio_sid_mp3()) {
    return;
  }
  if (k > 0) {
    snprintf(t, n, "MP3 %dK", k);
  } else {
    snprintf(t, n, "MP3");
  }
}


static void da_giorni(long z, int *anno, unsigned *mese, unsigned *giorno) {
  long era;
  unsigned doe, yoe, doy, mp;

  z += 719468;
  era = (z >= 0 ? z : z - 146096) / 146097;
  doe = (unsigned)(z - era * 146097);
  yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  mp = (5 * doy + 2) / 153;
  *giorno = doy - (153 * mp + 2) / 5 + 1;
  *mese = mp < 10 ? mp + 3 : mp - 9;
  *anno = (int)((long)yoe + era * 400 + (*mese <= 2));
}

void radio_sid_ora(char *t, unsigned n) {
  static const char *const giorni[7] = {"Thu", "Fri", "Sat", "Sun", "Mon", "Tue", "Wed"};
  static const char *const mesi[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
  unsigned locale = 0, mese, giorno, sec;
  int anno;

  if (n == 0) {
    return;
  }
  t[0] = '\0';
  if (!circle_get_local_time(&locale)) {
    return;
  }
  da_giorni((long)(locale / 86400U), &anno, &mese, &giorno);
  sec = locale % 86400U;
  snprintf(t, n, "%s %02u %s %04d  %02u:%02u:%02u", giorni[(locale / 86400U) % 7], giorno, mesi[mese - 1], anno, sec / 3600,
           (sec / 60) % 60, sec % 60);
}

void radio_sid_meteo(char *t, unsigned n) {
  char nome[64], c[40];
  int dec = 0;
  const char *v;

  if (n == 0) {
    return;
  }
  t[0] = '\0';
  if (!radio_sid_attiva() || citta[0] == '\0') {
    return;
  }
  testo(c, sizeof(c), citta);
  if ((v = strchr(c, ',')) != NULL) {
    c[v - c] = '\0';
  }
  if (radio_flusso_meteo(&dec, nome, sizeof(nome))) {
    snprintf(t, n, "%s %s%d.%dC", c, dec < 0 ? "-" : "", abs(dec) / 10, abs(dec) % 10);
  } else if (strcmp(nome, "CITY NOT FOUND") == 0 || strcmp(nome, "CITY?") == 0) {
    snprintf(t, n, "%s: CITY NOT FOUND", c);
  }
}



void radio_sid_gradi(char *t, unsigned n) {
  char nome[64];
  int dec = 0;

  if (n == 0) {
    return;
  }
  t[0] = '\0';
  if (citta[0] == '\0') {
    return;
  }
  if (radio_flusso_meteo(&dec, nome, sizeof(nome))) {
    snprintf(t, n, "%s%d.%dC", dec < 0 ? "-" : "", abs(dec) / 10, abs(dec) % 10);
  }
}


static int livello_db(int p) {
  int e = 0, l2, db, l;
  unsigned v;

  if (p <= 0) {
    return 0;
  }
  v = (unsigned)p;
  while (v >= 2) {
    v >>= 1;
    e++;
  }
  l2 = e * 256 + (int)((((unsigned)p - (1u << e)) << 8) >> e);
  db = (l2 * 1541) / 256 - 23119;
  l = ((db + 36 * 256) * 255) / (36 * 256);
  return l < 0 ? 0 : (l > 255 ? 255 : l);
}

void radio_sid_livelli(int *livello) {
  int sx = 0, dx = 0;

  radio_flusso_picchi(&sx, &dx);
  livello[0] = livello_db(sx);
  livello[1] = livello_db(dx);
}




void radio_sid_bande(int *livello) {
  int p[12], i;

  radio_mp3_bande(p);
  for (i = 0; i < 12; i++) {
    livello[i] = livello_db(p[i] * 3);
  }
}

unsigned radio_sid_versione(void) {
  return versione;
}

void radio_sid_metti_citta(const char *c) {
  testo(citta, sizeof(citta), c);


  citta_data = 1;
  radio_flusso_citta(citta);
  versione++;
}


























void radio_sid_diag(FILE *fp) {

  const int k = ora_diag >= 0 && ora_diag < n_stazioni ? ora_diag : ora;

  if (fp == NULL) {
    return;
  }
  if (!radio_sid_attiva()) {

    if (citta[0] != '\0') {
      fprintf(fp, "\n-- Weather --\n");
      radio_flusso_meteo_diag(fp);
    }
    return;
  }
  fprintf(fp, "\n-- Radio SID --\n");
  fprintf(fp, "   stazione          %d di %d: %s (%s)%s\n", k + 1, n_stazioni, n_stazioni > 0 ? stazioni[k].nome : "",
          n_stazioni > 0 && stazioni[k].tipo == RADIO_TIPO_DEEPSID ? "DeepSID" :
          n_stazioni > 0 && stazioni[k].tipo == RADIO_TIPO_HVSC ? "HVSC" : "MP3",
          k != ora && n_stazioni > 0 ? ", lasciata dal lettore SID" : "");
  fprintf(fp, "   DeepSID e HVSC    stato %d, brani %u, domande %u, guasti %u, ultimo '%s' brano %d, durate %d %s\n", ds_stato,
          ds_brani, ds_domande, ds_guasti, ds_percorso, ds_brano, ds_n_durate, ds_guasto);
  if (n_stazioni > 0 && stazioni[k].tipo == RADIO_TIPO_HVSC) {
    fprintf(fp, "   HVSC              cartella '%s', %d SID nell'elenco %s\n", stazioni[k].url[0], hvsc_quanti(),
            hvsc_errore());
  }
  fprintf(fp, "   schermo           '%s' / '%s'\n", stato_visto, meteo_visto);
  radio_flusso_diag(fp);
}
