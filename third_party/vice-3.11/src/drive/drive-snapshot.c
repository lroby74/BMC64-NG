/*
 * drive-snapshot.c - Hardware-level disk drive emulation, snapshot module.
 *
 * Written by
 *  Andreas Boose <viceteam@t-online.de>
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

/* #define DEBUG_DRIVESNAPSHOT */

#include "vice.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "archdep.h"
#include "attach.h"
#include "cbmdos.h"
#include "diskconstants.h"
#include "diskimage.h"
#include "diskimage/fsimage-gcr.h"
#include "diskimage/fsimage.h"
#include "drive-snapshot.h"
#include "drive-sound.h"
#include "drive.h"
#include "drivecpu.h"
#include "drivecpu65c02.h"
#include "drivemem.h"
#include "driverom.h"
#include "drivesync.h"
#include "drivetypes.h"
#include "ds1216e.h"
#include "gcr.h"
#include "iecbus.h"
#include "iecdrive.h"
#include "lib.h"
#include "log.h"
#include "machine-bus.h"
#include "machine-drive.h"
#include "resources.h"
#include "rotation.h"
#include "snapshot.h"
#include "types.h"
#include "vdrive-bam.h"
#include "vdrive-snapshot.h"
#include "vdrive.h"
#include "iec/pc8477.h"
#include "iec/wd1770.h"
#include "zfile.h"
#include "p64.h"

#ifdef DEBUG_DRIVESNAPSHOT
#define DBG(x)  printf x
#else
#define DBG(x)
#endif

static log_t drive_snapshot_log = LOG_DEFAULT;

static int drive_snapshot_write_image_module(snapshot_t *s, unsigned int dnr);
static int drive_snapshot_write_gcrimage_module(snapshot_t *s,
                                                unsigned int dnr);
static int drive_snapshot_write_p64image_module(snapshot_t *s,
                                                unsigned int dnr);
static int drive_snapshot_read_image_module(snapshot_t *s, unsigned int dnr);
static int drive_snapshot_read_gcrimage_module(snapshot_t *s, unsigned int dnr, int keep);
static int drive_snapshot_read_p64image_module(snapshot_t *s, unsigned int dnr);
static int drive_snapshot_write_whole_disks(snapshot_t *s, unsigned int unr);
static int drive_snapshot_read_whole_disks(snapshot_t *s, unsigned int unr, unsigned int type_before);
static int drive_snapshot_choose_disk(snapshot_t *s, unsigned int unr, unsigned int type_before, disk_image_t **kept);
static void drive_snapshot_keep_disk(unsigned int unr, disk_image_t *kept);
static int drive_snapshot_write_heads(snapshot_t *s);
static void drive_snapshot_read_heads(snapshot_t *s, const int *has_tde);

/*
    DRIVE 2.0 snapshot module format:

   Type       | Name                        | Description
   ------------------------------------------------------
   BYTE       | has_tde[unit]               |
   BYTE       | has_drives[unit]            |
   DWORD      | sync_factor                 |
   CLOCK      | attach_clk                  |
   BYTE       | byte_ready_level            |
   BYTE       | unit->clock_frequency       |
   WORD       | current_half_track + (side * DRIVE_HALFTRACKS_1571)) |
   CLOCK      | detach_clk                  |
   BYTE       | extend_image_policy         |
   DWORD      | GCR_head_offset             |
   BYTE       | GCR_read                    |
   BYTE       | GCR_write_value             |
   BYTE       | unit->idling_method         |
   BYTE       | unit->parallel_cable        |
   BYTE       | read_only                   |
   DWORD      | rotation_table_ptr[unr]     |
   DWORD      | unit->type                  |
   DWORD      | snap_accum                  |
   CLOCK      | snap_rotation_last_clk      |
   DWORD      | snap_bit_counter            |
   DWORD      | snap_zero_count             |
   WORD       | snap_last_read_data         |
   BYTE       | snap_last_write_data        |
   DWORD      | snap_seed                   |
   DWORD      | snap_speed_zone             |
   DWORD      | snap_ue7_dcba               |
   DWORD      | snap_ue7_counter            |
   DWORD      | snap_uf4_counter            |
   DWORD      | snap_fr_randcount           |
   DWORD      | snap_filter_counter         |
   DWORD      | snap_filter_state           |
   DWORD      | snap_filter_last_state      |
   DWORD      | snap_write_flux             |
   DWORD      | snap_PulseHeadPosition      |
   DWORD      | snap_xorShift32             |
   DWORD      | snap_so_delay               |
   DWORD      | snap_cycle_index            |
   CLOCK      | snap_ref_advance            |
   DWORD      | snap_req_ref_cycles         |
   CLOCK      | attach_detach_clk           |
   BYTE       | byte_ready_edge             |
   BYTE       | byte_ready_active           |
   DOUBLE     | wobble_sin_count            | 2.1+: phase of the speed wobble
*/


/*
   NOTE: some older version apparently looked like this

   Type       | Name                 | Description
   -----------------------------------------------
       DWORD  | SyncFactor           | sync factor main cpu <-> drive cpu
   2 * DWORD  | Accum                |
   2 * CLOCK  | AttachClk            | write protect handling on attach
   2 * DWORD  | BitsMoved            | number of bits moved since last access
   2 * BYTE   | ByteReady            | flag: Byte ready
   2 * BYTE   | ClockFrequency       | current clock frequency
   2 * WORD   | CurrentHalfTrack     | current half track of the r/w head
   2 * CLOCK  | DetachClk            | write protect handling on detach
   2 * BYTE   | DiskID1              | disk ID1
   2 * BYTE   | DiskID2              | disk ID2
   2 * BYTE   | ExtendImagePolicy    | Is extending the disk image allowed
   2 * BYTE   | FinishByte           | flag: Mode changed, finish byte
   2 * DWORD  | GCRHeadOffset        | offset from the begin of the track
   2 * BYTE   | GCRRead              | next value to read from disk
   2 * BYTE   | GCRWriteValue        | next value to write to disk
   2 * BYTE   | IdlingMethod         | What idle methode do we use
   2 * BYTE   | LastMode             | flag: Was the last mode read or write
   2 * BYTE   | ParallelCableEnabled | flag: Is the parallel cable enabed
   2 * BYTE   | ReadOnly             | flag: This disk is read only
   2 * CLOCK  | RotationLastClk      |
   2 * DWORD  | RotationTablePtr     | pointer to the rotation table (offset to the rotation table is saved)
   2 * DWORD  | Type                 | drive type
*/

#define DRIVE_SNAP_MAJOR 2
#define DRIVE_SNAP_MINOR 1






static unsigned int snapshots_read;
static char *temp_name[NUM_DISK_UNITS][NUM_DRIVES];

unsigned int drive_snapshot_count(void)
{
    return snapshots_read;
}

int drive_snapshot_disk_has_no_file(unsigned int unit, unsigned int drv)
{
    const char *name;
    drive_t *drive;

    if (unit < 8 || unit >= 8 + NUM_DISK_UNITS || drv >= NUM_DRIVES) {
        return 0;
    }
    name = file_system_get_disk_name(unit, drv);
    if (name != NULL) {
        return (temp_name[unit - 8][drv] != NULL && strcmp(temp_name[unit - 8][drv], name) == 0) ? 1 : 0;
    }
    drive = diskunit_context[unit - 8]->drives[drv];
    return (drive->image == NULL && (drive->GCR_image_loaded || drive->P64_image_loaded)) ? 2 : 0;
}




static void drive_snapshot_new_model(diskunit_context_t *unit)
{
    const int fd = unit->type == DRIVE_TYPE_2000 || unit->type == DRIVE_TYPE_4000;

    if (fd || unit->type == DRIVE_TYPE_CMDHD) {
        drivecpu65c02_setup_context(unit, 0);
    } else {
        drivecpu_setup_context(unit, 0);
    }
    if (!fd && unit->ds1216 != NULL) {
        ds1216e_destroy(unit->ds1216, unit->rtc_save);
        unit->ds1216 = NULL;
    }
    drive_sound_set_model((int)unit->mynumber, unit->type == DRIVE_TYPE_1581);
}






#define DRIVE_RAM_SNAP_MAJOR 1
#define DRIVE_RAM_SNAP_MINOR 0
static const char *const added_ram[5] = { "Drive%iRAM2000", "Drive%iRAM4000", "Drive%iRAM6000", "Drive%iRAM8000", "Drive%iRAMA000" };

static int drive_snapshot_has_added_ram(unsigned int type)
{
    return type == DRIVE_TYPE_1540 || type == DRIVE_TYPE_1541 || type == DRIVE_TYPE_1541II || type == DRIVE_TYPE_1570 || type == DRIVE_TYPE_1571
           || type == DRIVE_TYPE_1571CR;
}

static int drive_snapshot_write_added_ram(snapshot_t *s, diskunit_context_t *unit)
{
    const int on[5] = { unit->drive_ram2_enabled, unit->drive_ram4_enabled, unit->drive_ram6_enabled, unit->drive_ram8_enabled, unit->drive_rama_enabled };
    char snap_module_name[16];
    snapshot_module_t *m;
    uint8_t banks = 0;
    int i, res;

    if (!drive_snapshot_has_added_ram(unit->type)) {
        return 0;
    }
    sprintf(snap_module_name, "BMCDRAM%u", unit->mynumber);
    m = snapshot_module_create(s, snap_module_name, DRIVE_RAM_SNAP_MAJOR, DRIVE_RAM_SNAP_MINOR);
    if (m == NULL) {
        return -1;
    }
    for (i = 0; i < 5; i++) {
        banks |= (uint8_t)((on[i] ? 1 : 0) << i);
    }
    res = SMW_B(m, banks);
    for (i = 0; i < 5 && res == 0; i++) {
        if (on[i]) {
            res = SMW_BA(m, unit->drive_ram + 0x2000 * (i + 1), 0x2000);
        }
    }
    return (snapshot_module_close(m) < 0) ? -1 : res;
}

static int drive_snapshot_read_added_ram(snapshot_t *s, diskunit_context_t *unit)
{
    uint8_t major_version, minor_version, banks = 0;
    char snap_module_name[16];
    snapshot_module_t *m;
    int i, res;

    if (!drive_snapshot_has_added_ram(unit->type)) {
        return 0;
    }
    sprintf(snap_module_name, "BMCDRAM%u", unit->mynumber);
    m = snapshot_module_open(s, snap_module_name, &major_version, &minor_version);
    if (m == NULL) {
        return 0;
    }
    res = SMR_B(m, &banks);
    for (i = 0; i < 5 && res == 0; i++) {
        const int on = (banks >> i) & 1;
        int now = 0;

        if (resources_get_int_sprintf(added_ram[i], &now, unit->mynumber + 8) == 0 && now != on) {
            resources_set_int_sprintf(added_ram[i], on, unit->mynumber + 8);
        }
        if (on) {
            res = SMR_BA(m, unit->drive_ram + 0x2000 * (i + 1), 0x2000);
        }
    }
    snapshot_module_close(m);
    return res;
}


static void drive_snapshot_flush_mfm(void)
{
    unsigned int unr;

    for (unr = 0; unr < NUM_DISK_UNITS; unr++) {
        wd1770_flush(diskunit_context[unr]->wd1770);
        pc8477_flush(diskunit_context[unr]->pc8477);
    }
}

int drive_snapshot_write_module(snapshot_t *s, int save_disks, int save_roms)
{
    int unr, dnr;
    char snap_module_name[8];
    snapshot_module_t *m;
    uint32_t rotation_table_ptr[NUM_DISK_UNITS];
    int has_tde[NUM_DISK_UNITS];
    int has_drives[NUM_DISK_UNITS];
    int sync_factor;
    diskunit_context_t *unit;
    drive_t *drive;

    /* write vdrive info */
    if (vdrive_snapshot_module_write(s) < 0) {
        return -1;
    }

    drive_gcr_data_writeback_all();
    drive_snapshot_flush_mfm();
    rotation_table_get(rotation_table_ptr); /* FIXME: should this not be per drive rather than unit? */

    for (unr = 0; unr < NUM_DISK_UNITS; unr++) {
        unit = diskunit_context[unr];

        /* write info that is common for one unit */
        sprintf(snap_module_name, "DRIVE%i", 8 + unr);
        m = snapshot_module_create(s, snap_module_name, DRIVE_SNAP_MAJOR, DRIVE_SNAP_MINOR);
        if (m == NULL) {
            return -1;
        }

        has_drives[unr] = drive_is_dualdrive_by_devnr(unr + 8) ? 2 : 1;

        resources_get_int_sprintf("Drive%iTrueEmulation", &has_tde[unr], unr + 8);

        if (0
            || SMW_B(m, (uint8_t)has_tde[unr]) < 0
            || SMW_B(m, (uint8_t)has_drives[unr]) < 0
            ) {
            if (m != NULL) {
                snapshot_module_close(m);
            }
            return -1;
        }

        DBG(("writing snapshot module: '%s' with TDE %s, Drives: %i\n",
             snap_module_name, has_tde[unr] ? "enabled" : "disabled", has_drives[unr]));

        if (has_tde[unr]) {

            /* FIXME: does this really have to go into the drive snapshot? */
            resources_get_int("MachineVideoStandard", &sync_factor);
            if (SMW_DW(m, (uint32_t)sync_factor) < 0) {
                if (m != NULL) {
                    snapshot_module_close(m);
                }
                return -1;
            }

            for (dnr = 0; dnr < has_drives[unr]; dnr++) {
                /* write info for each individual drive */
                drive = unit->drives[dnr];
                DBG(("unit %i drive %d (%p)\n", unr + 8, dnr, (void *)drive));
                if (0
                    || SMW_CLOCK(m, drive->attach_clk) < 0
                    || SMW_B(m, (uint8_t)(drive->byte_ready_level)) < 0
                    || SMW_B(m, (uint8_t)(unit->clock_frequency)) < 0
                    || SMW_W(m, (uint16_t)(drive->current_half_track + (drive->side * DRIVE_HALFTRACKS_1571))) < 0
                    || SMW_CLOCK(m, drive->detach_clk) < 0
                    || SMW_B(m, (uint8_t)(drive->extend_image_policy)) < 0
                    || SMW_DW(m, (uint32_t)(drive->GCR_head_offset)) < 0
                    || SMW_B(m, (uint8_t)(drive->GCR_read)) < 0
                    || SMW_B(m, (uint8_t)(drive->GCR_write_value)) < 0
                    || SMW_B(m, (uint8_t)(unit->idling_method)) < 0
                    || SMW_B(m, (uint8_t)(unit->parallel_cable)) < 0
                    || SMW_B(m, (uint8_t)(drive->read_only)) < 0
                    || SMW_DW(m, (uint32_t)(rotation_table_ptr[unr])) < 0
                    || SMW_DW(m, (uint32_t)(unit->type)) < 0

                    /* rotation */
                    || SMW_DW(m, (uint32_t)(drive->snap_accum)) < 0
                    || SMW_CLOCK(m, drive->snap_rotation_last_clk) < 0
                    || SMW_DW(m, (uint32_t)(drive->snap_bit_counter)) < 0
                    || SMW_DW(m, (uint32_t)(drive->snap_zero_count)) < 0
                    || SMW_W(m, (uint16_t)(drive->snap_last_read_data)) < 0
                    || SMW_B(m, (uint8_t)(drive->snap_last_write_data)) < 0
                    || SMW_DW(m, (uint32_t)(drive->snap_seed)) < 0
                    || SMW_DW(m, (uint32_t)(drive->snap_speed_zone)) < 0
                    || SMW_DW(m, (uint32_t)(drive->snap_ue7_dcba)) < 0
                    || SMW_DW(m, (uint32_t)(drive->snap_ue7_counter)) < 0
                    || SMW_DW(m, (uint32_t)(drive->snap_uf4_counter)) < 0
                    || SMW_DW(m, (uint32_t)(drive->snap_fr_randcount)) < 0
                    || SMW_DW(m, (uint32_t)(drive->snap_filter_counter)) < 0
                    || SMW_DW(m, (uint32_t)(drive->snap_filter_state)) < 0
                    || SMW_DW(m, (uint32_t)(drive->snap_filter_last_state)) < 0
                    || SMW_DW(m, (uint32_t)(drive->snap_write_flux)) < 0
                    || SMW_DW(m, (uint32_t)(drive->snap_PulseHeadPosition)) < 0
                    || SMW_DW(m, (uint32_t)(drive->snap_xorShift32)) < 0
                    || SMW_DW(m, (uint32_t)(drive->snap_so_delay)) < 0
                    || SMW_DW(m, (uint32_t)(drive->snap_cycle_index)) < 0
                    || SMW_CLOCK(m, drive->snap_ref_advance) < 0
                    || SMW_DW(m, (uint32_t)(drive->snap_req_ref_cycles)) < 0
                    || SMW_CLOCK(m, drive->attach_detach_clk) < 0
                    || SMW_B(m, (uint8_t)(drive->byte_ready_edge)) < 0
                    || SMW_B(m, (uint8_t)(drive->byte_ready_active)) < 0
                    || snapshot_module_write_double(m, (double)drive->wobble_sin_count) < 0
                    ) {
                    if (m != NULL) {
                        snapshot_module_close(m);
                    }
                    return -1;
                }
            }
        }

        if (snapshot_module_close(m) < 0) {
            return -1;
        }

    }

    /* save state of drive CPUs to snapshot */
    for (unr = 0; unr < NUM_DISK_UNITS; unr++) {
        if (has_tde[unr]) {
            /* FIXME: what about the second drive of a unit? */
            unit = diskunit_context[unr];

            if (unit->enable) {
                DBG(("drive CPU unit %i\n", unr +8));
                if (unit->type == DRIVE_TYPE_2000 ||
                    unit->type == DRIVE_TYPE_4000 ||
                    unit->type == DRIVE_TYPE_CMDHD) {
                    if (drivecpu65c02_snapshot_write_module(diskunit_context[unr], s) < 0) {
                        return -1;
                    }
                } else {
                    if (drivecpu_snapshot_write_module(diskunit_context[unr], s) < 0) {
                        return -1;
                    }
                }
                if (machine_drive_snapshot_write(diskunit_context[unr], s) < 0) {
                    return -1;
                }
                if (drive_snapshot_write_added_ram(s, unit) < 0) {
                    return -1;
                }
            }
        }
    }

    /* put disk images to snapshot */
    if (save_disks) {
        for (unr = 0; unr < NUM_DISK_UNITS; unr++) {
            /* FIXME: what about the second drive of a unit? */
            /* FIXME: shouldnt we save the image also for vdrive? */
            if (has_tde[unr]) {
                /* FIXME: is this correct? does the submodule save 2 images or do we have to do it here? */
                for (dnr = 0; dnr < has_drives[unr]; dnr++) {
                    drive = diskunit_context[unr]->drives[dnr];
                    DBG(("drive image unit %i drive %i\n", unr + 8, dnr));
                    if (drive->GCR_image_loaded > 0) {
                        DBG(("gcr image unit %i drive %i\n", unr + 8, dnr));
                        if (drive_snapshot_write_gcrimage_module(s, unr) < 0) {
                            return -1;
                        }
                    } else if (drive->P64_image_loaded > 0) {
                        DBG(("p64 image unit %i drive %i\n", unr + 8, dnr));
                        if (drive_snapshot_write_p64image_module(s, unr) < 0) {
                            return -1;
                        }
                    } else if (dnr == 0 || diskunit_context[unr]->drives[0]->image == NULL) {

                        DBG(("common image unit %i drive %i\n", unr + 8, dnr));
                        if (drive_snapshot_write_image_module(s, unr) < 0) {
                            return -1;
                        }
                    }
                }
                if (drive_snapshot_write_whole_disks(s, unr) < 0) {
                    return -1;
                }
            }
        }
    }


    if (save_disks && drive_snapshot_write_heads(s) < 0) {
        return -1;
    }

    /* put drive roms to snapshot */
    for (unr = 0; unr < NUM_DISK_UNITS; unr++) {
        if (has_tde[unr]) {
            unit =  diskunit_context[unr];
            drive = unit->drives[0];

            if (save_roms && unit->enable) {
                DBG(("drive ROM unit %i\n", unr + 8));
                if (driverom_snapshot_write(s, drive) < 0) {
                    return -1;
                }
            }
        }
    }

    return 0;
}

int drive_snapshot_read_module(snapshot_t *s)
{
    uint8_t major_version, minor_version;
    int unr, dnr;
    snapshot_module_t *m;
    char snap_module_name[8];
    uint32_t rotation_table_ptr[NUM_DISK_UNITS];
    int has_tde[NUM_DISK_UNITS];
    CLOCK attach_clk[NUM_DISK_UNITS][NUM_DRIVES];
    CLOCK detach_clk[NUM_DISK_UNITS][NUM_DRIVES];
    CLOCK attach_detach_clk[NUM_DISK_UNITS][NUM_DRIVES];
    int sync_factor;
    drive_t *drive;
    diskunit_context_t *unit;
    int half_track[NUM_DISK_UNITS][NUM_DRIVES];
    int has_drives[NUM_DISK_UNITS];
    unsigned int head_offset[NUM_DISK_UNITS][NUM_DRIVES];
    int whole_disks[NUM_DISK_UNITS];
    unsigned int type_before[NUM_DISK_UNITS];
    disk_image_t *kept[NUM_DISK_UNITS];
    struct {
        float wobble_sin_count;
        unsigned int byte_ready_level;
        unsigned int byte_ready_edge;
        int byte_ready_active;
        uint8_t GCR_read;
        uint8_t GCR_write_value;
    } under_head[NUM_DISK_UNITS][NUM_DRIVES];

    drive_gcr_data_writeback_all();
    drive_snapshot_flush_mfm();
    snapshots_read++;
    for (unr = 0; unr < NUM_DISK_UNITS; unr++) {
        type_before[unr] = diskunit_context[unr]->type;
        kept[unr] = NULL;
    }

    for (unr = 0; unr < NUM_DISK_UNITS; unr++) {
        unit = diskunit_context[unr];

        /* read info that is common for one unit */
        sprintf(snap_module_name, "DRIVE%i", 8 + unr);
        m = snapshot_module_open(s, snap_module_name, &major_version, &minor_version);
        if (m == NULL) {
            /* If this module is not found true emulation is off.  */
            /*resources_set_int("DriveTrueEmulation", 0);*/
            resources_set_int_sprintf("Drive%iTrueEmulation", 0, unr + 8);
            has_tde[unr] = 0;
            continue;
        }

        /* reject snapshot modules newer than what we can handle (this VICE is too old) */
        if (snapshot_version_is_bigger(major_version, minor_version, DRIVE_SNAP_MAJOR, DRIVE_SNAP_MINOR)) {
            snapshot_set_error(SNAPSHOT_MODULE_HIGHER_VERSION);
            snapshot_module_close(m);
            return -1;
        }

        /* reject snapshot modules older than what we can handle (the snapshot is too old) */
        if (snapshot_version_is_smaller(major_version, minor_version, DRIVE_SNAP_MAJOR, 0)) {
            snapshot_set_error(SNAPSHOT_MODULE_INCOMPATIBLE);
            snapshot_module_close(m);
            return -1;
        }

        if (0
            || SMR_B_INT(m, &has_tde[unr]) < 0
            || SMR_B_INT(m, &has_drives[unr]) < 0
            ) {
            snapshot_module_close(m);
            return -1;
        }
        if (has_drives[unr] < 1 || has_drives[unr] > NUM_DRIVES) {
            snapshot_module_close(m);
            return -1;
        }
        if (has_drives[unr] < 1 || has_drives[unr] > NUM_DRIVES) {
            snapshot_module_close(m);
            return -1;
        }
        resources_set_int_sprintf("Drive%iTrueEmulation", has_tde[unr], unr + 8);

        DBG(("reading snapshot module: '%s' with TDE %s, Drives: %i\n",
             snap_module_name, has_tde[unr] ? "enabled" : "disabled", has_drives[unr]));

        if (has_tde[unr]) {

            /* FIXME: does this really have to go into the drive snapshot? */
            if (SMR_DW_INT(m, &sync_factor) < 0) {
                snapshot_module_close(m);
                return -1;
            }

            for (dnr = 0; dnr < has_drives[unr]; dnr++) {
                /* read info for each individual drive */
                drive = unit->drives[dnr];
                DBG(("unit %i drive %d (%p)\n", unr + 8, dnr, (void *)drive));

                if (0
                    || SMR_CLOCK(m, &(attach_clk[unr][dnr])) < 0
                    || SMR_B_INT(m, (int *)&(drive->byte_ready_level)) < 0
                    || SMR_B_INT(m, &(unit->clock_frequency)) < 0
                    || SMR_W_INT(m, &half_track[unr][dnr]) < 0
                    || SMR_CLOCK(m, &(detach_clk[unr][dnr])) < 0
                    || SMR_B_INT(m, &(drive->extend_image_policy)) < 0
                    || SMR_DW_UINT(m, &(drive->GCR_head_offset)) < 0
                    || SMR_B(m, &(drive->GCR_read)) < 0
                    || SMR_B(m, &(drive->GCR_write_value)) < 0
                    || SMR_B_INT(m, &(unit->idling_method)) < 0
                    || SMR_B_INT(m, &(unit->parallel_cable)) < 0
                    || SMR_B_INT(m, &(drive->read_only)) < 0
                    || SMR_DW(m, &rotation_table_ptr[unr]) < 0
                    || SMR_DW_UINT(m, &(unit->type)) < 0

                    || SMR_DW_UL(m, &(drive->snap_accum)) < 0
                    || SMR_CLOCK(m, &(drive->snap_rotation_last_clk)) < 0
                    || SMR_DW_INT(m, &(drive->snap_bit_counter)) < 0
                    || SMR_DW_INT(m, &(drive->snap_zero_count)) < 0
                    || SMR_W_INT(m, &(drive->snap_last_read_data)) < 0
                    || SMR_B(m, &(drive->snap_last_write_data)) < 0
                    || SMR_DW_INT(m, &(drive->snap_seed)) < 0
                    || SMR_DW(m, &(drive->snap_speed_zone)) < 0
                    || SMR_DW(m, &(drive->snap_ue7_dcba)) < 0
                    || SMR_DW(m, &(drive->snap_ue7_counter)) < 0
                    || SMR_DW(m, &(drive->snap_uf4_counter)) < 0
                    || SMR_DW(m, &(drive->snap_fr_randcount)) < 0
                    || SMR_DW(m, &(drive->snap_filter_counter)) < 0
                    || SMR_DW(m, &(drive->snap_filter_state)) < 0
                    || SMR_DW(m, &(drive->snap_filter_last_state)) < 0
                    || SMR_DW(m, &(drive->snap_write_flux)) < 0
                    || SMR_DW(m, &(drive->snap_PulseHeadPosition)) < 0
                    || SMR_DW(m, &(drive->snap_xorShift32)) < 0
                    || SMR_DW(m, &(drive->snap_so_delay)) < 0
                    || SMR_DW(m, &(drive->snap_cycle_index)) < 0
                    || SMR_CLOCK(m, &(drive->snap_ref_advance)) < 0
                    || SMR_DW(m, &(drive->snap_req_ref_cycles)) < 0
                    || SMR_CLOCK(m, &(attach_detach_clk[unr][dnr])) < 0
                    || SMR_B_INT(m, (int *)&(drive->byte_ready_edge)) < 0
                    || SMR_B_INT(m, (int *)&(drive->byte_ready_active)) < 0
                    ) {
                    snapshot_module_close(m);
                    return -1;
                }

                /* snapshots older than 2.1 keep the current phase */
                if (!snapshot_version_is_smaller(major_version, minor_version, 2, 1)) {
                    double wobble;

                    if (snapshot_module_read_double(m, &wobble) < 0
                        || !(wobble >= 0.0 && wobble <= 7.0)) {
                        snapshot_module_close(m);
                        return -1;
                    }
                    drive->wobble_sin_count = (float)wobble;
                }
                /* drive_set_half_track() below rescales the offset */
                head_offset[unr][dnr] = drive->GCR_head_offset;
            }
        }
        snapshot_module_close(m);
        m = NULL;
    }



    for (unr = 0; unr < NUM_DISK_UNITS; unr++) {
        for (dnr = 0; dnr < NUM_DRIVES; dnr++) {
            drive = diskunit_context[unr]->drives[dnr];
            under_head[unr][dnr].wobble_sin_count = drive->wobble_sin_count;
            under_head[unr][dnr].byte_ready_level = drive->byte_ready_level;
            under_head[unr][dnr].byte_ready_edge = drive->byte_ready_edge;
            under_head[unr][dnr].byte_ready_active = drive->byte_ready_active;
            under_head[unr][dnr].GCR_read = drive->GCR_read;
            under_head[unr][dnr].GCR_write_value = drive->GCR_write_value;
        }
    }

    for (unr = 0; unr < NUM_DISK_UNITS; unr++) {
        if (has_tde[unr]) {
            unit = diskunit_context[unr];
            switch (unit->type) {
                case DRIVE_TYPE_1540:
                case DRIVE_TYPE_1541:
                case DRIVE_TYPE_1541II:
                case DRIVE_TYPE_1551:
                case DRIVE_TYPE_1570:
                case DRIVE_TYPE_1571:
                case DRIVE_TYPE_1571CR:
                case DRIVE_TYPE_1581:
                case DRIVE_TYPE_2000:
                case DRIVE_TYPE_4000:
                case DRIVE_TYPE_CMDHD:
                case DRIVE_TYPE_2031:
                case DRIVE_TYPE_1001:
                case DRIVE_TYPE_2040:
                case DRIVE_TYPE_3040:
                case DRIVE_TYPE_4040:
                case DRIVE_TYPE_8050:
                case DRIVE_TYPE_8250:
                case DRIVE_TYPE_9000:
                    unit->enable = 1;

                    if (unit->type != type_before[unr]) {
                        drive_snapshot_new_model(unit);
                    }
                    if ((unit->type == DRIVE_TYPE_2000 || unit->type == DRIVE_TYPE_4000) && unit->ds1216 == NULL) {
                        char *rtc_device = lib_msprintf("FD%d", unr + 8);

                        unit->ds1216 = ds1216e_init(rtc_device);
                        unit->ds1216->hours12 = 1;
                        lib_free(rtc_device);
                    }


                    rotation_init((unit->clock_frequency == 2) ? 1 : 0, unr);
                    drivesync_factor(unit);
                    machine_drive_rom_setup_image(unr);
                    drivemem_init(unit);
                    resources_set_int_sprintf("Drive%iIdleMethod", unit->idling_method, unr + 8);
                    driverom_initialize_traps(unit);
                    drive_set_active_led_color(unit->type, unr);
                    machine_bus_status_drivetype_set(8 + unr, 1);
                    if (drive_snapshot_read_added_ram(s, unit) < 0) {
                        return -1;
                    }
                    break;
                case DRIVE_TYPE_NONE:
                    drive_disable(unit);
                    machine_bus_status_drivetype_set(8 + unr, 0);
                    break;
                default:
                    return -1;
            }
        }
    }




    for (unr = 0; unr < NUM_DISK_UNITS; unr++) {
        if (has_tde[unr] && drive_snapshot_choose_disk(s, unr, type_before[unr], &kept[unr]) < 0) {
            return -1;
        }
        whole_disks[unr] = has_tde[unr] ? drive_snapshot_read_whole_disks(s, unr, type_before[unr]) : 0;
        if (whole_disks[unr] < 0) {
            return -1;
        }
    }

    /* Clear parallel cable before undumping parallel port values.  */
    DBG(("set parallel cables\n"));
    for (unr = 0; unr < DRIVE_PC_NUM; unr++) {
        parallel_cable_drive_write(unr, 0xff, PARALLEL_WRITE, 0);
        parallel_cable_drive_write(unr, 0xff, PARALLEL_WRITE, 1);
    }

    /* get state of drive CPUs */
    for (unr = 0; unr < NUM_DISK_UNITS; unr++) {
        if (has_tde[unr]) {
            /* FIXME: what about the second drive of a unit? */
            unit = diskunit_context[unr];

            if (unit->enable) {
                DBG(("drive CPU unit %i\n", unr +8));
                if (unit->type == DRIVE_TYPE_2000 ||
                    unit->type == DRIVE_TYPE_4000 ||
                    unit->type == DRIVE_TYPE_CMDHD) {
                    if (drivecpu65c02_snapshot_read_module(diskunit_context[unr], s) < 0) {
                        return -1;
                    }
                } else {
                    if (drivecpu_snapshot_read_module(diskunit_context[unr], s) < 0) {
                        return -1;
                    }
                }
                if (machine_drive_snapshot_read(diskunit_context[unr], s) < 0) {
                    return -1;
                }
            }
        }
    }



    DBG(("set the rotation tables\n"));
    rotation_table_set(rotation_table_ptr);
    for (unr = 0; unr < NUM_DISK_UNITS; unr++) {
        for (dnr = 0; dnr < NUM_DRIVES; dnr++) {
            drive = diskunit_context[unr]->drives[dnr];
            drive->wobble_sin_count = under_head[unr][dnr].wobble_sin_count;
            drive->byte_ready_level = under_head[unr][dnr].byte_ready_level;
            drive->byte_ready_edge = under_head[unr][dnr].byte_ready_edge;
            drive->byte_ready_active = under_head[unr][dnr].byte_ready_active;
            drive->GCR_read = under_head[unr][dnr].GCR_read;
            drive->GCR_write_value = under_head[unr][dnr].GCR_write_value;
        }
    }

    /* get image(s) */
    for (unr = 0; unr < NUM_DISK_UNITS; unr++) {
        /* FIXME: what about the second drive of a unit? */
        /* FIXME: shouldnt we save the image also for vdrive? */
        if (has_tde[unr]) {
            /* FIXME: is this correct? does the submodule save 2 images or do we have to do it here? */
            for (dnr = 0; dnr < has_drives[unr]; dnr++) {
                DBG(("drive image unit %i drive %i\n", unr + 8, dnr));
                if ((!whole_disks[unr] && drive_snapshot_read_image_module(s, unr) < 0)
                    || drive_snapshot_read_gcrimage_module(s, unr, kept[unr] != NULL) < 0
                    || drive_snapshot_read_p64image_module(s, unr) < 0) {
                    return -1;
                }
            }
            drive_snapshot_keep_disk(unr, kept[unr]);
        }
    }

    drive_snapshot_read_heads(s, has_tde);

    /* get drive roms */
    for (unr = 0; unr < NUM_DISK_UNITS; unr++) {
        if (has_tde[unr]) {
            unit =  diskunit_context[unr];
            drive = unit->drives[0];
            if (/*save_roms &&*/ unit->enable) {
                DBG(("drive ROM unit %i\n", unr + 8));
                if (driverom_snapshot_read(s, drive) < 0) {
                    return -1;
                }
            }
        }
    }

    for (unr = 0; unr < NUM_DISK_UNITS; unr++) {
        unit = diskunit_context[unr];

        if (unit->type != DRIVE_TYPE_NONE) {
            /* drive_enable() resyncs stop_clk to the drive clock, keep the
               one read from the snapshot */
            CLOCK stop_clk = unit->cpu->stop_clk;

            DBG(("enable drive %d\n", 8 + unr));
            drive_enable(diskunit_context[unr]);
            /* the clocks are only in the snapshot with true drive emulation */
            if (has_tde[unr]) {
                unit->cpu->stop_clk = stop_clk;
                for (dnr = 0; dnr < has_drives[unr]; dnr++) {
                    drive = unit->drives[dnr];
                    drive->attach_clk = attach_clk[unr][dnr];
                    drive->stepper_last_change_clk = (CLOCK)0;
                    drive->stepper_undo = 0;
                    drive->stepper_busy = 0;
                    drive->stepper_due_clk = (CLOCK)0;
                    drive->stepper_noise_clk = (CLOCK)0;
                    drive->detach_clk = detach_clk[unr][dnr];
                    drive->attach_detach_clk = attach_detach_clk[unr][dnr];
                }
            }
        }
    }

    for (unr = 0; unr < NUM_DISK_UNITS; unr++) {
        unit = diskunit_context[unr];
        /* FIXME: what about the current track in a virtual drive? */
        if (has_tde[unr]) {
            for (dnr = 0; dnr < has_drives[unr]; dnr++) {
                int side = 0;
                int ht = half_track[unr][dnr];

                drive = unit->drives[dnr];
                if (unit->type == DRIVE_TYPE_1570
                    || unit->type == DRIVE_TYPE_1571
                    || unit->type == DRIVE_TYPE_1571CR) {
                    if (ht > (DRIVE_HALFTRACKS_1571 + 1)) {
                        side = 1;
                        ht -= DRIVE_HALFTRACKS_1571;
                    }
                }
                DBG(("set half track for drive %d:%d\n", 8 + unr, dnr));
                drive_set_half_track(ht, side, drive);
                /* the stored head position belongs to the stored track already,
                   it is a bit offset into the current track */
                if (drive->GCR_current_track_size != 0
                    && head_offset[unr][dnr] >= (drive->GCR_current_track_size << 3)) {
                    return -1;
                }
                drive->GCR_head_offset = head_offset[unr][dnr];
            }
            resources_set_int("MachineVideoStandard", sync_factor);
        }
    }

    /* stop currently active drive sounds (bug #3539422)
     * FIXME: when the drive sound emulation becomes more precise, we might
     *        want/need to save a snapshot of its current state too
     */
    drive_sound_stop();
    DBG(("update IEC ports\n"));
    iec_update_ports_embedded();
    DBG(("update drive ui\n"));
    drive_update_ui_status();

    DBG(("read vdrive snapshot module\n"));
    if (vdrive_snapshot_module_read(s) < 0) {
        return -1;
    }

    DBG(("drive_snapshot_read_module done\n"));
    return 0;
}

/* -------------------------------------------------------------------- */
/* read/write "normal" disk image snapshot module */

#define IMAGE_SNAP_MAJOR 1
#define IMAGE_SNAP_MINOR 0

/*
 * This image format is pretty simple:
 *
 * WORD Type            Disk image type (1581, 8050, 8250)
 * 256 * blocks(disk image type) BYTE
 *                      disk image
 *
 */

static int drive_snapshot_write_image_module(snapshot_t *s, unsigned int dnr)
{
    char snap_module_name[10];
    snapshot_module_t *m;
    uint8_t sector_data[0x100];
    uint16_t word;
    disk_addr_t dadr;
    int rc;
    drive_t *drive;

    /* TODO: drive 1? */
    drive = diskunit_context[dnr]->drives[0];

    if (drive->image == NULL || diskunit_context[dnr]->type == DRIVE_TYPE_CMDHD) {
        sprintf(snap_module_name, "NOIMAGE%u", dnr);
    } else {
        sprintf(snap_module_name, "IMAGE%u", dnr);
    }

    m = snapshot_module_create(s, snap_module_name, IMAGE_SNAP_MAJOR,
                               IMAGE_SNAP_MINOR);
    if (m == NULL) {
        return -1;
    }

    if (drive->image == NULL || diskunit_context[dnr]->type == DRIVE_TYPE_CMDHD) {
        if (snapshot_module_close(m) < 0) {
            return -1;
        }

        return 0;
    }

    word = drive->image->type;
    SMW_W(m, word);

    /* we use the return code to step through the tracks. So we do not
       need any geometry info. */
    for (dadr.track = 1;; dadr.track++) {
        rc = 0;
        for (dadr.sector = 0;; dadr.sector++) {
            rc = disk_image_read_sector(drive->image, sector_data, &dadr);
            if (rc == 0) {
                SMW_BA(m, sector_data, 0x100);
            } else {
                break;
            }
        }
        if (dadr.sector == 0) {
            break;
        }
    }

    if (snapshot_module_close(m) < 0) {
        return -1;
    }
    return 0;
}








#define WHOLE_DISK_SNAP_MAJOR 1
#define WHOLE_DISK_SNAP_MINOR 0
#define WHOLE_DISK_BLOCK      0x4000

static int whole_disk_type(unsigned int type)
{
    switch (type) {
        case DISK_IMAGE_TYPE_D81:
        case DISK_IMAGE_TYPE_D80:
        case DISK_IMAGE_TYPE_D82:
        case DISK_IMAGE_TYPE_D90:
        case DISK_IMAGE_TYPE_D1M:
        case DISK_IMAGE_TYPE_D2M:
        case DISK_IMAGE_TYPE_D4M:
            return 1;
    }
    return 0;
}

static int drive_snapshot_write_whole_disks(snapshot_t *s, unsigned int unr)
{
    unsigned int dnr;

    for (dnr = 0; dnr < NUM_DRIVES; dnr++) {
        disk_image_t *image = vdrive_get_image(file_system_get_vdrive(unr + 8), dnr);
        snapshot_module_t *m;
        char snap_module_name[16];
        uint8_t *block;
        FILE *fd;
        long left = 0;
        int res = 0;

        if (image == NULL || image->device != DISK_IMAGE_DEVICE_FS || !whole_disk_type(image->type)) {
            continue;
        }

        fd = disk_image_fsimage_fd_get(image);
        if (fd == NULL || fseek(fd, 0, SEEK_END) < 0 || (left = ftell(fd)) <= 0 || fseek(fd, 0, SEEK_SET) < 0) {
            log_error(drive_snapshot_log, "Could not read the disk image of unit %u:%u", unr + 8, dnr);
            return -1;
        }

        sprintf(snap_module_name, "BMCDISK%u.%u", unr, dnr);
        m = snapshot_module_create(s, snap_module_name, WHOLE_DISK_SNAP_MAJOR, WHOLE_DISK_SNAP_MINOR);
        if (m == NULL) {
            return -1;
        }
        block = lib_malloc(WHOLE_DISK_BLOCK);
        if (SMW_W(m, (uint16_t)image->type) < 0) {
            res = -1;
        }
        while (res == 0 && left > 0) {
            unsigned int n = (left > WHOLE_DISK_BLOCK) ? WHOLE_DISK_BLOCK : (unsigned int)left;

            if (fread(block, n, 1, fd) < 1) {
                log_error(drive_snapshot_log, "Could not read the disk image of unit %u:%u", unr + 8, dnr);
                res = -1;
            } else if (SMW_BA(m, block, n) < 0) {
                res = -1;
            }
            left -= (long)n;
        }
        lib_free(block);
        if (snapshot_module_close(m) < 0 || res < 0) {
            return -1;
        }
    }
    return 0;
}


static int drive_snapshot_disk_from_module(snapshot_module_t *m, unsigned int unr, unsigned int dnr)
{
    uint32_t left = snapshot_module_get_remaining(m);
    char *filename = NULL;
    char *request_str;
    uint8_t *block;
    FILE *fp;
    int res = 0;

    if (left < 0x100) {
        return -1;
    }

    fp = archdep_mkstemp_fd(&filename, MODE_WRITE);
    if (fp == NULL) {
        log_error(drive_snapshot_log, "Could not create temporary file!");
        return -1;
    }

    block = lib_malloc(WHOLE_DISK_BLOCK);
    while (res == 0 && left > 0) {
        unsigned int n = (left > WHOLE_DISK_BLOCK) ? WHOLE_DISK_BLOCK : (unsigned int)left;

        if (SMR_BA(m, block, n) < 0 || fwrite(block, n, 1, fp) < 1) {
            res = -1;
        }
        left -= n;
    }
    lib_free(block);
    if (fclose(fp) != 0) {
        res = -1;
    }

    if (res < 0) {
        log_error(drive_snapshot_log, "Could not write the temporary file %s", filename);
    } else if (file_system_attach_disk(unr + 8, dnr, filename) < 0) {
        log_error(drive_snapshot_log, "Invalid Disk Image");
        res = -1;
    }
    if (res < 0) {
        archdep_remove(filename);
    } else {
        lib_free(temp_name[unr][dnr]);
        temp_name[unr][dnr] = lib_strdup(filename);
        request_str = lib_msprintf("Disk image unit #%u imported from snapshot",
                                   unr + 8);
        if (zfile_close_action(filename, ZFILE_DEL, request_str) < 0) {
            log_warning(drive_snapshot_log, "Temporary file %s will not be deleted.", filename);
        }
        lib_free(request_str);
    }
    lib_free(filename);
    return res;
}

static int drive_snapshot_has_module(snapshot_t *s, const char *name, unsigned int unr)
{
    uint8_t major_version, minor_version;
    char snap_module_name[16];
    snapshot_module_t *m;

    sprintf(snap_module_name, "%s%u", name, unr);
    m = snapshot_module_open(s, snap_module_name, &major_version, &minor_version);
    if (m == NULL) {
        return 0;
    }
    snapshot_module_close(m);
    return 1;
}


static int drive_snapshot_attach_again(unsigned int unr, unsigned int dnr)
{
    char *name = lib_strdup(file_system_get_disk_name(unr + 8, dnr));
    int res;

    file_system_detach_disk(unr + 8, dnr);
    res = file_system_attach_disk(unr + 8, dnr, name);
    if (res < 0) {
        log_error(drive_snapshot_log, "Unit %u:%u: could not attach %s again", unr + 8, dnr, name);
    }
    lib_free(name);
    return res;
}


static int drive_snapshot_open_whole_disk(snapshot_t *s, unsigned int unr, unsigned int dnr, snapshot_module_t **m, uint16_t *type)
{
    uint8_t major_version, minor_version;
    char snap_module_name[16];

    sprintf(snap_module_name, "BMCDISK%u.%u", unr, dnr);
    *m = snapshot_module_open(s, snap_module_name, &major_version, &minor_version);
    if (*m == NULL) {
        return 0;
    }
    if (snapshot_version_is_bigger(major_version, minor_version, WHOLE_DISK_SNAP_MAJOR, WHOLE_DISK_SNAP_MINOR)) {
        snapshot_set_error(SNAPSHOT_MODULE_HIGHER_VERSION);
    } else if (SMR_W(*m, type) == 0 && whole_disk_type(*type)) {
        return 1;
    }
    snapshot_module_close(*m);
    return -1;
}


static int drive_snapshot_same_whole_disk(snapshot_module_t *m, unsigned int unr, unsigned int dnr, unsigned int type)
{
    disk_image_t *image = vdrive_get_image(file_system_get_vdrive(unr + 8), dnr);
    uint32_t left = snapshot_module_get_remaining(m);
    uint8_t *block;
    FILE *fd;
    int same = 1;

    if (image == NULL || image->device != DISK_IMAGE_DEVICE_FS || image->type != type) {
        return 0;
    }
    fd = disk_image_fsimage_fd_get(image);
    if (fd == NULL || fseek(fd, 0, SEEK_END) < 0 || ftell(fd) != (long)left || fseek(fd, 0, SEEK_SET) < 0) {
        return 0;
    }
    block = lib_malloc(2 * WHOLE_DISK_BLOCK);
    while (same && left > 0) {
        unsigned int n = (left > WHOLE_DISK_BLOCK) ? WHOLE_DISK_BLOCK : (unsigned int)left;

        same = fread(block, n, 1, fd) == 1 && SMR_BA(m, block + WHOLE_DISK_BLOCK, n) == 0 && memcmp(block, block + WHOLE_DISK_BLOCK, n) == 0;
        left -= n;
    }
    lib_free(block);
    return same;
}


static int drive_snapshot_read_whole_disks(snapshot_t *s, unsigned int unr, unsigned int type_before)
{
    snapshot_module_t *m;
    uint16_t type;
    unsigned int dnr;

    if (!drive_snapshot_has_module(s, "NOIMAGE", unr)) {
        return 0;
    }

    for (dnr = 0; dnr < NUM_DRIVES; dnr++) {
        int res = drive_snapshot_open_whole_disk(s, unr, dnr, &m, &type);

        if (res < 0) {
            return -1;
        }
        if (res > 0) {
            int same = drive_snapshot_same_whole_disk(m, unr, dnr, type);

            snapshot_module_close(m);
            if (same && (type_before == diskunit_context[unr]->type || drive_snapshot_attach_again(unr, dnr) == 0)) {
                continue;
            }
        }
        /* do not detach an existing DHD image as they aren't saved in the snapshot */
        if (dnr != 0 || diskunit_context[unr]->type != DRIVE_TYPE_CMDHD) {
            file_system_detach_disk(unr + 8, dnr);
        }
        if (res > 0) {
            res = drive_snapshot_open_whole_disk(s, unr, dnr, &m, &type);
            if (res > 0) {
                res = drive_snapshot_disk_from_module(m, unr, dnr);
                snapshot_module_close(m);
            }
            if (res < 0) {
                return -1;
            }
        }
    }
    return 1;
}



static int drive_snapshot_write_heads(snapshot_t *s)
{
    snapshot_module_t *m = snapshot_module_create(s, "BMCDRIVE", 1, 0);
    int unr, dnr, res = 0;

    if (m == NULL) {
        return -1;
    }
    for (unr = 0; unr < NUM_DISK_UNITS; unr++) {
        for (dnr = 0; dnr < NUM_DRIVES; dnr++) {
            if (SMW_B(m, (uint8_t)(diskunit_context[unr]->drives[dnr]->complicated_image_loaded ? 1 : 0)) < 0) {
                res = -1;
            }
        }
    }
    return (snapshot_module_close(m) < 0) ? -1 : res;
}

static void drive_snapshot_read_heads(snapshot_t *s, const int *has_tde)
{
    uint8_t major_version, minor_version, b;
    snapshot_module_t *m = snapshot_module_open(s, "BMCDRIVE", &major_version, &minor_version);
    int unr, dnr;

    if (m == NULL) {
        return;
    }
    for (unr = 0; unr < NUM_DISK_UNITS; unr++) {
        for (dnr = 0; dnr < NUM_DRIVES; dnr++) {
            if (SMR_B(m, &b) < 0) {
                snapshot_module_close(m);
                return;
            }
            if (has_tde[unr] && diskunit_context[unr]->drives[dnr]->GCR_image_loaded) {
                diskunit_context[unr]->drives[dnr]->complicated_image_loaded = b ? 1 : 0;
            }
        }
    }
    snapshot_module_close(m);
}

static int drive_snapshot_read_image_module(snapshot_t *s, unsigned int dnr)
{
    uint8_t major_version, minor_version;
    snapshot_module_t *m;
    char snap_module_name[10];
    uint16_t word;
    int res;

    /* TODO: drive 1? */


    sprintf(snap_module_name, "IMAGE%u", dnr);

    m = snapshot_module_open(s, snap_module_name,
                             &major_version, &minor_version);
    if (m == NULL) {
        return 0;
    }

    /* reject snapshot modules newer than what we can handle (this VICE is too old) */
    if (snapshot_version_is_bigger(major_version, minor_version, IMAGE_SNAP_MAJOR, IMAGE_SNAP_MINOR)) {
        snapshot_set_error(SNAPSHOT_MODULE_HIGHER_VERSION);
        snapshot_module_close(m);
        return -1;
    }

    /* reject snapshot modules older than what we can handle (the snapshot is too old) */
    if (snapshot_version_is_smaller(major_version, minor_version, IMAGE_SNAP_MAJOR, IMAGE_SNAP_MINOR)) {
        snapshot_set_error(SNAPSHOT_MODULE_INCOMPATIBLE);
        snapshot_module_close(m);
        return -1;
    }

    if (SMR_W(m, &word) < 0) {
        snapshot_module_close(m);
        return -1;
    }

    if (!whole_disk_type(word)) {
        log_error(drive_snapshot_log,
                  "Snapshot of disk image unknown (type %d)",
                  (int)word);
        snapshot_module_close(m);
        return -1;
    }


    res = drive_snapshot_disk_from_module(m, dnr, 0);
    snapshot_module_close(m);

    return res;
}

/* -------------------------------------------------------------------- */
/* read/write GCR disk image snapshot module */

#define GCRIMAGE_SNAP_MAJOR 3
#define GCRIMAGE_SNAP_MINOR 1


#define GCRIMAGE_HALF_TRACKS  (MAX_TRACKS_1571 * 2)

static int drive_snapshot_write_gcrimage_module(snapshot_t *s, unsigned int dnr)
{
    char snap_module_name[10];
    snapshot_module_t *m;
    uint8_t *data;
    unsigned int i;
    drive_t *drive;
    uint32_t num_half_tracks, track_size;

    drive = diskunit_context[dnr]->drives[0];
    sprintf(snap_module_name, "GCRIMAGE%u", dnr);

    m = snapshot_module_create(s, snap_module_name, GCRIMAGE_SNAP_MAJOR,
                               GCRIMAGE_SNAP_MINOR);
    if (m == NULL) {
        return -1;
    }

    num_half_tracks = (drive->side2_half_track == DRIVE_HALFTRACKS_1571) ? MAX_GCR_TRACKS : GCRIMAGE_HALF_TRACKS;

    /* Write general data */
    if (SMW_DW(m, num_half_tracks) < 0) {
        snapshot_module_close(m);
        return -1;
    }

    /* Write half track data */
    for (i = 0; i < num_half_tracks; i++) {
        data = drive->gcr->tracks[i].data;
        track_size = data ? drive->gcr->tracks[i].size : 0;
        if (0
            || SMW_DW(m, (uint32_t)track_size) < 0
            || (track_size && SMW_BA(m, data, track_size) < 0)
            ) {
            break;
        }
    }

    if (snapshot_module_close(m) < 0 || (i != num_half_tracks)) {
        return -1;
    }

    return 0;
}



static int drive_snapshot_read_tracks(snapshot_t *s, unsigned int dnr, gcr_t *gcr, int keep)
{
    uint8_t major_version, minor_version;
    snapshot_module_t *m;
    char snap_module_name[16];
    uint8_t *data;
    unsigned int i;
    uint32_t num_half_tracks, track_size;

    sprintf(snap_module_name, "GCRIMAGE%u", dnr);

    m = snapshot_module_open(s, snap_module_name,
                             &major_version, &minor_version);
    if (m == NULL) {
        return 0;
    }

    /* reject snapshot modules newer than what we can handle (this VICE is too old) */
    if (snapshot_version_is_bigger(major_version, minor_version, GCRIMAGE_SNAP_MAJOR, GCRIMAGE_SNAP_MINOR)) {
        snapshot_set_error(SNAPSHOT_MODULE_HIGHER_VERSION);
        snapshot_module_close(m);
        return -1;
    }

    /* reject snapshot modules older than what we can handle (the snapshot is too old) */
    if (snapshot_version_is_smaller(major_version, minor_version, GCRIMAGE_SNAP_MAJOR, GCRIMAGE_SNAP_MINOR)) {
        snapshot_set_error(SNAPSHOT_MODULE_INCOMPATIBLE);
        snapshot_module_close(m);
        return -1;
    }

    if (0
        || SMR_DW(m, &num_half_tracks) < 0
        || num_half_tracks > MAX_GCR_TRACKS) {
        snapshot_module_close(m);
        return -1;
    }

    for (i = 0; i < num_half_tracks; i++) {
        if (SMR_DW(m, &track_size) < 0
            || track_size > NUM_MAX_MEM_BYTES_TRACK) {
            snapshot_module_close(m);
            return -1;
        }

        if (track_size) {
            if (gcr->tracks[i].data == NULL) {
                gcr->tracks[i].data = lib_calloc(1, track_size);
            } else if (gcr->tracks[i].size != (int)track_size) {
                gcr->tracks[i].data = lib_realloc(gcr->tracks[i].data, track_size);
            }
            memset(gcr->tracks[i].data, 0, track_size);
        } else {
            if (gcr->tracks[i].data) {
                lib_free(gcr->tracks[i].data);
                gcr->tracks[i].data = NULL;
            }
        }
        data = gcr->tracks[i].data;
        gcr->tracks[i].size = track_size;

        if (track_size && SMR_BA(m, data, track_size) < 0) {
            snapshot_module_close(m);
            return -1;
        }
    }
    for (; i < MAX_GCR_TRACKS && !keep; i++) {
        if (gcr->tracks[i].data) {
            lib_free(gcr->tracks[i].data);
            gcr->tracks[i].data = NULL;
            gcr->tracks[i].size = 0;
        }
    }
    snapshot_module_close(m);
    return (int)num_half_tracks;
}

static int drive_snapshot_read_gcrimage_module(snapshot_t *s, unsigned int dnr, int keep)
{
    drive_t *drive = diskunit_context[dnr]->drives[0];
    int half_tracks = drive_snapshot_read_tracks(s, dnr, drive->gcr, keep);

    if (half_tracks <= 0) {
        return half_tracks;
    }

    drive->side2_half_track = (half_tracks > GCRIMAGE_HALF_TRACKS) ? DRIVE_HALFTRACKS_1571 : GCRIMAGE_HALF_TRACKS / 2;
    drive->GCR_image_loaded = 1;
    drive->P64_image_loaded = 0;
    drive->P64_dirty = 0;
    drive->complicated_image_loaded = 1; /* TODO: verify if it's really like this */
    drive->image = NULL;

    return 0;
}

/* -------------------------------------------------------------------- */
/* read/write P64 disk image snapshot module */

#define P64IMAGE_SNAP_MAJOR 1
#define P64IMAGE_SNAP_MINOR 0

static int drive_snapshot_write_p64image_module(snapshot_t *s, unsigned int dnr)
{
    char snap_module_name[10];
    snapshot_module_t *m;
    drive_t *drive;
    TP64MemoryStream P64MemoryStreamInstance;
    PP64Image P64Image;

    drive = diskunit_context[dnr]->drives[0];
    sprintf(snap_module_name, "P64IMAGE%u", dnr);

    m = snapshot_module_create(s, snap_module_name, P64IMAGE_SNAP_MAJOR,
                               P64IMAGE_SNAP_MINOR);
    if (m == NULL) {
        return -1;
    }

    P64Image = (void*)drive->p64;

    if (P64Image == NULL) {
        if (m != NULL) {
            snapshot_module_close(m);
        }
        return -1;
    }

    P64MemoryStreamCreate(&P64MemoryStreamInstance);
    P64MemoryStreamClear(&P64MemoryStreamInstance);
    if (!P64ImageWriteToStream(P64Image, &P64MemoryStreamInstance)) {
        P64MemoryStreamDestroy(&P64MemoryStreamInstance);
        return -1;
    }

    if (SMW_DW(m, P64MemoryStreamInstance.Size) < 0 ||
        SMW_BA(m, P64MemoryStreamInstance.Data, P64MemoryStreamInstance.Size) < 0) {
        if (m != NULL) {
            snapshot_module_close(m);
        }
        P64MemoryStreamDestroy(&P64MemoryStreamInstance);
        return -1;
    }

    P64MemoryStreamDestroy(&P64MemoryStreamInstance);

    if (snapshot_module_close(m) < 0) {
        return -1;
    }

    return 0;
}

static int drive_snapshot_read_p64image_module(snapshot_t *s, unsigned int dnr)
{
    uint8_t major_version, minor_version;
    snapshot_module_t *m;
    char snap_module_name[10];
    uint8_t *tmpbuf;
    drive_t *drive;
    TP64MemoryStream P64MemoryStreamInstance;
    PP64Image P64Image;
    uint32_t size;

    drive = diskunit_context[dnr]->drives[0];
    sprintf(snap_module_name, "P64IMAGE%u", dnr);

    m = snapshot_module_open(s, snap_module_name,
                             &major_version, &minor_version);
    if (m == NULL) {
        return 0;
    }

    P64Image = (void*)drive->p64;

    if (P64Image == NULL) {
        if (m != NULL) {
            snapshot_module_close(m);
        }
        return -1;
    }



    if (major_version == GCRIMAGE_SNAP_MAJOR && minor_version == GCRIMAGE_SNAP_MINOR) {
        major_version = P64IMAGE_SNAP_MAJOR;
        minor_version = P64IMAGE_SNAP_MINOR;
    }

    /* reject snapshot modules newer than what we can handle (this VICE is too old) */
    if (snapshot_version_is_bigger(major_version, minor_version, P64IMAGE_SNAP_MAJOR, P64IMAGE_SNAP_MINOR)) {
        snapshot_set_error(SNAPSHOT_MODULE_HIGHER_VERSION);
        snapshot_module_close(m);
        return -1;
    }

    /* reject snapshot modules older than what we can handle (the snapshot is too old) */
    if (snapshot_version_is_smaller(major_version, minor_version, P64IMAGE_SNAP_MAJOR, P64IMAGE_SNAP_MINOR)) {
        snapshot_set_error(SNAPSHOT_MODULE_INCOMPATIBLE);
        snapshot_module_close(m);
        return -1;
    }

    if (SMR_DW(m, &size) < 0 || size > snapshot_module_get_remaining(m)) {
        if (m != NULL) {
            snapshot_module_close(m);
        }
        return -1;
    }

    tmpbuf = lib_malloc(size);

    if (SMR_BA(m, tmpbuf, size) < 0) {
        if (m != NULL) {
            snapshot_module_close(m);
        }
        lib_free(tmpbuf);
        return -1;
    }

    P64MemoryStreamCreate(&P64MemoryStreamInstance);
    P64MemoryStreamClear(&P64MemoryStreamInstance);
    P64MemoryStreamWrite(&P64MemoryStreamInstance, tmpbuf, size);
    P64MemoryStreamSeek(&P64MemoryStreamInstance, 0);
    if (!P64ImageReadFromStream(P64Image, &P64MemoryStreamInstance)) {
        if (m != NULL) {
            snapshot_module_close(m);
        }
        lib_free(tmpbuf);
        P64MemoryStreamDestroy(&P64MemoryStreamInstance);
        return -1;
    }

    P64MemoryStreamDestroy(&P64MemoryStreamInstance);

    snapshot_module_close(m);
    m = NULL;

    lib_free(tmpbuf);

    drive->P64_image_loaded = 1;
    drive->GCR_image_loaded = 0;
    drive->complicated_image_loaded = 1;
    drive->image = NULL;

    return 0;
}

/* -------------------------------------------------------------------- */




static int drive_snapshot_same_tracks(disk_image_t *image, const gcr_t *theirs, unsigned int half_tracks)
{
    uint8_t ours[0x100], data[0x100];
    const disk_track_t *track;
    struct gcr_s *gcr;
    disk_addr_t dadr;
    unsigned int i;
    int same = 1;

    if (image->device != DISK_IMAGE_DEVICE_FS) {
        return 0;
    }
    switch (image->type) {
        case DISK_IMAGE_TYPE_G64:
        case DISK_IMAGE_TYPE_G71:
            for (i = 0; same && i < half_tracks && i < image->max_half_tracks; i++) {
                disk_track_t raw;

                track = &theirs->tracks[i];
                fsimage_gcr_read_half_track(image, i + 2, &raw);
                if (raw.data == NULL || track->data == NULL) {
                    same = raw.data == NULL && track->data == NULL;
                } else {
                    same = raw.size == track->size && memcmp(raw.data, track->data, (size_t)raw.size) == 0;
                }
                lib_free(raw.data);
            }
            return same;
        case DISK_IMAGE_TYPE_D64:
        case DISK_IMAGE_TYPE_D67:
        case DISK_IMAGE_TYPE_D71:
#ifdef HAVE_X64_IMAGE
        case DISK_IMAGE_TYPE_X64:
#endif
            gcr = image->gcr;
            image->gcr = NULL;
            for (dadr.track = 1; same && dadr.track <= image->max_half_tracks / 2 && dadr.track * 2 - 2 < half_tracks; dadr.track++) {
                track = &theirs->tracks[dadr.track * 2 - 2];
                if (dadr.track > image->tracks) {
                    same = track->data == NULL || gcr_read_sector(track, data, 0) != CBMDOS_FDC_ERR_OK;
                    continue;
                }
                for (dadr.sector = 0; same && dadr.sector < disk_image_sector_per_track(image->type, dadr.track); dadr.sector++) {
                    if (disk_image_read_sector(image, ours, &dadr) != CBMDOS_IPE_OK) {
                        continue;
                    }
                    same = track->data != NULL && gcr_read_sector(track, data, (uint8_t)dadr.sector) == CBMDOS_FDC_ERR_OK
                           && memcmp(ours, data, 0x100) == 0;
                }
            }
            image->gcr = gcr;
            return same;
    }
    return 0;
}

static void drive_snapshot_free_tracks(gcr_t *gcr)
{
    unsigned int i;

    for (i = 0; i < MAX_GCR_TRACKS; i++) {
        lib_free(gcr->tracks[i].data);
    }
    lib_free(gcr);
}


static int drive_snapshot_same_p64(snapshot_t *s, unsigned int unr, disk_image_t *image)
{
    uint8_t major_version, minor_version;
    char snap_module_name[16];
    snapshot_module_t *m;
    TP64MemoryStream stream;
    uint32_t size, done = 0;
    uint8_t *block;
    int same;

    if (image->type != DISK_IMAGE_TYPE_P64 || image->device != DISK_IMAGE_DEVICE_FS || image->p64 == NULL || image->media.fsimage->p64_stato == 0) {
        return 0;
    }
    sprintf(snap_module_name, "P64IMAGE%u", unr);
    m = snapshot_module_open(s, snap_module_name, &major_version, &minor_version);
    if (m == NULL) {
        return 0;
    }
    P64MemoryStreamCreate(&stream);
    P64MemoryStreamClear(&stream);
    same = P64ImageWriteToStream((void *)image->p64, &stream) && SMR_DW(m, &size) == 0 && size == stream.Size;
    block = lib_malloc(WHOLE_DISK_BLOCK);
    while (same && done < size) {
        unsigned int n = (size - done > WHOLE_DISK_BLOCK) ? WHOLE_DISK_BLOCK : (unsigned int)(size - done);

        same = SMR_BA(m, block, n) == 0 && memcmp(block, stream.Data + done, n) == 0;
        done += n;
    }
    lib_free(block);
    P64MemoryStreamDestroy(&stream);
    snapshot_module_close(m);
    return same;
}



static int drive_snapshot_choose_disk(snapshot_t *s, unsigned int unr, unsigned int type_before, disk_image_t **kept)
{
    disk_image_t *image = vdrive_get_image(file_system_get_vdrive(unr + 8), 0);
    int same;

    if (image == NULL) {
        return 0;
    }
    if (drive_snapshot_has_module(s, "GCRIMAGE", unr)) {
        gcr_t *theirs = lib_calloc(1, sizeof(gcr_t));
        int half_tracks = drive_snapshot_read_tracks(s, unr, theirs, 0);

        same = half_tracks > 0 ? drive_snapshot_same_tracks(image, theirs, (unsigned int)half_tracks) : half_tracks;
        drive_snapshot_free_tracks(theirs);
    } else if (drive_snapshot_has_module(s, "P64IMAGE", unr)) {
        same = drive_snapshot_same_p64(s, unr, image);
    } else {
        return 0;
    }
    if (same < 0) {
        return -1;
    }
    if (same && (type_before != diskunit_context[unr]->type || diskunit_context[unr]->drives[0]->image != image)) {
        same = drive_snapshot_attach_again(unr, 0) == 0;
        image = vdrive_get_image(file_system_get_vdrive(unr + 8), 0);
        same = same && image != NULL && diskunit_context[unr]->drives[0]->image == image;
    }
    if (same) {
        *kept = image;
    } else {
        file_system_detach_disk(unr + 8, 0);
    }
    return 0;
}


static void drive_snapshot_keep_disk(unsigned int unr, disk_image_t *kept)
{
    drive_t *drive = diskunit_context[unr]->drives[0];

    drive->GCR_dirty_track = 0;
    drive->P64_dirty = 0;
    drive->no_file_written = 0;
    if (kept != NULL && (drive->GCR_image_loaded || drive->P64_image_loaded)) {
        drive->image = kept;
        kept->gcr = drive->gcr;
        kept->p64 = (void *)drive->p64;
        drive->read_only = (int)kept->read_only;
        drive->side2_half_track = (kept->type == DISK_IMAGE_TYPE_G71) ? DRIVE_HALFTRACKS_1571 : 70;
    }
}
