/*
 * scpucart.h - the SuperCPU 64 as a cartridge of the C64 and of the C128.
 *
 * The SuperCPU code is the one of VICE (src/scpu64), written by
 *  Kajtar Zsolt <soci@c64.rulez.org>
 *
 * This file is part of VICE, the Versatile Commodore Emulator.
 * See README for copyright notice.
 */


#ifndef VICE_SCPUCART_H
#define VICE_SCPUCART_H

#include "types.h"


extern int scpucart_active;

extern int scpucart_running;

int scpucart_resources_init(void);
void scpucart_resources_shutdown(void);
int scpucart_cmdline_options_init(void);

int scpucart_init(void);
void scpucart_powerup(void);
void scpucart_reset(void);
void scpucart_shutdown(void);

void scpucart_run_on_reset(void);

void scpucart_ospite_a_cicli(int acceso);

int scpucart_rom_presente(void);

void scpucart_tavole_alloca(void);

void scpucart_maincpu_set_pc(int pc);
void scpucart_maincpu_set_a(int a);
void scpucart_maincpu_set_x(int x);
void scpucart_maincpu_set_y(int y);
void scpucart_maincpu_set_sign(int n);
void scpucart_maincpu_set_zero(int z);
void scpucart_maincpu_set_carry(int c);
void scpucart_maincpu_set_interrupt(int i);
unsigned int scpucart_maincpu_get_pc(void);
unsigned int scpucart_maincpu_get_a(void);
unsigned int scpucart_maincpu_get_x(void);
unsigned int scpucart_maincpu_get_y(void);
unsigned int scpucart_maincpu_get_sp(void);


void scpucart_ram_powerup(void);


void scpucart_maincpu_resync_limits(void);


uint8_t scpucart_mem_read(uint16_t addr);
void scpucart_mem_store(uint16_t addr, uint8_t value);
uint8_t scpucart_mem_dma_read(uint16_t addr);
void scpucart_mem_dma_store(uint16_t addr, uint8_t value);
void scpucart_mem_inject(uint32_t addr, uint8_t value);
void scpucart_mem_inject_key(uint16_t addr, uint8_t value);
void scpucart_mem_get_basic_text(uint16_t *start, uint16_t *end);
void scpucart_mem_set_basic_text(uint16_t start, uint16_t end);
uint8_t scpucart_mem_read_screen(uint16_t addr);
void scpucart_mem_get_screen_parameter(uint16_t *base, uint8_t *rows, uint8_t *columns, int *bank);
void scpucart_mem_get_cursor_parameter(uint16_t *screen_addr, uint8_t *cursor_column, uint8_t *line_length, int *blinking);
uint8_t scpucart_mem_read_without_ultimax(uint16_t addr);
void scpucart_mem_store_without_ultimax(uint16_t addr, uint8_t value);
void scpucart_mem_store_without_romlh(uint16_t addr, uint8_t value);
int scpucart_mem_rom_trap_allowed(uint16_t addr);
void scpucart_mem_pla_config_changed(void);

#endif
