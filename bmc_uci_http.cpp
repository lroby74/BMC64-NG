//
// bmc_uci_http.cpp - the HTTP target of the Command Interface of the C64
// Ultimate (target 6, firmware 1.2.1).
//
// The commands, the answers and the texts are those of the firmware of the
// 1541 Ultimate and of the C64 Ultimate by Gideon Zweijtzer (GPL v3), whose
// files run from third_party/uci_http, two of them adapted for BMC64-NG in
// December 2026, together with the response parser of MicroHttpServer by
// StarNight (BSD, 3 clauses). This file gives them what the firmware takes
// from FreeRTOS and lwIP.
//



#ifndef __CHAR_UNSIGNED__
#error "third_party/uci_http wants unsigned chars: -funsigned-char in the Makefile"
#endif



#include "vice_network.h"
#include <circle/net/dnsclient.h>
#include <circle/net/in.h>
#include <circle/net/ipaddress.h>
#include <circle/net/netsubsystem.h>
#include <circle/net/socket.h>
#include <circle/netdevice.h>
#include <circle/sched/scheduler.h>
#include <circle/sched/task.h>
#include <circle/spinlock.h>
#include <circle/timer.h>

#include <cctype>
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/types.h>
#include <unistd.h>

extern "C" char *strdup(const char *);
static_assert(MSG_DONTWAIT == 0x40, "ci vuole la MSG_DONTWAIT di Circle, non quella di newlib");




namespace uci_http {

static inline unsigned Ora(void) { return CTimer::GetClockTicks(); }
static inline void Dormi(void) { CScheduler::Get()->MsSleep(1); }
static inline int Muto(const char *, ...) { return 0; }

int _my_vprintf(void (*metti)(char, void **), void **dove, const char *come, va_list ap) {
    char breve[256], *t = breve;
    va_list ancora;
    va_copy(ancora, ap);
    const int n = vsnprintf(breve, sizeof(breve), come, ap);
    if (n >= (int)sizeof(breve)) {
        t = new char[n + 1];
        if (t != nullptr) vsnprintf(t, n + 1, come, ancora);
    }
    va_end(ancora);
    for (int i = 0; i < n && t != nullptr; i++) metti(t[i], dove);
    if (t != breve) delete[] t;
    return n;
}


struct CodaHttp { unsigned char v[4][16]; unsigned misura, posti, da, n; };
typedef CodaHttp *QueueHandle_t;
typedef void *TaskHandle_t;
typedef int BaseType_t;
CSpinLock lucchetto_rtos;
#define pdPASS 1
#define portMAX_DELAY 0xffffffffu
#define configMINIMAL_STACK_SIZE 0
#define PRIO_NETSERVICE 0
#define portENTER_CRITICAL() lucchetto_rtos.Acquire()
#define portEXIT_CRITICAL() lucchetto_rtos.Release()

QueueHandle_t xQueueCreate(unsigned posti, unsigned misura) {
    if (posti > 4 || misura > 16) return nullptr;
    CodaHttp *c = new CodaHttp;
    if (c != nullptr) { memset(c, 0, sizeof(*c)); c->posti = posti; c->misura = misura; }
    return c;
}
void vQueueDelete(QueueHandle_t c) { delete c; }
unsigned uxQueueSpacesAvailable(QueueHandle_t c) { lucchetto_rtos.Acquire(); const unsigned n = c->posti - c->n; lucchetto_rtos.Release(); return n; }
int xQueueSend(QueueHandle_t c, const void *cosa, unsigned) {
    int e = 0;
    lucchetto_rtos.Acquire();
    if (c->n < c->posti) { memcpy(c->v[(c->da + c->n) % c->posti], cosa, c->misura); c->n++; e = pdPASS; }
    lucchetto_rtos.Release();
    return e;
}
int xQueueReceive(QueueHandle_t c, void *dove, unsigned) {
    for (;;) {
        lucchetto_rtos.Acquire();
        const bool c_e = c->n > 0;
        if (c_e) { memcpy(dove, c->v[c->da], c->misura); c->da = (c->da + 1) % c->posti; c->n--; }
        lucchetto_rtos.Release();
        if (c_e) return pdPASS;
        Dormi();
    }
}
class FiloHttp : public CTask {
public:
    FiloHttp(void (*f)(void *), void *a) : CTask(64U * 1024U), f_(f), a_(a) { SetName("uci-http-rete"); }
    void Run(void) override { f_(a_); }
private:
    void (*f_)(void *);
    void *a_;
};
int xTaskCreate(void (*f)(void *), const char *, unsigned, void *a, unsigned, TaskHandle_t *chi) {
    FiloHttp *t = new FiloHttp(f, a);
    if (t == nullptr) return 0;



    *chi = t;
    return pdPASS;
}


struct PresaTcp { CSocket *s; unsigned char *avanzo; int n, da; bool finita; };
PresaTcp le_prese[2];
struct uci_sockaddr_in { uint16_t sin_family, sin_port; struct { uint32_t s_addr; } sin_addr; };
struct uci_hostent { char *h_addr_list[2]; int h_length; };

int uci_gethostbyname_r(const char *nome, uci_hostent *di, char *posto, size_t, uci_hostent **trovato, int *errore) {
    unsigned a, b, c, d;
    char dopo;
    unsigned char ip[4];
    *trovato = nullptr;
    *errore = 0;
    CNetSubSystem *net = ViceNetworkGetSubsystem();
    if (net == nullptr || !net->IsRunning() || nome[0] == 0) return -1;
    if (sscanf(nome, "%u.%u.%u.%u%c", &a, &b, &c, &d, &dopo) == 4 && a < 256 && b < 256 && c < 256 && d < 256) {
        ip[0] = a; ip[1] = b; ip[2] = c; ip[3] = d;
    } else {
        CDNSClient dns(net);
        CIPAddress x;
        if (!dns.Resolve(nome, &x)) return -1;
        x.CopyTo(ip);
    }
    memcpy(posto, ip, 4);
    di->h_addr_list[0] = posto;
    di->h_addr_list[1] = nullptr;
    di->h_length = 4;
    *trovato = di;
    return 0;
}
int uci_socket(int, int, int) {
    CNetSubSystem *net = ViceNetworkGetSubsystem();
    if (net == nullptr || !net->IsRunning()) return -1;
    for (unsigned i = 0; i < sizeof(le_prese) / sizeof(le_prese[0]); i++) {
        if (le_prese[i].s != nullptr) continue;
        PresaTcp p = {new CSocket(net, IPPROTO_TCP), new unsigned char[FRAME_BUFFER_SIZE], 0, 0, false};
        if (p.s == nullptr || p.avanzo == nullptr) { delete p.s; delete[] p.avanzo; return -1; }
        le_prese[i] = p;
        return (int)i;
    }
    return -1;
}
int uci_close(int i) {
    if (i < 0 || le_prese[i].s == nullptr) return -1;
    delete le_prese[i].s;
    delete[] le_prese[i].avanzo;
    memset(&le_prese[i], 0, sizeof(le_prese[i]));
    return 0;
}

int uci_recv(int i, void *dove, int max, int) {
    PresaTcp &p = le_prese[i];
    if (p.da == p.n && !p.finita) {
        const unsigned inizio = Ora();
        for (;;) {
            const int e = p.s->Receive(p.avanzo, FRAME_BUFFER_SIZE, MSG_DONTWAIT);
            if (e > 0) { p.n = e; p.da = 0; break; }
            if (e < 0) { p.finita = true; break; }
            if (Ora() - inizio >= 100000U) { errno = EAGAIN; return -1; }
            Dormi();
        }
    }
    int n = p.n - p.da;
    if (n > max) n = max;
    if (n > 0) { memcpy(dove, p.avanzo + p.da, n); p.da += n; }
    return n;
}
static inline uint16_t uci_htons(uint16_t x) { return (uint16_t)(x << 8 | x >> 8); }


class SliceWait {
    volatile bool *cancel;
    unsigned ultimo, limite;
public:
    SliceWait(volatile bool *c, int ms) : cancel(c), ultimo(Ora()), limite((unsigned)ms * 1000U) {}
    void progress(void) { ultimo = Ora(); }
    bool cancelled(void) { return cancel && *cancel; }
    void detach(void) { cancel = nullptr; }
    bool again(void) { return !cancelled() && (!limite || Ora() - ultimo < limite); }
};
static inline bool socket_timed_out(void) { return errno == EAGAIN; }
static inline void set_socket_slices(int) {}
int connect_sliced(int i, uci_sockaddr_in *a, SliceWait &w) {
    unsigned char ip[4];
    memcpy(ip, &a->sin_addr.s_addr, 4);
    if (le_prese[i].s->Connect(CIPAddress(ip), uci_htons(a->sin_port)) < 0) return -1;
    w.progress();
    return 0;
}
int send_sliced(int i, const char *d, int n, SliceWait &w, int *mandati) {
    *mandati = 0;
    if (w.cancelled()) return -1;
    if (n > 0) {
        if (le_prese[i].s->Send(d, n, 0) < 0) return -1;
        *mandati = n;
        w.progress();
    }
    return 0;
}


#define NETWORK_SOCKET_SLICES_H
#define ENTER_SAFE_SECTION
#define LEAVE_SAFE_SECTION

#define _SYS_SOCKET_H
struct uci_fd_set { int vuoto; };
#define fd_set uci_fd_set

using ::strcmp;
#define printf Muto
#define lwip_close uci_close
#define socket uci_socket
#define recv uci_recv
#define gethostbyname_r uci_gethostbyname_r
#define hostent uci_hostent
#define sockaddr_in uci_sockaddr_in
#undef htons
#define htons uci_htons
#undef h_addr
#define h_addr h_addr_list[0]
#ifndef AF_INET
#define AF_INET 2
#endif
#ifndef SOCK_STREAM
#define SOCK_STREAM 1
#endif
#include "third_party/uci_http/mystring.cc"
#include "third_party/uci_http/pattern.cc"
#include "third_party/uci_http/json.cc"
#include "third_party/uci_http/http_request.cc"
#include "third_party/uci_http/http_target.cc"
#undef printf
#undef socket
#undef recv
#undef close

Message c_message_no_target      = {  9, true, (uint8_t *)"NO TARGET" };
Message c_status_ok              = {  5, true, (uint8_t *)"00,OK" };
Message c_status_unknown_command = { 18, true, (uint8_t *)"21,UNKNOWN COMMAND" };
Message c_message_empty          = {  0, true, (uint8_t *)"" };
CommandTarget *command_targets[CMD_IF_MAX_TARGET + 1];


volatile uint32_t biglietto = 0;
volatile bool rimandato = false, arrivato = false;
uint32_t command_defer(void) { rimandato = true; arrivato = false; biglietto = biglietto + 1; return biglietto; }
void command_deferred_done(uint32_t b) { if (b == biglietto) arrivato = true; }


enum Stato { LIBERA, CHIESTA, IN_CORSO, PRONTA };
CSpinLock lucchetto;
volatile int stato = LIBERA;
volatile bool annullata = false;
volatile unsigned via_chiesti = 0;
unsigned char comando[CMD_MAX_COMMAND_LEN + 4];
int lungo = 0;
unsigned char dati[CMD_MAX_REPLY_LEN];
char testo[CMD_MAX_STATUS_LEN];
int ndati = 0;
bool altri = false;

class UciHttp : public CTask {
public:
    UciHttp() : CTask(64U * 1024U) { SetName("uci-http"); }
    void Run(void) override {
        for (;;) {
            if (!Giro()) Dormi();
        }
    }
    bool Giro(void) {
        const unsigned v = via_chiesti;
        if (v != via_fatti_) { http_target.abort(0); via_fatti_ = v; }
        lucchetto.Acquire();
        const bool c_e = stato == CHIESTA;
        if (c_e) { stato = IN_CORSO; annullata = false; }
        lucchetto.Release();
        if (!c_e) return false;
        Message *r = &c_message_empty, *s = &c_status_ok;
        rimandato = false;
        if (lungo == 0) {
            http_target.get_more_data(&r, &s);
        } else {
            Message m = {lungo, true, comando};
            http_target.parse_command(&m, &r, &s);
            if (rimandato) {
                while (!arrivato && !annullata) Dormi();
                if (annullata) http_target.abort(0);
                else http_target.deferred_reply(&r, &s);
            }
        }
        int n = r->length < (int)sizeof(dati) ? r->length : (int)sizeof(dati);
        memcpy(dati, r->message, n);
        ndati = n;
        altri = !r->last_part;
        n = s->length < (int)sizeof(testo) - 1 ? s->length : (int)sizeof(testo) - 1;
        memcpy(testo, s->message, n);
        testo[n] = 0;
        lucchetto.Acquire();
        stato = annullata ? LIBERA : PRONTA;
        lucchetto.Release();
        return true;
    }

private:
    unsigned via_fatti_ = 0;
};
UciHttp *compito = nullptr;

}

using namespace uci_http;


extern "C" void bmc_uci_http_avvia(void) {
    if (compito == nullptr) compito = new UciHttp();
}




extern "C" int bmc_uci_http_manda(const unsigned char *cmd, int n) {
    int e = 0;
    if (compito == nullptr) return -1;
    lucchetto.Acquire();
    if (stato == LIBERA) {
        lungo = n > CMD_MAX_COMMAND_LEN ? CMD_MAX_COMMAND_LEN : n;
        if (lungo > 0) memcpy(comando, cmd, lungo);
        memset(comando + lungo, 0, 4);
        stato = CHIESTA;
        e = 1;
    }
    lucchetto.Release();
    return e;
}


extern "C" int bmc_uci_http_risposta(unsigned char *d, int max, char *s, int max_s, int *ancora) {
    int n = -1;
    if (stato != PRONTA) return -1;
    lucchetto.Acquire();
    if (stato == PRONTA) {
        n = ndati > max ? max : ndati;
        memcpy(d, dati, n);
        snprintf(s, max_s, "%s", testo);
        *ancora = altri;
        stato = LIBERA;
    }
    lucchetto.Release();
    return n;
}


extern "C" void bmc_uci_http_via(void) {
    lucchetto.Acquire();
    if (stato == CHIESTA || stato == PRONTA) stato = LIBERA;
    else if (stato == IN_CORSO) annullata = true;
    via_chiesti = via_chiesti + 1;
    lucchetto.Release();
}
