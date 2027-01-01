# The MEGA65 of BMC64-NG

The engine is [Xemu](https://github.com/lgblgblgb/xemu) by Gábor Lénárt (LGB), GPL version 2 or later.

- `src/` holds the files of Xemu that this kernel uses, from commit
  `e2a668f809b6e7ab12d689a82d773ff35a0ea002` (5 December 2026), with the changes made for BMC64-NG in
  December 2026: they are marked in the source with `BMC64-NG` and the date. `LICENSE` is the license of
  Xemu. Some of its files carry their own notice at the top: `xemu/opl3.c` (Nuked OPL3 by Nuke.YKT,
  LGPL 2.1 or later), `xemu/lodepng.h` (Lode Vandevenne, zlib), `xemu/vgafonts.c`.
  The init ROM inside `targets/mega65/memcontent.c` comes from the
  [Open ROMs](https://github.com/MEGA65/open-roms) project (LGPL version 3: `LICENSE-LGPL-3.txt`).
- The SID engine of Xemu is not here: its license, CC BY-NC-SA 4.0, cannot be combined with the GPL. The four
  SIDs are played by the reSID of VICE, through `glue/m65_resid.c` and `m65_resid.cpp`; `src/xemu/sid.h` is
  part of BMC64-NG.
- `inc/SDL2/` holds the headers of [SDL](https://www.libsdl.org) 2.32.10 (zlib license), for the types only,
  with a `SDL_config.h` for bare metal. `inc/config-circle.h` is the configuration that Xemu normally makes
  with its `configure`.
- `glue/` does what SDL, the operating system and the menus of Xemu do on a PC: video, sound, keyboard, files,
  time, the SD card, the Matrix Mode, the lights and the sounds of the drives.
  The serial monitor and the font of the Matrix Mode follow [mega65-core](https://github.com/MEGA65/mega65-core)
  (LGPL version 3).
- `main.c`, `m65_iec.cpp`, `m65_xum.c` and `m65_resid.cpp` join it to the rest of BMC64-NG: the menu and the
  status bar, the IEC bus with the drives of plus4emu, a real drive on a XUM1541, the reSID of VICE.
- `symbols.txt` lists the calls that go to the glue: the objects are changed after they are compiled, with
  `objcopy --redefine-sym`.

`make_machines.sh pi4-64` and `make_machines.sh pi5` build it. The MEGA65 ROM is not here: the kernel reads it
from the card.
