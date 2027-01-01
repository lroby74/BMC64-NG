/*
 * joy.c
 *
 * Written by
 *  Randy Rossi <randy.rossi@gmail.com>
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

#include "joy.h"

#include <stdio.h>
#include <string.h>

// RASPI includes
#include "emux_api.h"
#include "kbd.h"
#include "menu.h"
#include "menu_keyset.h"
#include "ui.h"
#include "overlay.h"
#include "menu_usb.h"

// Global usb gamepad info.
int joy_num_pads;
int joy_num_buttons[MAX_USB_DEVICES];
int joy_num_axes[MAX_USB_DEVICES];
int joy_num_hats[MAX_USB_DEVICES];

// Holds previous button states for the purpose of
// reporting button functions press/release events.
unsigned joy_prev_buttons[MAX_USB_DEVICES];

struct joydev_config joydevs[MAX_JOY_PORTS];
















#define BMC64_FIRE2_BIT 0x200000
#define BMC64_FIRE3_BIT 0x400000










volatile int emu_due_cursori = 0;
static unsigned char curs_shift;
static unsigned char curs_shift_macchina;
static unsigned char curs_shift_tolto;
static unsigned char curs_acceso[MAX_JOY_PORTS][2];
static unsigned char curs_gira[MAX_JOY_PORTS][2];

static int curs_direzione(int quale, int gira) {
  return gira && curs_shift ? (quale ? 0x04 : 0x01) : (quale ? 0x08 : 0x02);
}


static void curs_shift_alza(void) {
  int b;
  for (b = 1; b <= 2; b <<= 1) {
    if (curs_shift_macchina & b) {
      emux_key_interrupt(b == 1 ? KEYCODE_LeftShift : KEYCODE_RightShift, 0);
      curs_shift_macchina = (unsigned char)(curs_shift_macchina & ~b);
      curs_shift_tolto = (unsigned char)(curs_shift_tolto | b);
    }
  }
}

static int curs_girato(void) {
  int i, q;
  for (i = 0; i < MAX_JOY_PORTS; i++) {
    for (q = 0; q < 2; q++) {
      if (curs_acceso[i][q] && curs_gira[i][q] && curs_shift) {
        return 1;
      }
    }
  }
  return 0;
}


int joy_shift_alla_macchina(long key, int giu) {
  int b;
  if (key != KEYCODE_LeftShift && key != KEYCODE_RightShift) {
    if (giu && curs_shift_tolto && !curs_girato()) {
      for (b = 1; b <= 2; b <<= 1) {
        if (curs_shift_tolto & b) {
          emux_key_interrupt(b == 1 ? KEYCODE_LeftShift : KEYCODE_RightShift, 1);
          curs_shift_macchina = (unsigned char)(curs_shift_macchina | b);
        }
      }
      curs_shift_tolto = 0;
    }
    return 1;
  }
  b = key == KEYCODE_RightShift ? 2 : 1;
  if (giu) {
    if (curs_girato()) {
      curs_shift_tolto = (unsigned char)(curs_shift_tolto | b);
      return 0;
    }
    curs_shift_macchina = (unsigned char)(curs_shift_macchina | b);
    return 1;
  }
  curs_shift_macchina = (unsigned char)(curs_shift_macchina & ~b);
  if (curs_shift_tolto & b) {
    curs_shift_tolto = (unsigned char)(curs_shift_tolto & ~b);
    return 0;
  }
  return 1;
}

static void curs_premuto(unsigned int porta, int key) {
  const int q = key == KEYCODE_Right;
  if (emu_due_cursori == 1) {
    curs_shift = 0;
  } else if (emu_due_cursori == 3 && !curs_shift) {
    curs_shift = 1;
  }
  curs_gira[porta][q] = emu_due_cursori != 0;
  curs_acceso[porta][q] = (unsigned char)curs_direzione(q, curs_gira[porta][q]);
  if (curs_gira[porta][q] && curs_shift) {
    curs_shift_alza();
  }
  emux_joy_interrupt(PENDING_EMU_JOY_TYPE_OR, joydevs[porta].port, joydevs[porta].device, curs_acceso[porta][q]);
}

static void curs_lasciato(unsigned int porta, int key) {
  const int q = key == KEYCODE_Right;
  const int d = curs_acceso[porta][q] ? curs_acceso[porta][q] : curs_direzione(q, 0);
  curs_acceso[porta][q] = 0;
  emux_joy_interrupt(PENDING_EMU_JOY_TYPE_AND, joydevs[porta].port, joydevs[porta].device, ~d);
}


void joy_shift(long key, int giu) {
  const unsigned char tasto = key == KEYCODE_RightShift ? 2 : 1, prima = curs_shift;
  int i, q;
  curs_shift = giu ? (unsigned char)(prima | tasto) : (unsigned char)(prima & ~tasto);
  if (!prima == !curs_shift) {
    return;
  }
  for (i = 0; i < MAX_JOY_PORTS; i++) {
    for (q = 0; q < 2; q++) {
      if (curs_acceso[i][q] && curs_gira[i][q]) {
        const int nuova = curs_direzione(q, 1);
        if (curs_shift) {
          curs_shift_alza();
        }
        emux_joy_interrupt(PENDING_EMU_JOY_TYPE_AND, joydevs[i].port, joydevs[i].device, ~curs_acceso[i][q]);
        emux_joy_interrupt(PENDING_EMU_JOY_TYPE_OR, joydevs[i].port, joydevs[i].device, nuova);
        curs_acceso[i][q] = (unsigned char)nuova;
      }
    }
  }
}







void joy_alza_tutto(void) {
  int i;
  memset(curs_acceso, 0, sizeof(curs_acceso));
  curs_shift_macchina = curs_shift_tolto = 0;
  for (i = 0; i < MAX_JOY_PORTS; i++) {
    if (joydevs[i].device == JOYDEV_NONE) {
      continue;
    }
    if (joydevs[i].device == JOYDEV_SPINNER) {

      emu_spinner_alza(i);
      continue;
    }



    emux_joy_interrupt(PENDING_EMU_JOY_TYPE_ABSOLUTE, joydevs[i].port,
                       joydevs[i].device,
                       (pot_x_high_value << 5) | (pot_y_high_value << 13));
  }
}

// Called from ISR
// Return non-zero if the event was handled.
int joy_key_up(unsigned int device, int key) {
  if (emu_is_ui_activated()) {
    // When the ui is showing, we want these
    // to turn into navigation for the ui.
    if (joydevs[device].device == JOYDEV_NUMS_1) {
      switch (key) {
      case KEYCODE_KP8:
        emu_ui_key_interrupt(KEYCODE_Up, 0 /* up */);
        return 1;
      case KEYCODE_KP2:
        emu_ui_key_interrupt(KEYCODE_Down, 0 /* up */);
        return 1;
      case KEYCODE_KP4:
        emu_ui_key_interrupt(KEYCODE_Left, 0 /* up */);
        return 1;
      case KEYCODE_KP6:
        emu_ui_key_interrupt(KEYCODE_Right, 0 /* up */);
        return 1;
      case KEYCODE_KP5:
        emu_ui_key_interrupt(KEYCODE_Return, 0 /* up */);
        return 1;
      default:
        return 0;
      }
    } else if (joydevs[device].device == JOYDEV_NUMS_2) {
      switch (key) {
      case KEYCODE_KP9:
        emu_ui_key_interrupt(KEYCODE_Up, 0 /* up */);
        return 1;
      case KEYCODE_KP3:
        emu_ui_key_interrupt(KEYCODE_Down, 0 /* up */);
        return 1;
      case KEYCODE_KP7:
        emu_ui_key_interrupt(KEYCODE_Left, 0 /* up */);
        return 1;
      case KEYCODE_KP1:
        emu_ui_key_interrupt(KEYCODE_Right, 0 /* up */);
        return 1;
      case KEYCODE_KP0:
        emu_ui_key_interrupt(KEYCODE_Return, 0 /* up */);
        return 1;
      default:
        return 0;
      }
    }
    return 0;
  }

  int port = joydevs[device].port;
  int devd = joydevs[device].device;
  if (devd == JOYDEV_NUMS_1) {
    switch (key) {
    case KEYCODE_KP8:
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_AND, port, devd, ~0x01);
      return 1;
    case KEYCODE_KP2:
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_AND, port, devd, ~0x02);
      return 1;
    case KEYCODE_KP4:
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_AND, port, devd, ~0x04);
      return 1;
    case KEYCODE_KP6:
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_AND, port, devd, ~0x08);
      return 1;
    case KEYCODE_KP5:
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_AND, port, devd, ~0x10);
      return 1;
    default:
      return 0;
    }
  } else if (devd == JOYDEV_NUMS_2) {
    switch (key) {
    case KEYCODE_KP9:
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_AND, port, devd, ~0x01);
      return 1;
    case KEYCODE_KP3:
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_AND, port, devd, ~0x02);
      return 1;
    case KEYCODE_KP7:
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_AND, port, devd, ~0x04);
      return 1;
    case KEYCODE_KP1:
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_AND, port, devd, ~0x08);
      return 1;
    case KEYCODE_KP0:
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_AND, port, devd, ~0x10);
      return 1;
    default:
      return 0;
    }
  } else if (devd == JOYDEV_CURS_SP ||
             devd == JOYDEV_CURS_LC) {
    switch (key) {
    case KEYCODE_Up:
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_AND, port, devd, ~0x01);
      return 1;
    case KEYCODE_Left:
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_AND, port, devd, ~0x04);
      return 1;
    case KEYCODE_Down:
    case KEYCODE_Right:
      curs_lasciato(device, key);
      return 1;
    case KEYCODE_Space:
      if (devd == JOYDEV_CURS_SP) {
        emux_joy_interrupt(PENDING_EMU_JOY_TYPE_AND, port, devd, ~0x10);
        return 1;
      }
      break;
    case KEYCODE_LeftControl:
      if (devd == JOYDEV_CURS_LC) {
        emux_joy_interrupt(PENDING_EMU_JOY_TYPE_AND, port, devd, ~0x10);
        return 1;
      }
      break;
    default:
      return 0;
    }
  } else if (devd == JOYDEV_KEYSET1) {
    if (keyset_codes[0][KEYSET_UP] == key) {
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_AND, port, devd, ~0x01);
      return 1;
    } else if (keyset_codes[0][KEYSET_DOWN] == key) {
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_AND, port, devd, ~0x02);
      return 1;
    } else if (keyset_codes[0][KEYSET_LEFT] == key) {
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_AND, port, devd, ~0x04);
      return 1;
    } else if (keyset_codes[0][KEYSET_RIGHT] == key) {
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_AND, port, devd, ~0x08);
      return 1;
    } else if (keyset_codes[0][KEYSET_FIRE] == key) {
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_AND, port, devd, ~0x10);
      return 1;
    } else if (keyset_codes[0][KEYSET_POTX] == key) {
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_AND, port, devd, ~BMC64_FIRE2_BIT);
      return 1;
    } else if (keyset_codes[0][KEYSET_POTY] == key) {
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_AND, port, devd, ~BMC64_FIRE3_BIT);
      return 1;
    }
    return 0;
  } else if (devd == JOYDEV_KEYSET2) {
    if (keyset_codes[1][KEYSET_UP] == key) {
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_AND, port, devd, ~0x01);
      return 1;
    } else if (keyset_codes[1][KEYSET_DOWN] == key) {
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_AND, port, devd, ~0x02);
      return 1;
    } else if (keyset_codes[1][KEYSET_LEFT] == key) {
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_AND, port, devd, ~0x04);
      return 1;
    } else if (keyset_codes[1][KEYSET_RIGHT] == key) {
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_AND, port, devd, ~0x08);
      return 1;
    } else if (keyset_codes[1][KEYSET_FIRE] == key) {
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_AND, port, devd, ~0x10);
      return 1;
    } else if (keyset_codes[1][KEYSET_POTX] == key) {
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_AND, port, devd, ~BMC64_FIRE2_BIT);
      return 1;
    } else if (keyset_codes[1][KEYSET_POTY] == key) {
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_AND, port, devd, ~BMC64_FIRE3_BIT);
      return 1;
    }
  }
  return 0;
}

// Called from ISR
// Return non-zero if the event was handled.
int joy_key_down(unsigned int device, int key) {
  if (emu_is_ui_activated()) {
    if (joydevs[device].device == JOYDEV_NUMS_1) {
      switch (key) {
      case KEYCODE_KP8:
        emu_ui_key_interrupt(KEYCODE_Up, 1 /* down */);
        return 1;
      case KEYCODE_KP2:
        emu_ui_key_interrupt(KEYCODE_Down, 1 /* down */);
        return 1;
      case KEYCODE_KP4:
        emu_ui_key_interrupt(KEYCODE_Left, 1 /* down */);
        return 1;
      case KEYCODE_KP6:
        emu_ui_key_interrupt(KEYCODE_Right, 1 /* down */);
        return 1;
      case KEYCODE_KP5:
        emu_ui_key_interrupt(KEYCODE_Return, 1 /* down */);
        return 1;
      default:
        return 0;
      }
    } else if (joydevs[device].device == JOYDEV_NUMS_2) {
      switch (key) {
      case KEYCODE_KP9:
        emu_ui_key_interrupt(KEYCODE_Up, 1 /* down */);
        return 1;
      case KEYCODE_KP3:
        emu_ui_key_interrupt(KEYCODE_Down, 1 /* down */);
        return 1;
      case KEYCODE_KP7:
        emu_ui_key_interrupt(KEYCODE_Left, 1 /* down */);
        return 1;
      case KEYCODE_KP1:
        emu_ui_key_interrupt(KEYCODE_Right, 1 /* down */);
        return 1;
      case KEYCODE_KP0:
        emu_ui_key_interrupt(KEYCODE_Return, 1 /* down */);
        return 1;
      default:
        return 0;
      }
    }
    return 0;
  }

  int port = joydevs[device].port;
  int devd = joydevs[device].device;
  if (devd == JOYDEV_NUMS_1) {
    switch (key) {
    case KEYCODE_KP8:
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_OR, port, devd, 0x01);
      return 1;
    case KEYCODE_KP2:
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_OR, port, devd, 0x02);
      return 1;
    case KEYCODE_KP4:
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_OR, port, devd, 0x04);
      return 1;
    case KEYCODE_KP6:
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_OR, port, devd, 0x08);
      return 1;
    case KEYCODE_KP5:
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_OR, port, devd, 0x10);
      return 1;
    default:
      return 0;
    }
  } else if (devd == JOYDEV_NUMS_2) {
    switch (key) {
    case KEYCODE_KP9:
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_OR, port, devd, 0x01);
      return 1;
    case KEYCODE_KP3:
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_OR, port, devd, 0x02);
      return 1;
    case KEYCODE_KP7:
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_OR, port, devd, 0x04);
      return 1;
    case KEYCODE_KP1:
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_OR, port, devd, 0x08);
      return 1;
    case KEYCODE_KP0:
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_OR, port, devd, 0x10);
      return 1;
    default:
      return 0;
    }
  } else if (devd == JOYDEV_CURS_SP ||
             devd == JOYDEV_CURS_LC) {
    switch (key) {
    case KEYCODE_Up:
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_OR, port, devd, 0x01);
      return 1;
    case KEYCODE_Left:
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_OR, port, devd, 0x04);
      return 1;
    case KEYCODE_Down:
    case KEYCODE_Right:
      curs_premuto(device, key);
      return 1;
    case KEYCODE_Space:
      if (devd == JOYDEV_CURS_SP) {
        emux_joy_interrupt(PENDING_EMU_JOY_TYPE_OR, port, devd, 0x10);
        return 1;
      }
      break;
    case KEYCODE_LeftControl:
      if (devd == JOYDEV_CURS_LC) {
        emux_joy_interrupt(PENDING_EMU_JOY_TYPE_OR, port, devd, 0x10);
        return 1;
      }
      break;
    default:
      return 0;
    }
  } else if (devd == JOYDEV_KEYSET1) {
    if (keyset_codes[0][KEYSET_UP] == key) {
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_OR, port, devd, 0x01);
      return 1;
    } else if (keyset_codes[0][KEYSET_DOWN] == key) {
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_OR, port, devd, 0x02);
      return 1;
    } else if (keyset_codes[0][KEYSET_LEFT] == key) {
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_OR, port, devd, 0x04);
      return 1;
    } else if (keyset_codes[0][KEYSET_RIGHT] == key) {
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_OR, port, devd, 0x08);
      return 1;
    } else if (keyset_codes[0][KEYSET_FIRE] == key) {
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_OR, port, devd, 0x10);
      return 1;
    } else if (keyset_codes[0][KEYSET_POTX] == key) {
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_OR, port, devd, BMC64_FIRE2_BIT);
      return 1;
    } else if (keyset_codes[0][KEYSET_POTY] == key) {
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_OR, port, devd, BMC64_FIRE3_BIT);
      return 1;
    }
    return 0;
  } else if (devd == JOYDEV_KEYSET2) {
    if (keyset_codes[1][KEYSET_UP] == key) {
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_OR, port, devd, 0x01);
      return 1;
    } else if (keyset_codes[1][KEYSET_DOWN] == key) {
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_OR, port, devd, 0x02);
      return 1;
    } else if (keyset_codes[1][KEYSET_LEFT] == key) {
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_OR, port, devd, 0x04);
      return 1;
    } else if (keyset_codes[1][KEYSET_RIGHT] == key) {
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_OR, port, devd, 0x08);
      return 1;
    } else if (keyset_codes[1][KEYSET_FIRE] == key) {
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_OR, port, devd, 0x10);
      return 1;
    } else if (keyset_codes[1][KEYSET_POTX] == key) {
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_OR, port, devd, BMC64_FIRE2_BIT);
      return 1;
    } else if (keyset_codes[1][KEYSET_POTY] == key) {
      emux_joy_interrupt(PENDING_EMU_JOY_TYPE_OR, port, devd, BMC64_FIRE3_BIT);
      return 1;
    }
  }
  return 0;
}

// NOTE: This is called from the ISR so we can't call into the
// emulator API directly from here. Instead, we have to queue up
// the event for processing on the main loop.
void emu_set_joy_usb_interrupt(unsigned int device, int value) {
  static int want_dev[MAX_USB_DEVICES] = {
     JOYDEV_USB_0, JOYDEV_USB_1, JOYDEV_USB_2, JOYDEV_USB_3,
  };

  // This convoluted loop figures out which joy port if any is
  // assigned to the usb device for which an event is arriving.
  for (int k = 0; k < MAX_USB_DEVICES; k++) {
    for (int j = 0; j < MAX_JOY_PORTS; j++) {
       if (device == k && joydevs[j].device == want_dev[k]) {
          emux_joy_interrupt(PENDING_EMU_JOY_TYPE_ABSOLUTE, joydevs[j].port,
                             want_dev[k], value);
          return;
       }
    }
  }

  if (vkbd_enabled) {
    // The port doesn't really matter here since this will not go to the
    // emulator. The value is ignored.
    emux_joy_interrupt(PENDING_EMU_JOY_TYPE_ABSOLUTE, 0,
                             want_dev[device], value);
  }
}

// Setup stuff
int joy_arch_init(void) { return 0; }


int joy_pad_presente(int dispositivo) {
  return dispositivo >= 0 && dispositivo < MAX_USB_DEVICES &&
         (joy_num_buttons[dispositivo] > 0 || joy_num_axes[dispositivo] > 0 || joy_num_hats[dispositivo] > 0);
}

void emu_set_gamepad_info(int num_pads,
                          int num_buttons[MAX_USB_DEVICES],
                          int num_axes[MAX_USB_DEVICES],
                          int num_hats[MAX_USB_DEVICES]) {
  joy_num_pads = MIN(num_pads , MAX_USB_DEVICES);
  for (int k = 0 ; k < MAX_USB_DEVICES; k++) {
    joy_num_axes[k] = MIN(num_axes[k] , MAX_USB_AXES);
    joy_num_hats[k] = MIN(num_hats[k] , MAX_USB_HATS);
    joy_num_buttons[k] = MIN(num_buttons[k] , MAX_USB_BUTTONS);
  }


  menu_usb_gamepad_info_changed();
}





void old_joystick_init(void) {}
void old_joystick_close(void) {}
void old_joystick(void) {}
void new_joystick_init(void) {}
void new_joystick_close(void) {}
void new_joystick(void) {}

#ifdef HAS_USB_JOYSTICK
int usb_joystick_init(void) { return 0; }
void usb_joystick_close(void) {}
void usb_joystick(void) {}
#endif
