/** \file   autostart-prg.c
 * \brief   Handle autostart of program files
 *
 * \author  Christian Vogelgsang <chris@vogelgsang.org>
 * \author  groepaz <groepaz@gmx.net>
 */

/*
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

/* #define DEBUG_AUTOSTART */

#include <string.h>
#include <inttypes.h>
#include <errno.h>

#include "archdep.h"
#include "attach.h"
#include "autostart-prg.h"
#include "fsdevice.h"
#include "lib.h"
#include "machine.h"
#include "mem.h"
#include "resources.h"
#include "util.h"
#include "uiapi.h"
#include "diskimage.h"
#include "vdrive.h"
#include "vdrive-iec.h"
#include "vdrive-internal.h"
#include "drive.h"

#ifdef DEBUG_AUTOSTART
#define DBG(_x_) log_printf  _x_
#else
#define DBG(_x_)
#endif

/* ----- Globals ----- */
extern int autostart_basic_load;
extern log_t autostart_log;

/* program from last injection */
static autostart_prg_t *inject_prg;


static uint8_t inject_nome[16];
static int inject_nome_n = 0;
static uint16_t inject_nome_a = 0;

static void inject_prendi_nome(const uint8_t *nome)
{
    for (inject_nome_n = 0; inject_nome_n < (int)sizeof(inject_nome) && nome[inject_nome_n] != 0; inject_nome_n++) {
        const uint8_t *p = nome + inject_nome_n;

        if (p[0] == '.' && (p[1] & 0x5f) == 'P' && (p[2] & 0x5f) == 'R' && (p[3] & 0x5f) == 'G' && p[4] == 0) {
            break;
        }
        inject_nome[inject_nome_n] = p[0];
    }
}



static uint32_t load_prg_fine_max = 0xffff;


static autostart_prg_t * load_prg(const char *file_name, fileio_info_t *finfo, log_t log)
{
    uint32_t ptr;
    uint32_t end;
    uint8_t lo, hi;
    int i;
    autostart_prg_t *prg;

    DBG(("load_prg '%s'", file_name));

    prg = lib_malloc(sizeof(autostart_prg_t));

    /* get data size of file */
    prg->size = fileio_get_bytes_left(finfo);
    prg->data = NULL;

    /* read start address */
    if ((fileio_read(finfo, &lo, 1) != 1) || (fileio_read(finfo, &hi, 1) != 1)) {
        log_error(log, "Cannot read start address from '%s'", file_name);
        lib_free(prg);
        return NULL;
    }

    /* get load addr */
    prg->start_addr = (uint16_t)hi << 8 | (uint16_t)lo;

    prg->size -= 2; /* skip load addr */

    /* check range */
    end = prg->start_addr + prg->size - 1;
    if (end > load_prg_fine_max) {
        log_error(log, "Invalid size of '%s': %" PRIu32, file_name, prg->size);
        lib_free(prg);
        return NULL;
    }

    /* load to memory */
    prg->data = lib_malloc(prg->size);

    /* copy data to memory */
    ptr = prg->start_addr;
    i = 0;
    while (ptr <= end) {
        if (fileio_read(finfo, &(prg->data[i]), 1) != 1) {
            log_error(log, "Error loading data from '%s'", file_name);
            lib_free(prg->data);
            lib_free(prg);
            return NULL;
        }
        ptr++;
        i++;
    }

    return prg;
}

static void free_prg(autostart_prg_t *prg)
{
    lib_free(prg->data);
    lib_free(prg);
}

/* ---------- main interface ---------- */

void autostart_prg_init(void)
{
    inject_prg = NULL;
}

void autostart_prg_shutdown(void)
{
    if (inject_prg != NULL) {
        free_prg(inject_prg);
    }
}

int autostart_prg_with_virtual_fs(int unit, int drive, const char *file_name,
                                  fileio_info_t *fh,
                                  log_t log)
{
    char *directory;
    char *file;

    DBG(("autostart_prg_with_virtual_fs (unit: %d drive: %d file_name:%s)",
         unit, drive, file_name));

    if (unit < 8) {
        return -1;
    }
    if (drive != 1) {
        drive = 0;
    }

    /* Extract the directory path to allow FS-based drive emulation to work.  */
    util_fname_split(file_name, &directory, &file);

    if (archdep_path_is_relative(directory)) {
        char *tmp;
        archdep_expand_path(&tmp, directory);
        lib_free(directory);
        directory = tmp;

        /* FIXME: We should actually eat `.'s and `..'s from `directory'
           instead.  */
    }
    DBG(("autostart_prg_with_virtual_fs (directory:%s)", directory));

    /* Setup FS-based drive emulation.  */
    resources_set_int_sprintf("FSDevice%dConvertP00", 1, unit);
    file_system_detach_disk(unit, drive);              /* FIXME: not restored */
    resources_set_int_sprintf("FileSystemDevice%d", ATTACH_DEVICE_FS, unit);
    fsdevice_set_directory(directory ? directory : ".", unit);
    log_message(autostart_log, "using virtual filesystem on: %s.", directory);

    /* other setup was done by autostart_prg() */

    lib_free(directory);
    lib_free(file);

    return 0;
}

int autostart_prg_with_ram_injection(const char *file_name,
                                     fileio_info_t *fh,
                                     log_t log)
{
    /* clean up old injection */
    if (inject_prg != NULL) {
        free_prg(inject_prg);
    }

    /* load program file into memory */

    load_prg_fine_max = (machine_class == VICE_MACHINE_C64DTV) ? 0x1fffff : 0xffff;
    inject_prg = load_prg(file_name, fh, log);
    load_prg_fine_max = 0xffff;
    if (inject_prg != NULL) {
        inject_prendi_nome(fh->name);
    }
    return (inject_prg == NULL) ? -1 : 0;
}

int autostart_prg_with_disk_image(int unit, int drive, const char *file_name,
                                  fileio_info_t *fh,
                                  log_t log,
                                  const char *image_name)
{
    const int secondary = 1;
    autostart_prg_t *prg;
    vdrive_t *vdrive;
    int i;
    int file_name_size;
    uint8_t data;
    unsigned int disk_image_type;
    int result, result2;
    char tempname[32];

    DBG(("autostart_prg_with_disk_image (unit: %d drive: %d file_name :%s image_name :%s)",
         unit, drive, file_name, image_name));

    if (unit < 8) {
        return -1;
    }
    if (drive != 1) {
        drive = 0;
    }

    /* identify disk image type */
    switch (drive_get_disk_drive_type(unit - 8)) {
    case DRIVE_TYPE_1540:
    case DRIVE_TYPE_1541:
    case DRIVE_TYPE_1541II:
    case DRIVE_TYPE_1551:
    case DRIVE_TYPE_1570:
    case DRIVE_TYPE_2031:
        disk_image_type = DISK_IMAGE_TYPE_D64;
        break;
    case DRIVE_TYPE_2040:
    case DRIVE_TYPE_3040:
    case DRIVE_TYPE_4040:
        disk_image_type = DISK_IMAGE_TYPE_D67;
        break;
    case DRIVE_TYPE_1571:
    case DRIVE_TYPE_1571CR:
        disk_image_type = DISK_IMAGE_TYPE_D71;
        break;
    case DRIVE_TYPE_1581:
    case DRIVE_TYPE_2000:
    case DRIVE_TYPE_4000:
        disk_image_type = DISK_IMAGE_TYPE_D81;
        break;
    case DRIVE_TYPE_8050:
        disk_image_type = DISK_IMAGE_TYPE_D80;
        break;
    case DRIVE_TYPE_8250:
    case DRIVE_TYPE_1001:
        disk_image_type = DISK_IMAGE_TYPE_D82;
        break;
    default:
        log_error(log, "No idea what disk image format to use.");
        return -1;
    }

    /* read prg file */
    prg = load_prg(file_name, fh, log);
    if (prg == NULL) {
        return -1;
    }

    do {
        result = -1;

        /* create empty image */
        if (vdrive_internal_create_format_disk_image(image_name, (char *)"AUTOSTART", disk_image_type) < 0) {
            log_error(log, "Error creating autostart disk image: %s", image_name);
            ui_error("Error creating autostart disk image '%s'.\n"
                     "(%d: %s)\n"
                     "\n"
                     "Make sure the directory exists and is writable.",
                     image_name, errno, strerror(errno));
            break;
        }

        /* attach disk image */
        if (file_system_attach_disk(unit, drive, image_name) < 0) {
            log_error(log, "Could not attach disk image: %s", image_name);
            break;
        }

        /* get vdrive with current drive from attachement */
        vdrive = file_system_get_vdrive((unsigned int)unit);
        if (vdrive == NULL) {
            break;
        }

        /* create name for saving the file to the temporary disk. truncate to
           16 characters max., remove ".prg" extension when found */
        i = 0;while (fh->name[i]) {
            if (i == 16) {
                break;
            }
            if ((i < 16) && (!util_strcasecmp((const char*)&fh->name[i], ".prg"))) {
                break;
            }
            tempname[i] = fh->name[i];
            i++;
        }
        tempname[i] = 0;
        file_name_size = i;

        /* this should not happen */
        if (file_name_size > 16) {
            file_name_size = 16;
        }

        /* open file on disk */
        if (vdrive_iec_open(vdrive, (const uint8_t *)tempname, file_name_size, secondary, NULL) != SERIAL_OK) {
            log_error(log, "Could not open file");
            break;
        }

        result2 = 0;
        /* write PRG data to file */
        for (i = -2; i < (int)prg->size; i++) {
            switch (i) {
            case -2:
                data = (uint8_t)prg->start_addr;
                break;
            case -1:
                data = (uint8_t)(prg->start_addr >> 8);
                break;
            default:
                data = prg->data[i];
                break;
            }
            if (vdrive_iec_write(vdrive, data, secondary) != SERIAL_OK) {
                log_error(log, "Could not write file");
                result2 = -1;
                break;
            }
        }

        /* close file */
        if (vdrive_iec_close(vdrive, secondary) != SERIAL_OK) {
            log_error(log, "Could not close file");
            break;
        }
        result = result2;
    } while (0);

    /* free prg file */
    free_prg(prg);

    /* ready */
    return result;
}




extern int mmu_is_c64config(void) __attribute__((weak));





static void nome_e_indirizzo_del_load(void)
{
    uint16_t fnlen = 0xb7, la = 0xb8, sa = 0xb9, fnadr = 0xbb, memuss = 0xc3, memsiz = 0x37;
    uint16_t inizio, fine, cima;
    int coda = 0, i;

    switch (machine_class) {
        case VICE_MACHINE_C64:
        case VICE_MACHINE_C64SC:
        case VICE_MACHINE_SCPU64:
        case VICE_MACHINE_C64DTV:
        case VICE_MACHINE_VIC20:
            break;
        case VICE_MACHINE_C128:
            if (mmu_is_c64config == NULL || !mmu_is_c64config()) {
                la = memsiz = 0;
            }
            break;
        case VICE_MACHINE_PLUS4:
            fnlen = 0xab;
            la = 0xac;
            sa = 0xad;
            fnadr = 0xaf;
            memuss = 0xb4;
            coda = 2;
            break;
        case VICE_MACHINE_PET:
            if (mem_read(0xfffc) == 0x38 && mem_read(0xfffd) == 0xfd) {
                return;
            }
            fnlen = 0xd1;
            la = memuss = 0;
            sa = 0xd3;
            fnadr = 0xda;
            memsiz = 0x34;
            coda = 2;
            break;
        default:
            return;
    }
    mem_get_basic_text(&inizio, &fine);
    if (memsiz == 0) {
        inizio = (uint16_t)(mem_read(0x2d) | (mem_read(0x2e) << 8));
    }
    inject_nome_a = 0;
    if (la != 0) {
        mem_inject(la, 1);
    }
    mem_inject(sa, 0x60);
    if (memuss != 0) {
        mem_inject(memuss, (uint8_t)inizio);
        mem_inject(memuss + 1, (uint8_t)(inizio >> 8));
    }
    if (memsiz == 0) {
        return;
    }
    cima = (uint16_t)(mem_read(memsiz) | (mem_read(memsiz + 1) << 8));
    if (cima <= inizio + 0x100) {
        return;
    }
    inject_nome_a = cima = (uint16_t)(cima - inject_nome_n - coda);
    for (i = 0; i < inject_nome_n; i++) {
        mem_inject((uint32_t)cima + i, inject_nome[i]);
    }
    mem_inject(fnlen, (uint8_t)inject_nome_n);
    mem_inject(fnadr, (uint8_t)cima);
    mem_inject(fnadr + 1, (uint8_t)(cima >> 8));
}

static void come_dopo_un_load(uint16_t fine)
{
    switch (machine_class) {
        case VICE_MACHINE_C64:
        case VICE_MACHINE_C64SC:
        case VICE_MACHINE_SCPU64:
        case VICE_MACHINE_C128:
        case VICE_MACHINE_VIC20:
        case VICE_MACHINE_C64DTV:
            mem_inject(0xba, 8);
            if (machine_class == VICE_MACHINE_C128) {
                mem_inject(0xae, (uint8_t)fine);
                mem_inject(0xaf, (uint8_t)(fine >> 8));
            }
            break;
        case VICE_MACHINE_PLUS4:
            mem_inject(0xae, 8);
            mem_inject(0xac, 1);
            mem_inject(0xad, 0x60);
            mem_inject(0xaf, (uint8_t)inject_nome_a);
            mem_inject(0x9d, (uint8_t)fine);
            mem_inject(0x9e, (uint8_t)(fine >> 8));
            break;
        case VICE_MACHINE_PET:

            if (mem_read(0xfffc) == 0x38 && mem_read(0xfffd) == 0xfd) {
                mem_inject(0xf1, 8);
            } else {
                mem_inject(0xd4, 8);
                mem_inject(0x96, 0x40);
                mem_inject(0xfb, (uint8_t)fine);
                mem_inject(0xfc, (uint8_t)(fine >> 8));
            }
            break;
        default:
            break;
    }
    if (machine_class != VICE_MACHINE_PET) {
        mem_inject(0x90, 0x40);
    }
    if (machine_class == VICE_MACHINE_C64 || machine_class == VICE_MACHINE_C64SC || machine_class == VICE_MACHINE_SCPU64) {
        mem_inject(0x35, 0x00);
        mem_inject(0x36, 0xa0);
    }
}


int autostart_prg_sulla_pila(void)
{
    return inject_prg != NULL && !autostart_basic_load && inject_prg->start_addr < 0x0200 && inject_prg->start_addr + inject_prg->size > 0x0100;
}

int autostart_prg_perform_injection(log_t log)
{
    unsigned int i;
    uint16_t start, end;

    autostart_prg_t *prg = inject_prg;

    if (prg == NULL) {
        log_error(log, "Nothing to inject!");
        return -1;
    }

    mem_get_basic_text(&start, &end);

    /* load to basic start if requested */
    if (autostart_basic_load) {
        prg->start_addr = start;
    }

    log_message(autostart_log, "Injecting program data at $%04x (size $%04x)",
                prg->start_addr, (unsigned int)prg->size);

    nome_e_indirizzo_del_load();

    /* store data in emu memory */
    for (i = 0; i < prg->size; i++) {
        if (machine_class == VICE_MACHINE_C64DTV) {
            mem_inject((uint32_t)prg->start_addr + i, prg->data[i]);
        } else {
            mem_inject((uint16_t)(prg->start_addr + i), prg->data[i]);
        }
    }

    /* now simulate a basic load */
    end = (uint16_t)(prg->start_addr + prg->size);
    mem_set_basic_text(start, end);
    come_dopo_un_load(end);

    /* clean up injected prog */
    free_prg(inject_prg);
    inject_prg = NULL;

    return 0;
}
