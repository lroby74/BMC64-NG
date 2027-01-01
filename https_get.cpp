















#include <circle/logger.h>
#include <circle/net/dnsclient.h>
#include <circle/net/in.h>
#include <circle/net/ipaddress.h>
#include <circle/net/netsubsystem.h>
#include <circle/sched/scheduler.h>
#include <circle/timer.h>
#include <circle-mbedtls/tlssimpleclientsocket.h>
#include <circle-mbedtls/tlssimplesupport.h>
#include <mbedtls/ssl.h>
#include <psa/crypto.h>

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "https_radici.h"
#include "https_risposta.h"

CNetSubSystem *ViceNetworkGetSubsystem(void);
extern "C" int circle_rete_basta(unsigned ms, unsigned limite);
extern "C" int circle_get_network_ip_address(char *address, unsigned int address_size);
extern "C" int circle_ntp_stato(char *dettaglio, int n, unsigned *ultimo_locale);


#define HTTPS_NTP_OFF 0
#define HTTPS_NTP_SYNCED 3
#define HTTPS_NTP_FAILED 4

static CircleMbedTLS::CTLSSimpleSupport *https_supporto;

extern "C" void netlog_circle(const char *motivo);




static void https_guaio(const char *fmt, ...) {
  char riga[240];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(riga, sizeof(riga), fmt, ap);
  va_end(ap);
  printf("%s\n", riga);
  CLogger::Get()->Write("https", LogWarning, "%s", riga);
  netlog_circle("HTTPS");
}

extern "C" int circle_https_ce(void) {
  return 1;
}

#define HTTPS_ASPETTA_MS 15000

static int https_ricevi(void *ctx, char *buf, unsigned max) {
  CircleMbedTLS::CTLSSimpleClientSocket *s = static_cast<CircleMbedTLS::CTLSSimpleClientSocket *>(ctx);
  const u64 da = CTimer::GetClockTicks64();
  for (;;) {
    int k = s->Receive(buf, max, MSG_DONTWAIT);
    if (k == 0) {
      const unsigned ms = (unsigned)((CTimer::GetClockTicks64() - da) / (CLOCKHZ / 1000));
      if (circle_rete_basta(ms, HTTPS_ASPETTA_MS)) {
        return MBEDTLS_ERR_SSL_TIMEOUT;
      }
      if (ms >= 20) {
        CScheduler::Get()->MsSleep(5);
      }
      continue;
    }
    if (k == MBEDTLS_ERR_SSL_WANT_READ || k == MBEDTLS_ERR_SSL_WANT_WRITE) {
      continue;
    }
#ifdef MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET
    if (k == MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET) {
      continue;
    }
#endif
    if (k == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY || k == MBEDTLS_ERR_SSL_CONN_EOF) {
      return 0;
    }
    return k;
  }
}



extern "C" void sid_preload_rete_entra(void) __attribute__((weak));
extern "C" void sid_preload_rete_esci(void) __attribute__((weak));
namespace {
struct ReteDelLettore {
  ReteDelLettore() { if (sid_preload_rete_entra != nullptr) sid_preload_rete_entra(); }
  ~ReteDelLettore() { if (sid_preload_rete_esci != nullptr) sid_preload_rete_esci(); }
};
}

extern "C" int circle_https_get(const char *host, const char *percorso, char *dati, unsigned *lunghezza) {
  ReteDelLettore rete_del_lettore;
  CNetSubSystem *rete = ViceNetworkGetSubsystem();
  char ip[32], domanda[1200];
  int r, st, n;

  if (rete == nullptr || !circle_get_network_ip_address(ip, sizeof(ip))) {
    https_guaio("[HTTPS] %s: senza rete (nessun indirizzo IP)", host);
    return -1;
  }



  unsigned ora_arrivata = 0;
  for (int attesa = 0; circle_ntp_stato(nullptr, 0, &ora_arrivata) != HTTPS_NTP_SYNCED && ora_arrivata == 0; attesa++) {
    int s = circle_ntp_stato(nullptr, 0, nullptr);
    if (s == HTTPS_NTP_OFF || s == HTTPS_NTP_FAILED || attesa >= 150) {
      https_guaio("[HTTPS] %s: l'ora della rete non c'e' (NTP %d)", host, s);
      return -5;
    }
    CScheduler::Get()->MsSleep(100);
  }
  CIPAddress indirizzo;
  CDNSClient dns(rete);
  if (!dns.Resolve(host, &indirizzo)) {
    https_guaio("[HTTPS] %s: il nome non si risolve (DNS)", host);
    return -2;
  }
  if (https_supporto == nullptr) {
    https_supporto = new CircleMbedTLS::CTLSSimpleSupport(rete);
    psa_status_t p = psa_crypto_init();
    if (p != PSA_SUCCESS) {
      https_guaio("[HTTPS] psa_crypto_init: %d", (int)p);
    }
  }
  CircleMbedTLS::CTLSSimpleClientSocket s(https_supporto, IPPROTO_TCP);
  if (s.AddCertificate(reinterpret_cast<const u8 *>(https_radice_isrg_x1), sizeof(https_radice_isrg_x1)) != 0 ||
      s.AddCertificate(reinterpret_cast<const u8 *>(https_radice_isrg_x2), sizeof(https_radice_isrg_x2)) != 0) {
    https_guaio("[HTTPS] le radici non si leggono");
    return -4;
  }
  if ((r = s.Setup(host)) != 0) {
    https_guaio("[HTTPS] %s: Setup -0x%04x", host, -r);
    return -4;
  }
  if ((r = s.Connect(indirizzo, 443)) != 0) {
    https_guaio("[HTTPS] %s: la connessione sicura non si fa (-0x%04x)", host, -r);
    return -4;
  }
  n = snprintf(domanda, sizeof(domanda),
               "GET %s HTTP/1.0\r\nHost: %s\r\nUser-Agent: BMC64-NG\r\nAccept-Encoding: identity\r\nConnection: close\r\n\r\n",
               percorso, host);
  if (n <= 0 || n >= (int)sizeof(domanda) || s.Send(domanda, (unsigned)n, 0) != n) {
    https_guaio("[HTTPS] %s: la domanda non parte", host);
    return -3;
  }
  st = https_leggi_risposta(https_ricevi, &s, dati, lunghezza);
  if (st < 0) {
    https_guaio("[HTTPS] %s%s: la risposta si rompe (%d)", host, percorso, st);
  } else {
    printf("[HTTPS] %s%s: %d, %u byte\n", host, percorso, st, st == 553 ? 0u : *lunghezza);
    CLogger::Get()->Write("https", LogNotice, "%s%s: %d", host, percorso, st);
  }
  return st;
}
