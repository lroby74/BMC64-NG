
















#include "vice_network.h"
#include <circle/net/dnsclient.h>
#include <circle/net/error.h>
#include <circle/net/in.h>
#include <circle/net/ipaddress.h>
#include <circle/net/netsubsystem.h>
#include <circle/net/socket.h>
#include <circle/netdevice.h>
#include <circle/sched/scheduler.h>
#include <circle/sched/task.h>
#include <circle/spinlock.h>
#include <circle/timer.h>

#include <stdio.h>
#include <string.h>

extern "C" int bmc_rete_wlan;

namespace {

const int CMD_MAX = 896;
const int LEGGI_MAX = 1472;
const int PRESE = 16;
const unsigned ATTESA_US = 40000;

enum { E_BADF = 9, E_AGAIN = 11, E_NOMEM = 12, E_INVAL = 22, E_CONNRESET = 104, E_CONNREFUSED = 111, E_TIMEDOUT = 116, E_HOSTUNREACH = 118, E_DESTADDRREQ = 121, E_NOTCONN = 128 };

enum Stato { LIBERA, CHIESTA, IN_CORSO, PRONTA };


CSpinLock lucchetto;
volatile int stato = LIBERA;
volatile bool annullata = false;
volatile unsigned reset_chiesti = 0;
volatile int orfana = -1;
unsigned char comando[CMD_MAX + 1];
int lungo = 0;
unsigned char dati[LEGGI_MAX + 8];
int ndati = 0;
char testo[64];

struct Presa {
    CSocket *s;
    bool udp;
    bool filtra;
    bool solo_riceve;
    unsigned char peer[4];
    unsigned short porta;
    unsigned short mia;
    unsigned char *avanzo;
    int n, da;
    bool finita;
};
Presa prese[PRESE];

CNetSubSystem *Rete(void) {
    CNetSubSystem *net = ViceNetworkGetSubsystem();
    return net != nullptr && net->IsRunning() ? net : nullptr;
}


const int INTERFACCE = 2;
bool Accesa(int quale) { return Rete() != nullptr && quale == (bmc_rete_wlan ? 1 : 0); }
unsigned Ora(void) { return CTimer::GetClockTicks(); }

int Codice(int e) {
    switch (e < 0 ? -e : e) {
    case NET_ERROR_WOULD_BLOCK: return E_AGAIN;
    case NET_ERROR_INVALID_VALUE: return E_INVAL;
    case NET_ERROR_CONNECTION_RESET: return E_CONNRESET;
    case NET_ERROR_CONNECTION_REFUSED: return E_CONNREFUSED;
    case NET_ERROR_CONNECTION_TIMED_OUT: return E_TIMEDOUT;
    case NET_ERROR_NOT_CONNECTED: return E_NOTCONN;
    default: return E_HOSTUNREACH;
    }
}

void Dice(const char *t) { snprintf(testo, sizeof(testo), "%s", t); }
void Dice(const char *t, int e) { snprintf(testo, sizeof(testo), "%s: %d", t, e); }
void Conto(int n) { dati[0] = n & 0xff; dati[1] = (n >> 8) & 0xff; ndati = 2; }


Presa *Mia(int numero) {
    return numero >= 1 && numero <= PRESE && prese[numero - 1].s != nullptr ? &prese[numero - 1] : nullptr;
}
void Chiudi(int numero) {
    Presa *p = Mia(numero);
    if (p == nullptr) return;
    delete p->s;
    delete[] p->avanzo;
    memset(p, 0, sizeof(*p));
}
void ChiudiTutte(void) { for (int i = 1; i <= PRESE; i++) Chiudi(i); }

bool PortaPresa(unsigned short porta) {

    if (porta == 64 || porta == 68 || porta == 53248) return true;
    for (int i = 0; i < PRESE; i++) {
        if (prese[i].s != nullptr && prese[i].udp && prese[i].mia == porta) return true;
    }
    return false;
}


bool Indirizzo(int da, unsigned char ip[4]) {
    char nome[256];
    int n = lungo - da;
    unsigned a, b, c, d;
    char dopo;

    if (n < 1) return false;
    if (n > 255) n = 255;
    memcpy(nome, comando + da, n);
    nome[n] = 0;
    if (sscanf(nome, "%u.%u.%u.%u%c", &a, &b, &c, &d, &dopo) == 4 && a < 256 && b < 256 && c < 256 && d < 256) {
        ip[0] = a; ip[1] = b; ip[2] = c; ip[3] = d;
        return true;
    }
    CNetSubSystem *net = Rete();
    if (net == nullptr || nome[0] == 0) return false;
    CDNSClient dns(net);
    CIPAddress trovato;
    if (!dns.Resolve(nome, &trovato)) return false;
    trovato.CopyTo(ip);
    return true;
}


int Apri(bool udp, int host, int locale) {
    const unsigned short porta = comando[2] | comando[3] << 8;
    unsigned char ip[4];
    int i;

    if (!Indirizzo(host, ip)) { Dice("84,UNRESOLVED HOST"); return -1; }
    CNetSubSystem *net = Rete();
    for (i = 0; i < PRESE && prese[i].s != nullptr; i++) { }
    if (net == nullptr || i == PRESE) { Dice("85,ERROR OPENING SOCKET"); return -1; }
    Presa *p = &prese[i];
    memset(p, 0, sizeof(*p));
    CSocket *s = new CSocket(net, udp ? IPPROTO_UDP : IPPROTO_TCP);
    if (s == nullptr) { Dice("85,ERROR OPENING SOCKET"); return -1; }
    if (udp) {
        static unsigned short effimera = 51000;
        unsigned short mia = locale > 0 ? (unsigned short)locale : 0;
        if (mia == 0) {
            do { effimera = effimera >= 58999 ? 51000 : effimera + 1; } while (PortaPresa(effimera));
            mia = effimera;
        } else if (PortaPresa(mia)) {
            delete s;
            Dice("89,PORT IN USE");
            return -1;
        }
        int e = s->Bind(mia);
        if (e < 0) { delete s; Dice("85,ERROR OPENING SOCKET"); return -1; }
        s->SetOptionBroadcast(TRUE);
        p->mia = mia;
        p->filtra = true;
        p->solo_riceve = locale >= 0 && (ip[0] | ip[1] | ip[2] | ip[3]) == 0;
    } else {
        int e = s->Connect(CIPAddress(ip), porta);
        if (e < 0) { delete s; Dice("11,ERROR ON CONNECT", Codice(e)); return -1; }
        p->avanzo = new unsigned char[FRAME_BUFFER_SIZE];
        if (p->avanzo == nullptr) { delete s; Dice("85,ERROR OPENING SOCKET"); return -1; }
    }
    memcpy(p->peer, ip, 4);
    p->porta = porta;
    p->udp = udp;
    p->s = s;
    dati[0] = i + 1;
    ndati = 1;
    if (locale >= 0) {
        dati[1] = p->mia & 0xff;
        dati[2] = p->mia >> 8;
        ndati = 3;
    }
    return i + 1;
}


int RiceviUdp(Presa *p, unsigned char *buf, int max, unsigned char da[4], unsigned short *porta) {
    for (int volte = 0; volte < 32; volte++) {
        CIPAddress ip;
        u16 x = 0;
        int n = p->s->ReceiveFrom(buf, max, MSG_DONTWAIT, &ip, &x);
        if (n <= 0) return 0;
        ip.CopyTo(da);
        *porta = x;
        const bool chiunque = (p->peer[0] | p->peer[1] | p->peer[2] | p->peer[3]) == 0;
        if (!p->filtra || (x == p->porta && (chiunque || memcmp(da, p->peer, 4) == 0))) return n;
    }
    return 0;
}


void Leggi(bool con_chi) {
    static unsigned char pacco[FRAME_BUFFER_SIZE];
    const int numero = comando[2];
    const int vuole = comando[3] | comando[4] << 8;
    Presa *p = Mia(numero);
    unsigned char da[4] = {0, 0, 0, 0};
    unsigned short porta = 0;
    const int testa = con_chi ? 8 : 2;
    int n = 0, vera = 0;

    if (vuole > LEGGI_MAX || (con_chi && vuole < 1)) { Dice("82,PARAMETER(S) OUT OF RANGE"); return; }
    if (p == nullptr) { Conto(-1); Dice("02,NO DATA", E_BADF); return; }
    const unsigned inizio = Ora();
    for (;;) {
        if (p->udp) {
            vera = RiceviUdp(p, pacco, sizeof(pacco), da, &porta);
            if (vera > 0) {
                n = vera > vuole ? vuole : vera;
                memcpy(dati + testa, pacco, n);
                break;
            }
        } else {
            if (p->da == p->n && !p->finita) {
                int e = p->s->Receive(p->avanzo, FRAME_BUFFER_SIZE, MSG_DONTWAIT);
                if (e > 0) { p->n = e; p->da = 0; }
                else if (e < 0) p->finita = true;
            }
            if (p->da < p->n) {
                n = vera = p->n - p->da > vuole ? vuole : p->n - p->da;
                memcpy(dati + testa, p->avanzo + p->da, n);
                p->da += n;
                break;
            }
            if (p->finita) {
                Chiudi(numero);
                Conto(0);
                Dice("01,CONNECTION CLOSED BY HOST");
                return;
            }
        }

        if (con_chi || annullata || Ora() - inizio >= ATTESA_US) {
            Conto(-1);
            Dice("02,NO DATA", E_AGAIN);
            return;
        }
        CScheduler::Get()->MsSleep(1);
    }
    Conto(n);
    if (con_chi) {
        memcpy(dati + 2, da, 4);
        dati[6] = porta & 0xff;
        dati[7] = porta >> 8;
    }
    ndati = testa + n;
    if (vera > n) Dice("04,DATAGRAM TRUNCATED", vera);
}

void Manda(Presa *p, const unsigned char *da, int n, const unsigned char ip[4], unsigned short porta) {
    int e = 0;

    if (n > 0) {
        e = p->udp ? p->s->SendTo(da, n, 0, CIPAddress(ip), porta) : p->s->Send(da, n, 0);
    }
    if (e < 0) { Conto(-1); Dice("12,SEND ERROR", Codice(e)); return; }
    Conto(n);
}


int Esegui(void) {
    const unsigned char *c = comando;
    Presa *p = lungo > 2 ? Mia(c[2]) : nullptr;

    ndati = 0;
    Dice("00,OK");
    switch (lungo > 1 ? c[1] : 0) {
    case 0x02:
        dati[0] = INTERFACCE;
        ndati = 1;
        break;
    case 0x04:
    case 0x05:
        if (lungo != 3) { Dice("81,INVALID PARAMS"); break; }
        if (c[2] >= INTERFACCE) { Dice("82,PARAMETER(S) OUT OF RANGE"); break; }
        if (c[1] == 0x04) {
            CNetDevice *scheda = CNetDevice::GetNetDevice(c[2] == 1 ? NetDeviceTypeWLAN : NetDeviceTypeEthernet);
            if (scheda == nullptr || scheda->GetMACAddress() == nullptr) { Dice("83,INTERFACE NOT AVAILABLE"); break; }
            scheda->GetMACAddress()->CopyTo(dati);
            ndati = 6;
        } else {
            memset(dati, 0, 12);
            if (Accesa(c[2])) {
                CNetConfig *di = Rete()->GetConfig();
                di->GetIPAddress()->CopyTo(dati);
                memcpy(dati + 4, di->GetNetMask(), 4);
                di->GetDefaultGateway()->CopyTo(dati + 8);
            }
            ndati = 12;
        }
        break;
    case 0x06:
        if (lungo != 15) Dice("81,INVALID PARAMS");
        else if (c[2] >= INTERFACCE) Dice("82,PARAMETER(S) OUT OF RANGE");
        else Dice("83,INTERFACE NOT AVAILABLE");
        break;
    case 0x07:
    case 0x08:
        if (lungo < 5) { Dice("81,INVALID PARAMS"); break; }
        return Apri(c[1] == 0x08, 4, -1);
    case 0x09:
        if (lungo != 3) { Dice("81,INVALID PARAMS"); break; }
        if (p == nullptr) Dice("12,ERROR ON CLOSE", E_BADF);
        else Chiudi(c[2]);
        break;
    case 0x0a: {
        int fine = lungo;
        if (fine > 6 && c[fine - 1] == 0) fine--;
        if ((c[0] & 0x80) || fine - 6 < 1 || fine - 6 > 253 || memchr(c + 6, 0, fine - 6) != nullptr) { Dice("81,INVALID PARAMS"); break; }
        if (c[2] == 0 && c[3] == 0) { Dice("82,PARAMETER(S) OUT OF RANGE"); break; }
        lungo = fine;
        return Apri(true, 6, c[4] | c[5] << 8);
    }
    case 0x10:
        if (lungo != 5) { Dice("81,INVALID PARAMS"); break; }
        Leggi(false);
        break;
    case 0x11:
        if (p == nullptr) { Conto(-1); Dice("12,SEND ERROR", E_BADF); break; }
        if (p->solo_riceve) { Conto(-1); Dice("12,SEND ERROR", E_DESTADDRREQ); break; }
        Manda(p, c + 3, lungo - 3, p->peer, p->porta);
        break;
    case 0x17: {
        const unsigned short porta = lungo >= 9 ? c[7] | c[8] << 8 : 0;
        if (p == nullptr || !p->udp || lungo < 9) { Dice("81,INVALID PARAMS"); break; }
        if ((c[3] | c[4] | c[5] | c[6]) == 0 || porta == 0) { Dice("82,PARAMETER(S) OUT OF RANGE"); break; }
        Manda(p, c + 9, lungo - 9, c + 3, porta);
        break;
    }
    case 0x18:
        if (p == nullptr || !p->udp || lungo != 5 || (c[0] & 0x80)) { Dice("81,INVALID PARAMS"); break; }
        Leggi(true);
        break;
    case 0x19: {
        if (p == nullptr || !p->udp || lungo != 9) { Dice("81,INVALID PARAMS"); break; }
        const bool niente_ip = (c[3] | c[4] | c[5] | c[6]) == 0, niente_porta = (c[7] | c[8]) == 0;
        if (niente_ip != niente_porta) { Dice("82,PARAMETER(S) OUT OF RANGE"); break; }
        memcpy(p->peer, c + 3, 4);
        p->porta = c[7] | c[8] << 8;
        p->filtra = !niente_ip;
        p->solo_riceve = niente_ip;
        dati[0] = c[2];
        dati[1] = p->mia & 0xff;
        dati[2] = p->mia >> 8;
        ndati = 3;
        break;
    }
    default:
        Dice("21,UNKNOWN COMMAND");
    }
    return -1;
}

class UciRete : public CTask {
public:
    UciRete() : CTask(64U * 1024U) { SetName("uci-rete"); }
    void Run(void) override {
        for (;;) {
            if (!Giro()) CScheduler::Get()->MsSleep(1U);
        }
    }

private:
    unsigned reset_fatti_ = 0;

    void Pulizie(void) {
        const unsigned r = reset_chiesti;
        if (r != reset_fatti_) { ChiudiTutte(); reset_fatti_ = r; }
        lucchetto.Acquire();
        const int o = orfana;
        orfana = -1;
        lucchetto.Release();
        if (o > 0) Chiudi(o);
    }

public:
    bool Giro(void) {
        Pulizie();
        lucchetto.Acquire();
        const bool c_e = stato == CHIESTA;
        if (c_e) { stato = IN_CORSO; annullata = false; }
        lucchetto.Release();
        if (!c_e) return false;
        const int aperta = Esegui();
        lucchetto.Acquire();
        const bool buttata = annullata;
        stato = buttata ? LIBERA : PRONTA;
        aperta_ = aperta;
        lucchetto.Release();
        if (buttata && aperta > 0) Chiudi(aperta);
        Pulizie();
        return true;
    }
    volatile int aperta_ = -1;
};
UciRete *compito = nullptr;

}


extern "C" void bmc_uci_rete_avvia(void) {
    if (compito == nullptr) compito = new UciRete();
}




extern "C" int bmc_uci_rete_manda(const unsigned char *cmd, int n) {
    int e = 0;
    if (compito == nullptr) return -1;
    lucchetto.Acquire();
    if (stato == LIBERA) {
        lungo = n > CMD_MAX ? CMD_MAX : n;
        memcpy(comando, cmd, lungo);
        comando[lungo] = 0;
        stato = CHIESTA;
        e = 1;
    }
    lucchetto.Release();
    return e;
}


extern "C" int bmc_uci_rete_risposta(unsigned char *d, int max, char *s, int max_s) {
    int n = -1;
    if (stato != PRONTA) return -1;
    lucchetto.Acquire();
    if (stato == PRONTA) {
        n = ndati > max ? max : ndati;
        memcpy(d, dati, n);
        snprintf(s, max_s, "%s", testo);
        stato = LIBERA;
    }
    lucchetto.Release();
    return n;
}


extern "C" void bmc_uci_rete_via(int reset) {
    lucchetto.Acquire();
    if (stato == CHIESTA) stato = LIBERA;
    else if (stato == IN_CORSO) annullata = true;
    else if (stato == PRONTA) {
        if (compito != nullptr && compito->aperta_ > 0) orfana = compito->aperta_;
        stato = LIBERA;
    }
    if (reset) reset_chiesti = reset_chiesti + 1;
    lucchetto.Release();
}
