/*
 * printer.c - Common printer interface.
 *
 * Written by
 *  Andreas Boose <viceteam@t-online.de>
 *
 * This file is part of VICE, the Versatile Commodore Emulator.
 * See README for copyright notice.
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA
 *  02111-1307  USA.
 *
 */

#include "vice.h"

#include "driver-select.h"
#include "drv-ascii.h"
#include "drv-mps803.h"
#include "drv-nl10.h"
#include "drv-1520.h"
#include "drv-raw.h"
#include "interface-serial.h"
#include "interface-userport.h"
#include "log.h"
#include "machine-printer.h"
#include "output-graphics.h"
#include "output-select.h"
#include "output-text.h"
#include "printer.h"


#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "archdep.h"
#include "archdep_mkdir.h"
#include "lib.h"
#include "machine.h"
#include "resources.h"
#include "sysfile.h"
#include "types.h"
#include "util.h"

/* #define DEBUG_PRINTER */

#ifdef DEBUG_PRINTER
#define DBG(x) log_printf  x
#else
#define DBG(x)
#endif

int printer_resources_init(void)
{
    DBG(("printer_resources_init"));
    if (output_graphics_init_resources() < 0
        || output_text_init_resources() < 0
        || output_select_init_resources() < 0
        || drv_ascii_init_resources() < 0
        || drv_mps803_init_resources() < 0
        || drv_nl10_init_resources() < 0
        || drv_1520_init_resources() < 0
        || drv_raw_init_resources() < 0
        || driver_select_init_resources() < 0
        || machine_printer_resources_init() < 0) {
        DBG(("printer_resources_init (failed)"));
        return -1;
    }
    DBG(("printer_resources_init (OK)"));
    return 0;
}

int printer_userport_resources_init(void)
{
    DBG(("printer_userport_resources_init"));
    if (output_select_userport_init_resources() < 0
        || driver_select_userport_init_resources() < 0) {
        DBG(("printer_userport_resources_init (failed)"));
        return -1;
    }
    DBG(("printer_userport_resources_init (ok)"));
    return 0;
}

void printer_resources_shutdown(void)
{
    output_text_shutdown_resources();
}

int printer_cmdline_options_init(void)
{
    DBG(("printer_cmdline_options_init"));
    if (output_text_init_cmdline_options() < 0
        || output_select_init_cmdline_options() < 0
        || driver_select_init_cmdline_options() < 0
        || machine_printer_cmdline_options_init() < 0) {
        return -1;
    }
    return 0;
}

int printer_userport_cmdline_options_init(void)
{
    DBG(("printer_userport_cmdline_options_init"));
    if (driver_select_userport_init_cmdline_options() < 0
        || output_select_userport_init_cmdline_options() < 0) {
        return -1;
    }
    return 0;
}

void printer_init(void)
{
    DBG(("printer_init"));
    output_graphics_init();
    drv_ascii_init();
    drv_mps803_init();
    drv_nl10_init();
    drv_1520_init();
    drv_raw_init();
    driver_select_init();
    machine_printer_init();
    DBG(("printer_init (done)"));
}

void printer_reset(void)
{
    drv_nl10_reset();
    drv_mps803_reset();
}




#define STAMPE "/prints"

extern unsigned long bmc_stampante_byte;
extern int output_text_sulla_scheda(void);
extern int output_graphics_sulla_scheda(void);
extern const char *output_graphics_foglio(unsigned int prnr);
extern int serial_trappole_vanno(void);
extern int traps_kernal_diverso(void);
extern int scpucart_active __attribute__((weak));
extern void ui_error(const char *format, ...);

static const struct {
    const char *drv;
    const char *nome;
    const char *lettere;
    int misura;
    const char *fine;
} stampanti[] = {
    { "ascii", "Text file", NULL, 0, ".txt" },
    { "mps801", "Commodore MPS-801", MPS801_ROM_NAME, MPS801_ROM_SIZE, NULL },
    { "mps802", "Commodore MPS-802", MPS802_ROM_NAME, MPS802_ROM_SIZE, NULL },
    { "mps803", "Commodore MPS-803", MPS803_ROM_NAME, MPS803_ROM_SIZE, NULL },
    { "nl10", "Star NL-10", NL10_ROM_NAME, NL10_ROM_SIZE, NULL },
    { "2022", "Commodore 2022", C2022_ROM_NAME, C2022_ROM_SIZE, NULL },
    { "4023", "Commodore 4023", C4023_ROM_NAME, C4023_ROM_SIZE, NULL },
    { "8023", "Commodore 8023", C8023_ROM_NAME, C8023_ROM_SIZE, NULL },
    { "raw", "Raw data file", NULL, 0, ".prn" }
};
#define STAMPANTI ((int)(sizeof(stampanti) / sizeof(stampanti[0])))


void printer_cartella(const char *file)
{
    char dir[300];
    char *p;

    if (strncasecmp(file, STAMPE "/", sizeof(STAMPE)) != 0 || strlen(file) >= sizeof(dir)) {
        return;
    }
    strcpy(dir, file);

    for (p = dir + 1; (p = strchr(p, '/')) != NULL; p++) {
        *p = 0;
        archdep_mkdir(dir, 0777);
        *p = '/';
    }
}


static int stampante_n(int quale)
{
    int i;

    for (i = 0; i < STAMPANTI; i++) {
        if (driver_select_is_printer(stampanti[i].drv)
            && (machine_class == VICE_MACHINE_PET ? driver_select_has_ieee488_bus(stampanti[i].drv) : driver_select_has_iec_bus(stampanti[i].drv))
            && quale-- == 0) {
            return i;
        }
    }
    return -1;
}

const char *emux_stampante_modello(int quale)
{
    int i = quale >= 0 ? stampante_n(quale) : -1;

    return i >= 0 ? stampanti[i].nome : NULL;
}


int emux_stampante_quale(const char *drv)
{
    int i, t;

    for (i = 0; (t = stampante_n(i)) >= 0; i++) {
        if (strcmp(stampanti[t].drv, drv) == 0) {
            return i;
        }
    }
    return 0;
}


void emux_stampante_stato(int *accesa, int *modello, char *file, size_t quanto)
{
    const char *drv = NULL, *dove = NULL;
    size_t n, f;
    int t;

    *accesa = 0;
    *modello = 0;
    resources_get_int("Printer4", accesa);
    resources_get_string("Printer4Driver", &drv);
    resources_get_string("PrinterTextDevice1", &dove);
    snprintf(file, quanto, "print");
    if (dove == NULL || dove[0] == 0 || strcmp(dove, ARCHDEP_PRINTER_DEFAULT_DEV1) == 0) {
        if (!*accesa) {
            return;
        }
    } else {
        snprintf(file, quanto, "%s", strncasecmp(dove, STAMPE "/", sizeof(STAMPE)) == 0 ? dove + sizeof(STAMPE) : dove);
    }
    *modello = emux_stampante_quale(drv != NULL ? drv : "");
    t = stampante_n(*modello);
    n = strlen(file);
    f = t >= 0 && stampanti[t].fine != NULL ? strlen(stampanti[t].fine) : 0;
    if (f > 0 && n > f && strcasecmp(file + n - f, stampanti[t].fine) == 0) {
        file[n - f] = 0;
    }
}




static void stampante_sul_bus(void)
{
    int accesa = 0, trappole = 0, bus = 0, vanno;
    const char *dove = NULL, *uscita = NULL;

    resources_get_int("Printer4", &accesa);
    if (!accesa) {
        return;
    }
    if (resources_get_string("PrinterTextDevice1", &dove) >= 0 && (dove == NULL || strcmp(dove, ARCHDEP_PRINTER_DEFAULT_DEV1) == 0)) {

        resources_get_string("Printer4Output", &uscita);
        resources_set_string("PrinterTextDevice1", uscita != NULL && strcmp(uscita, "text") == 0 ? STAMPE "/print.txt" : STAMPE "/print");
    }


    if (&scpucart_active != NULL && scpucart_active) {
        vanno = traps_kernal_diverso() == 0;
    } else {
        vanno = machine_class == VICE_MACHINE_VIC20 || (machine_class != VICE_MACHINE_PET && serial_trappole_vanno());
    }
    resources_get_int("TrapDevice4", &trappole);
    resources_get_int("BusDevice4", &bus);
    if (trappole != vanno && machine_class != VICE_MACHINE_PET) {
        resources_set_int("TrapDevice4", vanno);
    }
    if (bus == vanno) {
        resources_set_int("BusDevice4", !vanno);
    }
}




static int non_salvata = 0;
static int da_dire = 0;

int emux_stampante_sulla_scheda(int subito)
{
    static unsigned long scritti = 0, visti = 0;
    static int ferma = 0;
    int esito, nuovi;

    if (!subito) {
        stampante_sul_bus();
        if (da_dire) {
            da_dire = 0;
            ui_error("The print was not saved: is the card full?");
        }
    }
    nuovi = bmc_stampante_byte != scritti;
    if (!nuovi && !(subito && non_salvata)) {
        return 0;
    }
    if (!subito) {
        if (bmc_stampante_byte != visti) {
            visti = bmc_stampante_byte;
            ferma = 0;
            return 0;
        }
        if (++ferma < 3) {
            return 0;
        }
    }
    scritti = bmc_stampante_byte;
    esito = output_text_sulla_scheda();
    if (output_graphics_sulla_scheda() < 0) {
        esito = -1;
    }
    if (esito < 0) {
        non_salvata = 1;
        log_error(LOG_DEFAULT, "Printer: the print was not saved.");
        if (!subito) {
            ui_error("The print was not saved: is the card full?");
        } else if (nuovi) {
            da_dire = 1;
        }
    } else if (nuovi) {
        non_salvata = 0;
    }
    return esito;
}


int emux_stampante_foglio(char *file, size_t quanto)
{
    const char *foglio = output_graphics_foglio(0), *uscita = NULL, *dove = NULL;

    file[0] = 0;
    if (foglio != NULL) {
        snprintf(file, quanto, "%s.bmp", foglio);
        driver_select_formfeed(0);

        da_dire = 0;
        non_salvata = output_graphics_sulla_scheda() < 0;
        return non_salvata ? -1 : 1;
    }
    emux_stampante_sulla_scheda(1);
    if (resources_get_string("Printer4Output", &uscita) >= 0 && uscita != NULL && strcmp(uscita, "text") == 0) {
        if (non_salvata) {
            da_dire = 0;
            return -1;
        }
        if (resources_get_string("PrinterTextDevice1", &dove) >= 0 && dove != NULL && util_file_exists(dove)) {
            snprintf(file, quanto, "%s", dove);
            return 2;
        }
    }
    return 0;
}


static int lettere_intere(int t)
{
    uint8_t *prova = lib_malloc(stampanti[t].misura);
    int letti = sysfile_load(stampanti[t].lettere, "PRINTER", prova, stampanti[t].misura, stampanti[t].misura);

    lib_free(prova);
    return letti >= 0;
}


int emux_stampante_imposta(int accesa, int modello, const char *file, char *manca, size_t quanto)
{
    char dove[300];
    int t = stampante_n(modello), n;
    const char *p;

    manca[0] = 0;
    if (t < 0) {
        return -3;
    }
    if (file == NULL || file[0] == 0) {
        file = "print";
    }
    for (p = file; *p != 0; p++) {
        if ((unsigned char)*p < 32 || strchr("\\:*?\"<>|", *p) != NULL) {
            return -1;
        }
    }
    n = (int)strlen(file);
    if (file[n - 1] == '/' || file[n - 1] == '.' || file[n - 1] == ' ' || n > 200) {
        return -1;
    }
    if (stampanti[t].fine == NULL && n > 4 && strcasecmp(file + n - 4, ".txt") == 0) {
        n -= 4;
    }
    if (accesa && stampanti[t].lettere != NULL && !lettere_intere(t)) {
        snprintf(manca, quanto, "%s", stampanti[t].lettere);
        return -2;
    }
    p = stampanti[t].fine != NULL ? stampanti[t].fine : "";
    if (strlen(p) > 0 && (size_t)n > strlen(p) && strcasecmp(file + n - strlen(p), p) == 0) {
        p = "";
    }
    snprintf(dove, sizeof(dove), "%s%.*s%s", file[0] == '/' ? "" : STAMPE "/", n, file, p);

    driver_select_formfeed(0);
    emux_stampante_sulla_scheda(1);
    if (output_graphics_sulla_scheda() < 0) {
        da_dire = 1;
    }
    non_salvata = 0;
    drv_mps803_reset();
    resources_set_int("Printer4", 0);
    if (resources_set_string("PrinterTextDevice1", dove) < 0 || resources_set_int("Printer4TextDevice", 0) < 0
        || resources_set_string("Printer4Output", stampanti[t].fine != NULL ? "text" : "graphics") < 0
        || resources_set_string("Printer4Driver", stampanti[t].drv) < 0) {
        return -3;
    }
    if (!accesa) {
        resources_set_int("TrapDevice4", 0);
        resources_set_int("BusDevice4", 0);
        return 0;
    }
    if (resources_set_int("Printer4", 1) < 0) {
        return -3;
    }
    stampante_sul_bus();
    return 0;
}

void printer_shutdown(void)
{
    int n;
    driver_select_shutdown();
    /*
     * This shuts down the serial port, which may close some lingering
     * secondary addresses on the printers, which may produce some final
     * (graphics) output.
     */
    machine_printer_shutdown();
    /* send a formfeed to all drivers */
    for (n = 0; n < NUM_OUTPUT_SELECT; n++) {
        driver_select_formfeed(n);
    }
    /*
     * So really shutting them down should be done after that.
     */
    drv_mps803_shutdown();
    drv_nl10_shutdown();
    drv_1520_shutdown();
    output_graphics_shutdown();
    output_select_shutdown();
}

/** \brief  Send formfeed to printer
 *
 * \param[in]   prnr    device index (0-2: 4-6, 3: userport)
 */
void printer_formfeed(unsigned int prnr)
{
    DBG(("printer_formfeed:%u", prnr));
    driver_select_formfeed(prnr);
}
