# The Raspberry Pi 3 files

The Pi 3 kernels (`kernel8-rpi3.img` and its machines) are built from the sources of this repository with the files of `pi3/files` on top of them and the files listed in `pi3/removed.txt` taken away (today the list is empty). `./make_all.sh pi3-64` and `./make_machines.sh pi3-64` do this in a copy, `build/pi3-64/tree`, so the repository itself and the Pi 4 and Pi 5 builds do not change: see [BUILDING.md](../BUILDING.md).

The 48 files in `pi3/files` are the Pi 3 versions, the ones the released Pi 3 kernels are built from, with the same paths as in the repository.

## What is different on the Pi 3

- **The screen.** In 64-bit there is no dispmanx: Broadcom's userland (dispmanx, EGL/GLES and their libraries) has no AArch64 build. On the Pi 3 the screen is the firmware framebuffer, and core 3 composes the picture of the machine, the menu and the status bar into it in software (`fbl_native_kms.cpp`, `fbl.h`). `pi3kms/` answers no to the KMS calls that the Pi 4 and Pi 5 use.
- **The machines.** There is no MEGA65 and no C64 Ultimate, the C64 is the standard one (no cycle exact), the SID engine is reSID (no reSIDfp), Scanlines take the place of the CRT shader, there is one HDMI output (no Dual HDMI for the C128), CPU Clock goes up to +10%, and the machine switch writes `config-pi3.txt` for the Pi 3 kernels (`third_party/common/menu_switch.c`, `menu.c`, `viceapp.cpp`, `viceoptions.cpp`, `third_party/vice-3.11/src/arch/raspi/`).
- **USB.** Fixes in Circle's DWHCI driver, the USB controller of the Pi 3 (`dwhcidevice.cpp`, its schedulers and root port), and in the mass storage driver (`usbmassdevice.cpp`); Circle's USB audio is built for the Pi 3 too, for USB DACs (`lib/sound/Makefile`, `lib/usb/Makefile`).
- **SD card and logs.** The SD card goes through the SD host controller of the Pi 3 (`emmc.cpp` with `USE_SDHOST`), and Circle's logger has a trace level below debug (`logger.cpp`, `koptions.cpp`).
- **SD Card Sharing.** A type fix in libsmb2's SPNEGO code (`spnego-wrapper.c`).
- **The SuperCPU.** The VICE SuperCPU code waits for the standard VIC-II as the real one does (`third_party/vice-3.11/src/scpu64/`).
