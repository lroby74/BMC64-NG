










#pragma once
#include "c64u_rv32.h"

#include <algorithm>
#include <ctime>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

static const uint32_t APP_BASE = 0x00030000u, CRT0_FIRST_INSN = 0x30047073u, IO_BIT = 1u << 28, RAM_SIZE = 64u << 20;
static const uint64_t CLOCK_HZ = 100000000ull, CLOCKS_PER_INSN = 4;

struct Irq {
    bool global_en = true;
    uint8_t mask = 0, edge_mask = 0x85, flags = 0, level = 0, high_en = 0, high_src = 0;
    void pulse(int b) { flags |= (uint8_t)((1u << b) & edge_mask & ~level); }
    uint8_t active() const { return (uint8_t)((flags | (level & ~edge_mask)) & mask); }
    uint8_t high_active() const { return high_src & high_en; }
    void clear(uint8_t b) { flags &= (uint8_t)~b; }
    bool line() const { return global_en && (active() || high_active()); }
};

struct Itu {
    uint32_t caps;
    uint8_t timer = 0;
    uint64_t timer_written = 0;
    bool en = false, sel = false;
    uint16_t val = 0x8000;
    uint32_t frozen = 0;
    bool corre = false;
    uint64_t next_pulse = 0;
    bool bottone = false;
    explicit Itu(uint32_t c) : caps(c) {}
    uint8_t timer_value(uint64_t now) const {
        uint64_t steps = (now - timer_written) / (CLOCK_HZ / 1000000 * 5);
        return steps >= timer ? 0 : (uint8_t)(timer - steps);
    }
    uint32_t reload() const { return ((uint32_t)val << 8) | 0xFF; }
    uint32_t cnt(uint64_t now) const { return corre ? (uint32_t)(next_pulse - 1 - now) : frozen; }
    void write_en(uint8_t v, uint64_t now) {
        uint32_t c = en ? cnt(now) : reload();
        en = v & 1;
        sel = v & 2;
        frozen = c;
        corre = en && !sel;
        if (corre) next_pulse = now + c + 1;
    }
    void sync(uint64_t now, Irq& irq) {
        if (corre && now >= next_pulse) {
            irq.pulse(0);
            uint64_t period = (uint64_t)reload() + 1;
            next_pulse = now + period - (now - next_pulse) % period;
        }
    }
    uint8_t read(uint32_t off, uint64_t now, Irq& irq) {
        sync(now, irq);
        off &= 0x3F;
        switch (off) {
        case 0x00: return irq.global_en;
        case 0x01: return irq.mask;
        case 0x03: return irq.edge_mask;
        case 0x05: return irq.active();
        case 0x27: return irq.high_en;
        case 0x28: return irq.high_active();
        case 0x06: return timer_value(now);
        case 0x07: return (uint8_t)(en | (sel << 1));
        case 0x08: return (uint8_t)(cnt(now) >> 8);
        case 0x09: return (uint8_t)cnt(now);
        case 0x0A: return (uint8_t)(bottone << 6);
        case 0x0B: return 0x26;
        case 0x0C: case 0x0D: case 0x0E: case 0x0F: return (uint8_t)(caps >> (8 * (3 - (off - 0x0C))));
        case 0x22: return (uint8_t)((now / (CLOCK_HZ / 1000)) >> 8);
        case 0x23: return (uint8_t)(now / (CLOCK_HZ / 1000));
        default:
            if (off >= 0x10 && off <= 0x1F && (off & 3) == 2) return 0x40;
            return 0;
        }
    }
    void write(uint32_t off, uint8_t v, uint64_t now, Irq& irq, std::string& console) {
        sync(now, irq);
        off &= 0x3F;
        switch (off) {
        case 0x00: irq.global_en = v & 1; break;
        case 0x01: irq.mask |= v; break;
        case 0x02: irq.mask &= (uint8_t)~v; break;
        case 0x04: irq.clear(v); break;
        case 0x06: timer = v; timer_written = now; break;
        case 0x07: write_en(v, now); break;
        case 0x08: val = (uint16_t)((val & 0x00FF) | (v << 8)); break;
        case 0x09: val = (uint16_t)((val & 0xFF00) | v); break;
        case 0x1F: if (v == 0x49) console += "\n[early trap]\n"; break;
        case 0x27: irq.high_en = v; break;
        default:
            if (off >= 0x10 && off <= 0x1F && (off & 3) == 0) console.push_back((char)v);
            break;
        }
    }
};



enum class Tipo { Const, Latch, Ram, Stop };
struct Reg {
    Tipo tipo;
    uint8_t valore, maschera;
};
struct Pagina {
    const char* nome;
    std::map<uint32_t, Reg> regs;
};

static std::map<uint32_t, Pagina> pagine_t0() {
    std::map<uint32_t, Pagina> p;


    p[0x10040000] = {"c64-cart", {{0x00, {Tipo::Latch, 0, 0xFF}}, {0x01, {Tipo::Stop, 0, 0x01}}, {0x02, {Tipo::Latch, 0, 0x03}},
                                  {0x03, {Tipo::Const, 0x01, 0}}, {0x05, {Tipo::Ram, 0, 0xFF}}, {0x07, {Tipo::Latch, 0, 0x01}},
                                  {0x08, {Tipo::Latch, 0, 0x01}}, {0x09, {Tipo::Latch, 0x07, 0x07}}, {0x0C, {Tipo::Latch, 0x01, 0x05}},
                                  {0x0D, {Tipo::Latch, 0, 0x01}}, {0x0E, {Tipo::Latch, 0, 0x01}}}};

    p[0x10100000] = {"u2pio", {{0x0C, {Tipo::Const, 0x17 << 3, 0}}, {0x0D, {Tipo::Latch, 0, 0x01}}, {0x0F, {Tipo::Latch, 0, 0x01}}}};
    p[0x10100100] = {"ddr2-phy", {}};
    p[0x10100200] = {"clockmeas", {}};

    p[0x10100400] = {"u64io", {{0x00, {Tipo::Const, 0x04, 0}}, {0x02, {Tipo::Const, 0x00, 0}}, {0x03, {Tipo::Const, 0x03, 0}},
                               {0x06, {Tipo::Const, 0xFF, 0}}, {0x07, {Tipo::Const, 0x01, 0}}, {0x0B, {Tipo::Const, 0xFF, 0}}}};
    p[0x10100600] = {"led-strip", {}};
    p[0x10100800] = {"blingboard", {{0x02, {Tipo::Const, 0x04, 0}}}};
    p[0x10100900] = {"blingboard-leds", {}};
    p[0x10200000] = {"mmcm", {}};

    p[0x10100700] = {"i2c", {}};


    p[0x10028000] = {"iec", {{0x00, {Tipo::Const, 0x25, 0}}, {0x01, {Tipo::Const, 0x01, 0}}, {0x02, {Tipo::Const, 0x01, 0}}}};





    for (uint32_t a = 0x10020000u; a < 0x10028000u; a += 0x100) p[a] = {"drive", {}};
    for (uint32_t a = 0x10044000u; a < 0x10045000u; a += 0x100) p[a] = {"uci", {}};
    for (uint32_t a = 0x10048000u; a < 0x1004A000u; a += 0x100) p[a] = {"sampler", {}};
    for (uint32_t a = 0x1004C000u; a < 0x1004D000u; a += 0x100) p[a] = {"eeprom", {}};
    for (uint32_t a : {0x10060000u, 0x10060100u, 0x10060300u, 0x10060400u, 0x10060500u, 0x10060600u, 0x10060800u, 0x10100300u,
                       0x10100500u})
        if (!p.count(a)) p[a] = {"t0-razwi", {}};
    return p;
}



static bool pagina_ram(uint32_t pg) {
    return (pg >= 0x10080000u && pg <= 0x10080800u) || (pg >= 0x10180000u && pg < 0x1018D000u) ||
           (pg >= 0x10028800u && pg < 0x10029000u);
}







struct LatoC64 {
    virtual ~LatoC64() {}
    virtual uint8_t dma_leggi(uint16_t a) = 0;
    virtual void dma_scrivi(uint16_t a, uint8_t v) = 0;
    virtual uint8_t tastiera(uint8_t colonne) = 0;
    virtual void dma_solo_ram(bool) {}


    virtual bool cartuccia(uint8_t) { return false; }
    virtual uint8_t cart_leggi(uint8_t) { return 0; }
    virtual void cart_scrivi(uint8_t, uint8_t) {}


    virtual void fw_imposta() {}
};

struct DmaStub : LatoC64 {
    uint8_t tasti[8] = {0};
    std::vector<uint8_t> mem = std::vector<uint8_t>(0x10000, 0);
    uint16_t raster = 0;
    uint8_t dma_leggi(uint16_t a) override { return read(a); }
    void dma_scrivi(uint16_t a, uint8_t v) override { mem[a] = v; }
    uint8_t tastiera(uint8_t sel) override {
        uint8_t v = 0xFF;
        for (int r = 0; r < 8; r++) if (!(sel & (1 << r))) v &= (uint8_t)~tasti[r];
        return v;
    }
    uint8_t read(uint16_t a) {
        if (a == 0xD012) raster = (uint16_t)((raster + 1) % 312);
        if (a == 0xD011) return (uint8_t)((mem[0xD011] & 0x7F) | ((raster >> 8) << 7));
        if (a == 0xD012) return (uint8_t)raster;
        if (a == 0xD019) return 0;
        if (a == 0xDC00) return 0xFF;
        if (a == 0xDC01) {
            uint8_t v = 0xFF;
            for (int r = 0; r < 8; r++) if (!(mem[0xDC00] & (1 << r))) v &= (uint8_t)~tasti[r];
            return v;
        }
        if (a == 0xDC01) return 0xFF;
        if (a >= 0xD400 && a <= 0xD7FF) return 0;
        return mem[a];
    }
};






struct SpiFlash {
    std::vector<uint8_t> mem = std::vector<uint8_t>(16u << 20, 0xFF);
    bool force = false, level = true, wel = false;
    std::vector<uint8_t> in;
    uint32_t addr = 0;
    uint64_t programmati = 0, cancellati = 0;
    static constexpr uint32_t MASK = (16u << 20) - 1;

    std::vector<uint8_t> sporchi = std::vector<uint8_t>(4096, 0);
    uint64_t cambi = 0;
    void sporca(uint32_t a, uint32_t n) {
        for (uint32_t s = (a & MASK) >> 12; s <= ((a & MASK) + n - 1) >> 12 && s < 4096; s++) sporchi[s] = 1;
        cambi++;
    }
    void cancella(uint32_t base, uint32_t n) {
        std::memset(&mem[base & MASK & ~(n - 1)], 0xFF, n);
        sporca(base & ~(n - 1), n);
        cancellati++;
    }
    void fine_frame() {
        if (in.empty()) return;
        const uint8_t op = in[0];
        const size_t n = in.size();
        if (op == 0x06) wel = true;
        else if (op == 0x04 || op == 0x66 || op == 0x99) wel = false;
        else if (op == 0x02 || op == 0x12 || op == 0x01 || op == 0x31 || op == 0x11) wel = false;
        else if (wel && op == 0x20 && n >= 4) { cancella(addr, 4096); wel = false; }
        else if (wel && op == 0x21 && n >= 5) { cancella(addr, 4096); wel = false; }
        else if (wel && op == 0x52 && n >= 4) { cancella(addr, 32768); wel = false; }
        else if (wel && op == 0xD8 && n >= 4) { cancella(addr, 65536); wel = false; }
        else if (wel && (op == 0xC7 || op == 0x60)) { std::memset(mem.data(), 0xFF, mem.size()); sporca(0, 16u << 20); cancellati++; wel = false; }
        in.clear();
    }
    uint8_t xfer(uint8_t mosi) {
        if (force && level) return 0xFF;
        if (!force) in.clear();
        const size_t i = in.size();
        in.push_back(mosi);
        const uint8_t op = in[0];
        uint8_t miso = 0xFF;
        auto indirizzo = [&](size_t primo, size_t ultimo) {
            if (i == primo) addr = 0;
            if (i >= primo && i <= ultimo) { addr = (addr << 8) | mosi; return true; }
            return false;
        };
        if (i > 0) switch (op) {
        case 0x9F: { static const uint8_t id[3] = {0xEF, 0x40, 0x18}; miso = i <= 3 ? id[i - 1] : 0xFF; break; }
        case 0x05: miso = wel ? 0x02 : 0x00; break;
        case 0x35: case 0x15: miso = 0x00; break;
        case 0x4B: { static const uint8_t uid[8] = {0xD2, 0x64, 0x14, 0x41, 0x4E, 0x47, 0x30, 0x01}; miso = (i >= 5 && i < 13) ? uid[i - 5] : 0xFF; break; }
        case 0x03: if (!indirizzo(1, 3)) { miso = mem[addr & MASK]; addr++; } break;
        case 0x0B: if (!indirizzo(1, 3) && i >= 5) { miso = mem[addr & MASK]; addr++; } break;
        case 0x13: if (!indirizzo(1, 4)) { miso = mem[addr & MASK]; addr++; } break;
        case 0x02: if (!indirizzo(1, 3) && wel) { const uint32_t p = ((addr & ~0xFFu) | ((addr + (uint32_t)(i - 4)) & 0xFF)) & MASK; mem[p] &= mosi; sporca(p, 1); programmati++; } break;
        case 0x12: if (!indirizzo(1, 4) && wel) { const uint32_t p = ((addr & ~0xFFu) | ((addr + (uint32_t)(i - 5)) & 0xFF)) & MASK; mem[p] &= mosi; sporca(p, 1); programmati++; } break;
        case 0x20: case 0x52: case 0xD8: indirizzo(1, 3); break;
        case 0x21: indirizzo(1, 4); break;
        case 0x90: if (!indirizzo(1, 3)) miso = ((i - 4) & 1) ? 0x17 : 0xEF; break;
        case 0xAB: if (i >= 4) miso = 0x17; break;
        default: break;
        }
        if (!force) fine_frame();
        return miso;
    }
    void ctrl(uint8_t v) {
        const bool prima = force && !level;
        force = v & 1;
        level = v & 2;
        const bool dopo = force && !level;
        if (prima && !dopo) fine_frame();
        if (!prima && dopo) in.clear();
    }
    uint8_t read(uint32_t off) {
        switch (off & 0x0C) {
        case 0x0: return xfer(0xFF);
        case 0x4: return 0x01;
        case 0x8: return (uint8_t)(0x04 | (level << 1) | force);
        default: return 0x00;
        }
    }
    void write(uint32_t off, uint8_t v) {
        switch (off & 0x0C) {
        case 0x0: xfer(v); break;
        case 0x8: ctrl(v); break;
        default: break;
        }
    }
};








struct WifiStub {
    std::vector<uint8_t>* ram = nullptr;
    uint16_t divisore = 0;
    uint8_t en = 0, flow = 0;
    bool overflow = false, len_valid = false, tx_ready = true, rx_valid = false, radio = false;
    uint32_t tx_addr = 0, rx_addr = 0;
    uint16_t tx_len = 0, rx_len = 0;
    uint8_t power_mode = 0, last_state = 1, wake = 0;
    struct Risposta { uint64_t quando; std::vector<uint8_t> dati; };
    std::vector<Risposta> coda;
    uint64_t comandi = 0, risposte = 0;
    uint8_t status() const {
        uint8_t rx_irq = (en & 1) && len_valid, tx_irq = (en & 2) && tx_ready, buf_irq = (en & 4) && !rx_valid;
        return (uint8_t)(rx_irq | (tx_irq << 1) | (buf_irq << 2) | (overflow << 3) | (len_valid << 5) | (tx_ready << 6) | (!rx_valid << 7));
    }
    static void metti16(std::vector<uint8_t>& d, size_t o, uint16_t v) { d[o] = (uint8_t)v; d[o + 1] = (uint8_t)(v >> 8); }
    void rispondi(const uint8_t* h, size_t n, std::vector<uint8_t> d, uint64_t now) {
        if (d.size() < 4) d.resize(4);
        for (size_t i = 0; i < 4 && i < n; i++) d[i] = h[i];
        coda.push_back({now + 20000, d});
    }
    void evento(uint8_t cmd, uint64_t now) { coda.push_back({now + 40000, {cmd, 0xFF, 0, 0}}); }
    void comando(uint64_t now) {
        std::vector<uint8_t> f(tx_len);
        for (uint16_t i = 0; i < tx_len; i++) f[i] = (*ram)[(tx_addr + i) & 0x03FFFFFFu];
        comandi++;
        if (f.size() < 4) return;
        const uint8_t c = f[0];
        std::vector<uint8_t> r(8, 0);
        auto espcmd = [&](uint32_t err) { r.assign(8, 0); r[4] = (uint8_t)err; r[5] = (uint8_t)(err >> 8); };
        switch (c) {
        case 0x08: return;
        case 0x01: rispondi(f.data(), 4, f, now); return;
        case 0x02: {
            static const char s[] = "ESP32 WiFi Bridge V1.14";
            r.assign(10 + sizeof(s) - 1, 0);
            metti16(r, 4, 1);
            metti16(r, 6, 14);
            std::memcpy(&r[8], s, sizeof(s));
            break;
        }
        case 0x0C: {
            r.assign(24, 0);
            const uint16_t v[7] = {12000, 12000, 5000, 3300, 1800, 1000, 5000};
            for (int i = 0; i < 7; i++) metti16(r, 8 + 2 * i, v[i]);
            break;
        }
        case 0x16: if (f.size() >= 6) { power_mode = f[4]; espcmd(0); } else espcmd(0x102); break;
        case 0x17: r.assign(12, 0); r[8] = power_mode; r[9] = last_state; break;
        case 0x18: if (f.size() >= 6) { wake = f[4]; espcmd(0); } else espcmd(0x102); break;
        case 0x19: r.assign(12, 0); r[8] = wake; break;
        case 0x07: { r.assign(16, 0); const uint8_t mac[6] = {0x02, 0x15, 0x41, 0x00, 0x00, 0x01}; std::memcpy(&r[8], mac, 6); break; }
        case 0x0B: r.assign(12, 0); rispondi(f.data(), 4, r, now); if (!radio) evento(0x46, now); return;
        case 0x0E: radio = false; espcmd(0); rispondi(f.data(), 4, r, now); evento(0x46, now); return;
        case 0x0D: radio = true; espcmd(0); rispondi(f.data(), 4, r, now); evento(0x42, now); return;
        case 0x12: espcmd(0); rispondi(f.data(), 4, r, now); evento(0x42, now); return;
        case 0x04: r.assign(10, 0); rispondi(f.data(), 4, r, now); evento(0x42, now); return;
        case 0x0F: case 0x13: case 0x06: case 0x09: case 0x0A: case 0x11: espcmd(0); break;
        default: espcmd(0x106); break;
        }
        rispondi(f.data(), 4, r, now);
    }
    void tick(uint64_t now) {
        if (coda.empty() || !rx_valid || len_valid || coda.front().quando > now) return;
        const auto& d = coda.front().dati;
        for (size_t i = 0; i < d.size(); i++) (*ram)[(rx_addr + i) & 0x03FFFFFFu] = d[i];
        rx_len = (uint16_t)d.size();
        len_valid = true;
        rx_valid = false;
        coda.erase(coda.begin());
        risposte++;
    }
    uint8_t read(uint32_t off) {
        switch (off & 0x0F) {
        case 0x0: return (uint8_t)divisore;
        case 0x1: return (uint8_t)((divisore >> 8) & 0x03);
        case 0x2: return status();
        case 0x3: return (uint8_t)(flow & 0x77);
        case 0x8: return (uint8_t)rx_len;
        case 0x9: return (uint8_t)(rx_len >> 8);
        default: return 0;
        }
    }
    void write(uint32_t off, uint8_t v, uint64_t now) {
        switch (off & 0x0F) {
        case 0x0: divisore = (uint16_t)((divisore & 0x700) | v); break;
        case 0x1: divisore = (uint16_t)((divisore & 0xFF) | ((v & 7) << 8)); break;
        case 0x2:
            if (v & 0x80) en |= (uint8_t)(v & 7); else en &= (uint8_t)~(v & 7);
            if (v & 0x08) overflow = false;
            break;
        case 0x3:
            flow = (uint8_t)(v & 0x77);
            if (v & 0x80) { en = 0; len_valid = false; tx_ready = true; rx_valid = false; coda.clear(); }
            break;
        case 0x4: case 0x5: case 0x6: case 0x7: {
            const int s = 8 * (int)((off & 0xF) - 4);
            tx_addr = (tx_addr & ~(0xFFu << s)) | ((uint32_t)v << s);
            break;
        }
        case 0x8: tx_len = (uint16_t)((tx_len & 0xFF00) | v); break;
        case 0x9: tx_len = (uint16_t)((tx_len & 0x00FF) | (v << 8)); break;
        case 0xA: comando(now); tx_ready = true; break;
        case 0xB: len_valid = false; break;
        default: {
            const int s = 8 * (int)((off & 0xF) - 0xC);
            rx_addr = (rx_addr & ~(0xFFu << s)) | ((uint32_t)v << s);
            if ((off & 0xF) == 0xF) rx_valid = true;
            break;
        }
        }
    }
};






struct Overlay {
    uint8_t regs[16] = {0};
    std::vector<uint8_t> screen = std::vector<uint8_t>(0x1000, 0x20), color = std::vector<uint8_t>(0x1000, 0x0F);
    uint8_t palette[64] = {0};
    uint8_t read(uint32_t off) const {
        if (off >= 0x1000 && off < 0x2000) return screen[off - 0x1000];
        if (off >= 0x2000 && off < 0x3000) return color[off - 0x2000];
        if (off >= 0x5000 && off < 0x5040) return palette[off - 0x5000];
        return 0;
    }
    void write(uint32_t off, uint8_t v) {
        if (off < 0x1000) regs[off & 0x0F] = v;
        else if (off < 0x2000) screen[off - 0x1000] = v;
        else if (off < 0x3000) color[off - 0x2000] = v;
        else if (off >= 0x5000 && off < 0x5040) palette[off - 0x5000] = v;
    }
    bool visibile() const { return regs[0xD] & 0x80; }

    std::string render(const std::vector<uint8_t>& font, const char* ppm) const {
        size_t cols = regs[0x4], rows = regs[0x5] & 0x3F, cw = regs[0x2] & 0x0F, ch = regs[0x3] & 0x1F;
        const bool stretch = regs[0x3] & 0x80;
        const size_t pointer = ((size_t)(regs[0xA] & 0x7F) << 8) | regs[0xB];
        if (!cols || !rows || !cw || !ch) { cols = 40; rows = 25; cw = 8; ch = 9; }
        const uint8_t tr = regs[0xD] & 0x0F;
        const size_t W = cols * cw, H = rows * ch;
        std::vector<uint8_t> img(W * H * 3, 0);
        std::string testo;
        for (size_t r = 0; r < rows; r++) {
            for (size_t c = 0; c < cols; c++) {
                const size_t i = (pointer + r * cols + c) % 0x1000;
                const uint8_t code = screen[i], attr = color[i];
                testo.push_back((code & 0x7F) >= 0x20 && (code & 0x7F) < 0x7F ? (char)(code & 0x7F) : '.');
                for (size_t y = 0; y < ch; y++) {
                    const size_t g = (size_t)(code & 0x7F) * 8;
                    uint32_t bits;
                    if (stretch) bits = font[g + ((y >> 1) & 7)];
                    else if ((y & 8) == 0) bits = font[g + (y & 7)];
                    else bits = font[g + 7] == 0x18 ? 0x18 : 0;
                    for (size_t x = 0; x < cw; x++) {
                        const bool fg = (((bits >> (cw - 1 - x)) & 1) != 0) != ((code & 0x80) != 0);
                        const uint8_t idx = fg ? (attr & 0x0F) : (attr >> 4);
                        uint8_t* p = &img[((r * ch + y) * W + c * cw + x) * 3];
                        if (idx == tr) { p[0] = p[1] = p[2] = 0x10; continue; }
                        p[0] = palette[idx * 4]; p[1] = palette[idx * 4 + 1]; p[2] = palette[idx * 4 + 2];
                    }
                }
            }
            testo.push_back('\n');
        }
        if (ppm) {
            FILE* f = std::fopen(ppm, "wb");
            if (f) { std::fprintf(f, "P6\n%zu %zu\n255\n", W, H); std::fwrite(img.data(), 1, img.size(), f); std::fclose(f); }
        }
        return testo;
    }
};

struct Macchina {
    std::vector<uint8_t> ram;
    SpiFlash flash;
    WifiStub wifi;
    Overlay ov;
    uint32_t rtc_foto = 0;
    int64_t rtc_scarto = 0;
    Irq irq;
    Itu itu;
    uint64_t now = 0;
    std::string console;
    std::map<uint32_t, uint8_t> latch;
    std::map<uint32_t, uint64_t> letti, scritti;
    std::map<uint32_t, Pagina> t0 = pagine_t0();
    DmaStub dma;
    LatoC64* c64 = &dma;












    enum { VISTO_TIPO = 1, VISTO_REU = 2, VISTO_MISURA = 4, VISTO_AUDIO = 8, VISTO_BASE = 16, VISTO_UCI = 32 };
    struct Impostazioni {
        uint8_t tipo = 0, reu = 0, misura = 7, audio = 0, uci_base = 0, uci = 0, bus_id = 0, visti = 0;
        uint64_t scritture = 0;
    };
    Impostazioni imp;
    void imposta(uint32_t a, uint8_t v) {
        switch (a & 0x0FFFFFFFu) {
        case 0x00040005u: imp.tipo = v; imp.visti |= VISTO_TIPO; break;
        case 0x00040008u: imp.reu = (uint8_t)(v & 1); imp.visti |= VISTO_REU; break;
        case 0x00040009u: imp.misura = (uint8_t)(v & 7); imp.visti |= VISTO_MISURA; break;
        case 0x0004000Eu: imp.audio = (uint8_t)(v & 1); imp.visti |= VISTO_AUDIO; break;
        case 0x00044000u: imp.uci_base = (uint8_t)(v & 0x7E); imp.visti |= VISTO_BASE; break;
        case 0x00044001u:
            if (v & 0x80) imp.bus_id = (uint8_t)(v & 0x1F);
            else { imp.uci = (uint8_t)(v & 1); imp.visti |= VISTO_UCI; }
            break;
        default: return;
        }
        imp.scritture++;
        c64->fw_imposta();
    }
    explicit Macchina(uint32_t caps) : ram(RAM_SIZE, 0), itu(caps) { wifi.ram = &ram; }

    uint32_t pc_ora = 0;
    struct Accesso { uint32_t a, pc; uint8_t v; bool w; };
    Accesso traccia[48] = {};
    unsigned ti = 0;
    void segna(uint32_t a, uint8_t v, bool w) { traccia[ti++ % 48] = {a, pc_ora, v, w}; }

    uint8_t io_read(uint32_t a) {
        uint8_t v = io_read2(a);
        segna(a, v, false);
        return v;
    }
    void io_write(uint32_t a, uint8_t v) {
        segna(a, v, true);
        io_write2(a, v);
    }
    uint8_t io_read2(uint32_t a) {
        if ((a & 0x0FFFFF00u) == 0) return itu.read(a & 0xFF, now, irq);
        if ((a & 0x0FFF0000u) == 0x00050000u) return c64->dma_leggi((uint16_t)a);
        if ((a & 0x0FFFFFF0u) == 0x00040000u && c64->cartuccia((uint8_t)(a & 0x0F))) return c64->cart_leggi((uint8_t)(a & 0x0F));
        if ((a & 0x0FFFFF00u) == 0x00060200u) return flash.read(a & 0xFF);
        if ((a & 0x0FFFFF00u) == 0x00060900u) return wifi.read(a & 0xFF);
        if ((a & 0x0FFF0000u) == 0x00140000u) return ov.read(a & 0xFFFF);
        if ((a & 0x0FFFFF00u) == 0x00060400u) {
            const uint32_t r = a & 0x0F;
            if (r == 0) rtc_foto = (uint32_t)std::time(nullptr) + rtc_scarto;
            return r <= 3 ? (uint8_t)(rtc_foto >> (8 * r)) : 0;
        }
        if ((a & 0x0FFFFFFFu) == 0x0010040Bu) {
            auto it = latch.find(0x1010040Au);
            return c64->tastiera(it == latch.end() ? 0xFF : it->second);
        }


        if ((a & 0x0FFFFFFFu) == 0x00180010u) return 0x50;

        if ((a & 0x0FFFFFFFu) == 0x00044000u) return imp.uci_base;
        if ((a & 0x0FFFFFFFu) == 0x00044001u) return imp.uci;
        uint32_t pg = (a & 0x0FFFFF00u) | 0x10000000u, off = a & 0xFF;
        if (pg >= 0x10028000u && pg < 0x10028800u) { pg = 0x10028000u; off &= 0x0F; }
        if (pagina_ram(pg)) { auto r = latch.find(a); return r == latch.end() ? 0 : r->second; }
        auto pi = t0.find(pg);
        auto it = latch.find(a);
        uint8_t ultimo = it == latch.end() ? 0 : it->second;
        if (pi != t0.end()) {
            auto r = pi->second.regs.find(off);
            if (r == pi->second.regs.end()) return 0;
            switch (r->second.tipo) {
            case Tipo::Const: return r->second.valore;
            case Tipo::Latch: return it == latch.end() ? r->second.valore : (uint8_t)(ultimo & r->second.maschera);
            case Tipo::Ram: return ultimo;
            case Tipo::Stop: return (uint8_t)((ultimo & 1) | ((ultimo & 1) << 1));
            }
        }
        letti[a]++;
        return ultimo;
    }
    void io_write2(uint32_t a, uint8_t v) {
        if ((a & 0x0FFFFF00u) == 0) { itu.write(a & 0xFF, v, now, irq, console); return; }
        if ((a & 0x0FFF0000u) == 0x00050000u) { c64->dma_scrivi((uint16_t)a, v); return; }
        if ((a & 0x0FFFFFF0u) == 0x00040000u && c64->cartuccia((uint8_t)(a & 0x0F))) { c64->cart_scrivi((uint8_t)(a & 0x0F), v); return; }
        imposta(a, v);
        if ((a & 0x0FFFFFFFu) == 0x00180003u) c64->dma_solo_ram(v & 1);
        if ((a & 0x0FFFFF00u) == 0x00060200u) { flash.write(a & 0xFF, v); return; }
        if ((a & 0x0FFFFF00u) == 0x00060900u) { wifi.write(a & 0xFF, v, now); return; }
        if ((a & 0x0FFF0000u) == 0x00140000u) { ov.write(a & 0xFFFF, v); return; }
        if ((a & 0x0FFFFF00u) == 0x00060400u) {
            const uint32_t r = a & 0x0F;
            if (r <= 3) {
                const uint32_t ora = (uint32_t)std::time(nullptr) + rtc_scarto;
                const uint32_t nuovo = (ora & ~(0xFFu << (8 * r))) | ((uint32_t)v << (8 * r));
                rtc_scarto += (int64_t)nuovo - (int64_t)ora;
            }
            return;
        }
        latch[a] = v;
        uint32_t pg = (a & 0x0FFFFF00u) | 0x10000000u;
        if (pg >= 0x10028000u && pg < 0x10028800u) return;
        if (t0.count(pg) || pagina_ram(pg)) return;
        scritti[a]++;
    }
    uint8_t read8(uint32_t a) {
        if (a & IO_BIT) return io_read(a);
        if ((a >> 16) == 0x8000) return 0;
        return ram[a & (RAM_SIZE - 1)];
    }
    void write8(uint32_t a, uint8_t v) {
        if (a & IO_BIT) { io_write(a, v); return; }
        if ((a >> 16) == 0x8000) return;
        ram[a & (RAM_SIZE - 1)] = v;
    }
    uint16_t read16(uint32_t a) { return (uint16_t)(read8(a) | (read8(a + 1) << 8)); }
    uint32_t read32(uint32_t a) {
        if (!(a & IO_BIT) && (a >> 16) != 0x8000 && (a & (RAM_SIZE - 1)) <= RAM_SIZE - 4) {
            uint32_t v;
            std::memcpy(&v, &ram[a & (RAM_SIZE - 1)], 4);
            return v;
        }
        return (uint32_t)read16(a) | ((uint32_t)read16(a + 2) << 16);
    }
    void write16(uint32_t a, uint16_t v) { write8(a, (uint8_t)v); write8(a + 1, (uint8_t)(v >> 8)); }
    void write32(uint32_t a, uint32_t v) { write16(a, (uint16_t)v); write16(a + 2, (uint16_t)(v >> 16)); }
    uint32_t fetch(uint32_t a) {
        if ((a >> 16) == 0x8000) return 0;
        return read32(a & ~IO_BIT);
    }
};







struct GiroAVuoto {
    uint32_t pc = 0, r1 = 0, r2 = 0;
    int32_t i1 = 0, i2 = 0;
};
static inline GiroAVuoto trova_giro_a_vuoto(const std::vector<uint8_t>& ram) {
    GiroAVuoto g;
    auto w = [&](uint32_t a) { uint32_t v; std::memcpy(&v, &ram[a & (RAM_SIZE - 1)], 4); return v; };
    for (uint32_t a = APP_BASE; a + 0x24 < APP_BASE + 0x400000u; a += 4) {
        const uint32_t w0 = w(a), w3 = w(a + 12);
        if ((w0 & 0x7FFFu) != 0x0913u || w(a + 4) != 0x00092783u || w(a + 8) != 0x00079e63u || (w3 & 0x7FFFu) != 0x0793u ||
            w(a + 16) != 0x0007a703u || w(a + 20) != 0x00100793u || w(a + 24) != 0xfee7f4e3u || w(a + 28) != 0x00000073u ||
            w(a + 32) != 0xfe1ff06fu)
            continue;
        g.pc = a;
        g.r1 = (w0 >> 15) & 31;
        g.i1 = (int32_t)w0 >> 20;
        g.r2 = (w3 >> 15) & 31;
        g.i2 = (int32_t)w3 >> 20;
        break;
    }
    return g;
}

template <class C>
static inline bool a_vuoto(const C& cpu, const GiroAVuoto& g, const std::vector<uint8_t>& ram) {
    if (!g.pc || cpu.pc != g.pc || cpu.meip || !(cpu.csr.mstatus & rv32::MSTATUS_MIE) || !(cpu.csr.mie & rv32::MIE_MEIE)) return false;
    const uint32_t a1 = cpu.x[g.r1] + (uint32_t)g.i1, a2 = cpu.x[g.r2] + (uint32_t)g.i2;
    if ((a1 & IO_BIT) || (a2 & IO_BIT)) return false;
    uint32_t v1, v2;
    std::memcpy(&v1, &ram[a1 & (RAM_SIZE - 1)], 4);
    std::memcpy(&v2, &ram[a2 & (RAM_SIZE - 1)], 4);
    return v1 == 0 && v2 <= 1;
}

static inline uint32_t parola(const std::vector<uint8_t>& d, size_t o) {
    return (uint32_t)d[o] | ((uint32_t)d[o + 1] << 8) | ((uint32_t)d[o + 2] << 16) | ((uint32_t)d[o + 3] << 24);
}




static inline uint32_t carica_firmware(std::vector<uint8_t>& ram, const std::vector<uint8_t>& d, bool stampa) {
    const size_t testa = (d.size() > 40 && parola(d, 0) == 0x4115ADDEu) ? 36 : 0;
    size_t app = 0;
    for (size_t o = testa + 12; o + 16 < d.size(); o += 4) {
        const uint32_t dest = parola(d, o), len = parola(d, o + 4);
        if (dest == APP_BASE && len > 0 && o + 12 + len <= d.size() && parola(d, o + 12) == CRT0_FIRST_INSN) { app = o; break; }
    }
    if (!app) return 0;
    size_t o = app;
    for (;;) {
        if (o + 12 > d.size()) return 0;
        const uint32_t dest = parola(d, o), len = parola(d, o + 4), run = parola(d, o + 8);
        if (len == 0 || o + 12 + len > d.size() || (dest & IO_BIT) || (uint64_t)(dest & (RAM_SIZE - 1)) + len > RAM_SIZE) return 0;
        std::memcpy(&ram[dest & (RAM_SIZE - 1)], &d[o + 12], len);
        if (stampa) std::printf("record a 0x%07zx: 0x%08x, %u byte, partenza 0x%08x\n", o, dest, len, run);
        if (run) return run;
        o += 12 + ((len + 3) & ~3u);
    }
}
