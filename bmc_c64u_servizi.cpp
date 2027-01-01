//
// bmc_c64u_servizi.cpp - the network services of the C64 Ultimate: Ident (UDP
// 64), DMA (TCP 64), FTP (TCP 21) and Web Remote Control (TCP 80).
//
// The commands, the answers and the texts are those of the firmware of the 1541
// Ultimate and of the C64 Ultimate by Gideon Zweijtzer (GPL v3): socket_dma.cc,
// ftpd.cc, httpd.cc and software/api. Its FTP comes from the FTP daemon for lwIP
// by Florian Schulze (BSD, 3 clauses). The parser of the HTTP requests is the
// one of MicroHttpServer by StarNight (BSD, 3 clauses). The two BSD licences are
// in third_party/uci_http.
//



#ifndef __CHAR_UNSIGNED__
#error "third_party/uci_http wants unsigned chars: -funsigned-char in the Makefile"
#endif



#include "vice_network.h"
#include <circle/net/in.h>
#include <circle/net/ipaddress.h>
#include <circle/net/error.h>
#include <circle/net/netsubsystem.h>
#include <circle/net/socket.h>
#include <circle/memory.h>
#include <circle/netdevice.h>
#include <circle/sched/scheduler.h>
#include <circle/sched/task.h>
#include <circle/spinlock.h>
#include <circle/timer.h>

#include <fatfs/ff.h>
#include <cctype>
#include <ctype.h>
#include <limits.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <unistd.h>
#include "third_party/common/c64u_cfg.h"
#include "third_party/common/c64u_servizi.h"

extern "C" {
extern volatile int bmc_condivisione_attiva;
const char *circle_nome_in_rete(void);
const char *c64u_dos_volume_dove(int n) __attribute__((weak));
extern int c64u_temp_stato __attribute__((weak));

char *strdup(const char *);
char *strsep(char **, const char *);

}

namespace c64u_srv {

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

#define ENTER_SAFE_SECTION
#define LEAVE_SAFE_SECTION

struct srv_fd_set { int vuoto; };
#define fd_set srv_fd_set

using ::strcmp;
#define printf Muto
#include "third_party/uci_http/mystring.cc"
#include "third_party/uci_http/pattern.cc"
#include "third_party/uci_http/json.cc"
extern "C" {
#include "third_party/uci_http/server.h"
#include "third_party/uci_http/multipart.h"
}
#undef printf
#undef close

const char PRODOTTO[] = "C64 Ultimate", FIRMWARE[] = "1.2.1", CORE[] = "1.50", FPGA[] = "126", REST[] = "0.1";
const char TITOLO[] = "*** C64 Ultimate (V1.50) 1.2.1 ***", VERSIONE[] = "C64 Ultimate (V1.50) 1.2.1";

enum { IDENT, DMA, FTP, WEB, SERVIZI };
volatile int acceso[SERVIZI];
char parola[32];
CSpinLock lucchetto;

CNetSubSystem *Rete(void) {
    CNetSubSystem *net = ViceNetworkGetSubsystem();
    return net != nullptr && net->IsRunning() ? net : nullptr;
}
bool Acceso(int quale) { return acceso[quale] && !bmc_condivisione_attiva && Rete() != nullptr; }
void Dormi(unsigned ms) { CScheduler::Get()->MsSleep(ms); }
unsigned Ora(void) { return CTimer::GetClockTicks(); }
unsigned Meno2G(size_t n) { return n > 0x7fffffff ? 0x7fffffff : (unsigned)n; }
unsigned MemoriaLibera(void) { return Meno2G(CMemorySystem::Get()->GetHeapFreeSpace(HEAP_ANY)); }
unsigned MemoriaTutta(void) { return Meno2G(CMemorySystem::Get()->GetMemSize()); }

void Parola(char dove[32]) {
    lucchetto.Acquire();
    memcpy(dove, parola, sizeof(parola));
    lucchetto.Release();
    dove[31] = 0;
}
bool Giusta(const char *data, int n) {
    char p[32];
    Parola(p);
    return p[0] == 0 || (n == (int)strlen(p) && memcmp(p, data, n) == 0);
}



const unsigned FILA_BYTE = 2 * 1024 * 1024;
c64u_fa *fila = nullptr, *fila_coda = nullptr;
volatile unsigned fila_byte = 0, fila_quanti = 0;

c64u_fa *Richiesta(int cosa, unsigned a = 0, unsigned b = 0, const char *nome = nullptr) {
    c64u_fa *f = new c64u_fa;
    if (f == nullptr) return nullptr;
    memset(f, 0, sizeof(*f));
    f->cosa = cosa;
    f->a = a;
    f->b = b;
    if (nome != nullptr) snprintf(f->nome, sizeof(f->nome), "%s", nome);
    return f;
}
bool Dati(c64u_fa *f, const void *da, unsigned n) {
    f->dati = (unsigned char *)malloc(n ? n : 1);
    if (f->dati == nullptr) return false;
    if (da != nullptr) memcpy(f->dati, da, n);
    f->n = n;
    return true;
}
void Butta(c64u_fa *f) {
    if (f != nullptr) { free(f->dati); delete f; }
}
void InFila(c64u_fa *f) {
    while (fila_byte + f->n > FILA_BYTE && fila_quanti > 0) Dormi(1);
    lucchetto.Acquire();
    f->dopo = nullptr;
    if (fila_coda != nullptr) fila_coda->dopo = f; else fila = f;
    fila_coda = f;
    fila_byte = fila_byte + f->n;
    fila_quanti = fila_quanti + 1;
    lucchetto.Release();
}

void FaiEVai(c64u_fa *f) {
    if (f == nullptr) return;
    f->via = 1;
    InFila(f);
}

bool Fai(c64u_fa *f, unsigned secondi = 20) {
    if (f == nullptr) return false;
    InFila(f);
    const unsigned da = Ora();
    while (!f->fatta) {
        if (Ora() - da > secondi * 1000000U) {
            lucchetto.Acquire();
            const bool in_tempo = f->fatta != 0;
            if (!in_tempo) f->via = 1;
            lucchetto.Release();
            if (!in_tempo) return false;
            break;
        }
        Dormi(1);
    }
    return true;
}

int FaiSolo(c64u_fa *f, int male = -100) {
    if (f == nullptr || !Fai(f)) return male;
    const int e = f->esito;
    Butta(f);
    return e;
}



const int VIA = C64U_FA_NOME;
const char *const volumi[4] = {"SD", "USB0", "USB1", "USB2"};

struct Posto {
    char rete[VIA];
    char scheda[VIA];
    int elementi;
};


const char *Volume(int n) {
    const char *d = c64u_dos_volume_dove != nullptr ? c64u_dos_volume_dove(n) : "";
    return d == nullptr || d[0] == 0 || strncasecmp(d, "NAS:", 4) == 0 || strchr(d, ':') == nullptr ? nullptr : d;
}


bool Dove(const char *qui, const char *chiesto, Posto *p) {
    char pezzo[256];
    int n = 0;

    p->scheda[0] = 0;
    p->elementi = 0;
    if (chiesto[0] == '/' || chiesto[0] == '\\' || qui[0] != '/') strcpy(p->rete, "/");
    else snprintf(p->rete, sizeof(p->rete), "%s", qui);
    for (const char *c = chiesto;; c++) {
        if (*c != 0 && *c != '/' && *c != '\\') {
            if ((unsigned char)*c < 32 || strchr(":*?\"<>|", *c) != nullptr || n >= (int)sizeof(pezzo) - 1) return false;
            pezzo[n++] = *c;
            continue;
        }
        pezzo[n] = 0;
        n = 0;
        if (strcmp(pezzo, "..") == 0) {
            char *b = strrchr(p->rete, '/');
            if (b == p->rete) b[1] = 0; else *b = 0;
        } else if (pezzo[0] != 0 && strcmp(pezzo, ".") != 0) {
            const size_t l = strlen(p->rete);
            if (l + strlen(pezzo) + 2 > sizeof(p->rete)) return false;
            sprintf(p->rete + l, "%s%s", l > 1 ? "/" : "", pezzo);
        }
        if (*c == 0) break;
    }
    if (p->rete[1] == 0) return true;
    char *resto = strchr(p->rete + 1, '/');
    const size_t l = resto != nullptr ? (size_t)(resto - p->rete - 1) : strlen(p->rete + 1);
    for (int v = 0; v < 4; v++) {
        if (strlen(volumi[v]) != l || strncasecmp(p->rete + 1, volumi[v], l) != 0) continue;
        const char *base = Volume(v);
        if (base == nullptr) return false;
        memcpy(p->rete + 1, volumi[v], l);
        const size_t k = strlen(base);
        const bool barra = k > 0 && base[k - 1] == '/';
        if (snprintf(p->scheda, sizeof(p->scheda), "%.*s%s", (int)(barra ? k - 1 : k), base, resto != nullptr ? resto : "") >= (int)sizeof(p->scheda)) return false;
        for (const char *c = p->rete; *c; c++) p->elementi += *c == '/';
        return true;
    }
    return false;
}

const char *Coda(const char *via) { const char *b = strrchr(via, '/'); return b != nullptr ? b + 1 : via; }
const char *Estensione(const char *nome) { const char *e = strrchr(Coda(nome), '.'); return e != nullptr ? e : ""; }


bool Nascosto(const char *scheda, bool cartella) {
    static const char *const buone[] = {".prg", ".d64", ".d67", ".d71", ".d81", ".g64", ".g71", ".nib", ".x64", ".p64", ".t64", ".tap", ".crt", ".sid", ".reu", ".cfg", ".seq", ".usr", ".rel", ".mod",
                                        ".zip", ".lnx"};
    if (strncasecmp(scheda, "SD:", 3) != 0) return false;
    const char *r = scheda + 3;
    while (*r == '/') r++;
    if (*r == 0 || cartella || strchr(r, '/') != nullptr) return false;
    const char *e = Estensione(r);
    for (const char *b : buone) if (strcasecmp(e, b) == 0) return false;
    if ((e[1] == 'p' || e[1] == 'P') && isdigit((unsigned char)e[2]) && isdigit((unsigned char)e[3]) && e[4] == 0) return false;
    return true;
}


int CheCos(const Posto &p, FILINFO *i) {
    memset(i, 0, sizeof(*i));
    if (p.elementi < 2) {
        if (p.elementi == 1) {
            DIR d;
            if (f_opendir(&d, p.scheda) != FR_OK) return 0;
            f_closedir(&d);
        }
        snprintf(i->fname, sizeof(i->fname), "%s", p.elementi ? p.rete + 1 : "/");
        i->fattrib = AM_DIR;
        i->fdate = (2026 - 1980) << 9 | 1 << 5 | 1;
        return 2;
    }
    if (f_stat(p.scheda, i) != FR_OK) return 0;
    const bool c = (i->fattrib & AM_DIR) != 0;
    return Nascosto(p.scheda, c) ? 0 : c ? 2 : 1;
}



struct Aperto { char via[VIA]; bool occupato, scrive; };
Aperto aperti[24];


bool AltroAperto(const char *scheda, bool cartella, bool solo_scrittura) {
    const size_t n = strlen(scheda);
    for (const Aperto &a : aperti) {
        if (!a.occupato || (solo_scrittura && !a.scrive)) continue;
        if (strncasecmp(a.via, scheda, n) == 0 && (a.via[n] == 0 || (cartella && a.via[n] == '/'))) return true;
    }
    return false;
}


class Tenuto {
public:
    ~Tenuto() { Lascia(); }
    bool Prendi(const char *via, bool scrive) {
        Lascia();
        if (AltroAperto(via, false, !scrive)) return false;
        for (Aperto &a : aperti) {
            if (a.occupato) continue;
            snprintf(a.via, sizeof(a.via), "%s", via);
            a.occupato = true;
            a.scrive = scrive;
            mio_ = &a;
            return true;
        }
        return false;
    }
    void Lascia(void) {
        if (mio_ != nullptr) mio_->occupato = false;
        mio_ = nullptr;
    }
private:
    Aperto *mio_ = nullptr;
};


bool InUso(const char *scheda, bool cartella) {
    const bool macchina = FaiSolo(Richiesta(C64U_FA_IN_USO, cartella, 0, scheda), 1) != 0;
    return macchina || AltroAperto(scheda, cartella, false);
}



class Filo {
public:
    Filo(CSocket *s, int servizio) : s_(s), servizio_(servizio), pacco_(new u8[FRAME_BUFFER_SIZE]) {
        s_->SetOptionReceiveTimeout(200000);
        s_->SetOptionSendTimeout(10000000);
    }
    ~Filo() { delete s_; delete[] pacco_; }
    bool Viva(void) const { return pacco_ != nullptr && !chiusa_; }

    int Leggi(void *dove, int max, unsigned ms) {
        const unsigned da = Ora();
        while (da_ == n_) {
            if (!Viva()) return 0;
            if (!Acceso(servizio_)) return -1;
            const int e = s_->Receive(pacco_, FRAME_BUFFER_SIZE, 0);
            if (e > 0) { da_ = 0; n_ = e; break; }
            if (e != -NET_ERROR_WOULD_BLOCK && e != 0) { chiusa_ = true; return 0; }
            if (e == 0) Dormi(1);
            if (ms != 0 && Ora() - da > ms * 1000U) return -1;
        }
        const int n = n_ - da_ < max ? n_ - da_ : max;
        memcpy(dove, pacco_ + da_, n);
        da_ += n;
        return n;
    }

    bool Tutto(void *dove, unsigned n, unsigned ms) {
        u8 *p = (u8 *)dove;
        while (n > 0) {
            const int e = Leggi(p, n > 65536 ? 65536 : (int)n, ms);
            if (e <= 0) return false;
            p += e;
            n -= e;
        }
        return true;
    }
    bool Manda(const void *cosa, unsigned n) {
        const u8 *p = (const u8 *)cosa;
        while (n > 0) {
            const unsigned k = n > 8192 ? 8192 : n;
            if (!Viva()) return false;
            if (s_->Send(p, k, 0) < 0) { chiusa_ = true; return false; }
            p += k;
            n -= k;
        }
        return true;
    }
    int servizio(void) const { return servizio_; }

private:
    CSocket *s_;
    int servizio_;
    u8 *pacco_;
    int da_ = 0, n_ = 0;
    bool chiusa_ = false;
};



class Porta;
typedef void (*Servi)(Filo &f, const u8 ip[4], u16 porta);

class Cliente : public CTask {
public:
    Cliente(Porta *di, CSocket *s, const u8 ip[4], u16 porta) : CTask(64U * 1024U), di_(di), s_(s), porta_(porta) { memcpy(ip_, ip, 4); SetName("c64u-cliente"); }
    void Run(void) override;
private:
    Porta *di_;
    CSocket *s_;
    u8 ip_[4];
    u16 porta_;
};

class Porta : public CTask {
public:
    Porta(int servizio, u16 porta, int posti, Servi servi, const char *pieno) : CTask(32U * 1024U), servizio(servizio), servi(servi), porta_(porta), posti_(posti), pieno_(pieno) { SetName("c64u-porta"); }
    void Run(void) override {
        for (;;) {
            while (!Acceso(servizio)) Dormi(500);
            CSocket *s = new CSocket(Rete(), IPPROTO_TCP);
            if (s->Bind(porta_) < 0 || s->Listen(4) < 0) { delete s; Dormi(2000); continue; }
            while (Acceso(servizio)) {
                if ((pieno_ == nullptr && collegati >= posti_) || !s->GetStatus().bRxReady) { Dormi(10); continue; }
                CIPAddress da;
                u16 porta = 0;
                CSocket *c = s->Accept(&da, &porta);
                if (c == nullptr) continue;
                if (collegati >= posti_) {
                    c->SetOptionSendTimeout(1000000);
                    c->Send(pieno_, strlen(pieno_), 0);
                    delete c;
                    continue;
                }
                u8 ip[4];
                da.CopyTo(ip);
                collegati++;
                new Cliente(this, c, ip, porta);
            }
            delete s;
            while (collegati > 0) Dormi(50);
        }
    }
    const int servizio;
    const Servi servi;
    volatile int collegati = 0;
private:
    u16 porta_;
    int posti_;
    const char *pieno_;
};

void Cliente::Run(void) {
    {
        Filo f(s_, di_->servizio);
        if (f.Viva()) di_->servi(f, ip_, porta_);
    }
    di_->collegati = di_->collegati - 1;
}



void NomeUnico(char t[16]) {
    CNetDevice *d = CNetDevice::GetNetDevice(NetDeviceTypeAny);
    u8 m[6] = {0};
    if (d != nullptr && d->GetMACAddress() != nullptr) d->GetMACAddress()->CopyTo(m);
    snprintf(t, 16, "%02X%02X%02X", m[3], m[4], m[5]);
}

class Ident : public CTask {
public:
    Ident() : CTask(32U * 1024U) { SetName("c64u-ident"); }
    void Run(void) override {
        static u8 pacco[FRAME_BUFFER_SIZE + 1];
        char t[512];
        for (;;) {
            while (!Acceso(IDENT)) Dormi(500);
            CSocket *s = new CSocket(Rete(), IPPROTO_UDP);
            if (s->Bind(64) < 0) { delete s; Dormi(2000); continue; }
            s->SetOptionBroadcast(TRUE);
            s->SetOptionReceiveTimeout(500000);
            while (Acceso(IDENT)) {
                CIPAddress da;
                u16 porta = 0;
                int n = s->ReceiveFrom(pacco, FRAME_BUFFER_SIZE, 0, &da, &porta);
                if (n <= 0) { if (n != -NET_ERROR_WOULD_BLOCK) Dormi(50); continue; }
                if (n > 255) n = 255;
                pacco[n] = 0;
                if (strncmp((char *)pacco, "json", 4) == 0) {
                    pacco[36] = 0;
                    char unico[16], p[32];
                    NomeUnico(unico);
                    Parola(p);
                    JSON_Object *o = JSON::Obj()->add("product", VERSIONE)->add("firmware_version", FIRMWARE)->add("fpga_version", FPGA)->add("core_version", CORE)
                                         ->add("hostname", circle_nome_in_rete())->add("menu_header", TITOLO)->add("your_string", (char *)pacco + 4);
                    if (p[0]) o->add("password_protected", true);
                    o->add("unique_id", unico);
                    snprintf(t, sizeof(t), "%s", o->render());
                    delete o;
                } else {
                    if (n > 32) n = 32;
                    pacco[n] = 0;
                    snprintf(t, sizeof(t), "%s,%s,%s", (char *)pacco, circle_nome_in_rete(), TITOLO);
                }
                s->SendTo(t, strlen(t), 0, da, porta);
            }
            delete s;
        }
    }
};



const char TEMPORANEI[] = "SD:/C64U/TEMP";


void SvuotaCartella(char *via, int livello) {
    const size_t l = strlen(via);
    DIR d;
    FILINFO *i = new FILINFO;
    if (i != nullptr && f_opendir(&d, via) == FR_OK) {
        while (f_readdir(&d, i) == FR_OK && i->fname[0]) {
            if (l + 1 + strlen(i->fname) >= (size_t)VIA) continue;
            snprintf(via + l, VIA - l, "/%s", i->fname);
            if ((i->fattrib & AM_DIR) && livello < 8) SvuotaCartella(via, livello + 1);
            f_unlink(via);
            via[l] = 0;
        }
        f_closedir(&d);
    }
    delete i;
}


void SvuotaTemporanei(void) {
    static int mio = 0;
    int *stato = &c64u_temp_stato != nullptr ? &c64u_temp_stato : &mio;
    int da_fare = 0;
    if (__atomic_compare_exchange_n(stato, &da_fare, 1, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) {
        char via[VIA];
        f_mkdir("SD:/C64U");
        f_mkdir(TEMPORANEI);
        snprintf(via, sizeof(via), "%s", TEMPORANEI);
        SvuotaCartella(via, 0);
        __atomic_store_n(stato, 2, __ATOMIC_SEQ_CST);
    }
    for (int n = 0; n < 300 && __atomic_load_n(stato, __ATOMIC_SEQ_CST) != 2; n++) Dormi(10);
}



FRESULT ApriTemporaneo(FIL *f, const char *nome, const char *est, char via[VIA], Tenuto &tenuto) {
    char pulito[128];
    static unsigned conto = 0;
    int n = 0;

    SvuotaTemporanei();
    for (const char *c = nome != nullptr ? Coda(nome) : ""; *c && n < (int)sizeof(pulito) - 12; c++) {
        if (n == 0 && (*c == '.' || *c == ' ')) continue;
        pulito[n++] = (unsigned char)*c < 32 || strchr("\\:*?\"<>|", *c) != nullptr ? '_' : *c;
    }
    pulito[n] = 0;
    if (n == 0) snprintf(pulito, sizeof(pulito), "upload%u", ++conto);
    const char *sua = Estensione(pulito);
    const bool p00 = (sua[0] && (sua[1] == 'p' || sua[1] == 'P')) && isdigit((unsigned char)sua[2]) && isdigit((unsigned char)sua[3]) && sua[4] == 0;
    if (est[0] == '.' && strcasecmp(sua, est) != 0 && !(p00 && strcmp(est, ".prg") == 0)) strcat(pulito, est);
    snprintf(via, VIA, "%s/%s", TEMPORANEI, pulito);
    if (InUso(via, false) || !tenuto.Prendi(via, true)) {
        snprintf(via, VIA, "%s/%u-%s", TEMPORANEI, ++conto, pulito);
        if (!tenuto.Prendi(via, true)) return FR_LOCKED;
    }
    return f_open(f, via, FA_WRITE | FA_CREATE_ALWAYS);
}

bool ScriviTemporaneo(const char *nome, const void *da, unsigned n, char via[VIA]) {
    FIL *f = new FIL;
    UINT fatti = 0;
    Tenuto tenuto;
    if (f == nullptr || ApriTemporaneo(f, nome, "", via, tenuto) != FR_OK) { delete f; return false; }
    FRESULT e = f_write(f, da, n, &fatti);
    if (f_close(f) != FR_OK) e = FR_DISK_ERR;
    delete f;
    return e == FR_OK && fatti == n;
}



const unsigned DMA_MAX = 200000;
const unsigned FERMO = 1100;


bool ComandoDma(Filo &f, u8 *buf, unsigned n, u16 cmd, bool &dentro) {
    char via[VIA];
    c64u_fa *r;

    if (!dentro && cmd != 0xff1f) return false;
    switch (cmd) {
    case 0xff1f: {
        const bool bene = Giusta((char *)buf, n);
        u8 e = bene;
        if (bene) dentro = true; else Dormi(1000);
        f.Manda(&e, 1);
        return bene;
    }
    case 0xff0e: {
        u8 t[64];
        t[0] = sizeof(TITOLO) - 1;
        memcpy(t + 1, TITOLO, sizeof(TITOLO) - 1);
        f.Manda(t, sizeof(TITOLO));
        break;
    }
    case 0xff01:
    case 0xff02:
        if (n > 2 && ScriviTemporaneo("tcpimage.prg", buf, n, via)) FaiEVai(Richiesta(C64U_FA_AVVIA, cmd == 0xff02, 0, via));
        break;
    case 0xff09:
        if (n > 2 && ScriviTemporaneo("tcpimage.prg", buf, n, via)) FaiEVai(Richiesta(C64U_FA_AVVIA, 3, 0, via));
        break;
    case 0xff06:
        if (n <= 2) break;
        r = Richiesta(C64U_FA_SCRIVI, buf[0] | buf[1] << 8);
        if (r != nullptr && Dati(r, buf + 2, n - 2)) FaiEVai(r); else Butta(r);
        break;
    case 0xff03: {
        const u8 quanti = (u8)n;
        if (n == 0) break;
        r = Richiesta(C64U_FA_SCRIVI, 0x277);
        if (r != nullptr && Dati(r, buf, n)) FaiEVai(r); else Butta(r);
        r = Richiesta(C64U_FA_SCRIVI, 0xc6);
        if (r != nullptr && Dati(r, &quanti, 1)) FaiEVai(r); else Butta(r);
        break;
    }
    case 0xff04:
        return FaiSolo(Richiesta(C64U_FA_RESET, 1)) == 0;
    case 0xff05:
        for (unsigned ms = n * 5; ms > 0 && Acceso(DMA);) { const unsigned k = ms > 200 ? 200 : ms; Dormi(k); ms -= k; }
        break;
    case 0xff07:
        if (n <= 3) break;
        r = Richiesta(C64U_FA_REU, buf[0] | buf[1] << 8 | (unsigned)buf[2] << 16);
        if (r != nullptr && Dati(r, buf + 3, n - 3)) FaiEVai(r); else Butta(r);
        break;
    case 0xff0a:
    case 0xff0b:
        if (n == 0 || !ScriviTemporaneo("tcpimage.d64", buf, n, via)) break;
        FaiEVai(cmd == 0xff0a ? Richiesta(C64U_FA_MONTA, 8, 0, via) : Richiesta(C64U_FA_AVVIA, 1, 0, via));
        break;
    case 0xff0d:
        if (n > 0 && ScriviTemporaneo("tcpimage.crt", buf, n, via)) FaiEVai(Richiesta(C64U_FA_AVVIA, 2, 0, via));
        break;
    case 0xff0c:
        FaiEVai(Richiesta(C64U_FA_SPEGNI));
        break;
    default:
        break;
    }
    return true;
}

void ServiDma(Filo &f, const u8 *, u16) {
    u8 *buf = (u8 *)malloc(DMA_MAX);
    u8 t[4];
    char p[32];

    if (buf == nullptr) return;
    Parola(p);
    bool dentro = p[0] == 0;
    while (Acceso(DMA)) {
        if (!f.Tutto(t, 2, FERMO)) break;
        const u16 cmd = t[0] | t[1] << 8;
        if ((cmd & 0xff00) != 0xff00) continue;
        if (!dentro && cmd != 0xff1f) break;
        if (!f.Tutto(t, 2, FERMO)) break;
        unsigned n = t[0] | t[1] << 8;
        if (cmd == 0xff0a || cmd == 0xff0b || cmd == 0xff0d) {
            if (!f.Tutto(t, 1, FERMO)) break;
            n |= (unsigned)t[0] << 16;
        }
        if (n > DMA_MAX) {
            bool bene = true;
            while (n > 0 && bene) { const unsigned k = n > DMA_MAX ? DMA_MAX : n; bene = f.Tutto(buf, k, FERMO); n -= k; }
            if (!bene) break;
            continue;
        }
        if (n > 0 && !f.Tutto(buf, n, FERMO)) break;
        if (!ComandoDma(f, buf, n, cmd, dentro)) break;
    }
    free(buf);
}



const char *const mesi[16] = {"Nul", "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec", "M13", "M14", "M15"};

class Ftp {
public:
    Ftp(Filo &f, const u8 ip[4], u16 porta) : f_(f), porta_(porta) { memcpy(ip_, ip, 4); strcpy(qui_, "/"); da_nome_[0] = 0; }
    ~Ftp() { ChiudiDati(); }

    void Vai(void) {
        char riga[VIA + 8];
        int n = 0;
        const CIPAddress *io = Rete() != nullptr ? Rete()->GetConfig()->GetIPAddress() : nullptr;
        if (io != nullptr) io->CopyTo(mio_);
        Di("220 %s FTP: IP = %d.%d.%d.%d. Hello %d.%d.%d.%d:%d", PRODOTTO, mio_[0], mio_[1], mio_[2], mio_[3], ip_[0], ip_[1], ip_[2], ip_[3], porta_);
        while (!basta_ && f_.Viva()) {
            char c;
            if (f_.Leggi(&c, 1, 300000) <= 0) break;
            if (c != '\r' && c != '\n') {
                if (n < (int)sizeof(riga) - 1) riga[n++] = c;
                continue;
            }
            riga[n] = 0;
            if (n > 0) Comando(riga);
            n = 0;
        }
    }

private:
    void Di(const char *come, ...) {
        char t[2 * VIA + 64];
        va_list ap;
        va_start(ap, come);
        int n = vsnprintf(t, sizeof(t) - 2, come, ap);
        va_end(ap);
        if (n > (int)sizeof(t) - 3) n = sizeof(t) - 3;
        t[n++] = '\r';
        t[n++] = '\n';
        f_.Manda(t, n);
    }

    void Comando(char *riga) {
        char cmd[5];
        int n = 0;
        while (n < 4 && isalpha((unsigned char)riga[n])) { cmd[n] = toupper((unsigned char)riga[n]); n++; }
        cmd[n] = 0;
        const char *arg = riga[n] ? riga + n + 1 : "";
        static const struct { const char *nome; void (Ftp::*fai)(const char *); bool libero; } comandi[] = {
            {"USER", &Ftp::User, true}, {"PASS", &Ftp::Pass, true}, {"QUIT", &Ftp::Quit, true}, {"PORT", &Ftp::PortA, false}, {"CWD", &Ftp::Cwd, false}, {"CDUP", &Ftp::Cdup, false},
            {"PWD", &Ftp::Pwd, false}, {"XPWD", &Ftp::Pwd, false}, {"NLST", &Ftp::Nlst, false}, {"LIST", &Ftp::List, false}, {"RETR", &Ftp::Retr, false}, {"STOR", &Ftp::Stor, false},
            {"NOOP", &Ftp::Bene, false}, {"SYST", &Ftp::Syst, false}, {"ABOR", &Ftp::Abor, false}, {"TYPE", &Ftp::Bene, false}, {"MODE", &Ftp::Mode, false}, {"RNFR", &Ftp::Rnfr, false},
            {"RNTO", &Ftp::Rnto, false}, {"MKD", &Ftp::Mkd, false}, {"XMKD", &Ftp::Mkd, false}, {"RMD", &Ftp::Rmd, false}, {"XRMD", &Ftp::Rmd, false}, {"DELE", &Ftp::Dele, false},
            {"SIZE", &Ftp::Size, false}, {"PASV", &Ftp::Pasv, false}, {"MLST", &Ftp::Mlst, false}, {"MLSD", &Ftp::Mlsd, false}, {"FEAT", &Ftp::Feat, false}};
        for (const auto &k : comandi) {
            if (strcmp(k.nome, cmd) != 0) continue;
            if (!dentro_ && !k.libero) break;
            (this->*k.fai)(arg);
            return;
        }
        Di(dentro_ ? "502 Command not implemented." : "530 Not logged in.");
    }

    void User(const char *) { Di("331 User name okay, need password."); }
    void Pass(const char *arg) {
        dentro_ = Giusta(arg, strlen(arg));
        if (!dentro_) Dormi(1000);
        Di(dentro_ ? "230 User logged in, proceed." : "530 Not logged in.");
    }
    void Quit(const char *) { Di("221 Goodbye."); basta_ = true; }
    void Bene(const char *) { Di("200 Command okay."); }
    void Syst(const char *) { Di("214 UNIX system type."); }
    void Mode(const char *) { Di("502 Command not implemented."); }
    void Feat(const char *) { Di("211-Features:\r\n SIZE\r\n MLST size*;type*;modify*\r\n MLSD\r\n211 End"); }
    void Abor(const char *) { ChiudiDati(); Di("226 ABOR command successful."); }
    void Pwd(const char *) { Di("257 \"%s\" is current directory.", qui_); }
    void Cwd(const char *arg) {
        Posto p;
        FILINFO i;
        if (!Dove(qui_, arg, &p) || CheCos(p, &i) != 2) { Di("550 Requested action not taken."); return; }
        strcpy(qui_, p.rete);
        Di("250 Requested file action okay, completed.");
    }
    void Cdup(const char *) { Cwd(".."); }


    void ChiudiDati(void) { delete ascolta_; ascolta_ = nullptr; attiva_ = false; }
    void PortA(const char *arg) {
        unsigned a[6];
        if (sscanf(arg, "%u,%u,%u,%u,%u,%u", &a[0], &a[1], &a[2], &a[3], &a[4], &a[5]) != 6 || a[4] > 255 || a[5] > 255) { Di("501 Syntax error in parameters or arguments."); return; }
        for (int i = 0; i < 4; i++) if (a[i] != ip_[i]) { Di("501 Syntax error in parameters or arguments."); return; }
        ChiudiDati();
        attiva_ = true;
        sua_ = a[4] << 8 | a[5];
        Di("200 Command okay.");
    }
    void Pasv(const char *) {
        static u16 giro = 51000;
        ChiudiDati();
        for (int volte = 0; volte < 3; volte++) {
            const u16 porta = giro;
            giro = giro >= 60999 ? 51000 : giro + 1;
            CSocket *s = Rete() != nullptr ? new CSocket(Rete(), IPPROTO_TCP) : nullptr;
            if (s != nullptr && s->Bind(porta) == 0 && s->Listen(2) == 0) {
                ascolta_ = s;
                Di("227 Entering Passive Mode (%d,%d,%d,%d,%d,%d).", mio_[0], mio_[1], mio_[2], mio_[3], porta >> 8, porta & 0xff);
                return;
            }
            delete s;
            Dormi(20);
        }
        Di("425 Can't open data connection, use PORT or PASV first.");
    }
    bool Pronta(void) const { return ascolta_ != nullptr || attiva_; }
    Filo *Dati(void) {
        CSocket *c = nullptr;
        if (ascolta_ != nullptr) {
            const unsigned da = Ora();
            while (c == nullptr && Ora() - da < 5000000U && Acceso(FTP)) {
                if (!ascolta_->GetStatus().bRxReady) { Dormi(2); continue; }
                CIPAddress ip;
                u16 porta = 0;
                c = ascolta_->Accept(&ip, &porta);
                u8 chi[4];
                ip.CopyTo(chi);
                if (c != nullptr && memcmp(chi, ip_, 4) != 0) { delete c; c = nullptr; }
            }
        } else if (attiva_ && Rete() != nullptr) {
            c = new CSocket(Rete(), IPPROTO_TCP);
            if (c != nullptr && c->Connect(CIPAddress(ip_), sua_) < 0) { delete c; c = nullptr; }
        }
        return c != nullptr ? new Filo(c, FTP) : nullptr;
    }
    void Finito(int come) {
        ChiudiDati();
        Di(come == 0 ? "226 Closing data connection." : come == 1 ? "425 Can't open data connection, use PORT or PASV first." :
           come == 2 ? "426 Connection closed; transfer aborted." : "452 Requested action not taken.");
    }


    int Voce(char *t, size_t max, const FILINFO &i, int come) {
        const int anno = 1980 + (i.fdate >> 9), mese = i.fdate >> 5 & 15, giorno = i.fdate & 31, ore = i.ftime >> 11, minuti = i.ftime >> 5 & 63, secondi = (i.ftime & 31) * 2;
        const bool cartella = (i.fattrib & AM_DIR) != 0;
        const unsigned long lungo = (unsigned long)i.fsize;
        time_t adesso = time(nullptr);
        struct tm oggi;
        localtime_r(&adesso, &oggi);
        if (come == 1) return snprintf(t, max, "%s\r\n", i.fname);
        if (come == 2) return snprintf(t, max, "type=%s;size=%lu;modify=%04d%02d%02d%02d%02d%02d; %s\r\n", cartella ? "dir" : "file", lungo, anno, mese, giorno, ore, minuti, secondi, i.fname);
        if (anno == oggi.tm_year + 1900) return snprintf(t, max, "%crw-rw-rw-   1 user     ftp  %11lu %s %02d %02d:%02d %s\r\n", cartella ? 'd' : '-', lungo, mesi[mese], giorno, ore, minuti, i.fname);
        return snprintf(t, max, "%crw-rw-rw-   1 user     ftp  %11lu %s %02d %5d %s\r\n", cartella ? 'd' : '-', lungo, mesi[mese], giorno, anno, i.fname);
    }
    void Elenco(const char *arg, int come) {
        Posto p;
        FILINFO *i = new FILINFO;
        DIR d;
        char t[420];

        while (*arg == '-') { while (*arg && *arg != ' ') arg++; while (*arg == ' ') arg++; }
        if (i == nullptr || !Dove(qui_, arg, &p) || CheCos(p, i) != 2 || (p.elementi > 0 && f_opendir(&d, p.scheda) != FR_OK)) { delete i; Di("451 Requested action aborted: local error in processing."); return; }
        if (!Pronta()) { if (p.elementi > 0) f_closedir(&d); delete i; Di("425 Can't open data connection, use PORT or PASV first."); return; }
        Di("150 File status okay; about to open data connection.");
        Filo *f = Dati();
        int e = f == nullptr ? 1 : 0;
        if (p.elementi == 0) {
            for (int v = 0; v < 4 && e == 0; v++) {
                Posto q;
                if (!Dove("/", volumi[v], &q) || CheCos(q, i) != 2) continue;
                if (!f->Manda(t, Voce(t, sizeof(t), *i, come))) e = 2;
            }
        } else {
            while (e == 0 && f_readdir(&d, i) == FR_OK && i->fname[0]) {
                char via[VIA + 260];
                snprintf(via, sizeof(via), "%s/%s", p.scheda, i->fname);
                if (Nascosto(via, (i->fattrib & AM_DIR) != 0)) continue;
                if (!f->Manda(t, Voce(t, sizeof(t), *i, come))) e = 2;
            }
            f_closedir(&d);
        }
        delete f;
        delete i;
        Finito(e);
    }
    void List(const char *arg) { Elenco(arg, 0); }
    void Nlst(const char *arg) { Elenco(arg, 1); }
    void Mlsd(const char *arg) { Elenco(arg, 2); }
    void Mlst(const char *arg) {
        Posto p;
        FILINFO *i = new FILINFO;
        char t[420];
        const int c = i != nullptr && Dove(qui_, arg, &p) ? CheCos(p, i) : 0;
        if (c == 0) { delete i; Di("550 Requested action not taken."); return; }
        const int anno = 1980 + (i->fdate >> 9);
        if (c == 2) snprintf(t, sizeof(t), "type=%s;modify=%04d%02d%02d%02d%02d%02d", *arg ? "dir" : "cdir", anno, i->fdate >> 5 & 15, i->fdate & 31, i->ftime >> 11, i->ftime >> 5 & 63, (i->ftime & 31) * 2);
        else snprintf(t, sizeof(t), "type=file;size=%lu;modify=%04d%02d%02d%02d%02d%02d", (unsigned long)i->fsize, anno, i->fdate >> 5 & 15, i->fdate & 31, i->ftime >> 11, i->ftime >> 5 & 63, (i->ftime & 31) * 2);
        Di("250- Listing %s\r\n%s; %s\r\n250 End", i->fname, t, i->fname);
        delete i;
    }


    void Retr(const char *arg) {
        Posto p;
        FILINFO *i = new FILINFO;
        FIL *f = new FIL;
        u8 *buf = (u8 *)malloc(PEZZO);
        Tenuto tenuto;
        const bool c = i != nullptr && f != nullptr && buf != nullptr && Dove(qui_, arg, &p) && CheCos(p, i) == 1 && tenuto.Prendi(p.scheda, false) && f_open(f, p.scheda, FA_READ) == FR_OK;
        if (!c) Di("550 Requested action not taken.");
        else if (!Pronta()) { f_close(f); Di("425 Can't open data connection, use PORT or PASV first."); }
        else {
            Di("150 Opening BINARY mode data connection for %s (%lu bytes).", arg, (unsigned long)i->fsize);
            Filo *d = Dati();
            int e = d == nullptr ? 1 : 0;
            while (e == 0) {
                UINT n = 0;
                if (f_read(f, buf, PEZZO, &n) != FR_OK) e = 2;
                else if (n == 0) break;
                else if (!d->Manda(buf, n)) e = 2;
            }
            f_close(f);
            tenuto.Lascia();
            delete d;
            Finito(e);
        }
        free(buf);
        delete f;
        delete i;
    }
    void Stor(const char *arg) {
        Posto p;
        FILINFO *i = new FILINFO;
        FIL *f = new FIL;
        u8 *buf = (u8 *)malloc(PEZZO);
        Tenuto tenuto;
        if (!Pronta()) Di("425 Can't open data connection, use PORT or PASV first.");
        else if (i == nullptr || f == nullptr || buf == nullptr || !Dove(qui_, arg, &p) || p.elementi < 2 || Nascosto(p.scheda, false) || CheCos(p, i) == 2 || InUso(p.scheda, false)
                 || !tenuto.Prendi(p.scheda, true)) {
            ChiudiDati();
            Di("450 Requested file action not taken.");
        } else {
            Di("150 Opening BINARY mode data connection for %s.", arg);
            Filo *d = Dati();
            int e = d == nullptr ? 1 : 0;
            bool aperto = false;
            unsigned pieno = 0;
            while (e == 0) {
                const int n = d->Leggi(buf + pieno, PEZZO - pieno, 30000);
                if (n < 0) { e = 2; break; }
                pieno += n;
                if (n > 0 && pieno < PEZZO) continue;
                if (!aperto) {
                    if (f_open(f, p.scheda, FA_WRITE | FA_CREATE_ALWAYS) != FR_OK) { e = 3; break; }
                    aperto = true;
                }
                UINT k = 0;
                if (pieno > 0 && (f_write(f, buf, pieno, &k) != FR_OK || k != pieno)) { e = 3; break; }
                pieno = 0;
                if (n == 0) break;
            }
            if (aperto && f_close(f) != FR_OK && e == 0) e = 3;
            tenuto.Lascia();
            delete d;
            Finito(e);
        }
        free(buf);
        delete f;
        delete i;
    }
    void Size(const char *arg) {
        Posto p;
        FILINFO *i = new FILINFO;
        if (*arg == 0) Di("501 Syntax error in parameters or arguments.");
        else if (i == nullptr || !Dove(qui_, arg, &p) || CheCos(p, i) == 0) Di("550 Requested action not taken.");
        else Di("213 %lu", (unsigned long)i->fsize);
        delete i;
    }

    int Toccabile(const char *arg, Posto *p) {
        FILINFO *i = new FILINFO;
        const int c = i != nullptr && Dove(qui_, arg, p) && p->elementi >= 2 ? CheCos(*p, i) : 0;
        delete i;
        return c != 0 && InUso(p->scheda, c == 2) ? 0 : c;
    }
    void Dele(const char *arg) {
        Posto p;
        if (*arg == 0) Di("501 Syntax error in parameters or arguments.");
        else Di(Toccabile(arg, &p) == 1 && f_unlink(p.scheda) == FR_OK ? "250 Requested file action okay, completed." : "550 Requested action not taken.");
    }
    void Rmd(const char *arg) {
        Posto p;
        if (*arg == 0) Di("501 Syntax error in parameters or arguments.");
        else Di(Toccabile(arg, &p) == 2 && f_unlink(p.scheda) == FR_OK ? "250 Requested file action okay, completed." : "550 Requested action not taken.");
    }
    void Mkd(const char *arg) {
        Posto p;
        if (*arg == 0) Di("501 Syntax error in parameters or arguments.");
        else if (!Dove(qui_, arg, &p) || p.elementi < 2 || f_mkdir(p.scheda) != FR_OK) Di("553 Requested action not taken.");
        else Di("257 \"%s%s%s\" created.", qui_, qui_[1] ? "/" : "", arg);
    }
    void Rnfr(const char *arg) {
        if (*arg == 0) { Di("501 Syntax error in parameters or arguments."); return; }
        snprintf(da_nome_, sizeof(da_nome_), "%s", arg);
        Di("350 Requested file action pending further information.");
    }
    void Rnto(const char *arg) {
        Posto da, a;
        if (da_nome_[0] == 0) { Di("503 Bad sequence of commands."); return; }
        if (*arg == 0) Di("501 Syntax error in parameters or arguments.");
        else {
            const int c = Toccabile(da_nome_, &da);


            bool bene = c != 0 && Dove(qui_, arg, &a) && a.elementi >= 2 && !Nascosto(a.scheda, c == 2);
            if (bene) {
                const size_t u = strcspn(da.scheda, ":"), l = strlen(da.scheda);
                bene = u == strcspn(a.scheda, ":") && strncasecmp(da.scheda, a.scheda, u) == 0
                       && (strncasecmp(da.scheda, a.scheda, l) != 0 || a.scheda[l] != '/')
                       && !AltroAperto(a.scheda, c == 2, false)
                       && f_rename(da.scheda, a.scheda) == FR_OK;
            }
            Di(bene ? "250 Requested file action okay, completed." : "450 Requested file action not taken.");
        }
        da_nome_[0] = 0;
    }

    static const unsigned PEZZO = 16384;
    Filo &f_;
    u8 ip_[4], mio_[4] = {0, 0, 0, 0};
    u16 porta_, sua_ = 0;
    char qui_[VIA], da_nome_[VIA];
    bool dentro_ = false, basta_ = false, attiva_ = false;
    CSocket *ascolta_ = nullptr;
};

void ServiFtp(Filo &f, const u8 ip[4], u16 porta) {
    Ftp *s = new Ftp(f, ip, porta);
    if (s != nullptr) s->Vai();
    delete s;
}

#include "bmc_c64u_web.inc"

Porta *porte[3];
Ident *ident = nullptr;

}

using namespace c64u_srv;

extern "C" void bmc_c64u_servizi_avvia(void) {
    if (ident != nullptr) return;
    ident = new Ident();
    porte[0] = new Porta(DMA, 64, 1, ServiDma, nullptr);
    porte[1] = new Porta(FTP, 21, 4, ServiFtp, "421 Too many FTP connections, try again later.\r\n");
    porte[2] = new Porta(WEB, 80, 4, ServiWeb, nullptr);
}

extern "C" void c64u_servizi_imposta(int id, int dma, int ftp, int web, const char *p) {
    lucchetto.Acquire();
    snprintf(parola, sizeof(parola), "%s", p != nullptr ? p : "");
    lucchetto.Release();
    acceso[IDENT] = id;
    acceso[DMA] = dma;
    acceso[FTP] = ftp;
    acceso[WEB] = web;
}



extern "C" int c64u_servizi_in_fila(void) { return fila_quanti != 0; }

extern "C" struct c64u_fa *c64u_servizi_prendi(void) {
    if (fila_quanti == 0) return nullptr;
    lucchetto.Acquire();
    c64u_fa *f = fila;
    if (f != nullptr) {
        fila = f->dopo;
        if (fila == nullptr) fila_coda = nullptr;
        fila_byte = fila_byte - f->n;
        fila_quanti = fila_quanti - 1;
    }
    lucchetto.Release();
    return f;
}

extern "C" void c64u_servizi_fatta(struct c64u_fa *f) {
    lucchetto.Acquire();
    const bool via = f->via != 0;
    if (!via) f->fatta = 1;
    lucchetto.Release();
    if (via) Butta(f);
}
