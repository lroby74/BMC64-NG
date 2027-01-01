/*
 * c64io.c - C64 io handling ($D000-$DFFF).
 *
 * Written by
 *  Marco van den Heuvel <blackystardust68@yahoo.com>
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
#include <assert.h>

#include "archdep.h"
#include "cartio.h"
#include "cartridge.h"
#include "cmdline.h"
#include "lib.h"
#include "log.h"
#include "monitor.h"
#include "resources.h"
#include "types.h"
#include "uiapi.h"
#include "util.h"
#include "vicii-phi1.h"
#include "vicii.h"

/* #define IODEBUG */
/* #define IODEBUGRW */

#ifdef IODEBUG
#define DBG(x) log_printf x
#else
#define DBG(x)
#endif

#ifdef IODEBUGRW
#define DBGRW(x) log_printf x
#else
#define DBGRW(x)
#endif

/* ---------------------------------------------------------------------------------------------------------- */

static int io_source_collision_handling = 0;
static unsigned int order = 0;

/* ---------------------------------------------------------------------------------------------------------- */

static io_source_list_t c64io_d000_head = { NULL, NULL, NULL };
static io_source_list_t c64io_d100_head = { NULL, NULL, NULL };
static io_source_list_t c64io_d200_head = { NULL, NULL, NULL };
static io_source_list_t c64io_d300_head = { NULL, NULL, NULL };
static io_source_list_t c64io_d400_head = { NULL, NULL, NULL };
static io_source_list_t c64io_d500_head = { NULL, NULL, NULL };
static io_source_list_t c64io_d600_head = { NULL, NULL, NULL };
static io_source_list_t c64io_d700_head = { NULL, NULL, NULL };
static io_source_list_t c64io_dd00_head = { NULL, NULL, NULL };
static io_source_list_t c64io_de00_head = { NULL, NULL, NULL };
static io_source_list_t c64io_df00_head = { NULL, NULL, NULL };

static void io_source_detach(io_source_detach_t *source)
{
    switch (source->det_id) {
        case IO_DETACH_CART:
            if (source->det_cartid != CARTRIDGE_NONE) {
#ifdef IODEBUG
                if (source->det_cartid == 0) {
                    DBG(("IO: cart id in io struct is 0, it should be updated! name: %s", source->det_devname));
                } else {
                    DBG(("IO: io_source_detach id:%d name: %s", source->det_cartid, source->det_devname));
                }
#endif
                assert(source->det_cartid != CARTRIDGE_CRT); /* CARTRIDGE_CRT is not allowed at this point */
                cartridge_detach_image(source->det_cartid);
            }
            break;
        case IO_DETACH_RESOURCE:
            resources_set_int(source->det_name, 0);
            break;
    }
}

/*
    amount is 2 or more
*/
static void io_source_msg_detach_all(uint16_t addr, int amount, io_source_list_t *start)
{
    io_source_detach_t *detach_list = lib_malloc(sizeof(io_source_detach_t) * amount);
    io_source_list_t *current = start;
    char *old_msg = NULL;
    char *new_msg = NULL;
    int found = 0;
    int i = 0;

    current = current->next;

    DBG(("IO: check %d sources for addr %04x", amount, addr));
    while (current) {
        /* DBG(("IO: check '%s'", current->device->name)); */
        if (current->device->read != NULL &&
            current->device->io_source_valid &&
            addr >= current->device->start_address &&
            addr <= current->device->end_address &&
            current->device->io_source_prio == IO_PRIO_NORMAL) {
            /* found a conflict */
            detach_list[found].det_id = current->device->detach_id;
            detach_list[found].det_name = current->device->resource_name;
            detach_list[found].det_devname = current->device->name;
            detach_list[found].det_cartid = current->device->cart_id;
            DBG(("IO: found #%d: '%s'", found, current->device->name));

            /* first part of the message "read collision at x from" */
            if (found == 0) {
                old_msg = lib_strdup("I/O read collision at %X from ");
                new_msg = util_concat(old_msg, current->device->name, NULL);
                lib_free(old_msg);
            }
            if ((found != amount - 1) && (found != 0)) {
                old_msg = new_msg;
                new_msg = util_concat(old_msg, ", ", current->device->name, NULL);
                lib_free(old_msg);
            }
            if (found == amount - 1) {
                old_msg = new_msg;
                new_msg = util_concat(old_msg, " and ", current->device->name, ".\nAll the named devices will be detached.", NULL);
                lib_free(old_msg);
            }
            found++;
            if (found == amount) {
                break;
            }
        }
        current = current->next;
    }

    if (found) {
        log_message(LOG_DEFAULT, new_msg, addr);
        ui_error(new_msg, addr);
        lib_free(new_msg);

        DBG(("IO: found %d items to detach", found));
        for (i = 0; i < found; i++) {
            DBG(("IO: detach #%d id:%d name: %s", i, detach_list[i].det_cartid, detach_list[i].det_devname));
            io_source_detach(&detach_list[i]);
        }
    }
    lib_free(detach_list);
}

/*
    amount is 2 or more
*/
static void io_source_msg_detach_last(uint16_t addr, int amount, io_source_list_t *start, unsigned int lowest)
{
    io_source_detach_t *detach_list = lib_malloc(sizeof(io_source_detach_t) * amount);
    io_source_list_t *current = start;
    char *old_msg = NULL;
    char *new_msg = NULL;
    char *first_cart = NULL;
    int found = 0;
    int i = 0;

    current = current->next;

    DBG(("IO: check %d sources for addr %04x", real_amount, addr));
    while (current) {
        /* DBG(("IO: check '%s'", current->device->name)); */
        if (current->device->read != NULL &&
            current->device->io_source_valid &&
            addr >= current->device->start_address &&
            addr <= current->device->end_address &&
            current->device->io_source_prio == IO_PRIO_NORMAL) {
            /* found a conflict */
            detach_list[found].det_id = current->device->detach_id;
            detach_list[found].det_name = current->device->resource_name;
            detach_list[found].det_devname = current->device->name;
            detach_list[found].det_cartid = current->device->cart_id;
            detach_list[found].order = current->device->order;
            DBG(("IO: found #%d: '%s'", found, current->device->name));

            if (current->device->order == lowest) {
                first_cart = current->device->name;
            }

            /* first part of the message "read collision at x from" */
            if (found == 0) {
                old_msg = lib_strdup("I/O read collision at %X from ");
                new_msg = util_concat(old_msg, current->device->name, NULL);
                lib_free(old_msg);
            }
            if ((found != amount - 1) && (found != 0)) {
                old_msg = new_msg;
                new_msg = util_concat(old_msg, ", ", current->device->name, NULL);
                lib_free(old_msg);
            }
            if (found == amount - 1) {
                old_msg = new_msg;
                new_msg = util_concat(old_msg, " and ", current->device->name, ".\nAll devices except ", first_cart, " will be detached.", NULL);
                lib_free(old_msg);
            }
            found++;
            if (found == amount) {
                break;
            }
        }
        current = current->next;
    }

    if (found) {
        log_message(LOG_DEFAULT, new_msg, addr);
        ui_error(new_msg, addr);
        lib_free(new_msg);

        DBG(("IO: found %d items to detach", found));
        for (i = 0; i < found; i++) {
            if (detach_list[i].order != lowest) {
                DBG(("IO: detach #%d id:%d name: %s", i, detach_list[i].det_cartid, detach_list[i].det_devname));
                io_source_detach(&detach_list[i]);
            }
        }
    }
    lib_free(detach_list);
}

/*
    amount is 2 or more
*/
static void io_source_log_collisions(uint16_t addr, int amount, io_source_list_t *start)
{
    io_source_list_t *current = start;
    char *old_msg = NULL;
    char *new_msg = NULL;
    int found = 0;

    current = current->next;

    DBG(("IO: check %d sources for addr %04x", amount, addr));
    while (current) {
        /* DBG(("IO: check '%s'", current->device->name)); */
        if (current->device->read != NULL &&
            current->device->io_source_valid &&
            addr >= current->device->start_address &&
            addr <= current->device->end_address &&
            current->device->io_source_prio == IO_PRIO_NORMAL) {
            /* found a conflict */
            DBG(("IO: found #%d: '%s'", found, current->device->name));

            /* first part of the message "read collision at x from" */
            if (found == 0) {
                old_msg = lib_strdup("I/O read collision at %X from ");
                new_msg = util_concat(old_msg, current->device->name, NULL);
                lib_free(old_msg);
            }
            if ((found != amount - 1) && (found != 0)) {
                old_msg = new_msg;
                new_msg = util_concat(old_msg, ", ", current->device->name, NULL);
                lib_free(old_msg);
            }
            if (found == amount - 1) {
                old_msg = new_msg;
                new_msg = util_concat(old_msg, " and ", current->device->name, NULL);
                lib_free(old_msg);
            }
            found++;
            if (found == amount) {
                break;
            }
        }
        current = current->next;
    }

    if (found) {
        log_message(LOG_DEFAULT, new_msg, addr);
        lib_free(new_msg);
    }
}

static inline uint8_t io_read(io_source_list_t *list, uint16_t addr)
{
    io_source_list_t *current = list->next;
    int io_source_counter = 0;
    int io_source_answered = 0;
    int io_source_valid = 0;
    uint8_t realval = 0;
    uint8_t retval = 0;
    uint8_t firstval = 0;
    unsigned int lowest_order = 0xffffffff;

    vicii_handle_pending_alarms_external(0);

    while (current) {
        if (current->device->read != NULL) {
            if ((addr >= current->device->start_address) && (addr <= current->device->end_address)) {
                retval = current->device->read((uint16_t)(addr & current->device->address_mask));
                if (current->device->io_source_valid) {
                    /* high prio always overrides others, return immediatly */
                    if (current->device->io_source_prio == IO_PRIO_HIGH) {
                        return retval;
                    }
                    /* all normal prio devices that answered take part in a collision */
                    if (current->device->io_source_prio != IO_PRIO_LOW) {
                        io_source_answered++;
                    }
                    if (io_source_valid == 0) {
                        /* on first valid read, initialize intermediate values */
                        firstval = realval = retval;
                        lowest_order = current->device->order;
                        /* do not count low prio, as it will always be overridden by others */
                        if (current->device->io_source_prio != IO_PRIO_LOW) {
                            io_source_counter++;
                        }
                        io_source_valid = 1;
                    } else if ((io_source_counter == 0) && (current->device->io_source_prio != IO_PRIO_LOW)) {
                        /* first normal prio read after only low prio reads, it overrides them */
                        firstval = realval = retval;
                        lowest_order = current->device->order;
                        io_source_counter++;
                    } else {
                        /* ignore low prio reads when a real value is present already */
                        if (current->device->io_source_prio == IO_PRIO_LOW) {
                            retval = realval;
                        }
                        if (io_source_collision_handling == IO_COLLISION_METHOD_DETACH_LAST) {
                            if (current->device->order < lowest_order) {
                                lowest_order = current->device->order;
                                realval = retval;
                            }
                        } else if (io_source_collision_handling == IO_COLLISION_METHOD_AND_WIRES) {
                            realval &= retval;
                        }
                        /* do not count low prio, as it will always be overridden by others */
                        if (current->device->io_source_prio != IO_PRIO_LOW) {
                            /* if the nth read returns the same as the first read don't see it as a conflict */
                            if (retval != firstval) {
                                io_source_counter++;
                            }
                        }
                    }
                }
            }
        }
        current = current->next;
    }

    /* no valid I/O source was read, return phi1 */
    if (io_source_valid == 0) {
        return vicii_read_phi1();
    }
    /* only one I/O source returned a (non conflicting) valid value, return it */
    if (io_source_counter <= 1) {
        return firstval;
    }
    /* more than one I/O source was read, handle collision */
    if (io_source_collision_handling == IO_COLLISION_METHOD_DETACH_ALL) {
        io_source_msg_detach_all(addr, io_source_answered, list);
        return vicii_read_phi1();
    } else if (io_source_collision_handling == IO_COLLISION_METHOD_DETACH_LAST) {
        io_source_msg_detach_last(addr, io_source_answered, list, lowest_order);
        return realval;
    } else if (io_source_collision_handling == IO_COLLISION_METHOD_AND_WIRES) {
        io_source_log_collisions(addr, io_source_answered, list);
        return realval;
    }
    return vicii_read_phi1();
}

/* peek from I/O area with no side-effects */
static inline uint8_t io_peek(io_source_list_t *list, uint16_t addr)
{
    io_source_list_t *current = list->next;

    while (current) {
        if (addr >= current->device->start_address && addr <= current->device->end_address) {
            if (current->device->peek) {
                return current->device->peek((uint16_t)(addr & current->device->address_mask));
            } else if (current->device->read) {
                return current->device->read((uint16_t)(addr & current->device->address_mask));
            }
        }
        current = current->next;
    }

    return vicii_read_phi1();
}

static inline void io_store(io_source_list_t *list, uint16_t addr, uint8_t value)
{
    int writes = 0;
    uint16_t addy = 0xffff;
    io_source_list_t *current = list->next;
    void (*store)(uint16_t address, uint8_t data) = NULL;

    vicii_handle_pending_alarms_external_write();

    while (current) {
        if (current->device->store != NULL) {
            if (addr >= current->device->start_address && addr <= current->device->end_address) {
                /* delay mirror writes, ensuring real device writes in mirror area */
                if (current->device->io_source_prio != IO_PRIO_LOW) {
                    current->device->store((uint16_t)(addr & current->device->address_mask), value);
                    writes++;
                } else {
                    addy = (uint16_t)(addr & current->device->address_mask);
                    store = current->device->store;
                }
            }
        }
        current = current->next;
    }
    /* if a mirror write needed to be done and no real device write was done */
    if (store && !writes && addy != 0xffff) {
        store(addy, value);
    }
}

/* ---------------------------------------------------------------------------------------------------------- */




extern int vicii_c64u_solo_vic __attribute__((weak));
extern uint8_t vicii_read(uint16_t addr) __attribute__((weak));
extern void vicii_store(uint16_t addr, uint8_t value) __attribute__((weak));

static void c64io_d000_solo_vic_rifai(void)
{
    io_source_list_t *l = c64io_d000_head.next;

    if (&vicii_c64u_solo_vic == NULL) {
        return;
    }
    vicii_c64u_solo_vic = l != NULL && l->next == NULL && l->device != NULL
                          && vicii_read != NULL && l->device->read == vicii_read
                          && vicii_store != NULL && l->device->store == vicii_store
                          && l->device->start_address == 0xd000 && l->device->end_address == 0xd0ff
                          && l->device->address_mask == 0x3f && l->device->io_source_valid
                          && l->device->io_source_prio == IO_PRIO_HIGH;
}

io_source_list_t *io_source_register(io_source_t *device)
{
    io_source_list_t *current = NULL;
    io_source_list_t *retval = lib_malloc(sizeof(io_source_list_t));

    assert(device != NULL);
    DBG(("IO: register id:%d name:%s", device->cart_id, device->name));

    switch (device->start_address & 0xff00) {
        case 0xd000:
            current = &c64io_d000_head;
            break;
        case 0xd100:
            current = &c64io_d100_head;
            break;
        case 0xd200:
            current = &c64io_d200_head;
            break;
        case 0xd300:
            current = &c64io_d300_head;
            break;
        case 0xd400:
            current = &c64io_d400_head;
            break;
        case 0xd500:
            current = &c64io_d500_head;
            break;
        case 0xd600:
            current = &c64io_d600_head;
            break;
        case 0xd700:
            current = &c64io_d700_head;
            break;
        case 0xdd00:
            current = &c64io_dd00_head;
            break;
        case 0xde00:
            current = &c64io_de00_head;
            break;
        case 0xdf00:
            current = &c64io_df00_head;
            break;
        default:
            log_error(LOG_DEFAULT,
                    "io_source_register internal error: I/O range 0x%04x "
                    "does not exist",
                    device->start_address & 0xff00U);
            archdep_vice_exit(-1);
            break;
    }

    if (current == NULL) {



        log_error(LOG_DEFAULT,
                  "io_source_register: 0x%04x non e' una finestra di I/O di questa macchina (%s), dispositivo non registrato",
                  device->start_address, device->name != NULL ? device->name : "?");
        lib_free(retval);
        return NULL;
    }

    while (current->next != NULL) {
        current = current->next;
    }
    current->next = retval;
    retval->previous = current;
    retval->device = device;
    retval->next = NULL;
    retval->device->order = order++;
    c64io_d000_solo_vic_rifai();

    return retval;
}

void io_source_unregister(io_source_list_t *device)
{
    io_source_list_t *prev;

    if (device == NULL) {


        return;
    }
    assert(device != NULL);
    DBG(("IO: unregister id:%d name:%s", device->device->cart_id, device->device->name));

    prev = device->previous;
    prev->next = device->next;

    if (device->next) {
        device->next->previous = prev;
    }

    if (device->device->order == order - 1) {
        if (order != 0) {
            order--;
        }
    }
    c64io_d000_solo_vic_rifai();

    lib_free(device);
}

void cartio_shutdown(void)
{
    io_source_list_t *current;

    current = c64io_d000_head.next;
    while (current) {
        io_source_unregister(current);
        current = c64io_d000_head.next;
    }

    current = c64io_d100_head.next;
    while (current) {
        io_source_unregister(current);
        current = c64io_d100_head.next;
    }

    current = c64io_d200_head.next;
    while (current) {
        io_source_unregister(current);
        current = c64io_d200_head.next;
    }

    current = c64io_d300_head.next;
    while (current) {
        io_source_unregister(current);
        current = c64io_d300_head.next;
    }

    current = c64io_d400_head.next;
    while (current) {
        io_source_unregister(current);
        current = c64io_d400_head.next;
    }

    current = c64io_d500_head.next;
    while (current) {
        io_source_unregister(current);
        current = c64io_d500_head.next;
    }

    current = c64io_d600_head.next;
    while (current) {
        io_source_unregister(current);
        current = c64io_d600_head.next;
    }

    current = c64io_d700_head.next;
    while (current) {
        io_source_unregister(current);
        current = c64io_d700_head.next;
    }

    current = c64io_dd00_head.next;
    while (current) {
        io_source_unregister(current);
        current = c64io_dd00_head.next;
    }

    current = c64io_de00_head.next;
    while (current) {
        io_source_unregister(current);
        current = c64io_de00_head.next;
    }

    current = c64io_df00_head.next;
    while (current) {
        io_source_unregister(current);
        current = c64io_df00_head.next;
    }
}

void cartio_set_highest_order(unsigned int nr)
{
    order = nr;
}

/* ---------------------------------------------------------------------------------------------------------- */






extern int emux_c64u __attribute__((weak));
int c64u_led_mappa = 0;

uint8_t c64io_d000_read(uint16_t addr)
{


    extern int c64u_turbo_scpu_leggi(void) __attribute__((weak));

    DBGRW(("IO: io-d000 r %04x", addr));
    if (addr == 0xd0bc && c64u_turbo_scpu_leggi != NULL) {
        int v = c64u_turbo_scpu_leggi();
        if (v >= 0) {
            return (uint8_t)v;
        }
    }
    return io_read(&c64io_d000_head, addr);
}

uint8_t c64io_d000_peek(uint16_t addr)
{
    DBGRW(("IO: io-d000 p %04x", addr));
    return io_peek(&c64io_d000_head, addr);
}

void c64io_d000_store(uint16_t addr, uint8_t value)
{
    DBGRW(("IO: io-d000 w %04x %02x", addr, value));
    if (addr == 0xd037 && &emux_c64u != NULL && emux_c64u) {
        c64u_led_mappa = (value == 0x11);
    }
    io_store(&c64io_d000_head, addr, value);
    if ((addr == 0xd036 || addr == 0xd038) && &emux_c64u != NULL && emux_c64u) {
        extern void c64u_uci_sblocco(uint16_t addr, uint8_t value);
        c64u_uci_sblocco(addr, value);
    }
}

uint8_t c64io_d100_read(uint16_t addr)
{
    DBGRW(("IO: io-d100 r %04x", addr));
    return io_read(&c64io_d100_head, addr);
}

uint8_t c64io_d100_peek(uint16_t addr)
{
    DBGRW(("IO: io-d100 p %04x", addr));
    return io_peek(&c64io_d100_head, addr);
}

void c64io_d100_store(uint16_t addr, uint8_t value)
{
    DBGRW(("IO: io-d100 w %04x %02x", addr, value));
    io_store(&c64io_d100_head, addr, value);
}

uint8_t c64io_d200_read(uint16_t addr)
{
    DBGRW(("IO: io-d200 r %04x", addr));
    if (c64u_led_mappa) {
        return 0xff;
    }
    return io_read(&c64io_d200_head, addr);
}

uint8_t c64io_d200_peek(uint16_t addr)
{
    DBGRW(("IO: io-d200 p %04x", addr));
    if (c64u_led_mappa) {
        return 0xff;
    }
    return io_peek(&c64io_d200_head, addr);
}

void c64io_d200_store(uint16_t addr, uint8_t value)
{
    DBGRW(("IO: io-d200 w %04x %02x", addr, value));
    if (c64u_led_mappa) {
        return;
    }
    io_store(&c64io_d200_head, addr, value);
}

uint8_t c64io_d300_read(uint16_t addr)
{
    DBGRW(("IO: io-d300 r %04x", addr));
    if (c64u_led_mappa) {
        return 0xff;
    }
    return io_read(&c64io_d300_head, addr);
}

uint8_t c64io_d300_peek(uint16_t addr)
{
    DBGRW(("IO: io-d300 p %04x", addr));
    if (c64u_led_mappa) {
        return 0xff;
    }
    return io_peek(&c64io_d300_head, addr);
}

void c64io_d300_store(uint16_t addr, uint8_t value)
{
    DBGRW(("IO: io-d300 w %04x %02x", addr, value));
    if (c64u_led_mappa) {
        return;
    }
    io_store(&c64io_d300_head, addr, value);
}

uint8_t c64io_d400_read(uint16_t addr)
{
    DBGRW(("IO: io-d400 r %04x", addr));
    return io_read(&c64io_d400_head, addr);
}

uint8_t c64io_d400_peek(uint16_t addr)
{
    DBGRW(("IO: io-d400 p %04x", addr));
    return io_peek(&c64io_d400_head, addr);
}

void c64io_d400_store(uint16_t addr, uint8_t value)
{
    DBGRW(("IO: io-d400 w %04x %02x", addr, value));
    io_store(&c64io_d400_head, addr, value);
}

uint8_t c64io_d500_read(uint16_t addr)
{
    DBGRW(("IO: io-d500 r %04x", addr));
    return io_read(&c64io_d500_head, addr);
}

uint8_t c64io_d500_peek(uint16_t addr)
{
    DBGRW(("IO: io-d500 p %04x", addr));
    return io_peek(&c64io_d500_head, addr);
}

void c64io_d500_store(uint16_t addr, uint8_t value)
{
    DBGRW(("IO: io-d500 w %04x %02x", addr, value));
    io_store(&c64io_d500_head, addr, value);
}

uint8_t c64io_d600_read(uint16_t addr)
{
    DBGRW(("IO: io-d600 r %04x", addr));
    return io_read(&c64io_d600_head, addr);
}

uint8_t c64io_d600_peek(uint16_t addr)
{
    DBGRW(("IO: io-d600 p %04x", addr));
    return io_peek(&c64io_d600_head, addr);
}

void c64io_d600_store(uint16_t addr, uint8_t value)
{
    DBGRW(("IO: io-d600 w %04x %02x", addr, value));
    io_store(&c64io_d600_head, addr, value);
}

uint8_t c64io_d700_read(uint16_t addr)
{
    DBGRW(("IO: io-d700 r %04x", addr));
    return io_read(&c64io_d700_head, addr);
}

uint8_t c64io_d700_peek(uint16_t addr)
{
    DBGRW(("IO: io-d700 p %04x", addr));
    return io_peek(&c64io_d700_head, addr);
}

void c64io_d700_store(uint16_t addr, uint8_t value)
{
    DBGRW(("IO: io-d700 w %04x %02x", addr, value));
    io_store(&c64io_d700_head, addr, value);
}

uint8_t c64io_dd00_read(uint16_t addr)
{
    DBGRW(("IO: io-dd00 r %04x", addr));
    return io_read(&c64io_dd00_head, addr);
}

uint8_t c64io_dd00_peek(uint16_t addr)
{
    DBGRW(("IO: io-dd00 p %04x", addr));
    return io_peek(&c64io_dd00_head, addr);
}

void c64io_dd00_store(uint16_t addr, uint8_t value)
{
    DBGRW(("IO: io-dd00 w %04x %02x", addr, value));
    io_store(&c64io_dd00_head, addr, value);
}

uint8_t c64io_de00_read(uint16_t addr)
{
    DBGRW(("IO: io-de00 r %04x", addr));
    return io_read(&c64io_de00_head, addr);
}

uint8_t c64io_de00_peek(uint16_t addr)
{
    DBGRW(("IO: io-de00 p %04x", addr));
    return io_peek(&c64io_de00_head, addr);
}

void c64io_de00_store(uint16_t addr, uint8_t value)
{
    DBGRW(("IO: io-de00 w %04x %02x", addr, value));
    io_store(&c64io_de00_head, addr, value);
}

uint8_t c64io_df00_read(uint16_t addr)
{
    DBGRW(("IO: io-df00 r %04x", addr));
    return io_read(&c64io_df00_head, addr);
}

uint8_t c64io_df00_peek(uint16_t addr)
{
    DBGRW(("IO: io-df00 p %04x", addr));
    return io_peek(&c64io_df00_head, addr);
}

void c64io_df00_store(uint16_t addr, uint8_t value)
{
    DBGRW(("IO: io-df00 w %04x %02x", addr, value));
    io_store(&c64io_df00_head, addr, value);
}

/* ---------------------------------------------------------------------------------------------------------- */

static void io_source_ioreg_add_onelist(struct mem_ioreg_list_s **mem_ioreg_list, io_source_list_t *current)
{
    uint16_t end;

    while (current) {
        end = current->device->end_address;
        if (end > current->device->start_address + current->device->address_mask) {
            end = current->device->start_address + current->device->address_mask;
        }

        mon_ioreg_add_list(mem_ioreg_list, current->device->name, current->device->start_address,
                           end, current->device->dump, NULL, current->device->mirror_mode);
        current = current->next;
    }
}

/* add all registered I/O devices to the list for the monitor */
void io_source_ioreg_add_list(struct mem_ioreg_list_s **mem_ioreg_list)
{
    io_source_ioreg_add_onelist(mem_ioreg_list, c64io_d000_head.next);
    io_source_ioreg_add_onelist(mem_ioreg_list, c64io_d100_head.next);
    io_source_ioreg_add_onelist(mem_ioreg_list, c64io_d200_head.next);
    io_source_ioreg_add_onelist(mem_ioreg_list, c64io_d300_head.next);
    io_source_ioreg_add_onelist(mem_ioreg_list, c64io_d400_head.next);
    io_source_ioreg_add_onelist(mem_ioreg_list, c64io_d500_head.next);
    io_source_ioreg_add_onelist(mem_ioreg_list, c64io_d600_head.next);
    io_source_ioreg_add_onelist(mem_ioreg_list, c64io_d700_head.next);
    io_source_ioreg_add_onelist(mem_ioreg_list, c64io_dd00_head.next);
    io_source_ioreg_add_onelist(mem_ioreg_list, c64io_de00_head.next);
    io_source_ioreg_add_onelist(mem_ioreg_list, c64io_df00_head.next);
}

/* ---------------------------------------------------------------------------------------------------------- */

static int set_io_source_collision_handling(int val, void *param)
{
    switch (val) {
        case IO_COLLISION_METHOD_DETACH_ALL:
        case IO_COLLISION_METHOD_DETACH_LAST:
        case IO_COLLISION_METHOD_AND_WIRES:
            break;
        default:
            return -1;
    }
    io_source_collision_handling = val;

    return 0;
}

static const resource_int_t resources_int[] = {
    { "IOCollisionHandling", IO_COLLISION_METHOD_DETACH_ALL, RES_EVENT_STRICT, (resource_value_t)0,
      &io_source_collision_handling, set_io_source_collision_handling, NULL },
    RESOURCE_INT_LIST_END
};

int cartio_resources_init(void)
{
    return resources_register_int(resources_int);
}

static const cmdline_option_t cmdline_options[] =
{
    { "-iocollision", SET_RESOURCE, CMDLINE_ATTRIB_NEED_ARGS,
      NULL, NULL, "IOCollisionHandling", NULL,
      "<method>", "Select the way the I/O collisions should be handled, (0: error message and detach all involved carts, 1: error message and detach last attached involved carts, 2: warning in log and 'AND' the valid return values" },
    CMDLINE_LIST_END
};

int cartio_cmdline_options_init(void)
{
    return cmdline_register_options(cmdline_options);
}














#include <stdio.h>
#include <string.h>
#include <time.h>

#define C64U_UCI_CMD 896
int c64u_uci_elite = 0;
int c64u_uci_u2 = 0;
#define C64U_UCI_RISP 896
#define C64U_UCI_ST 256
static uint8_t c64u_uci_cmd[C64U_UCI_CMD];
static uint8_t c64u_uci_risp[C64U_UCI_RISP];
static uint8_t c64u_uci_st[C64U_UCI_ST];
static int c64u_uci_ncmd = 0;
static int c64u_uci_nrisp = 0;
static int c64u_uci_nst = 0;
static int c64u_uci_prisp = 0;
static int c64u_uci_pst = 0;
static uint8_t c64u_uci_stato = 0x00;
static uint8_t c64u_uci_errore = 0x00;
static io_source_list_t *c64u_uci_io = NULL;

static void c64u_uci_risposta(const uint8_t *dati, int n, const char *stato)
{
    if (n > C64U_UCI_RISP) {
        n = C64U_UCI_RISP;
    }
    c64u_uci_nrisp = (n > 0 && dati != NULL) ? n : 0;
    if (c64u_uci_nrisp > 0) {
        memcpy(c64u_uci_risp, dati, (size_t)c64u_uci_nrisp);
    }
    c64u_uci_nst = (int)strlen(stato);
    if (c64u_uci_nst > C64U_UCI_ST) {
        c64u_uci_nst = C64U_UCI_ST;
    }
    memcpy(c64u_uci_st, stato, (size_t)c64u_uci_nst);
    c64u_uci_prisp = 0;
    c64u_uci_pst = 0;
}

static void c64u_uci_testo(const char *t, const char *stato)
{
    c64u_uci_risposta((const uint8_t *)t, (int)strlen(t), stato);
}



static int c64u_uci_dos(int target, int codice);
static int c64u_uci_controllo(int codice);
static int c64u_uci_dopo(void);
static void c64u_uci_dos_abort(void);
static int c64u_uci_macchina(int codice);
static int c64u_uci_lavoro = 0;
static int c64u_uci_lavoro_senza = 0;
static int c64u_uci_ancora = 0;

static int c64u_uci_irq_si = 0;
static int c64u_uci_irq_attivo(void);
static void c64u_uci_linea(void);





extern int bmc_uci_rete_manda(const unsigned char *cmd, int n) __attribute__((weak));
extern int bmc_uci_rete_risposta(unsigned char *d, int max, char *s, int max_s) __attribute__((weak));
extern void bmc_uci_rete_via(int reset) __attribute__((weak));
static uint8_t c64u_rete_cmd[C64U_UCI_CMD], c64u_rete_dati[1480];
static char c64u_rete_testo[64];
static int c64u_rete_ncmd = 0, c64u_rete_n = 0, c64u_rete_da = 0;
static int c64u_rete_passo = 0;



extern int bmc_uci_http_manda(const unsigned char *cmd, int n) __attribute__((weak));
extern int bmc_uci_http_risposta(unsigned char *d, int max, char *s, int max_s, int *ancora) __attribute__((weak));
extern void bmc_uci_http_via(void) __attribute__((weak));
static char c64u_http_testo[C64U_UCI_ST];
static int c64u_http = 0;

static void c64u_http_guarda(void)
{
    int n, ancora = 0;

    if (c64u_rete_passo == 1 && bmc_uci_http_manda(c64u_rete_cmd, c64u_rete_ncmd) == 1) {
        c64u_rete_passo = 2;
    }
    if (c64u_rete_passo != 2 || (n = bmc_uci_http_risposta(c64u_rete_dati, C64U_UCI_RISP, c64u_http_testo, (int)sizeof(c64u_http_testo), &ancora)) < 0) {
        return;
    }
    c64u_rete_passo = 0;
    if (c64u_rete_cmd[0] & 0x80) {
        c64u_http = 0;
        c64u_uci_risposta(NULL, 0, "");
        c64u_uci_stato = 0x00;
        return;
    }
    c64u_http = ancora ? 2 : 0;
    c64u_uci_risposta(c64u_rete_dati, n, c64u_http_testo);
    c64u_uci_stato = ancora ? 0x30 : 0x20;
}


static int c64u_http_esegui(const uint8_t *cmd, int n)
{
    int e;

    if (bmc_uci_http_manda == NULL || bmc_uci_http_risposta == NULL || (e = bmc_uci_http_manda(cmd, n)) < 0) {
        return 0;
    }
    if (n > 0) {
        memcpy(c64u_rete_cmd, cmd, (size_t)n);
    }
    c64u_rete_ncmd = n;
    c64u_rete_passo = e == 1 ? 2 : 1;
    c64u_http = 1;
    c64u_uci_stato = 0x10;
    return 1;
}

static int c64u_rete_blocco(void)
{
    int n = c64u_rete_n - c64u_rete_da, altri;



    if (n > C64U_UCI_RISP - 1) {
        n = C64U_UCI_RISP - 1;
    }
    altri = c64u_rete_da + n < c64u_rete_n;
    c64u_uci_risposta(c64u_rete_dati + c64u_rete_da, n, altri ? "" : c64u_rete_testo);
    c64u_rete_da += n;
    return altri;
}


static void c64u_rete_guarda(void)
{
    int n;

    if (c64u_http) {
        c64u_http_guarda();
        return;
    }
    if (c64u_rete_passo == 1 && bmc_uci_rete_manda(c64u_rete_cmd, c64u_rete_ncmd) == 1) {
        c64u_rete_passo = 2;
    }
    if (c64u_rete_passo != 2 || (n = bmc_uci_rete_risposta(c64u_rete_dati, (int)sizeof(c64u_rete_dati), c64u_rete_testo, (int)sizeof(c64u_rete_testo))) < 0) {
        return;
    }
    c64u_rete_passo = 0;
    c64u_rete_n = n;
    c64u_rete_da = 0;
    if (c64u_rete_cmd[0] & 0x80) {
        c64u_rete_n = 0;
        c64u_uci_risposta(NULL, 0, "");
        c64u_uci_stato = 0x00;
        return;
    }
    c64u_uci_stato = c64u_rete_blocco() ? 0x30 : 0x20;
}


static int c64u_rete_esegui(void)
{
    int e;

    if (bmc_uci_rete_manda == NULL || bmc_uci_rete_risposta == NULL) {
        return 0;
    }
    e = bmc_uci_rete_manda(c64u_uci_cmd, c64u_uci_ncmd);
    if (e < 0) {
        return 0;
    }
    memcpy(c64u_rete_cmd, c64u_uci_cmd, (size_t)c64u_uci_ncmd);
    c64u_rete_ncmd = c64u_uci_ncmd;
    c64u_rete_passo = e == 1 ? 2 : 1;
    c64u_rete_n = c64u_rete_da = 0;
    c64u_uci_stato = 0x10;
    return 1;
}

static void c64u_rete_via(int reset)
{
    if (bmc_uci_http_via != NULL && (reset || c64u_http)) {
        bmc_uci_http_via();
    }
    if (bmc_uci_rete_via != NULL && (reset || (c64u_rete_passo == 2 && !c64u_http))) {
        bmc_uci_rete_via(reset);
    }
    c64u_http = 0;
    c64u_rete_passo = 0;
    c64u_rete_n = c64u_rete_da = 0;
}


extern void menu_c64u_ultisid(int k, int *base, int *maschera) __attribute__((weak));


static void c64u_uci_hwinfo(void)
{
    const int cosa = c64u_uci_ncmd < 3 ? 0 : c64u_uci_cmd[2];
    uint8_t r[11];
    int k, n = 1;

    if (cosa == 0) {
        c64u_uci_testo(c64u_uci_u2 ? "Ultimate II+" : c64u_uci_elite ? "Ultimate 64-II" : "C64 Ultimate", "00,OK");
        return;
    }
    if (cosa != 1) {
        c64u_uci_testo("", "81,INVALID PARAMS");
        return;
    }
    r[0] = 0;
    if (!c64u_uci_u2) {
        r[0] = 2;
        for (k = 0; k < 2; k++) {
            int base = 0x40, maschera = 0xfe;

            if (menu_c64u_ultisid != NULL) {
                menu_c64u_ultisid(k, &base, &maschera);
            }
            r[n++] = (uint8_t)(base << 4);
            r[n++] = (uint8_t)(0xd0 | (base >> 4));
            r[n++] = 0;
            r[n++] = 0;
            r[n++] = (uint8_t)((maschera == 0xfe ? 2 : 3) | 128);
        }
    }
    c64u_uci_risposta(r, n, "00,OK");
}


static time_t c64u_uci_scarto = 0;


static void c64u_uci_ora(int forma)
{
    static const char *const giorni[7] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
    time_t t = time(NULL) + c64u_uci_scarto;
    struct tm *l = localtime(&t);
    char testo[80];

    if (l == NULL) {
        c64u_uci_testo(forma ? "TUE 1980/01/01 00:00:00" : "1980/01/01 00:00:00", "00,OK");
        return;
    }
    snprintf(testo, sizeof(testo), "%s%s%04d/%02d/%02d %02d:%02d:%02d", forma ? giorni[l->tm_wday % 7] : "", forma ? " " : "",
             l->tm_year + 1900, l->tm_mon + 1, l->tm_mday, l->tm_hour, l->tm_min, l->tm_sec);
    c64u_uci_testo(testo, "00,OK");
}


static void c64u_uci_ora_metti(void)
{
    struct tm m;
    time_t t;
    char lungo[12];

    if (c64u_uci_ncmd != 8) {
        snprintf(lungo, sizeof(lungo), "%02d", c64u_uci_ncmd);
        c64u_uci_risposta((const uint8_t *)lungo, 2, "21,UNKNOWN COMMAND");
        return;
    }
    memset(&m, 0, sizeof(m));
    m.tm_year = c64u_uci_cmd[2];
    m.tm_mon = c64u_uci_cmd[3] - 1;
    m.tm_mday = c64u_uci_cmd[4];
    m.tm_hour = c64u_uci_cmd[5];
    m.tm_min = c64u_uci_cmd[6];
    m.tm_sec = c64u_uci_cmd[7];
    m.tm_isdst = -1;
    t = mktime(&m);
    if (t != (time_t)-1) {
        c64u_uci_scarto = t - time(NULL);
    }
    c64u_uci_ora(1);
}

static void c64u_uci_esegui(void)
{
    int target = c64u_uci_cmd[0] & 0x0f;
    int senza = (c64u_uci_cmd[0] & 0x80) != 0;
    int codice = c64u_uci_ncmd > 1 ? c64u_uci_cmd[1] : -1;

    c64u_uci_ancora = 0;
    c64u_http = 0;
    if (c64u_uci_ncmd == 0) {
        c64u_uci_risposta(NULL, 0, "");
        c64u_uci_stato = 0x20;
        return;
    }
    switch (target) {
        case 4:
            if (codice == 0x01) {
                c64u_uci_testo("CONTROL TARGET V1.1", "00,OK");
            } else if (codice == 0x28) {
                c64u_uci_hwinfo();
            } else if (!c64u_uci_controllo(codice) && !c64u_uci_macchina(codice)) {
                c64u_uci_testo("", "21,UNKNOWN COMMAND");
            }
            break;
        case 1:
        case 2:
            if (codice == 0x01) {
                c64u_uci_testo("ULTIMATE-II DOS V1.2", "00,OK");
            } else if (codice == 0x26 && (c64u_uci_ncmd < 3 || c64u_uci_cmd[2] <= 1)) {
                c64u_uci_ora(c64u_uci_ncmd < 3 ? 0 : c64u_uci_cmd[2]);
            } else if (codice == 0x27) {
                c64u_uci_ora_metti();
            } else if (codice == 0xf0) {
                c64u_uci_risposta(c64u_uci_cmd, c64u_uci_ncmd, "00,OK");
            } else if (!c64u_uci_dos(target, codice)) {
                c64u_uci_testo("", "21,UNKNOWN COMMAND");
            }
            break;
        case 3:
            if (codice == 0x01) {
                c64u_uci_testo("ULTIMATE-II NETWORK INTERFACE V1.0", "00,OK");
            } else if (c64u_rete_esegui()) {
                return;
            } else {
                c64u_uci_testo("", "21,UNKNOWN COMMAND");
            }
            break;
        case 5:
            c64u_uci_testo("", "\x05");
            break;
        case 6:
            if (c64u_http_esegui(c64u_uci_cmd, c64u_uci_ncmd)) {
                return;
            }

        default:
            if (codice == 0x01) {
                c64u_uci_testo("NO TARGET", "00,OK");
            } else {
                c64u_uci_testo("", "21,UNKNOWN COMMAND");
            }
            break;
    }
    if (c64u_uci_lavoro) {
        c64u_uci_lavoro_senza = senza;
        c64u_uci_risposta(NULL, 0, "");
        c64u_uci_stato = 0x10;
        return;
    }
    if (senza) {
        c64u_uci_risposta(NULL, 0, "");
        c64u_uci_stato = 0x00;
        return;
    }
    c64u_uci_stato = c64u_uci_ancora ? 0x30 : 0x20;
}

static uint8_t c64u_uci_registro(void)
{
    uint8_t s = (uint8_t)(c64u_uci_stato | c64u_uci_errore);




    if (c64u_uci_stato == 0x10) {
        s |= c64u_http && c64u_rete_ncmd == 0 ? 0x02 : 0x01;
    }
    if ((c64u_uci_stato & 0x20) && c64u_uci_prisp < c64u_uci_nrisp) {
        s |= 0x80;
    }
    if ((c64u_uci_stato & 0x20) && c64u_uci_pst < c64u_uci_nst) {
        s |= 0x40;
    }
    return s;
}

static uint8_t c64u_uci_guarda(uint16_t a)
{
    switch (a & 7) {
        case 3:
            return 0x00;
        case 4:
            return c64u_uci_registro();
        case 5:
            return c64u_uci_irq_attivo() ? 0x49 : 0xc9;
        case 6:
            return ((c64u_uci_stato & 0x20) && c64u_uci_prisp < c64u_uci_nrisp) ? c64u_uci_risp[c64u_uci_prisp] : 0x00;
        case 7:
            return ((c64u_uci_stato & 0x20) && c64u_uci_pst < c64u_uci_nst) ? c64u_uci_st[c64u_uci_pst] : 0x00;
        default:
            return 0xff;
    }
}

static uint8_t c64u_uci_leggi(uint16_t a)
{
    uint8_t v;

    if (c64u_uci_stato == 0x10 && (a & 7) == 4) {
        c64u_rete_guarda();
    }
    v = c64u_uci_guarda(a);
    if ((a & 7) == 6 && (c64u_uci_stato & 0x20) && c64u_uci_prisp < c64u_uci_nrisp) {
        c64u_uci_prisp++;
    }
    if ((a & 7) == 7 && (c64u_uci_stato & 0x20) && c64u_uci_pst < c64u_uci_nst) {
        c64u_uci_pst++;
    }
    if ((a & 7) >= 6) {
        c64u_uci_irq_si = 0;
    }
    c64u_uci_linea();
    return v;
}

void c64u_uci_reset(void)
{
    c64u_uci_lavoro = 0;
    c64u_rete_via(1);
    c64u_uci_stato = 0x00;
    c64u_uci_errore = 0x00;
    c64u_uci_ncmd = 0;
    c64u_uci_risposta(NULL, 0, "");
    c64u_uci_irq_si = 0;
    c64u_uci_linea();
}

static void c64u_uci_scrivi(uint16_t a, uint8_t v)
{
    const uint8_t prima = c64u_uci_stato;

    if ((a & 7) == 5) {
        c64u_uci_cmd[c64u_uci_ncmd < C64U_UCI_CMD ? c64u_uci_ncmd++ : C64U_UCI_CMD - 1] = v;
        return;
    }
    if ((a & 7) != 4) {
        return;
    }
    if (v & 0x08) {
        c64u_uci_errore = 0x00;
    }
    if (v & 0x01) {
        c64u_uci_irq_si = (v & 0x20) != 0;
        if (prima == 0x00) {
            c64u_uci_esegui();
            c64u_uci_ncmd = 0;
        } else {
            c64u_uci_errore = 0x08;
        }
    }
    if ((v & 0x02) && (prima & 0x20)) {
        c64u_uci_irq_si = 0;
    }
    if ((v & 0x02) && prima == 0x30) {
        if (c64u_http != 2 || !c64u_http_esegui(NULL, 0)) {
            c64u_uci_stato = c64u_uci_dopo() ? 0x30 : 0x20;
        }
    } else if ((v & 0x02) && (prima & 0x20)) {
        c64u_uci_stato = 0x00;
        c64u_uci_risposta(NULL, 0, "");
    }
    if (v & 0x04) {
        c64u_uci_dos_abort();
        c64u_rete_via(0);
        c64u_uci_stato = 0x00;
        c64u_uci_ncmd = 0;
        c64u_uci_risposta(NULL, 0, "");
    }
    c64u_uci_linea();
}

static io_source_t c64u_uci_dispositivo = {
    "C64U Command Interface", /* name of the device */
    IO_DETACH_NEVER,
    IO_DETACH_NO_RESOURCE,    /* does not use a resource for detach */
    0xdf18, 0xdf1f, 0x07,
    1,                        /* read is always valid */
    c64u_uci_scrivi,          /* store function */
    NULL,                     /* NO poke function */
    c64u_uci_leggi,           /* read function */
    c64u_uci_guarda,          /* peek function */
    NULL,
    IO_CART_ID_NONE,          /* not a cartridge */
    IO_PRIO_HIGH,
    0,                        /* insertion order, gets filled in by the registration function */
    IO_MIRROR_NONE            /* NO mirroring */
};





static int c64u_uci_voluta = 0;
static int c64u_uci_cartuccia = 0;

static void c64u_uci_dove(void)
{
    const uint16_t da = c64u_uci_cartuccia ? 0xde18 : 0xdf18;
    const int serve = c64u_uci_voluta || c64u_uci_cartuccia;

    if (c64u_uci_io != NULL && (!serve || c64u_uci_dispositivo.start_address != da)) {
        io_source_unregister(c64u_uci_io);
        c64u_uci_io = NULL;
    }
    if (serve && c64u_uci_io == NULL) {
        c64u_uci_dispositivo.start_address = da;
        c64u_uci_dispositivo.end_address = (uint16_t)(da + 7);
        c64u_uci_reset();
        c64u_uci_io = io_source_register(&c64u_uci_dispositivo);
    }
    c64u_uci_linea();
}


void c64u_uci_easyflash(int si)
{
    if (&emux_c64u != NULL && emux_c64u) {
        c64u_uci_cartuccia = si;
        c64u_uci_dove();
        printf("[C64U] UCI: %s\n", si ? "con una EasyFlash a $DE1C-$DE1F" : c64u_uci_voluta ? "di nuovo a $DF1C-$DF1F" : "spenta, come dice il menu");
    }
}


static int c64u_uci_sbloccata;
int c64u_uci_accendi(int on)
{
    c64u_uci_sbloccata = 0;
    c64u_uci_voluta = on != 0;
    c64u_uci_dove();
    return c64u_uci_io != NULL;
}
























#include "alarm.h"
#include "interrupt.h"
#include "machine.h"
#include "maincpu.h"
#include "sound.h"

#define C64U_AU_VOCI 8

typedef struct c64u_au_voce_s {
    int enable, repeat, interrupt, interleave, mono16;
    uint32_t start, rep_a, rep_b, len;
    unsigned int rate, vol, pan;
    int stato;
    uint32_t pos;
    int16_t out;
    int16_t dati;
    uint8_t reg_l;
    double resto;
} c64u_au_voce_t;

static c64u_au_voce_t c64u_au_v[C64U_AU_VOCI];
static uint8_t c64u_au_irq = 0;
static int c64u_au_linea = 0;
static io_source_list_t *c64u_au_io = NULL;
static int c64u_au_pronto = 0;
static double c64u_au_ora = 0.0;
static double c64u_au_visite = 12.687 ;
static double c64u_au_cicli_sec = 985248.0;
static int c64u_au_velocita = 48000;
static double c64u_au_hpf_a = 0.99935;
static double c64u_au_x1[2] = {0.0, 0.0}, c64u_au_y1[2] = {0.0, 0.0};
static int c64u_au_picco[2] = {0, 0};
static unsigned int c64u_au_int_num = 0;
static alarm_t *c64u_au_allarme = NULL;
static uint16_t c64u_au_offset = 0;
static int c64u_au_chip_ok = 0;









#define C64U_AU_ANELLO 8192
static int32_t c64u_au_anello[C64U_AU_ANELLO][3];
static int c64u_au_testa = 0, c64u_au_n = 0;
static int c64u_au_su = 0;
static double c64u_au_prossimo = 0.0;
static CLOCK c64u_au_allarme_clk = 0;
static unsigned long c64u_au_n_sincro = 0, c64u_au_n_letture = 0, c64u_au_n_libere = 0, c64u_au_n_persi = 0;
#ifdef RASPI_COMPILE
extern int sid_coda_accesa;
extern void sound_coda_ferma(void);
extern void sound_coda_fianco_registra(sound_chip_t *chip, int (*mescola)(int16_t *pbuf, int nr, int soc),
                                       void (*avviso)(int accesa));
#endif

static int c64u_au_a_cicli(void)
{
    return 0;
}

static int c64u_au_canali(void)
{
    return 1;
}

static int c64u_au_chip_init(sound_t *psid, int speed, int cycles_per_sec)
{
    c64u_au_velocita = speed > 0 ? speed : 48000;
    if (cycles_per_sec > 0) {
        c64u_au_cicli_sec = (double)cycles_per_sec;
        c64u_au_visite = 12500000.0 / c64u_au_cicli_sec;
    }
    c64u_au_hpf_a = 1.0 - 2.0 * 3.14159265358979 * 5.0 / (double)c64u_au_velocita;
    return 1;
}

static int c64u_au_chip_calcola(sound_t **psid, int16_t *pbuf, int nr, int soc, int scc, CLOCK *delta_t);

static sound_chip_t c64u_audio_chip = {
    NULL,                     /* NO sound chip open function */
    c64u_au_chip_init,        /* sound chip init function */
    NULL,                     /* NO sound chip close function */
    c64u_au_chip_calcola,     /* sound chip calculate samples function */
    NULL,
    NULL,
    NULL,
    c64u_au_a_cicli,
    c64u_au_canali,           /* one channel (the stereo is written by the chip itself) */
    0
};


extern int reu_c64u_byte(unsigned int ind);
static uint8_t c64u_au_byte(uint32_t a)
{
    a &= 0x3ffffff;
    if (a < 0x1000000) {
        return 0;
    }
    return (uint8_t)reu_c64u_byte(a - 0x1000000);
}


static void c64u_au_leggi_dati(c64u_au_voce_t *v)
{
    if (!v->mono16) {
        uint8_t h = c64u_au_byte(v->start + v->pos);
        v->pos = (v->pos + (v->interleave ? 2 : 1)) & 0xffffff;
        v->dati = (int16_t)(((unsigned int)h << 8) | v->reg_l);
    } else {
        uint8_t l = c64u_au_byte(v->start + v->pos);
        uint8_t h;
        v->pos = (v->pos + 1) & 0xffffff;
        h = c64u_au_byte(v->start + v->pos);
        v->pos = (v->pos + (v->interleave ? 3 : 1)) & 0xffffff;
        v->reg_l = l;
        v->dati = (int16_t)(((unsigned int)h << 8) | l);
    }
}


static double c64u_au_periodo(const c64u_au_voce_t *v)
{
    return (double)(v->mono16 ? 2 : 1) + 2.0 * ((double)v->rate + 1.0);
}


static void c64u_au_esce(int n)
{
    c64u_au_voce_t *v = &c64u_au_v[n];

    v->out = v->dati;
    if (v->pos == v->rep_b) {
        if (v->enable && v->repeat) {
            v->pos = v->rep_a;
        }
    } else if (v->pos == v->len) {
        v->stato = v->enable ? 2 : 0;
        if (v->interrupt) {
            c64u_au_irq |= (uint8_t)(1 << n);
        }
        return;
    }
    c64u_au_leggi_dati(v);
}

static void c64u_au_avanza_voce(int n, double visite)
{
    c64u_au_voce_t *v = &c64u_au_v[n];
    long giri = 0;

    while (v->stato == 1 && visite >= v->resto) {
        visite -= v->resto;
        c64u_au_esce(n);
        v->resto = c64u_au_periodo(v);
        if (++giri > 200000) {
            visite = 0.0;
            break;
        }
    }
    if (v->stato == 1) {
        v->resto -= visite;
    }
}


static void c64u_au_linea_irq(void)
{
    int l = (c64u_au_irq != 0 && c64u_au_io != NULL) ? 1 : 0;

    if (l != c64u_au_linea && c64u_au_chip_ok) {
        c64u_au_linea = l;
        maincpu_set_irq(c64u_au_int_num, l);
    }
}


static void c64u_au_avanza(double t)
{
    double vis;
    int n;

    if (t <= c64u_au_ora) {
        if (t < c64u_au_ora - 4000000.0) {
            c64u_au_ora = t;
        }
        return;
    }
    vis = (t - c64u_au_ora) * c64u_au_visite;
    c64u_au_ora = t;
    for (n = 0; n < C64U_AU_VOCI; n++) {
        if (c64u_au_v[n].stato == 1) {
            c64u_au_avanza_voce(n, vis);
        }
    }
    c64u_au_linea_irq();
}


static void c64u_au_prevedi(void)
{
    double meglio = -1.0;
    int n;

    if (c64u_au_allarme == NULL) {
        return;
    }
    for (n = 0; n < C64U_AU_VOCI; n++) {
        const c64u_au_voce_t *v = &c64u_au_v[n];
        uint32_t passo, dl, db, kl;
        double t;

        if (v->stato != 1 || !v->interrupt || (c64u_au_irq & (1 << n))) {
            continue;
        }
        passo = v->mono16 ? (v->interleave ? 4 : 2) : (v->interleave ? 2 : 1);
        dl = (v->len - v->pos) & 0xffffff;
        if (v->rep_b == v->len || (dl % passo) != 0) {
            continue;
        }
        kl = dl / passo;
        db = (v->rep_b - v->pos) & 0xffffff;
        if (v->enable && v->repeat && (db % passo) == 0 && db / passo < kl) {
            continue;
        }
        t = c64u_au_ora + (v->resto + (double)kl * c64u_au_periodo(v)) / c64u_au_visite;
        if (meglio < 0.0 || t < meglio) {
            meglio = t;
        }
    }
    if (meglio < 0.0) {
        alarm_unset(c64u_au_allarme);
        c64u_au_allarme_clk = 0;
    } else {
        CLOCK c = (CLOCK)meglio + 1;
        if (c <= maincpu_clk) {
            c = maincpu_clk + 1;
        }
        alarm_set(c64u_au_allarme, c);
        c64u_au_allarme_clk = c;
    }
}

static int32_t c64u_au_sat21(int32_t x);


static int c64u_au_g[4] = {121, 39, 39, 121};

void c64u_audio_mixer_imposta(int lsx, int ldx, int rsx, int rdx)
{
    c64u_au_g[0] = lsx;
    c64u_au_g[1] = ldx;
    c64u_au_g[2] = rsx;
    c64u_au_g[3] = rdx;
}

int c64u_audio_mixer_guarda(int quale)
{
    return c64u_au_g[quale & 3];
}



static void c64u_au_un_campione(double t, double *y)
{
    int32_t acl = 0, acr = 0;
    double l, r;
    int n, k;

    c64u_au_avanza(t);
    for (n = 0; n < C64U_AU_VOCI; n++) {
        const c64u_au_voce_t *v = &c64u_au_v[n];
        int32_t sc = ((int32_t)v->out * (int32_t)v->vol) >> 5;
        int32_t pl = (v->pan & 8) ? (int32_t)((~v->pan) & 7) : 7;
        int32_t pr = (v->pan & 8) ? 7 : (int32_t)(v->pan & 7);
        if (n == 0) {
            acl = sc * pl;
            acr = sc * pr;
        } else {
            acl = c64u_au_sat21(acl + sc * pl);
            acr = c64u_au_sat21(acr + sc * pr);
        }
    }
    acl >>= 3;
    acr >>= 3;
    l = ((double)acl * (double)c64u_au_g[0] + (double)acr * (double)c64u_au_g[2]) / 512.0;
    r = ((double)acl * (double)c64u_au_g[1] + (double)acr * (double)c64u_au_g[3]) / 512.0;
    y[0] = l - c64u_au_x1[0] + c64u_au_hpf_a * c64u_au_y1[0];
    y[1] = r - c64u_au_x1[1] + c64u_au_hpf_a * c64u_au_y1[1];
    c64u_au_x1[0] = l;
    c64u_au_x1[1] = r;
    c64u_au_y1[0] = y[0];
    c64u_au_y1[1] = y[1];
    for (k = 0; k < 2; k++) {
        int a = (int)(y[k] < 0 ? -y[k] : y[k]);
        if (a > c64u_au_picco[k]) {
            c64u_au_picco[k] = a;
        }
    }
}


static int c64u_au_zitto(void)
{
    int n;

    for (n = 0; n < C64U_AU_VOCI; n++) {
        if (c64u_au_v[n].stato == 1) {
            return 0;
        }
    }
    return c64u_au_y1[0] < 1.0 && c64u_au_y1[0] > -1.0 && c64u_au_y1[1] < 1.0 && c64u_au_y1[1] > -1.0;
}



static void c64u_au_coda(int accesa)
{
    int n;

    if (accesa) {
        c64u_au_su = 1;
        c64u_au_testa = 0;
        c64u_au_n = 0;
        c64u_au_prossimo = (double)maincpu_clk + c64u_au_cicli_sec / (double)c64u_au_velocita;
        if (c64u_au_pronto) {
            c64u_au_avanza((double)maincpu_clk);
        }
        c64u_audio_chip.chip_enabled = 0;
        return;
    }
    if (!c64u_au_su) {
        return;
    }
    c64u_au_su = 0;
    c64u_au_n = 0;
    for (n = 0; n < C64U_AU_VOCI; n++) {
        if (c64u_au_v[n].stato == 1 && c64u_au_chip_ok) {
            c64u_audio_chip.chip_enabled = 1;
        }
    }
}


static int c64u_au_a_fianco(void)
{
#ifdef RASPI_COMPILE
    if (c64u_au_su && !sid_coda_accesa) {
        c64u_au_coda(0);
    }
    return c64u_au_su && c64u_au_pronto;
#else
    return 0;
#endif
}


static void c64u_au_rendi_fino(double t)
{
    double passo = c64u_au_cicli_sec / (double)c64u_au_velocita;



    if (t < c64u_au_prossimo - 4000000.0 || t > c64u_au_prossimo + 4000000.0) {
        c64u_au_prossimo = t + passo;
    }
    while (c64u_au_prossimo <= t) {
        int32_t *c;
        double y[2];

        if (c64u_au_n >= C64U_AU_ANELLO) {
            c64u_au_testa = (c64u_au_testa + 1) % C64U_AU_ANELLO;
            c64u_au_n--;
            c64u_au_n_persi++;
        }
        c = c64u_au_anello[(c64u_au_testa + c64u_au_n) % C64U_AU_ANELLO];
        if (c64u_au_zitto()) {
            c64u_au_y1[0] = c64u_au_y1[1] = 0.0;
            c[0] = c[1] = c[2] = 0;
        } else {
            c64u_au_un_campione(c64u_au_prossimo, y);
            c[0] = (int32_t)(int)y[0];
            c[1] = (int32_t)(int)y[1];
            c[2] = (int32_t)(int)((y[0] + y[1]) / 2.0);
        }
        c64u_au_n++;
        c64u_au_prossimo += passo;
    }
    c64u_au_avanza(t);
}



static int c64u_au_mescola(int16_t *pbuf, int nr, int soc)
{
    int i, m;

    if (nr <= 0 || !c64u_au_a_fianco()) {
        return 0;
    }
    c64u_au_rendi_fino((double)maincpu_clk);
    m = nr < c64u_au_n ? nr : c64u_au_n;
    for (i = 0; i < m; i++) {
        const int32_t *c = c64u_au_anello[(c64u_au_testa + i) % C64U_AU_ANELLO];
        if (soc >= 2) {
            pbuf[i * soc] = sound_audio_mix(pbuf[i * soc], (int)c[0]);
            pbuf[i * soc + 1] = sound_audio_mix(pbuf[i * soc + 1], (int)c[1]);
        } else {
            pbuf[i] = sound_audio_mix(pbuf[i], (int)c[2]);
        }
    }
    c64u_au_testa = (c64u_au_testa + m) % C64U_AU_ANELLO;
    c64u_au_n -= m;
    if (c64u_au_n > C64U_AU_ANELLO / 2) {
        int via = c64u_au_n - C64U_AU_ANELLO / 2;
        c64u_au_testa = (c64u_au_testa + via) % C64U_AU_ANELLO;
        c64u_au_n -= via;
        c64u_au_n_persi += (unsigned long)via;
    }
    return m;
}





int c64u_354_dato(int quale)
{
    switch (quale) {
        case 0:
#ifdef RASPI_COMPILE
            return sid_coda_accesa;
#else
            return 0;
#endif
        case 1:
            return c64u_au_su;
        case 2:
            return c64u_au_n;
        case 3:
            return (int)c64u_au_n_persi;
        case 4:
            return (int)c64u_au_n_sincro;
        case 5:
            return (int)c64u_au_n_letture;
        case 6:
            return (int)c64u_au_n_libere;
        case 7:
            return c64u_au_pronto;
        case 8:
            return c64u_au_v[0].stato;
        case 9:
            return (int)(c64u_au_v[0].pos & 0xffffff);
        case 10:
            return c64u_au_picco[0];
        case 11:
            return c64u_au_picco[1];
        case 12:
            return c64u_audio_chip.chip_enabled;
        default:
            return -1;
    }
}

static void c64u_au_suona_allarme(CLOCK offset, void *data)
{
    alarm_unset(c64u_au_allarme);
    c64u_au_allarme_clk = 0;
    if (c64u_au_a_fianco()) {
        c64u_au_rendi_fino((double)(maincpu_clk - offset));
    } else {
        c64u_au_avanza((double)(maincpu_clk - offset));
    }
    c64u_au_prevedi();
}


static void c64u_au_sincro(int forza)
{
    c64u_au_n_sincro++;
    if (c64u_au_a_fianco()) {
        c64u_au_rendi_fino((double)maincpu_clk);
        return;
    }
    if (c64u_au_chip_ok && (c64u_audio_chip.chip_enabled || forza)) {
        sound_read(c64u_au_offset, 0);
    }
    c64u_au_avanza((double)maincpu_clk);
}

static uint8_t c64u_au_guarda(uint16_t addr)
{
    return (addr & 1) ? 0x10 : c64u_au_irq;
}

static uint8_t c64u_au_leggi(uint16_t addr)
{
    c64u_au_n_letture++;
    if ((addr & 1) || c64u_au_allarme_clk == 0 || maincpu_clk + 1 < c64u_au_allarme_clk) {
        c64u_au_n_libere++;
        return c64u_au_guarda(addr);
    }
    c64u_au_sincro(0);
    return c64u_au_guarda(addr);
}

static void c64u_au_avvia(c64u_au_voce_t *v)
{
    c64u_au_sincro(1);
    v->stato = 1;
    v->pos = 0;
    v->out = 0;
    c64u_au_leggi_dati(v);
    v->resto = 1.0 + c64u_au_periodo(v);
    c64u_au_picco[0] = c64u_au_picco[1] = 0;
    if (c64u_au_chip_ok && !c64u_au_a_fianco()) {
        c64u_audio_chip.chip_enabled = 1;
    }
}

static void c64u_au_scrivi(uint16_t addr, uint8_t val)
{
    int a = (int)(addr & 0xff) - 0x20;
    int n = a >> 5;
    c64u_au_voce_t *v;

    if (a < 0 || n >= C64U_AU_VOCI) {
        return;
    }
    c64u_au_sincro(0);
    v = &c64u_au_v[n];
    switch (a & 0x1f) {
        case 0x00:
            v->enable = val & 1;
            v->repeat = (val >> 1) & 1;
            v->interrupt = (val >> 2) & 1;
            v->interleave = (val >> 6) & 1;
            v->mono16 = (val & 0x30) ? 1 : 0;
            if ((v->stato == 1 && !v->enable && !v->repeat) || (v->stato == 2 && !v->enable)) {
                v->stato = 0;
            }
            if (v->stato == 0 && v->enable) {
                c64u_au_avvia(v);
            }
            break;
        case 0x01:
            v->vol = val & 0x3f;
            break;
        case 0x02:
            v->pan = val & 0x0f;
            break;
        case 0x04:
            v->start = (v->start & 0x00ffffff) | ((uint32_t)(val & 3) << 24);
            break;
        case 0x05:
            v->start = (v->start & 0x0300ffff) | ((uint32_t)val << 16);
            break;
        case 0x06:
            v->start = (v->start & 0x03ff00ff) | ((uint32_t)val << 8);
            break;
        case 0x07:
            v->start = (v->start & 0x03ffff00) | val;
            break;
        case 0x09:
            v->len = (v->len & 0x00ffff) | ((uint32_t)val << 16);
            break;
        case 0x0a:
            v->len = (v->len & 0xff00ff) | ((uint32_t)val << 8);
            break;
        case 0x0b:
            v->len = (v->len & 0xffff00) | val;
            break;
        case 0x0e:
            v->rate = (v->rate & 0x00ff) | ((unsigned int)val << 8);
            break;
        case 0x0f:
            v->rate = (v->rate & 0xff00) | val;
            break;
        case 0x11:
            v->rep_a = (v->rep_a & 0x00ffff) | ((uint32_t)val << 16);
            break;
        case 0x12:
            v->rep_a = (v->rep_a & 0xff00ff) | ((uint32_t)val << 8);
            break;
        case 0x13:
            v->rep_a = (v->rep_a & 0xffff00) | val;
            break;
        case 0x15:
            v->rep_b = (v->rep_b & 0x00ffff) | ((uint32_t)val << 16);
            break;
        case 0x16:
            v->rep_b = (v->rep_b & 0xff00ff) | ((uint32_t)val << 8);
            break;
        case 0x17:
            v->rep_b = (v->rep_b & 0xffff00) | val;
            break;
        case 0x1f:
            if (val & 1) {
                c64u_au_irq &= (uint8_t)~(1 << n);
            }
            if (val == 0xff) {
                c64u_au_irq = 0;
            }
            break;
        default:
            break;
    }
    c64u_au_prevedi();
    c64u_au_linea_irq();
}


static int32_t c64u_au_sat21(int32_t x)
{
    return x > 1048575 ? 1048575 : (x < -1048576 ? -1048576 : x);
}

static int c64u_au_chip_calcola(sound_t **psid, int16_t *pbuf, int nr, int soc, int scc, CLOCK *delta_t)
{
    double passo = c64u_au_cicli_sec / (double)c64u_au_velocita;
    double t0 = (double)maincpu_clk - passo * (double)nr;
    int i, n, suona = 0;

    for (i = 0; i < nr; i++) {
        double y[2];

        c64u_au_un_campione(t0 + passo * (double)(i + 1), y);
        if (soc >= 2) {
            pbuf[i * soc] = sound_audio_mix(pbuf[i * soc], (int)y[0]);
            pbuf[i * soc + 1] = sound_audio_mix(pbuf[i * soc + 1], (int)y[1]);
        } else {
            pbuf[i] = sound_audio_mix(pbuf[i], (int)((y[0] + y[1]) / 2.0));
        }
    }
    for (n = 0; n < C64U_AU_VOCI; n++) {
        if (c64u_au_v[n].stato == 1) {
            suona = 1;
        }
    }
    if (!suona && c64u_au_y1[0] < 1.0 && c64u_au_y1[0] > -1.0 && c64u_au_y1[1] < 1.0 && c64u_au_y1[1] > -1.0) {
        c64u_audio_chip.chip_enabled = 0;
        c64u_au_y1[0] = c64u_au_y1[1] = 0.0;
    }
    return nr;
}

static io_source_t c64u_au_dispositivo = {
    "C64U Ultimate Audio",    /* name of the device */
    IO_DETACH_NEVER,
    IO_DETACH_NO_RESOURCE,    /* does not use a resource for detach */
    0xdf20, 0xdfff, 0xff,
    1,                        /* read is always valid */
    c64u_au_scrivi,           /* store function */
    NULL,                     /* NO poke function */
    c64u_au_leggi,            /* read function */
    c64u_au_guarda,           /* peek function */
    NULL,
    IO_CART_ID_NONE,          /* not a cartridge */
    IO_PRIO_HIGH,
    0,                        /* insertion order, gets filled in by the registration function */
    IO_MIRROR_NONE            /* NO mirroring */
};




static unsigned int c64u_uci_int_num = 0;
static alarm_t *c64u_uci_allarme = NULL;
static int c64u_uci_armato = 0;

static int c64u_uci_irq_attivo(void)
{
    return c64u_uci_allarme != NULL && (c64u_uci_stato & 0x20) && c64u_uci_irq_si && c64u_uci_io != NULL;
}

static void c64u_uci_linea(void)
{
    if (c64u_uci_allarme == NULL) {
        return;
    }
    maincpu_set_irq(c64u_uci_int_num, c64u_uci_irq_attivo());
    if (c64u_uci_irq_si && c64u_uci_stato == 0x10 && c64u_uci_io != NULL) {
        if (!c64u_uci_armato) {
            alarm_set(c64u_uci_allarme, maincpu_clk + 1000);
            c64u_uci_armato = 1;
        }
    } else if (c64u_uci_armato) {
        alarm_unset(c64u_uci_allarme);
        c64u_uci_armato = 0;
    }
}

static void c64u_uci_suona_allarme(CLOCK offset, void *data)
{
    alarm_unset(c64u_uci_allarme);
    c64u_uci_armato = 0;
    if (c64u_uci_irq_si && c64u_uci_stato == 0x10) {
        c64u_rete_guarda();
    }
    c64u_uci_linea();
}


void c64u_audio_sound_chip_init(void)
{
    c64u_au_offset = sound_chip_register(&c64u_audio_chip);
    c64u_au_int_num = interrupt_cpu_status_int_new(maincpu_int_status, "C64U Ultimate Audio");
    c64u_au_allarme = alarm_new(maincpu_alarm_context, "C64U Ultimate Audio", c64u_au_suona_allarme, NULL);
    c64u_uci_int_num = interrupt_cpu_status_int_new(maincpu_int_status, "C64U Command Interface");
    c64u_uci_allarme = alarm_new(maincpu_alarm_context, "C64U Command Interface", c64u_uci_suona_allarme, NULL);
    c64u_au_chip_ok = 1;
#ifdef RASPI_COMPILE
    sound_coda_fianco_registra(&c64u_audio_chip, c64u_au_mescola, c64u_au_coda);
#endif
}


void c64u_audio_reset_c64(void)
{
    int n;

    if (!c64u_au_pronto) {
        return;
    }
    if (c64u_au_a_fianco()) {
        c64u_au_rendi_fino((double)maincpu_clk);
    } else {
        c64u_au_avanza((double)maincpu_clk);
    }
    for (n = 0; n < C64U_AU_VOCI; n++) {
        if (c64u_au_v[n].stato != 0) {
            c64u_au_v[n].stato = c64u_au_v[n].enable ? 2 : 0;
        }
    }
    c64u_au_irq = 0;
    if (c64u_au_allarme != NULL) {
        alarm_unset(c64u_au_allarme);
    }
    c64u_au_allarme_clk = 0;
    c64u_au_linea_irq();
    c64u_au_ora = (double)maincpu_clk;
}



int c64u_audio_accendi(int on)
{
    if (!c64u_au_chip_ok) {
        return 0;
    }
    if (!c64u_au_pronto) {
        int n;
        long c = machine_get_cycles_per_second();
        memset(c64u_au_v, 0, sizeof(c64u_au_v));
        for (n = 0; n < C64U_AU_VOCI; n++) {
            c64u_au_v[n].vol = 32;
            c64u_au_v[n].pan = 8;
        }
        if (c > 0) {
            c64u_au_cicli_sec = (double)c;
            c64u_au_visite = 12500000.0 / c64u_au_cicli_sec;
        }
        c64u_au_ora = (double)maincpu_clk;
        c64u_au_pronto = 1;
#ifdef RASPI_COMPILE
        if (sid_coda_accesa) {
            sound_coda_ferma();
        }
#endif
    }
    if (on && c64u_au_io == NULL) {
        if (c64u_au_a_fianco()) {
            c64u_au_rendi_fino((double)maincpu_clk);
        } else {
            c64u_au_avanza((double)maincpu_clk);
        }
        c64u_au_io = io_source_register(&c64u_au_dispositivo);
    } else if (!on && c64u_au_io != NULL) {
        io_source_unregister(c64u_au_io);
        c64u_au_io = NULL;
    }
    c64u_au_linea_irq();
    return c64u_au_io != NULL;
}



int c64u_audio_dato(int quale)
{
    switch (quale) {
        case 0:
            return c64u_au_io != NULL;
        case 1:
            return c64u_au_v[0].stato;
        case 2:
            return (int)c64u_au_v[0].pos;
        case 3:
            return c64u_au_v[0].out;
        case 4:
            return c64u_au_irq;
        case 5:
            return c64u_au_linea;
        case 6:
            return c64u_au_picco[0];
        case 7:
            return c64u_au_picco[1];
        case 8:
            return c64u_audio_chip.chip_enabled;
        case 9:
            return (int)c64u_au_cicli_sec;
        default:
            return -1;
    }
}























#include <ctype.h>
#include <dirent.h>
#include <stdlib.h>
#include <strings.h>
#include <sys/stat.h>



#define C64U_DOS_EL 16
#define C64U_DOS_VOCI 512
#define C64U_DOS_NOME 256
#define C64U_DOS_VIA 1024

typedef struct c64u_dos_voce_s {
    char nome[C64U_DOS_NOME];
    uint8_t attr;
} c64u_dos_voce_t;

typedef struct c64u_dos_s {
    char el[C64U_DOS_EL][C64U_DOS_NOME];
    int nel;
    FILE *f;
    int permessi;
    char fnome[C64U_DOS_NOME];
    char fvia[C64U_DOS_VIA + 4];
    long resta;
    int in_corso;
    c64u_dos_voce_t *voci;
    int nvoci, pvoce;
} c64u_dos_t;

static c64u_dos_t c64u_dos[2];
static int c64u_dos_target = 0;
static uint8_t c64u_dos_buf[65536];
static int c64u_uci_sbloccata = 0, c64u_uci_armata = 0;





extern int bmc_nas_configurato(void) __attribute__((weak));


static int c64u_dos_volume(const char *v)
{
    if (strcasecmp(v, "SD") == 0 || strcasecmp(v, "FLASH") == 0 || strcasecmp(v, "TEMP") == 0) {
        return 1;
    }
    if (strcasecmp(v, "NAS") == 0) {
        return bmc_nas_configurato != NULL && bmc_nas_configurato();
    }
    if ((v[0] == 'U' || v[0] == 'u') && (v[1] == 'S' || v[1] == 's') && (v[2] == 'B' || v[2] == 'b') && v[3] >= '0' && v[3] <= '9'
        && v[4] == '\0') {
        return 1;
    }
    return 0;
}


static void c64u_dos_cd_el(char el[][C64U_DOS_NOME], int *nel, const char *arg)
{
    char pezzo[C64U_DOS_NOME];
    int n = 0;
    const char *p = arg;

    if (*p == '/' || *p == '\\') {
        *nel = 0;
    }
    for (;;) {
        if (*p == '/' || *p == '\\' || *p == '\0') {
            pezzo[n] = '\0';
            if (n > 0 && strcmp(pezzo, ".") != 0) {
                if (strcmp(pezzo, "..") == 0) {
                    if (*nel > 0) {
                        (*nel)--;
                    }
                } else if (*nel < C64U_DOS_EL) {
                    strcpy(el[*nel], pezzo);
                    (*nel)++;
                }
            }
            n = 0;
            if (*p == '\0') {
                break;
            }
        } else if (n < C64U_DOS_NOME - 1) {
            pezzo[n++] = *p;
        }
        p++;
    }
}











extern int bmc_file_in_uso_dal_c64(const char *percorso);

static const char *const c64u_volume_di_serie[4] = {"SD:/C64U/SD", "USB:", "SD:/C64U/USB1", "USB2:"};
static const char *const c64u_volume_nome[4] = {"SD", "USB0", "USB1", "USB2"};
static char c64u_volume_dove[4][256] = {"SD:/C64U/SD", "USB:", "SD:/C64U/USB1", "USB2:"};



void c64u_dos_volume_metti(int n, const char *dove)
{
    size_t l;

    if (n < 0 || n > 3) {
        return;
    }
    snprintf(c64u_volume_dove[n], sizeof(c64u_volume_dove[n]), "%s",
             (dove != NULL && dove[0] != '\0') ? dove : c64u_volume_di_serie[n]);
    l = strlen(c64u_volume_dove[n]);
    while (l > 1 && c64u_volume_dove[n][l - 1] == '/') {
        c64u_volume_dove[n][--l] = '\0';
    }
    if (strcmp(c64u_volume_dove[n], c64u_volume_di_serie[n]) == 0 && strncmp(c64u_volume_dove[n], "SD:/C64U/", 9) == 0) {
        f_mkdir("SD:/C64U");
        f_mkdir(c64u_volume_dove[n]);
    }
    printf("[C64U] volume %s: %s\n", c64u_volume_nome[n], c64u_volume_dove[n]);
}

const char *c64u_dos_volume_dove(int n)
{
    return (n >= 0 && n <= 3) ? c64u_volume_dove[n] : "";
}



extern int bmc_nas_crea_cartella(const char *percorso) __attribute__((weak));
static int c64u_dos_crea_cartella(const char *via)
{
    if (strncasecmp(via, "NAS:", 4) == 0) {
        return (bmc_nas_crea_cartella != NULL && bmc_nas_crea_cartella(via) >= 0) ? 0 : -1;
    }
    return f_mkdir(via) == 0 ? 0 : -1;
}





static void c64u_dos_svuota(char *cartella, int livello)
{
    const size_t l = strlen(cartella);
    int salta = 0;

    for (;;) {
        struct dirent *e;
        DIR *d = opendir(cartella);
        int n = 0, tipo = 0;

        if (d == NULL) {
            return;
        }
        while ((e = readdir(d)) != NULL) {
            if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0 || l + 1 + strlen(e->d_name) >= C64U_DOS_VIA || n++ < salta) {
                continue;
            }
            snprintf(cartella + l, C64U_DOS_VIA - l, "/%s", e->d_name);
            tipo = e->d_type == DT_DIR ? 2 : 1;
            break;
        }
        closedir(d);
        if (tipo == 0) {
            return;
        }
        if (tipo == 2 && livello < C64U_DOS_EL) {
            c64u_dos_svuota(cartella, livello + 1);
        }
        if (remove(cartella) != 0) {
            salta++;
        }
        cartella[l] = '\0';
    }
}



int c64u_temp_stato = 0;
extern void circle_sleep(long us) __attribute__((weak));


static const char *c64u_dos_temp(void)
{
    static char via[C64U_DOS_VIA];
    const int u = &emux_c64u != NULL && emux_c64u;
    const char *temp = u ? "SD:/C64U/TEMP" : "SD:/C64/TEMP";
    DIR *d;
    int n;

    for (n = 0; n < 2; n++) {
        snprintf(via, sizeof(via), "%s/", temp);
        d = opendir(via);
        if (d != NULL) {
            closedir(d);
            n = 0;
            if (__atomic_compare_exchange_n(&c64u_temp_stato, &n, 1, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) {
                snprintf(via, sizeof(via), "%s", temp);
                c64u_dos_svuota(via, 0);
                __atomic_store_n(&c64u_temp_stato, 2, __ATOMIC_SEQ_CST);
            }
            for (n = 0; n < 3000 && circle_sleep != NULL && __atomic_load_n(&c64u_temp_stato, __ATOMIC_SEQ_CST) != 2; n++) {
                circle_sleep(1000);
            }
            return temp;
        }
        f_mkdir(u ? "SD:/C64U" : "SD:/C64");
        f_mkdir(temp);
    }
    return "";
}


static const char *c64u_dos_prefisso(const char *v)
{
    char p[260];
    DIR *d;
    int n;

    if (strcasecmp(v, "NAS") == 0) {
        return "NAS:";
    }
    if (strcasecmp(v, "TEMP") == 0) {
        return c64u_dos_temp();
    }
    if (strcasecmp(v, "FLASH") == 0) {
        const int u = &emux_c64u != NULL && emux_c64u;
        const char *flash = u ? "SD:/C64U/FLASH" : "SD:/C64/FLASH";

        for (n = 0; n < 2; n++) {
            snprintf(p, sizeof(p), "%s/", flash);
            d = opendir(p);
            if (d != NULL) {
                closedir(d);
                return flash;
            }
            f_mkdir(u ? "SD:/C64U" : "SD:/C64");
            f_mkdir(flash);
        }
        return "";
    }
    if (strcasecmp(v, "SD") == 0) {
        n = 0;
    } else {
        n = v[3] - '0' + 1;
        if (n < 1 || n > 3) {
            return "";
        }
    }
    snprintf(p, sizeof(p), "%s/", c64u_volume_dove[n]);
    d = opendir(p);
    if (d != NULL) {
        closedir(d);
        return c64u_volume_dove[n];
    }
    return "";
}






static char c64u_lanciato_sopra[C64U_DOS_VIA] = "";
static char c64u_lanciato_nome[C64U_DOS_NOME] = "";




static char c64u_partito[C64U_DOS_VIA] = "";
static int c64u_partito_adesso = 0;

static void c64u_dos_partito(const char *percorso)
{
    static const char *const programmi[] = {
        ".prg", ".p00", ".d64", ".d71", ".d81", ".d80", ".d82", ".d67", ".d90", ".d1m", ".d2m", ".d4m", ".dhd", ".dnp", ".g64", ".g71", ".p64", ".x64", ".nib", ".nbz"
    };
    const size_t l = percorso != NULL ? strlen(percorso) : 0;
    size_t k;

    c64u_partito[0] = '\0';
    for (k = 0; l > 4 && l < sizeof(c64u_partito) && k < sizeof(programmi) / sizeof(programmi[0]); k++) {
        if (strcasecmp(percorso + l - 4, programmi[k]) == 0) {
            strcpy(c64u_partito, percorso);
            c64u_partito_adesso = 1;
            return;
        }
    }
}


void c64u_dos_dalla_rete(void)
{
    c64u_partito[0] = '\0';
}


extern int autostart_in_progress(void);
void c64u_dos_reset_c64(void)
{
    if (c64u_partito_adesso) {
        c64u_partito_adesso = 0;
    } else {
        c64u_partito[0] = '\0';
    }
}


void c64u_dos_lanciato(const char *percorso)
{
    const char *fine = percorso != NULL ? strrchr(percorso, '/') : NULL;
    const char *inizio = fine;

    c64u_dos_partito(percorso);
    c64u_lanciato_nome[0] = '\0';
    if (fine == NULL) {
        return;
    }
    while (inizio > percorso && inizio[-1] != '/') {
        inizio--;
    }
    if (inizio == percorso || inizio == fine || (size_t)(fine - inizio) >= sizeof(c64u_lanciato_nome)
        || (size_t)(inizio - percorso) > sizeof(c64u_lanciato_sopra)) {
        return;
    }
    memcpy(c64u_lanciato_sopra, percorso, (size_t)(inizio - 1 - percorso));
    c64u_lanciato_sopra[inizio - 1 - percorso] = '\0';
    memcpy(c64u_lanciato_nome, inizio, (size_t)(fine - inizio));
    c64u_lanciato_nome[fine - inizio] = '\0';
}

static int c64u_dos_si_apre(const char *sopra, const char *nome)
{
    static char p[C64U_DOS_VIA + C64U_DOS_NOME + 2];
    DIR *d;

    snprintf(p, sizeof(p), "%s/%s", sopra, nome);
    d = opendir(p);
    if (d == NULL) {
        return 0;
    }
    closedir(d);
    return 1;
}


static int c64u_dos_ospite(char el[][C64U_DOS_NOME], int nel, char *out, size_t max)
{
    const char *sopra;
    int k;
    size_t l;

    if (nel == 0) {
        snprintf(out, max, "/");
        return 0;
    }
    if (!c64u_dos_volume(el[0])) {
        return -1;
    }
    sopra = c64u_dos_prefisso(el[0]);
    if (nel >= 2 && c64u_lanciato_nome[0] != '\0' && strcasecmp(el[1], c64u_lanciato_nome) == 0 && !c64u_dos_si_apre(sopra, el[1])) {
        sopra = c64u_lanciato_sopra;
    }
    snprintf(out, max, "%s/", sopra);
    for (k = 1; k < nel; k++) {
        l = strlen(out);
        if (l + 1 + strlen(el[k]) >= max) {
            out[0] = '\0';
            return -1;
        }
        snprintf(out + l, max - l, "%s%s", k > 1 ? "/" : "", el[k]);
    }
    return 1;
}

static int c64u_dos_cartella_c_e(char el[][C64U_DOS_NOME], int nel)
{
    char h[C64U_DOS_VIA];
    DIR *d;
    int r = c64u_dos_ospite(el, nel, h, sizeof(h));

    if (r == 0) {
        return 1;
    }
    if (r < 0) {
        return 0;
    }
    d = opendir(h);
    if (d == NULL) {
        return 0;
    }
    closedir(d);
    return 1;
}

static void c64u_dos_percorso(c64u_dos_t *d, char *out, size_t max)
{
    int k;
    size_t l;

    snprintf(out, max, "/");
    for (k = 0; k < d->nel; k++) {
        l = strlen(out);
        snprintf(out + l, max - l, "%s/", d->el[k]);
    }
}

static void c64u_dos_butta_elenco(c64u_dos_t *d)
{
    if (d->voci != NULL) {
        free(d->voci);
        d->voci = NULL;
    }
    d->nvoci = d->pvoce = 0;
    if (d->in_corso == 2) {
        d->in_corso = 0;
    }
}

static const char *const c64u_dos_nomi[5] = {"SD", "USB0", "USB1", "USB2", "NAS"};


static int c64u_dos_via_di(const char *percorso, char *via, size_t max)
{
    const char *const *nomi = c64u_dos_nomi;
    static char tutto[C64U_DOS_VIA];
    const char *resto = NULL, *volume = NULL;
    char *fine;
    size_t lungo = 0;
    int k;

    if (percorso == NULL || (size_t)snprintf(tutto, sizeof(tutto), "%s%s", percorso[0] == '/' ? "SD:" : "", percorso) >= sizeof(tutto) || (fine = strrchr(tutto, '/')) == NULL) {
        return 0;
    }
    *fine = '\0';
    for (k = 0; k < 5; k++) {
        const char *dove = c64u_dos_volume(nomi[k]) ? c64u_dos_prefisso(nomi[k]) : "";
        const size_t l = strlen(dove);

        if (l > lungo && strncasecmp(tutto, dove, l) == 0 && (tutto[l] == '/' || tutto[l] == '\0')) {
            lungo = l;
            volume = nomi[k];
            resto = tutto + l;
        }
    }
    return volume != NULL && (size_t)snprintf(via, max, "/%s%s", volume, resto) < max;
}



static int c64u_dos_partenza(char *via, size_t max)
{
    int k;

    if (c64u_partito[0] == '\0') {
        return 0;
    }
    if (c64u_dos_via_di(c64u_partito, via, max)) {
        return 1;
    }
    for (k = 0; k < 5 && c64u_lanciato_nome[0] != '\0'; k++) {
        if (c64u_dos_volume(c64u_dos_nomi[k]) && !c64u_dos_si_apre(c64u_dos_prefisso(c64u_dos_nomi[k]), c64u_lanciato_nome)) {
            return (size_t)snprintf(via, max, "/%s/%s", c64u_dos_nomi[k], c64u_lanciato_nome) < max;
        }
    }
    return 0;
}





int c64u_dos_parti_da(const char *percorso)
{
    static char via[C64U_DOS_VIA];
    int k;

    for (k = 0; k < 2; k++) {
        c64u_dos[k].nel = 0;
        c64u_dos_butta_elenco(&c64u_dos[k]);
    }
    if (!c64u_dos_via_di(percorso, via, sizeof(via))) {


        if (percorso == NULL) {
            return 0;
        }
        c64u_dos_lanciato(percorso);
        if (!c64u_dos_partenza(via, sizeof(via))) {
            return 0;
        }
    }
    c64u_dos_cd_el(c64u_dos[0].el, &c64u_dos[0].nel, via);
    if (!c64u_dos_cartella_c_e(c64u_dos[0].el, c64u_dos[0].nel)) {
        c64u_dos[0].nel = 0;
        return 0;
    }
    memcpy(c64u_dos[1].el, c64u_dos[0].el, sizeof(c64u_dos[1].el));
    c64u_dos[1].nel = c64u_dos[0].nel;
    printf("[C64U] UCI: il DOS parte da %s\n", via);
    return 1;
}



static int c64u_dos_file(c64u_dos_t *d, const char *nome, char *out, size_t max)
{
    static char el[C64U_DOS_EL][C64U_DOS_NOME];
    int nel = d->nel, k;

    for (k = 0; k < nel; k++) {
        strcpy(el[k], d->el[k]);
    }
    c64u_dos_cd_el(el, &nel, nome);
    if (nel < 2) {
        return nel == 1 && !c64u_dos_volume(el[0]) ? 1 : 2;
    }


    if (*nome != '/' && *nome != '\\' && nel == d->nel) {
        for (k = 0; k < nel && strcmp(el[k], d->el[k]) == 0; k++) {
        }
        if (k == nel) {
            return 2;
        }
    }
    if (!c64u_dos_cartella_c_e(el, nel - 1)) {
        return 1;
    }
    return c64u_dos_ospite(el, nel, out, max) > 0 ? 0 : 1;
}

static uint32_t c64u_dos_le32(int da)
{
    return (uint32_t)c64u_uci_cmd[da] | ((uint32_t)c64u_uci_cmd[da + 1] << 8) | ((uint32_t)c64u_uci_cmd[da + 2] << 16)
           | ((uint32_t)c64u_uci_cmd[da + 3] << 24);
}


static void c64u_dos_nome(int da, char *out, size_t max)
{
    int n = c64u_uci_ncmd - da;

    if (n < 0) {
        n = 0;
    }
    if ((size_t)n >= max) {
        n = (int)max - 1;
    }
    memcpy(out, c64u_uci_cmd + da, (size_t)n);
    out[n] = '\0';
}


static int c64u_dos_blocco(c64u_dos_t *d)
{
    long n = d->resta > 512 ? 512 : d->resta;
    size_t letti = 0;
    int ultimo;

    if (d->f != NULL && n > 0) {
        letti = fread(c64u_dos_buf, 1, (size_t)n, d->f);
    }
    d->resta -= (long)letti;
    ultimo = ((long)letti != n) || d->resta <= 0;
    c64u_uci_risposta(c64u_dos_buf, (int)letti, (d->f != NULL && ferror(d->f)) ? "DISK ERROR" : "");
    if (ultimo) {
        d->in_corso = 0;
    }
    return !ultimo;
}


static int c64u_dos_voce(c64u_dos_t *d)
{
    int l, ultimo;

    if (d->voci == NULL || d->pvoce >= d->nvoci) {
        c64u_uci_risposta(NULL, 0, "00,OK");
        d->in_corso = 0;
        return 0;
    }
    c64u_dos_buf[0] = d->voci[d->pvoce].attr;
    l = (int)strlen(d->voci[d->pvoce].nome);
    memcpy(c64u_dos_buf + 1, d->voci[d->pvoce].nome, (size_t)l);
    d->pvoce++;
    ultimo = d->pvoce >= d->nvoci;
    c64u_uci_risposta(c64u_dos_buf, l + 1, ultimo ? "00,OK" : "");
    if (ultimo) {
        d->in_corso = 0;
    }
    return !ultimo;
}

static int c64u_dos_ordine(const void *a, const void *b)
{
    const c64u_dos_voce_t *x = (const c64u_dos_voce_t *)a, *y = (const c64u_dos_voce_t *)b;

    if ((x->attr & 0x10) != (y->attr & 0x10)) {
        return (x->attr & 0x10) ? -1 : 1;
    }
    return strcasecmp(x->nome, y->nome);
}


static const char *c64u_dos_apri_cartella(c64u_dos_t *d)
{
    char h[C64U_DOS_VIA];
    DIR *dir;
    struct dirent *e;
    int r, posti = C64U_DOS_VOCI;

    c64u_dos_butta_elenco(d);
    r = c64u_dos_ospite(d->el, d->nel, h, sizeof(h));
    d->voci = (c64u_dos_voce_t *)malloc(sizeof(c64u_dos_voce_t) * C64U_DOS_VOCI);
    if (d->voci == NULL) {
        return "87,INTERNAL ERROR";
    }
    if (r == 0) {
        static const char *usb[3] = {"USB0", "USB1", "USB2"};
        int n;
        snprintf(d->voci[0].nome, sizeof(d->voci[0].nome), "SD");
        d->voci[0].attr = 0x10;
        d->nvoci = 1;
        for (n = 0; n < 3; n++) {
            if (c64u_dos_prefisso(usb[n])[0] != '\0') {
                snprintf(d->voci[d->nvoci].nome, sizeof(d->voci[d->nvoci].nome), "%s", usb[n]);
                d->voci[d->nvoci].attr = 0x10;
                d->nvoci++;
            }
        }
        for (n = 0; n < 3; n++) {
            static const char *const altri[3] = {"Flash", "Temp", "NAS"};
            if (c64u_dos_volume(altri[n])) {
                snprintf(d->voci[d->nvoci].nome, sizeof(d->voci[d->nvoci].nome), "%s", altri[n]);
                d->voci[d->nvoci].attr = 0x10;
                d->nvoci++;
            }
        }
        return "00,OK";
    }
    dir = r > 0 ? opendir(h) : NULL;
    if (dir == NULL) {
        c64u_dos_butta_elenco(d);
        return "86,CAN'T READ DIRECTORY";
    }
    while ((e = readdir(dir)) != NULL) {
        if (e->d_name[0] == '.' || e->d_name[0] == '\0') {
            continue;
        }
        if (d->nvoci >= posti) {
            c64u_dos_voce_t *piu = (c64u_dos_voce_t *)realloc(d->voci, sizeof(c64u_dos_voce_t) * (size_t)(posti + C64U_DOS_VOCI));
            if (piu == NULL) {
                break;
            }
            d->voci = piu;
            posti += C64U_DOS_VOCI;
        }
        snprintf(d->voci[d->nvoci].nome, sizeof(d->voci[d->nvoci].nome), "%s", e->d_name);
        d->voci[d->nvoci].attr = e->d_type == DT_DIR ? 0x10 : 0x20;
        d->nvoci++;
    }
    closedir(dir);
    qsort(d->voci, (size_t)d->nvoci, sizeof(c64u_dos_voce_t), c64u_dos_ordine);
    return d->nvoci == 0 ? "01,DIRECTORY EMPTY" : "00,OK";
}



extern void bmc_file_data(const char *percorso, unsigned *data, unsigned *ora) __attribute__((weak));
static void c64u_dos_info(const char *via, const char *nome, long dim, int cartella)
{
    const char *punto = strrchr(nome, '.');
    int l = (int)strlen(nome), k;
    unsigned data = 0, ora = 0;

    if (l > 63) {
        l = 63;
    }
    if (bmc_file_data != NULL) {
        bmc_file_data(via, &data, &ora);
    }
    c64u_dos_buf[0] = (uint8_t)dim;
    c64u_dos_buf[1] = (uint8_t)(dim >> 8);
    c64u_dos_buf[2] = (uint8_t)(dim >> 16);
    c64u_dos_buf[3] = (uint8_t)(dim >> 24);
    c64u_dos_buf[4] = (uint8_t)data;
    c64u_dos_buf[5] = (uint8_t)(data >> 8);
    c64u_dos_buf[6] = (uint8_t)ora;
    c64u_dos_buf[7] = (uint8_t)(ora >> 8);
    for (k = 0; k < 3; k++) {
        c64u_dos_buf[8 + k] = (uint8_t)((punto != NULL && (int)strlen(punto + 1) > k) ? toupper((unsigned char)punto[1 + k]) : 0);
    }
    c64u_dos_buf[11] = cartella ? 0x10 : 0x20;
    memcpy(c64u_dos_buf + 12, nome, (size_t)l);
    c64u_uci_risposta(c64u_dos_buf, 12 + l, "00,OK");
}

static const char *c64u_dos_errore_file(void)
{
    return "DISK ERROR";
}



extern void overlay_avviso(const char *testo) __attribute__((weak));
static void c64u_dos_chiudi(c64u_dos_t *d)
{
    if (d->f == NULL) {
        return;
    }
    if (fclose(d->f) != 0 && (d->permessi & 2)) {
        printf("[C64U] UCI: %s non e' stato scritto (scheda piena?)\n", d->fnome);
        if (overlay_avviso != NULL) {
            overlay_avviso("FILE NOT WRITTEN: SD FULL?");
        }
    }
    d->f = NULL;
}






extern const char *menu_c64u_reu_immagine(void) __attribute__((weak));
extern unsigned int menu_c64u_reu_da(void) __attribute__((weak));
extern int menu_c64u_uci(int cosa, int unita, const char *percorso, char *detto, size_t max) __attribute__((weak));
extern int reu_c64u_scrivi(unsigned int ind, const uint8_t *dati, unsigned int n);
extern void reu_c64u_leggi(unsigned int ind, uint8_t *dati, unsigned int n);


static int c64u_reu_dove(const char *nome, char *out, size_t max)
{
    static char el[C64U_DOS_EL][C64U_DOS_NOME];
    int nel = 0;

    if (strchr(nome, ':') != NULL) {
        return (size_t)snprintf(out, max, "%s", nome) < max;
    }
    c64u_dos_cd_el(el, &nel, nome);
    return nel >= 2 && c64u_dos_ospite(el, nel, out, max) > 0;
}


int c64u_reu_preload(int salva, char *detto, size_t max)
{
    const char *nome = menu_c64u_reu_immagine != NULL ? menu_c64u_reu_immagine() : "";
    const unsigned int da = menu_c64u_reu_da != NULL ? menu_c64u_reu_da() : 0;
    unsigned int misura, fatti = 0;
    char h[C64U_DOS_VIA], prima[C64U_DOS_VIA + 4];
    int accesa = 0, kb = 0, c_era = 0, aveva = 0;
    char *punto;
    FILE *f;

    detto[0] = '\0';
    if (resources_get_int("REU", &accesa) < 0 || resources_get_int("REUsize", &kb) < 0 || !accesa || kb <= 0) {
        return -2;
    }
    misura = (unsigned int)kb * 1024;
    if (salva && da >= misura) {
        snprintf(detto, max, "REU Save: Offset %u >= REU size %u, skipping", da, misura);
        return -3;
    }
    f = c64u_reu_dove(nome, h, sizeof(h)) ? fopen(h, "rb") : NULL;
    if (!salva) {
        if (f == NULL) {
            snprintf(detto, max, "REU Load: Failed to open %s: FILE DOESN'T EXIST", nome);
            return -1;
        }
        if (da >= misura) {
            fclose(f);
            snprintf(detto, max, "REU Load: Offset %u >= REU size %u, skipping", da, misura);
            return 0;
        }
    } else if (f != NULL) {
        fclose(f);
        snprintf(prima, sizeof(prima), "%s", h);
        punto = strrchr(prima, '.');
        if (punto == NULL || strchr(punto, '/') != NULL) {
            punto = prima + strlen(prima);
        }
        strcpy(punto, ".bu");
        remove(prima);
        c_era = 1;
        aveva = rename(h, prima) == 0;
    }
    if (salva) {
        f = c64u_reu_dove(nome, h, sizeof(h)) ? fopen(h, "wb") : NULL;
        if (f == NULL) {
            snprintf(detto, max, "REU Save: Failed to open %s: PATH DOESN'T EXIST", nome);
            return -1;
        }
    }
    while (da + fatti < misura) {
        const unsigned int n = misura - da - fatti > sizeof(c64u_dos_buf) ? (unsigned int)sizeof(c64u_dos_buf) : misura - da - fatti;
        size_t m;

        if (salva) {
            reu_c64u_leggi(da + fatti, c64u_dos_buf, n);
            m = fwrite(c64u_dos_buf, 1, n, f);
        } else {
            m = fread(c64u_dos_buf, 1, n, f);
            reu_c64u_scrivi(da + fatti, c64u_dos_buf, (unsigned int)m);
        }
        fatti += (unsigned int)m;
        if (m < n) {
            break;
        }
    }


    if ((fclose(f) != 0 || fatti < misura - da) && salva) {
        if (overlay_avviso != NULL) {
            overlay_avviso("FILE NOT WRITTEN: SD FULL?");
        }
        if (!c_era || aveva) {
            remove(h);
        }
        if (aveva) {
            rename(prima, h);
        }
        snprintf(detto, max, "REU Save: Failed to write %s: DISK ERROR", nome);
        return -1;
    }
    if (salva) {
        snprintf(detto, max, "REU Save: Saved %u bytes from $%06X to %s", fatti, da, nome);
    } else {
        snprintf(detto, max, "REU Load: Loaded %u bytes to $%06X from %s", fatti, da, nome);
    }
    return (int)fatti;
}

static char c64u_uci_via[C64U_DOS_VIA];
static int c64u_uci_unita = 0;

static void c64u_uci_trappola(uint16_t addr, void *data)
{
    static char detto[512];
    const int codice = c64u_uci_lavoro;
    int e;

    c64u_uci_lavoro = 0;
    if (codice == 0 || menu_c64u_uci == NULL) {
        return;
    }
    detto[0] = '\0';
    e = menu_c64u_uci(codice, c64u_uci_unita, c64u_uci_via, detto, sizeof(detto));
    printf("[C64U] UCI: comando $%02x%s%s: %d\n", codice & 0xff, c64u_uci_via[0] != '\0' ? " " : "", c64u_uci_via, e);
    if (c64u_uci_stato != 0x10) {
        return;
    }
    if (c64u_uci_lavoro_senza) {
        c64u_uci_risposta(NULL, 0, "");
        c64u_uci_stato = 0x00;
        c64u_uci_linea();
        return;
    }
    if (codice == 0x05 || codice == 0x06) {
        c64u_uci_risposta(NULL, 0, "");
    } else if (codice == 0x50) {
        c64u_uci_testo(detto, e < 0 ? "88,CANNOT OPEN CONFIG FILE" : e > 0 ? "89,CONFIG FILE HAD ERRORS" : "00,OK");
    } else {
        c64u_uci_testo("", "00,OK");
    }
    c64u_uci_stato = 0x20;
    c64u_uci_linea();
}


static int c64u_uci_arma(int codice, int unita, const char *file)
{
    if (menu_c64u_uci == NULL) {
        return 0;
    }
    snprintf(c64u_uci_via, sizeof(c64u_uci_via), "%s", file);
    c64u_uci_unita = unita;
    c64u_uci_lavoro = codice;
    interrupt_maincpu_trigger_trap(c64u_uci_trappola, NULL);
    return 1;
}


static int c64u_uci_drive(int unita, int *tipo)
{
    int t = 0;

    if (resources_get_int_sprintf("Drive%iType", &t, unita) < 0) {
        t = 0;
    }
    if (tipo != NULL) {
        *tipo = t >= 1580 && t < 1590 ? 2 : t >= 1570 && t < 1580 ? 1 : 0;
    }
    return t;
}


static int c64u_uci_quale_drive(int id)
{
    if (id == 0) {
        return 8;
    }
    return (id == 8 || id == 9) && c64u_uci_drive(id, NULL) != 0 ? id : 0;
}


static int c64u_uci_dischetti(int codice, const char *file, int c_e)
{
    static const char *const note[] = {".d64", ".d71", ".d81", ".g64", ".g71"};
    const char *barra = strrchr(file, '/');
    const char *punto = strrchr(barra != NULL ? barra : file, '.');
    const int unita = c64u_uci_quale_drive(c64u_uci_ncmd > 2 ? c64u_uci_cmd[2] : 0);
    size_t k;

    if (unita == 0) {
        c64u_uci_testo("", "90,DRIVE NOT PRESENT");
        return 1;
    }
    if (codice == 0x23) {
        if (!c_e) {
            c64u_uci_testo("", "82,FILE NOT FOUND");
            return 1;
        }
        for (k = 0; k < sizeof(note) / sizeof(note[0]) && (punto == NULL || strncasecmp(punto, note[k], 4) != 0); k++) {
        }
        if (k == sizeof(note) / sizeof(note[0])) {
            c64u_uci_testo("", "89,NOT A DISK IMAGE");
            return 1;
        }
    }
    return c64u_uci_arma(0x100 + codice, unita, codice == 0x23 ? file : "");
}


extern uint8_t mem_ram[];
extern void easyflash_cancella_settore(int banco, int alto) __attribute__((weak));


static void c64u_uci_salva_memoria(void)
{
    static char el[C64U_DOS_EL][C64U_DOS_NOME];
    char nome[1024], h[C64U_DOS_VIA], stato[64];
    const char *guaio = "PATH DOESN'T EXIST";
    int nel = 0;
    FILE *f;

    c64u_dos_nome(2, nome, sizeof(nome));
    if (c64u_uci_ncmd <= 2) {
        snprintf(nome, sizeof(nome), "/temp/c64_memory.bin");
    }
    c64u_dos_cd_el(el, &nel, nome);
    if (nel >= 2 && c64u_dos_ospite(el, nel, h, sizeof(h)) > 0) {
        f = fopen(h, "wb");
        if (f != NULL) {
            guaio = fwrite(mem_ram, 1, 0x10000, f) == 0x10000 ? NULL : "DISK ERROR";
            if (fclose(f) != 0) {
                guaio = "DISK ERROR";
            }
        }
    }
    if (guaio == NULL) {
        c64u_uci_testo("", "00,OK");
    } else {
        snprintf(stato, sizeof(stato), "87,DISK ERR: %s", guaio);
        c64u_uci_testo("", stato);
    }
}


static void c64u_uci_ef_cancella(void)
{
    if (c64u_uci_ncmd < 5 || c64u_uci_cmd[2] != 0) {
        c64u_uci_testo("", "81,INVALID PARAMS");
        return;
    }
    if (easyflash_cancella_settore != NULL) {
        easyflash_cancella_settore(c64u_uci_cmd[3], c64u_uci_cmd[4] & 0x20);
    }
    c64u_uci_testo("", "00,OK");
}


static int c64u_uci_macchina(int codice)
{
    uint8_t r[24];
    char detto[400];
    int n, k, tipo;

    switch (codice) {
        case 0x03:
            c64u_uci_testo("", "00,OK");
            return 1;
        case 0x0f:
            if (c64u_uci_u2) {
                return 0;
            }
            c64u_uci_salva_memoria();
            return 1;
        case 0x20:
            c64u_uci_ef_cancella();
            return 1;
        case 0x05:
        case 0x06:
        case 0x30:
        case 0x31:
        case 0x32:
        case 0x33:
            return c64u_uci_arma(codice, 0, "");
        case 0x08:
        case 0x09:
            if (c64u_uci_ncmd < 5) {
                c64u_uci_testo("", "81,INVALID PARAMS");
                return 1;
            }
            n = c64u_reu_preload(codice == 0x09, detto + 4, sizeof(detto) - 4);
            for (k = 0; k < 4; k++) {
                detto[k] = (char)((unsigned int)n >> (8 * k));
            }
            for (k = 4; detto[k] != '\0'; k++) {
                detto[k] = (char)toupper((unsigned char)detto[k]);
            }
            printf("[C64U] UCI: %s (%d)\n", detto + 4, n);
            c64u_uci_risposta((const uint8_t *)detto, k, n == -3 ? "86,REU OFFSET > SIZE. NOT SAVED" : n == -2 ? "84,REU NOT ENABLED" : n == -1 ? "85,REU FILE CANNOT BE OPENED" : "00,OK");
            return 1;
        case 0x29:
            for (n = 1, k = 8; k < 10; k++) {
                const int acceso = c64u_uci_drive(k, &tipo) != 0;
                r[n++] = (uint8_t)tipo;
                r[n++] = (uint8_t)k;
                r[n++] = (uint8_t)acceso;
            }
            r[n++] = 0x0f;
            r[n++] = 11;
            r[n++] = 0;
            r[n++] = 0x50;
            r[n++] = 4;
            r[n++] = 0;
            r[0] = (uint8_t)(n / 3);
            c64u_uci_risposta(r, n, "00,OK");
            return 1;
        case 0x34:
        case 0x35:
            c64u_uci_testo(c64u_uci_drive(codice - 0x34 + 8, NULL) != 0 ? "on " : "off", "00,OK");
            return 1;
        default:
            return 0;
    }
}




#define C64U_DOS_FONDO 16

static const char *c64u_dos_copia(char *da, char *a_dove, int cartella, int fondo)
{
    static char via[C64U_DOS_VIA + 4];
    struct stat st;
    const int c_e = stat(a_dove, &st) == 0;
    const char *esito = NULL;
    c64u_dos_voce_t *voci = NULL, *piu;
    int n = 0, posti = 0, k;
    size_t la, lb, ln;
    struct dirent *e;
    DIR *dir;

    if (!cartella) {
        FILE *a, *b;
        size_t m;

        if (c_e) {
            return "FILE EXISTS";
        }
        a = fopen(da, "rb");
        b = a != NULL ? fopen(a_dove, "wb") : NULL;
        if (a == NULL || b == NULL) {
            if (a != NULL) {
                fclose(a);
            }
            return "DISK ERROR";
        }


        while ((m = fread(c64u_dos_buf, 1, sizeof(c64u_dos_buf), a)) > 0) {
            if (fwrite(c64u_dos_buf, 1, m, b) != m) {
                esito = "DISK ERROR";
                break;
            }
        }
        if (ferror(a)) {
            esito = "DISK ERROR";
        }
        fclose(a);
        if (fclose(b) != 0) {
            esito = "DISK ERROR";
        }
        if (esito != NULL) {
            remove(a_dove);
        }
        return esito;
    }
    if (c_e && !S_ISDIR(st.st_mode)) {
        return "FILE EXISTS";
    }
    if (fondo >= C64U_DOS_FONDO) {
        return "INVALID NAME";
    }
    dir = opendir(da);
    if (dir == NULL) {
        return "DISK ERROR";
    }
    while ((e = readdir(dir)) != NULL) {
        if (e->d_name[0] == '.' || e->d_name[0] == '\0') {
            continue;
        }
        if (n >= posti) {
            piu = (c64u_dos_voce_t *)realloc(voci, sizeof(c64u_dos_voce_t) * (size_t)(posti + 64));
            if (piu == NULL) {
                esito = "OUT OF MEMORY";
                break;
            }
            voci = piu;
            posti += 64;
        }
        snprintf(voci[n].nome, sizeof(voci[n].nome), "%s", e->d_name);
        voci[n].attr = e->d_type == DT_DIR ? 0x10 : 0x20;
        n++;
    }
    closedir(dir);
    if (esito == NULL && !c_e) {
        snprintf(via, sizeof(via), "%s%s", a_dove[0] == '/' ? "SD:" : "", a_dove);
        if (c64u_dos_crea_cartella(via) != 0) {
            esito = "DISK ERROR";
        }
    }
    la = strlen(da);
    lb = strlen(a_dove);
    for (k = 0; k < n && esito == NULL; k++) {
        ln = strlen(voci[k].nome);
        if (la + 1 + ln >= C64U_DOS_VIA || lb + 1 + ln >= C64U_DOS_VIA) {
            esito = "INVALID NAME";
            break;
        }
        snprintf(da + la, C64U_DOS_VIA - la, "/%s", voci[k].nome);
        snprintf(a_dove + lb, C64U_DOS_VIA - lb, "/%s", voci[k].nome);
        esito = c64u_dos_copia(da, a_dove, voci[k].attr == 0x10, fondo + 1);
    }
    da[la] = '\0';
    a_dove[lb] = '\0';
    free(voci);
    return esito;
}


static int c64u_uci_dos(int target, int codice)
{
    c64u_dos_t *d = &c64u_dos[target == 2 ? 1 : 0];
    char nome[1024], h[C64U_DOS_VIA], h2[C64U_DOS_VIA], via[C64U_DOS_VIA + 8];
    struct stat st;
    int r, k, nel;
    static char el[C64U_DOS_EL][C64U_DOS_NOME];

    c64u_dos_target = target == 2 ? 1 : 0;
    switch (codice) {
        case 0x02: {
            int fl = c64u_uci_ncmd > 2 ? c64u_uci_cmd[2] : 0;
            int c_e;
            const char *modo;
            c64u_dos_chiudi(d);
            d->in_corso = 0;
            c64u_dos_nome(3, nome, sizeof(nome));
            r = c64u_dos_file(d, nome, h, sizeof(h));
            if (r == 1) {
                c64u_uci_testo("", "PATH DOESN'T EXIST");
                return 1;
            }
            if (r == 2) {
                c64u_uci_testo("", "FILE DOESN'T EXIST");
                return 1;
            }
            c_e = stat(h, &st) == 0;
            if (c_e && S_ISDIR(st.st_mode)) {
                c64u_uci_testo("", "ACCESS DENIED");
                return 1;
            }
            if (fl & 0x04) {
                if (c_e) {
                    c64u_uci_testo("", "FILE EXISTS");
                    return 1;
                }
                modo = "w+b";
            } else if (fl & 0x08) {
                modo = "w+b";
            } else if (fl & 0x10) {
                modo = c_e ? "r+b" : "w+b";
            } else {
                if (!c_e) {
                    c64u_uci_testo("", "FILE DOESN'T EXIST");
                    return 1;
                }
                modo = (fl & 0x02) ? "r+b" : "rb";
            }
            d->f = fopen(h, modo);
            if (d->f == NULL) {
                c64u_uci_testo("", c64u_dos_errore_file());
                return 1;
            }
            snprintf(d->fnome, sizeof(d->fnome), "%s", strrchr(h, '/') != NULL ? strrchr(h, '/') + 1 : h);
            snprintf(d->fvia, sizeof(d->fvia), "%s%s", h[0] == '/' ? "SD:" : "", h);
            d->permessi = fl & 3;
            if ((fl & 0x30) == 0x30) {
                fseek(d->f, 0, SEEK_END);
            }
            c64u_uci_testo("", "00,OK");
            return 1;
        }
        case 0x03:
            d->in_corso = d->in_corso == 1 ? 0 : d->in_corso;
            if (d->f == NULL) {
                c64u_uci_testo("", "84,NO FILE TO CLOSE");
                return 1;
            }
            c64u_dos_chiudi(d);
            c64u_uci_testo("", "00,OK");
            return 1;
        case 0x04:
            if (d->f == NULL) {
                c64u_uci_testo("", "85,NO FILE OPEN");
                return 1;
            }
            if (!(d->permessi & 1)) {
                c64u_uci_testo("", "ACCESS DENIED");
                return 1;
            }
            d->resta = c64u_uci_ncmd > 3 ? (long)(c64u_uci_cmd[2] | (c64u_uci_cmd[3] << 8)) : 0;
            d->in_corso = 1;
            c64u_uci_ancora = c64u_dos_blocco(d);
            return 1;
        case 0x05:
            if (d->f == NULL) {
                c64u_uci_testo("", "85,NO FILE OPEN");
                return 1;
            }
            if (c64u_uci_ncmd < 4 || c64u_uci_ncmd > 896) {
                c64u_uci_testo("", "02,REQUEST TRUNCATED");
                return 1;
            }
            if (!(d->permessi & 2)) {
                c64u_uci_testo("", "ACCESS DENIED");
                return 1;
            }
            fseek(d->f, 0, SEEK_CUR);



            if (fwrite(c64u_uci_cmd + 4, 1, (size_t)(c64u_uci_ncmd - 4), d->f) != (size_t)(c64u_uci_ncmd - 4) || fflush(d->f) != 0) {
                clearerr(d->f);
                c64u_uci_testo("", "DISK ERROR");
                return 1;
            }
            c64u_uci_testo("", "00,OK");
            return 1;
        case 0x06:
            if (d->f == NULL) {
                c64u_uci_testo("", "85,NO FILE OPEN");
                return 1;
            }
            c64u_uci_testo("", fseek(d->f, (long)(c64u_uci_ncmd > 5 ? c64u_dos_le32(2) : 0), SEEK_SET) == 0 ? "00,OK" : "DISK ERROR");
            return 1;
        case 0x07: {
            long qui, dim;
            if (d->f == NULL) {
                c64u_uci_testo("", "85,NO FILE OPEN");
                return 1;
            }
            qui = ftell(d->f);
            fseek(d->f, 0, SEEK_END);
            dim = ftell(d->f);
            fseek(d->f, qui, SEEK_SET);
            c64u_dos_info(d->fvia, d->fnome, dim, 0);
            return 1;
        }
        case 0x08:
            c64u_dos_nome(2, nome, sizeof(nome));
            if (c64u_dos_file(d, nome, h, sizeof(h)) != 0 || stat(h, &st) != 0) {
                c64u_uci_testo("", "82,FILE NOT FOUND");
                return 1;
            }
            snprintf(via, sizeof(via), "%s%s", h[0] == '/' ? "SD:" : "", h);
            c64u_dos_info(via, strrchr(h, '/') != NULL ? strrchr(h, '/') + 1 : h, (long)st.st_size, S_ISDIR(st.st_mode));
            return 1;
        case 0x23:
            c64u_dos_nome(3, nome, sizeof(nome));
            h[0] = '\0';

            return c64u_uci_dischetti(codice, h, c64u_dos_file(d, nome, h, sizeof(h)) == 0 && stat(h, &st) == 0);
        case 0x24:
        case 0x25:
            return c64u_uci_dischetti(codice, "", 0);
        case 0x09:
            c64u_dos_nome(2, nome, sizeof(nome));
            r = c64u_dos_file(d, nome, h, sizeof(h));
            if (r != 0) {
                c64u_uci_testo("", r == 1 ? "PATH DOESN'T EXIST" : "FILE DOESN'T EXIST");
                return 1;
            }
            if (stat(h, &st) != 0) {
                c64u_uci_testo("", "FILE DOESN'T EXIST");
                return 1;
            }


            if (bmc_file_in_uso_dal_c64(h)) {
                c64u_uci_testo("", "ACCESS DENIED");
                return 1;
            }

            c64u_uci_testo("", remove(h) == 0 && stat(h, &st) != 0 ? "00,OK" : "ACCESS DENIED");
            return 1;
        case 0x0a:
        case 0x0b: {
            int l;
            c64u_dos_nome(2, nome, sizeof(nome));
            l = (int)strlen(nome);
            via[0] = '\0';
            if (2 + l + 1 < c64u_uci_ncmd) {
                int n = c64u_uci_ncmd - (2 + l + 1);
                if (n > (int)sizeof(via) - 1) {
                    n = (int)sizeof(via) - 1;
                }
                memcpy(via, c64u_uci_cmd + 2 + l + 1, (size_t)n);
                via[n] = '\0';
            }
            r = c64u_dos_file(d, nome, h, sizeof(h));
            if (r != 0 || stat(h, &st) != 0) {
                c64u_uci_testo("", r == 1 ? "PATH DOESN'T EXIST" : "FILE DOESN'T EXIST");
                return 1;
            }
            if (codice == 0x0a) {
                r = c64u_dos_file(d, via, h2, sizeof(h2));
                if (r != 0) {
                    c64u_uci_testo("", r == 1 ? "PATH DOESN'T EXIST" : "INVALID NAME");
                    return 1;
                }
                if (stat(h2, &st) == 0) {
                    c64u_uci_testo("", "FILE EXISTS");
                    return 1;
                }


                if (strcspn(h, ":") != strcspn(h2, ":") || strncasecmp(h, h2, strcspn(h, ":")) != 0) {
                    c64u_uci_testo("", "INVALID DRIVE");
                    return 1;
                }


                l = (int)strlen(h);
                if (bmc_file_in_uso_dal_c64(h) || (strncasecmp(h2, h, (size_t)l) == 0 && h2[l] == '/')) {
                    c64u_uci_testo("", "ACCESS DENIED");
                    return 1;
                }
                c64u_uci_testo("", rename(h, h2) == 0 ? "00,OK" : "ACCESS DENIED");
                return 1;
            } else {
                const char *solo = strrchr(h, '/') != NULL ? strrchr(h, '/') + 1 : h;
                const char *esito;
                nel = d->nel;
                for (k = 0; k < nel; k++) {
                    strcpy(el[k], d->el[k]);
                }
                c64u_dos_cd_el(el, &nel, via);
                if (!c64u_dos_cartella_c_e(el, nel) || c64u_dos_ospite(el, nel, h2, sizeof(h2)) <= 0) {
                    c64u_uci_testo("", "PATH DOESN'T EXIST");
                    return 1;
                }

                k = (int)strlen(h2);
                if ((size_t)k + 1 + strlen(solo) >= sizeof(h2)) {
                    c64u_uci_testo("", "INVALID NAME");
                    return 1;
                }
                snprintf(h2 + k, sizeof(h2) - (size_t)k, "%s%s", k > 0 && h2[k - 1] == '/' ? "" : "/", solo);

                {
                    const char *x = strncasecmp(h, "SD:", 3) == 0 ? h + 3 : h;
                    const char *y = strncasecmp(h2, "SD:", 3) == 0 ? h2 + 3 : h2;
                    const size_t lx = strlen(x);

                    if (strcasecmp(x, y) == 0) {
                        c64u_uci_testo("", "00,OK");
                        return 1;
                    }
                    if (S_ISDIR(st.st_mode) && strncasecmp(y, x, lx) == 0 && y[lx] == '/') {
                        c64u_uci_testo("", "ACCESS DENIED");
                        return 1;
                    }
                }
                esito = c64u_dos_copia(h, h2, S_ISDIR(st.st_mode), 0);
                c64u_uci_testo("", esito == NULL ? "00,OK" : esito);
                return 1;
            }
        }
        case 0x11:
            c64u_dos_nome(2, nome, sizeof(nome));
            nel = d->nel;
            for (k = 0; k < nel; k++) {
                strcpy(el[k], d->el[k]);
            }
            c64u_dos_cd_el(el, &nel, nome);
            c64u_dos_butta_elenco(d);
            if (!c64u_dos_cartella_c_e(el, nel)) {
                c64u_uci_testo("", "83,NO SUCH DIRECTORY");
                return 1;
            }
            for (k = 0; k < nel; k++) {
                strcpy(d->el[k], el[k]);
            }
            d->nel = nel;
            c64u_uci_testo("", "00,OK");
            return 1;
        case 0x17:
            d->nel = 0;
            c64u_dos_butta_elenco(d);

        case 0x12:
            c64u_dos_percorso(d, via, sizeof(via));
            c64u_uci_testo(via, "00,OK");
            return 1;
        case 0x13:
            c64u_uci_testo("", c64u_dos_apri_cartella(d));
            return 1;
        case 0x14:
            if (d->voci == NULL || d->nvoci == 0) {
                c64u_uci_testo("", "87,INTERNAL ERROR");
                return 1;
            }
            d->pvoce = 0;
            d->in_corso = 2;
            c64u_uci_ancora = c64u_dos_voce(d);
            return 1;
        case 0x15:
            if (!c64u_dos_partenza(via, sizeof(via))) {
                c64u_uci_testo("", "88,NO INFORMATION AVAILABLE");
                return 1;
            }
            nel = 0;
            c64u_dos_cd_el(el, &nel, via);
            c64u_dos_butta_elenco(d);
            if (!c64u_dos_cartella_c_e(el, nel)) {
                c64u_uci_testo("", "83,NO SUCH DIRECTORY");
                return 1;
            }
            for (k = 0; k < nel; k++) {
                strcpy(d->el[k], el[k]);
            }
            d->nel = nel;
            c64u_dos_percorso(d, via, sizeof(via));
            c64u_uci_testo(via, "00,OK");
            return 1;
        case 0x16: {
            c64u_dos_nome(2, nome, sizeof(nome));
            r = c64u_dos_file(d, nome, h, sizeof(h));
            if (r != 0) {
                c64u_uci_testo("", r == 1 ? "PATH DOESN'T EXIST" : "INVALID NAME");
                return 1;
            }
            if (stat(h, &st) == 0) {
                c64u_uci_testo("", "FILE EXISTS");
                return 1;
            }
            snprintf(via, sizeof(via), "%s%s", h[0] == '/' ? "SD:" : "", h);
            c64u_uci_testo("", c64u_dos_crea_cartella(via) == 0 ? "00,OK" : "DISK ERROR");
            return 1;
        }
        case 0x21:
        case 0x22: {
            extern int reu_c64u_scrivi(unsigned int ind, const uint8_t *dati, unsigned int n);
            extern void reu_c64u_leggi(unsigned int ind, uint8_t *dati, unsigned int n);
            uint32_t ind, quanti, fatti = 0;
            const char *stato = "00,OK";
            char testo[48];
            if (c64u_uci_ncmd < 10) {
                c64u_uci_testo("", "02,REQUEST TRUNCATED");
                return 1;
            }
            if (d->f == NULL) {
                c64u_uci_testo("", "85,NO FILE OPEN");
                return 1;
            }
            ind = c64u_dos_le32(2) & 0x00ffffff;
            quanti = c64u_dos_le32(6) & 0x01ffffff;
            if (ind + quanti > 0x1000000) {
                quanti = 0x1000000 - ind;
                stato = "02,REQUEST TRUNCATED";
            }
            if (codice == 0x22) {
                fseek(d->f, 0, SEEK_CUR);
            }
            if (!(d->permessi & (codice == 0x21 ? 1 : 2))) {
                quanti = 0;
                stato = "ACCESS DENIED";
            }
            while (fatti < quanti) {
                uint32_t n = quanti - fatti > sizeof(c64u_dos_buf) ? (uint32_t)sizeof(c64u_dos_buf) : quanti - fatti;
                size_t m;
                if (codice == 0x21) {
                    m = fread(c64u_dos_buf, 1, n, d->f);
                    if (m > 0) {
                        reu_c64u_scrivi(ind + fatti, c64u_dos_buf, (unsigned int)m);
                    }
                } else {
                    reu_c64u_leggi(ind + fatti, c64u_dos_buf, n);
                    m = fwrite(c64u_dos_buf, 1, n, d->f);
                }
                fatti += (uint32_t)m;
                if (m < n) {
                    break;
                }
            }


            if (codice == 0x22 && fflush(d->f) != 0) {
                stato = "DISK ERROR";
            }
            if (ferror(d->f)) {
                stato = "DISK ERROR";
                clearerr(d->f);
            }

            snprintf(testo, sizeof(testo), codice == 0x21 ? "$%06X BYTES LOADED TO REU $%06X" : "$%06X BYTES SAVED FROM REU $%06X",
                     (unsigned int)(fatti & 0xffffff), (unsigned int)(ind & 0xffffff));
            c64u_uci_risposta((const uint8_t *)testo, codice == 0x21 ? 35 : 36, stato);
            printf("[C64U] UCI: %s %u byte REU $%06x (%s)\n", codice == 0x21 ? "LOAD_REU" : "SAVE_REU", (unsigned int)fatti,
                   (unsigned int)ind, stato);
            return 1;
        }
        default:
            return 0;
    }
}


extern int c64u_tavolozza_uci(int cosa, int indice, uint8_t *rgb) __attribute__((weak));
static int c64u_uci_controllo(int codice)
{
    uint8_t rgb[48];
    char nome[1024], h[C64U_DOS_VIA];
    c64u_dos_t *d = &c64u_dos[0];
    FILE *f;
    int r;

    if (c64u_uci_u2) {
        return 0;
    }
    switch (codice) {
        case 0x50:
            c64u_dos_nome(2, nome, sizeof(nome));
            if (nome[0] == '\0') {
                snprintf(nome, sizeof(nome), "/temp/uci_config.cfg");
            }
            {
                static char el[C64U_DOS_EL][C64U_DOS_NOME];
                int nel = 0;
                c64u_dos_cd_el(el, &nel, nome);
                r = (nel >= 2 && c64u_dos_ospite(el, nel, h, sizeof(h)) > 0) ? 0 : 1;
            }
            f = r == 0 ? fopen(h, "rb") : NULL;
            if (f == NULL) {
                c64u_uci_testo("", "88,CANNOT OPEN CONFIG FILE");
                return 1;
            }
            fclose(f);
            if (!c64u_uci_arma(0x50, 0, h)) {
                c64u_uci_testo("", "00,OK");
            }
            return 1;
        case 0x51:
            if (c64u_uci_ncmd != 2 || c64u_tavolozza_uci == NULL || !c64u_tavolozza_uci(3, 0, rgb)) {
                c64u_uci_testo("", "81,INVALID PARAMS");
                return 1;
            }
            c64u_uci_risposta(rgb, 48, "00,OK");
            return 1;
        case 0x52:
            if (c64u_uci_ncmd != 50 || c64u_tavolozza_uci == NULL || !c64u_tavolozza_uci(0, 0, c64u_uci_cmd + 2)) {
                c64u_uci_testo("", "81,INVALID PARAMS");
                return 1;
            }
            c64u_uci_testo("", "00,OK");
            return 1;
        case 0x53:
            if (c64u_uci_ncmd != 6 || c64u_uci_cmd[2] > 15 || c64u_tavolozza_uci == NULL
                || !c64u_tavolozza_uci(1, c64u_uci_cmd[2], c64u_uci_cmd + 3)) {
                c64u_uci_testo("", "81,INVALID PARAMS");
                return 1;
            }
            c64u_uci_testo("", "00,OK");
            return 1;
        case 0x54:
            if (c64u_uci_ncmd != 2 || c64u_tavolozza_uci == NULL || !c64u_tavolozza_uci(2, 0, rgb)) {
                c64u_uci_testo("", "81,INVALID PARAMS");
                return 1;
            }
            c64u_uci_testo("", "00,OK");
            return 1;
        default:
            (void)d;
            return 0;
    }
}


static int c64u_uci_dopo(void)
{
    c64u_dos_t *d = &c64u_dos[c64u_dos_target];

    if (c64u_rete_da < c64u_rete_n) {
        return c64u_rete_blocco();
    }
    if (d->in_corso == 1) {
        return c64u_dos_blocco(d);
    }
    if (d->in_corso == 2) {
        return c64u_dos_voce(d);
    }
    c64u_uci_risposta(NULL, 0, "");
    return 0;
}

static void c64u_uci_dos_abort(void)
{
    c64u_dos[0].in_corso = c64u_dos[1].in_corso = 0;
}



void c64u_uci_sblocco(uint16_t addr, uint8_t value)
{
    if (addr == 0xd038) {
        c64u_uci_armata = (value == 0xab);
        return;
    }
    if (addr == 0xd036 && value == 0xcd && c64u_uci_armata) {
        c64u_uci_armata = 0;
        if (c64u_uci_io == NULL) {
            c64u_uci_accendi(1);
            c64u_uci_sbloccata = 1;
        }
        printf("[C64U] UCI: sbloccata da $D038/$D036 (la Command Interface a $DF1C)\n");
        return;
    }
    if (addr == 0xd036) {
        c64u_uci_armata = 0;
    }
}


void c64u_uci2_reset_c64(void)
{
    int k;

    for (k = 0; k < 2; k++) {
        c64u_dos_chiudi(&c64u_dos[k]);
        c64u_dos_butta_elenco(&c64u_dos[k]);
        c64u_dos[k].in_corso = 0;
    }
    c64u_uci_armata = 0;
    if (c64u_uci_sbloccata) {
        c64u_uci_sbloccata = 0;
        c64u_uci_accendi(0);
        printf("[C64U] UCI: il reset toglie lo sblocco (la Command Interface come dice il menu: spenta)\n");
    }
}



#include "attach.h"
#include "autostart.h"
#include "diskimage.h"
#include "drive.h"
#include "drivetypes.h"
#include "kbdbuf.h"
#include "vdrive-internal.h"

extern uint8_t mem_dma_read(uint16_t addr) __attribute__((weak));
extern void mem_dma_store(uint16_t addr, uint8_t value) __attribute__((weak));
extern int reu_c64u_scrivi(unsigned int ind, const uint8_t *dati, unsigned int n) __attribute__((weak));


int c64u_rete_memoria(int scrivi, unsigned a, unsigned char *dati, unsigned n)
{
    unsigned k;

    if (mem_dma_store == NULL || mem_dma_read == NULL || dati == NULL) {
        return -1;
    }
    for (k = 0; k < n; k++) {
        if (scrivi) {
            mem_dma_store((uint16_t)(a + k), dati[k]);
        } else {
            dati[k] = mem_dma_read((uint16_t)(a + k));
        }
    }
    return 0;
}


int c64u_rete_reu(unsigned a, const unsigned char *dati, unsigned n)
{
    if (reu_c64u_scrivi == NULL || dati == NULL) {
        return -1;
    }
    return reu_c64u_scrivi(a & 0xffffff, dati, n);
}

void c64u_rete_drive_reset(int unita)
{
    if (unita >= 8 && unita < 8 + NUM_DISK_UNITS) {
        drive_cpu_trigger_reset((unsigned int)(unita - 8));
    }
}


void c64u_rete_sola_lettura(int unita)
{
    struct disk_image_s *im = file_system_get_image((unsigned int)unita, 0);

    if (im != NULL) {
        im->read_only = 1;
    }
    if (unita >= 8 && unita < 8 + NUM_DISK_UNITS && diskunit_context[unita - 8] != NULL && diskunit_context[unita - 8]->drives[0] != NULL) {
        diskunit_context[unita - 8]->drives[0]->read_only = 1;
    }
}


int c64u_rete_disco_nuovo(const char *file, int tipo, const char *nome)
{
    char petscii[24];
    int k;

    for (k = 0; k < 16 && nome != NULL && nome[k] != '\0' && nome[k] != ','; k++) {
        const unsigned char c = (unsigned char)nome[k];
        petscii[k] = (char)(c >= 'a' && c <= 'z' ? c - 32 : (c < 32 || c >= 127) ? '?' : c);
    }
    strcpy(petscii + k, ",01");
    return vdrive_internal_create_format_disk_image(file, petscii, tipo == 81 ? DISK_IMAGE_TYPE_D81 : tipo == 71 ? DISK_IMAGE_TYPE_D71 : DISK_IMAGE_TYPE_D64);
}

int c64u_rete_avvio_in_corso(void)
{
    return autostart_in_progress();
}


void c64u_rete_batti(const char *testo)
{
    kbdbuf_feed(testo);
}
