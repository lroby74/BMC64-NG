/*
 * output-graphics.c - Output a graphics file.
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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lib.h"
#include "log.h"
#include "cmdline.h"
#include "gfxoutput.h"
#include "output-select.h"
#include "output-graphics.h"
#include "output.h"
#include "palette.h"
#include "resources.h"
#include "screenshot.h"
#include "types.h"
#include "util.h"

/* #define DEBUG_PRINTER */

#ifdef DEBUG_PRINTER
#define DBG(x) log_printf  x
#else
#define DBG(x)
#endif

struct output_gfx_s {
    gfxoutputdrv_t *gfxoutputdrv;
    screenshot_t screenshot;
    uint8_t *line;
    char *filename;
    unsigned int isopen;
    unsigned int line_pos;
    unsigned int line_no;
    uint8_t *pagina;
    int da_scrivere;
    unsigned int righe;
};
typedef struct output_gfx_s output_gfx_t;

static output_gfx_t output_gfx[NUM_OUTPUT_SELECT];

static unsigned int current_prnr;


static int pagina_persa = 0;

/* ------------------------------------------------------------------------- */

/*
 * The palette colour order is black, white, blue, green, red.
 * The black and white printers only have the former two.
 */
static uint8_t output_pixel_to_palette_index(uint8_t pix)
{
    switch (pix) {
        case OUTPUT_PIXEL_BLACK:
            return 0;
        case OUTPUT_PIXEL_WHITE:
        default:
            return 1;
        case OUTPUT_PIXEL_BLUE:
            return 2;
        case OUTPUT_PIXEL_GREEN:
            return 3;
        case OUTPUT_PIXEL_RED:
            return 4;
    }
}

static void output_graphics_line_data(screenshot_t *screenshot, uint8_t *data,
                                      unsigned int line, unsigned int mode)
{
    unsigned int i;
    uint8_t *line_base;
    unsigned int color;

    line_base = output_gfx[current_prnr].line;

    switch (mode) {
        case SCREENSHOT_MODE_PALETTE:
            for (i = 0; i < screenshot->width; i++) {
                data[i] = output_pixel_to_palette_index(line_base[i]);
            }
            break;
        case SCREENSHOT_MODE_RGB32:
            for (i = 0; i < screenshot->width; i++) {
                color = output_pixel_to_palette_index(line_base[i]);
                data[i * 4] = screenshot->palette->entries[color].red;
                data[i * 4 + 1] = screenshot->palette->entries[color].green;
                data[i * 4 + 2] = screenshot->palette->entries[color].blue;
                data[i * 4 + 3] = 0;
            }
            break;
        case SCREENSHOT_MODE_RGB24:
            for (i = 0; i < screenshot->width; i++) {
                color = output_pixel_to_palette_index(line_base[i]);
                data[i * 3] = screenshot->palette->entries[color].red;
                data[i * 3 + 1] = screenshot->palette->entries[color].green;
                data[i * 3 + 2] = screenshot->palette->entries[color].blue;
            }
            break;
        default:
            log_error(LOG_DEFAULT, "Invalid mode %u.", mode);
    }
}

/* ------------------------------------------------------------------------- */

/* when creating a filename for a new file, check if that file already exists,
   and if yes, skip that file and try the next one */
static int advance_outfile_name(unsigned int prnr)
{
    output_gfx_t *o = &(output_gfx[prnr]);
    int i;
    char *testname = util_concat(o->filename, ".", o->gfxoutputdrv->default_extension, NULL);

    while (util_file_exists(testname)) {
        /* increase page count in filename */
        i = (int)strlen(o->filename);
        o->filename[i - 1]++;
        if (o->filename[i - 1] > '9') {
            o->filename[i - 1] = '0';
            o->filename[i - 2]++;
            if (o->filename[i - 2] > '9') {
                o->filename[i - 2] = '0';
                o->filename[i - 3]++;
                if (o->filename[i - 3] > '9') {
                    o->filename[i - 3] = '0';
                    lib_free(testname);
                    return -1;
                }
            }
        }
        lib_free(testname);
        testname = util_concat(o->filename, ".", o->gfxoutputdrv->default_extension, NULL);
    }
    lib_free(testname);
    return 0;
}





extern void printer_cartella(const char *file);

static int scrivi_pagina(unsigned int prnr)
{
    output_gfx_t *o = &(output_gfx[prnr]);
    uint8_t *riga = o->line;
    unsigned int i;
    int esito = 0;

    o->da_scrivere = 0;
    printer_cartella(o->filename);
    if ((o->gfxoutputdrv->open)(&o->screenshot, o->filename) < 0) {
        log_error(LOG_DEFAULT, "Printer: cannot open `%s'.", o->filename);
        o->da_scrivere = 1;
        pagina_persa = 1;
        return -1;
    }
    current_prnr = prnr;
    for (i = 0; i < o->screenshot.height; i++) {
        o->line = o->pagina + (size_t)i * o->screenshot.width;
        if ((o->gfxoutputdrv->write)(&o->screenshot) < 0) {
            esito = -1;
        }
    }
    o->line = riga;
    if ((o->gfxoutputdrv->close)(&o->screenshot) < 0) {
        esito = -1;
    }
    if (esito < 0) {
        log_error(LOG_DEFAULT, "Printer: cannot write `%s'.", o->filename);
        o->da_scrivere = 1;
        pagina_persa = 1;
    }
    return esito;
}


static void riga_sul_foglio(output_gfx_t *o)
{
    memcpy(o->pagina + (size_t)o->line_no * o->screenshot.width, o->line, o->screenshot.width);
    memset(o->line, OUTPUT_PIXEL_WHITE, o->screenshot.width);
    o->line_pos = 0;
    o->line_no++;
    o->da_scrivere = 1;
}

static int pagina_finita(unsigned int prnr)
{
    output_gfx[prnr].isopen = 0;
    return scrivi_pagina(prnr);
}


int output_graphics_sulla_scheda(void)
{
    unsigned int i;
    int esito = 0;

    for (i = 0; i < NUM_OUTPUT_SELECT; i++) {
        if (output_gfx[i].isopen && output_gfx[i].da_scrivere && scrivi_pagina(i) < 0) {
            esito = -1;
        }
    }
    if (pagina_persa) {
        pagina_persa = 0;
        esito = -1;
    }
    return esito;
}


const char *output_graphics_foglio(unsigned int prnr)
{
    return output_gfx[prnr].isopen ? output_gfx[prnr].filename : NULL;
}




extern int bmc_stampante_aperta(unsigned int prnr);

static unsigned int foglio_intero(const output_gfx_t *o)
{
    return o->screenshot.dpi_y == 72 && o->righe < 792 ? 792 : o->righe;
}

static int output_graphics_open(unsigned int prnr,
                                output_parameter_t *output_parameter)
{
    const char *filename;
    int device = 0;
    output_gfx[prnr].gfxoutputdrv = gfxoutput_get_driver("BMP");

    if (output_gfx[prnr].gfxoutputdrv == NULL) {
        return -1;
    }

    if (output_gfx[prnr].isopen) {
        if (output_gfx[prnr].screenshot.width == output_parameter->maxcol && output_gfx[prnr].righe == output_parameter->maxrow) {
            return 0;
        }
        pagina_finita(prnr);
    }

    switch (prnr) {
        case 0:
            resources_get_int("Printer4TextDevice", &device);
            break;
        case 1:
            resources_get_int("Printer5TextDevice", &device);
            break;
        case 2:
            resources_get_int("PrinterUserportTextDevice", &device);
            break;
    }

    resources_get_string_sprintf("PrinterTextDevice%d", &filename, device + 1);

    if (filename == NULL) {
        filename = "prngfx";
    }

    if (output_gfx[prnr].filename != NULL) {
        lib_free(output_gfx[prnr].filename);
    }

    /* add 000 after the filename */
    output_gfx[prnr].filename = util_concat(filename, "000", NULL);
    if (advance_outfile_name(prnr) < 0) {
        pagina_persa = 1;
        return -1;
    }

    output_gfx[prnr].screenshot.width = output_parameter->maxcol;
    output_gfx[prnr].screenshot.height = output_parameter->maxrow;
    output_gfx[prnr].screenshot.dpi_x = output_parameter->dpi_x;
    output_gfx[prnr].screenshot.dpi_y = output_parameter->dpi_y;
    output_gfx[prnr].screenshot.y_offset = 0;
    output_gfx[prnr].screenshot.palette = output_parameter->palette;

    if (output_gfx[prnr].line != NULL) {
        lib_free(output_gfx[prnr].line);
    }
    output_gfx[prnr].line = lib_malloc(output_parameter->maxcol);
    memset(output_gfx[prnr].line, OUTPUT_PIXEL_WHITE, output_parameter->maxcol);
    if (output_gfx[prnr].pagina != NULL) {
        lib_free(output_gfx[prnr].pagina);
    }
    output_gfx[prnr].righe = output_parameter->maxrow;
    output_gfx[prnr].pagina = lib_malloc((size_t)output_parameter->maxcol * foglio_intero(&output_gfx[prnr]));

    output_gfx[prnr].line_pos = 0;
    output_gfx[prnr].line_no = 0;

    output_gfx[prnr].screenshot.convert_line = output_graphics_line_data;
    output_gfx[prnr].isopen = 0;

    return 0;
}

static void output_graphics_close(unsigned int prnr)
{
    DBG(("output_graphics_close(%u) isopen:%u", prnr, output_gfx[prnr].isopen));
    /* The layer that calls us does that for each CLOSE on the bus, this is not
       very useful */
#if 0
    output_gfx_t *o = &(output_gfx[prnr]);

    /* only do this if something has actually been printed on this page */
    if (o->isopen) {
        unsigned int i;

        /* output current line */
        current_prnr = prnr;
        (o->gfxoutputdrv->write)(&o->screenshot);
        o->line_no++;

        /* fill rest of page with blank lines */
        memset(o->line, OUTPUT_PIXEL_WHITE, o->screenshot.width);
        for (i = o->line_no; i < o->screenshot.height; i++) {
            (o->gfxoutputdrv->write)(&o->screenshot);
        }

        /* close output */
        o->gfxoutputdrv->close(&o->screenshot);
        o->isopen = 0;
    }
#endif
    if (output_gfx[prnr].isopen && output_gfx[prnr].line_no >= output_gfx[prnr].righe) {
        pagina_finita(prnr);
    }
}

static int output_graphics_putc(unsigned int prnr, uint8_t b)
{
    output_gfx_t *o = &(output_gfx[prnr]);

    if (b == OUTPUT_NEWLINE) {
        /* if output is not open yet, open it now */
        if (!o->isopen) {
            if (o->pagina == NULL || advance_outfile_name(prnr) < 0) {
                pagina_persa = 1;
                return -1;
            }

            memset(o->pagina, OUTPUT_PIXEL_WHITE, (size_t)o->screenshot.width * foglio_intero(o));
            o->screenshot.height = o->righe;
            o->isopen = 1;
            o->line_pos = 0;
            o->line_no = 0;
        }
        if (o->line_no == o->righe && o->screenshot.height == o->righe) {
            o->screenshot.height = foglio_intero(o);
        }
        riga_sul_foglio(o);
        if (o->line_no == o->screenshot.height && !(o->screenshot.height < foglio_intero(o) && bmc_stampante_aperta(prnr))) {
            return pagina_finita(prnr);
        }
    } else {
        /* store pixel in buffer */
        if (o->line_pos < o->screenshot.width) {
            o->line[o->line_pos] = b;
        }
        if (o->line_pos < o->screenshot.width - 1) {
            o->line_pos++;
        }
    }

    return 0;
}

static int output_graphics_getc(unsigned int prnr, uint8_t *b)
{
    return 0;
}

static int output_graphics_flush(unsigned int prnr)
{
    DBG(("output_graphics_flush(prnr:%u) device:%u", prnr, prnr + 4));
    /* We can't really update the output partially, so we do nothing and rely on
       the rest of the code doing it as needed */
    return 0;
}

static int output_graphics_formfeed(unsigned int prnr)
{
    output_gfx_t *o = &(output_gfx[prnr]);
    DBG(("output_graphics_formfeed(prnr:%u) device:%u", prnr, prnr + 4));
#if 0
    /*
     * Will finish writing current file, and leaves open
     * the option to start a new one.
     */
    output_graphics_close(prnr);
#else
    /* only do this if something has actually been printed on this page */
    if (o->isopen) {
        riga_sul_foglio(o);
        return pagina_finita(prnr);
    }
#endif
    return 0;
}

/* ------------------------------------------------------------------------- */

void output_graphics_init(void)
{
    unsigned int i;

    for (i = 0; i < NUM_OUTPUT_SELECT; i++) {
        if (output_gfx[i].filename) {
            lib_free(output_gfx[i].filename);
        }
        if (output_gfx[i].line) {
            lib_free(output_gfx[i].line);
        }
        output_gfx[i].filename = NULL;
        output_gfx[i].line = NULL;

        output_gfx[i].line_pos = 0;
    }
}

void output_graphics_shutdown(void)
{
    unsigned int i;

    for (i = 0; i < NUM_OUTPUT_SELECT; i++) {
        if (output_gfx[i].filename) {
            lib_free(output_gfx[i].filename);
        }
        if (output_gfx[i].line) {
            lib_free(output_gfx[i].line);
        }
        output_gfx[i].filename = NULL;
        output_gfx[i].line = NULL;
        if (output_gfx[i].pagina != NULL) {
            lib_free(output_gfx[i].pagina);
            output_gfx[i].pagina = NULL;
        }
    }
}

int output_graphics_init_resources(void)
{
    output_select_t output_select;

    output_select.output_name = "graphics";
    output_select.output_open = output_graphics_open;
    output_select.output_close = output_graphics_close;
    output_select.output_putc = output_graphics_putc;
    output_select.output_getc = output_graphics_getc;
    output_select.output_flush = output_graphics_flush;
    output_select.output_formfeed = output_graphics_formfeed;

    output_select_register(&output_select);

    return 1;
}
