
/*
 * megabyter.c - Cartridge handling of the megabyter cart.
 *
 * Written by
 *  Chester Kollschen <mail@chesterkollschen.com>
 *  groepaz <groepaz@gmx.net>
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
#include <string.h>

#include "archdep.h"
#define CARTRIDGE_INCLUDE_SLOTMAIN_API
#include "c64cartsystem.h"
#undef CARTRIDGE_INCLUDE_SLOTMAIN_API
#include "c64mem.h"
#include "cartio.h"
#include "cartridge.h"
#include "cmdline.h"
#include "crt.h"
#include "megabyter.h"
#include "export.h"
#include "flash040.h"
#include "flash800.h"
#include "lib.h"
#include "log.h"
#include "maincpu.h"
#include "mem.h"
#include "monitor.h"
#include "resources.h"
#include "snapshot.h"
#include "util.h"
#include "sysfile.h"

/*
    Protovision "Megabyter"

    - 1MiB Flash ROM (29F800CB)

    ROM is always banked to ROML, ie $8000

    - two write-only Registers in IO1

    $de00 - selects ROM bank
        bit 7       unused
        bit 0-6     bank 0-127

    $de02
        bit 7       LED status (1: enabled)
        bit 2-6     unused
        bit 1       EXROM (0: low, 1: high)
        bit 0       GAME  (0: high, 1: low)
*/

/* #define DEBUG_MEGABYTER */

#ifdef DEBUG_MEGABYTER
#define DBG(x)  log_printf x
#else
#define DBG(x)
#endif

#define MEGABYTER_BANK_BITS     7
#define MEGABYTER_NUM_BANKS     (1 << (MEGABYTER_BANK_BITS))
#define MEGABYTER_BANK_MASK     ((MEGABYTER_NUM_BANKS) -1)
#define MEGABYTER_BANK_SIZE     0x2000
#define MEGABYTER_ROM_SIZE      (MEGABYTER_NUM_BANKS * MEGABYTER_BANK_SIZE)

/* the 29F800CB statemachine */
static flash800_context_t *megabyter_state = NULL;

/* writing back to crt enabled */
static int megabyter_crt_write;

/* optimizing crt enabled */
static int megabyter_crt_optimize;



static int twomegabyter_crt_write;
static int twomegabyter_crt_optimize;

/* backup of the registers */
static uint8_t megabyter_register_00, megabyter_register_02;

/* decoding table of the modes */
static const uint8_t megabyter_memconfig[4] = {
    CMODE_8KGAME,   /* exrom=0, game=1 */
    CMODE_16KGAME,  /* exrom=0, game=0 */
    CMODE_RAM,      /* exrom=1, game=1 */
    CMODE_ULTIMAX   /* exrom=1, game=0 */
};

/* filename when attached */
static char *megabyter_filename = NULL;
static int megabyter_filetype = 0;




static char *megabyter_side_fla = NULL;
static unsigned int megabyter_side_sum = 0;

/* ---------------------------------------------------------------------*/
static io_source_list_t *megabyter_io1_list_item = NULL;

static void megabyter_io1_store(uint16_t addr, uint8_t value);
static uint8_t megabyter_io1_peek(uint16_t addr);
static int megabyter_io1_dump(void);

static io_source_t megabyter_io1_device = {
    CARTRIDGE_NAME_MEGABYTER,          /* name of the device */
    IO_DETACH_CART,                    /* use cartridge ID to detach the device when involved in a read-collision */
    IO_DETACH_NO_RESOURCE,             /* does not use a resource for detach */
    0xde00, 0xdeff, 0xff,              /* range for the device */
    0,                                 /* read is never valid, device is write only */
    megabyter_io1_store,               /* store function */
    NULL,                              /* NO poke function */
    NULL,                              /* NO read function */
    megabyter_io1_peek,                /* peek function */
    megabyter_io1_dump,                /* device state information dump function */
    CARTRIDGE_MEGABYTER,               /* cartridge ID */
    0,                                 /* normal priority, device read needs to be checked for collisions */
    0,                                 /* insertion order, gets filled in by the registration function */
    IO_MIRROR_NONE                     /* NO mirroring */
};

static const export_resource_t export_res = {
    CARTRIDGE_NAME_MEGABYTER, 1, 1, &megabyter_io1_device, NULL, CARTRIDGE_MEGABYTER
};

static void megabyter_io1_store(uint16_t addr, uint8_t value)
{
    uint8_t mem_mode;

    /* only A1 is decoded */
    if (addr & 2) {
        /* mode register */
        megabyter_register_02 = value & 0x83; /* we only remember led, mode, exrom, game */
        mem_mode = megabyter_memconfig[megabyter_register_02 & 0x03];
        cart_config_changed_slotmain(mem_mode, mem_mode, CMODE_READ);
        /* TODO: change led */
        /* (value & 0x80) -> led on if true, led off if false */
    } else {
        /* bank register */
        megabyter_register_00 = (uint8_t)(value & MEGABYTER_BANK_MASK);
    }

    DBG(("Megabyter: addr:0x%04x, value:%02x (bank:%02x mode:%i LED:%i)",
         addr | 0xde00u, value, megabyter_register_00,
         megabyter_memconfig[megabyter_register_02 & 0x03],
         megabyter_register_02 >> 7));

    cart_romlbank_set_slotmain(megabyter_register_00);
    cart_port_config_changed_slotmain();
}

/* ---------------------------------------------------------------------*/

static uint8_t megabyter_io1_peek(uint16_t addr)
{
    return (addr & 2) ? megabyter_register_02 : megabyter_register_00;
}

static int megabyter_io1_dump(void)
{
    int config = megabyter_memconfig[megabyter_register_02 & 0x03];
    mon_out("Mode: %i (%s), LED is %s\n",
            config, cart_config_string(config),
            (megabyter_register_02 & 0x80) ? "on" : "off");
    return 0;
}


/* ---------------------------------------------------------------------*/

static int set_megabyter_crt_write(int val, void *param)
{
    megabyter_crt_write = val ? 1 : 0;
    return 0;
}

static int set_megabyter_crt_optimize(int val, void *param)
{
    megabyter_crt_optimize = val ? 1 : 0;
    return 0;
}

static int set_twomegabyter_flag(int val, void *param)
{
    *(int *)param = val ? 1 : 0;
    return 0;
}

static int megabyter_write_chip_if_not_empty(FILE* fd, crt_chip_header_t *chip, uint8_t *data)
{
    int i;

    for (i = 0; i < chip->size; i++) {
        if ((data[i] != 0xff) || (megabyter_crt_optimize == 0)) {
            if (crt_write_chip(data, chip, fd)) {
                return -1;
            }
            return 0;
        }
    }
    return 0;
}

/* ---------------------------------------------------------------------*/

static const resource_int_t resources_int[] = {
    { "MegabyterWriteCRT", 0, RES_EVENT_STRICT, (resource_value_t)0,
      &megabyter_crt_write, set_megabyter_crt_write, NULL },
    { "MegabyterOptimizeCRT", 1, RES_EVENT_STRICT, (resource_value_t)1,
      &megabyter_crt_optimize, set_megabyter_crt_optimize, NULL },
    { "TwoMegabyterWriteCRT", 0, RES_EVENT_STRICT, (resource_value_t)0,
      &twomegabyter_crt_write, set_twomegabyter_flag, &twomegabyter_crt_write },
    { "TwoMegabyterOptimizeCRT", 1, RES_EVENT_STRICT, (resource_value_t)1,
      &twomegabyter_crt_optimize, set_twomegabyter_flag, &twomegabyter_crt_optimize },
    RESOURCE_INT_LIST_END
};

int megabyter_resources_init(void)
{
    return resources_register_int(resources_int);
}

void megabyter_resources_shutdown(void)
{
}

/* ---------------------------------------------------------------------*/

static const cmdline_option_t cmdline_options[] =
{
    { "-megabytercrtwrite", SET_RESOURCE, CMDLINE_ATTRIB_NONE,
      NULL, NULL, "MegabyterWriteCRT", (resource_value_t)1,
      NULL, "Enable writing to " CARTRIDGE_NAME_MEGABYTER " .crt image" },
    { "+megabytercrtwrite", SET_RESOURCE, CMDLINE_ATTRIB_NONE,
      NULL, NULL, "MegabyterWriteCRT", (resource_value_t)0,
      NULL, "Disable writing to " CARTRIDGE_NAME_MEGABYTER " .crt image" },
    { "-megabytercrtoptimize", SET_RESOURCE, CMDLINE_ATTRIB_NONE,
      NULL, NULL, "MegabyterOptimizeCRT", (resource_value_t)1,
      NULL, "Enable " CARTRIDGE_NAME_MEGABYTER " .crt image optimize on write" },
    { "+megabytercrtoptimize", SET_RESOURCE, CMDLINE_ATTRIB_NONE,
      NULL, NULL, "MegabyterOptimizeCRT", (resource_value_t)0,
      NULL, "Disable optimizing " CARTRIDGE_NAME_MEGABYTER " .crt image on write" },
    { "-twomegabytercrtwrite", SET_RESOURCE, CMDLINE_ATTRIB_NONE,
      NULL, NULL, "TwoMegabyterWriteCRT", (resource_value_t)1,
      NULL, "Enable writing to " CARTRIDGE_NAME_TWOMEGABYTER " .crt image" },
    { "+twomegabytercrtwrite", SET_RESOURCE, CMDLINE_ATTRIB_NONE,
      NULL, NULL, "TwoMegabyterWriteCRT", (resource_value_t)0,
      NULL, "Disable writing to " CARTRIDGE_NAME_TWOMEGABYTER " .crt image" },
    { "-twomegabytercrtoptimize", SET_RESOURCE, CMDLINE_ATTRIB_NONE,
      NULL, NULL, "TwoMegabyterOptimizeCRT", (resource_value_t)1,
      NULL, "Enable " CARTRIDGE_NAME_TWOMEGABYTER " .crt image optimize on write" },
    { "+twomegabytercrtoptimize", SET_RESOURCE, CMDLINE_ATTRIB_NONE,
      NULL, NULL, "TwoMegabyterOptimizeCRT", (resource_value_t)0,
      NULL, "Disable optimizing " CARTRIDGE_NAME_TWOMEGABYTER " .crt image on write" },
    CMDLINE_LIST_END
};

int megabyter_cmdline_options_init(void)
{
    return cmdline_register_options(cmdline_options);
}

/* ---------------------------------------------------------------------*/

uint8_t megabyter_roml_read(uint16_t addr)
{
    return flash800core_read(megabyter_state, (megabyter_register_00 * MEGABYTER_BANK_SIZE) + (addr & 0x1fff));
}

void megabyter_roml_store(uint16_t addr, uint8_t value)
{
   flash800core_store(megabyter_state, (megabyter_register_00 * MEGABYTER_BANK_SIZE) + (addr & 0x1fff), value);
}

#if USE_MMU_TRANSLATE
void megabyter_mmu_translate(unsigned int addr, uint8_t **base, int *start, int *limit)
{
    if (megabyter_state && megabyter_state->flash_data) {
        switch (addr & 0xe000) {
            case 0x8000:
                if (megabyter_state->flash_state == FLASH800_STATE_READ) {
                    *base = megabyter_state->flash_data + (megabyter_register_00 * MEGABYTER_BANK_SIZE) - 0x8000;
                    *start = 0x8000;
                    *limit = 0x9ffd;
                    return;
                }
                break;
            default:
                break;
        }
    }
    *base = NULL;
    *start = 0;
    *limit = 0;
}
#endif

/* ---------------------------------------------------------------------*/

void megabyter_config_init(void)
{
    megabyter_io1_store((uint16_t)0xde00, 0);   /* bank 0 */
    megabyter_io1_store((uint16_t)0xde02, 0);   /* 8k game, LED off */
}

void megabyter_config_setup(uint8_t *rawcart)
{
    int i;

    megabyter_state = lib_malloc(sizeof(flash800_context_t));

    flash800core_init(megabyter_state, maincpu_alarm_context, FLASH800_TYPE_CB, roml_banks);

    for (i = 0; i < MEGABYTER_NUM_BANKS; i++) {
        memcpy(megabyter_state->flash_data + (i * MEGABYTER_BANK_SIZE),
               rawcart + (i * MEGABYTER_BANK_SIZE), MEGABYTER_BANK_SIZE);
    }
}

/* ---------------------------------------------------------------------*/

static void megabyter_side_forget(void)
{
    lib_free(megabyter_side_fla);
    megabyter_side_fla = NULL;
}


static void megabyter_side_open(const char *filename, uint8_t *rawcart)
{
    megabyter_side_forget();
    megabyter_side_fla = crt_side_name(filename, ".fla");
    megabyter_side_sum = crt_side_sum(rawcart, MEGABYTER_ROM_SIZE);
    crt_side_flash_load(megabyter_side_fla, rawcart, MEGABYTER_ROM_SIZE, megabyter_side_sum);
}


int megabyter_salva_accanto(void)
{
    if (megabyter_side_fla == NULL || megabyter_crt_write || megabyter_state == NULL || !megabyter_state->flash_dirty) {
        return 0;
    }
    if (crt_side_flash_save(megabyter_side_fla, megabyter_state->flash_data, MEGABYTER_ROM_SIZE, megabyter_side_sum) < 0) {
        return -1;
    }
    megabyter_state->flash_dirty = 0;
    return 0;
}

static int megabyter_common_attach(const char *filename)
{
    if (export_add(&export_res) < 0) {
        return -1;
    }

    megabyter_io1_list_item = io_source_register(&megabyter_io1_device);
    megabyter_filename = lib_strdup(filename);

    return 0;
}

int megabyter_bin_attach(const char *filename, uint8_t *rawcart)
{
    megabyter_filetype = CARTRIDGE_FILETYPE_NONE;

    if (util_file_load(filename, rawcart, MEGABYTER_ROM_SIZE, UTIL_FILE_LOAD_SKIP_ADDRESS) < 0) {
        return -1;
    }

    megabyter_filetype = CARTRIDGE_FILETYPE_BIN;
    megabyter_side_open(filename, rawcart);
    return megabyter_common_attach(filename);
}

int megabyter_crt_attach(FILE *fd, uint8_t *rawcart, const char *filename)
{
    crt_chip_header_t chip;

    megabyter_filetype = CARTRIDGE_FILETYPE_NONE;
    memset(rawcart, 0xff, MEGABYTER_ROM_SIZE); /* empty flash */

    while (1) {
        if (crt_read_chip_header(&chip, fd)) {
            break;
        }

        if (chip.size == MEGABYTER_BANK_SIZE) {
            if (chip.bank >= MEGABYTER_NUM_BANKS || !(chip.start == 0x8000)) {
                return -1;
            }
            if (crt_read_chip(rawcart, chip.bank << 13, &chip, fd)) {
                return -1;
            }
        } else {
            return -1;
        }
    }

    megabyter_filetype = CARTRIDGE_FILETYPE_CRT;
    megabyter_side_open(filename, rawcart);
    return megabyter_common_attach(filename);
}

void megabyter_detach(void)
{
    if (megabyter_crt_write) {
        megabyter_flush_image();
    }
    megabyter_salva_accanto();
    megabyter_side_forget();
    flash800core_shutdown(megabyter_state);
    lib_free(megabyter_state);
    megabyter_state = NULL;
    lib_free(megabyter_filename);
    megabyter_filename = NULL;
    io_source_unregister(megabyter_io1_list_item);
    megabyter_io1_list_item = NULL;
    export_remove(&export_res);
}

int megabyter_flush_image(void)
{
    if (megabyter_filename != NULL) {
        if (megabyter_filetype == CARTRIDGE_FILETYPE_BIN) {
            return megabyter_bin_save(megabyter_filename);
        } else if (megabyter_filetype == CARTRIDGE_FILETYPE_CRT) {
            return megabyter_crt_save(megabyter_filename);
        }
        return -1;
    }
    return -2;
}

int megabyter_bin_save(const char *filename)
{
    FILE *fd;
    int i;
    uint8_t *data;

    if (filename == NULL) {
        return -1;
    }

    fd = fopen(filename, MODE_WRITE);

    if (fd == NULL) {
        return -1;
    }

    data = megabyter_state->flash_data;

    for (i = 0; i < MEGABYTER_NUM_BANKS; i++, data += MEGABYTER_BANK_SIZE) {
        if (fwrite(data, 1, MEGABYTER_BANK_SIZE, fd) != MEGABYTER_BANK_SIZE) {
            fclose(fd);
            return -1;
        }
    }

    if (fclose(fd) != 0) {
        return -1;
    }
    return 0;
}

int megabyter_crt_save(const char *filename)
{
    FILE *fd;
    crt_chip_header_t chip;
    uint8_t *data;
    int bank;

    fd = crt_create(filename, CARTRIDGE_MEGABYTER, 1, 0, CARTRIDGE_NAME_MEGABYTER);

    if (fd == NULL) {
        return -1;
    }

    chip.type = 2;
    chip.size = MEGABYTER_BANK_SIZE;

    for (bank = 0; bank < MEGABYTER_NUM_BANKS; bank++) {
        chip.bank = bank;

        data = megabyter_state->flash_data + (bank * MEGABYTER_BANK_SIZE);
        chip.start = 0x8000;
        if (megabyter_write_chip_if_not_empty(fd, &chip, data) != 0) {
            fclose(fd);
            return -1;
        }

    }
    if (fclose(fd) != 0) {
        return -1;
    }
    return 0;
}

/* ---------------------------------------------------------------------*/

/* CARTMEGABYTER snapshot module format:

   type  | name       | description
   --------------------------------
   BYTE  | register 0 | register 0
   BYTE  | register 2 | register 2
   ARRAY | ROML       | 1048576 BYTES of ROML data
 */

static char snap_module_name[] = "CARTMEGABYTER";
static char flash_snap_module_name[] = "FLASH800CB";
#define SNAP_MAJOR   0
#define SNAP_MINOR   0

int megabyter_snapshot_write_module(snapshot_t *s)
{
    snapshot_module_t *m;

    m = snapshot_module_create(s, snap_module_name, SNAP_MAJOR, SNAP_MINOR);

    if (m == NULL) {
        return -1;
    }

    if (0
        || (SMW_B(m, megabyter_register_00) < 0)
        || (SMW_B(m, megabyter_register_02) < 0)
        || (SMW_BA(m, roml_banks, MEGABYTER_ROM_SIZE) < 0)) {
        snapshot_module_close(m);
        return -1;
    }

    snapshot_module_close(m);

    if (0
        || (flash800core_snapshot_write_module(s, megabyter_state, flash_snap_module_name) < 0)) {
        return -1;
    }

    return 0;
}

int megabyter_snapshot_read_module(snapshot_t *s)
{
    uint8_t vmajor, vminor;
    snapshot_module_t *m;


    megabyter_side_forget();

    m = snapshot_module_open(s, snap_module_name, &vmajor, &vminor);
    if (m == NULL) {
        return -1;
    }

    /* Do not accept versions higher than current */
    if (vmajor > SNAP_MAJOR || vminor > SNAP_MINOR) {
        snapshot_set_error(SNAPSHOT_MODULE_HIGHER_VERSION);
        goto fail;
    }

    if (0
        || (SMR_B(m, &megabyter_register_00) < 0)
        || (SMR_B(m, &megabyter_register_02) < 0)
        || (SMR_BA(m, roml_banks, MEGABYTER_ROM_SIZE) < 0)) {
        goto fail;
    }

    snapshot_module_close(m);

    megabyter_state = lib_malloc(sizeof(flash800_context_t));

    flash800core_init(megabyter_state, maincpu_alarm_context, FLASH800_TYPE_CB, roml_banks);

    if (0
        || (flash800core_snapshot_read_module(s, megabyter_state, flash_snap_module_name) < 0)) {
        flash800core_shutdown(megabyter_state);
        lib_free(megabyter_state);
        megabyter_state = NULL;
        return -1;
    }

    megabyter_common_attach("dummy");

    /* remove dummy filename, set filetype to none */
    lib_free(megabyter_filename);
    megabyter_filename = NULL;
    megabyter_filetype = 0;

    return 0;

fail:
    snapshot_module_close(m);
    return -1;
}

/* ---------------------------------------------------------------------*/



























#define TWOMEGABYTER_BANK_BITS  7
#define TWOMEGABYTER_NUM_BANKS  (1 << (TWOMEGABYTER_BANK_BITS))
#define TWOMEGABYTER_BANK_MASK  ((TWOMEGABYTER_NUM_BANKS) - 1)
#define TWOMEGABYTER_BANK_SHIFT 14
#define TWOMEGABYTER_BANK_SIZE  0x4000
#define TWOMEGABYTER_ROM_SIZE   (TWOMEGABYTER_NUM_BANKS * TWOMEGABYTER_BANK_SIZE)

extern int emux_c64u __attribute__((weak));

static flash040_context_t *twomegabyter_state = NULL;
static uint8_t twomegabyter_bank, twomegabyter_mode;
static char *twomegabyter_filename = NULL;
static int twomegabyter_filetype = 0;
static char *twomegabyter_side_fla = NULL;
static unsigned int twomegabyter_side_sum = 0;

static const uint8_t twomegabyter_memconfig[4] = {
    CMODE_16KGAME,  /* exrom=0, game=0 */
    CMODE_8KGAME,   /* exrom=0, game=1 */
    CMODE_ULTIMAX,  /* exrom=1, game=0 */
    CMODE_RAM       /* exrom=1, game=1 */
};

static io_source_list_t *twomegabyter_io1_list_item = NULL;

static void twomegabyter_io1_store(uint16_t addr, uint8_t value)
{
    if (addr & 2) {
        uint8_t mem_mode;

        twomegabyter_mode = value & 3;
        mem_mode = twomegabyter_memconfig[twomegabyter_mode];
        cart_config_changed_slotmain(mem_mode, mem_mode, CMODE_READ);
    } else {
        twomegabyter_bank = value & TWOMEGABYTER_BANK_MASK;
    }
    cart_romlbank_set_slotmain(twomegabyter_bank);
    cart_romhbank_set_slotmain(twomegabyter_bank);
    cart_port_config_changed_slotmain();
}

static uint8_t twomegabyter_io1_peek(uint16_t addr)
{
    return (addr & 2) ? twomegabyter_mode : twomegabyter_bank;
}

static int twomegabyter_io1_dump(void)
{
    int config = twomegabyter_memconfig[twomegabyter_mode];

    mon_out("Bank: %i of %i, mode: %i (%s)\n", twomegabyter_bank, TWOMEGABYTER_NUM_BANKS, twomegabyter_mode, cart_config_string(config));
    return 0;
}

static io_source_t twomegabyter_io1_device = {
    CARTRIDGE_NAME_TWOMEGABYTER,       /* name of the device */
    IO_DETACH_CART,                    /* use cartridge ID to detach the device when involved in a read-collision */
    IO_DETACH_NO_RESOURCE,             /* does not use a resource for detach */
    0xde00, 0xdeff, 0xff,              /* range for the device */
    0,                                 /* read is never valid, device is write only */
    twomegabyter_io1_store,            /* store function */
    NULL,                              /* NO poke function */
    NULL,                              /* NO read function */
    twomegabyter_io1_peek,             /* peek function */
    twomegabyter_io1_dump,             /* device state information dump function */
    CARTRIDGE_TWOMEGABYTER,            /* cartridge ID */
    0,                                 /* normal priority, device read needs to be checked for collisions */
    0,                                 /* insertion order, gets filled in by the registration function */
    IO_MIRROR_NONE                     /* NO mirroring */
};

static const export_resource_t twomegabyter_export_res = {
    CARTRIDGE_NAME_TWOMEGABYTER, 1, 1, &twomegabyter_io1_device, NULL, CARTRIDGE_TWOMEGABYTER
};

/* ---------------------------------------------------------------------*/



static unsigned int twomegabyter_flash_addr(uint16_t addr)
{
    return ((unsigned int)twomegabyter_bank << TWOMEGABYTER_BANK_SHIFT) + (addr & (TWOMEGABYTER_BANK_SIZE - 1));
}

uint8_t twomegabyter_rom_read(uint16_t addr)
{
    return flash040core_read(twomegabyter_state, twomegabyter_flash_addr(addr));
}


void twomegabyter_rom_store(uint16_t addr, uint8_t value)
{
    if (&emux_c64u != NULL && emux_c64u) {
        return;
    }
    flash040core_store(twomegabyter_state, twomegabyter_flash_addr(addr), value);
}

#if USE_MMU_TRANSLATE
void twomegabyter_mmu_translate(unsigned int addr, uint8_t **base, int *start, int *limit)
{
    if (twomegabyter_state && twomegabyter_state->flash_data && twomegabyter_state->flash_state == FLASH040_STATE_READ) {
        uint8_t *bank = twomegabyter_state->flash_data + ((unsigned int)twomegabyter_bank << TWOMEGABYTER_BANK_SHIFT);

        switch (addr & 0xe000) {
            case 0x8000:
                *base = bank - 0x8000;
                *start = 0x8000;
                *limit = 0x9ffd;
                return;
            case 0xa000:
                *base = bank - 0x8000;
                *start = 0xa000;
                *limit = 0xbffd;
                return;
            case 0xe000:
                *base = bank + 0x2000 - 0xe000;
                *start = 0xe000;
                *limit = 0xfffd;
                return;
            default:
                break;
        }
    }
    *base = NULL;
    *start = 0;
    *limit = 0;
}
#endif

/* ---------------------------------------------------------------------*/

void twomegabyter_config_init(void)
{
    twomegabyter_io1_store((uint16_t)0xde00, 0);   /* bank 0 */
    twomegabyter_io1_store((uint16_t)0xde02, 0);
}

void twomegabyter_config_setup(uint8_t *rawcart)
{
    twomegabyter_state = lib_malloc(sizeof(flash040_context_t));
    flash040core_init(twomegabyter_state, maincpu_alarm_context, FLASH040_TYPE_016, roml_banks);
    memcpy(twomegabyter_state->flash_data, rawcart, TWOMEGABYTER_ROM_SIZE);
}

/* ---------------------------------------------------------------------*/

static void twomegabyter_side_forget(void)
{
    lib_free(twomegabyter_side_fla);
    twomegabyter_side_fla = NULL;
}

static void twomegabyter_side_open(const char *filename, uint8_t *rawcart)
{
    twomegabyter_side_forget();
    twomegabyter_side_fla = crt_side_name(filename, ".fla");
    twomegabyter_side_sum = crt_side_sum(rawcart, TWOMEGABYTER_ROM_SIZE);
    crt_side_flash_load(twomegabyter_side_fla, rawcart, TWOMEGABYTER_ROM_SIZE, twomegabyter_side_sum);
}


int twomegabyter_salva_accanto(void)
{
    if (twomegabyter_side_fla == NULL || twomegabyter_crt_write || twomegabyter_state == NULL || !twomegabyter_state->flash_dirty) {
        return 0;
    }
    if (crt_side_flash_save(twomegabyter_side_fla, twomegabyter_state->flash_data, TWOMEGABYTER_ROM_SIZE, twomegabyter_side_sum) < 0) {
        return -1;
    }
    twomegabyter_state->flash_dirty = 0;
    return 0;
}

static int twomegabyter_common_attach(const char *filename)
{
    if (export_add(&twomegabyter_export_res) < 0) {
        return -1;
    }

    twomegabyter_io1_list_item = io_source_register(&twomegabyter_io1_device);
    twomegabyter_filename = lib_strdup(filename);

    return 0;
}

int twomegabyter_bin_attach(const char *filename, uint8_t *rawcart)
{
    twomegabyter_filetype = CARTRIDGE_FILETYPE_NONE;

    if (util_file_load(filename, rawcart, TWOMEGABYTER_ROM_SIZE, UTIL_FILE_LOAD_SKIP_ADDRESS) < 0) {
        return -1;
    }

    twomegabyter_filetype = CARTRIDGE_FILETYPE_BIN;
    twomegabyter_side_open(filename, rawcart);
    return twomegabyter_common_attach(filename);
}


int twomegabyter_crt_attach(FILE *fd, uint8_t *rawcart, const char *filename)
{
    crt_chip_header_t chip;

    twomegabyter_filetype = CARTRIDGE_FILETYPE_NONE;
    memset(rawcart, 0xff, TWOMEGABYTER_ROM_SIZE); /* empty flash */

    while (1) {
        unsigned int half;

        if (crt_read_chip_header(&chip, fd)) {
            break;
        }

        if (chip.bank >= TWOMEGABYTER_NUM_BANKS) {
            return -1;
        }
        if (chip.start == 0x8000 && (chip.size == 0x4000 || chip.size == 0x2000)) {
            half = 0;
        } else if ((chip.start == 0xa000 || chip.start == 0xe000) && chip.size == 0x2000) {
            half = 0x2000;
        } else {
            return -1;
        }
        if (crt_read_chip(rawcart, (int)(((unsigned int)chip.bank << TWOMEGABYTER_BANK_SHIFT) + half), &chip, fd)) {
            return -1;
        }
    }

    twomegabyter_filetype = CARTRIDGE_FILETYPE_CRT;
    twomegabyter_side_open(filename, rawcart);
    return twomegabyter_common_attach(filename);
}

void twomegabyter_detach(void)
{
    if (twomegabyter_crt_write) {
        twomegabyter_flush_image();
    }
    twomegabyter_salva_accanto();
    twomegabyter_side_forget();
    flash040core_shutdown(twomegabyter_state);
    lib_free(twomegabyter_state);
    twomegabyter_state = NULL;
    lib_free(twomegabyter_filename);
    twomegabyter_filename = NULL;
    io_source_unregister(twomegabyter_io1_list_item);
    twomegabyter_io1_list_item = NULL;
    export_remove(&twomegabyter_export_res);
}

int twomegabyter_flush_image(void)
{
    if (twomegabyter_filename != NULL) {
        if (twomegabyter_filetype == CARTRIDGE_FILETYPE_BIN) {
            return twomegabyter_bin_save(twomegabyter_filename);
        } else if (twomegabyter_filetype == CARTRIDGE_FILETYPE_CRT) {
            return twomegabyter_crt_save(twomegabyter_filename);
        }
        return -1;
    }
    return -2;
}

int twomegabyter_bin_save(const char *filename)
{
    FILE *fd;
    int result = 0;

    if (filename == NULL || twomegabyter_state == NULL) {
        return -1;
    }

    fd = fopen(filename, MODE_WRITE);
    if (fd == NULL) {
        return -1;
    }

    if (fwrite(twomegabyter_state->flash_data, 1, TWOMEGABYTER_ROM_SIZE, fd) != TWOMEGABYTER_ROM_SIZE) {
        result = -1;
    }
    if (fclose(fd) != 0) {
        result = -1;
    }
    return result;
}

static int twomegabyter_bank_empty(const uint8_t *data)
{
    int i;

    for (i = 0; i < TWOMEGABYTER_BANK_SIZE; i++) {
        if (data[i] != 0xff) {
            return 0;
        }
    }
    return 1;
}

int twomegabyter_crt_save(const char *filename)
{
    FILE *fd;
    crt_chip_header_t chip;
    int bank;

    if (twomegabyter_state == NULL) {
        return -1;
    }

    fd = crt_create(filename, CARTRIDGE_TWOMEGABYTER_CRT, 0, 0, CARTRIDGE_NAME_TWOMEGABYTER);
    if (fd == NULL) {
        return -1;
    }

    chip.type = 2;
    chip.size = TWOMEGABYTER_BANK_SIZE;
    chip.start = 0x8000;

    for (bank = 0; bank < TWOMEGABYTER_NUM_BANKS; bank++) {
        uint8_t *data = twomegabyter_state->flash_data + (bank * TWOMEGABYTER_BANK_SIZE);

        if (twomegabyter_crt_optimize && twomegabyter_bank_empty(data)) {
            continue;
        }
        chip.bank = (uint16_t)bank;
        if (crt_write_chip(data, &chip, fd)) {
            fclose(fd);
            return -1;
        }
    }
    if (fclose(fd) != 0) {
        return -1;
    }
    return 0;
}

/* ---------------------------------------------------------------------*/










static char twomegabyter_snap_module_name[] = "CART2MEGABYTER";
static char twomegabyter_flash_snap_module_name[] = "FLASH2MEGABYTER";
#define TWOMEGABYTER_SNAP_MAJOR   0
#define TWOMEGABYTER_SNAP_MINOR   0

int twomegabyter_snapshot_write_module(snapshot_t *s)
{
    snapshot_module_t *m;

    m = snapshot_module_create(s, twomegabyter_snap_module_name, TWOMEGABYTER_SNAP_MAJOR, TWOMEGABYTER_SNAP_MINOR);
    if (m == NULL) {
        return -1;
    }

    if (0
        || (SMW_B(m, twomegabyter_bank) < 0)
        || (SMW_B(m, twomegabyter_mode) < 0)
        || (SMW_BA(m, roml_banks, TWOMEGABYTER_ROM_SIZE) < 0)) {
        snapshot_module_close(m);
        return -1;
    }

    snapshot_module_close(m);

    return flash040core_snapshot_write_module(s, twomegabyter_state, twomegabyter_flash_snap_module_name);
}

int twomegabyter_snapshot_read_module(snapshot_t *s)
{
    uint8_t vmajor, vminor;
    snapshot_module_t *m;


    twomegabyter_side_forget();

    m = snapshot_module_open(s, twomegabyter_snap_module_name, &vmajor, &vminor);
    if (m == NULL) {
        return -1;
    }

    /* Do not accept versions higher than current */
    if (vmajor > TWOMEGABYTER_SNAP_MAJOR || vminor > TWOMEGABYTER_SNAP_MINOR) {
        snapshot_set_error(SNAPSHOT_MODULE_HIGHER_VERSION);
        snapshot_module_close(m);
        return -1;
    }

    if (0
        || (SMR_B(m, &twomegabyter_bank) < 0)
        || (SMR_B(m, &twomegabyter_mode) < 0)
        || (SMR_BA(m, roml_banks, TWOMEGABYTER_ROM_SIZE) < 0)) {
        snapshot_module_close(m);
        return -1;
    }
    twomegabyter_bank &= TWOMEGABYTER_BANK_MASK;
    twomegabyter_mode &= 3;

    snapshot_module_close(m);

    twomegabyter_state = lib_malloc(sizeof(flash040_context_t));
    flash040core_init(twomegabyter_state, maincpu_alarm_context, FLASH040_TYPE_016, roml_banks);

    if (flash040core_snapshot_read_module(s, twomegabyter_state, twomegabyter_flash_snap_module_name) < 0) {
        flash040core_shutdown(twomegabyter_state);
        lib_free(twomegabyter_state);
        twomegabyter_state = NULL;
        return -1;
    }

    twomegabyter_common_attach("dummy");

    /* remove dummy filename, set filetype to none */
    lib_free(twomegabyter_filename);
    twomegabyter_filename = NULL;
    twomegabyter_filetype = CARTRIDGE_FILETYPE_NONE;

    return 0;
}
