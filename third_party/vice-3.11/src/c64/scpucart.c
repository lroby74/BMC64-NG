/*
 * scpucart.c - the SuperCPU 64 as a cartridge of the C64 and of the C128.
 *
 * The SuperCPU code is the one of VICE (src/scpu64), written by
 *  Kajtar Zsolt <soci@c64.rulez.org>
 *
 * This file is part of VICE, the Versatile Commodore Emulator.
 * See README for copyright notice.
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 */









#include "vice.h"

#include "scpucart_rename.h"

#include <stdio.h>
#include <string.h>

#include "c64.h"
#include "cia.h"
#include "cmdline.h"
#include "lib.h"
#include "log.h"
#include "machine.h"
#include "mem.h"
#include "resources.h"
#include "scpu64mem.h"
#include "scpu64rom.h"
#include "serial.h"
#include "sid.h"
#include "traps.h"
#include "util.h"

#include "scpucart.h"


void reu_ba_sospendi(int sospeso);

static log_t scpucart_log = LOG_DEFAULT;

int scpucart_active = 0;
static int scpucart_enabled = 0;
static int scpucart_rom_ok = 0;
static int scpucart_inited = 0;

static char *scpucart_rom_name = NULL;
static int scpucart_simm_size = 16;
static int scpucart_jiffy_switch = 1;
static int scpucart_speed_switch = 1;

/* ------------------------------------------------------------------------- */







static const trap_t scpucart_serial_traps[] = {
    { "SerialListen", 0xED24, 0xEDAB, { 0x20, 0x97, 0xEE }, serial_trap_attention, scpu64_trap_read, scpu64_trap_store },
    { "SerialSaListen", 0xED37, 0xEDAB, { 0x20, 0x8E, 0xEE }, serial_trap_attention, scpu64_trap_read, scpu64_trap_store },
    { "SerialSendByte", 0xED41, 0xEDAB, { 0x20, 0x97, 0xEE }, serial_trap_send, scpu64_trap_read, scpu64_trap_store },
    { "SerialReceiveByte", 0xEE14, 0xEDAB, { 0xA9, 0x00, 0x85 }, serial_trap_receive, scpu64_trap_read, scpu64_trap_store },
    { "SerialReady", 0xEEA9, 0xEDAB, { 0xAD, 0x00, 0xDD }, serial_trap_ready, scpu64_trap_read, scpu64_trap_store },
    { NULL, 0, 0, { 0, 0, 0 }, NULL, NULL, NULL }
};

static int scpucart_trappole_sue = 0;

static void scpucart_trappole(void)
{
    const trap_t *p;

    if (scpucart_active && !scpucart_trappole_sue) {
        serial_remove_traps();
        for (p = scpucart_serial_traps; p->func != NULL; p++) {
            traps_add(p);
        }
        scpucart_trappole_sue = 1;
    } else if (!scpucart_active && scpucart_trappole_sue) {
        for (p = scpucart_serial_traps; p->func != NULL; p++) {
            traps_remove(p);
        }
        serial_install_traps();
        scpucart_trappole_sue = 0;
    }
}

static int carica_rom(void)
{
    if (!scpucart_inited) {
        return 0;
    }
    scpucart_rom_ok = (scpu64rom_load_scpu64(scpucart_rom_name) == 0);
    if (!scpucart_rom_ok) {
        log_error(scpucart_log, "ROM della SuperCPU `%s' non caricata: la cartuccia resta spenta.", scpucart_rom_name);
    }
    if (scpucart_trappole_sue) {
        traps_refresh();
    }
    return scpucart_rom_ok ? 0 : -1;
}



extern int emux_c64u __attribute__((weak));

static int set_scpucart_enabled(int val, void *param)
{
    scpucart_enabled = val && !(&emux_c64u != NULL && emux_c64u) ? 1 : 0;

    return 0;
}

static int set_scpucart_rom_name(const char *val, void *param)
{
    if (util_string_set(&scpucart_rom_name, val)) {
        return 0;
    }


    if (carica_rom() < 0 && scpucart_inited && val != NULL && *val != '\0' && strcmp(val, "scpu64") != 0) {
        return -1;
    }
    return 0;
}

static int set_scpucart_simm_size(int val, void *param)
{
    switch (val) {
        case 0:
        case 1:
        case 4:
        case 8:
        case 16:
            break;
        default:
            return -1;
    }
    scpucart_simm_size = val;
    mem_set_simm_size(val);
    return 0;
}

static int set_scpucart_jiffy_switch(int val, void *param)
{
    scpucart_jiffy_switch = val ? 1 : 0;
    mem_set_jiffy_switch(scpucart_jiffy_switch);
    return 0;
}

static int set_scpucart_speed_switch(int val, void *param)
{
    scpucart_speed_switch = val ? 1 : 0;
    mem_set_speed_switch(scpucart_speed_switch);
    return 0;
}

static const resource_string_t resources_string[] = {
    { "SCPU64Name", "scpu64", RES_EVENT_NO, NULL,
      &scpucart_rom_name, set_scpucart_rom_name, NULL },
    RESOURCE_STRING_LIST_END
};

static const resource_int_t resources_int[] = {
    { "SCPU64Cart", 0, RES_EVENT_STRICT, (resource_value_t)0,
      &scpucart_enabled, set_scpucart_enabled, NULL },
    { "SIMMSize", 16, RES_EVENT_NO, NULL,
      &scpucart_simm_size, set_scpucart_simm_size, NULL },
    { "JiffySwitch", 1, RES_EVENT_STRICT, NULL,
      &scpucart_jiffy_switch, set_scpucart_jiffy_switch, NULL },
    { "SpeedSwitch", 1, RES_EVENT_STRICT, NULL,
      &scpucart_speed_switch, set_scpucart_speed_switch, NULL },
    RESOURCE_INT_LIST_END
};

int scpucart_resources_init(void)
{
    scpucart_tavole_alloca();
    if (resources_register_string(resources_string) < 0) {
        return -1;
    }
    return resources_register_int(resources_int);
}

void scpucart_resources_shutdown(void)
{
    lib_free(scpucart_rom_name);
    scpucart_rom_name = NULL;
}

static const cmdline_option_t cmdline_options[] =
{
    { "-scpu64cart", SET_RESOURCE, CMDLINE_ATTRIB_NONE,
      NULL, NULL, "SCPU64Cart", (resource_value_t)1,
      NULL, "Plug in the SuperCPU 64 cartridge (from the next power on)" },
    { "+scpu64cart", SET_RESOURCE, CMDLINE_ATTRIB_NONE,
      NULL, NULL, "SCPU64Cart", (resource_value_t)0,
      NULL, "Take out the SuperCPU 64 cartridge (from the next power on)" },
    { "-scpu64", SET_RESOURCE, CMDLINE_ATTRIB_NEED_ARGS,
      NULL, NULL, "SCPU64Name", NULL,
      "<Name>", "Specify name of SCPU64 ROM image" },
    { "-simmsize", SET_RESOURCE, CMDLINE_ATTRIB_NEED_ARGS,
      NULL, NULL, "SIMMSize", NULL,
      "<value>", "Set SIMM size (0/1/4/8/16MB)" },
    { "-jiffyswitch", SET_RESOURCE, CMDLINE_ATTRIB_NONE,
      NULL, NULL, "JiffySwitch", (resource_value_t)1,
      NULL, "Enable the jiffy switch" },
    { "+jiffyswitch", SET_RESOURCE, CMDLINE_ATTRIB_NONE,
      NULL, NULL, "JiffySwitch", (resource_value_t)0,
      NULL, "Disable the jiffy switch" },
    { "-speedswitch", SET_RESOURCE, CMDLINE_ATTRIB_NONE,
      NULL, NULL, "SpeedSwitch", (resource_value_t)1,
      NULL, "Enable the speed switch" },
    { "+speedswitch", SET_RESOURCE, CMDLINE_ATTRIB_NONE,
      NULL, NULL, "SpeedSwitch", (resource_value_t)0,
      NULL, "Disable the speed switch" },
    CMDLINE_LIST_END
};

int scpucart_cmdline_options_init(void)
{
    return cmdline_register_options(cmdline_options);
}

/* ------------------------------------------------------------------------- */


int scpucart_init(void)
{
    scpucart_log = log_open("SCPUCart");

    mem_initialize_memory();
    scpu64_mem_init();
    scpucart_inited = 1;
    scpucart_rom_ok = (mem_load() == 0);
    mem_set_simm_size(scpucart_simm_size);
    mem_set_jiffy_switch(scpucart_jiffy_switch);
    mem_set_speed_switch(scpucart_speed_switch);

    scpucart_active = scpucart_enabled && scpucart_rom_ok;
    log_message(scpucart_log, "SuperCPU 64 come cartuccia: %s (ROM `%s' %s).",
                scpucart_active ? "accesa" : "spenta", scpucart_rom_name ? scpucart_rom_name : "",
                scpucart_rom_ok ? "caricata" : "non caricata");
    reu_ba_sospendi(scpucart_active);
    scpucart_trappole();
    return 0;
}




void scpucart_powerup(void)
{
    if (!scpucart_inited) {
        return;
    }
    if (scpucart_active != (scpucart_enabled && scpucart_rom_ok)) {
        scpucart_active = scpucart_enabled && scpucart_rom_ok;
        log_message(scpucart_log, "SuperCPU 64 come cartuccia: %s dall'accensione.", scpucart_active ? "accesa" : "spenta");
    }
    reu_ba_sospendi(scpucart_active);
    scpucart_trappole();
}



void scpucart_ram_powerup(void)
{
    if (scpucart_inited) {
        mem_powerup();
    }
}


void scpucart_reset(void)
{
    if (scpucart_active) {
        scpu64_hardware_reset();
    }
}






void scpucart_ospite_a_cicli(int acceso)
{
    static int salvato = 0;
    static int wo1 = 1, wo2 = 1;

    if (machine_context.cia1 == NULL || machine_context.cia2 == NULL) {
        return;
    }
    if (acceso) {
        if (!salvato) {
            wo1 = machine_context.cia1->write_offset;
            wo2 = machine_context.cia2->write_offset;
            salvato = 1;
        }
        machine_context.cia1->write_offset = 0;
        machine_context.cia2->write_offset = 0;
        sid_lettura_a_cicli = 1;
    } else if (salvato) {
        machine_context.cia1->write_offset = wo1;
        machine_context.cia2->write_offset = wo2;
        salvato = 0;
        sid_lettura_a_cicli = 0;
    }
}



int scpucart_rom_presente(void)
{
    return scpucart_rom_ok;
}

void scpucart_shutdown(void)
{
    scpu64_mem_shutdown();
}
