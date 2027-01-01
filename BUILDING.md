# Building BMC64-NG

BMC64-NG is built on an x86-64 PC with Linux (Debian, Ubuntu, or Ubuntu under WSL) for the 64-bit boards:

| Argument | Boards | Kernels |
|---|---|---|
| `pi3-64` | Raspberry Pi 3 (3 B, 3 B+ and 3 A+) | `kernel8-rpi3.img.<machine>` |
| `pi4-64` | Raspberry Pi 4 and 400 | `kernel8-rpi4.img.<machine>` |
| `pi5` | Raspberry Pi 5 and 500 | `kernel_2712.img.<machine>` |

The 32-bit targets of the original BMC64 (`pi0`, `pi2`, `pi3`, `pi4`) cannot be built from this repository.

## 1. Packages

```
sudo apt-get install build-essential git curl xz-utils flex bison autoconf automake libtool m4 texinfo rsync pkg-config dos2unix xa65
```

The first run also downloads the Arm GNU Toolchain 15.2.rel1 for AArch64 (`aarch64-none-elf`) into `~/.cache/bmc64/toolchains`, so it needs network access. Build in a directory whose path has no spaces.

## 2. Build

```
git clone https://github.com/lroby74/BMC64-NG.git
cd BMC64-NG
./make_all.sh pi4-64         # or: ./make_all.sh pi5, ./make_all.sh pi3-64
./make_machines.sh pi4-64    # or: ./make_machines.sh pi5, ./make_machines.sh pi3-64
```

`make_all.sh` builds, in this order: Circle and newlib (circle-stdlib), the Circle add-ons, the common library, Plus4Emu, mbedtls, libsmb2, and VICE 3.11 (its build system is generated with `autogen.sh` and it is configured for bare metal in `third_party/vice-3.11`). It always starts from scratch. `make_machines.sh` then links the kernels, one after the other: for the MEGA65 it first builds the engine in `third_party/xemu`, and for the C64 Ultimate it builds the common library again with its menu. The logs of the VICE steps are in `build/logs/`.

To build for another board, run the two scripts again with the other argument. `./clean_all.sh` removes the kernels and most of what the build created (the objects of `third_party/xemu` and the files that `autogen.sh` makes for VICE stay); it never touches the sources.

### The Pi 3

The Pi 3 kernels come from the same sources with the Pi 3 files of `pi3/files` on top of them: `make_all.sh pi3-64` copies the repository to `build/pi3-64/tree` (it needs `rsync`), puts those files over it, takes away the ones listed in `pi3/removed.txt` and builds there, so the repository itself does not change and the Pi 4 and Pi 5 builds stay as they are. `pi3/README.md` says what is different on the Pi 3. `make_machines.sh pi3-64` links the seven Pi 3 kernels in that tree and copies them to the repository root.

## 3. The kernels

They are left in the repository root. Copy each one to the microSD card with the name in the last column; the other files and folders of the card (the firmware, `config.txt`, `config-pi3.txt`, `cmdline.txt`, `machines.txt` and the machine folders) come from the release archive. The ROMs are not part of the repository: see the README.

| Machine | Built as (Pi 4, 400) | Name on the microSD |
|---|---|---|
| C64 cycle exact (default) | `kernel8-rpi4.img.c64sc` | `kernel8.img` |
| C64 standard | `kernel8-rpi4.img.c64` | `kernel8.img.c64-normale` |
| C64 DTV | `kernel8-rpi4.img.c64dtv` | `kernel8.img.c64dtv` |
| C128 | `kernel8-rpi4.img.c128` | `kernel8.img.c128` |
| VIC-20 | `kernel8-rpi4.img.vic20` | `kernel8.img.vic20` |
| Plus/4 (VICE) | `kernel8-rpi4.img.plus4` | `kernel8.img.plus4` |
| PET | `kernel8-rpi4.img.pet` | `kernel8.img.pet` |
| Plus/4 (Plus4Emu) | `kernel8-rpi4.img.plus4emu` | `kernel8.img.plus4emu` |
| C64 Ultimate | `kernel8-rpi4.img.c64u` | `kernel8.img.c64u` |
| MEGA65 | `kernel8-rpi4.img.mega65` | `kernel8.img.mega65` |

For the Pi 5 and 500 it is the same with `kernel_2712.img` instead of `kernel8-rpi4.img` and instead of `kernel8.img`.

The Pi 3 has the standard C64 only (no cycle exact, no C64 Ultimate) and no MEGA65:

| Machine | Built as (Pi 3) | Name on the microSD |
|---|---|---|
| C64 standard (default) | `kernel8-rpi3.img.c64` | `kernel8-rpi3.img` |
| C64 DTV | `kernel8-rpi3.img.c64dtv` | `kernel8-rpi3.img.c64dtv` |
| C128 | `kernel8-rpi3.img.c128` | `kernel8-rpi3.img.c128` |
| VIC-20 | `kernel8-rpi3.img.vic20` | `kernel8-rpi3.img.vic20` |
| Plus/4 (VICE) | `kernel8-rpi3.img.plus4` | `kernel8-rpi3.img.plus4` |
| PET | `kernel8-rpi3.img.pet` | `kernel8-rpi3.img.pet` |
| Plus/4 (Plus4Emu) | `kernel8-rpi3.img.plus4emu` | `kernel8-rpi3.img.plus4emu` |

The SuperCPU 64 is a cartridge of the C64 and C128 kernels: there is no SuperCPU kernel of its own.

For the Pi 4 and 400, `./make_sdcard_pi4_64.sh <directory>` stages a whole card in a new directory (anything already in it is deleted): the kernels with the names above, the firmware, `cmdline.txt`, `machines.txt` and the machine folders. It downloads the Wi-Fi firmware, so it needs network access. `config.txt` and the ROMs are still to be added by hand: the names of the ROMs are in the `PUT_ROMS_HERE.txt` files and in the README.
