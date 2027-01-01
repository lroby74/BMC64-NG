/*
 * glue1551.c - 1551 glue logic.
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

#include "alarm.h"
#include "drive-writeprotect.h"
#include "drive.h"
#include "drivetypes.h"
#include "glue1551.h"
#include "interrupt.h"
#include "lib.h"
#include "rotation.h"
#include "snapshot.h"
#include "types.h"
#include "drive-sound.h"

/*-----------------------------------------------------------------------*/

#define GLUE1551_ALARM_TICKS_ON   50
#define GLUE1551_ALARM_TICKS_OFF  19950

struct glue1551_s {
    alarm_t *timer_alarm;
    int irq_line;
    unsigned int int_num;
};
typedef struct glue1551_s glue1551_t;

static glue1551_t glue1551[NUM_DISK_UNITS];

/*-----------------------------------------------------------------------*/



static uint8_t old_output_of[NUM_DISK_UNITS];

static void glue_pport_update(diskunit_context_t *drv)
{
    const uint8_t old_output = old_output_of[drv->mynumber];
    uint8_t output, input;

    output = (drv->drive_ram[1] & drv->drive_ram[0])
             | ~(drv->drive_ram[0]);

    /* Stepper motor.  */



    if (((old_output ^ output) & 0x07) && (output & 0x04)) {
        const int step = (int)((output - drv->drives[0]->current_half_track + 3) & 3) - 1;

        if (step != 0) {
            drive_move_head(step, drv->drives[0]);
        }
    }

    /* Motor on/off.  */
    if ((old_output ^ output) & 0x04) {
        drive_sound_update((output & 0x04) ? DRIVE_SOUND_MOTOR_ON : DRIVE_SOUND_MOTOR_OFF, drv->mynumber);
        drv->drives[0]->byte_ready_active = (output & 0x04) ? BRA_MOTOR_ON|BRA_BYTE_READY : 0;
        if (drv->drives[0]->byte_ready_active == (BRA_MOTOR_ON|BRA_BYTE_READY)) {
            rotation_begins(drv->drives[0]);
        }
    }

    /* Drive active LED.  */
    drv->drives[0]->led_status = (output & 0x08) ? 0 : 1;

    if (drv->drives[0]->led_status) {
        drv->drives[0]->led_active_ticks += *(drv->clk_ptr)
                                        - drv->drives[0]->led_last_change_clk;
    }
    drv->drives[0]->led_last_change_clk = *(drv->clk_ptr);

    if ((old_output ^ output) & 0x60) {
        rotation_speed_zone_set((output >> 5) & 0x3, drv->mynumber);
    }

    rotation_rotate_disk(drv->drives[0]);

    input = drive_writeprotect_sense(drv->drives[0])
            | (drv->drives[0]->byte_ready_level ? 0x80 : 0);

    drv->drive_ram[1] = output & (input | ~0x90);

    old_output_of[drv->mynumber] = output;
}

uint8_t glue1551_port0_read(diskunit_context_t *drv)
{
    glue_pport_update(drv);
    return drv->drive_ram[0];
}

uint8_t glue1551_port1_read(diskunit_context_t *drv)
{
    glue_pport_update(drv);
    return drv->drive_ram[1];
}

void glue1551_port0_store(diskunit_context_t *drv, uint8_t value)
{
    drv->drive_ram[0] = value;
    glue_pport_update(drv);
}

void glue1551_port1_store(diskunit_context_t *drv, uint8_t value)
{
    drv->drive_ram[1] = value;
    glue_pport_update(drv);
}

/*-----------------------------------------------------------------------*/

static void glue1551_timer(CLOCK offset, void *data)
{
    diskunit_context_t *drv = (diskunit_context_t *)data;

    if (glue1551[drv->mynumber].irq_line == 0) {
        alarm_set(glue1551[drv->mynumber].timer_alarm, *(drv->clk_ptr)
                  + GLUE1551_ALARM_TICKS_ON - offset);
        interrupt_set_irq(drv->cpu->int_status,
                          glue1551[drv->mynumber].int_num,
                          IK_IRQ, *(drv->clk_ptr));
    } else {
        alarm_set(glue1551[drv->mynumber].timer_alarm, *(drv->clk_ptr)
                  + GLUE1551_ALARM_TICKS_OFF - offset);
        interrupt_set_irq(drv->cpu->int_status,
                          glue1551[drv->mynumber].int_num,
                          0, *(drv->clk_ptr));
    }
    glue1551[drv->mynumber].irq_line ^= 1;
}

void glue1551_init(diskunit_context_t *drv)
{
    char *buffer;

    buffer = lib_msprintf("GLUE1551D%u", drv->mynumber);

    glue1551[drv->mynumber].timer_alarm = alarm_new(drv->cpu->alarm_context,
                                                    buffer, glue1551_timer,
                                                    drv);
    glue1551[drv->mynumber].int_num = interrupt_cpu_status_int_new(
        drv->cpu->int_status, buffer);
    lib_free(buffer);
}

void glue1551_reset(diskunit_context_t *drv)
{
    alarm_unset(glue1551[drv->mynumber].timer_alarm);

    if (drv->type == DRIVE_TYPE_1551) {
        alarm_set(glue1551[drv->mynumber].timer_alarm,
                  *(drv->clk_ptr) + GLUE1551_ALARM_TICKS_OFF);
    }
    glue1551[drv->mynumber].irq_line = 0;




    drv->drives[0]->led_status = (drv->type == DRIVE_TYPE_1551) ? 0 : 1;
    drive_update_ui_status();
}

/*-----------------------------------------------------------------------*/



int glue1551_bmc_scrivi(diskunit_context_t *drv, snapshot_module_t *m)
{
    const glue1551_t *g = &glue1551[drv->mynumber];
    const alarm_t *a = g->timer_alarm;
    const int acceso = a->pending_idx >= 0;

    return (SMW_B(m, (uint8_t)(g->irq_line != 0)) < 0
            || SMW_B(m, old_output_of[drv->mynumber]) < 0
            || SMW_B(m, (uint8_t)acceso) < 0
            || SMW_CLOCK(m, acceso ? a->context->pending_alarms[a->pending_idx].clk - *(drv->clk_ptr) : 0) < 0) ? -1 : 0;
}

int glue1551_bmc_leggi(diskunit_context_t *drv, snapshot_module_t *m)
{
    glue1551_t *g = &glue1551[drv->mynumber];
    uint8_t linea, porta, acceso;
    CLOCK fra;

    if (SMR_B(m, &linea) < 0 || SMR_B(m, &porta) < 0 || SMR_B(m, &acceso) < 0 || SMR_CLOCK(m, &fra) < 0) {
        return -1;
    }
    g->irq_line = linea != 0;
    interrupt_restore_irq(drv->cpu->int_status, (int)g->int_num, g->irq_line);
    if (acceso) {
        alarm_set(g->timer_alarm, *(drv->clk_ptr) + fra);
    } else {
        alarm_unset(g->timer_alarm);
    }
    old_output_of[drv->mynumber] = porta;
    drv->drives[0]->led_status = (porta & 0x08) ? 0 : 1;
    return 0;
}


void glue1551_bmc_senza(diskunit_context_t *drv)
{
    interrupt_cpu_status_t *cs = drv->cpu->int_status;

    cs->nirq = 0;
    cs->global_pending_int &= ~(unsigned int)(IK_IRQ | IK_IRQPEND);
}
