



















#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <unistd.h>



typedef void *CBM_FILE;
extern int cbm_driver_open(CBM_FILE *f, int port);
extern void cbm_driver_close(CBM_FILE f);
extern const char *cbm_get_driver_name(int port);
extern int cbm_listen(CBM_FILE f, unsigned char dev, unsigned char secadr);
extern int cbm_talk(CBM_FILE f, unsigned char dev, unsigned char secadr);
extern int cbm_open(CBM_FILE f, unsigned char dev, unsigned char secadr, const void *fname, size_t len);
extern int cbm_close(CBM_FILE f, unsigned char dev, unsigned char secadr);
extern int cbm_unlisten(CBM_FILE f);
extern int cbm_untalk(CBM_FILE f);
extern int cbm_raw_write(CBM_FILE f, const void *buf, size_t size);
extern int cbm_raw_read(CBM_FILE f, void *buf, size_t size);
extern int cbm_get_eoi(CBM_FILE f);
extern int cbm_reset(CBM_FILE f);


extern int raspi_opencbm_byte_persi(void);
extern int raspi_opencbm_versa_ultimo(void) __attribute__((weak));
extern int raspi_opencbm_senza_modo_diretto;


extern int bmc_m65_iec_xum_bus(void);
extern void bmc_m65_iec_xum_linee(int unita, int clk_libero, int data_libero);
extern void bmc_m65_iec_xum_togli(int unita);
extern void bmc_m65_iec_zitto(int unita, int zitto);

/* ------------------------------------------------------------------------- */


typedef signed int log_t;
int log_ferma_la_scheda = 0;
unsigned long log_giri_su_scheda = 0;
unsigned long log_us_su_scheda = 0;
static int m65_xum_registri = 0;

/* ------------------------------------------------------------------------- */
















extern unsigned long circle_get_ticks(void);
extern void overlay_avviso(const char *testo);
extern void passo_prima(const char *cosa);
extern void passo_fatto(const char *cosa);

#define M65_435_LIBERA 0
#define M65_435_POSTA  1
#define M65_435_LAVORO 2
#define M65_435_FATTA  3
#define M65_435_RISERVA_US 2000000UL

static int m65_435_stato = M65_435_LIBERA;
static int (*m65_435_cosa)(void) = NULL;
static int m65_435_esito = 0;
static unsigned long m65_435_postata = 0;
unsigned long bmc_m65_435_dal_core1 = 0;
unsigned long bmc_m65_435_dal_core0 = 0;


static int m65_435_core(void)
{
    unsigned long v;

    __asm__ volatile("mrs %0, mpidr_el1" : "=r"(v));
    return (int)((v & (1UL << 24)) ? ((v >> 8) & 0xFF) : (v & 0xFF));
}

static void m65_435_lavora(void)
{
    m65_435_esito = m65_435_cosa();
    __atomic_store_n(&m65_435_stato, M65_435_FATTA, __ATOMIC_RELEASE);
}


static int m65_435_prendi(void)
{
    int attesa = M65_435_POSTA;

    return __atomic_compare_exchange_n(&m65_435_stato, &attesa, M65_435_LAVORO, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE);
}


static void m65_435_riserva(void)
{
    if (__atomic_load_n(&m65_435_stato, __ATOMIC_ACQUIRE) == M65_435_POSTA &&
        circle_get_ticks() - m65_435_postata > M65_435_RISERVA_US && m65_435_prendi()) {
        bmc_m65_435_dal_core1++;
        m65_435_lavora();
    }
}




#define M65_435_VICINO_US 200000UL
int bmc_core0_lavoro(void)
{
    static unsigned long ultimo = 0;
    static int vicino = 0;

    if (__atomic_load_n(&m65_435_stato, __ATOMIC_ACQUIRE) != M65_435_POSTA || !m65_435_prendi()) {
        if (vicino && circle_get_ticks() - ultimo > M65_435_VICINO_US) {
            vicino = 0;
        }
        return vicino;
    }
    bmc_m65_435_dal_core0++;
    m65_435_lavora();
    ultimo = circle_get_ticks();
    vicino = 1;
    return 1;
}


int bmc_m65_435_posta(int (*lavoro)(void))
{
    if (__atomic_load_n(&m65_435_stato, __ATOMIC_ACQUIRE) != M65_435_LIBERA) {
        return -1;
    }
    m65_435_cosa = lavoro;
    m65_435_postata = circle_get_ticks();
    __atomic_store_n(&m65_435_stato, M65_435_POSTA, __ATOMIC_RELEASE);
    __asm__ volatile("dsb ish\n\tsev" ::: "memory");
    return 0;
}


int bmc_m65_435_fatta(int *esito)
{
    m65_435_riserva();
    if (__atomic_load_n(&m65_435_stato, __ATOMIC_ACQUIRE) != M65_435_FATTA) {
        return 0;
    }
    *esito = m65_435_esito;
    __atomic_store_n(&m65_435_stato, M65_435_LIBERA, __ATOMIC_RELEASE);
    return 1;
}


int bmc_m65_435_occupata(void)
{
    const int s = __atomic_load_n(&m65_435_stato, __ATOMIC_ACQUIRE);

    return s == M65_435_POSTA || s == M65_435_LAVORO;
}


void bmc_m65_435_aspetta(void)
{
    if (m65_435_core() == 0) {
        return;
    }
    while (bmc_m65_435_occupata()) {
        m65_435_riserva();
    }
}


#define M65_435_CODA 16384
static char m65_435_coda[M65_435_CODA];
static int m65_435_coda_n = 0;
static int m65_435_f_inizio = -1;
static int m65_435_f_rotto = 0;
static unsigned long m65_435_perse = 0;
static char m65_435_finto_c;
#define M65_435_FINTO ((FILE *)(void *)&m65_435_finto_c)


static int m65_435_accoda(const char *p, int n)
{
    if (n < 0 || m65_435_coda_n + n > M65_435_CODA) {
        return -1;
    }
    memcpy(m65_435_coda + m65_435_coda_n, p, (size_t)n);
    m65_435_coda_n += n;
    return 0;
}


static void m65_435_voce(char tipo, const char *testo)
{
    const int prima = m65_435_coda_n;

    if (m65_435_accoda(&tipo, 1) || m65_435_accoda(testo, (int)strlen(testo) + 1)) {
        m65_435_coda_n = prima;
        m65_435_perse++;
    }
}

static void m65_435_vriga(const char *formato, va_list ap)
{
    char riga[256];

    vsnprintf(riga, sizeof(riga), formato, ap);
    m65_435_voce('L', riga);
}


void bmc_m65_435_riga(const char *formato, ...)
{
    va_list ap;

    va_start(ap, formato);
    if (m65_435_core() == 0) {
        m65_435_vriga(formato, ap);
    } else {
        vprintf(formato, ap);
    }
    va_end(ap);
}


void bmc_m65_435_log_versa(void)
{
    int i = 0, fine;

    if (m65_435_coda_n == 0 || bmc_m65_435_occupata() || m65_435_core() == 0) {
        return;
    }
    fine = m65_435_f_inizio >= 0 ? m65_435_f_inizio : m65_435_coda_n;
    while (i < fine) {
        const char tipo = m65_435_coda[i++];
        const char *a = m65_435_coda + i;

        if (tipo == 'C') {
            FILE *f = NULL;


            memcpy(&f, a, sizeof(f));
            i += (int)sizeof(f) + 1;
            if (f != NULL) {
                fclose(f);
            }
            continue;
        }
        i += (int)strlen(a) + 1;
        if (tipo == 'L') {
            printf("%s", a);
        } else if (tipo == 'A') {
            overlay_avviso(a);
        } else if (tipo == 'F') {
            const char *modo = m65_435_coda + i;
            const char *testo;
            FILE *f;

            i += (int)strlen(modo) + 1;
            testo = m65_435_coda + i;
            i += (int)strlen(testo) + 1;
            f = fopen(a, modo);
            if (f != NULL) {
                fputs(testo, f);
                fclose(f);
            }
        }
    }
    if (m65_435_f_inizio >= 0) {
        memmove(m65_435_coda, m65_435_coda + m65_435_f_inizio, (size_t)(m65_435_coda_n - m65_435_f_inizio));
        m65_435_coda_n -= m65_435_f_inizio;
        m65_435_f_inizio = 0;
    } else {
        m65_435_coda_n = 0;
    }
    if (m65_435_perse) {
        printf("[M65] 435: %lu righe del core 0 perse (coda piena)\n", m65_435_perse);
        m65_435_perse = 0;
    }
}


FILE *bmc_m65_435_fopen(const char *nome, const char *modo)
{
    if (m65_435_core() != 0) {
        return fopen(nome, modo);
    }
    if (modo[0] == 'r' || m65_435_f_inizio >= 0) {
        return NULL;
    }
    m65_435_f_inizio = m65_435_coda_n;
    m65_435_f_rotto = 0;
    if (m65_435_accoda("F", 1) || m65_435_accoda(nome, (int)strlen(nome) + 1) || m65_435_accoda(modo, (int)strlen(modo) + 1)) {
        m65_435_coda_n = m65_435_f_inizio;
        m65_435_f_rotto = 1;
    }
    return M65_435_FINTO;
}

int bmc_m65_435_fprintf(FILE *f, const char *formato, ...)
{
    va_list ap;
    int n;

    va_start(ap, formato);
    if (f != M65_435_FINTO) {
        if (m65_435_core() == 0) {
            n = 0;
            m65_435_perse++;
        } else {
            n = vfprintf(f, formato, ap);
        }
    } else if (m65_435_f_rotto) {
        n = 0;
    } else {
        const int resto = M65_435_CODA - m65_435_coda_n;

        n = resto > 1 ? vsnprintf(m65_435_coda + m65_435_coda_n, (size_t)resto, formato, ap) : resto;
        if (n < 0 || n >= resto - 1) {
            m65_435_f_rotto = 1;
        } else {
            m65_435_coda_n += n;
        }
    }
    va_end(ap);
    return n;
}

int bmc_m65_435_fclose(FILE *f)
{
    if (f != M65_435_FINTO) {
        if (m65_435_core() == 0) {
            char voce[1 + sizeof(FILE *) + 1];


            voce[0] = 'C';
            memcpy(voce + 1, &f, sizeof(f));
            voce[1 + sizeof(f)] = 0;
            if (m65_435_accoda(voce, (int)sizeof(voce))) {
                m65_435_perse++;
            }
            return 0;
        }
        return fclose(f);
    }
    if (m65_435_f_inizio < 0) {
        return 0;
    }
    if (m65_435_f_rotto || m65_435_accoda("", 1)) {
        m65_435_coda_n = m65_435_f_inizio;
        m65_435_perse++;
    }
    m65_435_f_inizio = -1;
    m65_435_f_rotto = 0;
    return 0;
}

int bmc_m65_435_fflush(FILE *f)
{
    return (f == M65_435_FINTO || m65_435_core() == 0) ? 0 : fflush(f);
}

int bmc_m65_435_fileno(FILE *f)
{
    return (f == M65_435_FINTO || m65_435_core() == 0) ? -1 : fileno(f);
}

int bmc_m65_435_fsync(int fd)
{
    return (fd < 0 || m65_435_core() == 0) ? 0 : fsync(fd);
}

int bmc_m65_435_fseek(FILE *f, long dove, int da)
{
    return (f == M65_435_FINTO || m65_435_core() == 0) ? -1 : fseek(f, dove, da);
}

long bmc_m65_435_ftell(FILE *f)
{
    return (f == M65_435_FINTO || m65_435_core() == 0) ? -1L : ftell(f);
}

int bmc_m65_435_remove(const char *nome)
{
    return m65_435_core() == 0 ? -1 : remove(nome);
}

int bmc_m65_435_rename(const char *da, const char *a)
{
    return m65_435_core() == 0 ? -1 : rename(da, a);
}

void bmc_m65_435_overlay_avviso(const char *testo)
{
    if (m65_435_core() == 0) {
        m65_435_voce('A', testo);
    } else {
        overlay_avviso(testo);
    }
}

void bmc_m65_435_passo_prima(const char *cosa)
{
    if (m65_435_core() != 0) {
        passo_prima(cosa);
    }
}

void bmc_m65_435_passo_fatto(const char *cosa)
{
    if (m65_435_core() != 0) {
        passo_fatto(cosa);
    }
}

log_t log_open(const char *id)
{
    (void)id;
    return ++m65_xum_registri;
}

int log_message(log_t log, const char *format, ...)
{
    va_list ap;
    (void)log;
    if (m65_435_core() == 0) {
        char riga[240];

        va_start(ap, format);
        vsnprintf(riga, sizeof(riga), format, ap);
        va_end(ap);
        bmc_m65_435_riga("[M65X] %s\n", riga);
        return 0;
    }
    printf("[M65X] ");
    va_start(ap, format);
    vprintf(format, ap);
    va_end(ap);
    printf("\n");
    return 0;
}

int log_error(log_t log, const char *format, ...)
{
    va_list ap;
    (void)log;
    if (m65_435_core() == 0) {
        char riga[240];

        va_start(ap, format);
        vsnprintf(riga, sizeof(riga), format, ap);
        va_end(ap);
        bmc_m65_435_riga("[M65X] errore: %s\n", riga);
        return 0;
    }
    printf("[M65X] errore: ");
    va_start(ap, format);
    vprintf(format, ap);
    va_end(ap);
    printf("\n");
    return 0;
}

/* ------------------------------------------------------------------------- */

#define IECBUS_NUM 16
enum {
    IECBUS_DEVICE_READ_DATA  = 0x01,
    IECBUS_DEVICE_READ_CLK   = 0x04,
    IECBUS_DEVICE_READ_ATN   = 0x80,
    IECBUS_DEVICE_WRITE_CLK  = 0x40,
    IECBUS_DEVICE_WRITE_DATA = 0x80
};
typedef int64_t CLOCK;

static uint8_t iecbus_device_read(void)
{
    return (uint8_t)bmc_m65_iec_xum_bus();
}

static void iecbus_device_write(unsigned int unit, uint8_t data)
{
    bmc_m65_iec_xum_linee((int)unit, (data & IECBUS_DEVICE_WRITE_CLK) != 0, (data & IECBUS_DEVICE_WRITE_DATA) != 0);
}

/* ------------------------------------------------------------------------- */


static unsigned int realdevice_enabled = 0;
static CBM_FILE realdevice_fd;
unsigned long bmc_m65_xum_chiamate = 0;
unsigned long bmc_m65_xum_letti = 0;
unsigned long bmc_m65_xum_scritti = 0;

static void realdevice_open(unsigned int device, uint8_t secondary, void (*st_func)(uint8_t))
{
    (void)st_func;
    bmc_m65_435_aspetta();
    bmc_m65_xum_chiamate++;
    cbm_open(realdevice_fd, (uint8_t)(device & 0x0f), (uint8_t)(secondary & 0x0f), NULL, 0);
}

static void realdevice_close(unsigned int device, uint8_t secondary, void (*st_func)(uint8_t))
{
    (void)st_func;
    bmc_m65_435_aspetta();
    bmc_m65_xum_chiamate++;
    cbm_close(realdevice_fd, (uint8_t)(device & 0x0f), (uint8_t)(secondary & 0x0f));
}

static void realdevice_listen(unsigned int device, uint8_t secondary, void (*st_func)(uint8_t))
{
    (void)st_func;
    bmc_m65_435_aspetta();
    bmc_m65_xum_chiamate++;
    cbm_listen(realdevice_fd, (uint8_t)(device & 0x0f), (uint8_t)(secondary & 0x0f));
}

static void realdevice_talk(unsigned int device, uint8_t secondary, void (*st_func)(uint8_t))
{
    (void)st_func;
    bmc_m65_435_aspetta();
    bmc_m65_xum_chiamate++;
    cbm_talk(realdevice_fd, (uint8_t)(device & 0x0f), (uint8_t)(secondary & 0x0f));
}

static void realdevice_unlisten(void (*st_func)(uint8_t))
{
    bmc_m65_435_aspetta();
    bmc_m65_xum_chiamate++;
    cbm_unlisten(realdevice_fd);


    if (raspi_opencbm_byte_persi()) {
        st_func(0x83);
    }
}



static void realdevice_ultimo_byte(void (*st_func)(uint8_t))
{
    if (raspi_opencbm_versa_ultimo != NULL && raspi_opencbm_versa_ultimo()) {
        st_func(0x83);
    }
}

static void realdevice_untalk(void (*st_func)(uint8_t))
{
    (void)st_func;
    bmc_m65_435_aspetta();
    bmc_m65_xum_chiamate++;
    cbm_untalk(realdevice_fd);
}

static void realdevice_write(uint8_t data, void (*st_func)(uint8_t))
{
    uint8_t st;

    bmc_m65_435_aspetta();
    bmc_m65_xum_chiamate++;
    st = (cbm_raw_write(realdevice_fd, &data, 1) == 1) ? 0 : 0x83;
    if (st == 0) {
        bmc_m65_xum_scritti++;
    }
    st_func(st);
}

static uint8_t realdevice_read(void (*st_func)(uint8_t))
{
    uint8_t st, data = 0;

    bmc_m65_435_aspetta();
    bmc_m65_xum_chiamate++;
    st = (cbm_raw_read(realdevice_fd, &data, 1) == 1) ? 0 : 2;
    if (st == 0) {
        bmc_m65_xum_letti++;
    }
    if (cbm_get_eoi(realdevice_fd)) {
        st |= 0x40;
    }
    st_func(st);
    return data;
}

static void realdevice_reset(void)
{
    if (realdevice_enabled) {
        bmc_m65_435_aspetta();
        bmc_m65_xum_chiamate++;
        cbm_reset(realdevice_fd);
    }
}

static int realdevice_enable(void)
{
    bmc_m65_435_aspetta();
    if (realdevice_enabled == 0) {
        if (cbm_driver_open(&realdevice_fd, 0) != 0) {
            printf("[M65] XUM: Cannot open %s, realdevice not available!\n", cbm_get_driver_name(0));
            return -1;
        }
        printf("[M65] XUM: %s opened\n", cbm_get_driver_name(0));
    }
    raspi_opencbm_senza_modo_diretto = 1;
    realdevice_enabled++;
    return 0;
}

static void realdevice_disable(void)
{
    bmc_m65_435_aspetta();
    if (realdevice_enabled > 0) {
        realdevice_enabled--;
        if (realdevice_enabled == 0) {
            cbm_driver_close(realdevice_fd);
            printf("[M65] XUM: %s closed\n", cbm_get_driver_name(0));
        }
    }
}


#define serial_iec_bus_open(d, s, f)      realdevice_open((d), (s), (f))
#define serial_iec_bus_close(d, s, f)     realdevice_close((d), (s), (f))
#define serial_iec_bus_listen(d, s, f)    realdevice_listen((d), (s), (f))
#define serial_iec_bus_talk(d, s, f)      realdevice_talk((d), (s), (f))
#define serial_iec_bus_unlisten(d, s, f)  realdevice_unlisten(f)
#define serial_iec_bus_untalk(d, s, f)    realdevice_untalk(f)
#define serial_iec_bus_write(d, s, b, f)  realdevice_write((b), (f))
#define serial_iec_bus_read(d, s, f)      realdevice_read(f)

/* ------------------------------------------------------------------------- */



struct serial_iec_device_state_s {
    uint8_t enabled;
    uint8_t byte, state, flags, primary, secondary, secondary_prev;
    uint8_t st[16];
    CLOCK timeout;
};
typedef struct serial_iec_device_state_s serial_iec_device_state_t;

static serial_iec_device_state_t serial_iec_device_state[IECBUS_NUM];
static uint8_t eoi_ricevuto[IECBUS_NUM];

static void serial_iec_device_enable(unsigned int devnr)
{
    if (!serial_iec_device_state[devnr].enabled) {
        serial_iec_device_state[devnr].enabled = 1;
        serial_iec_device_state[devnr].flags = 0;
        serial_iec_device_state[devnr].timeout = 0;

        memset(&serial_iec_device_state[devnr].st, 0, sizeof(serial_iec_device_state[devnr].st));
    }
}

static void serial_iec_device_disable(unsigned int devnr)
{
    if (serial_iec_device_state[devnr].enabled) {
        iecbus_device_write(devnr, (uint8_t)(IECBUS_DEVICE_WRITE_CLK | IECBUS_DEVICE_WRITE_DATA));
        serial_iec_device_state[devnr].enabled = 0;
        serial_iec_device_state[devnr].timeout = 0;
    }
}

static void serial_iec_device_reset(void)
{
    unsigned int i;

    for (i = 0; i < IECBUS_NUM; i++) {
        if (serial_iec_device_state[i].enabled) {
            iecbus_device_write(i, (uint8_t)(IECBUS_DEVICE_WRITE_CLK | IECBUS_DEVICE_WRITE_DATA));
            serial_iec_device_state[i].flags = 0;
            serial_iec_device_state[i].timeout = 0;
            memset(&serial_iec_device_state[i].st, 0, sizeof(serial_iec_device_state[i].st));
        }
    }
}

static uint8_t serial_iec_device_st;

static inline void set_st(uint8_t b)
{
    serial_iec_device_st = b;
}

static inline uint8_t get_st(void)
{
    return serial_iec_device_st;
}


#define US2CYCLES(us) ((CLOCK)(us) << 16)

enum {
    P_PRE0 = 0, P_PRE1, P_PRE2,
    P_READY,
    P_EOI, P_EOIw,
    P_BIT0, P_BIT0w,
    P_BIT1, P_BIT1w,
    P_BIT2, P_BIT2w,
    P_BIT3, P_BIT3w,
    P_BIT4, P_BIT4w,
    P_BIT5, P_BIT5w,
    P_BIT6, P_BIT6w,
    P_BIT7, P_BIT7w,
    P_DONE0, P_DONE1,
    P_FRAMEERR0, P_FRAMEERR1,

    P_TALKING   = 0x20,
    P_LISTENING = 0x40,
    P_ATN       = 0x80
};


static void serial_iec_device_exec_main(unsigned int devnr, CLOCK clk_value)
{
    uint8_t bus;
    serial_iec_device_state_t *iec = &(serial_iec_device_state[devnr]);

    /* read bus */
    bus = iecbus_device_read();

    if (!(iec->flags & P_ATN) && !(bus & IECBUS_DEVICE_READ_ATN)) {
        /* falling flank on ATN (bus master addressing all devices) */
        iec->state = P_PRE0;
        iec->flags |= P_ATN;
        eoi_ricevuto[devnr] = 0;
        iec->primary = 0;
        iec->secondary_prev = iec->secondary;
        iec->secondary = 0;
        iec->timeout = clk_value + (CLOCK)US2CYCLES(100);

        /* set DATA=0 ("I am here").  If nobody on the bus does this within 1ms,
           busmaster will assume that "Device not present" */
        iecbus_device_write(devnr, (uint8_t)(IECBUS_DEVICE_WRITE_CLK));
    } else if ((iec->flags & P_ATN) && (bus & IECBUS_DEVICE_READ_ATN)) {
        /* rising flank on ATN (bus master finished addressing all devices) */
        iec->flags &= ~P_ATN;

        if ((iec->primary == 0x20 + devnr) || (iec->primary == 0x40 + devnr)) {
            if ((iec->secondary & 0xf0) == 0x60) {
                switch (iec->primary & 0xf0) {
                    case 0x20:
                        serial_iec_bus_listen(devnr, iec->secondary, set_st);
                        break;
                    case 0x40:
                        serial_iec_bus_talk(devnr, iec->secondary, set_st);
                        break;
                }
            } else if ((iec->secondary & 0xf0) == 0xe0) {
                set_st(0);
                serial_iec_bus_close(devnr, iec->secondary, set_st);
                iec->st[iec->secondary & 0x0f] = get_st();
            } else if ((iec->secondary & 0xf0) == 0xf0) {
                /* iec_bus_open() will not actually open the file (since we
                   don't have a filename yet) but just set things up so that
                   the characters passed to iec_bus_write() before the next
                   call to iec_bus_unlisten()will be interpreted as the
                   filename.
                   The file will actually be opened during the next call to
                   iec_bus_unlisten() */
                set_st(0);
                serial_iec_bus_open(devnr, iec->secondary, set_st);
                iec->st[iec->secondary & 0x0f] = get_st();
            }

            if (iec->primary == 0x20 + devnr) {
                /* we were told to listen */
                iec->flags &= ~P_TALKING;

                /* st!=0 means that the previous OPEN command failed, i.e. we
                   could not open a file for writing.  In that case, ignore
                   the "LISTEN" request which will signal the error to the
                   sender */

                if (iec->st[iec->secondary & 0x0f] == 0) {
                    iec->flags |= P_LISTENING;
                    iec->state = P_PRE1;
                }

                /* set DATA=0 ("I am here") */
                iecbus_device_write(devnr, (uint8_t)IECBUS_DEVICE_WRITE_CLK);
            } else if (iec->primary == 0x40 + devnr) {
                /* we were told to talk */
                iec->flags &= ~P_LISTENING;
                iec->flags |= P_TALKING;
                iec->state = P_PRE0;
            }
        } else if ((iec->primary == 0x3f) && (iec->flags & P_LISTENING)) {
            /* all devices were told to stop listening */
            iec->flags &= ~P_LISTENING;

            /* if this is an UNLISTEN that followed an OPEN (0x2_ 0xf_), then
               iec_bus_unlisten will try to open the file with the filename that
               was received in between the OPEN and now.  If the file cannot be
               opened, it will set st != 0. */
            set_st(iec->st[iec->secondary_prev & 0x0f]);
            serial_iec_bus_unlisten(devnr, iec->secondary_prev, set_st);
            iec->st[iec->secondary_prev & 0x0f] = get_st();
        } else if (iec->primary == 0x5f && (iec->flags & P_TALKING)) {
            /* all devices were told to stop talking */
            serial_iec_bus_untalk(devnr, iec->secondary_prev, set_st);
            iec->flags &= ~P_TALKING;
        }

        if (!(iec->flags & (P_LISTENING | P_TALKING))) {
            /* we're neither listening nor talking => make sure we're not
               holding DATA  or CLOCK line to 0 */
            iecbus_device_write(devnr, (uint8_t)(IECBUS_DEVICE_WRITE_CLK | IECBUS_DEVICE_WRITE_DATA));
        }
    }

    if (iec->flags & (P_ATN | P_LISTENING)) {
        /* we are either under ATN or in "listening" mode */

        switch (iec->state) {
            case P_PRE0:
                /* ignore anything that happens during first 100us after falling
                   flank on ATN (other devices may have been sending and need
                   some time to set CLK=1) */
                if (clk_value >= iec->timeout) {
                    iec->state = P_PRE1;
                }
                break;
            case P_PRE1:
                /* make sure CLK=0 so we actually detect a rising flank in
                   state P_PRE2 */
                if (!(bus & IECBUS_DEVICE_READ_CLK)) {
                    iec->state = P_PRE2;
                }
                break;
            case P_PRE2:
                /* wait for rising flank on CLK ("ready-to-send") */
                if (bus & IECBUS_DEVICE_READ_CLK) {
                    /* react by setting DATA=1 ("ready-for-data") */
                    iecbus_device_write(devnr, (uint8_t)(IECBUS_DEVICE_WRITE_CLK
                                                      | IECBUS_DEVICE_WRITE_DATA));
                    iec->timeout = clk_value + (CLOCK)US2CYCLES(200);
                    iec->state = P_READY;
                }
                break;
            case P_READY:
                if (!(bus & IECBUS_DEVICE_READ_CLK)) {
                    /* sender set CLK=0, is about to send first bit */
                    iec->state = P_BIT0;
                } else if (!(iec->flags & P_ATN)
                           && (clk_value >= iec->timeout)) {
                    /* sender did not set CLK=0 within 200us after we set DATA=1
                       => it is signaling EOI (not so if we are under ATN)
                       acknowledge we received it by setting DATA=0 for 60us */
                    iecbus_device_write(devnr, (uint8_t)IECBUS_DEVICE_WRITE_CLK);
                    iec->state = P_EOI;
                    iec->timeout = clk_value + (CLOCK)US2CYCLES(60);
                    eoi_ricevuto[devnr] = 1;
                }
                break;
            case P_EOI:
                if (clk_value >= iec->timeout) {
                    /* Set DATA back to 1 and wait for sender to set CLK=0 */
                    iecbus_device_write(devnr, (uint8_t)(IECBUS_DEVICE_WRITE_CLK
                                                      | IECBUS_DEVICE_WRITE_DATA));
                    iec->state = P_EOIw;
                }
                break;
            case P_EOIw:
                if (!(bus & IECBUS_DEVICE_READ_CLK)) {
                    /* sender set CLK=0, is about to send first bit */
                    iec->state = P_BIT0;
                }
                break;
            case P_BIT0:
            case P_BIT1:
            case P_BIT2:
            case P_BIT3:
            case P_BIT4:
            case P_BIT5:
            case P_BIT6:
            case P_BIT7:
                if (bus & IECBUS_DEVICE_READ_CLK) {
                    /* sender set CLK=1, signaling that the DATA line
                    represents a valid bit */
                    uint8_t bit = 1 << ((uint8_t)(iec->state - P_BIT0) / 2);
                    iec->byte = (iec->byte & ~bit)
                                | ((bus & IECBUS_DEVICE_READ_DATA) ? bit : 0);

                    /* go to associated P_BIT(n)w state, waiting for sender to
                       set CLK=0 */
                    iec->state++;
                }
                break;
            case P_BIT0w:
            case P_BIT1w:
            case P_BIT2w:
            case P_BIT3w:
            case P_BIT4w:
            case P_BIT5w:
            case P_BIT6w:
                if (!(bus & IECBUS_DEVICE_READ_CLK)) {
                    /* sender set CLK=0. go to P_BIT(n+1) state to receive
                       next bit */
                    iec->state++;
                }
                break;
            case P_BIT7w:
                if (!(bus & IECBUS_DEVICE_READ_CLK)) {
                    /* sender set CLK=0 and this was the last bit */
                    if (iec->flags & P_ATN) {
                        /* We are currently receiving under ATN.  Store first
                           two bytes received
                           (contain primary and secondary address) */
                        if (iec->primary == 0) {
                            iec->primary = iec->byte;
                        } else if (iec->secondary == 0) {
                            iec->secondary = iec->byte;
                        }

                        if (iec->primary != 0x3f && iec->primary != 0x5f
                            && (((unsigned int)iec->primary & 0x1f) != devnr)) {
                            /* This is NOT a UNLISTEN (0x3f) or UNTALK (0x5f)
                               command and the primary address is not ours =>
                               Don't acknowledge the frame and stop listening.
                               If all devices on the bus do this, the busmaster
                               knows that "Device not present" */
                            iec->state = P_DONE0;
                        } else {
                            /* Acknowledge frame by setting DATA=0 */
                            iecbus_device_write(devnr,
                                                (uint8_t)IECBUS_DEVICE_WRITE_CLK);

                            /* repeat from P_PRE2 (we know that CLK=0 so
                               no need to go to P_PRE1) */
                            iec->state = P_PRE2;
                        }
                    } else if (iec->flags & P_LISTENING) {
                        /* We are currently listening for data
                           => pass received byte on to the upper level */
                        set_st(iec->st[iec->secondary & 0x0f]);
                        serial_iec_bus_write(devnr, iec->secondary, iec->byte, set_st);
                        if (eoi_ricevuto[devnr]) {
                            realdevice_ultimo_byte(set_st);
                        }
                        eoi_ricevuto[devnr] = 0;
                        iec->st[iec->secondary & 0x0f] = get_st();

                        if (iec->st[iec->secondary & 0x0f] != 0) {
                            /* there was an error during iec_bus_write => stop
                               listening.  This will signal
                               an error condition to the sender */
                            iec->state = P_DONE0;
                        } else {
                            /* Acknowledge frame by setting DATA=0 */
                            iecbus_device_write(devnr,
                                                (uint8_t)IECBUS_DEVICE_WRITE_CLK);

                            /* repeat from P_PRE2 (we know that CLK=0 so no
                               need to go to P_PRE1) */
                            iec->state = P_PRE2;
                        }
                    }
                }
                break;
            case P_DONE0:
                /* we're just waiting for the busmaster to set ATN back to 1 */
                break;
        }
    } else if (iec->flags & P_TALKING) {
        /* we are in "talking" mode */
        switch (iec->state) {
            case P_PRE0:
                if (bus & IECBUS_DEVICE_READ_CLK) {
                    /* busmaster set CLK=1 (and before that should have set
                       DATA=0) we are getting ready for role reversal.
                       Set CLK=0, DATA=1 */
                    iecbus_device_write(devnr, (uint8_t)IECBUS_DEVICE_WRITE_DATA);
                    iec->state = P_PRE1;
                    iec->timeout = clk_value + (CLOCK)US2CYCLES(80);
                }
                break;
            case P_PRE1:
                if (clk_value >= iec->timeout) {
                    /* signal "ready-to-send" (CLK=1) */
                    iecbus_device_write(devnr, (uint8_t)(IECBUS_DEVICE_WRITE_CLK
                                                      | IECBUS_DEVICE_WRITE_DATA));
                    iec->state = P_READY;
                }
                /*
                 * This break used to be inside the if(), but since code further
                 * up has the break like this in a P_PRE1 case, I think this
                 * is the proper place. -- Compyx
                 */
                break;
            case P_READY:
                if (bus & IECBUS_DEVICE_READ_DATA) {
                    /* receiver signaled "ready-for-data" (DATA=1) */

                    set_st(iec->st[iec->secondary & 0x0f]);
                    iec->byte = serial_iec_bus_read(devnr, iec->secondary, set_st);
                    iec->st[iec->secondary & 0x0f] = get_st();

                    if (iec->st[iec->secondary & 0x0f] == 0) {
                        /* at least two bytes left to send.
                           Go on to send first bit. */
                        iec->state = P_BIT0;

                        /* no need to wait before sending the first bit */
                        iec->timeout = clk_value;
                    } else if (iec->st[iec->secondary & 0x0f] == 0x40) {
                        /* only this byte left to send => signal EOI by
                           keeping CLK=1 */
                        iec->state = P_EOI;
                    } else {
                        /* There was some kind of error, we have nothing to
                           send.  Just stop talking and wait for ATN.
                           (This will produce a "File not found" when
                           loading) */
                        iec->flags &= ~P_TALKING;
                    }
                }
                break;
            case P_EOI:
                if (!(bus & IECBUS_DEVICE_READ_DATA)) {
                    /* receiver set DATA=0, first part of acknowledging the
                        EOI */
                    iec->state = P_EOIw;
                }
                break;
            case P_EOIw:
                if (bus & IECBUS_DEVICE_READ_DATA) {
                    /* receiver set DATA=1, final part of acknowledging the EOI.
                       Go on to send first bit */
                    iec->state = P_BIT0;

                    /* no need to wait before sending the first bit */
                    iec->timeout = clk_value;
                }
                break;
            case P_BIT0:
            case P_BIT1:
            case P_BIT2:
            case P_BIT3:
            case P_BIT4:
            case P_BIT5:
            case P_BIT6:
            case P_BIT7:
                if (clk_value >= iec->timeout) {
                    /* 60us have passed since we set CLK=1 to signal "data
                       valid" for the previous bit.
                       Pull CLK=0 and put next bit out on DATA. */
                    int bit = 1 << ((iec->state - P_BIT0) / 2);
                    iecbus_device_write(devnr, (uint8_t)((iec->byte & bit)
                                                      ? IECBUS_DEVICE_WRITE_DATA : 0));

                    /* go to associated P_BIT(n)w state */
                    iec->timeout = clk_value + (CLOCK)US2CYCLES(60);
                    iec->state++;
                }
                break;
            case P_BIT0w:
            case P_BIT1w:
            case P_BIT2w:
            case P_BIT3w:
            case P_BIT4w:
            case P_BIT5w:
            case P_BIT6w:
            case P_BIT7w:
                if (clk_value >= iec->timeout) {
                    /* 60us have passed since we pulled CLK=0 and put the
                       current bit on DATA.
                       set CLK=1, keeping data as it is (this signals "data
                       valid" to the receiver) */
                    if (bus & IECBUS_DEVICE_READ_DATA) {
                        iecbus_device_write(devnr,
                                            (uint8_t)(IECBUS_DEVICE_WRITE_CLK
                                                   | IECBUS_DEVICE_WRITE_DATA));
                    } else {
                        iecbus_device_write(devnr,
                                            (uint8_t)(IECBUS_DEVICE_WRITE_CLK));
                    }

                    /* go to associated P_BIT(n+1) state to send the next bit.
                       If this was the final bit then next state is P_DONE0 */
                    iec->timeout = clk_value + (CLOCK)US2CYCLES(60);
                    iec->state++;
                }
                break;
            case P_DONE0:
                if (clk_value >= iec->timeout) {
                    /* 60us have passed since we set CLK=1 to signal "data
                       valid" for the final bit.
                       Pull CLK=0 and set DATA=1.
                       This prepares for the receiver acknowledgement. */
                    iecbus_device_write(devnr, (uint8_t)IECBUS_DEVICE_WRITE_DATA);
                    iec->timeout = clk_value + (CLOCK)US2CYCLES(1000);
                    iec->state = P_DONE1;
                }
                break;
            case P_DONE1:
                if (!(bus & IECBUS_DEVICE_READ_DATA)) {
                    /* Receiver set DATA=0, acknowledging the frame */
                    if (iec->st[iec->secondary & 0x0f] == 0x40) {
                        /* This was the last byte => stop talking.
                           This leaves us waiting for ATN. */
                        iec->flags &= ~P_TALKING;
                        iec->st[iec->secondary & 0x0f] = 0;

                        /* Release the CLOCK line to 1 */
                        iecbus_device_write(devnr,
                                            (uint8_t)(IECBUS_DEVICE_WRITE_CLK
                                                   | IECBUS_DEVICE_WRITE_DATA));
                    } else {
                        /* There is at least one more byte to send
                           Start over from P_PRE1 */
                        iec->timeout = clk_value;
                        iec->state = P_PRE1;
                    }
                } else if (clk_value >= iec->timeout) {
                    /* We didn't receive an acknowledgement within 1ms.
                       Set CLOCK=0 and after 100us back to CLOCK=1 */
                    iecbus_device_write(devnr, (uint8_t)(IECBUS_DEVICE_WRITE_CLK
                                                      | IECBUS_DEVICE_WRITE_DATA));
                    iec->timeout = clk_value + (CLOCK)US2CYCLES(100);
                    iec->state = P_FRAMEERR0;
                }
                break;
            case P_FRAMEERR0:
                if (clk_value >= iec->timeout) {
                    /* finished 1-0-1 sequence of CLOCK signal to acknowledge
                       the frame-error.  Now wait for sender to set DATA=0 so
                       we can continue. */
                    iecbus_device_write(devnr, (uint8_t)IECBUS_DEVICE_WRITE_DATA);
                    iec->state = P_FRAMEERR1;
                }
                break;
            case P_FRAMEERR1:
                if (!(bus & IECBUS_DEVICE_READ_DATA)) {
                    /* sender set DATA=0, we can retry to send the byte */
                    iec->timeout = clk_value;
                    iec->state = P_PRE1;
                }
                break;
        }
    }
}

/* ------------------------------------------------------------------------- */


static int m65_xum_quanti = 0;

int bmc_m65_xum_quanti(void)
{
    return m65_xum_quanti;
}

int bmc_m65_xum_acceso(int unita)
{
    return (unita >= 8 && unita <= 11) ? serial_iec_device_state[unita].enabled : 0;
}


void bmc_m65_xum_giro(int64_t ora)
{
    static int dentro = 0;
    unsigned int i;

    if (m65_xum_quanti == 0 || dentro) {
        return;
    }
    dentro = 1;
    for (i = 8; i <= 11; i++) {
        if (serial_iec_device_state[i].enabled) {
            serial_iec_device_exec_main(i, ora);
        }
    }
    dentro = 0;
}



void bmc_m65_xum_reset(void)
{
    if (m65_xum_quanti == 0) {
        return;
    }
    realdevice_reset();
    serial_iec_device_reset();
}



int bmc_m65_xum_metti(int unita, int acceso)
{
    if (unita < 8 || unita > 11) {
        return -1;
    }
    if (acceso) {
        if (serial_iec_device_state[unita].enabled) {
            return 0;
        }
        if (realdevice_enable() != 0) {
            return -1;
        }
        serial_iec_device_enable((unsigned int)unita);
        iecbus_device_write((unsigned int)unita, (uint8_t)(IECBUS_DEVICE_WRITE_CLK | IECBUS_DEVICE_WRITE_DATA));
        m65_xum_quanti++;
        if (unita >= 10) {
            bmc_m65_iec_zitto(unita, 1);
        }
        printf("[M65] XUM: unita' %d sul drive vero (XUM1541)\n", unita);
        return 0;
    }
    if (!serial_iec_device_state[unita].enabled) {
        return 0;
    }
    serial_iec_device_disable((unsigned int)unita);
    bmc_m65_iec_xum_togli(unita);
    m65_xum_quanti--;
    realdevice_disable();
    if (unita >= 10) {
        bmc_m65_iec_zitto(unita, 0);
    }
    printf("[M65] XUM: unita' %d di nuovo emulata\n", unita);
    return 0;
}





int bmc_m65_xum_adattatore(int acceso)
{
    static int aperto_405 = 0;

    if (acceso) {
        if (aperto_405) {
            return 0;
        }
        if (realdevice_enable() != 0) {
            return -1;
        }
        aperto_405 = 1;
        return 0;
    }
    if (aperto_405) {
        aperto_405 = 0;
        realdevice_disable();
    }
    return 0;
}
