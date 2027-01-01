/*
 * opencbm_settori1581.h - the sectors of a real 1581 on the XUM1541, with a
 * fast loader in the drive.
 *
 * The drive code is made of turboread1581, turbowrite1581 and s2-1581 of
 * OpenCBM (libimgcopy and libcbmcopy): Copyright 1999 Michael Klein, 2008
 * Spiro Trikaliotis; GPL version 2 or later.
 */
























#include "opencbm_settori1581_blob.h"

#define SETT_ORG            0x0500u
#define SETT_FIRMA_N        2u
#define SETT_SCADENZA_US    (8u * 1000u * 1000u)
#define SETT_RETE_US        (8u * 1000u * 1000u)
#define SETT_RITORNO_US     (2600u * 1000u)
#define SETT_ALTRO_US       (10u * 1000u * 1000u)
#define SETT_CHIEDI_US      (4u * 1000u * 1000u)

static struct {
    int aperta;
    int dentro;
    int scritto;
    int in_ram;
    int messo;
    int cambiato;
    int detto;
    unsigned char dev;
    unsigned long ultimo;
    unsigned long fuori_fino_a;
    unsigned long altro_fino_a;
    unsigned char pacco[2 + 512];
} sett;



static unsigned long sett_n[9];
enum { SETT_LETTI, SETT_SCRITTI, SETT_ERRORI, SETT_APERTE, SETT_CARICATE, SETT_ROTTE, SETT_US, SETT_US_TUTTI, SETT_FORMATTATE };



static void sett_segna(int acceso, int adesso)
{
    if (adesso || (acceso && !sett.detto)) {
        sett.cambiato = 1;
    }
    sett.detto = acceso;
}



static int sett_domanda(void)
{
    static const unsigned char chiedi[2] = {0, 1};
    unsigned char b = 0;

    if (xum_write(XUM1541_S2, chiedi, 2) != 2 || xum_read(XUM1541_S2, &b, 1) != 1) {
        return -1;
    }
    sett_segna((b >> 1) & 1, b & 1);
    return 0;
}


static void sett_fine(const char *perche)
{
    static const unsigned char basta[2] = {0, 0};
    unsigned long prima;
    int andata;

    prima = xum_via_libera(SETT_SCADENZA_US);

    andata = sett_domanda() == 0 && xum_write(XUM1541_S2, basta, 2) == 2;
    sett.aperta = 0;
    s2_esci();
    if (!andata) {
        sett.in_ram = 0;
        sett.fuori_fino_a = circle_get_ticks() + SETT_RITORNO_US;
    } else if (sett.scritto) {

        turbo_comando(sett.dev, (const unsigned char *)"I0", 2);
        sett.in_ram = 0;
    }
    sett.scritto = 0;
    xum_riga("SETTORI: sessione chiusa (%s)%s", perche, andata ? "" : ", il drive torna al DOS da solo");
    xum_via_libera_fine(prima);
}


static void sett_rotta(const char *perche)
{
    unsigned long prima = xum_via_libera(SETT_SCADENZA_US);

    sett_n[SETT_ROTTE]++;
    xum_riga("SETTORI: %s, lascio il bus", perche);
    xum_diag("settori: il 1581 non ha risposto a meta' (unita')", sett.dev, 0, 0);
    sett.aperta = 0;
    sett.in_ram = 0;
    sett.scritto = 0;
    s2_esci();
    sett.fuori_fino_a = circle_get_ticks() + SETT_RITORNO_US;
    xum_via_libera_fine(prima);
}



static void sett_per_altri(void)
{
    if (sett.dentro) {
        return;
    }
    sett.dentro = 1;
    if (sett.aperta) {
        sett_fine("il bus serve ad altro");
    }
    sett.dentro = 0;
    sett.in_ram = 0;
    sett.detto = 0;
    if (sett.fuori_fino_a != 0) {
        long manca = (long)(sett.fuori_fino_a - circle_get_ticks());

        sett.fuori_fino_a = 0;
        if (manca > 0 && manca <= (long)SETT_RITORNO_US) {
            circle_sleep(manca);
        }
    }
}

void raspi_opencbm_sett_chiudi(void)
{
    int zitto;

    if (!sett.aperta) {
        return;
    }
    zitto = auto_da_parte();
    sett.dentro = 1;
    sett_fine("fine del lavoro");
    sett.dentro = 0;
    auto_rimetti(zitto);
}


static int sett_battito(void)
{
    if (!sett.aperta) {
        return 0;
    }
    if (circle_get_ticks() - sett.ultimo > SETT_RETE_US) {
        raspi_opencbm_sett_chiudi();
    }
    return 1;
}


static int sett_firma(unsigned char dev)
{
    unsigned char b[SETT_FIRMA_N];

    return drive_memoria(dev, SETT_ORG + (unsigned int)sizeof(settori_1581) - SETT_FIRMA_N, b, SETT_FIRMA_N) == 0
        && memcmp(b, settori_1581 + sizeof(settori_1581) - SETT_FIRMA_N, SETT_FIRMA_N) == 0;
}

static int sett_apri_dentro(unsigned char dev)
{
    if (sett.in_ram && sett.dev == dev && sett_firma(dev)) {
        turbo_traccia("settori: il programma e' ancora nel drive");
    } else {
        int c;

        sett.in_ram = 0;
        if (drive_chi_sei(dev) != DRIVE_1581) {
            return -3;
        }

        c = altro_sul_bus(dev);
        if (c != 0) {
            sett.altro_fino_a = circle_get_ticks() + SETT_ALTRO_US;
            return -4;
        }
        if (turbo_carica(dev, SETT_ORG, settori_1581, (unsigned int)sizeof(settori_1581))) {
            return -3;
        }
        sett_n[SETT_CARICATE]++;
        if (sett.dev != dev) {
            sett.cambiato = 0;
            sett.detto = 0;
        }
        sett.dev = dev;
        sett.in_ram = 1;
        sett.messo = 1;
    }
    if (turbo_comando(dev, (const unsigned char *)"U4:", 3)) {
        sett.in_ram = 0;
        return -3;
    }
    if (s2_avvia()) {
        sett_rotta("il drive non ha preso il bus dopo l'U4");
        return -4;
    }
    sett.aperta = 1;
    sett.scritto = 0;
    sett.ultimo = circle_get_ticks();
    bus_a_riposo = 0;
    sett_n[SETT_APERTE]++;
    if (sett_domanda()) {
        sett_rotta("nessuna risposta sul dischetto");
        return -4;
    }
    xum_riga("SETTORI: unita' %d, sessione aperta", dev);
    return 0;
}




int raspi_opencbm_sett_apri(int unita)
{
    int zitto, esito;

    if (sett.aperta && sett.dev == unita) {
        return 0;
    }
    if (unita < 4 || unita > 15) {
        return -3;
    }
    if (!raspi_opencbm_available() || !xum_open) {
        return -1;
    }
    raspi_opencbm_sett_chiudi();
    if (dir_dev >= 0 || sess.aperta || auto_in_corso || scolo_attivo || !bus_a_riposo) {
        return -2;
    }
    if (sett.altro_fino_a != 0) {
        if ((long)(circle_get_ticks() - sett.altro_fino_a) < 0) {
            return -4;
        }
        sett.altro_fino_a = 0;
    }
    if (sett.fuori_fino_a != 0) {
        sett_per_altri();
    }
    sett.dentro = 1;
    if (!xum_pronto()) {


        sett.dentro = 0;
        return -2;
    }
    zitto = auto_da_parte();
    turbo_scadenza_metti(SETT_SCADENZA_US);
    esito = sett_apri_dentro((unsigned char)unita);
    if (esito != 0 && !bus_a_riposo) {
        dir_rimetti_il_bus();
    }
    sett.dentro = 0;
    turbo_scadenza_togli();
    auto_rimetti(zitto);
    return esito;
}




int raspi_opencbm_sett_vai(int che, int traccia, int settore, unsigned char *buf)
{
    unsigned char stato = 0xff;
    unsigned long t0 = circle_get_ticks();
    int n, esito = 0;

    if (che == 2) {
        settore = 0;
    }
    if (!sett.aperta || traccia < 1 || traccia > 80 || settore < 0 || settore > 38 || (settore & 1) != 0) {
        return 99;
    }
    sett.dentro = 1;
    turbo_scadenza_metti(SETT_SCADENZA_US);
    sett.pacco[0] = (unsigned char)(traccia | (che == 1 ? 0x80 : 0));
    sett.pacco[1] = (unsigned char)(che == 2 ? 0xff : settore);
    n = 2;
    if (che == 1) {
        memcpy(sett.pacco + 2, buf, 512);
        n += 512;
    }
    if (che != 0) {
        sett.scritto = 1;
    }

    if (xum_write(XUM1541_S2, sett.pacco, (unsigned int)n) != n || xum_read(XUM1541_S2, &stato, 1) != 1) {
        sett_rotta("nessuna risposta a un settore");
        esito = 99;
    } else if (stato != 0) {

        esito = stato == 15 ? 74 : (stato < 2 || stato > 11 ? 27 : stato + 18);
        sett_n[SETT_ERRORI]++;
    } else if (che == 0 && xum_read(XUM1541_S2, buf, 512) != 512) {
        sett_rotta("i 512 byte non sono arrivati");
        esito = 99;
    } else {
        sett_n[che == 0 ? SETT_LETTI : che == 1 ? SETT_SCRITTI : SETT_FORMATTATE]++;
        sett.detto = 0;
    }
    sett.ultimo = circle_get_ticks();
    if (che != 2) {
        sett_n[SETT_US] = sett.ultimo - t0;
        sett_n[SETT_US_TUTTI] += sett_n[SETT_US];
    }
    turbo_scadenza_togli();
    sett.dentro = 0;
    return esito;
}










int raspi_opencbm_sett_cambiato(int unita)
{
    unsigned char b = 0;
    int zitto, esito = -1;

    if (unita < 4 || unita > 15 || !raspi_opencbm_available() || !xum_open) {
        return -1;
    }
    if (sett.dev != unita) {
        raspi_opencbm_sett_chiudi();
        sett.dev = (unsigned char)unita;
        sett.in_ram = sett.messo = sett.cambiato = sett.detto = 0;
    }
    if (sett.aperta) {
        sett.dentro = 1;
        turbo_scadenza_metti(SETT_CHIEDI_US);
        esito = sett_domanda();
        if (esito) {
            sett_rotta("nessuna risposta sul dischetto");
        }
        turbo_scadenza_togli();
        sett.dentro = 0;
    }
    if (esito) {
        if (dir_dev >= 0 || sess.aperta || auto_in_corso || scolo_attivo || !bus_a_riposo) {
            return -1;
        }
        if (sett.fuori_fino_a != 0) {
            sett_per_altri();
        }
        sett.dentro = 1;
        if (!xum_pronto()) {
            sett.dentro = 0;
            return -1;
        }
        zitto = auto_da_parte();
        turbo_scadenza_metti(SETT_CHIEDI_US);
        if (drive_memoria((unsigned char)unita, 0x4000u, &b, 1) == 0) {
            esito = 0;
            sett_segna(!(b & 0x80), 0);
            if (sett.messo && !sett_firma((unsigned char)unita)) {
                sett.messo = 0;
                sett.in_ram = 0;
                sett.cambiato = 1;
            }
        }
        if (!bus_a_riposo) {
            dir_rimetti_il_bus();
        }
        sett.dentro = 0;
        turbo_scadenza_togli();
        auto_rimetti(zitto);
        if (esito) {
            return -1;
        }
    }
    if (!sett.cambiato) {
        return 0;
    }
    sett.cambiato = 0;
    xum_riga("SETTORI: unita' %d, il dischetto e' cambiato", unita);
    return 1;
}

int raspi_opencbm_sett_aperta(void)
{
    return sett.aperta;
}


unsigned long raspi_opencbm_sett_silenzio_ms(void)
{
    return sett.aperta ? (circle_get_ticks() - sett.ultimo) / 1000u : 0;
}

int raspi_opencbm_sett_conti(unsigned long *v, int n)
{
    int k;

    for (k = 0; k < n && k < (int)(sizeof(sett_n) / sizeof(sett_n[0])); k++) {
        v[k] = sett_n[k];
    }
    return k;
}
