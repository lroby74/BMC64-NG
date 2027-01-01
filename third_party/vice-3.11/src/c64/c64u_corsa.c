



























#include <stdio.h>
#include <string.h>

#include "c64cart.h"
#include "c64mem.h"
#include "c64memrom.h"

#pragma push_macro("p0")
#pragma push_macro("p1")
#pragma push_macro("p2")
#undef p0
#undef p1
#undef p2
#define p1 ((parola >> 8) & 0xff)
#define p2 ((parola >> 8) & 0xffff)

extern uint8_t mem_ram[];
extern read_func_ptr_t *_mem_read_tab_ptr;
extern store_func_ptr_t *_mem_write_tab_ptr;
extern uint8_t zero_read(uint16_t addr);
extern void zero_store(uint16_t addr, uint8_t value);
extern int mem_cartridge_type;
extern int expert_cart_enabled(void);
extern void raml_no_ultimax_store(uint16_t addr, uint8_t value);
extern void ramh_no_ultimax_store(uint16_t addr, uint8_t value);
extern uint8_t roml_read(uint16_t addr);
extern uint8_t romh_read(uint16_t addr);
extern int c64_256k_enabled;
extern int plus256k_enabled;


extern uint8_t c64u_turbo_veloce[128] __attribute__((weak));
extern int c64u_turbo_veloce_div __attribute__((weak));
extern int c64u_turbo_io __attribute__((weak));


extern int vicii_c64u_solo_vic;
extern uint8_t c64u_io_d000_read(uint16_t addr);
extern uint8_t c64u_io_d100_read(uint16_t addr);
extern uint8_t c64u_io_d200_read(uint16_t addr);
extern uint8_t c64u_io_d300_read(uint16_t addr);
extern uint8_t c64u_io_d400_read(uint16_t addr);
extern uint8_t c64u_io_d500_read(uint16_t addr);
extern uint8_t c64u_io_d600_read(uint16_t addr);
extern uint8_t c64u_io_d700_read(uint16_t addr);
extern uint8_t c64u_io_colorram_read(uint16_t addr);
extern void c64u_io_d000_store(uint16_t addr, uint8_t value);
extern void c64u_io_d400_store(uint16_t addr, uint8_t value);
extern void c64u_io_d500_store(uint16_t addr, uint8_t value);
extern void c64u_io_d600_store(uint16_t addr, uint8_t value);
extern void c64u_io_d700_store(uint16_t addr, uint8_t value);



extern uint32_t *vicii_c64u_fila;
extern int vicii_c64u_quanti;
#define C64U_COLORI 64


static const read_func_ptr_t c64u_corsa_legge_io[12] = {
    c64u_io_d000_read, c64u_io_d100_read, c64u_io_d200_read, c64u_io_d300_read, c64u_io_d400_read, c64u_io_d500_read, c64u_io_d600_read,
    c64u_io_d700_read, c64u_io_colorram_read, c64u_io_colorram_read, c64u_io_colorram_read, c64u_io_colorram_read
};
static const store_func_ptr_t c64u_corsa_scrive_sid[4] = {c64u_io_d400_store, c64u_io_d500_store, c64u_io_d600_store, c64u_io_d700_store};



static const uint8_t c64u_corsa_vic[0x40] = {
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 1, 1, 1, 0, 0,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};



#define NO 255
static const uint8_t c64u_corsa_min[256] = {

        NO,  7, NO,  9,  4,  4,  6,  6,  4,  4,  4,  4,  5,  5,  7,  7,
         5,  7, NO,  9,  5,  5,  7,  7,  4,  6,  4,  8,  6,  6,  8,  8,
         7,  7, NO,  9,  4,  4,  6,  6, NO,  4,  4,  4,  5,  5,  7,  7,
         5,  7, NO,  9,  5,  5,  7,  7,  4,  6,  4,  8,  6,  6,  8,  8,
        NO,  7, NO,  9,  4,  4,  6,  6,  4,  4,  4,  4,  4,  5,  7,  7,
         5,  7, NO,  9,  5,  5,  7,  7, NO,  6,  4,  8,  6,  6,  8,  8,
         7,  7, NO,  9,  4,  4,  6,  6,  5,  4,  4,  4,  6,  5,  7,  7,
         5,  7, NO,  9,  5,  5,  7,  7, NO,  6,  4,  8,  6,  6,  8,  8,
         4,  7,  4,  7,  4,  4,  4,  4,  4,  4,  4, NO,  5,  5,  5,  5,
         5,  7, NO, NO,  5,  5,  5,  5,  4,  6,  4, NO, NO,  6, NO, NO,
         4,  7,  4,  7,  4,  4,  4,  4,  4,  4,  4, NO,  5,  5,  5,  5,
         5,  7, NO,  7,  5,  5,  5,  5,  4,  6,  4, NO,  6,  6,  6,  6,
         4,  7,  4,  9,  4,  4,  6,  6,  4,  4,  4,  4,  5,  5,  7,  7,
         5,  7, NO,  9,  5,  5,  7,  7,  4,  6,  4,  8,  6,  6,  8,  8,
         4,  7,  4,  9,  4,  4,  6,  6,  4,  4,  4,  4,  5,  5,  7,  7,
         5,  7, NO,  9,  5,  5,  7,  7,  4,  6,  4,  8,  6,  6,  8,  8
};
#undef NO


static const uint8_t c64u_corsa_cicli[256] = {

      255,   6, 255,   8,   3,   3,   5,   5,   3,   2,   2,   2,   4,   4,   6,   6,
        4,   6, 255,   8,   4,   4,   6,   6,   2,   5,   2,   7,   5,   5,   7,   7,
        6,   6, 255,   8,   3,   3,   5,   5, 255,   2,   2,   2,   4,   4,   6,   6,
        4,   6, 255,   8,   4,   4,   6,   6,   2,   5,   2,   7,   5,   5,   7,   7,
      255,   6, 255,   8,   3,   3,   5,   5,   3,   2,   2,   2,   3,   4,   6,   6,
        4,   6, 255,   8,   4,   4,   6,   6, 255,   5,   2,   7,   5,   5,   7,   7,
        6,   6, 255,   8,   3,   3,   5,   5,   4,   2,   2,   2,   5,   4,   6,   6,
        4,   6, 255,   8,   4,   4,   6,   6, 255,   5,   2,   7,   5,   5,   7,   7,
        2,   6,   2,   6,   3,   3,   3,   3,   2,   2,   2, 255,   4,   4,   4,   4,
        4,   6, 255, 255,   4,   4,   4,   4,   2,   5,   2, 255, 255,   5, 255, 255,
        2,   6,   2,   6,   3,   3,   3,   3,   2,   2,   2, 255,   4,   4,   4,   4,
        4,   6, 255,   6,   4,   4,   4,   4,   2,   5,   2, 255,   5,   5,   5,   5,
        2,   6,   2,   8,   3,   3,   5,   5,   2,   2,   2,   2,   4,   4,   6,   6,
        4,   6, 255,   8,   4,   4,   6,   6,   2,   5,   2,   7,   5,   5,   7,   7,
        2,   6,   2,   8,   3,   3,   5,   5,   2,   2,   2,   2,   4,   4,   6,   6,
        4,   6, 255,   8,   4,   4,   6,   6,   2,   5,   2,   7,   5,   5,   7,   7
};




static const uint8_t c64u_corsa_modo[256] = {

        0,   8,   0,   0,   0,   2,  19,   0,  24,   1,   1,   0,   0,   5,  21,   0,
       10,   9,   0,   0,   0,   3,  20,   0,   1,   7,   0,   0,   0,   6,  22,   0,
       26,   8,   0,   0,   2,   2,  19,   0,   0,   1,   1,   0,   5,   5,  21,   0,
       10,   9,   0,   0,   0,   3,  20,   0,   1,   7,   0,   0,   0,   6,  22,   0,
        0,   8,   0,   0,   0,   2,  19,   0,  24,   1,   1,   0,  23,   5,  21,   0,
       10,   9,   0,   0,   0,   3,  20,   0,   0,   7,   0,   0,   0,   6,  22,   0,
       27,   8,   0,   0,   0,   2,  19,   0,  25,   1,   1,   0,  28,   5,  21,   0,
       10,   9,   0,   0,   0,   3,  20,   0,   0,   7,   0,   0,   0,   6,  22,   0,
        0,  17,   0,   0,  11,  11,  11,   0,   1,   0,   1,   0,  14,  14,  14,   0,
       10,  18,   0,   0,  12,  12,  13,   0,   1,  16,   1,   0,   0,  15,   0,   0,
        1,   8,   1,   0,   2,   2,   2,   0,   1,   1,   1,   0,   5,   5,   5,   0,
       10,   9,   0,   0,   3,   3,   4,   0,   1,   7,   1,   0,   6,   6,   7,   0,
        1,   8,   0,   0,   2,   2,  19,   0,   1,   1,   1,   0,   5,   5,  21,   0,
       10,   9,   0,   0,   0,   3,  20,   0,   1,   7,   0,   0,   0,   6,  22,   0,
        1,   8,   0,   0,   2,   2,  19,   0,   1,   1,   1,   0,   5,   5,  21,   0,
       10,   9,   0,   0,   0,   3,  20,   0,   1,   7,   0,   0,   0,   6,  22,   0
};

static uint8_t c64u_corsa_mai[256];
static int c64u_corsa_margine;
static int c64u_corsa_alta;


static uint8_t c64u_corsa_pixel[128];
static int c64u_corsa_pixel_div = 0;
static uint32_t traccia_pixel[128];

static void __attribute__((noinline, cold)) c64u_corsa_pixel_fai(int div)
{
    static uint64_t dette = 0;
    int i;

    if (!(dette & (uint64_t)1 << (div & 63))) {
        dette |= (uint64_t)1 << (div & 63);
        printf("[395] la corsa veloce della CPU: %d cicli per PHI2\n", div);
    }
    {
        const int giro = div > 63 ? div + 1 : 64;

        for (i = 0; i < 128; i++) {
            const int p = (64 * i + div) / (8 * div);
            c64u_corsa_pixel[i] = i < giro ? (uint8_t)(p < 7 ? p : 7) : c64u_corsa_pixel[i - giro];
        }
    }
    for (i = 0; i < 128; i++) {
        traccia_pixel[i] = (uint32_t)c64u_corsa_pixel[(div - i + 3) & 127] << 16;
    }
    memset(c64u_corsa_mai, 255, sizeof(c64u_corsa_mai));
    c64u_corsa_pixel_div = div;
}


static inline __attribute__((always_inline)) void c64u_corsa_colore(unsigned int reg, uint8_t value, unsigned int pixel)
{
    const int n = vicii_c64u_quanti;

    vicii.last_bus_phi2 = value;
    value &= 0x0f;
    vicii.regs[reg] = value;
    if (n < C64U_COLORI) {
        vicii_c64u_fila[n] = reg | (uint32_t)value << 8 | pixel << 16;
        vicii_c64u_quanti = n + 1;
    }
}


#ifndef C64U_CORSA_LETTA
#define C64U_CORSA_LETTA(addr, value, resto)
#define C64U_CORSA_COLORATA(addr, value, pixel, resto)
#define C64U_CORSA_BORDO()
#endif



#define C64U_CORSA_BASTA 65536
static int c64u_corsa_debito = 0;
static int c64u_corsa_extra = 0;






static unsigned int corsa_attesa = IK_NONE;

static inline __attribute__((always_inline)) void corsa_ritarda(int cicli)
{
    if (__builtin_expect(corsa_attesa != IK_NONE, 0)) {
        interrupt_cpu_status_t *const attese = maincpu_int_status;

        cicli -= c64u_corsa_extra;
        c64u_corsa_extra = 0;
        attese->irq_delay_cycles += attese->irq_clk <= maincpu_clk ? cicli : 0;
        attese->nmi_delay_cycles += attese->nmi_clk <= maincpu_clk ? cicli : 0;
    }
}







static unsigned int carta_saputa = 0;
static const uint8_t *carta_base[8];

static const uint8_t *__attribute__((noinline)) c64u_corsa_carta(unsigned int addr)
{
    const unsigned int blocco = (addr >> 13) & 7;

    if (!((carta_saputa >> blocco) & 1)) {
        const int da = (int)(blocco << 13);
        uint8_t *b = NULL;
        int inizio = 0, limite = 0;

        mem_mmu_translate((unsigned int)da, &b, &inizio, &limite);
        carta_saputa |= 1u << blocco;
        carta_base[blocco] = b != NULL && inizio <= da && limite >= da + 0x1ffd ? b : NULL;
    }
    return carta_base[blocco];
}
#define C_CARTA(f, addr) (((f) == roml_read || (f) == romh_read) && c64u_corsa_carta(addr) != NULL)



static int __attribute__((noinline)) c64u_corsa_legge(unsigned int addr, int resto, int dopo)
{
    const unsigned int pagina = addr >> 8;
    const read_func_ptr_t f = _mem_read_tab_ptr[pagina];

    if (pagina >= 0xd0 && pagina < 0xdc && f == c64u_corsa_legge_io[pagina - 0xd0]) {
        const CLOCK clk = maincpu_clk;
        const unsigned int attesa = maincpu_int_status->global_pending_int;
        int extra, v;

        if (!c64u_turbo_io || c64u_turbo_veloce_div != c64u_turbo_div) {
            return -1;
        }
        extra = c64u_turbo_veloce[(c64u_turbo_div - resto) & 127];
        if (resto - extra - c64u_corsa_margine < dopo) {
            return -1;
        }
        if ((addr == 0xd012 || addr == 0xd011) && vicii_c64u_solo_vic && attesa == corsa_attesa) {
            const unsigned int riga = vicii.raster_line;
            const uint8_t letto = (uint8_t)(addr == 0xd012 ? riga : (vicii.regs[0x11] & 0x7f) | ((riga & 0x100) >> 1));

            vicii.last_bus_phi2 = letto;
            c64u_turbo_resto = resto - extra;
            C64U_CORSA_LETTA(addr, letto, resto - extra);
            return letto;
        }
        c64u_turbo_resto = resto;
        v = f((uint16_t)addr);
        c64u_corsa_extra += extra;
        if (maincpu_clk != clk || maincpu_ba_low_flags != 0 || maincpu_int_status->global_pending_int != attesa || c64u_turbo_resto != resto - extra
            || maincpu_clk >= alarm_context_next_pending_clk(maincpu_alarm_context)) {
            c64u_turbo_resto -= C64U_CORSA_BASTA;
            c64u_corsa_debito += C64U_CORSA_BASTA;
        }
        return v;
    }
    c64u_turbo_resto = resto;
    if (pagina == 0) {
        return addr < 2 ? -1 : mem_ram[addr];
    }
    if (f == ram_read || f == c64memrom_basic64_read || f == c64memrom_kernal64_read || f == chargen_read || C_CARTA(f, addr)) {
        return f((uint16_t)addr);
    }
    return -1;
}


static int __attribute__((noinline)) c64u_corsa_scrive(unsigned int addr, uint8_t value, int resto, int dopo)
{
    const unsigned int pagina = addr >> 8;
    const store_func_ptr_t f = _mem_write_tab_ptr[pagina];

    if (f == c64u_io_d000_store) {
        if (!vicii_c64u_solo_vic || addr >= 0xd030 || !c64u_corsa_vic[addr & 0x3f]) {
            return -1;
        }
        c64u_turbo_resto = resto;
        if (addr >= 0xd020) {
            const unsigned int pixel = c64u_corsa_pixel[(c64u_turbo_div - resto) & 127];

            c64u_corsa_colore(addr & 0x3f, value, pixel);
            C64U_CORSA_COLORATA(addr, value, pixel, resto);
        } else {
            f((uint16_t)addr, value);
        }
        return 0;
    }
    if (f == raml_no_ultimax_store || f == ramh_no_ultimax_store) {
        if (!c64u_corsa_alta) {
            return -1;
        }
        mem_ram[addr] = value;
        c64u_turbo_resto = resto;
        return 0;
    }
    if (pagina >= 0xd4 && pagina < 0xd8 && f == c64u_corsa_scrive_sid[pagina - 0xd4]) {
        const CLOCK clk = maincpu_clk;
        const unsigned int attesa = maincpu_int_status->global_pending_int;
        int extra;

        if (!c64u_turbo_io || c64u_turbo_veloce_div != c64u_turbo_div) {
            return -1;
        }
        extra = c64u_turbo_veloce[(c64u_turbo_div - resto) & 127];
        if (resto - extra - c64u_corsa_margine < dopo) {
            return -1;
        }
        c64u_turbo_resto = resto;
        f((uint16_t)addr, value);
        c64u_corsa_extra += extra;
        if (maincpu_clk != clk || maincpu_ba_low_flags != 0 || maincpu_int_status->global_pending_int != attesa || c64u_turbo_resto != resto - extra
            || maincpu_clk >= alarm_context_next_pending_clk(maincpu_alarm_context)) {
            c64u_turbo_resto -= C64U_CORSA_BASTA;
            c64u_corsa_debito += C64U_CORSA_BASTA;
        }
        return 0;
    }
    c64u_turbo_resto = resto;
    if (pagina == 0) {
        if (addr < 2) {
            return -1;
        }
        mem_ram[addr] = value;
        return 0;
    }
    if ((f == ram_hi_store && addr != 0xff00) || f == ram_store || f == colorram_store) {
        f((uint16_t)addr, value);
        return 0;
    }
    return -1;
}


static int __attribute__((noinline)) c64u_corsa_ram(unsigned int addr)
{
    const store_func_ptr_t f = _mem_write_tab_ptr[addr >> 8];

    if (_mem_read_tab_ptr[addr >> 8] == zero_read) {
        return addr >= 2;
    }
    return _mem_read_tab_ptr[addr >> 8] == ram_read
           && (f == ram_store || (f == ram_hi_store && addr != 0xff00) || ((f == raml_no_ultimax_store || f == ramh_no_ultimax_store) && c64u_corsa_alta));
}


static int __attribute__((noinline)) c64u_corsa_si_scrive(unsigned int addr)
{
    const store_func_ptr_t f = _mem_write_tab_ptr[addr >> 8];

    if (f == ram_store) {
        return 1;
    }
    if (f == c64u_io_d000_store) {
        return vicii_c64u_solo_vic && addr < 0xd030 && c64u_corsa_vic[addr & 0x3f];
    }
    if (f == raml_no_ultimax_store || f == ramh_no_ultimax_store) {
        return c64u_corsa_alta;
    }
    return (f == ram_hi_store && addr != 0xff00) || f == colorram_store || (f == zero_store && addr >= 2);
}


static int __attribute__((noinline)) c64u_corsa_vuota(unsigned int addr)
{
    const read_func_ptr_t f = _mem_read_tab_ptr[addr >> 8];

    return f == ram_read || (f == zero_read && addr >= 2) || f == c64memrom_basic64_read || f == c64memrom_kernal64_read || f == chargen_read || C_CARTA(f, addr);
}





static inline __attribute__((always_inline)) unsigned int c64u_corsa_cavallo(uint32_t parola, unsigned int pc, uint8_t x, uint8_t y, uint8_t p, uint8_t sp, uint8_t n, uint8_t z)
{
    const read_func_ptr_t *const legge = _mem_read_tab_ptr;
    const uint8_t *const ram = mem_ram;
    const unsigned int o = parola & 0xff;
    const unsigned int uno = (parola >> 8) & 0xff;
    const unsigned int due = (parola >> 8) & 0xffff;
    unsigned int ea, nudo, lungo, i = 0;

#define SI_LEGGE(a) (legge[(a) >> 8] == ram_read || c64u_corsa_vuota(a))
    switch (c64u_corsa_modo[o]) {
        case 1:
            return 2;
        case 2:
            return uno < 2 ? 0 : 3;
        case 3:
            return (((uno + x) & 0xff) < 2 || uno < 2) ? 0 : 4;
        case 4:
            return (((uno + y) & 0xff) < 2 || uno < 2) ? 0 : 4;
        case 5:
            if (due >= 0xd000 && due < 0xdc00 && legge[due >> 8] == c64u_corsa_legge_io[(due >> 8) - 0xd0]) {
                return c64u_turbo_io && c64u_turbo_veloce_div == c64u_turbo_div ? 4 : 0;
            }
            return SI_LEGGE(due) ? 4 : 0;
        case 6:
            i = x;
            goto indice;
        case 7:
            i = y;
indice:
            nudo = due;
            ea = (nudo + i) & 0xffff;
            lungo = (nudo & 0xff) + i > 0xff;
            return (!lungo || SI_LEGGE((nudo & 0xff00) | (ea & 0xff))) && SI_LEGGE(ea) ? 4 + lungo : 0;
        case 8:
            i = (uno + x) & 0xff;
            if (uno < 2 || ((i + 1) & 0xff) < 3) {
                return 0;
            }
            ea = ram[i] | ram[i + 1] << 8;
            return SI_LEGGE(ea) ? 6 : 0;
        case 9:
            if (((uno + 1) & 0xff) < 3) {
                return 0;
            }
            nudo = ram[uno] | ram[uno + 1] << 8;
            ea = (nudo + y) & 0xffff;
            lungo = (nudo & 0xff) + y > 0xff;
            return (!lungo || SI_LEGGE((nudo & 0xff00) | (ea & 0xff))) && SI_LEGGE(ea) ? 5 + lungo : 0;
        case 10: {
                const unsigned int vero = (o >> 6) == 0 ? (n & 0x80) != 0 : (o >> 6) == 1 ? (p & P_OVERFLOW) != 0 : (o >> 6) == 2 ? (p & P_CARRY) != 0 : z == 0;
                if (vero != ((o >> 5) & 1)) {
                    return 2;
                }
                return ((pc + 2) ^ (pc + 2 + (signed char)uno)) & 0xff00 ? 4 : 3;
            }
        case 11:
            return uno < 2 ? 0 : 3 + 16;
        case 12:
            return (((uno + x) & 0xff) < 2 || uno < 2) ? 0 : 4 + 16;
        case 13:
            return (((uno + y) & 0xff) < 2 || uno < 2) ? 0 : 4 + 16;
        case 14:
            return c64u_corsa_si_scrive(due) ? 4 + 16 : 0;
        case 15:
            i = x;
            goto scrive_indice;
        case 16:
            i = y;
scrive_indice:
            nudo = due;
            ea = (nudo + i) & 0xffff;
            return SI_LEGGE((nudo & 0xff00) | (ea & 0xff)) && c64u_corsa_si_scrive(ea) ? 5 + 16 : 0;
        case 17:
            i = (uno + x) & 0xff;
            if (uno < 2 || ((i + 1) & 0xff) < 3) {
                return 0;
            }
            return c64u_corsa_si_scrive(ram[i] | ram[i + 1] << 8) ? 6 + 16 : 0;
        case 18:
            if (((uno + 1) & 0xff) < 3) {
                return 0;
            }
            nudo = ram[uno] | ram[uno + 1] << 8;
            ea = (nudo + y) & 0xffff;
            return SI_LEGGE((nudo & 0xff00) | (ea & 0xff)) && c64u_corsa_si_scrive(ea) ? 6 + 16 : 0;
        case 19:
            return uno < 2 ? 0 : 5 + 32;
        case 20:
            return (((uno + x) & 0xff) < 2 || uno < 2) ? 0 : 6 + 32;
        case 21:
            return c64u_corsa_ram(due) ? 6 + 32 : 0;
        case 22:
            nudo = due;
            ea = (nudo + x) & 0xffff;
            return SI_LEGGE((nudo & 0xff00) | (ea & 0xff)) && c64u_corsa_ram(ea) ? 7 + 32 : 0;
        case 23:
            return 3;
        case 24:
            return 3 + 16;
        case 25:
            return 4;
        case 26:
            return 6 + 128;
        case 27:
            ea = ram[0x100 + (uint8_t)(sp + 1)] | ram[0x100 + (uint8_t)(sp + 2)] << 8;
            return SI_LEGGE(ea) ? 6 : 0;
        case 28:
            return legge[due >> 8] == ram_read ? 5 : 0;
        default:
            return 0;
    }
#undef SI_LEGGE
}

#ifndef C64U_CORSA_FINITA
#define C64U_CORSA_FINITA(cicli)
#endif

#define C_RARO(x) __builtin_expect(!!(x), 0)
#define C_SPESSO(x) __builtin_expect(!!(x), 1)


#define C_IMM(dest)                                                                                                                                    \
    {                                                                                                                                                  \
        dest = (uint8_t)p1;                                                                                                                            \
        resto -= 2;                                                                                                                                    \
    }

#define C_LEGGE(dest, dove, prima, tutti)                                                                                                              \
    {                                                                                                                                                  \
        ea = (dove);                                                                                                                                   \
        if (C_SPESSO(legge[ea >> 8] == ram_read)) {                                                                                                    \
            dest = ram[ea];                                                                                                                            \
            resto -= (tutti);                                                                                                                          \
        } else {                                                                                                                                       \
            const int letto_ = c64u_corsa_legge(ea, resto - (prima), (tutti) - (prima));                                                               \
            if (letto_ < 0) {                                                                                                                          \
                goto esci;                                                                                                                             \
            }                                                                                                                                          \
            dest = (uint8_t)letto_;                                                                                                                    \
            resto = c64u_turbo_resto - ((tutti) - (prima));                                                                                            \
        }                                                                                                                                              \
    }

#define C_ZP(dest)                                                                                                                                     \
    {                                                                                                                                                  \
        ea = p1;                                                                                                                                       \
        if (C_RARO(ea < 2)) {                                                                                                                          \
            goto esci;                                                                                                                                 \
        }                                                                                                                                              \
        dest = ram[ea];                                                                                                                                \
        resto -= 3;                                                                                                                                    \
    }

#define C_ZPI(dest, indice)                                                                                                                            \
    {                                                                                                                                                  \
        ea = (p1 + (indice)) & 0xff;                                                                                                                   \
        if (C_RARO(ea < 2 || p1 < 2)) { \
            goto esci;                                                                                                                                 \
        }                                                                                                                                              \
        dest = ram[ea];                                                                                                                                \
        resto -= 4;                                                                                                                                    \
    }
#define C_ZPX(dest) C_ZPI(dest, reg_x)
#define C_ZPY(dest) C_ZPI(dest, reg_y)


#define C_ABS(dest)                                                                                                                                    \
    {                                                                                                                                                  \
        ea = p2;                                                                                                                                       \
        if (C_SPESSO(legge[ea >> 8] == ram_read)) {                                                                                                    \
            dest = ram[ea];                                                                                                                            \
            resto -= 4;                                                                                                                                \
        } else if (ea - riga_qui < 2u) {                                                                                                               \
            const int dopo_ = resto - 3 - c64u_turbo_veloce[(div - resto + 3) & 127];                                                                  \
            const unsigned int riga_ = vicii.raster_line;                                                                                              \
            const uint8_t letto_ = (uint8_t)(ea & 2 ? riga_ : (vicii.regs[0x11] & 0x7f) | ((riga_ & 0x100) >> 1));                                     \
            if (C_RARO(dopo_ < 1)) {                                                                                                                   \
                goto esci;                                                                                                                             \
            }                                                                                                                                          \
            dest = letto_;                                                                                                                             \
            vicii.last_bus_phi2 = letto_;                                                                                                              \
            C64U_CORSA_LETTA(ea, letto_, dopo_)                                                                                                        \
            resto = dopo_ - 1;                                                                                                                         \
        } else {                                                                                                                                       \
            const int letto_ = c64u_corsa_legge(ea, resto - 3, 1);                                                                                     \
            if (letto_ < 0) {                                                                                                                          \
                goto esci;                                                                                                                             \
            }                                                                                                                                          \
            dest = (uint8_t)letto_;                                                                                                                    \
            resto = c64u_turbo_resto - 1;                                                                                                              \
        }                                                                                                                                              \
    }

#define C_ABSI(dest, indice)                                                                                                                           \
    {                                                                                                                                                  \
        const unsigned int nudo_ = p2;                                                                                                                 \
        const unsigned int dove_ = (nudo_ + (indice)) & 0xffff;                                                                                        \
        if (C_SPESSO((nudo_ & 0xff) + (indice) <= 0xff)) {                                                                                             \
            C_LEGGE(dest, dove_, 3, 4)                                                                                                                 \
        } else {                                                                                                                                       \
            if (C_RARO(!c64u_corsa_vuota((nudo_ & 0xff00) | (dove_ & 0xff)))) {                                                                        \
                goto esci;                                                                                                                             \
            }                                                                                                                                          \
            C_LEGGE(dest, dove_, 4, 5)                                                                                                                 \
        }                                                                                                                                              \
    }
#define C_ABSX(dest) C_ABSI(dest, reg_x)
#define C_ABSY(dest) C_ABSI(dest, reg_y)


#define C_PUNTA(dove, zp)                                                                                                                              \
    {                                                                                                                                                  \
        const unsigned int zp_ = (zp);                                                                                                                 \
        if (C_RARO(((zp_ + 1) & 0xff) < 3)) {                                                                                                          \
            goto esci;                                                                                                                                 \
        }                                                                                                                                              \
        dove = ram[zp_] | ram[zp_ + 1] << 8;                                                                                                           \
    }

#define C_INDX(dest)                                                                                                                                   \
    {                                                                                                                                                  \
        unsigned int punta_;                                                                                                                           \
        if (C_RARO(p1 < 2)) { \
            goto esci;                                                                                                                                 \
        }                                                                                                                                              \
        C_PUNTA(punta_, (p1 + reg_x) & 0xff)                                                                                                           \
        C_LEGGE(dest, punta_, 5, 6)                                                                                                                    \
    }

#define C_INDY(dest)                                                                                                                                   \
    {                                                                                                                                                  \
        unsigned int punta_;                                                                                                                           \
        C_PUNTA(punta_, p1)                                                                                                                            \
        {                                                                                                                                              \
            const unsigned int dove_ = (punta_ + reg_y) & 0xffff;                                                                                      \
            if (C_SPESSO((punta_ & 0xff) + reg_y <= 0xff)) {                                                                                           \
                C_LEGGE(dest, dove_, 4, 5)                                                                                                             \
            } else {                                                                                                                                   \
                if (C_RARO(!c64u_corsa_vuota((punta_ & 0xff00) | (dove_ & 0xff)))) {                                                                   \
                    goto esci;                                                                                                                         \
                }                                                                                                                                      \
                C_LEGGE(dest, dove_, 5, 6)                                                                                                             \
            }                                                                                                                                          \
        }                                                                                                                                              \
    }


#define C_SCRIVE(dove, valore, prima, tutti)                                                                                                           \
    {                                                                                                                                                  \
        ea = (dove);                                                                                                                                   \
        if (C_SPESSO(scrive[ea >> 8] == ram_store)) {                                                                                                  \
            ram[ea] = (uint8_t)(valore);                                                                                                               \
            resto -= (tutti);                                                                                                                          \
        } else {                                                                                                                                       \
            if (c64u_corsa_scrive(ea, (uint8_t)(valore), resto - (prima), (tutti) - (prima)) < 0) {                                                    \
                goto esci;                                                                                                                             \
            }                                                                                                                                          \
            resto = c64u_turbo_resto - ((tutti) - (prima));                                                                                            \
        }                                                                                                                                              \
    }

#define C_ST_ZP(valore)                                                                                                                                \
    {                                                                                                                                                  \
        ea = p1;                                                                                                                                       \
        if (C_RARO(ea < 2)) {                                                                                                                          \
            goto esci;                                                                                                                                 \
        }                                                                                                                                              \
        ram[ea] = (uint8_t)(valore);                                                                                                                   \
        resto -= 3;                                                                                                                                    \
    }

#define C_ST_ZPI(valore, indice)                                                                                                                       \
    {                                                                                                                                                  \
        ea = (p1 + (indice)) & 0xff;                                                                                                                   \
        if (C_RARO(ea < 2 || p1 < 2)) {                                                                                                                \
            goto esci;                                                                                                                                 \
        }                                                                                                                                              \
        ram[ea] = (uint8_t)(valore);                                                                                                                   \
        resto -= 4;                                                                                                                                    \
    }
#define C_ST_ZPX(valore) C_ST_ZPI(valore, reg_x)
#define C_ST_ZPY(valore) C_ST_ZPI(valore, reg_y)


#define C_ST_ABS(valore)                                                                                                                               \
    {                                                                                                                                                  \
        ea = p2;                                                                                                                                       \
        if (ea - colori_qui < 15u) {                                                                                                                   \
            const unsigned int pixel_ = c64u_corsa_pixel[(div - resto + 3) & 127];                                                                     \
            c64u_corsa_colore(ea & 0x3f, (uint8_t)(valore), pixel_);                                                                                   \
            C64U_CORSA_COLORATA(ea, (uint8_t)(valore), pixel_, resto - 3)                                                                              \
            resto -= 4;                                                                                                                                \
        } else {                                                                                                                                       \
            C_SCRIVE(ea, valore, 3, 4)                                                                                                                 \
        }                                                                                                                                              \
    }

#define C_ST_ABSI(valore, indice)                                                                                                                      \
    {                                                                                                                                                  \
        const unsigned int nudo_ = p2;                                                                                                                 \
        const unsigned int dove_ = (nudo_ + (indice)) & 0xffff;                                                                                        \
        const unsigned int vuoto_ = (nudo_ & 0xff00) | (dove_ & 0xff);                                                                                 \
        if (C_RARO(legge[vuoto_ >> 8] != ram_read && !c64u_corsa_vuota(vuoto_))) {                                                                     \
            goto esci;                                                                                                                                 \
        }                                                                                                                                              \
        C_SCRIVE(dove_, valore, 4, 5)                                                                                                                  \
    }
#define C_ST_ABSX(valore) C_ST_ABSI(valore, reg_x)
#define C_ST_ABSY(valore) C_ST_ABSI(valore, reg_y)

#define C_ST_INDX(valore)                                                                                                                              \
    {                                                                                                                                                  \
        unsigned int punta_;                                                                                                                           \
        if (C_RARO(p1 < 2)) {                                                                                                                          \
            goto esci;                                                                                                                                 \
        }                                                                                                                                              \
        C_PUNTA(punta_, (p1 + reg_x) & 0xff)                                                                                                           \
        C_SCRIVE(punta_, valore, 5, 6)                                                                                                                 \
    }

#define C_ST_INDY(valore)                                                                                                                              \
    {                                                                                                                                                  \
        unsigned int punta_;                                                                                                                           \
        C_PUNTA(punta_, p1)                                                                                                                            \
        {                                                                                                                                              \
            const unsigned int dove_ = (punta_ + reg_y) & 0xffff;                                                                                      \
            const unsigned int vuoto_ = (punta_ & 0xff00) | (dove_ & 0xff);                                                                            \
            if (C_RARO(legge[vuoto_ >> 8] != ram_read && !c64u_corsa_vuota(vuoto_))) {                                                                 \
                goto esci;                                                                                                                             \
            }                                                                                                                                          \
            C_SCRIVE(dove_, valore, 5, 6)                                                                                                              \
        }                                                                                                                                              \
    }

#define C_ST(valore, scrivi, quanti)                                                                                                                   \
    do {                                                                                                                                               \
        scrivi(valore)                                                                                                                                 \
        INC_PC(quanti);                                                                                                                                \
    } while (0)


#define C_CELLA(dest, dove, tutti)                                                                                                                     \
    {                                                                                                                                                  \
        ea = (dove);                                                                                                                                   \
        if (C_RARO(legge[ea >> 8] != ram_read || scrive[ea >> 8] != ram_store)) {                                                                      \
            if (!c64u_corsa_ram(ea)) {                                                                                                                 \
                goto esci;                                                                                                                             \
            }                                                                                                                                          \
        }                                                                                                                                              \
        dest = ram[ea];                                                                                                                                \
        resto -= (tutti);                                                                                                                              \
    }

#define C_M_ZP(dest)                                                                                                                                   \
    {                                                                                                                                                  \
        ea = p1;                                                                                                                                       \
        if (C_RARO(ea < 2)) {                                                                                                                          \
            goto esci;                                                                                                                                 \
        }                                                                                                                                              \
        dest = ram[ea];                                                                                                                                \
        resto -= 5;                                                                                                                                    \
    }

#define C_M_ZPX(dest)                                                                                                                                  \
    {                                                                                                                                                  \
        ea = (p1 + reg_x) & 0xff;                                                                                                                      \
        if (C_RARO(ea < 2 || p1 < 2)) {                                                                                                                \
            goto esci;                                                                                                                                 \
        }                                                                                                                                              \
        dest = ram[ea];                                                                                                                                \
        resto -= 6;                                                                                                                                    \
    }

#define C_M_ABS(dest) C_CELLA(dest, p2, 6)

#define C_M_ABSI(dest, indice)                                                                                                                         \
    {                                                                                                                                                  \
        const unsigned int nudo_ = p2;                                                                                                                 \
        const unsigned int dove_ = (nudo_ + (indice)) & 0xffff;                                                                                        \
        const unsigned int vuoto_ = (nudo_ & 0xff00) | (dove_ & 0xff);                                                                                 \
        if (C_RARO(legge[vuoto_ >> 8] != ram_read && !c64u_corsa_vuota(vuoto_))) {                                                                     \
            goto esci;                                                                                                                                 \
        }                                                                                                                                              \
        C_CELLA(dest, dove_, 7)                                                                                                                        \
    }
#define C_M_ABSX(dest) C_M_ABSI(dest, reg_x)
#define C_M_ABSY(dest) C_M_ABSI(dest, reg_y)

#define C_M_INDX(dest)                                                                                                                                 \
    {                                                                                                                                                  \
        unsigned int punta_;                                                                                                                           \
        if (C_RARO(p1 < 2)) {                                                                                                                          \
            goto esci;                                                                                                                                 \
        }                                                                                                                                              \
        C_PUNTA(punta_, (p1 + reg_x) & 0xff)                                                                                                           \
        C_CELLA(dest, punta_, 8)                                                                                                                       \
    }

#define C_M_INDY(dest)                                                                                                                                 \
    {                                                                                                                                                  \
        unsigned int punta_;                                                                                                                           \
        C_PUNTA(punta_, p1)                                                                                                                            \
        {                                                                                                                                              \
            const unsigned int dove_ = (punta_ + reg_y) & 0xffff;                                                                                      \
            const unsigned int vuoto_ = (punta_ & 0xff00) | (dove_ & 0xff);                                                                            \
            if (C_RARO(legge[vuoto_ >> 8] != ram_read && !c64u_corsa_vuota(vuoto_))) {                                                                 \
                goto esci;                                                                                                                             \
            }                                                                                                                                          \
            C_CELLA(dest, dove_, 8)                                                                                                                    \
        }                                                                                                                                              \
    }

#define C_M(vecchio, nuovo) ram[ea] = (uint8_t)(nuovo);


#define C_NIENTE() resto -= 2;
#define C_N_IMM() resto -= 2;
#define C_N_ZP() { uint8_t v_; C_ZP(v_) (void)v_; }
#define C_N_ZPX() { uint8_t v_; C_ZPX(v_) (void)v_; }
#define C_N_ABS() { uint8_t v_; C_ABS(v_) (void)v_; }
#define C_N_ABSX() { uint8_t v_; C_ABSX(v_) (void)v_; }


#define C_SALTA(dove)                                                                                                                                  \
    do {                                                                                                                                               \
        reg_pc = (dove);                                                                                                                               \
        if (C_RARO(reg_pc >= limite || reg_pc < (unsigned int)bank_start)) {                                                                           \
            goto zona;                                                                                                                                 \
        }                                                                                                                                              \
    } while (0)


#define C_INDIETRO(dest)                                                                                                                               \
    if ((dest) <= reg_pc) {                                                                                                                            \
        if ((dest) != giro_pc) {                                                                                                                       \
            giro_pc = (dest);                                                                                                                          \
            giro_conta = 0;                                                                                                                            \
            if (C_RARO(dove == registra)) {                                                                                                            \
                dove = istruzioni;                                                                                                                     \
            }                                                                                                                                          \
        } else if (C_RARO(++giro_conta >= GIRO_VOLTE)) {                                                                                               \
            goto giro;                                                                                                                                 \
        }                                                                                                                                              \
    }


#define C_BRANCH(condizione)                                                                                                                           \
    do {                                                                                                                                               \
        INC_PC(2);                                                                                                                                     \
        resto -= 2;                                                                                                                                    \
        if (condizione) {                                                                                                                              \
            const unsigned int dest_ = (reg_pc + (signed char)(p1)) & 0xffff;                                                                                     \
            resto--;                                                                                                                                   \
            if (C_RARO((reg_pc ^ dest_) & 0xff00)) {                                                                                                   \
                resto--;                                                                                                                               \
            } else {                                                                                                                                   \
                op |= OPINFO_DELAYS_INTERRUPT_MSK;                                                                                                     \
            }                                                                                                                                          \
            C_INDIETRO(dest_) C_SALTA(dest_);                                                                                                                   \
        }                                                                                                                                              \
    } while (0)


#define C_PARTE()                                                                                                                                      \
    do {                                                                                                                                               \
        if (C_RARO(reg_pc >= limite)) {                                                                                                                \
            goto esci;                                                                                                                                 \
        }                                                                                                                                              \
        __builtin_memcpy(&parola, base + reg_pc, sizeof(parola));                                                                                                \
        op = parola & 0xff;                                                                                                                            \
        if (C_RARO(resto < (int)minimi[op])) {                                                                                                         \
            goto poco;                                                                                                                                 \
        }                                                                                                                                              \
        goto *dove[op];                                                                                                                                \
    } while (0)
#define C_POI()                                                                                                                                        \
    do {                                                                                                                                               \
        ultimo = op;                                                                                                                                   \
        C_PARTE();                                                                                                                                     \
    } while (0)




static int c64u_corsa_si(uint8_t p)
{
    const unsigned int attesa = maincpu_int_status->global_pending_int;

    return (attesa == IK_NONE || ((attesa & ~(unsigned int)IK_IRQPEND) == IK_IRQ && (p & P_INTERRUPT) && !OPINFO_DISABLES_IRQ(last_opcode_info)
                                  && maincpu_int_status->irq_clk <= maincpu_clk))
           && maincpu_clk < alarm_context_next_pending_clk(maincpu_alarm_context)
           && (int)reg_pc < bank_limit
           && !maincpu_jammed && !cpmcart_z80_started && !autostart_bmc_vivo && !maincpu_clk_limit
           && _mem_read_tab_ptr[0] == zero_read && _mem_write_tab_ptr[0] == zero_store && _mem_read_tab_ptr[1] == ram_read && _mem_write_tab_ptr[1] == ram_store
           && !c64_256k_enabled && !plus256k_enabled;
}





#define GIRO_LUNGO 24
#define GIRO_CICLI 250
#define GIRO_VOLTE 4
#define GIRO_DOPO 250
#ifndef C64U_CORSA_GIRO
#define C64U_CORSA_GIRO(cicli)
#endif
static struct {
    uint32_t parola;
    uint16_t pc, ultimo;
    uint8_t a, x, y, p, sp, n, z, da;
} giro_passo[GIRO_LUNGO];
static uint8_t giro_quale[GIRO_CICLI];
static int giro_quante, giro_dura;
static int giro_righe = 0;
static int giro_riga_si = 0;
static int giro_segue_div = 0;
static int giro_segue_lungo;
#define GIRO_LEGGE_LA_RIGA(parola) (c64u_corsa_modo[(parola) & 0xff] == 5 && ((((parola) >> 8) & 0xffff) == 0xd011 || (((parola) >> 8) & 0xffff) == 0xd012))
static unsigned int giro_ultimo = 0x10000;


static int __attribute__((noinline)) giro_scrive(uint32_t parola, unsigned int pc, unsigned int ultimo, uint8_t a, uint8_t x, uint8_t y, uint8_t p, uint8_t sp, uint8_t n, uint8_t z)
{
    const uint8_t *const ram = mem_ram;
    const unsigned int uno = (parola >> 8) & 0xff, due = (parola >> 8) & 0xffff;
    unsigned int cicli = c64u_corsa_cavallo(parola, pc, x, y, p, sp, n, z), ea, i;

    if (cicli == 0 || giro_quante == GIRO_LUNGO || giro_dura + (int)(cicli & 15) > GIRO_CICLI) {
        return 0;
    }
    switch (c64u_corsa_modo[parola & 0xff]) {
        case 1: case 2: case 3: case 4: case 10: case 23: case 25: case 27: case 28:
            ea = 2;
            break;
        case 5:
            ea = due;
            if (giro_riga_si && GIRO_LEGGE_LA_RIGA(parola)) {
                giro_righe++;
                ea = 2;
            }
            break;
        case 6: ea = (due + x) & 0xffff; break;
        case 7: ea = (due + y) & 0xffff; break;
        case 8: i = (uno + x) & 0xff; ea = ram[i] | ram[i + 1] << 8; break;
        case 9: ea = ((ram[uno] | ram[uno + 1] << 8) + y) & 0xffff; break;
        case 26:
            if (ram[0x100 + sp] != (uint8_t)((pc + 2) >> 8) || ram[0x100 + (uint8_t)(sp - 1)] != (uint8_t)(pc + 2)) {
                return 0;
            }
            ea = 2;
            break;
        default:
            return 0;
    }
    if (!c64u_corsa_vuota(ea)) {
        return 0;
    }
    i = (unsigned int)giro_quante++;
    if (giro_passo[i].parola != parola || giro_passo[i].pc != pc || giro_passo[i].da != giro_dura) {
        giro_segue_div = 0;
    }
    giro_passo[i].parola = parola;
    giro_passo[i].pc = (uint16_t)pc;
    giro_passo[i].ultimo = (uint16_t)ultimo;
    giro_passo[i].a = a;
    giro_passo[i].x = x;
    giro_passo[i].y = y;
    giro_passo[i].p = p;
    giro_passo[i].sp = sp;
    giro_passo[i].n = n;
    giro_passo[i].z = z;
    giro_passo[i].da = (uint8_t)giro_dura;
    for (cicli &= 15; cicli > 0; cicli--) {
        giro_quale[giro_dura++] = (uint8_t)i;
    }
    return 1;
}




#ifndef C64U_CORSA_SALTATA
#define C64U_CORSA_SALTATA(addr, value, resto)
#define GIRO_SI_RICORDA(posto) (giro_segue[posto] != 0)
#define GIRO_RICORDA(posto, stato) giro_segue[posto] = (stato)
#endif
#define GIRO_SI 0x40000000u
#define GIRO_NO 0x80000000u
static uint32_t giro_segue[GIRO_LUNGO * 8];
static unsigned int giro_linea;

static inline __attribute__((always_inline)) uint8_t giro_riga_letta(uint32_t parola)
{
    return (uint8_t)(parola & 0x200 ? giro_linea : (vicii.regs[0x11] & 0x7f) | ((giro_linea & 0x100) >> 1));
}


static unsigned int __attribute__((noinline)) giro_avanti(unsigned int k, int resto, int div)
{
    unsigned int letta = 0;

    for (;;) {
        const uint32_t parola = giro_passo[k].parola;
        const int dura = (k + 1 < (unsigned int)giro_quante ? giro_passo[k + 1].da : giro_dura) - giro_passo[k].da;

        if (resto < dura) {
            return GIRO_SI | letta << 16 | k << 3 | (unsigned int)resto;
        }
        resto -= dura;
        if (GIRO_LEGGE_LA_RIGA(parola)) {
            resto -= c64u_turbo_veloce[(div - resto - 1) & 127];
            if (resto < 0) {
                return GIRO_NO;
            }
            C64U_CORSA_SALTATA((parola >> 8) & 0xffff, giro_riga_letta(parola), resto + 1);
            letta = k + 1;
        }
        k = k + 1 < (unsigned int)giro_quante ? k + 1 : 0;
    }
}


extern uint8_t **_mem_read_base_tab_ptr;
extern uint32_t *mem_read_limit_tab_ptr;










#define DECO_PASSI 6144
#define DECO_LUNGA 1200
#define DECO_TRACCE 250
#define DECO_DURA 2000000
#ifndef DECO_MINIMA
#define DECO_MINIMA 10
#endif
#ifndef DECO_SOGLIA
#define DECO_SOGLIA 6
#endif
#ifndef DECO_RESE
#define DECO_RESE 8
#endif
#define DECO_VIETATO 0xffff
#define S_COLORE 256
#define S_RIGA 259
#define S_VIC 266
#define S_SALTO 269
#define S_LATO 277
#define S_SALTO_JMP 285
#define S_LATO_JMP 286
#define S_JSR 287
#define S_RTS 288
#define S_FINE 289
#define S_FUORI 290
#define S_STA_ABSX_C 291
#define S_STA_ABSY_C 292
#define S_PAGINA 293
#define S_COPPIA 297
#define S_RITARDO 304
#define S_NIENTE 308
#define S_TUTTE 309
#define DECO_COLORI 1
#define DECO_RIGA 2
#define DECO_ALTA 4

typedef struct {
    int32_t vai;
    int32_t punta;
    uint16_t pc;
    int16_t dove;
    uint16_t specie;
    uint8_t op;
    uint8_t uno;
} deco_passo_t;

typedef struct {
    const uint8_t *base;
    const read_func_ptr_t *legge;
    const store_func_ptr_t *scrive;
    unsigned int inizio, fine;
    unsigned int primo, quanti;
    unsigned int codice;
    unsigned int chiede;
    unsigned int buone;
    int giri;
} deco_traccia_t;

static deco_passo_t deco_passo[DECO_PASSI];
static uint8_t deco_sua[DECO_PASSI];
static deco_traccia_t deco_traccia[DECO_TRACCE];
static uint8_t deco_byte[DECO_PASSI * 3];
static uint16_t deco_di[0x10000];
static uint8_t deco_caldo[256];
static uint8_t deco_magre[256];
static uint16_t deco_mosso[64];
static unsigned int deco_passi, deco_quante, deco_quanti_byte;
static CLOCK deco_clk;
static int deco_cartuccia = -2;
static const int *deco_vie = NULL;
static const uint8_t *deco_base;
static unsigned int deco_inizio, deco_codice;
static struct {
    int resto, resto_prima, mancano;
    unsigned int quanti, pc, ultimo;
} deco_st;
enum { DECO_FUORI = 1, DECO_FINE, DECO_LATO, DECO_GIU, DECO_PHI2 };
#ifndef C64U_CORSA_TRACCIA
#define C64U_CORSA_TRACCIA(cicli)
#define C64U_TRACCIA_COLORATA(addr, value, pixel, resto, fila)
#endif

static const uint8_t deco_quanti[29] = {0, 2, 3, 0, 0, 4, 0, 0, 0, 0, 0, 3 + 16, 0, 0, 4 + 16, 0, 0, 0, 0, 5 + 32, 0, 6 + 32, 0, 3, 3 + 16, 4, 6 + 128, 0, 0};

static int __attribute__((noinline, noclone)) deco_corre(const deco_passo_t *t);


static void __attribute__((noinline, cold)) deco_svuota(void)
{
    memset(deco_di, 0, sizeof(deco_di));
    memset(deco_caldo, 0, sizeof(deco_caldo));
    memset(deco_magre, 0, sizeof(deco_magre));
    deco_passi = deco_quante = deco_quanti_byte = 0;
    deco_clk = maincpu_clk;
    deco_cartuccia = mem_cartridge_type;
}


static const uint8_t *deco_legge(unsigned int da, unsigned int a)
{
    const read_func_ptr_t f = _mem_read_tab_ptr[(da >> 8) & 0xff];

    if (a > 0xffff || da < 2 || (da < 0x100 && a != da)) {
        return NULL;
    }
    if (da < 0x100) {
        return mem_ram + da;
    }
    if (_mem_read_tab_ptr[a >> 8] != f || (f != ram_read && f != c64memrom_basic64_read && f != c64memrom_kernal64_read)) {
        return NULL;
    }
    if (f == ram_read) {
        return mem_ram + da;
    }
    if (_mem_read_base_tab_ptr[da >> 8] == NULL || _mem_read_base_tab_ptr[da >> 8] != _mem_read_base_tab_ptr[a >> 8]) {
        return NULL;
    }
    if (f == c64memrom_kernal64_read) {

        return c64memrom_kernal64_rom + (da & 0x1fff);
    }
    return _mem_read_base_tab_ptr[da >> 8] + da;
}


static int deco_scrive(unsigned int da, unsigned int a, unsigned int *chiede)
{
    unsigned int p;

    if (a > 0xffff || da < 2 || (da < 0x100 && a != da)) {
        return 0;
    }
    if (da < 0x100) {
        return _mem_write_tab_ptr[0] == zero_store;
    }
    for (p = da >> 8; p <= a >> 8; p++) {
        const store_func_ptr_t f = _mem_write_tab_ptr[p];

        if ((f == raml_no_ultimax_store || f == ramh_no_ultimax_store) && c64u_corsa_alta) {
            *chiede |= DECO_ALTA;
        } else if (f != ram_store && !(f == ram_hi_store && (da > 0xff00 || a < 0xff00))) {
            return 0;
        }
    }
    return 1;
}


static inline unsigned int deco_del_salto(const deco_passo_t *salto)
{
    return salto->op | (salto->uno == 3 ? OPINFO_DELAYS_INTERRUPT_MSK : 0);
}


static unsigned int deco_una(deco_passo_t *t, unsigned int pc, const uint8_t *base, unsigned int condizioni, unsigned int *chiede)
{
    const uint8_t *punta = mem_ram;
    unsigned int op, uno, due, lungo = 2, specie;
    uint32_t parola;

    __builtin_memcpy(&parola, base + pc, sizeof(parola));
    op = specie = parola & 0xff;
    uno = (parola >> 8) & 0xff;
    due = (parola >> 8) & 0xffff;
    switch (c64u_corsa_modo[op]) {
        case 1:
            lungo = (op & 0x1f) == 0x09 || op == 0xa0 || op == 0xa2 || op == 0xc0 || op == 0xe0 ? 2 : 1;
            break;
        case 2: case 3: case 4: case 8: case 11: case 12: case 13: case 19: case 20:
            if (uno < 2) {
                return 0;
            }
            break;
        case 9: case 18:
            if (((uno + 1) & 0xff) < 3) {
                return 0;
            }
            break;
        case 5:
            lungo = 3;
            if (due == 0xd011 || due == 0xd012) {
                if (!(condizioni & DECO_RIGA)) {
                    return 0;
                }
                *chiede |= DECO_RIGA;
                specie = S_RIGA + (op == 0xad ? 0 : op == 0xae ? 1 : op == 0xac ? 2 : op == 0xcd ? 3 : op == 0xec ? 4 : op == 0xcc ? 5 : op == 0x2c ? 6 : S_TUTTE);
                if (specie >= S_VIC) {
                    return 0;
                }
            } else if ((punta = deco_legge(due, due)) == NULL) {
                return 0;
            }
            break;
        case 6: case 7:
            lungo = 3;
            if ((punta = deco_legge(due, due + 0xff)) == NULL) {
                return 0;
            }
            if (uno == 0 && (op == 0xbd || op == 0xb9 || op == 0xbe || op == 0xbc)) {
                specie = S_PAGINA + (op == 0xbd ? 0 : op == 0xb9 ? 1 : op == 0xbe ? 2 : 3);
            }
            break;
        case 14:
            lungo = 3;
            punta = mem_ram + due;
            if (due >= 0xd000 && due < 0xd030 && _mem_write_tab_ptr[0xd0] == c64u_io_d000_store) {
                if (!(condizioni & DECO_COLORI) || !c64u_corsa_vic[due & 0x3f] || !c64u_corsa_si_scrive(due)) {
                    return 0;
                }
                *chiede |= DECO_COLORI;
                specie = (due >= 0xd020 ? S_COLORE : S_VIC) + (op == 0x8d ? 0 : op == 0x8e ? 1 : 2);
                uno = due & 0x3f;
            } else if (!deco_scrive(due, due, chiede)) {
                return 0;
            }
            break;
        case 15: case 16: case 22:
            lungo = 3;
            punta = mem_ram + due;
            if (due < 0x100 || !c64u_corsa_vuota(due & 0xff00) || (c64u_corsa_modo[op] == 22 && deco_legge(due, due + 0xff) != punta) || !deco_scrive(due, due + 0xff, chiede)) {
                return 0;
            }
            break;
        case 21:
            lungo = 3;
            punta = mem_ram + due;
            if (deco_legge(due, due) != punta || !deco_scrive(due, due, chiede)) {
                return 0;
            }
            break;
        case 10:
            due = (pc + 2 + (unsigned int)(signed char)uno) & 0xffff;
            uno = ((pc + 2) ^ due) & 0xff00 ? 4 : 3;
            specie = S_LATO + (op >> 5);
            punta = mem_ram + due;
            break;
        case 23:
            lungo = 3;
            uno = 0;
            specie = S_LATO_JMP;
            punta = mem_ram + due;
            break;
        case 24: case 25:
            lungo = 1;
            break;
        case 26:
            lungo = 3;
            uno = 0;
            specie = S_JSR;
            punta = mem_ram + due;
            break;
        case 27:
            lungo = 1;
            uno = 0;
            specie = S_RTS;
            break;
        default:
            return 0;
    }
    if (specie < 256 && deco_vie[specie] == 0) {
        return 0;
    }
    t->punta = (int32_t)(punta - mem_ram);
    t->pc = (uint16_t)pc;
    t->dove = 0;
    t->specie = (uint16_t)specie;
    t->op = (uint8_t)op;
    t->uno = (uint8_t)uno;
    return lungo;
}


static int deco_cammina(const deco_passo_t *da, const deco_passo_t *a)
{
    unsigned int presi = 0;

    for (; da <= a; da++) {
        const unsigned int modo = c64u_corsa_modo[da->op];

        if ((modo >= 11 && modo <= 22) || modo == 24 || modo == 25) {
            return 1;
        }
        switch (da->op) {
            case 0xe8: case 0xca:
                if (!(presi & 2)) {
                    return 1;
                }
                break;
            case 0xc8: case 0x88:
                if (!(presi & 4)) {
                    return 1;
                }
                break;
            case 0x0a: case 0x2a: case 0x4a: case 0x6a:
                if (!(presi & 1)) {
                    return 1;
                }
                break;
            case 0xaa: case 0xba:
                presi |= 2;
                break;
            case 0xa8:
                presi |= 4;
                break;
            case 0x8a: case 0x98:
                presi |= 1;
                break;
            default:
                if ((da->op & 0xe3) == 0xa1 || (da->op & 0xe3) == 0xa3) {
                    presi |= 1;
                } else if ((da->op & 0xe3) == 0xa2) {
                    presi |= da->op == 0xa2 || (da->op & 0x0f) == 0x06 || (da->op & 0x0f) == 0x0e ? 2 : 0;
                } else if (da->op == 0xa0 || da->op == 0xa4 || da->op == 0xb4 || da->op == 0xac || da->op == 0xbc) {
                    presi |= 4;
                } else if (((da->op & 0xe3) == 0x61 || (da->op & 0xe3) == 0xe1 || (da->op & 0xe3) == 0x41) && !(presi & 1)) {
                    return 1;
                }
        }
    }
    return 0;
}


static unsigned int __attribute__((noinline)) deco_fai(unsigned int inizio, const uint8_t *base, unsigned int limite, unsigned int condizioni)
{
    unsigned int pc = inizio, n = 0, fatti, i, chiede = 0, primo, finale = S_FUORI, d;
    deco_traccia_t *tr;
    deco_passo_t *p;
    int giri = 0;

    if (deco_vie == NULL) {
        deco_corre(NULL);
        deco_svuota();
    }
    if (inizio < 0x200) {
        deco_di[inizio] = DECO_VIETATO;
        return 0;
    }
    if (deco_passi + DECO_LUNGA + 2 > DECO_PASSI || deco_quante == DECO_TRACCE) {
        deco_svuota();
    }
    primo = deco_passi;
    p = deco_passo + primo;
    while (n < DECO_LUNGA && pc < limite && pc + 2 <= 0xffff) {
        unsigned int lungo;

        if (n != 0 && (unsigned int)(deco_di[pc] - 1) < DECO_VIETATO - 1) {
            finale = S_FINE;
            break;
        }
        lungo = deco_una(&p[n], pc, base, condizioni, &chiede);
        if (lungo == 0) {
            break;
        }
        deco_di[pc] = (uint16_t)(primo + ++n);
        pc += lungo;
        if (p[n - 1].specie == S_LATO_JMP || p[n - 1].specie == S_RTS) {
            break;
        }
    }
    if (n == DECO_LUNGA) {
        finale = S_FINE;
    }
    fatti = n;
    for (i = 0; i < n; i++) {
        if ((c64u_corsa_modo[p[i].op] == 10 || p[i].specie == S_LATO_JMP) && p[i].punta <= p[i].pc && (d = deco_di[p[i].punta] - 1u - primo) <= i
            && !deco_cammina(p + d, p + i) && deco_mosso[p[i].punta & 63] != p[i].punta) {
            n = d;
            finale = S_FUORI;
            break;
        }
    }
    pc = n < fatti ? p[n].pc : pc;
    for (i = 0; i < n; i++) {
        const unsigned int modo = c64u_corsa_modo[p[i].op], da = (unsigned int)p[i].punta;

        if (((modo == 14 && p[i].specie < 256) || modo == 21) ? da >= inizio && da < pc : modo == 22 && da + 0xff >= inizio && da < pc) {
            n = i;
            pc = p[n].pc;
            finale = S_FUORI;
        } else if ((modo == 15 || modo == 16) && da + 0xff >= inizio && da < pc) {
            p[i].specie = modo == 15 ? S_STA_ABSX_C : S_STA_ABSY_C;
        }
    }
    for (i = n; i < fatti; i++) {
        deco_di[p[i].pc] = 0;
    }
    for (i = 0; i < n; i++) {
        if ((c64u_corsa_modo[p[i].op] == 10 || p[i].specie == S_LATO_JMP) && (d = deco_di[p[i].punta] - 1u - primo) < n) {
            p[i].dove = (int16_t)((int)d - (int)i);
            p[i].specie = p[i].specie == S_LATO_JMP ? S_SALTO_JMP : (uint16_t)(p[i].specie - S_LATO + S_SALTO);
            giri |= d <= i;
        }
        p[i].vai = deco_vie[p[i].specie];
    }
    for (i = 0; i + 1 < n; i++) {
        const unsigned int s = p[i].specie, colore = p[i + 1].specie - S_COLORE;
        const unsigned int coppia = s >= S_PAGINA && s < S_PAGINA + 4 ? s - S_PAGINA : s == 0xa9 ? 4 : s == 0xa2 ? 5 : s == 0xa0 ? 6 : 7;

        if (colore < 3 && coppia < 7 && colore == (coppia < 2 || coppia == 4 ? 0u : coppia == 2 || coppia == 5 ? 1u : 2u)) {
            p[i].vai = deco_vie[S_COPPIA + coppia];
        }
    }
    for (i = n, d = 0; i-- > 0;) {
        d = p[i].op == 0xea ? d + 1 : 0;
        if (d >= 3) {
            p[i].uno = (uint8_t)(d < 255 ? d : 255);
            p[i].vai = deco_vie[S_NIENTE];
        }
    }
    for (i = 0; i + 1 < n; i++) {
        const unsigned int o = p[i].op;

        if (p[i + 1].specie == S_SALTO + 6 && p[i + 1].dove == -1 && (o == 0xca || o == 0x88 || o == 0xe8 || o == 0xc8)) {
            p[i].vai = deco_vie[S_RITARDO + (o == 0xca ? 0 : o == 0x88 ? 1 : o == 0xe8 ? 2 : 3)];
        }
    }
    if (n < 2 || (n < DECO_MINIMA && !giri)) {
        for (i = 0; i < n; i++) {
            deco_di[p[i].pc] = 0;
        }
        deco_di[inizio] = DECO_VIETATO;
        return 0;
    }
    p[n].punta = 0;
    p[n].pc = (uint16_t)pc;
    p[n].dove = 0;
    p[n].specie = (uint16_t)finale;
    p[n].op = p[n].uno = 0;
    p[n].vai = deco_vie[finale];
    tr = &deco_traccia[deco_quante];
    tr->base = base;
    tr->legge = _mem_read_tab_ptr;
    tr->scrive = _mem_write_tab_ptr;
    tr->inizio = inizio;
    tr->fine = pc;
    tr->primo = primo;
    tr->quanti = n;
    tr->codice = deco_quanti_byte;
    tr->chiede = chiede;
    tr->buone = 0;
    tr->giri = giri;
    __builtin_memcpy(deco_byte + deco_quanti_byte, base + inizio, pc - inizio);
    memset(deco_sua + primo, (int)deco_quante, n + 1);
    deco_quante++;
    deco_quanti_byte += pc - inizio;
    deco_passi += n + 1;
    return primo + 1;
}


static int deco_uguali(const uint8_t *a, const uint8_t *b, unsigned int n)
{
    uint64_t x, y;

    if (n < 8) {
        while (n != 0) {
            n--;
            if (a[n] != b[n]) {
                return 0;
            }
        }
        return 1;
    }
    for (; n > 32; n -= 32, a += 32, b += 32) {
        uint64_t x1, x2, x3, y1, y2, y3;

        __builtin_memcpy(&x, a, 8);
        __builtin_memcpy(&x1, a + 8, 8);
        __builtin_memcpy(&x2, a + 16, 8);
        __builtin_memcpy(&x3, a + 24, 8);
        __builtin_memcpy(&y, b, 8);
        __builtin_memcpy(&y1, b + 8, 8);
        __builtin_memcpy(&y2, b + 16, 8);
        __builtin_memcpy(&y3, b + 24, 8);
        if (C_RARO(((x ^ y) | (x1 ^ y1) | (x2 ^ y2) | (x3 ^ y3)) != 0)) {
            return 0;
        }
    }
    for (;; a += 8, b += 8, n -= 8) {
        if (n < 8) {
            a -= 8 - n;
            b -= 8 - n;
            n = 8;
        }
        __builtin_memcpy(&x, a, 8);
        __builtin_memcpy(&y, b, 8);
        if (x != y) {
            return 0;
        }
        if (n == 8) {
            return 1;
        }
    }
}


static unsigned int __attribute__((noinline)) deco_entra(unsigned int p, unsigned int pc, const uint8_t *base, unsigned int limite, unsigned int condizioni)
{
    deco_traccia_t *const tr = &deco_traccia[deco_sua[p]];
    const unsigned int da = tr->giri ? tr->inizio : pc;
    unsigned int i;

    if (C_SPESSO(tr->legge == _mem_read_tab_ptr && tr->scrive == _mem_write_tab_ptr && tr->base == base && !(tr->chiede & ~condizioni)
                 && deco_uguali(base + da, deco_byte + tr->codice + (da - tr->inizio), tr->fine - da))) {
        tr->buone++;
        deco_base = base;
        deco_inizio = tr->inizio;
        deco_codice = tr->fine - tr->inizio;
        return p + 1;
    }
    for (i = tr->primo; i < tr->primo + tr->quanti; i++) {
        if (deco_di[deco_passo[i].pc] == i + 1) {
            deco_di[deco_passo[i].pc] = 0;
        }
    }
    if (tr->buone < DECO_RESE) {
        deco_di[pc] = DECO_VIETATO;
        return 0;
    }
    i = deco_fai(pc, base, limite, condizioni);
    if (i != 0) {
        const deco_traccia_t *const nuova = &deco_traccia[deco_sua[i - 1]];

        deco_base = base;
        deco_inizio = nuova->inizio;
        deco_codice = nuova->fine - nuova->inizio;
    }
    return i;
}


static void deco_e_mosso(unsigned int pc)
{
    deco_mosso[pc & 63] = (uint16_t)pc;
    if (deco_di[pc] == DECO_VIETATO) {
        deco_di[pc] = 0;
    }
    deco_caldo[(pc ^ pc >> 8) & 0xff] = DECO_SOGLIA - 1;
}


#define V_PUNTA (ram + t->punta)
#define V_IMM(dest) { dest = t->uno; resto -= 2; }
#define V_ZP(dest) { dest = ram[t->uno]; resto -= 3; }
#define V_ZPI(dest, indice) { ea = (t->uno + (indice)) & 0xff; if (C_RARO(ea < 2)) { goto t_fuori; } dest = ram[ea]; resto -= 4; }
#define V_ZPX(dest) V_ZPI(dest, reg_x)
#define V_ZPY(dest) V_ZPI(dest, reg_y)
#define V_ABS(dest) { dest = *V_PUNTA; resto -= 4; }
#define V_ABSI(dest, indice) { const unsigned int i_ = (indice); dest = V_PUNTA[i_]; resto -= 4 + (int)((t->uno + i_) >> 8); }
#define V_PAGX(dest) { dest = V_PUNTA[reg_x]; resto -= 4; }
#define V_PAGY(dest) { dest = V_PUNTA[reg_y]; resto -= 4; }
#define V_ABSX(dest) V_ABSI(dest, reg_x)
#define V_ABSY(dest) V_ABSI(dest, reg_y)
#define V_INDX(dest)                                                                                                                                   \
    {                                                                                                                                                  \
        const unsigned int zp_ = (t->uno + reg_x) & 0xff;                                                                                              \
        if (C_RARO(((zp_ + 1) & 0xff) < 3)) { goto t_fuori; }                                                                                          \
        ea = ram[zp_] | ram[zp_ + 1] << 8;                                                                                                             \
        if (C_RARO(legge[ea >> 8] != ram_read)) { goto t_fuori; }                                                                                      \
        dest = ram[ea];                                                                                                                                \
        resto -= 6;                                                                                                                                    \
    }
#define V_INDY(dest)                                                                                                                                   \
    {                                                                                                                                                  \
        uint16_t punta_;                                                                                                                               \
        __builtin_memcpy(&punta_, ram + t->uno, 2);                                                                                                    \
        ea = (punta_ + reg_y) & 0xffff;                                                                                                                \
        if (C_RARO(legge[ea >> 8] != ram_read || legge[punta_ >> 8] != ram_read)) { goto t_fuori; }                                                    \
        dest = ram[ea];                                                                                                                                \
        resto -= 5 + (int)(((punta_ & 0xff) + reg_y) >> 8);                                                                                            \
    }

#define V_RIGA(dest)                                                                                                                                   \
    {                                                                                                                                                  \
        const int dopo_ = resto - 3 - c64u_turbo_veloce[(div - resto + 3) & 127];                                                                      \
        const unsigned int riga_ = vicii.raster_line;                                                                                                  \
        const uint8_t letto_ = (uint8_t)(t->uno & 2 ? riga_ : (vicii.regs[0x11] & 0x7f) | ((riga_ & 0x100) >> 1));                                     \
        if (C_RARO(dopo_ < 1)) { goto t_fuori; }                                                                                                       \
        dest = letto_;                                                                                                                                 \
        vicii.last_bus_phi2 = letto_;                                                                                                                  \
        C64U_CORSA_LETTA(0xd000 + t->uno, letto_, dopo_)                                                                                               \
        resto = dopo_ - 1;                                                                                                                             \
    }
#define W_ZP(valore) { ram[t->uno] = (uint8_t)(valore); resto -= 3; }
#define W_ZPI(valore, indice) { ea = (t->uno + (indice)) & 0xff; if (C_RARO(ea < 2)) { goto t_fuori; } ram[ea] = (uint8_t)(valore); resto -= 4; }
#define W_ABS(valore) { *V_PUNTA = (uint8_t)(valore); resto -= 4; }
#define W_ABSI(valore, indice) { V_PUNTA[indice] = (uint8_t)(valore); resto -= 5; }
#define W_ABSI_C(valore, indice) { ea = (unsigned int)t->punta + (indice); if (C_RARO(ea - inizio < codice)) { goto t_fuori; } ram[ea] = (uint8_t)(valore); resto -= 5; }
#define W_INDY(valore)                                                                                                                                 \
    {                                                                                                                                                  \
        uint16_t punta_;                                                                                                                               \
        __builtin_memcpy(&punta_, ram + t->uno, 2);                                                                                                    \
        ea = (punta_ + reg_y) & 0xffff;                                                                                                                \
        if (C_RARO(scrive[ea >> 8] != ram_store || legge[punta_ >> 8] != ram_read || ea - inizio < codice)) { goto t_fuori; }                          \
        ram[ea] = (uint8_t)(valore);                                                                                                                   \
        resto -= 6;                                                                                                                                    \
    }

#define W_COLORE(valore)                                                                                                                               \
    {                                                                                                                                                  \
        const uint8_t v_ = (uint8_t)(valore);                                                                                                          \
        const unsigned int r_ = t->uno;                                                                                                                \
        const uint32_t dove_ = pixel[resto & 127];                                                                                                     \
        vic->last_bus_phi2 = v_;                                                                                                                       \
        vic->regs[r_] = v_ & 0x0f;                                                                                                                     \
        *fila++ = r_ | (uint32_t)(v_ & 0x0f) << 8 | dove_;                                                                                             \
        C64U_TRACCIA_COLORATA(0xd000 + r_, v_, dove_ >> 16, resto - 3, fila)                                                                           \
        resto -= 4;                                                                                                                                    \
    }

#define T_RITARDO(sola, reg, passo)                                                                                                                    \
    {                                                                                                                                                  \
        const unsigned int cicli_ = 2u + t[1].uno;                                                                                                     \
        const unsigned int restano_ = (uint8_t)((passo) < 0 ? reg - 1 : 0xff - reg); \
        unsigned int volte_ = (unsigned int)resto / cicli_;                                                                                            \
        volte_ = volte_ < restano_ ? volte_ : restano_;                                                                                                \
        if (volte_ != 0) {                                                                                                                             \
            reg = (uint8_t)(reg + (passo) * (int)volte_);                                                                                              \
            LOCAL_SET_NZ(reg);                                                                                                                         \
            resto -= (int)(volte_ * cicli_);                                                                                                           \
            salto = t + 1;                                                                                                                             \
            salto_a = t;                                                                                                                               \
        }                                                                                                                                              \
        goto sola;                                                                                                                                     \
    }

#define T_COPPIA(sola, reg, carica, cicli)                                                                                                             \
    if (C_RARO(resto < (cicli) + 4)) {                                                                                                                 \
        goto sola;                                                                                                                                     \
    }                                                                                                                                                  \
    reg = carica;                                                                                                                                      \
    LOCAL_SET_NZ(reg);                                                                                                                                 \
    {                                                                                                                                                  \
        const unsigned int r_ = t[1].uno;                                                                                                              \
        const uint32_t dove_ = pixel[(resto - (cicli)) & 127];                                                                                         \
        vic->last_bus_phi2 = reg;                                                                                                                      \
        vic->regs[r_] = reg & 0x0f;                                                                                                                    \
        *fila++ = r_ | (uint32_t)(reg & 0x0f) << 8 | dove_;                                                                                            \
        C64U_TRACCIA_COLORATA(0xd000 + r_, reg, dove_ >> 16, resto - (cicli) - 3, fila)                                                                \
    }                                                                                                                                                  \
    resto -= (cicli) + 4;                                                                                                                              \
    t += 2;                                                                                                                                            \
    T_VAI();
#define W_VIC(valore)                                                                                                                                  \
    {                                                                                                                                                  \
        if (C_RARO(c64u_corsa_scrive(0xd000 + t->uno, (uint8_t)(valore), resto - 3, 1) < 0)) { goto t_fuori; }                                         \
        resto = c64u_turbo_resto - 1;                                                                                                                  \
    }
#define M_ZP(dest) { cella = ram + t->uno; dest = *cella; resto -= 5; }
#define M_ABS(dest) { cella = V_PUNTA; dest = *cella; resto -= 6; }
#define M_ZPX(dest) { ea = (t->uno + reg_x) & 0xff; if (C_RARO(ea < 2)) { goto t_fuori; } cella = ram + ea; dest = *cella; resto -= 6; }
#define M_ABSX(dest) { cella = V_PUNTA + reg_x; dest = *cella; resto -= 7; }
#define M_SCRIVE(vecchio, nuovo) *cella = (uint8_t)(nuovo);

#define T_ULTIMO (salto_a != t ? t[-1].op : salto != NULL ? deco_del_salto(salto) : entrato)
#define T_PROVA(cicli) if (C_RARO(resto < (cicli))) { goto t_poco; }
#define T_VAI() goto *(&&t_fuori + t->vai)
#define T_POI() do { t++; T_VAI(); } while (0)

#define T_SALTO(condizione)                                                                                                                            \
    if (condizione) {                                                                                                                                  \
        resto -= t->uno;                                                                                                                               \
        salto = t;                                                                                                                                     \
        t += t->dove;                                                                                                                                  \
        salto_a = t;                                                                                                                                   \
        T_VAI();                                                                                                                                       \
    }                                                                                                                                                  \
    resto -= 2;                                                                                                                                        \
    T_POI();

#define T_LATO(condizione)                                                                                                                             \
    if (condizione) {                                                                                                                                  \
        resto -= t->uno;                                                                                                                               \
        goto t_lato;                                                                                                                                   \
    }                                                                                                                                                  \
    resto -= 2;                                                                                                                                        \
    T_POI();

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpointer-arith"
#pragma push_macro("INC_PC")
#undef INC_PC
#define INC_PC(value) ((void)0)







static int __attribute__((noinline, noclone)) deco_corre(const deco_passo_t *t)
{
    static const int con_prova[S_TUTTE] = {
        [0x01] = &&v_01 - &&t_fuori, [0x05] = &&v_05 - &&t_fuori, [0x09] = &&v_09 - &&t_fuori, [0x0d] = &&v_0d - &&t_fuori, [0x11] = &&v_11 - &&t_fuori, [0x15] = &&v_15 - &&t_fuori,
        [0x19] = &&v_19 - &&t_fuori, [0x1d] = &&v_1d - &&t_fuori, [0x21] = &&v_21 - &&t_fuori, [0x25] = &&v_25 - &&t_fuori, [0x29] = &&v_29 - &&t_fuori, [0x2d] = &&v_2d - &&t_fuori,
        [0x31] = &&v_31 - &&t_fuori, [0x35] = &&v_35 - &&t_fuori, [0x39] = &&v_39 - &&t_fuori, [0x3d] = &&v_3d - &&t_fuori, [0x41] = &&v_41 - &&t_fuori, [0x45] = &&v_45 - &&t_fuori,
        [0x49] = &&v_49 - &&t_fuori, [0x4d] = &&v_4d - &&t_fuori, [0x51] = &&v_51 - &&t_fuori, [0x55] = &&v_55 - &&t_fuori, [0x59] = &&v_59 - &&t_fuori, [0x5d] = &&v_5d - &&t_fuori,
        [0x61] = &&v_61 - &&t_fuori, [0x65] = &&v_65 - &&t_fuori, [0x69] = &&v_69 - &&t_fuori, [0x6d] = &&v_6d - &&t_fuori, [0x71] = &&v_71 - &&t_fuori, [0x75] = &&v_75 - &&t_fuori,
        [0x79] = &&v_79 - &&t_fuori, [0x7d] = &&v_7d - &&t_fuori, [0xc1] = &&v_c1 - &&t_fuori, [0xc5] = &&v_c5 - &&t_fuori, [0xc9] = &&v_c9 - &&t_fuori, [0xcd] = &&v_cd - &&t_fuori,
        [0xd1] = &&v_d1 - &&t_fuori, [0xd5] = &&v_d5 - &&t_fuori, [0xd9] = &&v_d9 - &&t_fuori, [0xdd] = &&v_dd - &&t_fuori, [0xe1] = &&v_e1 - &&t_fuori, [0xe5] = &&v_e5 - &&t_fuori,
        [0xe9] = &&v_e9 - &&t_fuori, [0xed] = &&v_ed - &&t_fuori, [0xf1] = &&v_f1 - &&t_fuori, [0xf5] = &&v_f5 - &&t_fuori, [0xf9] = &&v_f9 - &&t_fuori, [0xfd] = &&v_fd - &&t_fuori,
        [0xa1] = &&v_a1 - &&t_fuori, [0xa5] = &&v_a5 - &&t_fuori, [0xa9] = &&v_a9 - &&t_fuori, [0xad] = &&v_ad - &&t_fuori, [0xb1] = &&v_b1 - &&t_fuori, [0xb5] = &&v_b5 - &&t_fuori,
        [0xb9] = &&v_b9 - &&t_fuori, [0xbd] = &&v_bd - &&t_fuori, [0xa2] = &&v_a2 - &&t_fuori, [0xa6] = &&v_a6 - &&t_fuori, [0xae] = &&v_ae - &&t_fuori, [0xb6] = &&v_b6 - &&t_fuori,
        [0xbe] = &&v_be - &&t_fuori, [0xa0] = &&v_a0 - &&t_fuori, [0xa4] = &&v_a4 - &&t_fuori, [0xac] = &&v_ac - &&t_fuori, [0xb4] = &&v_b4 - &&t_fuori, [0xbc] = &&v_bc - &&t_fuori,
        [0xe0] = &&v_e0 - &&t_fuori, [0xe4] = &&v_e4 - &&t_fuori, [0xec] = &&v_ec - &&t_fuori, [0xc0] = &&v_c0 - &&t_fuori, [0xc4] = &&v_c4 - &&t_fuori, [0xcc] = &&v_cc - &&t_fuori,
        [0x24] = &&v_24 - &&t_fuori, [0x2c] = &&v_2c - &&t_fuori, [0x85] = &&v_85 - &&t_fuori, [0x95] = &&v_95 - &&t_fuori, [0x8d] = &&v_8d - &&t_fuori, [0x86] = &&v_86 - &&t_fuori,
        [0x96] = &&v_96 - &&t_fuori, [0x8e] = &&v_8e - &&t_fuori, [0x84] = &&v_84 - &&t_fuori, [0x94] = &&v_94 - &&t_fuori, [0x8c] = &&v_8c - &&t_fuori, [0x9d] = &&v_9d - &&t_fuori,
        [0x99] = &&v_99 - &&t_fuori, [0x91] = &&v_91 - &&t_fuori, [0x06] = &&v_06 - &&t_fuori, [0x0e] = &&v_0e - &&t_fuori, [0x16] = &&v_16 - &&t_fuori, [0x1e] = &&v_1e - &&t_fuori,
        [0x26] = &&v_26 - &&t_fuori, [0x2e] = &&v_2e - &&t_fuori, [0x36] = &&v_36 - &&t_fuori, [0x3e] = &&v_3e - &&t_fuori, [0x46] = &&v_46 - &&t_fuori, [0x4e] = &&v_4e - &&t_fuori,
        [0x56] = &&v_56 - &&t_fuori, [0x5e] = &&v_5e - &&t_fuori, [0x66] = &&v_66 - &&t_fuori, [0x6e] = &&v_6e - &&t_fuori, [0x76] = &&v_76 - &&t_fuori, [0x7e] = &&v_7e - &&t_fuori,
        [0xc6] = &&v_c6 - &&t_fuori, [0xce] = &&v_ce - &&t_fuori, [0xd6] = &&v_d6 - &&t_fuori, [0xde] = &&v_de - &&t_fuori, [0xe6] = &&v_e6 - &&t_fuori, [0xee] = &&v_ee - &&t_fuori,
        [0xf6] = &&v_f6 - &&t_fuori, [0xfe] = &&v_fe - &&t_fuori, [0x0a] = &&v_0a - &&t_fuori, [0x2a] = &&v_2a - &&t_fuori, [0x4a] = &&v_4a - &&t_fuori, [0x6a] = &&v_6a - &&t_fuori,
        [0xe8] = &&v_e8 - &&t_fuori, [0xc8] = &&v_c8 - &&t_fuori, [0xca] = &&v_ca - &&t_fuori, [0x88] = &&v_88 - &&t_fuori, [0xaa] = &&v_aa - &&t_fuori, [0xa8] = &&v_a8 - &&t_fuori,
        [0x8a] = &&v_8a - &&t_fuori, [0x98] = &&v_98 - &&t_fuori, [0xba] = &&v_ba - &&t_fuori, [0x9a] = &&v_9a - &&t_fuori, [0x18] = &&v_18 - &&t_fuori, [0x38] = &&v_38 - &&t_fuori,
        [0xb8] = &&v_b8 - &&t_fuori, [0xd8] = &&v_d8 - &&t_fuori, [0xf8] = &&v_f8 - &&t_fuori, [0xea] = &&v_ea - &&t_fuori, [0x48] = &&v_48 - &&t_fuori, [0x08] = &&v_08 - &&t_fuori,
        [0x68] = &&v_68 - &&t_fuori, [S_COLORE + 0] = &&v_colore_0 - &&t_fuori, [S_COLORE + 1] = &&v_colore_1 - &&t_fuori, [S_COLORE + 2] = &&v_colore_2 - &&t_fuori, [S_RIGA + 0] = &&v_riga_0 - &&t_fuori, [S_RIGA + 1] = &&v_riga_1 - &&t_fuori,
        [S_RIGA + 2] = &&v_riga_2 - &&t_fuori, [S_RIGA + 3] = &&v_riga_3 - &&t_fuori, [S_RIGA + 4] = &&v_riga_4 - &&t_fuori, [S_RIGA + 5] = &&v_riga_5 - &&t_fuori, [S_RIGA + 6] = &&v_riga_6 - &&t_fuori, [S_VIC + 0] = &&v_vic_0 - &&t_fuori,
        [S_VIC + 1] = &&v_vic_1 - &&t_fuori, [S_VIC + 2] = &&v_vic_2 - &&t_fuori, [S_SALTO + 0] = &&v_salto_0 - &&t_fuori, [S_LATO + 0] = &&v_lato_0 - &&t_fuori, [S_SALTO + 1] = &&v_salto_1 - &&t_fuori, [S_LATO + 1] = &&v_lato_1 - &&t_fuori,
        [S_SALTO + 2] = &&v_salto_2 - &&t_fuori, [S_LATO + 2] = &&v_lato_2 - &&t_fuori, [S_SALTO + 3] = &&v_salto_3 - &&t_fuori, [S_LATO + 3] = &&v_lato_3 - &&t_fuori, [S_SALTO + 4] = &&v_salto_4 - &&t_fuori, [S_LATO + 4] = &&v_lato_4 - &&t_fuori,
        [S_SALTO + 5] = &&v_salto_5 - &&t_fuori, [S_LATO + 5] = &&v_lato_5 - &&t_fuori, [S_SALTO + 6] = &&v_salto_6 - &&t_fuori, [S_LATO + 6] = &&v_lato_6 - &&t_fuori, [S_SALTO + 7] = &&v_salto_7 - &&t_fuori, [S_LATO + 7] = &&v_lato_7 - &&t_fuori,
        [S_PAGINA + 0] = &&v_pagina_0 - &&t_fuori, [S_PAGINA + 1] = &&v_pagina_1 - &&t_fuori, [S_PAGINA + 2] = &&v_pagina_2 - &&t_fuori, [S_PAGINA + 3] = &&v_pagina_3 - &&t_fuori, [S_SALTO_JMP] = &&v_salto_jmp - &&t_fuori, [S_LATO_JMP] = &&v_lato_jmp - &&t_fuori,
        [S_JSR] = &&v_jsr - &&t_fuori, [S_RTS] = &&v_rts - &&t_fuori, [S_STA_ABSX_C] = &&v_9d_c - &&t_fuori, [S_STA_ABSY_C] = &&v_99_c - &&t_fuori, [S_FINE] = &&v_fine - &&t_fuori, [S_NIENTE] = &&v_niente - &&t_fuori,
        [S_COPPIA + 0] = &&v_coppia_0 - &&t_fuori, [S_COPPIA + 1] = &&v_coppia_1 - &&t_fuori, [S_COPPIA + 2] = &&v_coppia_2 - &&t_fuori, [S_COPPIA + 3] = &&v_coppia_3 - &&t_fuori, [S_COPPIA + 4] = &&v_coppia_4 - &&t_fuori, [S_COPPIA + 5] = &&v_coppia_5 - &&t_fuori,
        [S_COPPIA + 6] = &&v_coppia_6 - &&t_fuori, [S_RITARDO + 0] = &&v_ritardo_0 - &&t_fuori, [S_RITARDO + 1] = &&v_ritardo_1 - &&t_fuori, [S_RITARDO + 2] = &&v_ritardo_2 - &&t_fuori, [S_RITARDO + 3] = &&v_ritardo_3 - &&t_fuori,
    };
    static const int senza_prova[S_TUTTE] = {
        [0x01] = &&d_01 - &&t_fuori, [0x05] = &&d_05 - &&t_fuori, [0x09] = &&d_09 - &&t_fuori, [0x0d] = &&d_0d - &&t_fuori, [0x11] = &&d_11 - &&t_fuori, [0x15] = &&d_15 - &&t_fuori,
        [0x19] = &&d_19 - &&t_fuori, [0x1d] = &&d_1d - &&t_fuori, [0x21] = &&d_21 - &&t_fuori, [0x25] = &&d_25 - &&t_fuori, [0x29] = &&d_29 - &&t_fuori, [0x2d] = &&d_2d - &&t_fuori,
        [0x31] = &&d_31 - &&t_fuori, [0x35] = &&d_35 - &&t_fuori, [0x39] = &&d_39 - &&t_fuori, [0x3d] = &&d_3d - &&t_fuori, [0x41] = &&d_41 - &&t_fuori, [0x45] = &&d_45 - &&t_fuori,
        [0x49] = &&d_49 - &&t_fuori, [0x4d] = &&d_4d - &&t_fuori, [0x51] = &&d_51 - &&t_fuori, [0x55] = &&d_55 - &&t_fuori, [0x59] = &&d_59 - &&t_fuori, [0x5d] = &&d_5d - &&t_fuori,
        [0x61] = &&d_61 - &&t_fuori, [0x65] = &&d_65 - &&t_fuori, [0x69] = &&d_69 - &&t_fuori, [0x6d] = &&d_6d - &&t_fuori, [0x71] = &&d_71 - &&t_fuori, [0x75] = &&d_75 - &&t_fuori,
        [0x79] = &&d_79 - &&t_fuori, [0x7d] = &&d_7d - &&t_fuori, [0xc1] = &&d_c1 - &&t_fuori, [0xc5] = &&d_c5 - &&t_fuori, [0xc9] = &&d_c9 - &&t_fuori, [0xcd] = &&d_cd - &&t_fuori,
        [0xd1] = &&d_d1 - &&t_fuori, [0xd5] = &&d_d5 - &&t_fuori, [0xd9] = &&d_d9 - &&t_fuori, [0xdd] = &&d_dd - &&t_fuori, [0xe1] = &&d_e1 - &&t_fuori, [0xe5] = &&d_e5 - &&t_fuori,
        [0xe9] = &&d_e9 - &&t_fuori, [0xed] = &&d_ed - &&t_fuori, [0xf1] = &&d_f1 - &&t_fuori, [0xf5] = &&d_f5 - &&t_fuori, [0xf9] = &&d_f9 - &&t_fuori, [0xfd] = &&d_fd - &&t_fuori,
        [0xa1] = &&d_a1 - &&t_fuori, [0xa5] = &&d_a5 - &&t_fuori, [0xa9] = &&d_a9 - &&t_fuori, [0xad] = &&d_ad - &&t_fuori, [0xb1] = &&d_b1 - &&t_fuori, [0xb5] = &&d_b5 - &&t_fuori,
        [0xb9] = &&d_b9 - &&t_fuori, [0xbd] = &&d_bd - &&t_fuori, [0xa2] = &&d_a2 - &&t_fuori, [0xa6] = &&d_a6 - &&t_fuori, [0xae] = &&d_ae - &&t_fuori, [0xb6] = &&d_b6 - &&t_fuori,
        [0xbe] = &&d_be - &&t_fuori, [0xa0] = &&d_a0 - &&t_fuori, [0xa4] = &&d_a4 - &&t_fuori, [0xac] = &&d_ac - &&t_fuori, [0xb4] = &&d_b4 - &&t_fuori, [0xbc] = &&d_bc - &&t_fuori,
        [0xe0] = &&d_e0 - &&t_fuori, [0xe4] = &&d_e4 - &&t_fuori, [0xec] = &&d_ec - &&t_fuori, [0xc0] = &&d_c0 - &&t_fuori, [0xc4] = &&d_c4 - &&t_fuori, [0xcc] = &&d_cc - &&t_fuori,
        [0x24] = &&d_24 - &&t_fuori, [0x2c] = &&d_2c - &&t_fuori, [0x85] = &&d_85 - &&t_fuori, [0x95] = &&d_95 - &&t_fuori, [0x8d] = &&d_8d - &&t_fuori, [0x86] = &&d_86 - &&t_fuori,
        [0x96] = &&d_96 - &&t_fuori, [0x8e] = &&d_8e - &&t_fuori, [0x84] = &&d_84 - &&t_fuori, [0x94] = &&d_94 - &&t_fuori, [0x8c] = &&d_8c - &&t_fuori, [0x9d] = &&d_9d - &&t_fuori,
        [0x99] = &&d_99 - &&t_fuori, [0x91] = &&d_91 - &&t_fuori, [0x06] = &&d_06 - &&t_fuori, [0x0e] = &&d_0e - &&t_fuori, [0x16] = &&d_16 - &&t_fuori, [0x1e] = &&d_1e - &&t_fuori,
        [0x26] = &&d_26 - &&t_fuori, [0x2e] = &&d_2e - &&t_fuori, [0x36] = &&d_36 - &&t_fuori, [0x3e] = &&d_3e - &&t_fuori, [0x46] = &&d_46 - &&t_fuori, [0x4e] = &&d_4e - &&t_fuori,
        [0x56] = &&d_56 - &&t_fuori, [0x5e] = &&d_5e - &&t_fuori, [0x66] = &&d_66 - &&t_fuori, [0x6e] = &&d_6e - &&t_fuori, [0x76] = &&d_76 - &&t_fuori, [0x7e] = &&d_7e - &&t_fuori,
        [0xc6] = &&d_c6 - &&t_fuori, [0xce] = &&d_ce - &&t_fuori, [0xd6] = &&d_d6 - &&t_fuori, [0xde] = &&d_de - &&t_fuori, [0xe6] = &&d_e6 - &&t_fuori, [0xee] = &&d_ee - &&t_fuori,
        [0xf6] = &&d_f6 - &&t_fuori, [0xfe] = &&d_fe - &&t_fuori, [0x0a] = &&d_0a - &&t_fuori, [0x2a] = &&d_2a - &&t_fuori, [0x4a] = &&d_4a - &&t_fuori, [0x6a] = &&d_6a - &&t_fuori,
        [0xe8] = &&d_e8 - &&t_fuori, [0xc8] = &&d_c8 - &&t_fuori, [0xca] = &&d_ca - &&t_fuori, [0x88] = &&d_88 - &&t_fuori, [0xaa] = &&d_aa - &&t_fuori, [0xa8] = &&d_a8 - &&t_fuori,
        [0x8a] = &&d_8a - &&t_fuori, [0x98] = &&d_98 - &&t_fuori, [0xba] = &&d_ba - &&t_fuori, [0x9a] = &&d_9a - &&t_fuori, [0x18] = &&d_18 - &&t_fuori, [0x38] = &&d_38 - &&t_fuori,
        [0xb8] = &&d_b8 - &&t_fuori, [0xd8] = &&d_d8 - &&t_fuori, [0xf8] = &&d_f8 - &&t_fuori, [0xea] = &&d_ea - &&t_fuori, [0x48] = &&d_48 - &&t_fuori, [0x08] = &&d_08 - &&t_fuori,
        [0x68] = &&d_68 - &&t_fuori, [S_COLORE + 0] = &&d_colore_0 - &&t_fuori, [S_COLORE + 1] = &&d_colore_1 - &&t_fuori, [S_COLORE + 2] = &&d_colore_2 - &&t_fuori, [S_RIGA + 0] = &&d_riga_0 - &&t_fuori, [S_RIGA + 1] = &&d_riga_1 - &&t_fuori,
        [S_RIGA + 2] = &&d_riga_2 - &&t_fuori, [S_RIGA + 3] = &&d_riga_3 - &&t_fuori, [S_RIGA + 4] = &&d_riga_4 - &&t_fuori, [S_RIGA + 5] = &&d_riga_5 - &&t_fuori, [S_RIGA + 6] = &&d_riga_6 - &&t_fuori, [S_VIC + 0] = &&d_vic_0 - &&t_fuori,
        [S_VIC + 1] = &&d_vic_1 - &&t_fuori, [S_VIC + 2] = &&d_vic_2 - &&t_fuori, [S_SALTO + 0] = &&d_salto_0 - &&t_fuori, [S_LATO + 0] = &&d_lato_0 - &&t_fuori, [S_SALTO + 1] = &&d_salto_1 - &&t_fuori, [S_LATO + 1] = &&d_lato_1 - &&t_fuori,
        [S_SALTO + 2] = &&d_salto_2 - &&t_fuori, [S_LATO + 2] = &&d_lato_2 - &&t_fuori, [S_SALTO + 3] = &&d_salto_3 - &&t_fuori, [S_LATO + 3] = &&d_lato_3 - &&t_fuori, [S_SALTO + 4] = &&d_salto_4 - &&t_fuori, [S_LATO + 4] = &&d_lato_4 - &&t_fuori,
        [S_SALTO + 5] = &&d_salto_5 - &&t_fuori, [S_LATO + 5] = &&d_lato_5 - &&t_fuori, [S_SALTO + 6] = &&d_salto_6 - &&t_fuori, [S_LATO + 6] = &&d_lato_6 - &&t_fuori, [S_SALTO + 7] = &&d_salto_7 - &&t_fuori, [S_LATO + 7] = &&d_lato_7 - &&t_fuori,
        [S_PAGINA + 0] = &&d_pagina_0 - &&t_fuori, [S_PAGINA + 1] = &&d_pagina_1 - &&t_fuori, [S_PAGINA + 2] = &&d_pagina_2 - &&t_fuori, [S_PAGINA + 3] = &&d_pagina_3 - &&t_fuori, [S_SALTO_JMP] = &&d_salto_jmp - &&t_fuori, [S_LATO_JMP] = &&d_lato_jmp - &&t_fuori,
        [S_JSR] = &&d_jsr - &&t_fuori, [S_RTS] = &&d_rts - &&t_fuori, [S_STA_ABSX_C] = &&d_9d_c - &&t_fuori, [S_STA_ABSY_C] = &&d_99_c - &&t_fuori,
    };
    const deco_passo_t *const entrata = t;
    const deco_passo_t *salto_a = t, *salto = NULL;
    const unsigned int entrato = deco_st.ultimo;
    const CLOCK clk = maincpu_clk;
    const int resto_li = deco_st.resto;
    uint8_t *ram = mem_ram;
    vicii_t *vic = &vicii;
    const uint32_t *pixel = traccia_pixel;
    const read_func_ptr_t *const legge = _mem_read_tab_ptr;
    const store_func_ptr_t *const scrive = _mem_write_tab_ptr;
    const unsigned int inizio = deco_inizio, codice = deco_codice;
    const int div = c64u_turbo_div;
    int resto = deco_st.resto, resto_prima = deco_st.resto_prima, mancano = 0, esito;
    unsigned int quanti = 0, ea;
    uint8_t *cella;
    uint32_t *fila;
    uint8_t reg_a, reg_x, reg_y, reg_p, reg_sp, flag_n, flag_z;

    if (C_RARO(t == NULL)) {
        deco_vie = con_prova;
        return 0;
    }
    reg_a = c64u_corsa_reg.a;
    reg_x = c64u_corsa_reg.x;
    reg_y = c64u_corsa_reg.y;
    reg_p = c64u_corsa_reg.p;
    reg_sp = c64u_corsa_reg.sp;
    flag_n = c64u_corsa_reg.n;
    flag_z = c64u_corsa_reg.z;
    fila = vicii_c64u_fila + vicii_c64u_quanti;
    __asm__("" : "+r"(ram), "+r"(vic), "+r"(pixel));
    T_VAI();

v_01: T_PROVA(6) d_01: ORA(V_INDX, 2); T_POI();
v_05: T_PROVA(3) d_05: ORA(V_ZP, 2); T_POI();
v_09: T_PROVA(2) d_09: ORA(V_IMM, 2); T_POI();
v_0d: T_PROVA(4) d_0d: ORA(V_ABS, 3); T_POI();
v_11: T_PROVA(6) d_11: ORA(V_INDY, 2); T_POI();
v_15: T_PROVA(4) d_15: ORA(V_ZPX, 2); T_POI();
v_19: T_PROVA(5) d_19: ORA(V_ABSY, 3); T_POI();
v_1d: T_PROVA(5) d_1d: ORA(V_ABSX, 3); T_POI();
v_21: T_PROVA(6) d_21: AND(V_INDX, 2); T_POI();
v_25: T_PROVA(3) d_25: AND(V_ZP, 2); T_POI();
v_29: T_PROVA(2) d_29: AND(V_IMM, 2); T_POI();
v_2d: T_PROVA(4) d_2d: AND(V_ABS, 3); T_POI();
v_31: T_PROVA(6) d_31: AND(V_INDY, 2); T_POI();
v_35: T_PROVA(4) d_35: AND(V_ZPX, 2); T_POI();
v_39: T_PROVA(5) d_39: AND(V_ABSY, 3); T_POI();
v_3d: T_PROVA(5) d_3d: AND(V_ABSX, 3); T_POI();
v_41: T_PROVA(6) d_41: EOR(V_INDX, 2); T_POI();
v_45: T_PROVA(3) d_45: EOR(V_ZP, 2); T_POI();
v_49: T_PROVA(2) d_49: EOR(V_IMM, 2); T_POI();
v_4d: T_PROVA(4) d_4d: EOR(V_ABS, 3); T_POI();
v_51: T_PROVA(6) d_51: EOR(V_INDY, 2); T_POI();
v_55: T_PROVA(4) d_55: EOR(V_ZPX, 2); T_POI();
v_59: T_PROVA(5) d_59: EOR(V_ABSY, 3); T_POI();
v_5d: T_PROVA(5) d_5d: EOR(V_ABSX, 3); T_POI();
v_61: T_PROVA(6) d_61: ADC(V_INDX, 2); T_POI();
v_65: T_PROVA(3) d_65: ADC(V_ZP, 2); T_POI();
v_69: T_PROVA(2) d_69: ADC(V_IMM, 2); T_POI();
v_6d: T_PROVA(4) d_6d: ADC(V_ABS, 3); T_POI();
v_71: T_PROVA(6) d_71: ADC(V_INDY, 2); T_POI();
v_75: T_PROVA(4) d_75: ADC(V_ZPX, 2); T_POI();
v_79: T_PROVA(5) d_79: ADC(V_ABSY, 3); T_POI();
v_7d: T_PROVA(5) d_7d: ADC(V_ABSX, 3); T_POI();
v_c1: T_PROVA(6) d_c1: CP(reg_a, V_INDX, 2); T_POI();
v_c5: T_PROVA(3) d_c5: CP(reg_a, V_ZP, 2); T_POI();
v_c9: T_PROVA(2) d_c9: CP(reg_a, V_IMM, 2); T_POI();
v_cd: T_PROVA(4) d_cd: CP(reg_a, V_ABS, 3); T_POI();
v_d1: T_PROVA(6) d_d1: CP(reg_a, V_INDY, 2); T_POI();
v_d5: T_PROVA(4) d_d5: CP(reg_a, V_ZPX, 2); T_POI();
v_d9: T_PROVA(5) d_d9: CP(reg_a, V_ABSY, 3); T_POI();
v_dd: T_PROVA(5) d_dd: CP(reg_a, V_ABSX, 3); T_POI();
v_e1: T_PROVA(6) d_e1: SBC(V_INDX, 2); T_POI();
v_e5: T_PROVA(3) d_e5: SBC(V_ZP, 2); T_POI();
v_e9: T_PROVA(2) d_e9: SBC(V_IMM, 2); T_POI();
v_ed: T_PROVA(4) d_ed: SBC(V_ABS, 3); T_POI();
v_f1: T_PROVA(6) d_f1: SBC(V_INDY, 2); T_POI();
v_f5: T_PROVA(4) d_f5: SBC(V_ZPX, 2); T_POI();
v_f9: T_PROVA(5) d_f9: SBC(V_ABSY, 3); T_POI();
v_fd: T_PROVA(5) d_fd: SBC(V_ABSX, 3); T_POI();
v_a1: T_PROVA(6) d_a1: LD(reg_a, V_INDX, 2); T_POI();
v_a5: T_PROVA(3) d_a5: LD(reg_a, V_ZP, 2); T_POI();
v_a9: T_PROVA(2) d_a9: LD(reg_a, V_IMM, 2); T_POI();
v_ad: T_PROVA(4) d_ad: LD(reg_a, V_ABS, 3); T_POI();
v_b1: T_PROVA(6) d_b1: LD(reg_a, V_INDY, 2); T_POI();
v_b5: T_PROVA(4) d_b5: LD(reg_a, V_ZPX, 2); T_POI();
v_b9: T_PROVA(5) d_b9: LD(reg_a, V_ABSY, 3); T_POI();
v_bd: T_PROVA(5) d_bd: LD(reg_a, V_ABSX, 3); T_POI();
v_a2: T_PROVA(2) d_a2: LD(reg_x, V_IMM, 2); T_POI();
v_a6: T_PROVA(3) d_a6: LD(reg_x, V_ZP, 2); T_POI();
v_ae: T_PROVA(4) d_ae: LD(reg_x, V_ABS, 3); T_POI();
v_b6: T_PROVA(4) d_b6: LD(reg_x, V_ZPY, 2); T_POI();
v_be: T_PROVA(5) d_be: LD(reg_x, V_ABSY, 3); T_POI();
v_a0: T_PROVA(2) d_a0: LD(reg_y, V_IMM, 2); T_POI();
v_a4: T_PROVA(3) d_a4: LD(reg_y, V_ZP, 2); T_POI();
v_ac: T_PROVA(4) d_ac: LD(reg_y, V_ABS, 3); T_POI();
v_b4: T_PROVA(4) d_b4: LD(reg_y, V_ZPX, 2); T_POI();
v_bc: T_PROVA(5) d_bc: LD(reg_y, V_ABSX, 3); T_POI();
v_e0: T_PROVA(2) d_e0: CP(reg_x, V_IMM, 2); T_POI();
v_e4: T_PROVA(3) d_e4: CP(reg_x, V_ZP, 2); T_POI();
v_ec: T_PROVA(4) d_ec: CP(reg_x, V_ABS, 3); T_POI();
v_c0: T_PROVA(2) d_c0: CP(reg_y, V_IMM, 2); T_POI();
v_c4: T_PROVA(3) d_c4: CP(reg_y, V_ZP, 2); T_POI();
v_cc: T_PROVA(4) d_cc: CP(reg_y, V_ABS, 3); T_POI();
v_24: T_PROVA(3) d_24: BIT(V_ZP, 2); T_POI();
v_2c: T_PROVA(4) d_2c: BIT(V_ABS, 3); T_POI();
v_85: T_PROVA(3) d_85: W_ZP(reg_a) T_POI();
v_95: T_PROVA(4) d_95: W_ZPI(reg_a, reg_x) T_POI();
v_8d: T_PROVA(4) d_8d: W_ABS(reg_a) T_POI();
v_86: T_PROVA(3) d_86: W_ZP(reg_x) T_POI();
v_96: T_PROVA(4) d_96: W_ZPI(reg_x, reg_y) T_POI();
v_8e: T_PROVA(4) d_8e: W_ABS(reg_x) T_POI();
v_84: T_PROVA(3) d_84: W_ZP(reg_y) T_POI();
v_94: T_PROVA(4) d_94: W_ZPI(reg_y, reg_x) T_POI();
v_8c: T_PROVA(4) d_8c: W_ABS(reg_y) T_POI();
v_9d: T_PROVA(5) d_9d: W_ABSI(reg_a, reg_x) T_POI();
v_99: T_PROVA(5) d_99: W_ABSI(reg_a, reg_y) T_POI();
v_91: T_PROVA(6) d_91: W_INDY(reg_a) T_POI();
v_06: T_PROVA(5) d_06: ASL(2, M_ZP, M_SCRIVE); T_POI();
v_0e: T_PROVA(6) d_0e: ASL(3, M_ABS, M_SCRIVE); T_POI();
v_16: T_PROVA(6) d_16: ASL(2, M_ZPX, M_SCRIVE); T_POI();
v_1e: T_PROVA(7) d_1e: ASL(3, M_ABSX, M_SCRIVE); T_POI();
v_26: T_PROVA(5) d_26: ROL(2, M_ZP, M_SCRIVE); T_POI();
v_2e: T_PROVA(6) d_2e: ROL(3, M_ABS, M_SCRIVE); T_POI();
v_36: T_PROVA(6) d_36: ROL(2, M_ZPX, M_SCRIVE); T_POI();
v_3e: T_PROVA(7) d_3e: ROL(3, M_ABSX, M_SCRIVE); T_POI();
v_46: T_PROVA(5) d_46: LSR(2, M_ZP, M_SCRIVE); T_POI();
v_4e: T_PROVA(6) d_4e: LSR(3, M_ABS, M_SCRIVE); T_POI();
v_56: T_PROVA(6) d_56: LSR(2, M_ZPX, M_SCRIVE); T_POI();
v_5e: T_PROVA(7) d_5e: LSR(3, M_ABSX, M_SCRIVE); T_POI();
v_66: T_PROVA(5) d_66: ROR(2, M_ZP, M_SCRIVE); T_POI();
v_6e: T_PROVA(6) d_6e: ROR(3, M_ABS, M_SCRIVE); T_POI();
v_76: T_PROVA(6) d_76: ROR(2, M_ZPX, M_SCRIVE); T_POI();
v_7e: T_PROVA(7) d_7e: ROR(3, M_ABSX, M_SCRIVE); T_POI();
v_c6: T_PROVA(5) d_c6: DEC(2, M_ZP, M_SCRIVE); T_POI();
v_ce: T_PROVA(6) d_ce: DEC(3, M_ABS, M_SCRIVE); T_POI();
v_d6: T_PROVA(6) d_d6: DEC(2, M_ZPX, M_SCRIVE); T_POI();
v_de: T_PROVA(7) d_de: DEC(3, M_ABSX, M_SCRIVE); T_POI();
v_e6: T_PROVA(5) d_e6: INC(2, M_ZP, M_SCRIVE); T_POI();
v_ee: T_PROVA(6) d_ee: INC(3, M_ABS, M_SCRIVE); T_POI();
v_f6: T_PROVA(6) d_f6: INC(2, M_ZPX, M_SCRIVE); T_POI();
v_fe: T_PROVA(7) d_fe: INC(3, M_ABSX, M_SCRIVE); T_POI();
v_0a: T_PROVA(2) d_0a: ASL_A(); resto -= 2; T_POI();
v_2a: T_PROVA(2) d_2a: ROL_A(); resto -= 2; T_POI();
v_4a: T_PROVA(2) d_4a: LSR_A(); resto -= 2; T_POI();
v_6a: T_PROVA(2) d_6a: ROR_A(); resto -= 2; T_POI();
v_e8: T_PROVA(2) d_e8: INX(); resto -= 2; T_POI();
v_c8: T_PROVA(2) d_c8: INY(); resto -= 2; T_POI();
v_ca: T_PROVA(2) d_ca: DEX(); resto -= 2; T_POI();
v_88: T_PROVA(2) d_88: DEY(); resto -= 2; T_POI();
v_aa: T_PROVA(2) d_aa: TAX(); resto -= 2; T_POI();
v_a8: T_PROVA(2) d_a8: TAY(); resto -= 2; T_POI();
v_8a: T_PROVA(2) d_8a: TXA(); resto -= 2; T_POI();
v_98: T_PROVA(2) d_98: TYA(); resto -= 2; T_POI();
v_ba: T_PROVA(2) d_ba: TSX(); resto -= 2; T_POI();
v_9a: T_PROVA(2) d_9a: TXS(); resto -= 2; T_POI();
v_18: T_PROVA(2) d_18: CLC(); resto -= 2; T_POI();
v_38: T_PROVA(2) d_38: SEC(); resto -= 2; T_POI();
v_b8: T_PROVA(2) d_b8: CLV(); resto -= 2; T_POI();
v_d8: T_PROVA(2) d_d8: CLD(); resto -= 2; T_POI();
v_f8: T_PROVA(2) d_f8: SED(); resto -= 2; T_POI();
v_ea: T_PROVA(2) d_ea: resto -= 2; T_POI();
v_48: T_PROVA(3) d_48: ram[0x100 + reg_sp] = reg_a; reg_sp--; resto -= 3; T_POI();
v_08: T_PROVA(3) d_08: ram[0x100 + reg_sp] = LOCAL_STATUS() | P_BREAK; reg_sp--; resto -= 3; T_POI();
v_68: T_PROVA(4) d_68: reg_sp++; reg_a = ram[0x100 + reg_sp]; LOCAL_SET_NZ(reg_a); resto -= 4; T_POI();
v_colore_0: T_PROVA(4) d_colore_0: W_COLORE(reg_a) T_POI();
v_colore_1: T_PROVA(4) d_colore_1: W_COLORE(reg_x) T_POI();
v_colore_2: T_PROVA(4) d_colore_2: W_COLORE(reg_y) T_POI();
v_riga_0: T_PROVA(4) d_riga_0: LD(reg_a, V_RIGA, 3); T_POI();
v_riga_1: T_PROVA(4) d_riga_1: LD(reg_x, V_RIGA, 3); T_POI();
v_riga_2: T_PROVA(4) d_riga_2: LD(reg_y, V_RIGA, 3); T_POI();
v_riga_3: T_PROVA(4) d_riga_3: CP(reg_a, V_RIGA, 3); T_POI();
v_riga_4: T_PROVA(4) d_riga_4: CP(reg_x, V_RIGA, 3); T_POI();
v_riga_5: T_PROVA(4) d_riga_5: CP(reg_y, V_RIGA, 3); T_POI();
v_riga_6: T_PROVA(4) d_riga_6: BIT(V_RIGA, 3); T_POI();
v_vic_0: T_PROVA(4) d_vic_0: W_VIC(reg_a) T_POI();
v_vic_1: T_PROVA(4) d_vic_1: W_VIC(reg_x) T_POI();
v_vic_2: T_PROVA(4) d_vic_2: W_VIC(reg_y) T_POI();
v_9d_c: T_PROVA(5) d_9d_c: W_ABSI_C(reg_a, reg_x) T_POI();
v_99_c: T_PROVA(5) d_99_c: W_ABSI_C(reg_a, reg_y) T_POI();
v_pagina_0: T_PROVA(4) d_pagina_0: LD(reg_a, V_PAGX, 3); T_POI();
v_pagina_1: T_PROVA(4) d_pagina_1: LD(reg_a, V_PAGY, 3); T_POI();
v_pagina_2: T_PROVA(4) d_pagina_2: LD(reg_x, V_PAGY, 3); T_POI();
v_pagina_3: T_PROVA(4) d_pagina_3: LD(reg_y, V_PAGX, 3); T_POI();
v_coppia_0: T_COPPIA(v_pagina_0, reg_a, V_PUNTA[reg_x], 4)
v_coppia_1: T_COPPIA(v_pagina_1, reg_a, V_PUNTA[reg_y], 4)
v_coppia_2: T_COPPIA(v_pagina_2, reg_x, V_PUNTA[reg_y], 4)
v_coppia_3: T_COPPIA(v_pagina_3, reg_y, V_PUNTA[reg_x], 4)
v_coppia_4: T_COPPIA(v_a9, reg_a, t->uno, 2)
v_coppia_5: T_COPPIA(v_a2, reg_x, t->uno, 2)
v_coppia_6: T_COPPIA(v_a0, reg_y, t->uno, 2)
v_ritardo_0: T_RITARDO(v_ca, reg_x, -1)
v_ritardo_1: T_RITARDO(v_88, reg_y, -1)
v_ritardo_2: T_RITARDO(v_e8, reg_x, 1)
v_ritardo_3: T_RITARDO(v_c8, reg_y, 1)
v_niente:
    ea = (unsigned int)resto >> 1;
    if (C_RARO(ea == 0)) {
        goto t_poco;
    }
    ea = ea < t->uno ? ea : t->uno;
    resto -= (int)(ea * 2);
    t += ea;
    T_VAI();
v_salto_0: T_PROVA(4) d_salto_0: T_SALTO(!LOCAL_SIGN())
v_salto_1: T_PROVA(4) d_salto_1: T_SALTO(LOCAL_SIGN())
v_salto_2: T_PROVA(4) d_salto_2: T_SALTO(!LOCAL_OVERFLOW())
v_salto_3: T_PROVA(4) d_salto_3: T_SALTO(LOCAL_OVERFLOW())
v_salto_4: T_PROVA(4) d_salto_4: T_SALTO(!LOCAL_CARRY())
v_salto_5: T_PROVA(4) d_salto_5: T_SALTO(LOCAL_CARRY())
v_salto_6: T_PROVA(4) d_salto_6: T_SALTO(!LOCAL_ZERO())
v_salto_7: T_PROVA(4) d_salto_7: T_SALTO(LOCAL_ZERO())
v_lato_0: T_PROVA(4) d_lato_0: T_LATO(!LOCAL_SIGN())
v_lato_1: T_PROVA(4) d_lato_1: T_LATO(LOCAL_SIGN())
v_lato_2: T_PROVA(4) d_lato_2: T_LATO(!LOCAL_OVERFLOW())
v_lato_3: T_PROVA(4) d_lato_3: T_LATO(LOCAL_OVERFLOW())
v_lato_4: T_PROVA(4) d_lato_4: T_LATO(!LOCAL_CARRY())
v_lato_5: T_PROVA(4) d_lato_5: T_LATO(LOCAL_CARRY())
v_lato_6: T_PROVA(4) d_lato_6: T_LATO(!LOCAL_ZERO())
v_lato_7: T_PROVA(4) d_lato_7: T_LATO(LOCAL_ZERO())
v_salto_jmp: T_PROVA(3)
d_salto_jmp:
    resto -= 3;
    salto = t;
    t += t->dove;
    salto_a = t;
    T_VAI();
v_lato_jmp: T_PROVA(3)
d_lato_jmp:
    resto -= 3;
    goto t_lato;
v_jsr: T_PROVA(6)
d_jsr:
    ram[0x100 + reg_sp] = (uint8_t)((t->pc + 2) >> 8);
    ram[0x100 + (uint8_t)(reg_sp - 1)] = (uint8_t)(t->pc + 2);
    reg_sp -= 2;
    resto -= 6;
    deco_st.pc = (unsigned int)t->punta;
    deco_st.ultimo = 0x20;
    esito = DECO_LATO;
    goto t_registri;
v_rts: T_PROVA(6)
d_rts:
    ea = ram[0x100 + (uint8_t)(reg_sp + 1)] | ram[0x100 + (uint8_t)(reg_sp + 2)] << 8;
    if (C_RARO(legge[ea >> 8] != ram_read)) {
        goto t_fuori;
    }
    reg_sp += 2;
    resto -= 6;
    deco_st.pc = (ea + 1) & 0xffff;
    deco_st.ultimo = 0x60;
    esito = DECO_LATO;
    goto t_registri;
v_fine:
    esito = DECO_FINE;
    goto t_esce;

t_poco:
    mancano = resto;
    quanti = 0;
    if (mancano != 0) {
        quanti = deco_quanti[c64u_corsa_modo[t->op]];
        if (quanti == 0) {
            uint32_t parola_;

            __builtin_memcpy(&parola_, deco_base + t->pc, sizeof(parola_));
            quanti = c64u_corsa_cavallo(parola_, t->pc, reg_x, reg_y, reg_p, reg_sp, flag_n, flag_z);
        }
        if ((int)(quanti & 15) <= mancano && quanti != 0) {
            goto *(&&t_fuori + senza_prova[t->specie]);
        }
        if (C_RARO(quanti == 0 || (quanti & 128) || c64u_turbo_carica != div || c64u_turbo_dopo != div || c64u_turbo_conto >= 19999)) {
            mancano = 0;
            goto t_fuori;
        }
    }
    C64U_CORSA_FINITA(resto_prima);
    C64U_CORSA_BORDO();
    corsa_ritarda(resto_prima - 1);
    vicii_c64u_quanti = (int)(fila - vicii_c64u_fila);
    reg_pc = t->pc;
    last_opcode_info = mancano ? t->op : T_ULTIMO;
    c64u_turbo_resto = 1;
    CLK_INC();
    resto = resto_prima = c64u_turbo_resto;
    fila = vicii_c64u_fila + vicii_c64u_quanti;
    if (C_RARO(maincpu_ba_low_flags != 0 || maincpu_int_status->global_pending_int != corsa_attesa || c64u_turbo_div != div
               || maincpu_clk >= alarm_context_next_pending_clk(maincpu_alarm_context) || (int)vicii.raster_cycle == vicii.cycles_per_line - 1)) {
        esito = DECO_PHI2;
        goto t_esce;
    }
    if (mancano != 0) {
        resto += mancano;
        goto *(&&t_fuori + senza_prova[t->specie]);
    }
    T_VAI();

t_lato:
    deco_st.pc = (unsigned int)t->punta;
    deco_st.ultimo = deco_del_salto(t);
    esito = deco_st.pc <= t->pc ? DECO_GIU : DECO_LATO;
    goto t_registri;

t_fuori:
    esito = DECO_FUORI;
t_esce:
    deco_st.pc = t->pc;
    deco_st.ultimo = T_ULTIMO;
t_registri:
    ea = (entrata->pc ^ entrata->pc >> 8) & 0xff;
    if (esito != DECO_PHI2 && maincpu_clk == clk && resto_li - resto < 40) {
        if (C_RARO(++deco_magre[ea] >= 32)) {
            deco_magre[ea] = 0;
            deco_di[entrata->pc] = DECO_VIETATO;
        }
    } else {
        deco_magre[ea] = 0;
    }
    C64U_CORSA_TRACCIA((int)(maincpu_clk - clk) * div + resto_li - resto);
    deco_st.mancano = mancano;
    deco_st.quanti = quanti;
    deco_st.resto = resto;
    deco_st.resto_prima = resto_prima;
    vicii_c64u_quanti = (int)(fila - vicii_c64u_fila);
    c64u_corsa_reg.a = reg_a;
    c64u_corsa_reg.x = reg_x;
    c64u_corsa_reg.y = reg_y;
    c64u_corsa_reg.p = reg_p;
    c64u_corsa_reg.sp = reg_sp;
    c64u_corsa_reg.n = flag_n;
    c64u_corsa_reg.z = flag_z;
    return esito;
}
#pragma pop_macro("INC_PC")
#pragma GCC diagnostic pop




static int giro_fermo = 0;
static unsigned int giro_da, giro_a;
static int giro_letture;
static struct {
    uint16_t dove;
    uint8_t letto;
} giro_legge[GIRO_LUNGO * 3];


static const uint8_t *giro_base(unsigned int pc)
{
    const read_func_ptr_t f = _mem_read_tab_ptr[pc >> 8];

    if (pc < 0x200 || pc > 0xfffc || ((pc & 0xff) > 0xfd && _mem_read_tab_ptr[(pc >> 8) + 1] != f)) {
        return NULL;
    }
    return f == ram_read ? mem_ram : f == c64memrom_kernal64_read || f == c64memrom_basic64_read ? _mem_read_base_tab_ptr[pc >> 8] : C_CARTA(f, pc) ? c64u_corsa_carta(pc) : NULL;
}

static unsigned int giro_una(unsigned int ea)
{
    const uint8_t v = _mem_read_tab_ptr[ea >> 8]((uint16_t)ea);

    giro_legge[giro_letture].dove = (uint16_t)ea;
    giro_legge[giro_letture].letto = v;
    giro_letture++;
    return v;
}


static void __attribute__((noinline)) giro_ricorda(void)
{
    int k;

    giro_da = 0x10000;
    giro_a = 0;
    giro_letture = 0;
    for (k = 0; k < giro_quante; k++) {
        const uint32_t parola = giro_passo[k].parola;
        const unsigned int uno = (parola >> 8) & 0xff, due = (parola >> 8) & 0xffff, pc = giro_passo[k].pc, sp = giro_passo[k].sp;
        unsigned int i;

        switch (c64u_corsa_modo[parola & 0xff]) {
            case 1: case 10: case 23: break;
            case 2: giro_una(uno); break;
            case 3: giro_una((uno + giro_passo[k].x) & 0xff); break;
            case 4: giro_una((uno + giro_passo[k].y) & 0xff); break;
            case 5: giro_una(due); break;
            case 6: giro_una((due + giro_passo[k].x) & 0xffff); break;
            case 7: giro_una((due + giro_passo[k].y) & 0xffff); break;
            case 8:
                i = giro_una((uno + giro_passo[k].x) & 0xff);
                giro_una(i | giro_una(((uno + giro_passo[k].x) & 0xff) + 1) << 8);
                break;
            case 9:
                i = giro_una(uno);
                giro_una(((i | giro_una(uno + 1) << 8) + giro_passo[k].y) & 0xffff);
                break;
            case 26:
                giro_una(0x100 + sp);
                giro_una(0x100 + ((sp - 1) & 0xff));
                break;
            case 27:
                giro_una(0x100 + ((sp + 1) & 0xff));
                giro_una(0x100 + ((sp + 2) & 0xff));
                break;
            case 28:
                giro_una(due);
                giro_una((due & 0xff00) | ((due + 1) & 0xff));
                break;
            default:
                return;
        }
        if (giro_base(pc) == NULL) {
            return;
        }
        giro_da = pc < giro_da ? pc : giro_da;
        giro_a = pc > giro_a ? pc : giro_a;
    }
    giro_fermo = 1;
}


static int __attribute__((noinline)) giro_ritrova(unsigned int pc, unsigned int ultimo, uint8_t a, uint8_t x, uint8_t y, uint8_t p, uint8_t sp, uint8_t n, uint8_t z)
{
    int k = 0, j;

    while (giro_passo[k].pc != pc || giro_passo[k].a != a || giro_passo[k].x != x || giro_passo[k].y != y || giro_passo[k].p != p || giro_passo[k].sp != sp
           || giro_passo[k].n != n || giro_passo[k].z != z || giro_passo[k].ultimo != (uint16_t)ultimo) {
        if (++k == giro_quante) {
            return -1;
        }
    }
    for (j = 0; j < giro_quante; j++) {
        const uint8_t *const base = giro_base(giro_passo[j].pc);
        uint32_t parola;

        if (base == NULL) {
            return -1;
        }
        __builtin_memcpy(&parola, base + giro_passo[j].pc, sizeof(parola));
        if (parola != giro_passo[j].parola) {
            return -1;
        }
    }
    for (j = 0; j < giro_letture; j++) {
        const unsigned int dove = giro_legge[j].dove;

        if (!c64u_corsa_vuota(dove) || _mem_read_tab_ptr[dove >> 8]((uint16_t)dove) != giro_legge[j].letto) {
            return -1;
        }
    }
    return k;
}




static int giro_posto;
static int giro_prima;


static inline __attribute__((always_inline)) int giro_gira(int posto, const int div, int prima, const int riga)
{
    interrupt_cpu_status_t *const attese = maincpu_int_status;
    const int dura = giro_dura, passo = div % giro_dura, ultimo = vicii.cycles_per_line - 1;
    const int quanti = c64u_turbo_carica == div && c64u_turbo_dopo == div ? 19999 - c64u_turbo_conto : 0;
    CLOCK clk = maincpu_clk;
    const int due = attese->irq_clk <= clk && attese->nmi_clk <= clk;
    int restano = quanti, esito = 0;

    if (restano > 0) {
        maincpu_ba_low_flags &= ~MAINCPU_BA_LOW_VICII;
    }
    while (C_SPESSO(restano > 0)) {
        int ba;

        C64U_CORSA_FINITA(prima);
        C64U_CORSA_BORDO();
        corsa_ritarda(prima - 1);
        restano--;
        c64u_turbo_uno = 0;
        c64u_turbo_resto = div;
        if (C_SPESSO(due)) {
            attese->irq_delay_cycles++;
            attese->nmi_delay_cycles++;
        } else {
            attese->irq_delay_cycles += attese->irq_clk <= clk;
            attese->nmi_delay_cycles += attese->nmi_clk <= clk;
        }
        maincpu_clk = ++clk;
        ba = vicii_cycle();
        prima = c64u_turbo_resto;
        if (C_RARO((maincpu_ba_low_flags | ba) != 0 || attese->global_pending_int != corsa_attesa || clk >= alarm_context_next_pending_clk(maincpu_alarm_context)
                   || (int)vicii.raster_cycle == ultimo || c64u_turbo_div != div || c64u_turbo_carica != div || c64u_turbo_dopo != div || (riga && vicii.raster_line != giro_linea))) {
            maincpu_ba_low_flags |= ba;
            esito = 1;
            break;
        }
        if (riga) {
            unsigned int ea;

            if (C_SPESSO(prima == div && GIRO_SI_RICORDA(posto))) {
                ea = giro_segue[posto];
            } else {
                ea = giro_avanti((unsigned int)posto >> 3, prima + (posto & 7), div);
                if (prima == div) {
                    GIRO_RICORDA(posto, ea);
                }
            }
            if (C_RARO(ea & GIRO_NO)) {
                esito = 2;
                break;
            }
            C64U_CORSA_GIRO(div);
            posto = (int)(ea & 0xff);
            ea = (ea >> 16) & 0xff;
            if (C_SPESSO(ea != 0)) {
                vicii.last_bus_phi2 = giro_riga_letta(giro_passo[ea - 1].parola);
            }
        } else {
            C64U_CORSA_GIRO(prima);
            posto += C_SPESSO(prima == div) ? passo : prima;
            if (posto >= dura) {
                posto = C_SPESSO(prima == div) ? posto - dura : posto % dura;
            }
        }
    }
    c64u_turbo_conto += quanti - restano;
    giro_posto = posto;
    giro_prima = prima;
    return esito;
}

static int __attribute__((noinline)) giro_gira_fermo(int posto, int div, int prima)
{
    return giro_gira(posto, div, prima, 0);
}


static int __attribute__((noinline)) giro_gira_riga(unsigned int ea, int div, int prima)
{
    const unsigned int letta = (ea >> 16) & 0xff;

    if (letta != 0) {
        vicii.last_bus_phi2 = giro_riga_letta(giro_passo[letta - 1].parola);
    }
    return giro_gira((int)(ea & 0xff), div, prima, 1);
}
static void __attribute__((noinline)) c64u_corsa(void)
{
#define I(n) &&op_##n
#define L &&esci
    static const void *const istruzioni[256] = {
        L, I(01), L, I(03), I(04), I(05), I(06), I(07), I(08), I(09), I(0a), I(0b), I(0c), I(0d), I(0e), I(0f),
        I(10), I(11), L, I(13), I(14), I(15), I(16), I(17), I(18), I(19), I(1a), I(1b), I(1c), I(1d), I(1e), I(1f),
        I(20), I(21), L, I(23), I(24), I(25), I(26), I(27), L, I(29), I(2a), I(0b), I(2c), I(2d), I(2e), I(2f),
        I(30), I(31), L, I(33), I(14), I(35), I(36), I(37), I(38), I(39), I(1a), I(3b), I(1c), I(3d), I(3e), I(3f),
        L, I(41), L, I(43), I(04), I(45), I(46), I(47), I(48), I(49), I(4a), I(4b), I(4c), I(4d), I(4e), I(4f),
        I(50), I(51), L, I(53), I(14), I(55), I(56), I(57), L, I(59), I(1a), I(5b), I(1c), I(5d), I(5e), I(5f),
        I(60), I(61), L, I(63), I(04), I(65), I(66), I(67), I(68), I(69), I(6a), I(6b), I(6c), I(6d), I(6e), I(6f),
        I(70), I(71), L, I(73), I(14), I(75), I(76), I(77), L, I(79), I(1a), I(7b), I(1c), I(7d), I(7e), I(7f),
        I(80), I(81), I(80), I(83), I(84), I(85), I(86), I(87), I(88), I(80), I(8a), L, I(8c), I(8d), I(8e), I(8f),
        I(90), I(91), L, L, I(94), I(95), I(96), I(97), I(98), I(99), I(9a), L, L, I(9d), L, L,
        I(a0), I(a1), I(a2), I(a3), I(a4), I(a5), I(a6), I(a7), I(a8), I(a9), I(aa), L, I(ac), I(ad), I(ae), I(af),
        I(b0), I(b1), L, I(b3), I(b4), I(b5), I(b6), I(b7), I(b8), I(b9), I(ba), L, I(bc), I(bd), I(be), I(bf),
        I(c0), I(c1), I(80), I(c3), I(c4), I(c5), I(c6), I(c7), I(c8), I(c9), I(ca), I(cb), I(cc), I(cd), I(ce), I(cf),
        I(d0), I(d1), L, I(d3), I(14), I(d5), I(d6), I(d7), I(d8), I(d9), I(1a), I(db), I(1c), I(dd), I(de), I(df),
        I(e0), I(e1), I(80), I(e3), I(e4), I(e5), I(e6), I(e7), I(e8), I(e9), I(1a), I(e9), I(ec), I(ed), I(ee), I(ef),
        I(f0), I(f1), L, I(f3), I(14), I(f5), I(f6), I(f7), I(f8), I(f9), I(1a), I(fb), I(1c), I(fd), I(fe), I(ff)
    };
#undef L
    static const void *const agganci[256] = {[0 ... 255] = &&aggancio};
#undef I
    static const void *const registra[256] = { [0 ... 255] = &&annota };
    const void *const *dove;
    const read_func_ptr_t *const legge = _mem_read_tab_ptr;
    const store_func_ptr_t *const scrive = _mem_write_tab_ptr;
    uint8_t *const ram = mem_ram;
    uint8_t *const *const zone = _mem_read_base_tab_ptr;
    const uint32_t *const zone_limiti = mem_read_limit_tab_ptr;
    const uint8_t *base = bank_base;
    unsigned int limite = (unsigned int)bank_limit;
    unsigned int reg_pc_qui;
    const uint8_t *minimi;
    unsigned int colori_qui, riga_qui;
    const int div = c64u_turbo_div;
    int resto = c64u_turbo_resto;
    int resto_prima = resto;
    int passato = 0;
    uint32_t parola;
    unsigned int op = last_opcode_info;
    unsigned int ultimo = op;
    unsigned int ea;
    uint8_t reg_a = c64u_corsa_reg.a;
    uint8_t reg_x = c64u_corsa_reg.x;
    uint8_t reg_y = c64u_corsa_reg.y;
    uint8_t reg_p = c64u_corsa_reg.p;
    uint8_t reg_sp = c64u_corsa_reg.sp;
    uint8_t flag_n = c64u_corsa_reg.n;
    uint8_t flag_z = c64u_corsa_reg.z;
    unsigned int giro_pc = giro_ultimo;
    int giro_conta = GIRO_VOLTE - 1;
    int giro_qui = -1;
    int giro_passato = 0;
    unsigned int giro_riprova = 0x10000;
    int mancano = 0;
    unsigned int quanti = 0;

    reg_pc_qui = reg_pc;
#define reg_pc reg_pc_qui
    c64u_corsa_debito = 0;
    c64u_corsa_extra = 0;
    carta_saputa = 0;
    if (C_RARO(maincpu_clk - deco_clk > DECO_DURA || mem_cartridge_type != deco_cartuccia)) {
        deco_svuota();
    }
    if (C_RARO(c64u_corsa_pixel_div != c64u_turbo_div)) {
        c64u_corsa_pixel_fai(c64u_turbo_div);
    }
    c64u_corsa_alta = mem_cartridge_type == CARTRIDGE_NONE && !expert_cart_enabled();
    colori_qui = scrive[0xd0] == c64u_io_d000_store && vicii_c64u_solo_vic ? 0xd020 : 0x100000;
    corsa_attesa = maincpu_int_status->global_pending_int;
    dove = div >= 8 ? agganci : istruzioni;
    c64u_corsa_margine = (int)vicii.raster_cycle == vicii.cycles_per_line - 1;
    riga_qui = legge[0xd0] == c64u_io_d000_read && vicii_c64u_solo_vic && c64u_turbo_io && c64u_turbo_veloce_div == div && !c64u_corsa_margine ? 0xd011 : 0x100000;
    minimi = c64u_corsa_margine ? c64u_corsa_min : c64u_corsa_cicli;
    goto zona_controlla;

poco:
    if (C_RARO(minimi != c64u_corsa_cicli || resto < 0)) {
        goto esci;
    }
    {
        mancano = resto;
        quanti = 0;
        if (mancano != 0) {
            quanti = c64u_corsa_cavallo(parola, reg_pc, reg_x, reg_y, reg_p, reg_sp, flag_n, flag_z);
            if ((int)(quanti & 15) <= mancano && quanti != 0) {
                if (C_RARO(dove == registra)) {
                    goto annota;
                }
                goto *istruzioni[op];
            }
            if (quanti == 0 || c64u_turbo_carica != div || c64u_turbo_dopo != div || c64u_turbo_conto >= 19999) {
                goto esci;
            }
        }
        if (C_RARO(quanti & 128)) {
            const unsigned int torna = reg_pc + 2;

            if (mancano >= 4) {
                ram[0x100 + reg_sp] = (uint8_t)(torna >> 8);
            }
            if (mancano >= 5) {
                ram[0x100 + (uint8_t)(reg_sp - 1)] = (uint8_t)torna;
            }
        }
        C64U_CORSA_FINITA(resto_prima);
        C64U_CORSA_BORDO();
        corsa_ritarda(resto_prima - 1);
#undef reg_pc
        reg_pc = reg_pc_qui;
#define reg_pc reg_pc_qui
        last_opcode_info = mancano ? op : ultimo;
        c64u_turbo_resto = 1;
        CLK_INC();
dopo_phi2:
        resto = resto_prima = c64u_turbo_resto;
        if (C_RARO(maincpu_ba_low_flags != 0 || maincpu_int_status->global_pending_int != corsa_attesa || c64u_turbo_div != div
                   || maincpu_clk >= alarm_context_next_pending_clk(maincpu_alarm_context))) {
            if (mancano == 0) {
                passato = 1;
                goto esci_senza;
            }
            {
                const int tutti = (int)(quanti & 15);
                const int letture = tutti - (int)((quanti >> 4) & 7);
                int i;

                for (i = mancano; i < tutti; i++) {
                    if (C_RARO((quanti & 128) && i == 5)) {
                        ram[0x100 + reg_sp] = (uint8_t)((reg_pc + 2) >> 8);
                        ram[0x100 + (uint8_t)(reg_sp - 1)] = (uint8_t)(reg_pc + 2);
                    }
                    if (quanti & 128 ? i < 3 || i == 5 : i < letture) {
                        check_ba();
                    }
                    c64u_turbo_resto--;
                    C64U_TURBO_IRQ_CICLO();
                }
                resto = c64u_turbo_resto + tutti;
            }
            corsa_attesa = IK_NONE;
            minimi = c64u_corsa_mai;
            riga_qui = 0x100000;
            dove = istruzioni;
            goto *istruzioni[op];
        }
        if ((int)vicii.raster_cycle == vicii.cycles_per_line - 1) {
            minimi = c64u_corsa_min;
            c64u_corsa_margine = 1;
            riga_qui = 0x100000;
        }
        if (giro_qui >= 0) {
            if (C_SPESSO(minimi == c64u_corsa_cicli)) {
                if (giro_righe == 0) {
                    resto += mancano + giro_passo[giro_qui].da;
                    goto giro_salta;
                }
                if (C_SPESSO(vicii.raster_line == giro_linea)) {
                    const unsigned int posto = (unsigned int)giro_qui * 8 + (unsigned int)mancano;

                    if (C_SPESSO(resto == div && GIRO_SI_RICORDA(posto))) {
                        ea = giro_segue[posto];
                    } else {
                        ea = giro_avanti((unsigned int)giro_qui, resto + mancano, div);
                        if (resto == div) {
                            GIRO_RICORDA(posto, ea);
                        }
                    }
                    if (C_SPESSO(!(ea & GIRO_NO))) {
                        C64U_CORSA_GIRO(div);
                        goto giro_riga;
                    }
                }
            }
            giro_qui = -1;
        }
        if (C_SPESSO(dove == istruzioni && div >= 8)) {
            dove = agganci;
        }
        if (mancano != 0) {
            resto += mancano;
            if (C_RARO(dove == registra)) {
                goto annota;
            }
            goto *istruzioni[op];
        }
    }
    C_PARTE();

op_01: ORA(C_INDX, 2); C_POI();
op_05: ORA(C_ZP, 2); C_POI();
op_09: ORA(C_IMM, 2); C_POI();
op_0d: ORA(C_ABS, 3); C_POI();
op_11: ORA(C_INDY, 2); C_POI();
op_15: ORA(C_ZPX, 2); C_POI();
op_19: ORA(C_ABSY, 3); C_POI();
op_1d: ORA(C_ABSX, 3); C_POI();
op_21: AND(C_INDX, 2); C_POI();
op_25: AND(C_ZP, 2); C_POI();
op_29: AND(C_IMM, 2); C_POI();
op_2d: AND(C_ABS, 3); C_POI();
op_31: AND(C_INDY, 2); C_POI();
op_35: AND(C_ZPX, 2); C_POI();
op_39: AND(C_ABSY, 3); C_POI();
op_3d: AND(C_ABSX, 3); C_POI();
op_41: EOR(C_INDX, 2); C_POI();
op_45: EOR(C_ZP, 2); C_POI();
op_49: EOR(C_IMM, 2); C_POI();
op_4d: EOR(C_ABS, 3); C_POI();
op_51: EOR(C_INDY, 2); C_POI();
op_55: EOR(C_ZPX, 2); C_POI();
op_59: EOR(C_ABSY, 3); C_POI();
op_5d: EOR(C_ABSX, 3); C_POI();
op_61: ADC(C_INDX, 2); C_POI();
op_65: ADC(C_ZP, 2); C_POI();
op_69: ADC(C_IMM, 2); C_POI();
op_6d: ADC(C_ABS, 3); C_POI();
op_71: ADC(C_INDY, 2); C_POI();
op_75: ADC(C_ZPX, 2); C_POI();
op_79: ADC(C_ABSY, 3); C_POI();
op_7d: ADC(C_ABSX, 3); C_POI();
op_a1: LD(reg_a, C_INDX, 2); C_POI();
op_a5: LD(reg_a, C_ZP, 2); C_POI();
op_a9: LD(reg_a, C_IMM, 2); C_POI();
op_ad: LD(reg_a, C_ABS, 3); C_POI();
op_b1: LD(reg_a, C_INDY, 2); C_POI();
op_b5: LD(reg_a, C_ZPX, 2); C_POI();
op_b9: LD(reg_a, C_ABSY, 3); C_POI();
op_bd: LD(reg_a, C_ABSX, 3); C_POI();
op_c1: CP(reg_a, C_INDX, 2); C_POI();
op_c5: CP(reg_a, C_ZP, 2); C_POI();
op_c9: CP(reg_a, C_IMM, 2); C_POI();
op_cd: CP(reg_a, C_ABS, 3); C_POI();
op_d1: CP(reg_a, C_INDY, 2); C_POI();
op_d5: CP(reg_a, C_ZPX, 2); C_POI();
op_d9: CP(reg_a, C_ABSY, 3); C_POI();
op_dd: CP(reg_a, C_ABSX, 3); C_POI();
op_e1: SBC(C_INDX, 2); C_POI();
op_e5: SBC(C_ZP, 2); C_POI();
op_e9: SBC(C_IMM, 2); C_POI();
op_ed: SBC(C_ABS, 3); C_POI();
op_f1: SBC(C_INDY, 2); C_POI();
op_f5: SBC(C_ZPX, 2); C_POI();
op_f9: SBC(C_ABSY, 3); C_POI();
op_fd: SBC(C_ABSX, 3); C_POI();
op_24: BIT(C_ZP, 2); C_POI();
op_2c: BIT(C_ABS, 3); C_POI();
op_a2: LD(reg_x, C_IMM, 2); C_POI();
op_a6: LD(reg_x, C_ZP, 2); C_POI();
op_ae: LD(reg_x, C_ABS, 3); C_POI();
op_b6: LD(reg_x, C_ZPY, 2); C_POI();
op_be: LD(reg_x, C_ABSY, 3); C_POI();
op_a0: LD(reg_y, C_IMM, 2); C_POI();
op_a4: LD(reg_y, C_ZP, 2); C_POI();
op_ac: LD(reg_y, C_ABS, 3); C_POI();
op_b4: LD(reg_y, C_ZPX, 2); C_POI();
op_bc: LD(reg_y, C_ABSX, 3); C_POI();
op_e0: CP(reg_x, C_IMM, 2); C_POI();
op_e4: CP(reg_x, C_ZP, 2); C_POI();
op_ec: CP(reg_x, C_ABS, 3); C_POI();
op_c0: CP(reg_y, C_IMM, 2); C_POI();
op_c4: CP(reg_y, C_ZP, 2); C_POI();
op_cc: CP(reg_y, C_ABS, 3); C_POI();

op_81: C_ST(reg_a, C_ST_INDX, 2); C_POI();
op_85: C_ST(reg_a, C_ST_ZP, 2); C_POI();
op_8d: C_ST(reg_a, C_ST_ABS, 3); C_POI();
op_91: C_ST(reg_a, C_ST_INDY, 2); C_POI();
op_95: C_ST(reg_a, C_ST_ZPX, 2); C_POI();
op_99: C_ST(reg_a, C_ST_ABSY, 3); C_POI();
op_9d: C_ST(reg_a, C_ST_ABSX, 3); C_POI();
op_86: C_ST(reg_x, C_ST_ZP, 2); C_POI();
op_8e: C_ST(reg_x, C_ST_ABS, 3); C_POI();
op_96: C_ST(reg_x, C_ST_ZPY, 2); C_POI();
op_84: C_ST(reg_y, C_ST_ZP, 2); C_POI();
op_8c: C_ST(reg_y, C_ST_ABS, 3); C_POI();
op_94: C_ST(reg_y, C_ST_ZPX, 2); C_POI();

op_06: ASL(2, C_M_ZP, C_M); C_POI();
op_0a: ASL_A(); resto -= 2; C_POI();
op_0e: ASL(3, C_M_ABS, C_M); C_POI();
op_16: ASL(2, C_M_ZPX, C_M); C_POI();
op_1e: ASL(3, C_M_ABSX, C_M); C_POI();
op_46: LSR(2, C_M_ZP, C_M); C_POI();
op_4a: LSR_A(); resto -= 2; C_POI();
op_4e: LSR(3, C_M_ABS, C_M); C_POI();
op_56: LSR(2, C_M_ZPX, C_M); C_POI();
op_5e: LSR(3, C_M_ABSX, C_M); C_POI();
op_26: ROL(2, C_M_ZP, C_M); C_POI();
op_2a: ROL_A(); resto -= 2; C_POI();
op_2e: ROL(3, C_M_ABS, C_M); C_POI();
op_36: ROL(2, C_M_ZPX, C_M); C_POI();
op_3e: ROL(3, C_M_ABSX, C_M); C_POI();
op_66: ROR(2, C_M_ZP, C_M); C_POI();
op_6a: ROR_A(); resto -= 2; C_POI();
op_6e: ROR(3, C_M_ABS, C_M); C_POI();
op_76: ROR(2, C_M_ZPX, C_M); C_POI();
op_7e: ROR(3, C_M_ABSX, C_M); C_POI();
op_e6: INC(2, C_M_ZP, C_M); C_POI();
op_ee: INC(3, C_M_ABS, C_M); C_POI();
op_f6: INC(2, C_M_ZPX, C_M); C_POI();
op_fe: INC(3, C_M_ABSX, C_M); C_POI();
op_c6: DEC(2, C_M_ZP, C_M); C_POI();
op_ce: DEC(3, C_M_ABS, C_M); C_POI();
op_d6: DEC(2, C_M_ZPX, C_M); C_POI();
op_de: DEC(3, C_M_ABSX, C_M); C_POI();

op_e8: INX(); resto -= 2; C_POI();
op_c8: INY(); resto -= 2; C_POI();
op_ca: DEX(); resto -= 2; C_POI();
op_88: DEY(); resto -= 2; C_POI();
op_aa: TAX(); resto -= 2; C_POI();
op_a8: TAY(); resto -= 2; C_POI();
op_8a: TXA(); resto -= 2; C_POI();
op_98: TYA(); resto -= 2; C_POI();
op_ba: TSX(); resto -= 2; C_POI();
op_9a: TXS(); resto -= 2; C_POI();
op_18: CLC(); resto -= 2; C_POI();
op_38: SEC(); resto -= 2; C_POI();
op_b8: CLV(); resto -= 2; C_POI();
op_d8: CLD(); resto -= 2; C_POI();
op_f8: SED(); resto -= 2; C_POI();

op_48:
    ram[0x100 + reg_sp] = reg_a;
    reg_sp--;
    resto -= 3;
    INC_PC(1);
    C_POI();
op_08:
    ram[0x100 + reg_sp] = LOCAL_STATUS() | P_BREAK;
    reg_sp--;
    resto -= 3;
    INC_PC(1);
    C_POI();
op_68:
    reg_sp++;
    reg_a = ram[0x100 + reg_sp];
    LOCAL_SET_NZ(reg_a);
    resto -= 4;
    INC_PC(1);
    C_POI();

op_10: C_BRANCH(!LOCAL_SIGN()); C_POI();
op_30: C_BRANCH(LOCAL_SIGN()); C_POI();
op_50: C_BRANCH(!LOCAL_OVERFLOW()); C_POI();
op_70: C_BRANCH(LOCAL_OVERFLOW()); C_POI();
op_90: C_BRANCH(!LOCAL_CARRY()); C_POI();
op_b0: C_BRANCH(LOCAL_CARRY()); C_POI();
op_d0: C_BRANCH(!LOCAL_ZERO()); C_POI();
op_f0: C_BRANCH(LOCAL_ZERO()); C_POI();

op_4c:
    resto -= 3;
    C_INDIETRO(p2)
    C_SALTA(p2);
    C_POI();
op_6c: {
        const unsigned int bassa = p2;
        const unsigned int alta = (bassa & 0xff00) | ((bassa + 1) & 0xff);
        if (C_RARO(legge[bassa >> 8] != ram_read)) {
            goto esci;
        }
        resto -= 5;
        C_SALTA(ram[bassa] | ram[alta] << 8);
        C_POI();
    }
op_20: {
        const unsigned int torna = reg_pc + 2;
        unsigned int alto;
        ram[0x100 + reg_sp] = torna >> 8;
        ram[0x100 + (uint8_t)(reg_sp - 1)] = (uint8_t)torna;
        reg_sp -= 2;
        alto = C_SPESSO(legge[(torna >> 8) & 0xff] == ram_read) ? ram[torna & 0xffff] : legge[(torna >> 8) & 0xff]((uint16_t)torna);
        resto -= 6;
        C_SALTA(p1 | alto << 8);
        C_POI();
    }
op_60: {
        const unsigned int torna = ram[0x100 + (uint8_t)(reg_sp + 1)] | ram[0x100 + (uint8_t)(reg_sp + 2)] << 8;
        if (C_RARO(legge[torna >> 8] != ram_read && !c64u_corsa_vuota(torna))) {
            goto esci;
        }
        reg_sp += 2;
        resto -= 6;
        C_SALTA((torna + 1) & 0xffff);
        C_POI();
    }


op_1a: NOOP(C_NIENTE, 1); C_POI();
op_80: NOOP(C_N_IMM, 2); C_POI();
op_04: NOOP(C_N_ZP, 2); C_POI();
op_14: NOOP(C_N_ZPX, 2); C_POI();
op_0c: NOOP(C_N_ABS, 3); C_POI();
op_1c: NOOP(C_N_ABSX, 3); C_POI();
op_a3: LAX(C_INDX, 2); C_POI();
op_a7: LAX(C_ZP, 2); C_POI();
op_af: LAX(C_ABS, 3); C_POI();
op_b3: LAX(C_INDY, 2); C_POI();
op_b7: LAX(C_ZPY, 2); C_POI();
op_bf: LAX(C_ABSY, 3); C_POI();
op_83: C_ST(reg_a & reg_x, C_ST_INDX, 2); C_POI();
op_87: C_ST(reg_a & reg_x, C_ST_ZP, 2); C_POI();
op_8f: C_ST(reg_a & reg_x, C_ST_ABS, 3); C_POI();
op_97: C_ST(reg_a & reg_x, C_ST_ZPY, 2); C_POI();
op_0b: ANC(); resto -= 2; C_POI();
op_4b: ASR(); resto -= 2; C_POI();
op_6b: ARR(); resto -= 2; C_POI();
op_cb: SBX(); resto -= 2; C_POI();
op_03: SLO(2, C_M_INDX, C_M); C_POI();
op_07: SLO(2, C_M_ZP, C_M); C_POI();
op_0f: SLO(3, C_M_ABS, C_M); C_POI();
op_13: SLO(2, C_M_INDY, C_M); C_POI();
op_17: SLO(2, C_M_ZPX, C_M); C_POI();
op_1b: SLO(3, C_M_ABSY, C_M); C_POI();
op_1f: SLO(3, C_M_ABSX, C_M); C_POI();
op_23: RLA(2, C_M_INDX, C_M); C_POI();
op_27: RLA(2, C_M_ZP, C_M); C_POI();
op_2f: RLA(3, C_M_ABS, C_M); C_POI();
op_33: RLA(2, C_M_INDY, C_M); C_POI();
op_37: RLA(2, C_M_ZPX, C_M); C_POI();
op_3b: RLA(3, C_M_ABSY, C_M); C_POI();
op_3f: RLA(3, C_M_ABSX, C_M); C_POI();
op_43: SRE(2, C_M_INDX, C_M); C_POI();
op_47: SRE(2, C_M_ZP, C_M); C_POI();
op_4f: SRE(3, C_M_ABS, C_M); C_POI();
op_53: SRE(2, C_M_INDY, C_M); C_POI();
op_57: SRE(2, C_M_ZPX, C_M); C_POI();
op_5b: SRE(3, C_M_ABSY, C_M); C_POI();
op_5f: SRE(3, C_M_ABSX, C_M); C_POI();
op_63: RRA(2, C_M_INDX, C_M); C_POI();
op_67: RRA(2, C_M_ZP, C_M); C_POI();
op_6f: RRA(3, C_M_ABS, C_M); C_POI();
op_73: RRA(2, C_M_INDY, C_M); C_POI();
op_77: RRA(2, C_M_ZPX, C_M); C_POI();
op_7b: RRA(3, C_M_ABSY, C_M); C_POI();
op_7f: RRA(3, C_M_ABSX, C_M); C_POI();
op_c3: DCP(2, C_M_INDX, C_M); C_POI();
op_c7: DCP(2, C_M_ZP, C_M); C_POI();
op_cf: DCP(3, C_M_ABS, C_M); C_POI();
op_d3: DCP(2, C_M_INDY, C_M); C_POI();
op_d7: DCP(2, C_M_ZPX, C_M); C_POI();
op_db: DCP(3, C_M_ABSY, C_M); C_POI();
op_df: DCP(3, C_M_ABSX, C_M); C_POI();
op_e3: ISB(2, C_M_INDX, C_M); C_POI();
op_e7: ISB(2, C_M_ZP, C_M); C_POI();
op_ef: ISB(3, C_M_ABS, C_M); C_POI();
op_f3: ISB(2, C_M_INDY, C_M); C_POI();
op_f7: ISB(2, C_M_ZPX, C_M); C_POI();
op_fb: ISB(3, C_M_ABSY, C_M); C_POI();
op_ff: ISB(3, C_M_ABSX, C_M); C_POI();


giro:
    reg_pc = giro_pc;
    if (C_RARO(reg_pc >= limite || reg_pc < (unsigned int)bank_start || minimi != c64u_corsa_cicli || resto < 0)) {
        dove = dove == registra ? istruzioni : dove;
        giro_conta = GIRO_VOLTE - 1;
        C_SALTA(giro_pc);
        C_POI();
    }
    ultimo = op;
    if (dove != registra) {
        dove = registra;
        giro_quante = giro_dura = giro_righe = giro_fermo = 0;
        giro_riga_si = riga_qui == 0xd011;
        giro_linea = vicii.raster_line;
        C_PARTE();
    }
    dove = istruzioni;
    if (giro_quante == 0 || giro_passo[0].a != reg_a || giro_passo[0].x != reg_x || giro_passo[0].y != reg_y || giro_passo[0].p != reg_p || giro_passo[0].sp != reg_sp
        || giro_passo[0].n != flag_n || giro_passo[0].z != flag_z || giro_passo[0].ultimo != (uint16_t)ultimo) {
        giro_conta = -GIRO_DOPO;
        if (giro_righe == 0) {
            deco_e_mosso(giro_pc);
        }
        if (giro_righe != 0 && giro_riprova != giro_pc) {
            giro_riprova = giro_pc;
            giro_conta = GIRO_VOLTE - 1;
        }
        C_PARTE();
    }
    giro_ultimo = giro_pc;
    giro_riprova = 0x10000;
    if (giro_righe == 0) {
        giro_ricorda();
    }
    if (giro_righe != 0) {
        if (C_RARO(vicii.raster_line != giro_linea)) {
            giro_conta = GIRO_VOLTE - 1;
            C_PARTE();
        }
        if (giro_segue_div != div || giro_segue_lungo != (giro_quante << 16 | giro_dura)) {
            memset(giro_segue, 0, sizeof(giro_segue));
            giro_segue_div = div;
            giro_segue_lungo = giro_quante << 16 | giro_dura;
        }
        ea = giro_avanti(0, resto, div);
        if (C_RARO(ea & GIRO_NO)) {
            giro_conta = -GIRO_DOPO;
            C_PARTE();
        }
        goto giro_riga;
    }

giro_salta:
    giro_passato = giro_gira_fermo(resto % giro_dura, div, resto_prima);
    C64U_CORSA_GIRO(resto - resto % giro_dura);
    resto_prima = giro_prima;
    giro_qui = giro_quale[giro_posto];
    resto = giro_posto - giro_passo[giro_qui].da;
    goto giro_mette;

giro_riga:
    giro_passato = giro_gira_riga(ea, div, resto_prima);
    resto_prima = giro_prima;
    giro_qui = giro_posto >> 3;
    resto = giro_posto & 7;

giro_mette:
    reg_pc = giro_passo[giro_qui].pc;
    ultimo = giro_passo[giro_qui].ultimo;
    reg_a = giro_passo[giro_qui].a;
    reg_x = giro_passo[giro_qui].x;
    reg_y = giro_passo[giro_qui].y;
    reg_p = giro_passo[giro_qui].p;
    reg_sp = giro_passo[giro_qui].sp;
    flag_n = giro_passo[giro_qui].n;
    flag_z = giro_passo[giro_qui].z;
    parola = giro_passo[giro_qui].parola;
    op = parola & 0xff;
    if (C_RARO(reg_pc >= limite || reg_pc < (unsigned int)bank_start)) {
        mem_mmu_translate(reg_pc, &bank_base, &bank_start, &bank_limit);
        base = bank_base;
        limite = (unsigned int)bank_limit;
    }
    if (giro_passato) {
        giro_qui = giro_passato == 2 ? -1 : giro_qui;
        giro_passato = 0;
        mancano = resto;
        last_opcode_info = mancano ? op : ultimo;

        quanti = mancano != 0 ? c64u_corsa_cavallo(parola, reg_pc, reg_x, reg_y, reg_p, reg_sp, flag_n, flag_z) : 0;
        goto dopo_phi2;
    }
    goto poco;

annota:
    if (C_RARO(!giro_scrive(parola, reg_pc, ultimo, reg_a, reg_x, reg_y, reg_p, reg_sp, flag_n, flag_z))) {
        dove = istruzioni;
        giro_conta = -GIRO_DOPO;
        deco_e_mosso(giro_pc);
    }
    goto *istruzioni[op];


aggancio:
    dove = istruzioni;
    if (C_RARO(minimi != c64u_corsa_cicli)) {
        goto *istruzioni[op];
    }
    {
        if (giro_fermo && reg_pc - giro_da <= giro_a - giro_da) {
            const int k = giro_ritrova(reg_pc, ultimo, reg_a, reg_x, reg_y, reg_p, reg_sp, flag_n, flag_z);

            if (k >= 0) {
                giro_pc = giro_ultimo = giro_passo[0].pc;
                giro_conta = GIRO_VOLTE - 1;
                resto += giro_passo[k].da;
                goto giro_salta;
            }
        }
    }
    {
        const unsigned int condizioni = (colori_qui == 0xd020 ? DECO_COLORI : 0) | (riga_qui == 0xd011 ? DECO_RIGA : 0) | (c64u_corsa_alta ? DECO_ALTA : 0);

        ea = deco_di[reg_pc];
        if (ea == 0) {
            uint8_t *const caldo = &deco_caldo[(reg_pc ^ reg_pc >> 8) & 0xff];

            if (C_SPESSO(++*caldo < DECO_SOGLIA)) {
                goto *istruzioni[op];
            }
            *caldo = 0;
            ea = deco_fai(reg_pc, base, limite, condizioni);
        }
        if (C_SPESSO(ea - 1 < DECO_VIETATO - 1)) {
            ea = deco_entra(ea - 1, reg_pc, base, limite, condizioni);
        } else {
            ea = 0;
        }
        if (ea == 0) {
            goto *istruzioni[op];
        }
    }
    c64u_corsa_reg.a = reg_a;
    c64u_corsa_reg.x = reg_x;
    c64u_corsa_reg.y = reg_y;
    c64u_corsa_reg.p = reg_p;
    c64u_corsa_reg.sp = reg_sp;
    c64u_corsa_reg.n = flag_n;
    c64u_corsa_reg.z = flag_z;
    deco_st.resto = resto;
    deco_st.resto_prima = resto_prima;
    deco_st.ultimo = ultimo;
    ea = (unsigned int)deco_corre(deco_passo + ea - 1);
    reg_a = c64u_corsa_reg.a;
    reg_x = c64u_corsa_reg.x;
    reg_y = c64u_corsa_reg.y;
    reg_p = c64u_corsa_reg.p;
    reg_sp = c64u_corsa_reg.sp;
    flag_n = c64u_corsa_reg.n;
    flag_z = c64u_corsa_reg.z;
    resto = deco_st.resto;
    resto_prima = deco_st.resto_prima;
    op = ultimo = deco_st.ultimo;
    if (C_SPESSO(ea == DECO_PHI2)) {
        reg_pc = deco_st.pc;
        __builtin_memcpy(&parola, base + reg_pc, sizeof(parola));
        op = parola & 0xff;
        mancano = deco_st.mancano;
        quanti = deco_st.quanti;
        goto dopo_phi2;
    }
    dove = agganci;
    if (ea == DECO_FUORI) {
        reg_pc = deco_st.pc;
        __builtin_memcpy(&parola, base + reg_pc, sizeof(parola));
        op = parola & 0xff;
        if (C_RARO(reg_pc >= limite)) {
            goto esci;
        }
        if (C_RARO(resto < (int)minimi[op])) {
            goto poco;
        }
        goto *istruzioni[op];
    }
    if (ea == DECO_GIU) {
        if (deco_st.pc != giro_pc) {
            giro_pc = deco_st.pc;
            giro_conta = 0;
        } else if (C_RARO(++giro_conta >= GIRO_VOLTE)) {
            dove = istruzioni;
            goto giro;
        }
    }
    C_SALTA(deco_st.pc);
    C_PARTE();

zona:
    {
        uint8_t *const b = zone[(reg_pc >> 8) & 0xff];

        if (C_RARO(b == NULL || reg_pc <= 1)) {
            mem_mmu_translate(reg_pc, &bank_base, &bank_start, &bank_limit);
        } else {
            const uint32_t l = zone_limiti[(reg_pc >> 8) & 0xff];

            bank_base = b;
            bank_start = (int)(l >> 16);
            bank_limit = (int)(l & 0xffff);
        }
    }
    base = bank_base;
    limite = (unsigned int)bank_limit;
    ultimo = op;
zona_controlla: {
        const read_func_ptr_t f = legge[(reg_pc >> 8) & 0xff];
        if (f != ram_read && f != zero_read && f != c64memrom_basic64_read && f != c64memrom_kernal64_read
            && !(C_CARTA(f, reg_pc) && c64u_corsa_carta(reg_pc) == base)) {
            goto esci_senza;
        }
        C_PARTE();
    }

esci:
esci_senza:
#undef reg_pc
    reg_pc = reg_pc_qui;
    resto += c64u_corsa_debito;
    last_opcode_info = ultimo;
    C64U_CORSA_FINITA(resto_prima - resto);
    if (C_RARO(resto == 0 && !passato)) {
        C64U_CORSA_BORDO();
        corsa_ritarda(resto_prima - 1);
        c64u_turbo_resto = 1;
        CLK_INC();
    } else {
        corsa_ritarda(resto_prima - resto);
        c64u_turbo_resto = resto;
    }
    c64u_corsa_reg.a = reg_a;
    c64u_corsa_reg.x = reg_x;
    c64u_corsa_reg.y = reg_y;
    c64u_corsa_reg.p = reg_p;
    c64u_corsa_reg.sp = reg_sp;
    c64u_corsa_reg.n = flag_n;
    c64u_corsa_reg.z = flag_z;
}

#pragma pop_macro("p0")
#pragma pop_macro("p1")
#pragma pop_macro("p2")
