
























#if 0
#include "c64u_macchina.h"

#include <cstdlib>
#include <algorithm>
#include <dirent.h>
#include <strings.h>

extern "C" {
uint8_t c64u_vice_leggi(uint16_t a, int ultimax, int solo_ram);
void c64u_vice_scrivi(uint16_t a, uint8_t v, int ultimax, int solo_ram);
int c64u_vice_riga(int r);
void c64u_vice_reset(void);
uint64_t c64u_vice_clk(void);
long c64u_vice_hz(void);




int c64u_ponte_attivo = 0;
void c64u_ponte_avvia(void);
void c64u_ponte_passo(void);
int c64u_ponte_cpu_ferma(void);
void c64u_ponte_limite(void);
int c64u_ponte_accendi(int on);
int c64u_ponte_bottone(int giu);
const char* c64u_ponte_stato(void);

void c64u_fw_impostazioni(int reu_modo, int reu_kb, int audio, int uci) __attribute__((weak));
}

namespace {





struct C64Vice : LatoC64 {
    Macchina* m = nullptr;
    uint8_t modo = 0, stop = 0, stop_modo = 0;
    bool solo_ram = false, in_reset = false;
    uint64_t letture = 0, scritture = 0, reset = 0;
    static constexpr uint64_t COSTO_DMA = 101;
    uint8_t dma_leggi(uint16_t a) override {
        letture++;
        m->now += COSTO_DMA;
        return c64u_vice_leggi(a, (modo & 0x02) != 0, solo_ram);
    }
    void dma_scrivi(uint16_t a, uint8_t v) override {
        scritture++;
        m->now += COSTO_DMA;
        c64u_vice_scrivi(a, v, (modo & 0x02) != 0, solo_ram);
    }
    uint8_t tastiera(uint8_t sel) override {
        uint8_t v = 0xFF;
        for (int r = 0; r < 8; r++)
            if (!(sel & (1 << r))) v &= (uint8_t)~c64u_vice_riga(r);
        return v;
    }
    void dma_solo_ram(bool on) override { solo_ram = on; }
    bool cartuccia(uint8_t off) override { return off <= 3; }
    uint8_t cart_leggi(uint8_t off) override {
        switch (off) {
        case 0: return (uint8_t)((modo & 0x12) | (in_reset ? 0x04 : 0));
        case 1: return (uint8_t)((stop & 1) | ((stop & 1) << 1));
        case 2: return stop_modo;
        default: return (uint8_t)(0x01 | (in_reset ? 0x10 : 0));
        }
    }
    void cart_scrivi(uint8_t off, uint8_t v) override {
        switch (off) {
        case 0:
            if (v & 0x04) in_reset = true;
            else if (v & 0x08) {
                if (in_reset) { in_reset = false; reset++; c64u_vice_reset(); }
            } else modo = (uint8_t)(v & 0x12);
            break;
        case 1: stop = (uint8_t)(v & 1); break;
        case 2: stop_modo = (uint8_t)(v & 3); break;
        default: break;
        }
    }

    bool imp_da_vedere = false;
    void fw_imposta() override { imp_da_vedere = true; }
};

Macchina* M = nullptr;
rv32::Cpu<Macchina>* CPU = nullptr;
C64Vice V64;
GiroAVuoto GIRO;
bool SALTA = true;
std::string FLASH, FIRMWARE, STATO = "spento";
std::string SCELTO;
uint64_t HZ = 985248, SALTATO = 0, CAMBI_SALVATI = 0, ULTIMO_CAMBIO = 0;
size_t STAMPATO = 0;
bool FINITO = false;









uint64_t CLK_PRIMA = 0, CLK_TOLTO = 0;
uint64_t tempo_c64() {
    const uint64_t c = c64u_vice_clk();
    if (c < CLK_PRIMA) CLK_TOLTO += CLK_PRIMA - c;
    CLK_PRIMA = c;
    return c + CLK_TOLTO;
}







const uint32_t CAPACITA = 0x24240226u;










const uint64_t SPEGNI_DOPO = CLOCK_HZ / 100, TACE_DA = CLOCK_HZ / 1000;
int VOLUTO[4] = {-1, -1, -1, -1}, PORTATO[4] = {-1, -1, -1, -1};
uint64_t VOLUTO_DA[4] = {0, 0, 0, 0}, IMP_ULTIMA = 0, IMP_SCRITTURE = 0;
uint8_t BASE_DETTA = 0, TIPO_DETTO = 0;

void azzera_impostazioni() {
    for (int k = 0; k < 4; k++) VOLUTO[k] = PORTATO[k] = -1;
    IMP_ULTIMA = IMP_SCRITTURE = 0;
    BASE_DETTA = TIPO_DETTO = 0;
}

void impostazioni() {
    Macchina& m = *M;
    const Macchina::Impostazioni& i = m.imp;
    if (i.scritture != IMP_SCRITTURE) { IMP_SCRITTURE = i.scritture; IMP_ULTIMA = m.now; }
    const uint8_t s = i.visti;
    const bool qui = i.uci_base == 0x46;
    if ((s & Macchina::VISTO_BASE) && i.uci && !qui && i.uci_base != BASE_DETTA) {
        BASE_DETTA = i.uci_base;
        std::printf("[C64U] dal firmware: la Command Interface a $%04X, non ancora (quella del VICE e' a $DF1C)\n",
                    0xDE00u + i.uci_base * 4u + 4u);
    }
    if (i.tipo != 0 && i.tipo != 0x1F && i.tipo != TIPO_DETTO) {
        TIPO_DETTO = i.tipo;
        std::printf("[C64U] dal firmware: la cartuccia di tipo $%02X non c'e' ancora nel ponte\n", i.tipo);
    }

    const int ora[4] = {i.tipo == 0x1F ? 2 : (i.reu ? 1 : 0), (s & Macchina::VISTO_MISURA) ? (128 << (i.misura & 7)) : -1,
                        (int)i.audio, (i.uci && qui) ? 1 : 0};
    int nuovo[4];
    bool attende = false, porta = false;
    for (int k = 0; k < 4; k++) {
        if (ora[k] != VOLUTO[k]) { VOLUTO[k] = ora[k]; VOLUTO_DA[k] = m.now; }
        nuovo[k] = PORTATO[k];
        if (VOLUTO[k] == PORTATO[k]) continue;
        if (m.now - IMP_ULTIMA < TACE_DA || (k != 1 && VOLUTO[k] == 0 && m.now - VOLUTO_DA[k] < SPEGNI_DOPO)) {
            attende = true;
            continue;
        }
        nuovo[k] = VOLUTO[k];
        porta = true;
    }
    V64.imp_da_vedere = attende;
    if (!porta) return;
    static const char* const MODI[3] = {"Disabled", "Enabled", "GeoRAM Mode"};
    char kb[16] = "-";
    if (nuovo[1] > 0) std::snprintf(kb, sizeof kb, "%d KB", nuovo[1]);
    std::printf("[C64U] dal firmware: RAM Expansion Unit %s, REU Size %s, Ultimate Audio %s, Command Interface %s\n",
                nuovo[0] >= 0 ? MODI[nuovo[0]] : "-", kb, nuovo[2] < 0 ? "-" : (nuovo[2] ? "Enabled" : "Disabled"),
                nuovo[3] < 0 ? "-" : (nuovo[3] ? "Enabled" : "Disabled"));
    for (int k = 0; k < 4; k++) PORTATO[k] = nuovo[k];
    if (c64u_fw_impostazioni) c64u_fw_impostazioni(nuovo[0], nuovo[1], nuovo[2], nuovo[3]);
}


void salva_flash() {
    if (!M || FLASH.empty()) return;
    SpiFlash& f = M->flash;
    FILE* fp = std::fopen(FLASH.c_str(), "r+b");
    bool tutta = false;
    if (fp) {
        std::fseek(fp, 0, SEEK_END);
        tutta = std::ftell(fp) != (long)f.mem.size();
    }
    if (!fp || tutta) {
        if (fp) std::fclose(fp);
        fp = std::fopen(FLASH.c_str(), "wb");
        if (!fp) { std::printf("[C64U] non scrivo la flash %s\n", FLASH.c_str()); return; }
        std::fwrite(f.mem.data(), 1, f.mem.size(), fp);
        std::fclose(fp);
        std::fill(f.sporchi.begin(), f.sporchi.end(), 0);
        CAMBI_SALVATI = f.cambi;
        std::printf("[C64U] la flash scritta tutta in %s\n", FLASH.c_str());
        return;
    }
    unsigned n = 0;
    for (size_t s = 0; s < f.sporchi.size(); s++) {
        if (!f.sporchi[s]) continue;
        std::fseek(fp, (long)(s << 12), SEEK_SET);
        std::fwrite(&f.mem[s << 12], 1, 4096, fp);
        f.sporchi[s] = 0;
        n++;
    }
    std::fclose(fp);
    CAMBI_SALVATI = f.cambi;
    std::printf("[C64U] la flash: %u settori scritti in %s\n", n, FLASH.c_str());
}


void fine() {
    if (FINITO) return;
    FINITO = true;



    if (!M) return;
    std::printf("\n[C64U] fine: tempo del firmware %.3f s (saltato %.3f s), %llu istruzioni, DMA %llu letture %llu scritture, %llu reset del C64\n",
                (double)M->now / CLOCK_HZ, (double)SALTATO / CLOCK_HZ, (unsigned long long)CPU->insns, (unsigned long long)V64.letture,
                (unsigned long long)V64.scritture, (unsigned long long)V64.reset);
    if (M->flash.cambi != CAMBI_SALVATI) salva_flash();
    std::fflush(stdout);
}

void spegni() {
    if (M && M->flash.cambi != CAMBI_SALVATI) salva_flash();
    c64u_ponte_attivo = 0;
    delete CPU;
    delete M;
    CPU = nullptr;
    M = nullptr;
    V64 = C64Vice();
    STATO = "spento";
}


bool carica(const char* fw, const char* fl, bool hdmi, bool salta, uint32_t caps) {
    FILE* f = std::fopen(fw, "rb");
    if (!f) { std::printf("[C64U] non apro il firmware %s\n", fw); STATO = "niente firmware"; return false; }
    std::vector<uint8_t> d;
    { std::vector<uint8_t> b(65536); size_t n; while ((n = std::fread(b.data(), 1, b.size(), f)) > 0) d.insert(d.end(), b.begin(), b.begin() + (long)n); }
    std::fclose(f);
    Macchina* m = new Macchina(caps);
    const uint32_t partenza = carica_firmware(m->ram, d, false);
    if (!partenza) { std::printf("[C64U] %s: nessuna applicazione dentro\n", fw); delete m; STATO = "firmware non valido"; return false; }
    M = m;
    V64 = C64Vice();
    V64.m = M;
    azzera_impostazioni();
    M->c64 = &V64;
    if (!hdmi) M->t0[0x10100400u].regs[0x00].valore = 0x00;
    FIRMWARE = fw;
    FLASH = fl ? fl : "";
    CAMBI_SALVATI = 0;
    if (!FLASH.empty()) {
        FILE* ff = std::fopen(FLASH.c_str(), "rb");
        if (ff) {
            const bool ok = std::fread(M->flash.mem.data(), 1, M->flash.mem.size(), ff) == M->flash.mem.size();
            std::fclose(ff);
            if (!ok) std::fill(M->flash.mem.begin(), M->flash.mem.end(), 0xFF);
            std::printf("[C64U] flash letta da %s: %s\n", FLASH.c_str(), ok ? "16 MiB" : "CORTA, la tengo cancellata");
        } else std::printf("[C64U] flash: %s non c'e', parte cancellata\n", FLASH.c_str());
    }
    SALTA = salta;
    GIRO = trova_giro_a_vuoto(M->ram);
    HZ = (uint64_t)c64u_vice_hz();
    if (!HZ) HZ = 985248;
    CPU = new rv32::Cpu<Macchina>(partenza);
    M->now = tempo_c64() * CLOCK_HZ / HZ;
    SALTATO = 0;
    STAMPATO = 0;
    FINITO = false;
    c64u_ponte_attivo = 1;
    STATO = "acceso";
    std::printf("[C64U] il firmware %s: partenza 0x%08x, il C64 a %llu Hz, HDMI %s, il giro a vuoto %s%s\n", fw, partenza,
                (unsigned long long)HZ, hdmi ? "collegato" : "staccato", GIRO.pc ? "trovato" : "NON trovato", SALTA ? ", saltato" : "");
    return true;
}



std::vector<std::string> elenco_firmware() {
    std::vector<std::string> v;
    DIR* d = opendir("/C64U");
    if (!d) return v;
    while (struct dirent* e = readdir(d)) {
        const char* n = e->d_name;
        const size_t l = std::strlen(n);
        if (l < 5 || n[0] == '.') continue;
        if (strcasecmp(n + l - 4, ".ue2") != 0 && strcasecmp(n + l - 4, ".cfw") != 0) continue;
        v.push_back(n);
    }
    closedir(d);
    std::sort(v.begin(), v.end(), [](const std::string& a, const std::string& b) { return strcasecmp(a.c_str(), b.c_str()) < 0; });
    return v;
}


bool trova_firmware(std::string& nome) {
    const std::vector<std::string> v = elenco_firmware();
    if (v.empty()) return false;
    std::string scelto = v[0];
    for (const std::string& n : v)
        if (!SCELTO.empty() && strcasecmp(n.c_str(), SCELTO.c_str()) == 0) scelto = n;
    nome = "/C64U/" + scelto;
    return true;
}




std::string flash_di(const std::string& fw) {
    const std::string f = fw + ".flash";
    FILE* p = std::fopen(f.c_str(), "rb");
    if (p) { std::fclose(p); return f; }
    const std::vector<std::string> v = elenco_firmware();
    if (!v.empty() && fw == "/C64U/" + v[0]) {
        FILE* a = std::fopen("/C64U/flash.bin", "rb");
        if (a) {
            std::vector<uint8_t> b(16u << 20);
            const size_t n = std::fread(b.data(), 1, b.size(), a);
            std::fclose(a);
            FILE* c = n == b.size() ? std::fopen(f.c_str(), "wb") : nullptr;
            if (c) {
                const bool ok = std::fwrite(b.data(), 1, n, c) == n;
                std::fclose(c);
                std::printf("[C64U] la flash di prima (/C64U/flash.bin) va a %s: %s\n", fw.c_str(), ok ? "copiata" : "NON copiata");
            }
        }
    }
    return f;
}


}

extern "C" void c64u_ponte_avvia(void) {













}



extern "C" int c64u_ponte_accendi(int on) {




    if (!on) {
        if (M) spegni();
        return 0;
    }
    if (M) return 0;
    std::string fw;
    if (!trova_firmware(fw)) { STATO = "niente firmware in /C64U"; std::printf("[C64U] nella cartella /C64U non c'e' un .ue2 o .cfw\n"); return -1; }
    const std::string fl = flash_di(fw);
    std::printf("[C64U] il firmware scelto: %s, la flash %s\n", fw.c_str(), fl.c_str());
    return carica(fw.c_str(), fl.c_str(), false, true, CAPACITA) ? 0 : -1;

}


extern "C" int c64u_ponte_bottone(int giu) {
    if (!M) return 0;
    M->itu.bottone = giu != 0;
    return 1;
}

extern "C" const char* c64u_ponte_stato(void) {
    return STATO.c_str();
}


extern "C" void c64u_ponte_scegli(const char* nome) {
    SCELTO = nome ? nome : "";
}

extern "C" int c64u_ponte_elenco(char (*nomi)[64], int max) {





    const std::vector<std::string> v = elenco_firmware();
    int n = 0;
    for (const std::string& s : v) {
        if (n >= max) break;
        std::snprintf(nomi[n++], 64, "%s", s.c_str());
    }
    return n;

}

extern "C" void c64u_ponte_passo(void) {
    if (!M) return;





    static uint64_t clk_visto = ~(uint64_t)0;
    const uint64_t clk = tempo_c64();



    if (clk == clk_visto) return;
    clk_visto = clk;
    Macchina& m = *M;
    rv32::Cpu<Macchina>& cpu = *CPU;
    const uint64_t obiettivo = clk * CLOCK_HZ / HZ;
    while (m.now < obiettivo) {
        if (m.itu.corre && m.now >= m.itu.next_pulse) m.itu.sync(m.now, m.irq);
        if (!m.wifi.coda.empty()) m.wifi.tick(m.now);
        m.irq.high_src = (uint8_t)((m.irq.high_src & ~0x08) | ((m.wifi.status() & 7) ? 0x08 : 0));
        cpu.meip = m.irq.line();
        if (SALTA && a_vuoto(cpu, GIRO, m.ram)) {
            uint64_t t = obiettivo;
            if (m.itu.corre) t = std::min(t, m.itu.next_pulse);
            if (!m.wifi.coda.empty() && m.wifi.rx_valid && !m.wifi.len_valid) t = std::min(t, m.wifi.coda.front().quando);
            if (t > m.now) {
                SALTATO += t - m.now;
                m.now = t;
                continue;
            }
        }
        m.pc_ora = cpu.pc;
        cpu.step(m);
        m.now += CLOCKS_PER_INSN;
    }
    if (V64.imp_da_vedere) impostazioni();









    for (;;) {
        const size_t a_capo = m.console.find('\n', STAMPATO);
        if (a_capo == std::string::npos) break;
        size_t n = a_capo - STAMPATO;
        if (n > 0 && m.console[STAMPATO + n - 1] == '\r') n--;
        std::printf("[C64U-FW] %.*s\n", (int)n, m.console.data() + STAMPATO);
        STAMPATO = a_capo + 1;
    }
    if (m.console.size() > 65536) {
        const size_t via = m.console.size() - 32768;
        m.console.erase(0, via);
        STAMPATO = STAMPATO > via ? STAMPATO - via : 0;
    }
    if (m.flash.cambi != CAMBI_SALVATI) {
        static uint64_t visti = 0;
        if (m.flash.cambi != visti) { visti = m.flash.cambi; ULTIMO_CAMBIO = m.now; }
        else if (m.now - ULTIMO_CAMBIO > CLOCK_HZ) salva_flash();
    }

}

extern "C" int c64u_ponte_cpu_ferma(void) {
    return M && (V64.stop || V64.in_reset);
}

extern "C" void c64u_ponte_limite(void) {
    fine();
}
#endif
