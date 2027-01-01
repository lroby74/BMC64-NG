# BMC64-NG V2.0 — Guide

**A Commodore computer inside a Raspberry Pi**

Guide to version 2.0 of BMC64-NG, updated on 28 December 2026.

## Contents

- [What it is](#what-it-is)
  - [Where it comes from](#where-it-comes-from)
  - [What it offers](#what-it-offers)
  - [How to read this guide](#how-to-read-this-guide)
- [What you need](#what-you-need)
  - [The Raspberry Pis](#the-raspberry-pis)
  - [The differences between the models](#the-differences-between-the-models)
  - [The rest](#the-rest)
- [Getting started](#getting-started)
  - [1. Prepare the microSD card](#1-prepare-the-microsd-card)
  - [2. Copy BMC64-NG to the card](#2-copy-bmc64-ng-to-the-card)
  - [3. Add the ROMs](#3-add-the-roms)
  - [4. Add your files](#4-add-your-files)
  - [5. Switch on](#5-switch-on)
  - [Real frequency or Safety frequency?](#real-frequency-or-safety-frequency)
  - [If the screen stays black](#if-the-screen-stays-black)
  - [Power off and restart](#power-off-and-restart)
  - [Updating](#updating)
- [The menu](#the-menu)
  - [The lines at the top](#the-lines-at-the-top)
  - [Saving the settings](#saving-the-settings)
  - [The status bar](#the-status-bar)
- [The machines](#the-machines)
  - [Changing machine](#changing-machine)
  - [The Safety timer](#the-safety-timer)
  - [The lines for your screen](#the-lines-for-your-screen)
  - [The favourite machines](#the-favourite-machines)
  - [The Commodore 64](#the-commodore-64)
  - [The SuperCPU 64](#the-supercpu-64)
  - [The Commodore 64 DTV](#the-commodore-64-dtv)
  - [The MAX Machine](#the-max-machine)
  - [The Commodore 128](#the-commodore-128)
  - [The VIC-20](#the-vic-20)
  - [The Plus/4 and Plus4Emu](#the-plus4-and-plus4emu)
  - [The PET](#the-pet)
- [Files, disks, tapes and cartridges](#files-disks-tapes-and-cartridges)
  - [Finding a file](#finding-a-file)
  - [The File Manager](#the-file-manager)
  - [Favourites](#favourites)
  - [Starting a program](#starting-a-program)
  - [Disks](#disks)
  - [A folder instead of the disk](#a-folder-instead-of-the-disk)
  - [DolphinDOS](#dolphindos)
  - [Real drives](#real-drives)
  - [Tapes](#tapes)
  - [The printer](#the-printer)
  - [Cartridges](#cartridges)
  - [The REU](#the-reu)
  - [Snapshots](#snapshots)
- [Video](#video)
  - [Resolution and HDMI port](#resolution-and-hdmi-port)
  - [PAL and NTSC without a restart](#pal-and-ntsc-without-a-restart)
  - [The true frame rate](#the-true-frame-rate)
  - [The picture](#the-picture)
  - [The CRT effect](#the-crt-effect)
  - [The two screens of the C128](#the-two-screens-of-the-c128)
  - [Composite video](#composite-video)
  - [VGA monitors](#vga-monitors)
  - [Screenshots](#screenshots)
- [Sound](#sound)
  - [Output and volume](#output-and-volume)
  - [The SID](#the-sid)
  - [The SID Card](#the-sid-card)
  - [The sounds of the drive and of the tape recorder](#the-sounds-of-the-drive-and-of-the-tape-recorder)
- [The SID Player](#the-sid-player)
  - [Playing](#playing)
  - [50 and 60 Hz](#50-and-60-hz)
  - [Voices and sides](#voices-and-sides)
  - [The names of the instruments](#the-names-of-the-instruments)
  - [The playlist](#the-playlist)
- [The Radio SID](#the-radio-sid)
  - [The keys of the radio](#the-keys-of-the-radio)
  - [The stations](#the-stations)
  - [The screen](#the-screen)
- [Joysticks, mouse and keyboards](#joysticks-mouse-and-keyboards)
  - [Joysticks and gamepads](#joysticks-and-gamepads)
  - [The keyboard on the screen](#the-keyboard-on-the-screen)
  - [The mouse and the spinner](#the-mouse-and-the-spinner)
  - [The PC keyboard](#the-pc-keyboard)
  - [The real C64 keyboard](#the-real-c64-keyboard)
  - [The hotkeys](#the-hotkeys)
- [The network](#the-network)
  - [Turning the network on](#turning-the-network-on)
  - [Time and weather](#time-and-weather)
  - [The card from your PC](#the-card-from-your-pc)
  - [The NAS](#the-nas)
  - [The Internet volumes](#the-internet-volumes)
  - [The modem and the WiC64](#the-modem-and-the-wic64)
- [The C64 Ultimate](#the-c64-ultimate)
  - [Its settings](#its-settings)
  - [The turbo](#the-turbo)
  - [Memory and sampler](#memory-and-sampler)
  - [The SIDs](#the-sids)
  - [The Command Interface](#the-command-interface)
  - [The network services](#the-network-services)
  - [The .cfg files](#the-cfg-files)
  - [The colours](#the-colours)
  - [The picture of the C64 Ultimate](#the-picture-of-the-c64-ultimate)
  - [For programmers](#for-programmers)
- [The MEGA65](#the-mega65)
  - [The ROM and the system files](#the-rom-and-the-system-files)
  - [The SD card of the MEGA65](#the-sd-card-of-the-mega65)
  - [The disks of the MEGA65](#the-disks-of-the-mega65)
  - [A real 1581](#a-real-1581)
  - [The keyboard of the MEGA65](#the-keyboard-of-the-mega65)
  - [The mouse of the MEGA65](#the-mouse-of-the-mega65)
  - [The Matrix Mode](#the-matrix-mode)
  - [The cartridges of the MEGA65](#the-cartridges-of-the-mega65)
  - [The sound of the MEGA65](#the-sound-of-the-mega65)
  - [The picture of the MEGA65](#the-picture-of-the-mega65)
  - [What is not there](#what-is-not-there)
- [Speed and cooling](#speed-and-cooling)
  - [CPU and GPU](#cpu-and-gpu)
  - [The microSD card](#the-microsd-card)
  - [Cooling](#cooling)
  - [The fan](#the-fan)
- [If something goes wrong](#if-something-goes-wrong)
  - [The most common problems](#the-most-common-problems)
  - [The diagnostic files](#the-diagnostic-files)
  - [Reporting a fault](#reporting-a-fault)
- [The shortcuts](#the-shortcuts)
  - [Where they work](#where-they-work)
  - [The same combination in three places](#the-same-combination-in-three-places)
  - [Inside the menu](#inside-the-menu)
  - [In the lists of files](#in-the-lists-of-files)
  - [Programs, disks and cartridges](#programs-disks-and-cartridges)
  - [The drive model](#the-drive-model)
  - [The tape](#the-tape)
  - [Reset, restart and power off](#reset-restart-and-power-off)
  - [Video and status bar](#video-and-status-bar)
  - [Sound, speed and joysticks](#sound-speed-and-joysticks)
  - [The keys without ALT](#the-keys-without-alt)
  - [The Commodore 128 keys](#the-commodore-128-keys)
- [Credits and licences](#credits-and-licences)
  - [The work it is built on](#the-work-it-is-built-on)
  - [The archives and the radio stations](#the-archives-and-the-radio-stations)
  - [Thanks](#thanks)

---

## What it is

BMC64-NG turns a Raspberry Pi into a Commodore computer. It is not a program that runs inside Linux: **it is the only thing running on the Raspberry**. There is no operating system underneath, no desktop, nothing to launch. Switch on, and after about ten seconds **you are looking at the blue screen of the C64**.

When you have finished and the drive is still, cut the power, as people did in 1982. If you prefer not to pull the plug, the Raspberry also powers off from the menu, from the keyboard and, where there is one, from its power button: see [Power off and restart](#power-off-and-restart).

### Where it comes from

BMC64-NG grows out of **BMC64** by Randy Rossi, who had the idea and made it work. BMC64-NG brings that idea to the more recent Raspberry Pis, with many comforts for those who use it every day.

### What it offers

- **The emulation is the real one.** Underneath there is **VICE 3.11**, the Commodore emulator that demo developers use as their reference. And it is the whole of VICE. The MEGA65 runs on the **Xemu** engine.
- **Faithfulness comes before comfort.** If the real Commodore did something odd, BMC64-NG does it too. A flaw that the original machine had is not a flaw to repair: it is how it should be.
- **The exact cycle.** From the Pi 4 on, the C64 is *cycle exact*: it reproduces the behaviour of the VIC-II cycle by cycle. Demos and games that push the graphics chip beyond its specifications need it, and a Pi 4 keeps up at its normal clock, without overclocking.
- **Real drives too.** With a XUM1541 adapter you connect a **physical 1541, 1571 or 1581**, even more than one in a chain if they have different numbers, and you read your original disks. A Pi1541 works as well. See [Real drives](#real-drives).
- **Two modern machines.** The **C64 Ultimate**, with its turbo of up to 77 MHz, and the **MEGA65**, on the Pi 4 and on the Pi 5.
- **The SID in the foreground.** Two emulation engines, reSID and reSIDfp; a player of `.sid` files, including music written for several SIDs together, up to ten; a radio that plays the music of the SID.
- **The network.** The card open to your home PC, games from the NAS, the Commodore archives of the Internet inside the file browser, the modem for BBSes.

### How to read this guide

- Menu items, messages and keys are in **bold**, written as they are on the screen. For this reason the same thing can have two spellings: the reSID engine is **ReSid** in the menu, the CSDb site is the **CSDB** volume.
- **Video** > **System Mode** means: the item **System Mode** of the **Video** menu.
- Files, folders and text to type are written `like this`.
- The **factory setting** is the value an item has on a new card.

---

## What you need

### The Raspberry Pis

In this guide the short names stand for families of models. When something concerns a single model, the text gives its full name, for example “Pi 4 B” or “Pi 400”.

| in this guide | models | status |
|---|---|---|
| **Pi 3** | Raspberry Pi 3 Model B, 3 Model B+ and 3 Model A+ | supported, with some limits |
| **Pi 4** | Raspberry Pi 4 Model B and Raspberry Pi 400 | certified |
| **Pi 5** | Raspberry Pi 5, 500 and 500+ | certified |

**Certified** means tried with all the machines in this guide. The differences that remain between one certified model and another are in the table below. **Supported, with some limits** means that the C64 is the Standard one only, and that the C64 Ultimate, the MEGA65, the **CRT Shader** and the settings of **Overclocking...** are not there. All the other machines are. If you are buying a new one, go for a Pi 4 or later.

### The differences between the models

| what | Pi 3 | Pi 4 | Pi 5 |
|---|---|---|---|
| C64 | Standard | Standard and Cycle Exact | Standard and Cycle Exact |
| C64 Ultimate and MEGA65 | no | yes | yes |
| CRT effect | **Scanlines** | **CRT Shader** | **CRT Shader** |
| HDMI ports | one, normal HDMI | two, micro-HDMI | two, micro-HDMI |
| composite video and headphone jack | yes | Pi 4 B only | no |
| USB DAC | experimental | yes | yes |
| network | Ethernet and WiFi; the 3 A+ WiFi only | Ethernet and WiFi | Ethernet and WiFi |
| power button | no | no; the Pi 400 has **Fn + F10** | yes |
| **CPU Clock** | from -20% to +10% | from -20% to +20% | from -20% to +30% |
| **Overclocking...** | no | yes | yes |

The Pi 3 has a single HDMI port: the C128 shows its two screens one at a time, or together with **Side-By-Side** or **PIP**. On the Pi 3 the SID starts as on the other models, with reSID and **Resampling**, and the **ReSIDfp** engine can be chosen too. If the sound breaks up, in **Sound** > **SID Resampling** go down to **Fast Resampling** and then to **Interpolation**, which ask for less computing. In the SID Player the Pi 3 keeps up with ten SIDs with reSIDfp and **Resampling** too.

### The rest

- **A microSD card** of a well-known brand, from 4 GB up and below 2 TB: BMC64-NG takes about 210 MB, the rest is for your files. It does not need a particular speed class.
- **The power supply of your model**: if the voltage is too low, the Raspberry slows down.
- **A USB keyboard.** The Pi 400, the 500 and the 500+ already have one.
- **A screen**, with the right cable.

| model | power supply |
|---|---|
| Pi 3 | 5.1 V and 2.5 A, micro USB |
| Pi 4 | 5.1 V and 3 A, USB-C |
| Pi 5 | 5.1 V and 5 A (27 W), USB-C |

| screen | what you need |
|---|---|
| HDMI | on the Pi 3 a normal HDMI cable, on the others a **micro-HDMI** to HDMI cable |
| VGA monitor | an active HDMI to VGA converter, the kind with electronics inside: a plain cable is not enough |
| television with a composite input (Pi 3 and Pi 4 B) | a **4-pole** 3.5 mm AV cable for the Raspberry Pi, with RCA plugs |

Everything else is optional: joysticks, gamepads, mouse, USB DAC, XUM1541 adapter, network. If the USB ports are not enough a hub works too, better one with its own power supply.

---

## Getting started

### 1. Prepare the microSD card

The card must be in **FAT32**, with **a single partition**. It is the only format the Raspberry can start from. With **exFAT** or **NTFS** BMC64-NG is not even loaded, so it cannot tell you what is wrong: the screen stays black or, on the Pi 4 and 5, it stops at the diagnostics screen of the Raspberry. **Cards of 64 GB and more leave the factory in exFAT**: they have to be formatted again.

**To check it** in Windows, right-click the card in File Explorer, then **Properties**: next to **File system** it must say **FAT32**.

**To format it** use **Raspberry Pi Imager**, the free program for Windows, macOS and Linux that you find at [raspberrypi.com/software](https://www.raspberrypi.com/software/): as the operating system choose **Erase** (*Format card as FAT32*), then the card, and **Write**. It works with any size. **SD Card Formatter** (by the SD Association) is fine up to 32 GB: it formats bigger cards as exFAT.

Both of them erase the whole card and make a single partition. You need that when the card held another system, for example Raspberry Pi OS: it has more than one partition, formatting the one you see in Windows is not enough, and the Raspberry may start Linux from what is left.

Leave the cluster size (the allocation unit) that the program suggests, usually 32 KB. **No 512-byte clusters**: the Raspberry would read its boot files in tiny pieces, and a Pi 4 would wait 10 to 45 seconds longer at every power-on.

### 2. Copy BMC64-NG to the card

1. From the releases page, [github.com/lroby74/BMC64-NG/releases](https://github.com/lroby74/BMC64-NG/releases), download the full archive, **BMC64-NG.V2.0.7z**.
2. Unpack it with 7-Zip and copy **everything inside** to the root of the card. The folders of the machines (`C64`, `C128`, `VIC20`...) and those for your files come with the archive.

### 3. Add the ROMs

The Commodore ROMs **are not in the archive**: they belong to others, and must come from a legal source, for example the folders of the official VICE 3.11 or C64 Forever. Copy them to the folder of the machine **with the exact names** used by VICE.

The simplest way: open the `data` folder of VICE and copy **the files inside** each folder into the one with the same name on the card. The files of `data/C64` go in `C64`, those of `data/DRIVES` in `DRIVES`, and so on. Copy the files, not the folder: `C64/C64` does not work. In every folder the file `PUT_ROMS_HERE.txt` lists what is needed.

| folder | files needed |
|---|---|
| `C64` | `kernal-901227-03.bin`, `basic-901226-01.bin`, `chargen-901225-01.bin` |
| `C128` | `kernal-318020-05.bin`, `basiclo-318018-04.bin`, `basichi-318019-04.bin`, `chargen-390059-01.bin`, `kernal64-901227-03.bin`, `basic64-901226-01.bin` |
| `VIC20` | `kernal.901486-07.bin` (PAL), `kernal.901486-06.bin` (NTSC), `basic-901486-01.bin`, `chargen-901460-03.bin` |
| `PLUS4` | `kernal-318004-05.bin` (PAL), `kernal-318005-05.bin` (NTSC), `basic-318006-01.bin`, `3plus1-317053-01.bin`, `3plus1-317054-01.bin` |
| `PLUS4EMU` | from the `roms` folder of Plus4Emu: `p4kernal.rom`, `p4_ntsc.rom`, `p4_basic.rom`, `3plus1.rom`, `dos1541.rom`, `dos1551.rom`, `dos1581.rom` |
| `PET` | `kernal-4.901465-22.bin`, `basic-4.901465-23-20-21.bin`, `edit-4-80-b-50Hz.901474-04.bin` (`50Hz` is part of the name), `characters-2.901447-10.bin`. These are for the factory PET; the other models use the other files of the VICE folder |
| `C64DTV` | `kernal-901227-03.bin`, `basic-901226-01.bin`, `chargen-901225-01.bin`, the same as the C64, and `dtvrom.bin`, the flash with the games of your DTV |
| `SCPU64` | `scpu64`, with no extension, the free ROM of VICE, and `chargen-901225-01.bin` |
| `MEGA65` | `MEGA65.ROM`, your `920423.bin` under this name: [The MEGA65](#the-mega65) |
| `PRINTER` | only for the real models of the printer: `mps803-D7811G-111-U32053A.bin`, `mps801.bin`, `cbm1526-325341-08.bin` (the MPS-802), `nl10.bin`; for the PET `2022-901472-04.bin`, `4023-325360-02.bin`, `8023-325320-02.bin` |
| `DRIVES` | `dos1541-325302-01+901229-05.bin`, `dos1541ii-251968-03.bin`, `dos1570-315090-01.bin`, `dos1571-310654-05.bin`, `dos1581-318045-02.bin`, `dos1551-318008-01.bin` |

The C64 Ultimate needs nothing else: it uses the ROMs in `C64`.

The other ROMs that belong to third parties, and the music, are not on the card either: if you have them, you add them.

| what | where it goes | how to choose it |
|---|---|---|
| JiffyDOS, DolphinDOS and other kernals | in the folder of the machine | **Machine** > **ROMs...** > **Load Kernal ROM...** |
| the drive ROM of JiffyDOS or DolphinDOS | in `DRIVES` | **Drives** > **Change ROM...**, then the drive model |
| the CMD ROM for the SuperCPU (`scpu-dos-1.4.bin`, `scpu-dos-2.04.bin`) | in `SCPU64` | **SuperCPU 64** > **Load SuperCPU ROM...**, instead of `scpu64` |
| the CMD drives FD-2000 and FD-4000 | in `DRIVES`, with the names `dos2000-cs-33cc6f.bin` and `dos4000-fd-350022.bin` | **Change Model...**, in the folder of the unit |
| `.sid` files | in `sids` | from the SID Player |

A Kernal loaded this way stays with the model chosen in **Machine** > **Model...**: the other models start with their own, and going back to that one you find yours again.

### 4. Add your files

| folder | what goes in it |
|---|---|
| `disks` | disk images |
| `tapes` | tape images |
| `carts` | cartridges |
| `prg` | `.prg` programs |
| `sids` | `.sid` music |
| `reu` | REU images |
| `snapshots` | snapshots |
| `prints` | what the printer writes; the folder is made by itself |
| `crt` | presets of the CRT Shader (they are not cartridges, even though they end in `.crt`) |
| `C64U/SD` | the games and demos of the C64 Ultimate, with their folders |
| `MEGA65/SD` | the `.D81` disks and the programs of the MEGA65; its cartridges go in `carts/MEGA65` |

Inside `disks`, `tapes`, `carts` and `snapshots` there is one folder per machine, for example `disks/C64`: the lists start from there (the SuperCPU 64 and the C64 DTV start from the folders of the C64). If you prefer to keep the files in the folder of the machine, for example in `C64/disks`, change **Prefs** > **Look for files in**. The menu reaches any folder of the card anyway.

### 5. Switch on

Put the card in the Raspberry, connect the screen and switch on. After about ten seconds a **PAL Commodore 64** appears on HDMI, at 1080p and 50 Hz.

1. **F12** opens the menu. Move with the arrow keys, ENTER chooses, F12 closes it.
2. **Machine** > **Switch** changes machine and video mode. The Raspberry restarts: **press a key within 15 seconds** to keep the choice, otherwise the previous one comes back.
3. When things are the way you like them, choose **Save settings**: you will find them again at the next power-on.

The menu item **Shortcut Keys...** lists the keyboard shortcuts, on three pages: the ones with ALT, the ones for the lists of files, for example copy, paste and rename, and the ones for the drives and the SID Player.

**With a composite television** (Pi 3 and Pi 4 B) do not connect the HDMI screen: picture and sound come out of the jack. The Pi 4 B notices by itself and restarts.

**If the ROMs are missing**, or one has the wrong name, **Emulator failed to start.** appears, with the name of the machine. Cut the power, put the files of the table on the card and switch on again.

### Real frequency or Safety frequency?

In **Switch** each machine has the **(Real frequency)** folders and the **(Safety frequency)** folders.

**Real frequency** is the exact frequency of the real machine and, if your screen accepts it, it is the recommended choice. **Safety frequency** uses exactly 50 or 60 Hz: it is easier to accept for some screens, but it is not the exact frequency of the real machine.

To try a **Real frequency**, leave the **Safety timer (15s)** on: if the screen stays black, BMC64-NG goes back to the previous choice by itself. Once you have checked that the **Real** machines you use work on your screen, add them to **Favourite Machines** and, if you like, turn the **Safety timer** off for faster changes.

The details are in [Changing machine](#changing-machine), [The Safety timer](#the-safety-timer) and [The true frame rate](#the-true-frame-rate).

### If the screen stays black

- **Try the other HDMI port** and switch on again. The main one is called HDMI0: on the Pi 4 B and on the Pi 5 it is the one closest to the power socket; on the 400, 500 and 500+ keyboards try both.
- **Wait 15 seconds** without touching anything, if you have just changed machine or resolution: with **Safety timer (15s)** on, as from the factory, everything goes back to how it was.
- **Press C= and then F7, hold both for at least 5 seconds, then release F7.** BMC64-NG saves the disks and the cartridges, goes back to the PAL C64 on HDMI at 720p and restarts. If you release them sooner, only the menu opens. The settings of **Save settings** stay; `config.txt` and `cmdline.txt` are written again.

On a PC keyboard the C= key is the **left CTRL**, or the **SUPER** key with the **Maxi Positional** map. On the C64 keyboard it is its own C= key.

### Power off and restart

When the machine is idle, you can cut the power. **Do not do it while something is being written to the card**: with the light of the drive on, in the seconds after a save, during a copy from the PC. If you power off or restart from the menu, with the keys or with the button, BMC64-NG first finishes saving disks, tapes and cartridges.

| from where | powers off | restarts |
|---|---|---|
| menu, on all models | **System options** > **Power Off BMC64-NG**, then **OK** | **System options** > **Reboot BMC64-NG**, then **OK** |
| keyboard, on all models | **ALT + SHIFT + ESC**, twice | **ALT + ESC**, twice |
| Pi 5 | the button on the board, twice | from the menu or with the keys |
| Pi 500 and 500+ | the power key, twice | from the menu or with the keys |
| Pi 400 | **Fn + F10** (held for a moment), twice | from the menu or with the keys |
| C64 keyboard, gamepad | a hotkey or a button set to **Power Off BMC64-NG**, twice | a hotkey or a button set to **Reboot BMC64-NG**, twice |

The first press asks the question, **POWER OFF?** or **REBOOT?**; the **second one, within 5 seconds**, confirms. **ESC** cancels. Choose the hotkeys in the **Keyboard** menu ([The hotkeys](#the-hotkeys)).

If a file cannot be written, the Raspberry stays on and **NOT SAVED** appears; asking again powers off anyway.

### Updating

On the [releases page](https://github.com/lroby74/BMC64-NG/releases) every version has two archives: the full one, for a new card, and the **Update**, with only the files changed since the previous version.

1. If your card is at V1.8, download **BMC64-NG.Update.V2.0.7z**. If it is older, the simplest way is to redo it with the full archive, after putting your files aside. Otherwise copy the Updates of the versions in between one after the other, starting from the oldest, and restart at the end.
2. Copy **everything** inside it to the card, replacing the files that are already there. The kernels are not enough: the Update also has the keyboard maps (the `.vkm` files in the folders of the machines), and with new kernels and old maps some keys do not work.
3. Restart. The first line of **About...** gives the version: *BMC64-NG Ver. 2.0*.

**Your things stay**: the Update never contains the settings (`config.txt`, `cmdline.txt`, `machines.txt`, `user_config.txt`, `wpa_supplicant.conf` and the `settings*.txt` files), your lists (`favourites.txt`, `favmachines.txt`, `playlist.txt`, `radio-sid.txt`), `nas.txt`, `csdb.txt`, the ROMs or your files. If you have edited one of the BMC64-NG keyboard maps by hand, keep a copy of it under another name: the Update replaces it.

**The handiest way is the network**: with **SD Card Sharing...** the card opens from the PC without taking it out of the Raspberry, and even the kernels can be replaced while BMC64-NG is on. Keep the sharing window open until the copy has finished, then choose **Reboot BMC64-NG**. See [The card from your PC](#the-card-from-your-pc).

---

## The menu

**F12** opens and closes the menu; the machine waits. The **SUPER** key (the Windows logo or the raspberry) does the same, except with the **Maxi Positional** and **Tynemouth** maps, where it is the Commodore key. All the keys are in [Inside the menu](#inside-the-menu).

- **Moving around**: the **up** and **down** arrows choose an item, **ENTER** opens or changes it, **right** and **left** open and close a folder or change a value. A letter goes to the next item that begins with that letter.
- **Leaving and coming back**: when you open the menu again you are on the last item you touched, with the folders open as you left them.
- **Quick Access...**, at the top of the menu, has ten slots for the items you use most. **SPACE** on an item opens the list of the slots, **ENTER** on a slot puts it there; if the slot was taken, the new item replaces the old one. A slot cannot be emptied: you use it again. After that, **ENTER** on the slot takes you to the item. **Save settings** saves the slots.
- **The mouse**: the pointer chooses the line, the left button is ENTER, the right one goes back, the wheel scrolls and changes the numbers. **Prefs** > **Mouse in Menu** turns it off.
- **The size**: **Prefs** > **Menu Scale %** (from 75 to 115) and **Row Gap px** (the space between the lines, from 0 to 4).
- **Long names** scroll when you move over them. Holding **ENTER** shows their end: the delay is set in **Prefs** > **Enter shows name end**.

### The lines at the top

The first line says what is running: the model, the emulator, the video standard and the output, for example **C64C Cycle Exact PAL 50Hz HDMI 720p**. At the end is the resolution: **1080p**, **720p**, **576p** or **480p** on HDMI, **768p** with the VGA modes, **576p** or **480p** with composite. If it does not all fit, the line gets shorter. With **50Hz HDMI** or **60Hz HDMI** the resolution goes first, then the model. When the Hz have decimals, or with composite, the model goes first and the name of the emulator gets shorter, then one decimal goes, and the resolution last.

Below it are the temperature of the Raspberry's chip, the CPU and GPU clocks, and the date with the time, for example **Thu 17 Dec 2026  11:45:20**. The time comes from the network: until it arrives, the line says **Clock: waiting for network time**. If you have chosen a city, its temperature is to the right of the time ([Time and weather](#time-and-weather)).

### Saving the settings

**Save settings** saves the choices you have made; if you do not save them, the next power-on goes back to the previous ones. Some items save themselves, and in that case this guide says so.

Each machine has its own file in the root of the card: `settings.txt` for the C64, `settings-c128.txt`, `settings-vic20.txt`, `settings-plus4.txt`, `settings-plus4emu.txt`, `settings-pet.txt`, `settings-c64dtv.txt`, `settings-max.txt` for the MAX Machine, `settings-c64u.txt` for the C64 Ultimate, `settings-mega65.txt`, and `settings-sidplayer.txt` for the SID Player and the Radio SID. What you save on one machine does not touch the others.

### The status bar

**ALT + O** (the letter O) removes the bar at the bottom and puts it back; **ALT + SHIFT + O** turns on its second line, with temperature, clocks, speed and time.

On the first line, units 8 and 9 have the lights of their drive and the track where the head is, with the half tracks (18.0, 18.5); in Plus4Emu and on the MEGA65 only the whole track. The lights are those of the real drive:

| drive | lights |
|---|---|
| 1571, 1571CR | two wide bars: the red power light on the left, the green activity light on the right |
| 1581 | two bars: on the right the green activity light; on the left the red one, which the program of the drive turns on and which does not mean that the drive is working |
| 1541, 1541-II, 1570, the CMD drives and those of the PET | two round ones: the green power light on the left, the red activity light on the right |
| 1551 | the green power light, round, on the left; the red activity light, a small bar, on the right and lower down |

As on the real drive, when it is switched on, at every reset and when you choose another model the activity light stays on for about a second: the drive is testing itself. On the 1551 it stays off; on the MEGA65 it lights up for a moment, when the drive appears in the bar.

When unit 8 or 9 is a real drive, or a Pi1541, on the XUM1541 adapter, **XUM** takes the place of the lights: the lights are those of the drive. There are two places for drives, 8 and 9: units 10 and 11 are not in the bar. On the MEGA65 the two places show the numbers that its two drives have at that moment. The bar also has the tape counter and the notices, for example **NO TAPE** or **REU OFF**.

**Prefs** > **Show Status Bar** says when the bar is shown: **Never**, **Always**, or **On Activity**, only while a drive or the tape is working. **Status Bar Padding** moves it away from the edge of the screen.

---

## The machines

| machine | notes |
|---|---|
| **Commodore 64** | **Cycle Exact** (the highest accuracy) or **Standard** (lighter). On the Pi 3 there is only the Standard one |
| **Commodore 64 DTV** | the C64 Direct-to-TV, the joystick with a C64 and its games inside |
| **MAX Machine** | the Commodore of 1982 for Japan, a close relative of the C64: cartridges only. [The MAX Machine](#the-max-machine) |
| **C64 Ultimate** | the Cycle Exact C64 with a turbo of up to 77 MHz, the UltiSIDs and the Command Interface. Pi 4 and Pi 5: [The C64 Ultimate](#the-c64-ultimate) |
| **Commodore 128** | both screens, the 40-column VIC-II and the 80-column VDC; C64 mode and C128 mode |
| **Commodore VIC-20** | with the memory expansions and the cartridges |
| **Commodore Plus/4** | two emulators: the **VICE** one, which also does the C16, the C232 and the V364, and **Plus4Emu** |
| **Commodore PET** | from the 2001 to the 8296, and the SuperPET |
| **MEGA65** | the computer that takes up the Commodore 65. Pi 4 and Pi 5: [The MEGA65](#the-mega65) |
| **SID Player** | the player of `.sid` music |
| **Radio SID** | the radio stations of SID music |

The **C64 GS**, the **C64C**, the **C64 old** and the **SX-64** are models of the Commodore 64: choose them with the item **Model...** of the **Machine** menu. The **SuperCPU 64** is not a machine: it is a cartridge for the C64 and the C128, with its own folder in the main menu (the C64 Ultimate does not have it).

### Changing machine

**Machine** > **Switch** has one folder per machine. Inside, choose in this order:

1. the **machine**: **VIC20**, **MAX Machine**, **C64**, **C64DTV**, **C128**, **Plus/4**, **PET**, **MEGA65**, **C64 Ultimate**, **SID Player** or **Radio SID**;
2. the **emulator**, where there is more than one: **Standard** or **Cycle Exact** for the C64, **VICE** or **Plus4Emu** for the Plus/4;
3. the **standard** and the **frequency**, in four folders. For the C64 they are **PAL 50.125 Hz (Real frequency)**, **PAL 50 Hz (Safety frequency)**, **NTSC 59.826 Hz (Real frequency)** and **NTSC 60 Hz (Safety frequency)**: start from the **Real frequency**, the one of the real computer, and go to the **Safety frequency** only if the screen does not lock on to it ([The true frame rate](#the-true-frame-rate));
4. the **resolution**: **1080p**, **720p**, **768p VGA** and, on the Pi 3 and on the Pi 4 B, **576p Composite** (PAL) or **480p Composite** (NTSC), which are in the **(Real frequency)** folders. On the other models their place is taken by **576p HDMI** and **480p HDMI**.

A step with only one choice is skipped: on the Pi 3, for example, the C64 goes straight to the four folders. Once you have chosen, the Raspberry restarts in that machine.

### The Safety timer

After a change with **Switch** the Raspberry restarts and the status bar counts 15 seconds: it is there in case the screen cannot show what you have chosen.

| what you do | what stays |
|---|---|
| you press a key of the keyboard, or a gamepad button that stands for a key (the menu, **Run/Stop**, an assigned key) | the new choice, at the next power-ons too |
| nothing | the previous machine and mode: they come back by themselves, with another restart |
| you power off during the count | at the next power-on the count starts again |

The stick and the fire button of the joystick, and the mouse, do not confirm. During the count the new choice is already written on the card, and the previous one is kept aside in `config.pre` and `cmdline.pre`; the previous `config-pi3.txt`, which on the Pi 3 says which kernel starts, is in `config-pi3.pre`.

The item **Safety timer (15s)**, at the bottom of the **Switch** menu, turns it off for all the machines, after a confirmation. Without the timer the choice applies at once and does not go back: if the screen stays black use **C= + F7** ([If the screen stays black](#if-the-screen-stays-black)), or correct `config.txt` from a PC. The SID Player and the Radio SID do not have the count. The change from PAL to NTSC without a restart has a rule of its own: [PAL and NTSC without a restart](#pal-and-ntsc-without-a-restart).

### The lines for your screen

The `config.txt` lines your screen needs, for example `hdmi_mode`, go in `user_config.txt`, in the root of the card. At every change **Switch** copies them to the end of `config.txt`, after its own, in the order you wrote them. Under `[PAL]` they apply only to the PAL machines, under `[NTSC]` only to the NTSC ones, under `[ALL]` or before any section to all of them.

When the same entry is there twice **the last one wins**: your lines win over those of **Switch**, and among yours the one written lower down wins. So put `[ALL]` first and the other two after it:

```text
[ALL]
hdmi_mode=4
[PAL]
hdmi_mode=19
```

Here the PAL machines use mode 19 (720p at 50 Hz), because `[PAL]` comes later; the NTSC ones use mode 4 (720p at 60 Hz). With the two sections the other way round, 4 would apply to all of them.

### The favourite machines

**Machine** > **Favourite Machines...** holds up to **64** machines ready to go, each with its video mode. **Add current machine** adds the one that is running, **Add from Switch list...** picks one from the **Switch** folders. ENTER on a favourite opens **Switch to this machine**, **Rename**, **Move up** and **Remove**. The list is in the file `favmachines.txt`.

They also open from a hotkey (**Favourite Machines**, in the **Keyboard** menu). They are not among the functions of the gamepad buttons: there you have **Machine Switch OSD**, which opens the **Switch** folders.

### The Commodore 64

**Machine** > **Model...** chooses the model, **Machine** > **ROMs...** another Kernal, another BASIC or another character generator. The factory setting is a C64C, with the 8580 SID and the new CIA.

The **C64 GS** is the console that only takes cartridges, and like the real console it has no keyboard: you play with the joystick or the gamepad, and **ALT + C** inserts the cartridge. The menu is there, with the video, the sound and the volume, the screenshots, the joysticks, the change of machine and of standard; autostart, **Autostart Warp**, **PRG loading**, the favourites, the drives and the tape are greyed out. The keys that work are in [Where they work](#where-they-work).

### The SuperCPU 64

The **SuperCPU 64** folder of the C64, which on the C128 is called **SuperCPU 64 (C64 mode)**, is right above **Ram Expansion Unit (REU)**:

- **SuperCPU 64** inserts or removes it: as with the real one, the machine restarts from power-off. Inserting it detaches the cartridge that was there; another one can be attached afterwards, behind its pass-through port.
- **Load SuperCPU ROM...** chooses the ROM: the free `scpu64` of VICE, or the real CMD one (`scpu-dos-1.4.bin`, `scpu-dos-2.04.bin`). Without a ROM the SuperCPU does not turn on.
- **JiffyDOS Switch** and **Turbo Switch (20 MHz)** are the two switches of the cartridge, and they work at once.

From the Pi 4 on it runs at full speed. The Pi 3 uses it with the Standard C64, the only one it has: there is nothing to choose.

**What it goes together with**: the REU stays on next to the SuperCPU, and you use both at the same time. The tape recorder and the snapshots do not work with the SuperCPU on; a `.t64` starts all the same, because it is a container of programs. Like the real one, the SuperCPU does not work with everything: many games, and freezers such as the Action Replay, use instructions that its processor does not have, or rely on different timings. Turn it on for the programs made for it. With the CMD ROM, autostart puts programs straight into memory. On the C128 it only works in C64 mode, and the 80-column screen and CP/M need the SuperCPU off.

### The Commodore 64 DTV

With the `dtvrom.bin` of your DTV in the `C64DTV` folder, or chosen with **Machine** > **ROMs...** > **Load DTV Flash ROM...**, the DTV starts with its own games menu. Without it, it starts like a C64, in BASIC.

**Autostart Prg/Disk...** runs your files too, including `.prg` files larger than 64 KB, up to the 2 MB of the DTV memory. The real DTV has neither a cartridge port nor a tape recorder, and here those folders are not there.

To reach BASIC by hand, hold **CTRL** while the DTV starts. On a PC keyboard the CTRL of the Commodore is **TAB** with the **Positional** and **Symbolic** maps, the **left CTRL** with **Maxi Positional**; on a real C64 keyboard it is its own CTRL.

### The MAX Machine

The **MAX Machine** is the small computer that Commodore sold in Japan in 1982. It has the VIC-II and the SID of the C64, 2 KB of memory and no ROM of its own: everything it does is in the cartridge.

- **It starts** from **Machine** > **Switch** > **MAX Machine**. It is there in NTSC only, like the real one.
- **The cartridges** go in `carts/MAX`: the `.crt` files made for the MAX Machine and the ROMs of 4, 8, 12 and 16 KB. At power-on their list opens, unless you have already chosen one with **Set current cart default**. **ALT + C** inserts a cartridge, **ALT + SHIFT + C** takes it out.
- **The cartridges, the ROMs and the snapshots of the C64** are not made for the MAX Machine: they do not go in, wherever you pick them from, and **Not for MAX Machine / Ultimax** appears.
- **The keyboard, the two joysticks and the tape recorder** are the same as on the C64. The drives, the printer, the modem, the REU and the second SID are not there: the MAX Machine has nowhere to connect them.

### The Commodore 128

- **The two screens**: see [The two screens of the C128](#the-two-screens-of-the-c128).
- **The right mode for each program**: autostart looks at the file and chooses by itself. A `.prg` that loads at `$0801` starts in C64 mode, one at `$1C01` or `$4001` in C128 mode, even when it is inside a disk or a `.t64`. A disk with the C128 boot sector starts in C128 mode; if you choose a program from its list, the address of that program counts. After a reset, hard or soft, the machine goes back to C128 mode.
- **The external ROM** is a cartridge: attach it with **Attach External Function ROM raw...**, in the **Cartridge** folder.
- **The extra keys** (ESC, TAB, ALT, CAPS LOCK, HELP, LINE FEED, 40/80 DISPLAY, NO SCROLL) are in [The Commodore 128 keys](#the-commodore-128-keys). The numeric keypad of the PC is that of the C128.

**Socket U36**, on the main board, holds a ROM such as The Servant, KeyDOS or BASIC 8. Copy the file, 16 or 32 KB, to the `C128` folder; in the **Internal Function ROM (U36)** folder choose it with **Internal function ROM file...** and then set **Internal function ROM type** to **ROM**. At every change the C128 restarts from power-off.

| **Internal function ROM type** | what is in the socket |
|---|---|
| **None** | nothing |
| **ROM** | the file you have chosen |
| **RAM** | 32 KB of memory, empty at every power-on |
| **RTC** | 32 KB of memory with a clock inside, for the programs that can read it. The time is always that of the Raspberry, taken from the network; the rest of the memory is lost at power-off |

Neither the REU nor the cartridges remove what is in the socket. The disk functions of The Servant need a disk in unit 8.

### The VIC-20

**Machine** > **Memory** turns on the memory blocks. Autostart does it by itself when the file name says what is needed, as in the TOSEC and Gamebase collections. The tags in K give the memory **added** to the 5 KB of the VIC-20, not the total:

| in the file name | what is turned on |
|---|---|
| `UNEXP`, `UNEXPANDED`, `5K` | nothing: only the 5 KB of the machine |
| `3K` | 3 KB at `$0400` |
| `8K` | 8 KB at `$2000` |
| `16K` | 16 KB: the blocks at `$2000` and `$4000` |
| `24K` | 24 KB: the blocks at `$2000`, `$4000` and `$6000` |
| `32K` | 32 KB: the 24 above and the block at `$A000` |
| `35K` | everything: the 32 above and the 3 KB at `$0400` |
| `BLK0`, `RAM1-3` | the 3 KB at `$0400` |
| `BLK1`, `BLK2`, `BLK3`, `BLK5` | the 8 KB block at `$2000`, `$4000`, `$6000`, `$A000`; also together, as in `BLK1+2` |
| `BK0`, `BK1`, `BK2`, `BK3`, `BK5`, or `_b1b2b3b5` | the same things, in short |
| `2000`, `4000`, `6000`, `A000`, `B000` | the block at that address, as Gamebase writes it (`B000` is in the block at `$A000`). Gamebase also writes `a0000` and `b0000`, with one more zero: they mean the same |

There is no `BLK4`: at `$8000` the VIC-20 has the characters, the colours and the input/output, not a place for memory. If a tag names it, that part turns nothing on.

For example `Gorf (8K).prg` turns on 8 more KB, and at the bottom **MEMORY +8K** appears. If you pick a program inside an image, the tags in the name of the image are the ones that count; if it has none, those in the name of the program. **Memory** > **Set from file name** turns the automatic choice off. A hard reset puts the memory back as it was before the autostart.

Cartridges start with autostart, or are attached with **ALT + C**:

- `.20`, `.30`, `.40`, `.50`, `.60`, `.70`, `.a0` and `.b0` files, where the extension is the address. If the folder has the other chips of the same game, they are attached together;
- the `.crt` files of VICE and those of TOSEC, and the Gamebase `.prg` files with the address at the end of the name (`Galaxian-a000.prg`);
- **ALT + C** also recognises Mega-Cart, Behr-Bonz, Vic Flash Plugin, UltiMem and Final Expansion.

Some programs start with a SYS command, and the collections write it in the file name, for example **[SYS 32592]**. Autostart reads it and, when BASIC is ready, types and runs `SYS 32592` for you. In the NTSC modes the American Kernal starts by itself, which puts the screen in the centre.

### The Plus/4 and Plus4Emu

The **Plus/4** folder of **Switch** has two emulators. **Plus4Emu** is dedicated to the Plus/4; **VICE** also does the other models of the family. In the NTSC modes both start with the American Kernal.

| what | VICE | Plus4Emu |
|---|---|---|
| models | Plus/4, C16, C232 and V364, with **Model...** | Plus/4 |
| drives | those of [Disks](#disks), on units 8 to 11 | on units 8 and 9 a 1541 or a 1551; attaching a `.d81` turns them into a 1581. Units 10 and 11 can be attached too |
| disks it does not read | none | `.g64` and `.nib` |
| tapes it does not read | none | `.t64`, and the `.tap` files of the C64 |
| **Load .PRG File...**, which loads without running | not there | yes |
| cartridges, tapes, snapshots, modem, SID Card | yes | yes |
| **Create empty Disk** | all the formats | `.d64` and `.d81` |
| Drive sounds, XUM1541, **PRG loading**, **Autostart Warp**, **Default disk**, **Flush disk writes**, **Mapping Editor...**, **Autofire**, **Saturation** | yes | not there |

### The PET

**Machine** > **Model...** chooses the model, and the keyboard changes with it.

- **Autostart** takes `.prg` files.
- **The drives** are the double and single ones of the PET. The chosen model changes by itself when it does not read the image: a D64 leads to the 2031, a D67 to the 2040, a D80 to the 8050, a D82 to the 8250. A double drive holds two disks: attach the first one with **Attach Disk...**, the second with **Attach Disk 8:1...** in the **Drive 8** folder, **Attach Disk 9:1...** in **Drive 9**, and so on with **10:1** and **11:1**. With the single drives these items are greyed out.
- **The 2040**, like the real one, reads a disk only after the initialise command, to be repeated at every change of disk: `OPEN 15,8,15,"I":CLOSE 15`.
- **The colour of the monitor**: **Video** > **Color Palette** chooses green or amber.
- **PetSpeed dongle**, in the **Machine** menu, puts on the tape port the key that the PetSpeed compiler wants: while it is there, the tape recorder is not.
- The models without a CRTC, from the **2001-NB** to the **3032B**, make 60 frames per second like the real ones: a 60 Hz screen shows them all, a 50 Hz one shows five out of six.

---

## Files, disks, tapes and cartridges

### Finding a file

Every item that opens a file shows a list. ENTER chooses, **right** enters a folder, **left** goes back to the one above.

- **Searching**: type the first letters of the name (for example `dra`) and only the files that begin that way are left. If there are none, the search is done again inside the names. The question mark stands for any one letter, the asterisk for as many as you like: `*lair` finds the names that contain “lair”. **BACKSPACE** deletes the last letter you typed.
- **Looking inside**: **right** on an image (D64, NIB, T64, TAP...) shows the programs it contains, and ENTER on one of them starts it (not in Plus4Emu). ENTER or **right** on a text file shows it, up to 8 KB or 256 lines.
- **Renaming and deleting**: **F2** renames, **F8** or **DELETE** deletes after a confirmation; a folder is deleted with everything inside it. The files that the machine is using and the boot files of the Raspberry cannot be touched. A file on the NAS that another computer has open stays as it is, and the menu says so.
- **Copying and moving**: **CTRL + C** copies the file or the folder under the cursor, **CTRL + X** cuts it, **CTRL + V** pastes it into the folder you are in, on another volume too, for example from the NAS to the card. You can also copy from the [Internet volumes](#the-internet-volumes) and from inside a `.zip` or `.7z` archive; there you cannot cut, delete or rename. While it works, a box says which file it is and how far it has got; **ESC** stops it, and the files already finished stay. A file can be up to 4 GB, the largest a single file can be on the microSD card. On the C64 keyboard, **C=** takes the place of CTRL.
- **The properties**: **CTRL + P** opens a box with the full name of the file or folder, its size, when it was created and when it was changed. It works in all the lists, in the favourites and in the playlist too. With several files marked it shows how many there are and their total size; what is inside the folders is not counted. For a file on an Internet volume, size and dates are known only after you have copied it.
- **Several files together**: **CTRL + SPACE** marks the file under the cursor, or takes its mark off; **CTRL + A** marks them all; **CTRL + N** takes all the marks off. Copying, cutting and deleting then work on the marked files. The marks belong to the folder that is open.
- **If a name is already there** you choose what to do: **Skip** leaves that file out, **Rewrite** writes over it, **Skip All** and **Rewrite All** do the same with all the ones that follow, **Stop** ends there. If a file cannot be copied, the box offers **Skip**, **Skip All** and **Stop**.
- **A copy in the same folder**: if you paste a file, or a folder, where it already is, the **Make a copy** box asks for the name of the copy. The name is ready (`demo copy.prg`) and you change it as you like. With several marked files, **Make all the copies** copies them all with the suggested names.
- **The hidden files of a Mac** (`._name`) do not appear in the lists.
- **Changing volume**: the first line of the list opens the choice of the volume, the microSD card or one of the other sources in the table.

Two keys not to mix up: **BACKSPACE** takes a letter off the search, **DELETE** and **F8** delete **the file**. Only in the list of favourites and in the playlist do they remove the line, and the file stays.

| volume | what it is | in the paths |
|---|---|---|
| **SD** | the microSD card | `SD:` |
| **USB1**, **USB2**, **USB3** | the USB sticks | `USB:`, `USB2:`, `USB3:` |
| **FLP1**, **FLP2** | two USB floppy drives, with FAT disks written by a PC | `FLP1:`, `FLP2:` |
| **NAS** | your NAS, if it is set up ([The NAS](#the-nas)) | `NAS:` |
| the Internet archives | [The Internet volumes](#the-internet-volumes), read-only | one per site |

**.zip and .7z archives open like folders** on the card, on the USB sticks and on the NAS; not on the floppies. What a game saves to a disk inside an archive goes back into the archive; if that fails, the disk ends up in the `ARCHIVI-NON-SALVATI` folder. Inside an archive you cannot rename or delete. An archive larger than 64 MB, or a file larger than 32 MB, does not open; the same goes for encrypted archives and for those inside other archives. In a `.7z` the 32 MB limit applies to the whole group of files compressed together. In the Internet volumes `.zip` files open like folders too, but nothing is saved.

### The File Manager

**File Manager...**, in the main menu, shows all the files of the card, of the USB sticks and of the NAS, to put them in order without loading any. The Internet volumes are there too, to copy their files. ENTER goes into a folder; on a file it opens a box, and **F6** (on the C64 keyboard **SHIFT + F5**) opens it on a folder too.

| in the box | what it does |
|---|---|
| **View** | shows a text file |
| **Copy** and **Cut** | pick it up, to copy it or to move it |
| **Paste here** | puts here what you picked up |
| **Rename** and **Delete** | change its name, or delete it after a confirmation |
| **Mark** | marks it, to work on several files together; **Unmark** takes the mark off |
| **Properties** | the full name, the size and the dates, like **CTRL + P** |

At the top of the list there are **New folder...**, which makes a folder, and **Paste here**. The keys of [Finding a file](#finding-a-file) work too.

### Favourites

In a list of files **F4** adds the file under the cursor to the favourites, or removes it; a star on the right marks the ones that are there. **ALT + F**, or the item **Favourites...**, opens the list: ENTER starts the chosen one, **F4**, **F8** or **DELETE** remove it.

- **Sort A-Z** and **Sort Z-A** put the list in order. **SPACE** picks up a line, **up** and **down** move it, **SPACE** drops it.
- Each machine has its own list (the SuperCPU 64, the C64 DTV and the MAX Machine use the one of the C64), up to 200 files, in the file `favourites.txt` of its folder (the C64 DTV and the SuperCPU use that of the C64, Plus4Emu that of the Plus/4): you can also write it by hand, one path per line.

### Starting a program

**ALT + A**, or the item **Autostart Prg/Disk/Crt/Tape...**, starts the file you choose by itself. The name of the item gives the formats of the machine:

| machine | programs | disks | cartridges | tapes |
|---|---|---|---|---|
| C64, C64 Ultimate, C128, VIC-20, Plus/4 (VICE) | yes | yes | yes | yes |
| C64 and C128 with the SuperCPU on | yes | yes | yes | no |
| C64 DTV | yes | yes | no | no |
| Plus4Emu | yes | yes | yes | no |
| PET | yes | no | no | no |
| MEGA65 | yes | yes | only with **ALT + C** | no |
| C64 GS | no | no | only with **ALT + C** | no |

- **A `.sid` file**, on the C64 and on the C64 Ultimate, opens the [SID Player](#the-sid-player) and plays. There the item is called **Autostart Prg/Disk/Crt/Tape/Sid...**; it works from the favourites and from the web page too.
- **Autostart Warp** does the loading at full speed.
- **PRG loading** says how a `.prg` starts. **Via disk image**, the factory setting, puts it on a disk in unit 8. **Direct to RAM**, the factory setting of the C64 Ultimate, puts it straight into memory; this also happens by itself if unit 8 is off, or if on the DTV the program is larger than 64 KB.
- **The right joystick**: if the file name has **(J1)** or **(J2)**, for example `Giana Sisters (J2).d64`, the joystick goes to that port by itself. A hard reset puts the ports back as they were; with a cartridge the reset leaves them as they are, and they go back to how they were when you detach it.

The disk of **Via disk image** is a file in the root of the card, one per machine: `autostart-C64.d64`, `autostart-C128.d64`, `autostart-VIC20.d64`, `autostart-PLUS4.d64`, `autostart-PET.d64` and `autostart-C64DTV.d64`. It is made again at every start: you can delete it whenever you like.

**Warp Mode**, with **ALT + W**, makes the machine run as fast as it can: use it to skip long loading times.

### Disks

There are four units: **8**, **9**, **10** and **11**. Each one has a folder in the **Drives** menu, with **Attach Disk...** and **Detach Disk**. With the keys: **ALT + 8** and **ALT + 9** attach, with SHIFT they detach.

**The formats**: `.d64`, `.d67`, `.d71`, `.d80`, `.d81`, `.d82`, `.d1m`, `.d2m`, `.d4m`, `.g64`, `.g71`, `.p64`, `.x64`. Two more can be attached but not created here: `.g41`, another name for `.g64`, and `.dhd`, the CMD HD hard disk, which needs that drive model and its ROM. The `.nib` files, the low-level copies made by nibtools, are chosen like the others: BMC64-NG makes a `.g64` copy in the `nib-g64` folder and attaches that. What a game saves stays in the copy: attach the `.nib` again and it is there. To start again from the disk as it was, delete its copy from `nib-g64`.

**The models**: **Change Model...** chooses the drive of each unit, among those that the machine can have and whose ROM is in the `DRIVES` folder: 1541, 1541-II, 1570, 1571, 1571CR, 1581, the CMD FD-2000, FD-4000 and HD, the 1540 of the VIC-20, the 1551 of the Plus/4, the drives of the PET. **None** removes the drive, **Real drive** is a real drive ([Real drives](#real-drives)). **Change ROM...** changes the ROM of a model.

The drive has its own processor and its own program, like the real one (**True Drive Emulation**): fast loaders and copy protections need it. **Drive sound emulation**, in **Prefs** (on the C64 Ultimate in **C64 Ultimate Settings** > **Audio Mixer**), lets you hear the motor, the head, and the disk going in and out.

**An empty disk**: **Drives** > **Create empty Disk**, choose the format, then the folder and the name. BMC64-NG adds the extension. If the folder already has a disk with that name, `File already exists` appears and the disk stays as it is. When the disk is made, a box offers to attach it at once, with **Attach to Drive 8** and the other units, or **Not now**.

**A disk already attached at power-on**, in two ways:

- **Drives** > **Default disk**: **Disk image** chooses the image, **Drive** the unit. Save it with **Save settings**.
- **Drives** > **Keep disks at boot**: with **Yes** on a unit, **Save settings** remembers the disk attached at that moment, even from a USB stick.

If both apply to the same unit, the second one wins.

**When the card is written**: **Prefs** > **Flush disk writes**. With **On write**, the factory setting, what the game saves goes to the card shortly after the drive has finished. With **On detach** it goes there when you detach the disk: try it if a game stutters right after saving. **On write (log)** does the same as **On write** and writes it to `vice.log`. The **Flush Disks** function of the [hotkeys](#the-hotkeys) does it at once.

### A folder instead of the disk

With **IEC FileSystem** on, in the folder of the unit, the machine sees the folder chosen with **Select IEC Dir...** as a disk. It is there on the C64, C64 DTV, C128, VIC-20, Plus/4 and Plus4Emu; not on the PET.

- **It does**: `LOAD`, `SAVE`, the directory with `LOAD"$",8`. A subfolder opens with `OPEN 15,8,15,"CD:NAME":CLOSE 15`; in the same way, `CD` with the left arrow goes back up, `MD:NAME` makes a folder and `RD:NAME` removes it. A reset goes back to the folder chosen in the menu. On Plus4Emu `LOAD`, `SAVE` and the directory work, but of the folder you see only the `.prg`, `.p00`, `.r00`, `.s00` and `.u00` files, and there are no subfolders and no `CD`, `MD` and `RD` commands.
- **It does not**: anything that works inside the drive, because on that unit **True Drive Emulation** is off. Fast loaders and protected games want a real image.
- Names longer than 16 characters are shown shortened, as on a disk.

### DolphinDOS

The fastest way to load is **DolphinDOS**, with your own files, on a C64 with the 1541 or the 1541-II:

1. Copy the *DolphinDOS 3.0* Kernal to the `C64` folder and the drive ROM, *DolphinDOS 2.0 patched* (the one that says *with RAM at $6000*), to `DRIVES`. The file names are up to you.
2. **Drives** > **Drive 8** > **Change Model...**: 1541 or 1541-II.
3. **Machine** > **ROMs...** > **Load Kernal ROM...**: the Kernal.
4. **Drives** > **Change ROM...**, on the model you chose in step 2: the drive ROM.
5. **Drives** > **Drive 8** > **Options**: **True Drive Emulation** on, **Parallel Cable** set to **Standard**, **RAM 6000** on and the other RAMs off.
6. **Save settings**.

| a 140-block file from a 1541-II | C64 seconds |
|---|---|
| the Commodore Kernal and drive ROM | 89.6 |
| JiffyDOS, in the Kernal and in the drive | 15.3 |
| DolphinDOS, as above | 4.4 |

The seconds are those of the C64's own clock, so they are the same on every Raspberry. With the *3.0* drive ROM, or with **Parallel Cable** set to **Dolphin DOS**, the file still loads, but slowly.

### Real drives

A **XUM1541** adapter on USB connects a real 1541, 1571 or 1581, or a Pi1541, to the Raspberry. It works on the C64, C64 DTV, C128, VIC-20 and Plus/4 with VICE; the PET and Plus4Emu do not use it. On the MEGA65 it is the external drive: [A real 1581](#a-real-1581). BMC64-NG is tested with a ZoomFloppy; a XUM1541 made with an Arduino Pro Micro works too, and takes about ten seconds to be found after a power-on.

> **Where to find one.** Papaxx, one of the BMC64-NG testers, builds one that has been tested with BMC64-NG: [listing on Subito.it](https://www.subito.it/informatica/cavo-adattatore-xum1541-pc-usb-per-commodore-64-milano-229598311.htm) (Milan). The link is here at their request: it is not a product of this project and carries no warranty from us. The hardware and the firmware of the XUM1541 are open (OpenCBM project).

1. Switch the drive on and connect the adapter.
2. **ALT + 7** puts the real drive on unit 8, **ALT + SHIFT + 7** on unit 9. From the menu, for any unit: **Drives** > **Drive 8** > **Change Model...** > **Real drive**. The drive ROMs are not needed.
3. **Drives** > **Drive on XUM1541** says what is on the cable. It applies to all the machines and saves itself:

| choice | when |
|---|---|
| **Pi1541** (factory setting) | a Pi1541: resets do not touch the cable, so the image stays mounted |
| **Commodore** | one or more real drives: the drive receives the reset, as from a real Commodore |
| **Pi1541 + Commodore** | both on the same cable, with different numbers |

The other items are in the **Drives** menu too:

- **Directory of Drive on XUM1541** reads the directory from the sectors of the disk: it also shows the names that stop the **LIST** of BASIC.
- **Reset Drive on XUM1541** gets the adapter back on its feet and restarts the drives, and says how it went for each of them. If a drive does not answer, switch it off and on again.
- **Real Drive: Try the fast loader** measures the BMC64-NG fast loader.
- **Real Drive Fast Loading**, on from the factory, is the fast loader. It works with a 1541, a 1570, a 1571 or a 1581, alone on the cable. With another drive switched on, **FAST OFF: DRIVE 9 ON BUS TOO** appears and the file loads at normal speed.
- **Fast Loader Pause** adds a pause between one block and the next of the fast loader: the factory setting is **0 (1541)**, and it can be set to 1, 2 or 5 ms.
- **Real Drive Log**, off from the factory, writes what happens on the cable of the real drive to the `XUM.LOG` file on the card.

**Limits.** Games that bring their own loader into the drive cannot work through the adapter, which does not have the wires they use: the game stops, with **FAST STOP** if the fast loader was still reading the file, and a reset puts everything right. At power-on the XUM is waited for up to 12 seconds, 3 on the Pi 3; if it is not there, **NO XUM FOUND** appears and the drive stays the one it was. An XUM built on a Pro Micro is ready after about ten seconds: on the Pi 3 press **ALT + 7** when it is on. If the drive is switched off, the machine answers DEVICE NOT PRESENT; when you switch it on, the first LOAD finds it.

### Tapes

**ALT + T**, or **Tape** > **Attach tape image...**, attaches a `.tap` or `.t64` tape; **ALT + SHIFT + T** detaches it. A `.tap` is a real tape, and you control it like the recorder: with ALT and the arrows ([The tape](#the-tape)) or from **Tape** > **Datasette controls (.tap)...** A `.t64` is a container of programs without the tape: it loads, and the controls are not needed. The tape counter is in the status bar. What you record goes to the file when the motor stops; if it cannot be written, the bar says **TAPE NOT WRITTEN**. **Tape** > **Create empty Tape...** makes an empty tape, and a box offers to attach it at once.

**Prefs** > **Tape sound emulation** lets you hear the tape loading (on the C64 Ultimate it is in **C64 Ultimate Settings** > **Audio Mixer**; Plus4Emu does not have it).

### The printer

**Printer** > **Printer (device 4)** turns on a printer at device 4, on every machine except Plus4Emu, the MEGA65 and the MAX Machine. What the computer prints arrives by itself in the `prints` folder of the card, a couple of seconds after the last line. You fetch it with **SD Card Sharing**, from the browser or from the card.

| entry | what it does |
|---|---|
| **Printer (device 4)** | the printer on or off; it is off from the factory |
| **Model** | **Text file** writes the text to `print.txt`, after what is already there. The real models, such as **Commodore MPS-803** and **Star NL-10**, print graphics too and make one picture for each page: `print000.bmp`, `print001.bmp` and so on. **Raw data file** keeps the bytes as they arrive in `print.prn`: it is for the programs that print in PostScript. On the PET the real models are **Commodore 2022**, **4023** and **8023** |
| **File name** | the name of the files; `print` from the factory. It can begin with a folder, for example `geos/a`: if it is not there, it is made |
| **Finish the page** | ends the page: the next print starts a new one |

The real models need their characters: copy the `PRINTER` folder from the `data` folder of VICE to the card. If the file is missing, the menu says which one. **Text file** and **Raw data file** need nothing.

From BASIC you print like this: `OPEN 4,4 : PRINT#4,"HELLO" : CLOSE 4`. In GEOS choose the driver of the same printer, for example MPS-803 or Star NL-10: every page becomes one picture. **Save settings** leaves the printer on at the next start too.

### Cartridges

**ALT + C** inserts a `.crt` or `.bin` cartridge, **ALT + SHIFT + C** detaches it. On the Plus/4, with both emulators, ROMs without a header are fine too, `.bin` and `.rom` of 4, 8, 16 and 32 KB, and they start from the Autostart as well. In the menu it is the **Cartridge** folder. The Autostart of a disk, a tape or a program detaches the cartridge that is in. The PET and the C64 DTV have no cartridge port.

- **Finding it again at power-on**: on the C64 and the C128, **Cartridge** > **Set current cart default** saves the present situation, with or without a cartridge. It saves itself.
- **EasyFlash**: what the game writes goes back to its `.crt` by itself, when you detach the cartridge, power off or change machine; **Cartridge** > **Save EasyFlash Now** does it at once. With **EasyFlash Write CRT** off the file is never touched by itself. With **EasyFlash Optimize CRT** on, the saved file leaves out the empty blocks. On the C64 Ultimate the 2 and 4 MB EasyFlash cartridges work too: there the game can save only in the first MB.
- **GMod2, MegaByter and TwoMegaByter**: what the game saves is next to the `.crt`, in a file `.eep` or `.fla`, and the `.crt` stays as it is. On the C64 Ultimate the 2 MB TwoMegaByter is read only, as on the real one.
- **The cartridges of the VIC-20**: Final Expansion, UltiMem and Vic Flash Plugin save in their own file; the Mega-Cart in a `.nvr` file next to it.
- **Magic Desk Plus**: the memory of the cartridge stays in two files next to the `.crt`, `.srm` and `.eep`. **Save Magic Desk Plus Now** and **Auto-save Magic Desk Plus**, in the same folder, decide when.

**To save, the cartridge must be in a place that can be written**: the card, a USB stick, the NAS. From an Internet volume the game starts, but it does not save, and a notice says so: to save, copy the `.crt` to the card.

### The REU

The REU is the memory expansion of the C64 and the C128. **ALT + E** turns it on and off. Choose the size in **Ram Expansion Unit (REU)** > **Memory Size** (on the C64 Ultimate **REU** > **Size**): 128, 256 or 512 KB, 1, 2, 4, 8 or 16 MB. **ALT + SHIFT + E** switches between the two most used ones, 512 KB and 16 MB. The new size applies from the reset, and the bar reminds you with **RESET TO USE**.

- **The .reu images** of games and demos go in the `reu` folder: **ALT + 0** (zero) loads one, with a bar that moves on and at the end how many bytes went in; **ALT + SHIFT + 0** detaches it.
- **Games with several .reu files**, like Dragon's Lair FMV, load them by themselves on the C64. When you start a `.prg` with two or more `.reu` files next to it, the REU turns on, as big as the largest one, and so does the **Command Interface** of the Ultimate-II+ cartridge: the game goes from one file to the next without asking you anything. If **Ram Expansion Unit (REU)** > **Command Interface** is set to **Off** instead of **Auto**, you attach the files by hand with **ALT + 0**.
- **A single `.reu` next to the program** loads when you start the `.prg`: the one with the same name or, if the folder has only one `.prg` and only one `.reu`, that one.
- **Auto-save image**, in the **Ram Image (optional)** folder, rewrites the file with what the REU holds when you power off, restart or change machine. For games leave it off, as it is from the factory. **Save image now** and **Save image as...** do it by hand.
- **Together with a cartridge**: the REU stays on with the cartridges that do not use its addresses (`$DF00`-`$DFFF`), such as Magic Desk, Ocean and GMod2, and with the SuperCPU. With the others, such as Action Replay and Final Cartridge, only one stays attached, the last one you chose.

### Snapshots

In the **Snapshots** folder of the menu, **Save Snapshot...** saves the state of the machine, including memory, chips, ROMs and attached disks, and **Load Snapshot...** takes it up again from there. The files are in the folder of the machine inside `snapshots`.

- All the machines have them, the DTV and Plus4Emu too, except the PET and the MEGA65. They do not work with the SuperCPU on.
- A C128 snapshot holds both screens, the 40-column one and the 80-column one.
- **The disk and the tape**: if the attached one is the same as that of the snapshot it stays attached, and what the program saves afterwards goes to its file. If it is different it is detached, and the drive works on the one of the snapshot, which has no file: at the first write the bar says **DISK 8 IS NOT SAVED (SNAPSHOT)**.
- **PAL and NTSC** (not in Plus4Emu): a snapshot saved in PAL with **True Drive Emulation** on wants the machine in PAL, and one saved in NTSC wants it in NTSC. If they do not match it does not load, and the menu says what to press.
- A real drive on the XUM1541 is not part of the snapshot: its disk and its head stay where they are.
- They are made for programs: in the SID Player and in the Radio SID they do not take up the playlist or the station.

---

## Video

The items in this chapter are in the **Video** menu; only the screenshots are in **Prefs** > **Screenshots**. On the C128, those that concern the picture are split into the **VICII** and **VDC** folders, one per screen.

### Resolution and HDMI port

- **HDMI Resolution** switches between **720p** and **1080p** for the machine that is running, after a restart. The item is not there with composite, with VGA and with the **576p** and **480p** modes.
- **Main HDMI Output** (Pi 4 and Pi 5) chooses which of the two ports carries the main screen, and with it the HDMI sound. If there is no monitor on that port at power-on, the screen goes to the other one.
- A 4K television connects to either of the two ports.

### PAL and NTSC without a restart

**System Mode**, the first item of the **Video** menu, goes from **PAL 50 Hz** to **NTSC 60 Hz** and back while the machine is on. **ALT + H** does the same from the keyboard, except on the C64 GS, where there is only the menu item. The MAX Machine is NTSC only and has neither the item nor the key.

| machine | what happens |
|---|---|
| C64 and C64 GS in **Cycle Exact**, C64 Ultimate, Plus/4 with VICE and with Plus4Emu, MEGA65 | the program stays in memory and carries on |
| C64 and C64 GS in **Standard** (always, on the Pi 3), C128, SuperCPU, C64 DTV, VIC-20 | the machine restarts, and the program in memory is lost |
| PET from the 4016 up | it changes the editor ROM, at 50 or 60 Hz: the machine restarts, and the program in memory is lost |
| SID Player | the tune goes on; the **H** key is enough, without ALT: [50 and 60 Hz](#50-and-60-hz) |
| PET 2001 and 3000 series, Radio SID | nothing: **ALT + H** does not work |

**The screen** follows the machine on HDMI and with VGA, on the Pi 4 and on the Pi 5, and on the composite output of the Pi 4 B. In the other cases (the Pi 3, two monitors on the C128) it stays as it is until the next start, and the picture adapts. From the real frequency you go to the real frequency, for example from 50.125 to 59.826 Hz; from exactly 50 Hz you go to exactly 60.

**When the change stays.** You see the new standard at once. Where the screen does not follow the machine (the Pi 3, two monitors on the C128) there is nothing to confirm: the choice is written to the card at once, and with **Safety timer (15s)** on the 15-second test takes place the next time you switch on. Where the screen follows the machine, it is written to the card only when you confirm it:

| if | what happens |
|---|---|
| **Safety timer (15s)** is on, and you press a key within 15 seconds | the change stays, at the next power-ons too: **SYSTEM MODE SAVED** |
| **Safety timer (15s)** is on, and you press nothing | the machine goes back to the previous standard by itself, without a restart; nothing has changed on the card |
| **Safety timer (15s)** is off | the change stays at once |
| **SYSTEM MODE UNTIL RESTART** appears | **Switch** does not have the same machine with the other standard: the change lasts until you power off |

### The true frame rate

A PAL C64 does not make 50 frames a second: it makes 50.125. In the **(Real frequency)** folders of **Switch** the screen and the machine run at the pace of the real one, and the programs that measure the speed give the right values. The number is in the name of the folder:

| machine | PAL | NTSC |
|---|---|---|
| C64, C128, SuperCPU, C64 DTV, C64 Ultimate, SID Player, Radio SID | 50.125 | 59.826 |
| VIC-20 | 50.036 | 60.285 |
| Plus/4 | 49.861 | 59.923 |
| PET | 49.875 | 60.060 |
| MEGA65 | 50.080 | 59.826 |

The folders **PAL 50 Hz (Safety frequency)** and **NTSC 60 Hz (Safety frequency)** are the fallback: the screen runs at exactly 50 or 60 Hz, which every television locks on to, and the machine follows it. The PAL C64 runs slower by a quarter of one percent.

- **Not every screen locks on to the real frequency.** If yours stays black, after 15 seconds the previous mode comes back: choose the same resolution in the **(Safety frequency)** folder.
- **576p HDMI** and **480p HDMI** are for a tube television connected to HDMI.
- **With composite video** every machine has the frequency of its folder, for example 50.125 Hz for the C64 in PAL and 59.826 in NTSC. The signal for the television comes from the Raspberry: about 50.08 Hz in PAL and 60.05 in NTSC.

### The picture

- **Aspect 4:3** and **Aspect 16:9** choose the proportions; **ALT + \\** goes from one to the other. They are not there with composite: the television sets the proportions.
- **H Center**, **V Center**, **H Border (px)**, **V Border (px)**, **H Stretch Factor** and **V Stretch Factor** move, crop and stretch the picture. **Next H Integer Scale** and **Next V Integer Scale** enlarge it by a whole number of times, so that the pixels are all the same.
- **Color Adjustments...** sets brightness, contrast, gamma, tint and saturation. **Color Palette** changes the colour palette.

**Scaling Interpolation** says how the picture is enlarged:

| choice | effect |
|---|---|
| **On** (factory setting) | soft |
| **Low** | sharp, with the steps slightly smoothed |
| **Off** | hard-edged pixels |

On the Pi 3 **Low** and **On** do the same thing. With the **CRT Shader** on, the shader draws the picture, and **Low** counts as **On**: to use it, turn the shader off.

**Pixel Filter** rounds the steps of the diagonals before enlarging: **Scale2x** without mixing the colours, **HQ2X** by blending them. The factory setting is **Off**, because the real Commodore does not do it. With the filter on, the **CRT Shader** does not work; the filter has no effect with composite. On the Pi 4 it works for all the machines, and on the Pi 3 too, except for the 80 columns of the C128 at 720p and with the VGA modes. On the Pi 5 it works for the C64, the Plus/4 and the 40-column screen of the C128: pictures wider than 384 pixels, such as the 80 columns, stay as they are.

### The CRT effect

**CRT Shader** (Pi 4 and Pi 5, not on the PET) imitates a tube television: scanlines, phosphor mask, bloom, curvature and more. Turn it on with **Enable CRT Shader?**. Each effect has its own folder, for example **Scanlines**, **Phosphor Mask**, **Bloom** and **Geometry**. The more effects you turn on, the harder the GPU works: when it cannot keep up, the shader draws a smaller picture and enlarges it, and it looks a little softer. If the speed drops below 100%, turn some effects off.

- **Preset** chooses a ready-made setting: **Default**, **All on**, **Faint scanlines** (almost invisible scanlines) and **No scanlines** (a clean picture).
- **Save as preset...** saves your own in a file of the `crt` folder. If you choose another preset with unsaved changes, the menu asks what to do with them. The preset files end in `.crt` like cartridges, but they are not cartridges.
- **ALT + SHIFT + +** and **ALT + SHIFT + −** raise and lower the scanlines. If the shader is off, only **ALT + SHIFT + +** turns it on.

On the Pi 3, instead of the shader, there is **Scanlines**: **Off**, or from 10% to 100% in steps of 10%. The item is not there with composite.

### The two screens of the C128

**Active Display** chooses what you see:

| choice | what it shows |
|---|---|
| **VICII** | the 40 columns |
| **VDC** | the 80 columns |
| **Side-By-Side** | the two screens side by side |
| **PIP** | one inside the other; **PIP Location** and **Swap PIP** move it and swap them |
| **Dual HDMI** | one per monitor, on the two HDMI ports (Pi 4 and Pi 5) |

**ALT + PRINT SCREEN** goes from 40 to 80 columns, like the button on the monitors of the time. With **Dual HDMI** you already see both, and the key says so with **BOTH SCREENS ARE ON**. For **Dual HDMI**, first set **Second Display Present** to **On**. If **DUAL HDMI: ENTER TO REBOOT** appears, the second monitor was not there at power-on: ENTER restarts.

### Composite video

On the Pi 3 and on the Pi 4 B the picture also comes out of the 3.5 mm jack, with a 4-pole AV cable, for tube televisions. In **Switch** each machine has **576p Composite** in the PAL **(Real frequency)** folder and **480p Composite** in the NTSC **(Real frequency)** one. These are the names in the menu: the signal that comes out is that of the Commodores, non-interlaced, with 288 lines in PAL and 240 in NTSC. The picture settings of composite are separate from those of HDMI, and there is one set for PAL and one for NTSC. The shader is not there with composite.

**On the Pi 4 B, HDMI and composite are never on together**, and at power-on the connected screen decides:

- if there is no HDMI television, composite comes out (not by itself, though, with **VGA Monitor On** set to **HDMI 0** or **HDMI 1**);
- if there is an HDMI television switched on, HDMI comes out, **even if you had chosen composite in Switch**. To use composite, unplug the HDMI cable.

On the Pi 3 the firmware chooses: HDMI if there is a television, otherwise composite.

### VGA monitors

With an HDMI to VGA converter a PC monitor works too. In **Switch** choose **768p VGA** (1024x768). The monitor has to lock on to the horizontal frequency: about **40 kHz at 50 Hz** and about **48 kHz at 60 Hz**. One that only reaches 31 kHz cannot.

If you have an HDMI monitor on one port and a VGA one on the other, **Video** > **VGA Monitor On** says which port the VGA is on: **None**, **HDMI 0** or **HDMI 1**. From there the VGA items of **Switch** go to the VGA monitor and the others to HDMI.

### Screenshots

**SUPER + PRINT SCREEN**, or **Prefs** > **Screenshots** > **Take screenshot**, saves a screenshot in the `screenshots` folder: `bmc64ng-0001.png` and onwards. The number is the one after the highest that is already there; when the four digits run out, it goes on with `bmc64ng-10000.png`. The options are in the same folder of the menu:

| item | choices |
|---|---|
| **Capture point** | **Emulator**, the screen of the Commodore as it is; **Scaled**, enlarged; **CRT**, the factory setting, with the shader; **Screen**, what reaches the monitor |
| **Size** | **Original (HDMI limit)**, or a width in pixels: 320, 640, 800, 1024, 1280, 1600, 1920, 2560 or 3840, up to that of the screen |
| **Format** | **PNG** or **PPM** |

With the shader off, and with composite, **CRT** is the same as **Scaled**. The **Pixel Filter** is in all of them except **Emulator**.

---

## Sound

### Output and volume

**Sound** > **Audio out** chooses where the sound comes out:

| choice | where it comes out |
|---|---|
| **Auto**, **HDMI** | HDMI; with composite video, the jack |
| **Jack** (Pi 3 and Pi 4 B) | the 3.5 mm jack |
| **USB DAC** | the USB DAC. While there is none, HDMI |

The DAC is used only with **USB DAC**: with the other choices it stays silent even if it is connected. You can also connect it while the machine is on: the sound moves to it by itself, and goes back to HDMI when you unplug it. DACs with 16, 24 or 32 bits, mono, stereo and with more channels all work, even if they have a microphone: BMC64-NG chooses the format. The Bluetooth of the Raspberry is not used; for Bluetooth headphones use a USB transmitter that shows up as a sound card, with **USB DAC**.

**ALT + +** and **ALT + −** set the volume, **ALT + M** mutes it. 100% is the sound as it is, without amplification.

### The SID

| item of the **Sound** menu | what it chooses |
|---|---|
| **SID Model** | **6581**, the chip of the first C64s, **8580** or **8580 + Digi Boost**, which lets you hear sampled sounds; the C64 DTV also has **DTV SID** |
| **SID Engine** | **ReSid**, the factory setting, or **ReSIDfp**, more faithful; the C64 DTV has only **ReSid** |
| **SID Filter** | turns on the filter of the chip |
| **SID Resampling** | the quality of the conversion of reSID: **Resampling**, the factory setting, and **Fast Resampling** are the most faithful; **Interpolation** and **Fast** cost the Raspberry less |
| **Number of SIDs** | how many SIDs the machine has, from 1 to 10. It is there on the C64, the C128 and the SuperCPU, not on the C64 Ultimate; the same goes for **SID2**, **SID 3 to SID 10** and **SFX** |
| **SID2 Address**, **SID2 Model** | the address and the model of the second SID; those of the others are in the **SID 3 to SID 10** folder. The address goes from `$D400` to `$D7E0` and from `$DE00` to `$DFE0`, in steps of `$20`; choose the one the program looks for, often `$D420` or `$D500` |
| **Channels** | **Stereo**, each SID on its own side, or **Mono** |
| **SID Player Reverb** | the reverb of the SID Player and of the SID stations of the radio: **Off**, the factory setting, **Min**, **Mid** or **Max**. It is there on the C64 and the C64 Ultimate; while it is on the sound is in stereo. Programs and games sound as always |
| **SFX Sound Expander** | the Commodore cartridge with FM sound, for the programs that use it; **SFX FM Chip** chooses its chip, YM3526 or YM3812 |

When you change engine, model or quality the sound stops for a few seconds, the time it takes to rebuild the filters: the status bar says **SID: WAIT UP TO 20S**. In the SID Player the notice is in the bottom line.

**reSID Filter Settings** adjusts the filter of the reSID engine, for the 6581 and for the 8580. You hear the changes when you close the menu.

| item | range | factory setting | when it matters |
|---|---|---|---|
| **Passband %** | from 0 to 90 | 90 | with **Resampling** and **Fast Resampling** |
| **Gain %** | from 90 to 100 | 97 | with **Resampling** and **Fast Resampling** |
| **Filter Bias (mV)** | from -5000 to 5000 | 500 for the 6581, 0 for the 8580 | with every **SID Resampling** |

With the reSIDfp engine these three items do not matter. It has its own, in **reSIDfp Settings**:

- **Combined Waveforms**: **Weak**, **Average** or **Strong**, the strength of the combined waveforms.
- **Background Noise**: the background hiss of real C64s, from **OFF** to 200%. The factory setting is 100%, the level chosen by the authors.
- **Composer Profile...**, for the 6581: the filter of the chip that a musician wrote on. The list has 58 of them (Rob Hubbard, Martin Galway, Jeroen Tel, Ben Daglish...). **None** puts the factory values back.
- **Filter Curve**, **Filter Range** and **Old Caps (2200pF)**, for those who want to adjust by hand. The last one gives the filter the 2200 pF capacitors of the oldest C64 main board, ASSY 326298.

### The SID Card

The VIC-20, the Plus/4 with VICE and the PET have no SID: as in those days, you add it with a cartridge. Turn it on with **Sound** > **SID Card**, off from the factory, and its sound mixes with that of the machine.

| machine | **SID Card Address** |
|---|---|
| VIC-20 | `$9800` or `$9C00` |
| Plus/4 (VICE) | `$FD40` or `$FE80` |
| PET | `$8F00` or `$E900` |

The other items are like those of the SID of the C64: **SID Card Model**, **SID Card Filter**, **SID Card Engine** and **SID Card Resampling**. **Channels** set to **Stereo** puts the machine on the left and the SID on the right. On the VIC-20 **SID Card Clock** chooses between the clock of the VIC-20 and that of the C64.

### The sounds of the drive and of the tape recorder

**Prefs** > **Drive sound emulation** and **Tape sound emulation** turn them on, each with its own volume. They are not in Plus4Emu; the C64 DTV, the SuperCPU and the MEGA65, which have no tape recorder, only have the drive one. On the C64 Ultimate the volumes are in **C64 Ultimate Settings** > **Audio Mixer**.

---

## The SID Player

The player plays `.sid` files, including those written for several SIDs, up to ten. From the Pi 4 on the music runs on a Cycle Exact C64, on the Pi 3 on a Standard one. There are two ways to get to the player:

- **ALT + S** from a C64, or **SID Player** > **Load .SID file...**: it opens the list of the `sids` folder. **ALT + SHIFT + S** stops the music and goes back to the C64.
- **Machine** > **Switch** > **SID Player**: the Raspberry becomes a music player, and stays one at the next power-ons too. From the list of files **ESC** goes to the main menu. Go back to the C64 with an item of the **C64** folder of **Switch**. It has its own settings, separate from those of the C64.

**File and tune** are two different things: a `.sid` file can hold several tunes (games usually have a few). In this guide the **file** is the `.sid`, a **tune** is one of the pieces inside it.

### Playing

| keys | what they do |
|---|---|
| **left** and **right** | the previous file and the next file, of the playlist or of the folder |
| **Z** and **X**, or **ALT + left** and **ALT + right** | the previous tune and the next tune, in the same file |
| **,** (comma) and **.** (full stop) | 10 seconds back and 10 forward in the tune, in pause too; pressed several times they add up |
| **J** and **K** | slow the tune down and speed it up, 10% at a time, from 50 to 200%, with the notes always at the same pitch. At the bottom right you read, for example, **110%**; the speed you choose lasts until you leave the player |
| **B** | the reverb, one step each time: **MIN**, **MID**, **MAX** and **OFF** again. While it is on there is **REV** at the bottom right. It is the same choice as **Sound** > **SID Player Reverb** |
| **up** and **down**, or **ALT + +** and **ALT + −** | the volume |
| **P** | pause, and again to resume |
| **M** | mute |
| **R** | a random file |
| **S** | opens the list of the files, to choose another one; **ESC** goes back to the tune |
| **E** | switches between reSID and reSIDfp; on the C64 Ultimate there is the UltiSID too |
| **F** | changes the filter of the UltiSID, on the C64 Ultimate only and while the UltiSID is playing |
| **V** | shows and hides the VU meters |
| **T** | shows and hides the time |
| **N** | shows and hides the name of the tune |
| **I** | puts the name of the instrument below the voices; press it again for the model of the SID: [The names of the instruments](#the-names-of-the-instruments) |
| **C** | switches between **Stereo** and **Mono**, the same choice as **Sound** > **Channels** |
| **H** | switches between 50 and 60 Hz while the tune plays: [50 and 60 Hz](#50-and-60-hz) |
| **A** | pauses the music and shows all the keys; **A** or **ESC** goes back to the music, from where it was. The first time the player appears after power-on, the text **A: KEYS** at the bottom is a reminder for 20 seconds |
| **Q**, twice within 3 seconds | stops the music and leaves the player, like **ALT + SHIFT + S**; in the player chosen with **Machine** > **Switch** it opens the list of the files again instead |

**V**, **T**, **N** and **I** are in the menu too, in the **SID Player** folder: **Show VU meters**, **Show tune time**, **Show tune info** and **Show instrument names**. With **Save settings** the player starts the way you left it.

**The time** goes back to 00:00 when the tune starts over, and to the right point when it resumes from the middle. In a few tunes the repeat cannot be recognised, and the time goes on.

When you change file, tune or engine, **up to 20 seconds** can pass before the music starts again: at the bottom you see, for example, **NEXT FILE: WAIT UP TO 20S**. **Preload next/prev file** and **Preload whole folder**, in the **SID Player** folder, read the nearby network files and the whole folder in advance, so that a change does not wait for them to be read, and are on from the factory. The other combinations with ALT are in [The same combination in three places](#the-same-combination-in-three-places).

With the **joystick**: right and left change file, Fire + right and left change tune, up and down set the volume, Fire alone pauses.

**With the C64 keyboard**, which has two CRSR keys instead of four arrows:

| keys | what they do |
|---|---|
| **CRSR right** | the next file |
| **SHIFT + CRSR right** | the previous file |
| **X**, or **C= + CRSR right** | the next tune |
| **Z**, or **C= + SHIFT + CRSR right** | the previous tune |
| **CRSR down** | turns the volume down |
| **SHIFT + CRSR down** | turns the volume up |

### 50 and 60 Hz

At the top right the player shows the pace of the tune, for example **PAL 50Hz** or **NTSC 60Hz**. A tune that states its standard always keeps that pace, whatever the screen; one that does not follows the machine, and at 60 Hz it runs one fifth faster; if the top right says **CIA**, the tune sets its own pace, and at 60 Hz it changes very little.

**H** takes the screen and the C64 from 50 to 60 Hz, and **H** again takes them back. With the screen at the same Hz as the tune the bars move more smoothly. The change lasts until you turn the board off: at the next start you are back to the entry chosen in **Switch**.

**On the Pi 3** the screen cannot change while the machine is on. The same happens on the Pi 4 and 5 when the screen cannot switch on the fly, for example with two monitors. There **H** chooses the Hz of the next start, and **60 HZ AT THE NEXT START** appears at the bottom; pressed again, it puts the previous choice back.

### Voices and sides

The VU meters have one bar for each voice; below are the number of the SID, its model and the side it comes out of, for example **1 8580 L**. If the tune has several SIDs and they are all the same model, the model is written only once, in the middle.

| keys | what they do |
|---|---|
| from **1** to **9**, and **0** | turn a whole SID off and on again; 0 is the tenth |
| **L** | changes what the numbers do: the side the SID comes out of, then the single voices (in tunes for up to four SIDs), then off and on again. The line at the bottom says which, and below the bars what the numbers change turns yellow |
| **CTRL** or **C=** and a number | moves that SID: to the left (**L**), to the centre (**C**), to the right (**R**) |
| **SHIFT** and a number | turns a voice off and on again, in tunes for up to four SIDs: 1-3 belong to the first SID, 4-6 to the second, 7-9 to the third, **0**, **−** and **+** to the fourth |
| **F1**...**F10** | move a SID, like **CTRL** and a number |

The keys are the same with every tune. **CTRL** and **C=** are those of the C64: on the PC keyboard **TAB** and the left **CTRL**; with **Maxi Positional** they are the left **CTRL** and **SUPER**.

Mind **F4**: in the player it moves the fourth SID, in the lists of files it adds the `.sid` to the [playlist](#the-playlist).

With tunes for more than four SIDs the bars are narrower: three for each SID, up to 30. There the single voices cannot be turned off. On the C64 keyboard F2, F4, F6 and F8 are made with SHIFT.

The sides you change last as long as you stay in the player. With tunes for nine and ten SIDs the sides written in the file are used, if the file puts some SIDs on the left and some on the right; in all other cases the sides at the start are these:

| SIDs in the tune | on the left | in the centre | on the right |
|---|---|---|---|
| 1 | none | 1 | none |
| 2 | 1 | none | 2 |
| 3 | 1 | 2 | 3 |
| 4 | 1, 2 | none | 3, 4 |
| 5 | 1, 3 | 5 | 2, 4 |
| 6 | 1, 3, 5 | none | 2, 4, 6 |
| 7 | 1, 3, 5 | 7 | 2, 4, 6 |
| 8 | 1, 3, 5, 7 | none | 2, 4, 6, 8 |
| 9 | 1, 3, 5, 7 | 9 | 2, 4, 6, 8 |
| 10 | 1, 3, 5, 7, 9 | none | 2, 4, 6, 8, 10 |

At the bottom right the player always shows **STEREO** or **MONO**. In mono there are no sides: all the SIDs come out of both speakers. On the C64 Ultimate, with **SID Player Autoconfig** set to **Disabled**, the sides are decided by the **Audio Mixer**: the keys of the sides do not move them, and **SIDES: SEE AUDIO MIXER** appears.

Some tunes also use an FM chip: the SFX Sound Expander turns itself on while they play.

Each SID plays with the model written in the file, 6581 or 8580. Where the file does not say, the first SID uses **SID Model** and the others use the model of the first. Tunes for more than four SIDs play with the engine chosen in the **Sound** menu; on the Pi 3 they start with reSID in **Fast** mode, and **E** switches to reSIDfp. On the C64 Ultimate they start with the UltiSID ([The SIDs](#the-sids)).

### The names of the instruments

**I** puts below each voice the name of the instrument that is playing, in four letters. A `.sid` file does not say which instruments it uses: BMC64-NG recognises them by how they sound, and sometimes it is wrong.

| names | what they are |
|---|---|
| **KICK**, **SNAR**, **HIHT**, **CYMB**, **TOM** | the drums: kick, snare, hi-hat, cymbal, tom |
| **BASS** | the bass |
| **PIAN**, **EPIA**, **HRPS**, **ORGA** | piano, electric piano, harpsichord, organ |
| **GUIT**, **BANJ**, **PIZZ** | guitar, banjo, plucked strings |
| **VIOL**, **CELL**, **PAD** | violin, cello, slow strings |
| **TRUM**, **HORN**, **BRAS**, **SAXO** | trumpet, horn, brass, saxophone |
| **FLUT**, **WHIS**, **OBOE**, **CLAR**, **HARM** | flute, whistle, oboe, clarinet, harmonica |
| **BELL**, **GONG**, **XYLO**, **MARI**, **VIBR** | bell, gong, xylophone, marimba, vibraphone |
| **LEAD**, **SYNC**, **CHRD**, **WIND** | synthesizer, sharp synthesizer, chord, wind |

**You can correct the names.** The instruments of the tunes you listen to with the names on go in the file `instruments.txt`, in the root of the card, one per line:

```text
3F0A12C9 09A1-8141 PIAN?
```

The first group is the `.sid` file, the second the sound, then comes the name; the question mark says that it is a guess. Write the right name, four letters at most, and take the question mark off: from then on yours is used, for the similar sounds of the other files too (not for bass sounds). With an asterisk in place of the first group it is used in all the tunes, bass sounds too, but only for that exact sound. New instruments are written when you change file, when you leave the player or when you open the menu; corrections are read when a file starts, or when you close the menu.

**If you know which instruments a tune has**, write one line for each SID, with an at sign before its number:

```text
3F0A12C9 @4 TRUM
3F0A12C9 @4 1:08 WHIS
3F0A12C9 @7.3 GUIT
```

The first gives the name to the fourth SID, the second changes it from 1:08 on, the third is only for the third voice of the seventh SID. They are used for all the tunes of the file, and win over the guessed names. The same lines can go in an `instruments.txt` next to the `.sid` files, in their folder: the player reads it when a file starts, from the card, the USB sticks and the NAS. If a line is in both files, the one in the root of the card is used.

### The playlist

In a list of `.sid` files **F4** adds the file under the cursor to the playlist, or removes it. **SID Player** > **Play list...** shows it: ENTER plays from that file on, and after the last one it starts again from the first. It is put in order like the [favourites](#favourites), holds up to 500 files and is in the file `playlist.txt` in the root of the card.

**How long a tune lasts** is written in the `.sid` file, if it is a version 5 file with the lengths; otherwise in the file `Songlengths.md5` of the High Voltage SID Collection, if it is in the `DOCUMENTS` folder of the collection or next to the `.sid` files. If it is missing, **Default tune length** applies, 3 minutes from the factory.

---

## The Radio SID

**Machine** > **Switch** > **Radio SID** turns the Raspberry into a radio for the music of the SID. It needs the network on ([The network](#the-network)). It stays that way at the next power-ons too; go back to the C64 from **Switch**.

### The keys of the radio

There are two kinds of station, and some keys change: the **MP3 stations** send music that is ready to play, the **SID stations** send `.sid` files that the SID of the Raspberry plays.

| keys | on the MP3 stations | on the SID stations |
|---|---|---|
| **left** and **right** | the previous and the next station | the same |
| **up** and **down**, or **ALT + +** and **ALT + −** | the volume | the same |
| **P** | pause, and again to resume | the same |
| **M** | mute | the same |
| **R** | a random station | the same |
| **S**, **L** or **ALT + S** | the list of the stations | the same |
| **ALT + C** | the list of the capitals, for the temperature | the same |
| **1** and **2** | turn the left and the right channel off and on again | turn the first two voices off and on again |
| from **3** to **9**, **0**, **−** and **+** | do not work | turn the other voices off and on again: three for each SID, up to the fourth |
| **ALT + 1**...**ALT + 9**, **ALT + 0** (the tenth) | do not work | turn a SID off and on again |
| **E** | does not work: **ENGINE: SID STATIONS ONLY** | switches between reSID and reSIDfp; on the C64 Ultimate there is the UltiSID too |
| **B** | does not work: **REVERB: SID STATIONS ONLY** | the reverb, as in the SID Player |
| **V** and **N** | show and hide the bars and the lines at the top | the same; **T** does so with the time of the tune |
| **I** | does not work: **SID STATIONS ONLY** | [the names of the instruments](#the-names-of-the-instruments) |
| **A** | pauses and shows all the keys; **A** or **ESC** goes back to the music | the same |

Here **ALT + left**, **ALT + right**, **,** and **.** say **NOT IN THE RADIO**; **Z**, **X**, **C**, **H** and **Q** do nothing.

With the joystick: right and left change station, up and down the volume, Fire pauses.

### The stations

BMC64-NG already has 24:

- **five SID radio stations**: The SID Station, DeepSID Infinity Radio, SLAY Radio, Nectarine Demoscene Radio, SceneSat Radio;
- **five that also play Amiga and console music**: CVGM.net, CGM UK DemoScene Radio, ModFM, Kaaosradio Chiptune, Radio PARALAX;
- **fourteen from the High Voltage SID Collection**: the games, the demos and twelve composers (Rob Hubbard, Martin Galway, Ben Daglish, David Whittaker, Chris Huelsbeck, Tim Follin, Jeroen Tel, Matt Gray, Jonathan Dunn, Reyn Ouwehand, Laxity, JCH).

DeepSID and the HVSC ones are SID stations: they pick a random tune of the collection. The other nine are MP3: the radio waits for six seconds of music before it starts, so that it can bridge the moments when the network slows down.

**Your own stations** go in `radio-sid.txt`, in the root of the card, one per line, up to **64**:

```text
Name of the station|http://address/of/the/radio
Moon|HVSC:/MUSICIANS/M/Moon/
```

After another vertical bar you can put a backup address. MP3 stations over HTTP work, those over HTTPS or in AAC do not. The second form plays a folder of the HVSC. Yours come after the others: with only one, the last is **STATION 25 OF 25**.

### The screen

At the top the station and the title, then the date, the time and the format: **MP3** with the quality in kbit per second, for example **MP3 256K**, or the standard of the C64, for example **PAL 50Hz**. The MP3 stations show six frequency bands per channel (100, 250, 630, 1,600, 5,000 and 20,000 Hz), the SID ones the voices of the chip and the time of the tune. At the bottom is the temperature of your city, if you have chosen it with **Weather city** ([Time and weather](#time-and-weather)).

---

## Joysticks, mouse and keyboards

### Joysticks and gamepads

The **Joyports** menu says what is on **Port 1** and on **Port 2**. **ALT + J** swaps the two ports. The VIC-20 has **Port 1** only; the PET has none, and its joysticks go on the user port.

| choice | what is on the port | machines |
|---|---|---|
| **USB Gamepad 1**...**4** | a USB gamepad | all |
| **GPIO Bank 1** and **2** | a joystick connected to the pins of the Raspberry. The type of wiring is chosen in the **GPIO** folder of the main menu, item **Config** | all |
| **CURS + SPACE**, **CURS + LCTRL** | the arrow keys of the keyboard; fire is SPACE or the left CTRL (C= on the C64 keyboard). The C64 keyboard has only two cursor keys: up is SHIFT + CRSR down, left is SHIFT + CRSR right | all |
| **NUMPAD 64825** | the numeric keypad: 8 up, 2 down, 4 left, 6 right, 5 fire | all |
| **NUMPAD 17930** | the numeric keypad: 9 up, 3 down, 7 left, 1 right, 0 fire. It is the layout of port 1 of the Keyrah | all |
| **Custom Keyset 1** and **2** | the keys you choose, with **Configure Keyset 1...** and **2...**, in the same menu; **PotX** and **PotY** are the second and third button (not in Plus4Emu or on the MEGA65) | all |
| **USB Mouse**, **USB Mouse (MicroMys)** | a mouse, not a joystick: [The mouse and the spinner](#the-mouse-and-the-spinner) | all except the C64 DTV, the PET and Plus4Emu; on **Port 1** and **Port 2** only |
| **USB Spinner (Paddle)** | the wheel as a paddle, not a joystick | C64, C128, VIC-20 and MEGA65 |

**The buttons of a gamepad**: **Configure USB Gamepad 1...** (and 2, 3, 4).

- **Mapping Mode** set to **Automatic** uses the right profile for the pads it knows (Xbox 360, M30, Nintendo Switch Pro) and a generic one for the others. XInput pads of other brands work too, and so do the receivers that present themselves as a Nintendo Switch Pro.
- With **Custom** you decide: **Assignments by Button...** gives a function to a button, **Assignments by Function...** a button to a function, **Clear a Button...** removes it. **Reset to Default Bindings** goes back to **Automatic**.
- Besides the joystick, a button can open the menu, attach disks and cartridges (on the MEGA65 cartridges only), take a screenshot, open **Machine Switch OSD** or **SID Player OSD**, restart or power off.
- **POT X** and **POT Y** are the second and third button of the joysticks that have them. The numbers that the game reads at rest and with the button pressed are set with **POT X Up Value** and **POT X Down Value**, and with the same two items of POT Y: 255 and 0 from the factory. **Hat+POTX/Y Paddles** uses the analogue sticks as paddles.

The choices are saved with **Save settings**.

The **8BitDo SN30 Pro** Bluetooth works with the **8BitDo USB Wireless Adapter 2**, with all its buttons. The receiver of the **8BitDo M30 2.4G** can show up as a Switch pad, with the wrong buttons: hold Home and down on the D-pad for 5 seconds, until the LEDs flash.

**Autofire** makes the port fire by itself while you hold the button: **Slow**, about 7 shots per second, or **Fast**, about 14. The PET, Plus4Emu and the MEGA65 do not have it.

**Joysticks on the user port** (C64, C64 DTV, C128, VIC-20, PET and Plus/4 with VICE): **Userport Joystick Adapter**, with **Enable** and **Adapter Type**. The types that the machine cannot have are greyed out. The **V8** adapter takes eight joysticks, for the programs written for it: **Port 3** and **Port 4** are the first two, the other six are in the **V8 Ports 5-10** folder.

### The keyboard on the screen

With a gamepad and no keyboard you can still type, with the Commodore keyboard drawn on the screen. All the machines have it except the PET.

1. **Joyports** > **Configure USB Gamepad 1...** > **Mapping Mode** set to **Custom**, then **Assignments by Button...**: choose a button and give it **Virtual Keyboard**. Save with **Save settings**.
2. With the machine running, that button opens the keyboard, and closes it again.
3. The D-pad or the stick moves the cursor over the keys, **fire** presses the chosen one. SHIFT, C= and CTRL stay down until you press them again, so you can make combinations.

While the keyboard is open the joystick moves it, not the game. **Prefs** > **Keyboard Transparency %** makes it more or less transparent.

### The mouse and the spinner

Set **Port 1** or **Port 2** to **USB Mouse**. In the **Mouse** menu, **Type** says which mouse the program sees (1351 from the factory, 1350 (Joystick), NEOS, Amiga, Atari CX-22, Atari ST, SmartMouse, MicroMys) and **Sensitivity (%)** how much it moves. The MEGA65 has all the types except the SmartMouse, and one more: [The mouse of the MEGA65](#the-mouse-of-the-mega65). **USB Mouse (MicroMys)** adds the middle button and the wheel.

**USB Spinner (Paddle)** uses the wheel of a USB mouse, or a spinner, as a paddle: any button is the button of the paddle. **Spinner Sensitivity** goes from 25% to 400%. The mouse and the spinner cannot be used together.

**The TAITO EGRET II mini panel** has both: with **USB Spinner (Paddle)** you play with the spinner, with **USB Mouse** with the trackball. For the games made for a trackball set **Type** to **Atari CX-22**. The two large buttons are the fire.

### The PC keyboard

In the **Keyboard** menu, **Mapping** decides how the keys of the PC become those of the Commodore:

| choice | what it does | machines |
|---|---|---|
| **Positional** | each key counts as the one in the same place on the Commodore | all |
| **Symbolic** | each key gives the sign printed on it. The item **Layout** says which country the keyboard is from: **US**, **Italiana**, **British**, **Deutsch** or **Espanol** | all |
| **Maxi Positional** | the layout of the C64 keys. The C= key is **SUPER**, CTRL is the left CTRL | all. On the PET the item has the name of the model, for example **PET 8032 (C64 Keys)** |
| **Custom** | your own map | all except Plus4Emu |
| **PETSCIIBOARD** | the PETSCIIBOARD keyboard: each key gives what is written on it. The C= key is the left CTRL, CTRL is the right CTRL or ALT | C64, C64 DTV and MEGA65 |
| **Keyrah V3** | the C64 keyboard with that adapter | C64, C64 DTV and MEGA65 |
| **Tynemouth** | the C64 or C128 keyboard with that adapter | C64, C64 DTV, C128, VIC-20, Plus/4 with VICE and MEGA65 |

Where it says C64, the C64 Ultimate counts too.

**Mapping Editor...** makes your own map, with **Mapping** set to **Custom**: on the line of a Commodore key press ENTER and then the PC key. SHIFT + ENTER adds another one; BACKSPACE or DELETE removes the one shown, with SHIFT all of them. Keys are assigned one at a time: SHIFT, CTRL and ALT work on their own, combinations such as CTRL + A do not. **Save & Apply** saves it in the file `user_pos.vkm` of the folder of the machine, **Restore Defaults...** goes back to **Positional**. There is one map per folder: the one in `C64` applies to the Standard C64, to the Cycle Exact one and with the SuperCPU; the C64 DTV, the C128 and the other machines have their own. The MEGA65 uses the C64 one until you save one of its own, which goes in `MEGA65`.

The keys that do not exist on the PC, from the factory:

| Commodore key | PC key |
|---|---|
| **C=** | left CTRL (SUPER with **Maxi Positional**) |
| **CTRL** | TAB (left CTRL with **Maxi Positional**) |
| **RESTORE** | PRINT SCREEN or PAGE UP; the Plus/4 and the PET, like the real ones, do not have it |
| **RUN/STOP** | ESC |
| **SHIFT LOCK** | CAPS LOCK; with **Maxi Positional** and **Tynemouth** it does nothing on the C64, SuperCPU 64, C64 DTV, VIC-20 and Plus/4 |
| **£** | the < > key next to the left SHIFT, with **Positional** |

The **Restore key** line of the **Keyboard** menu says which keys make RESTORE. **Caps Lock LED** chooses the Caps Lock light: it follows SHIFT LOCK, or is always on or always off.

**On the PET** the map follows the keyboard of the model, graphics or business, and **Positional** and **Symbolic** are the same. The signs that the PET does not have give what they give on the C64.

**The keys that the Commodore does not have**, like the accented letters, give the signs that keyboard is missing:

| Layout | key | alone | with SHIFT |
|---|---|---|---|
| **Italiana** | **è** | `[` | `]` |
| **Italiana** | **ò** | `@` | `:` |
| **Italiana** | **à** | `#` | `"` |
| **Italiana** | **ù** | the left arrow | pi |
| **Italiana** | **ì** | the up arrow | the up arrow |
| **British** | the grave accent, next to the 1 | the left arrow | pi |
| **British** | **#** | `#` | pi |
| **British** | the backslash | the pound sign | a graphics character |
| **Deutsch** | **ü** | `[` | `]` |
| **Deutsch** | **ö** | `@` | `:` |
| **Deutsch** | **ä** | the pound sign | `"` |
| **Deutsch** | **´** | `'` | the left arrow |
| **Deutsch** | **^** | the up arrow | pi |
| **Espanol** | **ñ** | `:` | `[` |
| **Espanol** | **´** | `;` | `]` |
| **Espanol** | the grave accent, next to the P | `@` | the up arrow |
| **Espanol** | **¡** | `-` | a graphics character |
| **Espanol** | **ç** | the pound sign | a graphics character |
| **Espanol** | **º** | the left arrow | pi |

The PET has no pound sign: the backslash is in its place. With the business keyboard it has no pi either, and with **British** the left arrow is SHIFT + **−**. On the Plus/4 **ESC** is where the table says left arrow, and the left arrow where it says pi.

### The real C64 keyboard

**Keyrah V2**: its switch has three positions. Put it in the **down** position, the one for emulators: the light connected to the Keyrah goes on. Then set **Mapping** to **Positional**. All the keys work, and on the Plus/4 each one gives what is written on it. With the switch down, the two joystick ports of the Keyrah are:

| port of the Keyrah | choice in **Joyports** |
|---|---|
| 1 | **NUMPAD 17930** |
| 2 | **NUMPAD 64825** |

**Keyrah V3**: set **Mapping** to **Keyrah V3**. It needs firmware **260918 or later**: with the earlier one the keyboard is not seen at all, and no key answers. The firmware is free on the Individual Computers site, on the [Keyrah V3](https://wiki.icomp.de/wiki/Keyrah_V3) page: hold the button of the Keyrah, connect it to the PC and copy `KeyrahV3.uf2` to the disk that appears.

**Tynemouth** (in normal mode): add `tynemouth=1` to `cmdline.txt`, on the same line as the rest and separated by a space, and set **Mapping** to **Tynemouth**.

- The graphics characters with SHIFT (**SHIFT + @**, **SHIFT + \***, **SHIFT + +**, **SHIFT + £**) come out as on the Commodore.
- **RUN/STOP + RESTORE**: hold down RUN/STOP, press RESTORE and release RUN/STOP first.
- **40/80 DISPLAY** on the C128 is the real latching key.
- The hotkeys **CTRL + F1**...**CTRL + F8** are made with its own CTRL; those left free reach the machine.
- **On the MEGA65** the **ESC**, **TAB**, **CAPS LOCK** and **NO SCROLL** keys of the C128 keyboard are those of the MEGA65. The adapter sends the same code for **ESC** and for the left arrow: alone it is **ESC**, with SHIFT it is the arrow.

### The hotkeys

The C64 keyboard has neither ALT nor a power key. That is why the **Keyboard** menu has 24 hotkeys, from **C= + F1 Hotkey** to **C= + F12 Hotkey** and from **CTRL + F1 Hotkey** to **CTRL + F12 Hotkey**. You can give each one a function: the menu, warp, attaching a disk or a cartridge, **Switch**, the favourite machines, the SID Player, sharing the card, the restart, the power off and others.

- From the factory **C= + F7** and **CTRL + F7** open the menu, the others are free and reach the machine.
- On the C64 keyboard the even keys are made with SHIFT: **CTRL + SHIFT + F1** counts as **CTRL + F2**. Use CTRL rather than C=: C= and SHIFT together change the character set.
- The reset from a hotkey, or from a gamepad button, asks for confirmation: **Prefs** > **Confirm Reset from Emulator** removes the question.
- **SID OSD** opens a panel with the SID settings while the music plays.
- They are saved with **Save settings**.

---

## The network

### Turning the network on

In the **Network** menu, **Network Device** chooses **Off**, **Ethernet** or **WiFi**.

**WiFi**, in the **WiFi Settings** folder:

1. **WiFi SSID** looks for the networks and lists them with their signal: choose yours. If yours is not in the list (for example you are far from the router), choose **Type the network name...** and type its name.
2. **WiFi Security**: **WPA-PSK** if the network has a password, **None** if it is open.
3. **WiFi Country Code** is the country you are in: press **ENTER** and type the two letters, for example `GB`.
4. **Enter Password & Reboot** opens the last window. If the network has a password, type it in the **WiFi PSK** field: while you type, it is shown in clear. If the network is open, **leave the field empty**.
5. **Save & Reboot**: the Raspberry restarts connected. From then on the passwords are shown as asterisks.

**If a file of the WiFi chip is missing**, the window says which one. Take it from the `firmware` folder of the full archive, copy it to the `firmware` folder in the root of the card and restart the Raspberry.

**The address**: **IP Address Mode (reboot)** set to **DHCP**, the factory setting, gets it from the router; set to **Static**, you type it in **Static IP**, **Netmask**, **Gateway** and **DNS**.

**The network name** tells the model. BMC64-NG gives the same name to the router, to Windows and to the sharing window:

| model | name |
|---|---|
| Pi 3 B | `BMC64-NG-3` |
| Pi 3 B+ | `BMC64-NG-3P` |
| Pi 3 A+ | `BMC64-NG-3A` |
| Pi 4 B | `BMC64-NG-4` |
| Pi 400 | `BMC64-NG-400` |
| Pi 5 | `BMC64-NG-5` |
| Pi 500 | `BMC64-NG-500` |
| Pi 500+ | `BMC64-NG-500P` |

### Time and weather

The time comes from the network. Set **Timezone (reboot)** to your time zone, and **Daylight Saving (reboot)** to the rule of your country: **Auto (EU)** for Europe. In the **NTP** folder, **Enable NTP** is on from the factory, **Server 1** and **Server 2** are the servers it asks, **Sync interval** is how often, and **Sync now** asks at once.

**Network** > **Weather** > **Weather city**: type your city and press ENTER, or choose it from **Weather city list...**, with the 194 capitals of the world. In the Radio SID the same list opens with **ALT + C**.

- The temperature, in degrees Celsius, appears in the menu to the right of the time, for example **4.3C**. It is asked for every minute.
- It is there on all the machines, the SID Player and the Radio SID included. The city is saved by itself, and you type it once for each machine; the SID Player and the Radio SID share one.
- Without the network, or if the city is not found, the temperature does not appear. In that case the Radio SID writes **CITY NOT FOUND**.
- If several cities have the same name, add the region or the two-letter code of the country after a comma (if you type the full name of a country, type it in Italian): *Sant'Angelo, Campania*.

### The card from your PC

**SD Card Sharing...**, in the main menu, opens the microSD card to the other computers of the network without taking it out of the Raspberry. While the window is open the emulation is stopped. **Closing it ends the sharing**: keep it open until the copy has finished, and if a copy stops, do it again. It can take up to 20 seconds before it is ready.

The window shows the address, the user and the password. In place of `192.168.1.50` type the address you see there:

| from where | what to type | what it asks for | what you see |
|---|---|---|---|
| **Windows**, File Explorer | `\\BMC64-NG-400` (the name of your model) or `\\192.168.1.50` | user and password | the **sdcard** folder, and **usb1**, **usb2** and **usb3** for the USB sticks |
| **Linux**, file manager | `smb://192.168.1.50/sdcard/` | user and password | the contents of the microSD card |
| **an FTP program** (FileZilla, WinSCP) | `ftp://192.168.1.50` | user and password | the contents of the microSD card, and the USB sticks in the folders **USB1**, **USB2** and **USB3** |
| **the browser**, from a phone too | `http://192.168.1.50` | only the password | the BMC64-NG page |

The user is **bmc64** and the factory password is **bmc64**: they are the same for every way of connecting. Change the password with **Network** > **Sharing Password**: it applies from the next time you open the sharing, there is one for each machine and **Save settings** keeps it.

The USB sticks plugged into the Raspberry are shared like the card. The files that the machine is using, for example an attached disk, are neither deleted nor overwritten. Windows also shows the Raspberry in the **Network** folder.

From a Linux terminal, make the folder where the card will be mounted, then mount it. If you have changed the password, type yours:

```text
sudo mkdir -p /mnt/bmc64
sudo mount -t cifs //192.168.1.50/sdcard /mnt/bmc64 \
     -o username=bmc64,password=bmc64,vers=3.0
```

**The page in the browser** has two parts:

- **Dashboard**: the model, the temperature of the Raspberry's chip, the free space, and the buttons for the reset, the restart and the power off. **Disable Web UI** turns the page off; it comes back when you open **SD Card Sharing...** again.
- **Files**: downloads, uploads, renames and deletes the files of the card and of the USB sticks, attaches disks, starts a program (not on the MEGA65) and, on the C64 machines, types in a BASIC program. The boot files, the kernels and the files with passwords cannot be touched from here: to update BMC64-NG use Windows, Linux or FTP.

FTP and the browser are not encrypted: use them only at home.

### The NAS

In the **NAS** folder of the main menu:

1. **NAS IP Address**, **NAS User Name** and **NAS Password**. Without user and password you log in as a guest.
2. **NAS Path**: the share and the folder to start from, for example `games\C64`. Each machine has its own: changing it on the C64 Ultimate, for example, does not touch the one of the C64.
3. **Test NAS Connection**, then **Save settings**.

From then on **NAS** appears in the choice of the volume, and the files are used like those of the card. A file larger than 32 MB does not open from the NAS: copy it to the card. What a game saves goes back to the NAS when the drive light goes off; if the NAS does not answer at that moment, the disk is saved on the card, in the `NAS-NON-SALVATI` folder, and a notice says so. **SMB Protocol** set to **Auto** is almost always right; there is no SMB1. With **SD Card Sharing** open the NAS disconnects, and then connects again by itself.

### The Internet volumes

The choice of the volume also has some Internet archives, read-only: you browse them like folders, and a file is downloaded when you open it, up to 32 MB. To keep a file or a folder take it with **CTRL + C** and paste it on the card, on a USB stick or on the NAS with **CTRL + V**, up to 500 files for each folder. Which volumes you see depends on the machine:

| volume | what is there | machines |
|---|---|---|
| **Edicola8bit** | the tapes and disks of the Italian newsstand magazines, for C64, VIC-20, C16 and Plus/4 | all, and the SID Player |
| **Zimmers** | the archive of Commodore programs | all |
| **Pouet** | the productions of the demoscene | all |
| **scene.org** | the file archive of the demoscene | all |
| **CSDB** | the C64 releases from the CSDb site | C64, C64 DTV, C128 and the SID Player |
| **HVSC** | the whole High Voltage SID Collection, more than 60,000 tunes | C64 and the SID Player |
| **Modland** | the SIDs of the Modland archive | C64 and the SID Player |
| **Archive.org** | a collection of C64 games | C64 |
| **C64.COM** | the games and demos of the C64.COM site | C64 |
| **Plus4World** | the programs for the C16 and the Plus/4 | Plus/4 with VICE, also as a C16, C232 and V364, and Plus4Emu |

**All** means C64, C64 DTV, C128, VIC-20, Plus/4, Plus4Emu, PET and MEGA65; where it says C64 the C64 Ultimate counts too, and for **CSDB**, **Archive.org** and **C64.COM** the SuperCPU as well. On the sites that hold several computers, the first folder is that of the machine that is on. The folders carry the names of the site: on Zimmers, for example, that of the MEGA65 is `C65-MEGA65`.

- **Searching**: at the bottom of the list there is **Search...** with the name of the site. The results go in a **Results** folder. On CSDB, Pouet, C64.COM and Plus4World the **Category** line keeps everything (**All**), only the demos (**Demos**), only the games (**Games**) or the rest (**Other**).
- **The first time** you enter a volume it can take a few seconds: BMC64-NG downloads the list.
- **When a site is slow** the box counts the seconds, and **ESC** stops waiting. After 45 seconds it stops by itself.
- **A site that does not answer** says so: try again later.
- **HVSC** and **Pouet** need the right time, which comes from the network: keep **Enable NTP** on.

**CSDB** asks for an e-mail address, as the rules of the site require. You type it the first time, it stays in the file `csdb.txt` of your card and goes to CSDb with every request; change it in **Network** > **CSDb E-mail**.

- The releases that are not for the plain C64 have a label: `[C128]`, `[SCPU]`, `[REU]`, `[EF]` (EasyFlash), `[IDE64]` and `[DTV]`. The same word added to the search keeps only those: `stunt car racer reu` with **Category** set to **Games** gives the games with that name and the `[REU]` label.
- CSDb sends at most 200 results per request. BMC64-NG makes more requests, with a pause in between, to reach the results that follow. If they are not enough, the notice says how many it has seen, for example **in the first 605: add more letters**: type a few more letters of the name.
- On the C64 (Cycle Exact and Standard) a release also contains its SIDs, taken from the HVSC; on the SuperCPU, the C64 DTV and the C128 it does not.

**Please note.** These archives are public and run by others. In them you find free or public domain programs, productions of the demoscene, which remain the property of their authors, and also commercial programs still covered by copyright. BMC64-NG does not host them and is not answerable for them: what to open is a choice, and a responsibility, of the person using it.

### The modem and the WiC64

**The modem** connects BBS programs, such as CCGMS, through the network of the Raspberry. It behaves like the one of the Ultimate II+.

| machine | where it is | how to turn it on |
|---|---|---|
| C64 and C128 | on the cartridge port, at `$DE00`; **Modem Address** changes the address | **Network** > **Modem (SwiftLink)** |
| Plus/4 with VICE | inside the machine, at `$FD00` | it is always ready; the C16 and the C232 do not have it |
| Plus4Emu | inside the machine, at `$FD00` | it is ready when **Network Device** is not **Off**; with less than 64 KB of memory it is not there |
| VIC-20 | on the user port | **Network** > **Modem (Userport)**, with the speed of the program in **Modem Baud** |

To call, use `ATDT` and the address, for example `ATDT bbs.retrocampus.com:6510`. Incoming calls are on port 3000: `ATA` answers, and with `ATS0=1` the modem answers by itself.

**The WiC64** (C64) is the WiFi module for the user port: **Network** > **WiC64** > **Enabled**, then **Save & Apply**; with **Apply** it lasts until you power off. **Default server**, **Time zone** and **Remote timeout (s)** are its settings; **Network reporting** says which network the programs see, the real one (**Actual adapter**) or a made-up one (**Emulated SSID/RSSI**). The network games of C64 Game Server also work with the WiC64 ([github.com/mfidder2026/Commodore64_Gameserver](https://github.com/mfidder2026/Commodore64_Gameserver)): the server runs on a PC at home, and in the game you type your name and the address of that PC.

**What does not go together**, as on the real machines, where a port holds only one thing:

| machine | not together | what happens |
|---|---|---|
| C64 and C128 | the modem and an EasyFlash, which use the same addresses | leave the modem off |
| C64 | the WiC64 and the joystick adapter on the user port | the WiC64 does not turn on, and **Userport already in use** appears: turn the adapter off first |
| VIC-20 | the modem and the joystick adapter on the user port | turning one on turns the other off |

---

## The C64 Ultimate

The **C64 Ultimate** is a machine of its own: a Cycle Exact C64 with what the C64 Ultimate adds, that is a CPU of up to 64 MHz (and 77, the speed of the Commodore 77), the REU, two **UltiSIDs**, the **Ultimate Audio** sampler and the **Command Interface**, through which programs read files and use the network. It runs the games and the demos written for it. It is there on the Pi 4 and on the Pi 5.

You turn it on from **Machine** > **Switch** > **C64 Ultimate**. The folder appears if its kernel is on the card: `kernel8.img.c64u` for the Pi 4, `kernel_2712.img.c64u` for the Pi 5.

- **Its settings are its own**: they are in `settings-c64u.txt` and `vicerc-c64u`, in the root of the card, and do not mix with those of the C64.
- **Its folder is `C64U`**: it holds the favourites. The snapshots are in `snapshots`, in a `C64U` folder of their own. The ROMs, the keyboard maps and the palettes are looked for there and then in `C64`: if your C64 works, so does this one.
- **Autostart and the disk lists** begin from the folder of the **SD** volume, which from the factory is `C64U/SD`.
- **The `.prg` programs** go straight into memory, as on the real C64 Ultimate: they start at once, and the disk you have put in the drive stays there. **PRG loading** decides it, and here it is on **Direct to RAM**.

### Its settings

What the C64 Ultimate adds is in the menu **C64 Ultimate Settings**, with the names and in the order of the real C64 Ultimate. It takes effect at once, and **Save settings** keeps it.

| folder or item | what it sets |
|---|---|
| **Video Configuration** | **System Mode** (PAL or NTSC) and **Palette Definition** (the colours) |
| **Audio Mixer** | the volumes and the sides of the UltiSIDs, of the sampler and of the noises of drives and tape |
| **ROMs** | the Kernal, the BASIC and the characters: **Load Kernal ROM...**, **Load Basic ROM...**, **Load Chargen ROM...** |
| **REU** | the memory expansion: type, size, image, the file to load at power-on |
| **Volumes** | which folders the programs see through the Command Interface |
| **Turbo Settings** | the speed of the CPU |
| **SID Addressing** | the addresses of the two UltiSIDs |
| **UltiSID Configuration** | the filter, the waveforms and the samples of each UltiSID |
| **SID Player Behavior** | how the SID Player uses the UltiSIDs |
| **Network Services** | the web page, the FTP and the other network services; from the factory **Disabled** |
| **Command Interface** | on or off; from the factory **Disabled** |
| **Command Interface Name** | how it introduces itself to the programs: **C64 Ultimate**, the factory setting, or **Ultimate 64-II**. A few games show their pictures with many colours only to the second one |
| **Ultimate Audio** | the sampler, on or off; from the factory **Disabled** |

At the bottom, **Reset from Flash** puts back the settings of the last **Save settings**, without a restart: use it when a program or a `.cfg` has changed them.

Usually you do not have to touch anything: many programs come with a `.cfg` file that holds the settings they want, and the C64 Ultimate reads it by itself. See [The .cfg files](#the-cfg-files).

### The turbo

With **Turbo Settings** the 6510 runs at up to 77 MHz. The VIC-II, the CIAs and the SID stay at their own speed: the programs speed up, the music and the screen do not.

| **Turbo Control** | who decides the speed |
|---|---|
| **Off** (from the factory) | nobody: the CPU runs at 1 MHz, as in a C64 |
| **Manual** | you, with **CPU Speed** |
| **C64U Turbo Registers** | the program, with the registers of the C64 Ultimate |
| **TurboEnable Bit** | the program, with the registers and with bit 0 of `$D030` |

**CPU Speed** goes from 1 to 64 MHz in the 16 steps of the C64 Ultimate; the last choice, **77 MHz (Commodore 77)**, is the speed of the Commodore 77 and applies when you choose the speed: with **Manual**, and with **TurboEnable Bit** if the program only turns the turbo on. A program that chooses the speed by itself goes up to 64 MHz. **Badline Timing** says whether the VIC-II stops the CPU to read the memory: from the factory it is **Enabled**, as on the C64; with **Disabled**, in **Manual**, the CPU never stops. With **C64U Turbo Registers** and **TurboEnable Bit**, bit 7 of `$D031` decides, and after a reset it is 0. **SuperCPU Detect (D0BC)** makes the programs that look for a SuperCPU find one. With **Turbo Control** on **Off** these three items are grey.

- **Loading from the drives runs at 1 MHz.** While the C64 talks to the drives the CPU slows down by itself, and then goes back to the speed you have chosen: this holds for autostart and for a `LOAD` typed by hand.
- **After a reset** the CPU stays at 1 MHz for about 4 seconds, as on the real C64 Ultimate. A program started from the menu does not wait: as soon as it starts, those seconds are over.
- **The ROM of a cartridge is always read at 1 MHz**, as on the C64 Ultimate: a game that runs inside the cartridge does not go faster with the turbo, one that copies itself to RAM does.
- **Can the Raspberry keep up?** The status bar says so: 100% is real time. The heaviest programs, at 64 and 77 MHz, are better off on the Pi 5.

### Memory and sampler

**REU** > **RAM Expansion Unit** chooses between **Disabled** (from the factory), **Enabled** and **GeoRAM Mode**; **Size** goes from 128 KB to 16 MB (the GeoRAM stops at 4 MB). **Ram Image (optional)** loads a `.reu` file. The REU keys are those of the C64: **ALT + E**, **ALT + SHIFT + E**, **ALT + 0** and **ALT + SHIFT + 0**. A cartridge that uses the same addresses turns the REU off. **GeoRAM Mode** does not work together with any cartridge: attaching one turns it off, and turning it on detaches the cartridge.

ENTER on a `.reu` file in a list opens **Load into REU**: the file goes into the REU from its start, the REU turns on and the chosen size stays, even if the file is smaller. If the file is larger, the REU grows by itself. Changing **Size** afterwards does not erase what is inside. The memory is always 16 MB: **Size** says how much of it the registers of the REU see, while the programs with the Command Interface and the **Ultimate Audio** use all of it.

**REU Preload** on **Enabled** loads a file into the REU at every power-on, if **RAM Expansion Unit** is on **Enabled**: **REU Preload Image** is the file, **REU Preload Offset** the point of the REU where it starts. The shortest way is ENTER on the `.reu` and **Preload on Startup**, which writes the file in **REU Preload Image**; then you turn **REU Preload** on. The bar says how it went.

With the turbo on, the copies of the REU are much faster: up to 8 bytes per cycle of the C64, at 64 MHz.

**Ultimate Audio** is a sampler: it plays from the memory of the REU, at 8 or 16 bits. The games with sampled music use it.

### The SIDs

The C64 Ultimate has two **UltiSIDs**, its own SIDs. With the split each of them can make two or four, up to eight SIDs in all.

**SID Addressing** says where the programs find them:

| item | what it does |
|---|---|
| **UltiSID 1 Address**, **UltiSID 2 Address** | the address of each UltiSID; from the factory `$D400` for both, and they sound like one |
| **UltiSID Range Split** | **Off**, **1/2** or **1/4**: each UltiSID makes one, two or four |
| **Auto Address Mirroring** | repeats the SIDs at the free addresses, as on the C64; from the factory **Enabled** |

**UltiSID Configuration** says how they sound. The first four items are there twice, once for each UltiSID:

| item | what it does |
|---|---|
| **Filter Curve** | the filter: 8580, 6581 or one of those of the Ultimate-II+ |
| **Filter Resonance** | the resonance, **Low** or **High** |
| **Combined Waveforms** | the combined waveforms, of the 6581 or of the 8580 |
| **Digis Level** | the volume of the samples and of the speech |
| **SID Emulation** | **UltiSID**, or **SID chips (VICE)** to play with the chips of the **Sound** menu |

**Audio Mixer** has the volumes, from **OFF** to +6 dB (**Vol Master**, and one for each UltiSID and for each channel of the sampler), and, except for **Vol Master**, the side of each, in eleven places from **Left 5** to **Right 5**. **Vol Drive 1**, **Vol Drive 2**, **Vol Tape Read** and **Vol Tape Write** are the noises of drives 8 and 9 and of the tape: from the factory they are on **OFF**, and they are not heard.

**The SID Player** plays the tunes for one to ten SIDs with the UltiSIDs. The SIDs that start on the left and in the centre belong to UltiSID 1, those on the right to UltiSID 2: the items of **UltiSID Configuration** apply, and the volumes **Vol Master**, **Vol UltiSid 1** and **Vol UltiSid 2**. **E** goes from UltiSID to reSID and to reSIDfp, **F** tries the seven filters one after the other; when you leave the player those of the menu come back. Below the bars, in place of the model, there is the UltiSID that is playing: **UltiSID 1** and **UltiSID 2**, written **Ulti 1** and **Ulti 2** in tunes for three and four SIDs, **U1** and **U2** from five on.

| **SID Player Behavior** | what it does |
|---|---|
| **SID Player Autoconfig** | **Enabled** (from the factory): the player sets the SIDs the tune asks for by itself. **Disabled**: the tune finds **SID Addressing** and **Audio Mixer** as you have set them, and **F1**...**F8** do not move the SIDs |
| **Allow Autoconfig uses UltiSid** | **Yes** (from the factory), or **No** to play with the chips of the **Sound** menu |

### The Command Interface

It is the door through which a program asks the C64 Ultimate to open a file, load the REU, change the colours or talk to the network. Set **Command Interface** to **Enabled** if the program wants it; some turn it on by themselves.

The programs see four volumes, which the **Volumes** menu sends wherever you like:

| volume | from the factory |
|---|---|
| **SD** | the folder `C64U/SD` of the microSD card |
| **USB0** | the first USB stick |
| **USB1** | the folder `C64U/USB1` of the microSD card |
| **USB2** | the second USB stick |

They also find **Flash**, where they keep their settings (the folder `C64U/FLASH` of the microSD card), **Temp**, for the files they need only while they run (the folder `C64U/TEMP`, emptied at every power-on), and **NAS**, if you have set it up.

ENTER on a volume opens the list of the folders of the microSD card, of the USB sticks and of the NAS: **(Use this dir)** picks the one you are in. **Default volumes** puts everything back. A game with its own data folder usually goes in `C64U/SD`; if you start it from inside its folder, it finds its data wherever it is, on the NAS too. Through the Command Interface the programs can also attach disks, load a `.cfg` and save the REU to a file.

**Network games** also want the network on in **Network** > **Network Device**. With those of C64 Game Server ([github.com/mfidder2026/Commodore64_Gameserver](https://github.com/mfidder2026/Commodore64_Gameserver)) you start the server on a PC at home, start the disk of the game and type your name and the address of that PC.

**HTTP requests.** A program can ask a server for a page or send it data with the HTTP requests of the Command Interface (target 6): games use them for their online high scores. The network must be on in **Network** > **Network Device**. Addresses that start with `https://` cannot be used.

### The network services

**Network Services** opens the C64 Ultimate to the other computers of your home network, with the services and the web page of the real one. From the factory they are off; they want the network on in **Network** > **Network Device**.

| item | port | what it is for |
|---|---|---|
| **Web Remote Control Service** | TCP 80 | the web page: load and start programs, attach disks, change the settings; it also has the **API Explorer** for programmers |
| **FTP File Service** | TCP 21 | the files of the volumes, with an FTP program |
| **Ultimate DMA Service** | TCP 64 | the PC programs that send a `.prg` straight into memory |
| **Ultimate Ident Service** | UDP 64 | lets the programs that look for a C64 Ultimate on the network find it |

- **Network Password**: if you write a password, the web page, the FTP and the DMA service ask for it.
- **The web page** opens in the browser with the network name of the Raspberry, for example `http://bmc64-ng-400`, or with its address ([Turning the network on](#turning-the-network-on)). The computer you look at it from must be connected to the Internet, because a part of the page comes from there.
- **From the network only the four volumes** of the **Volumes** menu can be seen, never the rest of the microSD card. A volume on the NAS cannot be seen. If a volume is the root of the microSD card, in the root you see the folders and the program files, not the passwords or the system files.
- **With SD Card Sharing open** these services stop, and they come back when you close it.
- **A `.cfg` can turn them on, and can change or remove the Network Password**: after using a `.cfg` made by others, look at **Network Services**.
- **Not there**: the Telnet menu and the sending of picture and sound to a PC.

### The .cfg files

Many games and demos come with a `.cfg` file of the same name: `game.prg` and `game.cfg`. When you start the program, the C64 Ultimate reads the `.cfg`, sets itself up and writes **C64U SETTINGS** at the bottom, with the name of the file. If some settings do not take effect, it writes how many, with **NOT SET**, in place of the name. It works for programs, disks, TAP tapes and CRT cartridges, from the menu, from the favourites and from the web page.

ENTER on a `.cfg` in a file list opens two choices: **Load Settings** applies it and says line by line what it has done, **View** shows it.

**The `.reu` loads by itself too**, when you start a `.prg`: the one with the same name as the program or, if the folder has only one `.prg` and only one `.reu`, that one. **If there is more than one `.reu`**, as in Dragon's Lair FMV, and none has the name of the program, the REU turns on by itself, as big as the largest one, and so does the **Command Interface**, and the game goes from one file to the next without asking you anything.

Some games are loaded in three steps, from the same list: ENTER on the `.cfg` and **Load Settings**, ENTER on the `.reu` and **Load into REU**, ENTER on the program.

- **The lines that do nothing here**, for example the lights, the internal speaker or the Telnet, do no harm: **Load Settings** marks them with *no effect here*, on the line or, for a whole section, on its name. Every line is under the name of its section: **Audio Mixer** is the volumes of the audio output; **Speaker Mixer**, with the same items, is the speaker inside the C64 Ultimate.
- **The wrong lines do not stop the others.** Many `.cfg` files write **Turbo Control** twice, for the Ultimate 64 and for the C64 Ultimate, and one of the two is always wrong.
- **The printer**: the **Printer Settings** section turns it on or off (**IEC printer**) and chooses between text, bytes and pages (**Output type**). It is the same one as **Printer** in the menu.
- **The settings last until you turn the power off.** Another `.cfg` changes only the items it writes: the others stay. **Save settings** keeps them, **Reset from Flash** takes them off.
- **If something is not right**, `CFG-LOG.TXT` in the root of the card says which file it has read, what it has set and what it has not.

### The colours

The palette from the factory is **C64 Ultimate**, in **Video** > **Color Palette**. **Video Configuration** > **Palette Definition** chooses another one among the `.vpl` files of the folder `C64U`; **Off** goes back to **Color Palette**. These colours reach the screen as they are in the file: **Color Adjustments...** does not change them.

ENTER on a `.vpl` file in a list opens **Apply Palette**, which lasts until the reset, and **Set as Default**, which copies the file into `C64U` and keeps it.

A `.vpl` file is a text file: 16 lines, one per colour, with three hexadecimal numbers (red, green, blue); after `#` it is a comment. If it is damaged the colours do not change: **Apply Palette** shows **Invalid palette file.**, while with **Palette Definition** and **Set as Default**, **INVALID PALETTE FILE** appears.

### The picture of the C64 Ultimate

With the items **1080p** and **720p** of **Switch** the picture sits in a 4:3 frame in the middle of the screen, 1440x1080 or 960x720 pixels, and shows 384 columns by 270 lines in PAL and by 240 in NTSC, as the real C64 Ultimate does. **Aspect 4:3** and **Aspect 16:9** change the width; the lines stay these, until you change **V Border (px)**. To go back to this frame, set **Video** > **Apply scaling params at boot** to **Yes** again and save.

**ALT + H** goes from 50 to 60 Hz even with a program running: at 60 Hz it runs about one fifth faster. At the first reset the C64 takes the new standard in full.

### For programmers

| address | what is there |
|---|---|
| `$D030`, bit 0 | with **TurboEnable Bit**: 1 turns the turbo on |
| `$D031` | with **C64U Turbo Registers** or **TurboEnable Bit**: bits 0-3 the speed, the highest value is 64 MHz; bit 7 at 1 not to stop on badlines and sprites; after a reset it is 0, that is 1 MHz |
| `$D07A`, `$D07B` | with **C64U Turbo Registers** or **TurboEnable Bit**, writing to `$D07A` selects 1 MHz, writing to `$D07B` the speed of **CPU Speed**, 64 MHz at most without **TurboEnable Bit** |
| `$D0BC` | with **SuperCPU Detect** on and a speed above 1 MHz, bit 7 at 0 as on a SuperCPU; at 1 MHz it reads `$FF` |
| `$D036`, `$D038` | `$AB` in `$D038` and then `$CD` in `$D036` turn on the Command Interface |
| `$D037` | `$11` gives `$D200`-`$D3FF` to the LEDs: reading gives `$FF` |
| `$DF1C`-`$DF1F` | the Command Interface; `$DF1D` is `$C9` |
| `$DF20`-`$DFFF` | **Ultimate Audio**, voices 0 to 6 |

The command `$15` (COPY_UI_PATH) of the two DOSes of the Command Interface gives the folder from which the menu started the program, or the one of its disk image, and moves there. It answers **88,NO INFORMATION AVAILABLE** after a reset, and for cartridges, tapes, SID tunes and programs sent over the network.

The timing is the one measured on the real C64 Ultimate: the CIAs and the I/O area answer at the pace of the C64, so a program that only reads the CIAs does not go beyond about 9 MHz.

---

## The MEGA65

The **MEGA65** is the computer that takes up the Commodore 65: BASIC 65, 80 columns, a 40 MHz CPU, four SIDs. Here it runs on the **Xemu** engine, on the Pi 4 and on the Pi 5.

You turn it on from **Machine** > **Switch** > **MEGA65**, with the four folders of every machine: the real frequency is 50.080 Hz in PAL and 59.826 in NTSC ([The true frame rate](#the-true-frame-rate)). The folder appears if its kernel is on the card: `kernel8.img.mega65` for the Pi 4, `kernel_2712.img.mega65` for the Pi 5. Its settings are in `settings-mega65.txt`. On the Pi 4 B the MEGA65 also comes out as composite video, for a tube television ([Composite video](#composite-video)).

The first start takes longer: the MEGA65 prepares its SD card, restarts by itself and asks its welcome questions, once only.

### The ROM and the system files

| file | where it goes | what it is for |
|---|---|---|
| `MEGA65.ROM` | in `MEGA65` or in `MEGA65/SD` | the ROM of the MEGA65. It is your `920423.bin` under this name; it is not in the archive |
| the `.M65` files | in `MEGA65/SD` | the **Freeze Menu** and the other system programs, from the folder `sdcard-files` of the release of your core |
| `HICKUP.M65` | in `MEGA65` or in `MEGA65/SD` | the hypervisor, from the folder `extra` of the same release |

Only the ROM is needed: the `.M65` files and `HICKUP.M65` are inside the engine, and yours take their place. Without your ROM the MEGA65 starts with the **Open ROMs**, the free ROMs of the open-roms project, which are still incomplete: while starting, **COULD NOT FIND ROM MEGA65.ROM** appears and then those start. If `MEGA65.ROM` is not 128 KB, **BAD MEGA65.ROM: OPEN ROMS** appears at the bottom. The choice is also in **Machine** > **ROM**: if you choose **MEGA65.ROM** and the file is not there, **NO MEGA65.ROM: OPEN ROMS** appears.

If the ROM is in both places, the one in `MEGA65` counts. If you have the SD card of a MEGA65 you can copy it as it is into `MEGA65/SD`, as long as it all fits in `SD.IMG`.

**Machine** > **Mainboard** chooses the mainboard, **R6** (from the factory) or **R3**, the one of the first units. When you change it the MEGA65 restarts.

### The SD card of the MEGA65

The folder `MEGA65/SD` of the microSD card is the SD card of the MEGA65: what you put there, it finds. It takes `.D81` images, programs and subfolders, up to eight one inside the other.

- **The names** can be long and have spaces. The MEGA65 shows them in capitals: `A long name.d81` is typed `A LONG NAME.D81`. The **Freeze Menu** only shows those shorter than 32 characters.
- **Each file** can be up to 32 MB.
- **What the MEGA65 writes stays**: the files in the `.D81` images, the rest in `MEGA65/SD.IMG`, that is the choices of **Configure** and the saves of the **Freeze Menu**. `SD.IMG` takes 1 GB, or 512 or 256 MB if there is little space on the card. With less than 384 MB free it is not made, and those choices and saves are not kept. To start again from scratch, delete `SD.IMG`.
- **After you have changed the files** the start takes longer, and the bar at the bottom says how far the copy has got. **MEGA65 SD FULL** means that not everything fits.

### The disks of the MEGA65

Units 8 and 9 are the internal drives of the MEGA65, and disks are attached as on the real MEGA65:

- **From the Freeze Menu**: hold **RESTORE** for one second, then **0** for unit 8 or **1** for unit 9. ENTER goes into the folders, `/..` goes back up, **F3** returns to the program.
- **From BASIC**: `MOUNT "NAME.D81"`, or `MOUNT "NAME.D81",U9`. `DIR U12` shows the SD card, `CHDIR "GAMES",U12` goes into a folder, `CHDIR "..",U12` leaves it.
- **From the menu of BMC64-NG**: **Autostart Prg/Disk...** on a `.D81` or a `.D64` starts the first program. The **right arrow** shows the programs inside, and ENTER picks one. The programs for the C64 start in C64 mode, by themselves. The files can also come from the USB sticks, the NAS and the [Internet volumes](#the-internet-volumes).

For this reason the drive keys of the other machines, such as **ALT + 8**, here send you to the **Freeze Menu**.

In the status bar each unit has the two lights of the 1581, the track and the name of the disk. The green one is on while the drive works; the red one is always on, and blinks as long as there is an error to read with `PRINT DS$`. If you change the number of the units, for example with `SET DISK 8 TO 12`, it changes in the bar too.

### A real 1581

With a XUM1541 adapter a **1581** works as the external drive, like the 1565 on the real MEGA65. A Pi1541 with a `.D81` works too; a 1541 or a 1571 does not.

1. In the **Freeze Menu** choose the 1565 for drive 1. BMC64-NG looks for the 1581 on units 8 to 11.
2. In BASIC it is unit 9: `DIR U9`. In the status bar **XUM** appears.

**NO 1581 ON XUM** means that it has not found it.

**Drives** > **Swap Drives** swaps the two units: the 1581 becomes unit 8, and the programs that only read from unit 8 use it as if it were the internal drive. If you have not chosen the 1565 in the **Freeze Menu**, **Swap Drives** turns it on. **Autostart** of a disk turns **Swap Drives** off.

`HEADER "NAME",I1A,U9` on the 1581 formats the disk; on a `.D81` it only rewrites the directory.

### The keyboard of the MEGA65

With the factory map, **Positional**:

| key of the MEGA65 | PC keyboard |
|---|---|
| **RUN/STOP** | **ESC** |
| **RESTORE** | **PRINT SCREEN**, **PAGE UP** or **PAGE DOWN** |
| **CTRL** | **TAB** |
| **MEGA** (the **C=**) | left **CTRL** or left **ALT** |
| **ALT** | **AltGr** |
| **ESC** | **F9** |
| **TAB** | **F10** |
| **HELP** | **END** |
| **NO SCROLL** | **SCROLL LOCK** |
| **F11** | **F11**; with **SHIFT** it is **F12** of the MEGA65, because the PC one opens the menu |
| **CAPS LOCK** | **PAUSE**; it keeps the CPU at 40 MHz |
| **SHIFT LOCK** | **CAPS LOCK** |

**ALT** or **AltGr** with the letter of a shortcut, for example **ALT + A** or **ALT + F**, runs the BMC64-NG shortcut: for **MEGA** and a letter use the left **CTRL**.

**Keyboard** > **Mapping** has all the maps of the C64 ([The PC keyboard](#the-pc-keyboard)), with **Layout** and the **Mapping Editor**. The keys that the C64 does not have, that is **ALT**, **ESC**, **TAB**, **HELP**, **NO SCROLL**, **CAPS LOCK** and **F11**, stay where the table says, unless the chosen map uses that PC key for something else. With **Maxi Positional** the **CAPS LOCK** of the MEGA65 is on the **CAPS LOCK** of the PC, and there is no SHIFT LOCK. The **Mapping Editor** also has **F9** and **F13** of the MEGA65, which have no PC key from the factory.

The real keyboard of the C64 works too, with its own keys. With the Keyrah V3 and with the Tynemouth choose their map ([The real C64 keyboard](#the-real-c64-keyboard)).

In the **Freeze Menu**:

| key | what it does |
|---|---|
| **0**, **1** | choose the disk of units 8 and 9 |
| **F3** | returns to the program |
| **F5** | reset |
| **F** | the speed of the CPU |
| **V** | PAL or NTSC |
| **J** | swaps the joysticks |
| **L** | loads another ROM from the SD, for example that of the C65; then **Y** restarts the machine. It lasts until the first **Soft Reset** or **Hard Reset** |
| **M**, **A**, **S** | the monitor, the audio, the sprite editor |

With a ROM older than V920418, after some games **F5** leaves the characters scrambled, as on the real MEGA65: a **Hard Reset** puts them right.

The **Machine** menu has two special resets: **Reset holding RUN/STOP (Monitor)** opens the monitor, **Reset holding MEGA (GO64)** the C64 mode.

### The mouse of the MEGA65

Set **Port 1** or **Port 2**, in the **Joyports** menu, to **USB Mouse**. In **Mouse** > **Type** there are the mice of the C64, except the SmartMouse, and one that only the MEGA65 has:

| choice | what it is for |
|---|---|
| **1351** | the factory setting: BASIC 65 and GEOS65 want it; in GEOS65 the driver is called **MEGA 1351** |
| **Amiga to 1351** | the MEGA65 recognises an Amiga mouse and the programs read it as a 1351. On the real MEGA65 it is chosen in **Configure** |
| the others | as on the C64: [The mouse and the spinner](#the-mouse-and-the-spinner) |

### The Matrix Mode

**MEGA + TAB** (left **CTRL** + **F10**) opens the serial monitor of the MEGA65 over the screen, while the program goes on running. The same keys close it.

| command | what it does |
|---|---|
| `r` | the registers |
| `m`, `M` | the memory, 1 or 16 lines |
| `d`, `D` | the disassembly |
| `s`, `f` | write some bytes, fill an area |
| `t1`, `t`, `t0` | stop the CPU, take one step, start it again |
| `b`, `w` | the breakpoint, the watchpoint |
| `g` | changes the point the CPU runs from |
| `?` | the name and version of the monitor |

**F7** and `REJECT` erase the memory of the MEGA65, and `l` waits for bytes from the serial port and locks the monitor: they are made that way on the real MEGA65 too.

### The cartridges of the MEGA65

**Cartridge** > **Attach...**, or **ALT + C**, lists the cartridges in `carts/MEGA65`: the `.crt` and `.bin` files in the format of the MEGA65. A cartridge that starts by itself restarts the machine. **Detach**, or **ALT + SHIFT + C**, removes it; to go back to BASIC you need a **Hard Reset**. The cartridges of the C64 do not work: **Not a MEGA65 cartridge** appears.

### The sound of the MEGA65

The four SIDs play with reSID, and the model, 6581 or 8580, is chosen in **Configure**. In the **Sound** folder, **SID Filter** turns on the filter of the chip and **SID Resampling** chooses the quality: the factory setting is **Resampling**, one of the two most faithful. If the sound breaks up with three or four SIDs, choose **Fast**, which costs the Raspberry less.

When it is turned on the sound is in mono, as on the real MEGA65. For stereo open the **Freeze Menu**, press **A** (audio and volume) and then **S**.

**Prefs** > **Drive sound emulation** adds the sounds of the drive.

### The picture of the MEGA65

**ALT + H** and **Video** > **System Mode** go from PAL to NTSC without stopping the program, and the screen follows. It also happens when it is the MEGA65 that changes, from the **Freeze Menu** or from a program. On the Pi 4 B it works on the composite video too.

The colours are those of its palette, up to 256 at once in each frame; if a program uses more, the ones that do not fit take the nearest colour.

### What is not there

The tape recorder, the snapshots, **Create empty Disk**, **Autofire**, **Color Adjustments...**, **IEC FileSystem**, the drives on the IEC port, and the second and third button of the pads (**POT X** and **POT Y**). The page in the browser copies the files and does not start them: you start them from the menu. In the hotkeys the choices that are of no use are grey.

---

## Speed and cooling

BMC64-NG works well at the normal clocks of the Raspberry, those the menu calls **Stock**. The CPU and GPU items are in the main menu and write your choice to `config.txt`, together with the model you made it on: another model with the same card skips those lines and starts at **Stock**.

### CPU and GPU

| item | Pi 3 | Pi 4 | Pi 5 |
|---|---|---|---|
| **CPU Clock...** | from -20% to +10% | from -20% to +20% | from -20% to +30% |
| **GPU Clock...** | up to +20% | up to +30% | up to +30% |
| **SDRAM Clock...** | **Stock**, -10% or +10% | not there | not there |
| **Overclocking...** | not there | yes | yes |

After the choice the Raspberry restarts. **CPU Clock** speeds up the emulation, **GPU Clock** the CRT shader. **Overclocking...** has four fine adjustments: **Voltage Offset**, **Temperature Limit**, **Core Clock** and **V3D Clock**, the two parts of the GPU. **Apply & Reboot** applies them.

Some items exclude each other:

| if you choose | what happens to the others |
|---|---|
| **CPU Clock** above **Stock** | it decides the voltage, and **Voltage Offset** goes back to **Auto** |
| **CPU Clock** below **Stock** | **Voltage Offset** cannot raise the voltage |
| **GPU Clock**, even **Stock** | **Core Clock** and **V3D Clock** go back to **Auto** |
| **Core Clock** or **V3D Clock** | **GPU Clock** goes back to **Stock** |
| on the Pi 3, **CPU Clock** below **Stock** | an **SDRAM Clock** at **+10%** goes back to **Stock**, and **+10%** cannot be chosen |

**To go back to how it was**, in this order: **Overclocking...** > **Restore Defaults**, then **Apply & Reboot**, which puts its four items back to **Auto**; **GPU Clock** to **Stock**; **CPU Clock** to **Stock**; on the Pi 3 also **SDRAM Clock** to **Stock**.

**Is it safe?** There are four things to tell apart:

- **Temperature**: between 80 and 85 degrees the Raspberry slows down the CPU by itself, at 85 the GPU too, and the overclock does not work until it cools down. The 3 B+ and the 3 A+ start slowing down earlier. Nothing gets damaged, but the emulation runs slowly.
- **Stability**: not every board can hold the highest clocks. At +25% and +30% many Pi 5s lock up: in that case go back to +20%.
- **Power**: a higher clock means more current. When the voltage is too low the Raspberry slows down as it does with heat: use the power supply made for your model.
- **Warranty**: when `force_turbo=1` and a raised voltage are in `config.txt` together, the firmware may record it permanently in the chip. BMC64-NG never writes them together; do not do it by hand.

**The memory of the Pi 3** with **SDRAM Clock...** at +10% can damage data without a warning: if something does not add up, go back to **Stock**.

**If the Raspberry no longer starts**, put the card in the PC, open `config.txt` and delete the block of the item you changed:

| item | the block to delete, from the BEGIN line to the END line |
|---|---|
| **CPU Clock** | `# BMC64-OVERCLOCK-BEGIN` ... `# BMC64-OVERCLOCK-END` |
| **GPU Clock** | `# BMC64-GPUCLOCK-BEGIN` ... `# BMC64-GPUCLOCK-END` |
| **SDRAM Clock** | `# BMC64-SDRAMCLOCK-BEGIN` ... `# BMC64-SDRAMCLOCK-END` |
| **Overclocking** | `# BMC64-OCEXTRA-BEGIN` ... `# BMC64-OCEXTRA-END` |

### The microSD card

At power-on BMC64-NG brings the card to **50 MHz**, twice its starting speed, and checks that it reads well. If something does not add up, or at the first error later on, it puts the card back to 25 MHz by itself, without losing data. `BMC64-DIAG.TXT` says how fast it runs. To keep it always at 25 MHz add `sd_highspeed=0` to `cmdline.txt`, on the same line as the rest and separated by a space.

### Cooling

The Raspberry needs air, and the Pi 5 more than the others. In a closed case, such as that of a C64, a small heat sink is not enough: if the emulation slows down, first put the GPU back to **Stock**. The temperature is at the top of the menu and in the second line of the status bar.

### The fan

The **Fan** item controls the fan at once, without a restart: **Auto**, or a fixed speed from **0%** (still) to **100%**. In **Auto** it follows the temperature of the chip:

| from this temperature | speed | goes back below |
|---|---|---|
| less than 50 degrees | still | it stays still |
| 50 degrees | 30% | 45 degrees |
| 60 degrees | 50% | 55 degrees |
| 67.5 degrees | 70% | 62.5 degrees |
| 75 degrees | 100% | 70 degrees |

| fan | how it is controlled |
|---|---|
| Pi 5, connected to the fan socket | the **Fan** item |
| Pi 4 B and Pi 3, with the control wire on pin 8 (GPIO 14), like the official Case Fan | the **Fan** item |
| on another GPIO pin | `gpiofanpin=` in `cmdline.txt`: see below |
| two-wire, on a power pin | it cannot be controlled: it always runs |

**On another pin**: open `cmdline.txt` and add `gpiofanpin=` with the number of the GPIO at the end of the **first line**, after a space. All the options are on that line: on a new line they do not count. The **DO NOT EDIT** notice further down in the file does not apply to what you add here: it stays even when you change machine. For GPIO 18 the end of the line becomes:

```text
... audio_out=hdmi gpiofanpin=18
```

This way the fan switches on at 60 degrees and then switches off by itself. `gpiofanpin=` wins over the **Fan** item, which disappears from the menu.

The **Fan** item writes its choice to `cmdline.txt` by itself, for example `ventola=30` for 30%: there is no need to do it by hand. The Pi 400, the 500 and the 500+ are cooled without a fan.

---

## If something goes wrong

### The most common problems

| problem | what to try first | then |
|---|---|---|
| The screen stays black | move the cable to the other HDMI port, if there is one (the Pi 3 has only one), and switch on again | [If the screen stays black](#if-the-screen-stays-black) |
| **Emulator failed to start.** appears | the ROMs of the machine are missing, or have another name: copy them | [Add the ROMs](#3-add-the-roms) |
| The emulation goes below 100% | look at the temperature at the top of the menu: above 80 degrees it needs more air | put the GPU back to **Stock**, turn off some of the **CRT Shader** effects |
| The **CRT Shader** menu says **The Pi 5 scaler is off** | choose **Turn the scaler on (reboot)** | the Raspberry restarts with the shader |
| Some keys do nothing after an update | copy the whole Update again: the new `.vkm` maps are missing | [Updating](#updating) |
| A USB device is not recognised after a restart (Pi 4) | **USB Off at Restart**, in the main menu, set to **1.0 s**: it turns the sockets off for a second at every restart | try a longer time |
| The network does not work | **Network** > **Network Device** must not be **Off** | for WiFi check **WiFi Country Code** and **WiFi Security**: [Turning the network on](#turning-the-network-on) |
| Windows does not open the card by name | use the address shown in the window | [The card from your PC](#the-card-from-your-pc) |
| The game does not save | use a copy of the disk that is not write-protected | a file of an Internet volume has to be copied to the card |
| **DISK 8 NOT WRITTEN** (or 9, 10, 11), **CARTRIDGE SAVE NOT WRITTEN** or **TAPECART NOT WRITTEN** appears | what the game saved did not reach its file: the microSD card is full, or the NAS does not answer. Plus4Emu does not have these messages | free some space, or connect the NAS again, and save again from the game |
| **FAST: ANOTHER FILE IS OPEN** appears | nothing: the program keeps another file open on the real drive, and this one loads at the speed of the drive | once the program closes that file, loads are fast again |
| **The change was not saved** or **Not saved: no free space** appears, or the settings are not saved | the microSD card is full: free some space on it and try again | the files that were there stay as they were |

**USB devices that do not answer at power-on** are retried automatically, up to three times. Not on the Pi 3 A+ without a hub: unplug the device and plug it in again, or restart.

### The diagnostic files

BMC64-NG writes text files in the root of the card that say what has happened. They are in Italian.

| file | what it says | when it is written |
|---|---|---|
| `BMC64-DIAG.TXT` | the general report: model, temperature, power, screen, sound, keyboards, gamepads, speed | when you open the menu |
| `PASSI.TXT` | the last things the machine did | always; at the next power-on the previous one becomes `PASSI-PRIMA.TXT`. After a lock-up its last line says where the machine had stopped |
| `USB-LOG.TXT` | the USB devices found, and their faults | when you open the menu |
| `NET-LOG.TXT` | the network, the WiFi, the NAS and the sharing | when you open the menu, and during the sharing |
| `SMB-LOG.TXT` | the read and write errors of the sharing | at every error, up to 50; above 32 KB it starts again |
| `RADIO-LOG.TXT` | the MP3 stations of the Radio SID | when you open the menu or change station |
| `CFG-LOG.TXT` | the `.cfg` files of the C64 Ultimate: what was set and what was not | at every `.cfg` read |
| `XUM-GUASTI.TXT` | the faults of the real drive | at every fault; above 64 KB the old one becomes `XUM-GUASTI-PRIMA.TXT` |
| `vice.log` | the messages of VICE | always; at the next power-on the previous one becomes `vice-prima.log` |

On the Pi 3 A+ some have a name of their own: `BMC64-DIAG-3A.TXT`, `PASSI-3A.TXT`, `vice-3A.log`.

In `BMC64-DIAG.TXT` the **alimentazione** (power) line says whether the Raspberry has seen a voltage that is too low between power-on and the end of start-up: in that case the first suspect is the power supply, or the cable.

### Reporting a fault

Open an issue on [github.com/lroby74/BMC64-NG/issues](https://github.com/lroby74/BMC64-NG/issues). Write the model of the Raspberry, the version, the machine and the steps to reproduce it. Always attach `BMC64-DIAG.TXT` (on the Pi 3 A+ `BMC64-DIAG-3A.TXT`); for a lock-up also `PASSI-PRIMA.TXT` and `vice-prima.log` (on the Pi 3 A+ `PASSI-3A-PRIMA.TXT` and `vice-3A-prima.log`), for USB `USB-LOG.TXT`, for the network `NET-LOG.TXT`. For a gamepad, connect it, switch on, press some buttons and move the sticks, and only then open the menu: `BMC64-DIAG.TXT` describes it.

**Anyone can read an issue: look at the files before you attach them.** They may contain:

- in `NET-LOG.TXT`, the network addresses (IP) and those of the network cards (MAC) of the Raspberry and of other devices at home, and with WiFi also the name of your network. With a NAS there are also the names of the folders and files you have opened from it;
- in `RADIO-LOG.TXT`, the network address (IP) of the Raspberry;
- in `BMC64-DIAG.TXT`, the city of the weather;
- in `PASSI.TXT` and `vice.log`, the names of the folders and files you have opened, on the NAS too;
- in `USB-LOG.TXT`, the serial numbers of the devices.

Passwords and the CSDb e-mail address are not in the logs: of the keys typed in a text field `BMC64-DIAG.TXT` only says that there were some. You can delete from the file what you do not want to show, with a text editor.

For a chat there is the Facebook group [BMC64-NG & BMC64 Italia](https://www.facebook.com/groups/254366965503854).

---

## The shortcuts

Almost all the shortcuts are **ALT** with another key; adding **SHIFT** gives the second function. The others are in [The keys without ALT](#the-keys-without-alt). The keys that are not in this chapter go to the Commodore.

### Where they work

In the tables, the **where** column names the machines. **All** means C64 (with the SuperCPU too), C64 Ultimate, C64 DTV, C128, VIC-20, Plus/4, Plus4Emu, PET and MEGA65, with the machine running and the menu closed. Five places have rules of their own:

| where you are | what works |
|---|---|
| in the menu and in the lists of files | the keys of [Inside the menu](#inside-the-menu) and of [In the lists of files](#in-the-lists-of-files); with ALT only up and down by blocks |
| in the SID Player and in the Radio SID | of those with ALT, only the combinations in the table [The same combination in three places](#the-same-combination-in-three-places) |
| on the C64 GS | only **ALT** with **C**, **R**, **O** and **ESC**, with SHIFT too. The others say **NOT ON C64 GS** |
| on the MEGA65 | the disks belong to its **Freeze Menu**: **ALT** with the numbers from **1** to **9** reminds you of it. There is no tape recorder. Its keys are in [The keyboard of the MEGA65](#the-keyboard-of-the-mega65) |
| on the MAX Machine | **ALT** with **C**, **R**, **O**, **J** and **ESC** (with SHIFT too), the volume, mute, the scanlines, **ALT + \\** and the keys of the section [The tape](#the-tape). The others say **NOT ON MAX MACHINE** |

### The same combination in three places

The one that counts is always that of the screen in front of you. In the SID Player and in the Radio SID, of those with ALT, **only** the combinations in this table work: with the others **NOT IN SID PLAYER** appears. In the Radio SID **ALT + left** and **right**, **ALT + ,**, **ALT + .** and **ALT + SHIFT + S** say **NOT IN THE RADIO**.

| keys | with the machine running | in the SID Player | in the Radio SID |
|---|---|---|---|
| **ALT + 1**...**ALT + 4** | the model of drive 8 | turn a SID off and on | the same, on the SID stations |
| **ALT + 5**...**ALT + 7** | the model of drive 8 | a SID, only in tunes for more than four | as in the SID Player |
| **ALT + 8** | attaches a disk | the eighth SID, only in tunes for more than four | as in the SID Player |
| **ALT + 9**, **ALT + 0** | a disk in unit 9, an image of the REU | the ninth and the tenth SID, only in the tunes that have them | as in the SID Player |
| **ALT + left** and **right** | the tape | previous and next tune | does not work |
| **ALT + up** and **down** | the tape | does not work | does not work |
| **ALT + ,** and **ALT + .** | a message: there is no tune | previous and next tune | does not work |
| **ALT + P** | a message: there is no tune | pause | pause |
| **ALT + C** | inserts a cartridge | does not work | the list of the capitals |
| **ALT + S** | opens the SID Player (C64 and C64 Ultimate) | the list of the files | the list of the stations |
| **ALT + SHIFT + S** | nothing | stops the music | does not work |
| **ALT + +**, **ALT + −**, **ALT + M** | the volume and mute | the same | the same |
| **ALT + \\** | 4:3 or 16:9 | the same | the same |
| **ALT + H** | PAL 50 Hz or NTSC 60 Hz | the same, like the **H** key | does not work |
| **ALT + ESC**, **ALT + SHIFT + ESC** | restart and power off | the same | the same |

Mind two keys that look alike: **ALT + O** with the **letter O** is the status bar, **ALT + 0** with the **zero** is the REU image.

### Inside the menu

| keys | what they do |
|---|---|
| **F12**, **SUPER** | open and close the menu |
| **up**, **down**, **ENTER** | choose an item and open it |
| **right**, **left** | open and close a folder, change a value |
| **,** and **.** | change a number a little, usually by one, even where left and right take larger steps |
| **ESC** | goes back. In the main menu it goes to **Quick Access...**, even when that is empty; pressed again, it closes the menu. On the C64 keyboard it is the **left arrow** key |
| **SPACE** | puts the item in **Quick Access...**, if it is a switch, a choice, a button or a number |
| a letter | the next item that begins with that letter; after the last one it starts again from the first. If there is none, the cursor stays where it is |
| **PAGE UP** and **PAGE DOWN**, **F3** and **F5**, **ALT + up** and **ALT + down** | up and down by blocks |
| **HOME** and **END**, **F1** and **F7** | to the top and to the bottom |
| **ENTER** on a text field | opens it: the cursor appears and you type. Another **ENTER**, **up** or **down** confirm; **ESC** puts back what was there |
| **BACKSPACE** | in a text field, deletes the character before the cursor |
| **AltGr** | in a text field, the signs **[ ] { } @ # ~** of the Italian, German and Spanish keyboards, with **Symbolic** |

On the keyboards of the Pi 400 and of the 500, **PAGE UP**, **PAGE DOWN**, **HOME** and **END** are **Fn** with the arrows. On the 500+ the combinations with Fn do not reach BMC64-NG: use **ALT + up** and **ALT + down**, **F1** and **F7**, which work on every keyboard.

### In the lists of files

| keys | what they do |
|---|---|
| letters and digits | search by name |
| **BACKSPACE**, the long key above ENTER | deletes the last letter of the search |
| **ENTER** | chooses the file; held down, it shows the end of a long name |
| **right**, **left** | enter a folder or an image, and go back |
| **F2** | renames |
| **F4** | adds to the favourites, or to the playlist if it is a `.sid`; pressed again, it removes |
| **CTRL + C**, **CTRL + X**, **CTRL + V** | copy, cut and paste a file or a folder; on the C64 keyboard use **C=** |
| **CTRL + SPACE**, **CTRL + A**, **CTRL + N** | mark the file, all the files, no file; on the C64 keyboard use **C=** |
| **CTRL + P** | the properties of the file or folder: the full name, the size and the dates; on the C64 keyboard use **C=** |
| **F6** (on the C64 keyboard **SHIFT + F5**) | in the File Manager it opens the box of the file or folder |
| **SPACE** | in the favourites and in the playlist it picks up a line, to move it with **up** and **down**; pressed again, it puts it down |
| **F8**, or **DELETE** | delete **the file**, or all the marked ones, after a confirmation; in the favourites and in the playlist they only remove the line |

On the C64 keyboard **F2**, **F4** and **F8** are SHIFT with **F1**, **F3** and **F7**.

### Programs, disks and cartridges

| keys | what they do | where |
|---|---|---|
| **ALT + A** | autostart | all |
| **ALT + F** | the favourites | all |
| **ALT + 8**, **ALT + SHIFT + 8** | attaches and detaches the disk of unit 8 | all |
| **ALT + 9**, **ALT + SHIFT + 9** | attaches and detaches the disk of unit 9 | all |
| **ALT + C**, **ALT + SHIFT + C** | inserts and detaches the cartridge | all except the PET and the C64 DTV, which do not have the port; on the C64 GS too |
| **ALT + E** | turns the REU on and off | C64, C64 Ultimate and C128 |
| **ALT + SHIFT + E** | a 512 KB or a 16 MB REU, from the next reset | C64, C64 Ultimate and C128 |
| **ALT + 0** (zero), **ALT + SHIFT + 0** | loads and detaches a REU image | C64, C64 Ultimate and C128 |

### The drive model

Without SHIFT for unit 8, with SHIFT for unit 9. For units 10 and 11, and on the PET, choose the model from the menu, with **Change Model...**

| keys | C64, C64 Ultimate, C64 DTV, C128, VIC-20 | Plus/4 (VICE) | Plus4Emu |
|---|---|---|---|
| **ALT + 1** | none | none | none |
| **ALT + 2** | 1541 | 1541 | 1541, and opens the list of `.d64` files |
| **ALT + 3** | 1541-II | 1541-II | 1551, and opens the list of `.d64` files |
| **ALT + 4** | 1570 | 1551 | 1581, and opens the list of `.d81` files |
| **ALT + 5** | 1571 | 1571 | not available |
| **ALT + 6** | 1581 | 1581 | not available |
| **ALT + 7** | the real drive on the XUM1541 | the real drive on the XUM1541 | not available |

### The tape

For the machines with a tape recorder: all except the C64 DTV, the MEGA65, and the C64 and the C128 with the SuperCPU on. Without a tape attached, **NO TAPE** appears.

| keys | what they do |
|---|---|
| **ALT + T**, **ALT + SHIFT + T** | attaches and detaches the tape |
| **ALT + up** | PLAY |
| **ALT + down** | STOP |
| **ALT + right**, **ALT + left** | fast forward and rewind |
| **ALT + SHIFT + right**, **ALT + SHIFT + left** | forward and back, at double speed |
| **ALT + DELETE** | resets the tape counter |

### Reset, restart and power off

| keys | what they do | where |
|---|---|---|
| **ALT + R** | **hard** reset: it empties the memory, it is the one that starts a game again | all, and the C64 GS |
| **ALT + SHIFT + R** | **soft** reset: the memory stays, useful for looking at a program | all, and the C64 GS |
| **ALT + ESC** | restarts the Raspberry | everywhere with the menu closed, in the SID Player and in the Radio SID too |
| **ALT + SHIFT + ESC** | powers the Raspberry off | everywhere with the menu closed, in the SID Player and in the Radio SID too |

The two resets ask for a confirmation: turn the question off with **Prefs** > **Confirm Reset from Emulator**. Press restart and power off twice: the table in [Power off and restart](#power-off-and-restart) also has the buttons and the power keys.

### Video and status bar

| keys | what they do | where |
|---|---|---|
| **ALT + H** | PAL 50 Hz or NTSC 60 Hz, without restarting the Raspberry | all; the PET from the 4016 up. On the C64 GS only from the menu |
| **ALT + \\** | 4:3 or 16:9 | all; not with composite |
| **ALT + SHIFT + \\** | the same, on the other screen | C128 with **Dual HDMI** |
| **ALT + SHIFT + +**, **ALT + SHIFT + −** | more and fewer scanlines | all, but on the PET only with the Pi 3; not with composite |
| **ALT + PRINT SCREEN** | the 40 or the 80 column screen | C128; with **Dual HDMI** it says **BOTH SCREENS ARE ON** |
| **ALT + O** (letter O) | the status bar | all, and the C64 GS |
| **ALT + SHIFT + O** | its second line | all, and the C64 GS |
| **SUPER + PRINT SCREEN** | a screenshot | everywhere; not with the **Maxi Positional** and **Tynemouth** maps, where SUPER is a key of the Commodore |

**The backslash key**, the one for 4:3 and 16:9, is above ENTER on an American keyboard and next to the left SHIFT on a British one; in the same place, the Italian and German keyboards have the **< >** key. For **+** and **−** use the keys of the keyboard or those of the keypad: what counts is the key, not the sign it would give with SHIFT.

### Sound, speed and joysticks

| keys | what they do | where |
|---|---|---|
| **ALT + +**, **ALT + −** | the volume | all |
| **ALT + M** | mute | all |
| **ALT + S** | opens the SID Player; there **ALT + SHIFT + S** stops it | C64 and C64 Ultimate; not with the SuperCPU |
| **ALT + W** | warp, full speed | all |
| **ALT + SHIFT + J** | frees the joystick ports, and again puts them back as they were: the bar says **JOYPORTS OFF** and **JOYPORTS ON**, on the VIC-20 **JOYPORT OFF** and **JOYPORT ON** | the same as **ALT + J**, and the VIC-20 |
| **ALT + J** | swaps the joystick ports | C64, C64 Ultimate, C64 DTV, C128, Plus/4, Plus4Emu and MEGA65. The VIC-20 has only one port, the PET none |

### The keys without ALT

| keys | what they do | where |
|---|---|---|
| **F12**, **SUPER** | the menu | everywhere; SUPER not with **Maxi Positional** and **Tynemouth** |
| **C= + F7**, **CTRL + F7** | the menu, for those who use the C64 keyboard | everywhere. You choose these and the other hotkeys: [The hotkeys](#the-hotkeys) |
| **C= + F7**, held for 5 seconds | the safe video mode: [If the screen stays black](#if-the-screen-stays-black) | everywhere |
| **ESC** | cancels the restart or power off question; if there is none, it is RUN/STOP on the Commodore | with the machine running |
| **Fn + F10** (held for a moment) on the Pi 400, the power key of the 500 and 500+, the button of the Pi 5 | power the Raspberry off: [Power off and restart](#power-off-and-restart) | everywhere |
| **F9**, **F10**, **F11**, **PAUSE**, **END**, **PAGE DOWN**, **SCROLL LOCK** | the extra keys of the C128, in the table below; with **Maxi Positional** only **F11** and **PAUSE**, with **Tynemouth** also **SCROLL LOCK** and **CAPS LOCK** | C128 |
| the mouse | chooses, opens, goes back and scrolls: [The menu](#the-menu) | in the menu |
| the arrows, the letters, the digits and the F keys | the controls of the music: [Playing](#playing), [Voices and sides](#voices-and-sides) and [The keys of the radio](#the-keys-of-the-radio) | SID Player and Radio SID |

### The Commodore 128 keys

The eight extra keys of the C128 are on **ALT + F1**...**ALT + F8**, in the order of the real machine. Seven of them also have a key of their own. On the other machines **ALT** with an F key is the same as the F key alone.

| keys | C128 key | also |
|---|---|---|
| **ALT + F1** | ESC | **F9** |
| **ALT + F2** | TAB | **F10** |
| **ALT + F3** | ALT | no other key |
| **ALT + F4** | CAPS LOCK | **PAUSE** |
| **ALT + F5** | HELP | **END** |
| **ALT + F6** | LINE FEED | **PAGE DOWN** |
| **ALT + F7**, or **ALT + SHIFT + PRINT SCREEN** | 40/80 DISPLAY | **F11** |
| **ALT + F8** | NO SCROLL | **SCROLL LOCK** |

---

## Credits and licences

**BMC64-NG** is by Cla-Bob Systems. It is free software, under the **GNU GPL version 3** licence; the sources are on [github.com/lroby74/BMC64-NG](https://github.com/lroby74/BMC64-NG) and the text of the licence can be read from the item **License...** of the menu and in the file `LICENSE` on the card. The parts by other authors keep their own licence; GPL and LGPL are the GNU ones.

### The work it is built on

| component | what it does here | whose it is | licence |
|---|---|---|---|
| **BMC64** | the project BMC64-NG grows out of | Randy Rossi and [aminch](https://github.com/aminch) | GPL 3; many files Apache 2.0 |
| **VICE** 3.11 | the emulator | the VICE Team | GPL 2 or later |
| **Plus4Emu** | the second Plus/4 emulator | Istvan Varga | GPL 2 or later |
| **Xemu** | the engine of the MEGA65 | Gábor Lénárt (LGB) and others | GPL 2 or later |
| **Open ROMs** | the free ROMs of the MEGA65 | the open-roms project | LGPL 3 |
| **mega65-core** | the hardware of the real MEGA65, with open sources: the monitor, the Matrix Mode, and how the screen, the sound, the DMA and the timing work | Paul Gardner-Stephen and the MEGA65 project | LGPL 3 |
| **1541 Ultimate** | the base of the UltiSID, of the fast REU, of the Command Interface, of the **Ultimate Audio** and of the network services of the C64 Ultimate, with its web page | Gideon Zweijtzer | GPL 3 |
| **MicroHttpServer** | reading the HTTP requests and answers of the C64 Ultimate | StarNight | BSD |
| **FTP daemon for lwIP** | the base of the FTP service of the C64 Ultimate | Florian Schulze | BSD |
| **Font Awesome Free** | the icons in the web page of the C64 Ultimate | Fonticons | CC BY 4.0 |
| **UE2-C64U-Emulator** and **TRX64** | the rules and the timing of the C64 Ultimate | Jondalar | GPL 3 or later |
| **c64bridge** | the measurements made on a real C64 Ultimate | Christian Gleissner | GPL 2 |
| **Circle** | the layer that runs everything without an operating system | Rene Stange | GPL 3 or later |
| **circle-stdlib** | the C and C++ library on top of Circle | Stephan Mühlstrasser | GPL 3 |
| **reSID** | a SID engine | Dag Lem | GPL 2 or later |
| **reSIDfp** | the other SID engine | Dag Lem, Antti S. Lankila and Leandro Nini | GPL 2 or later |
| **BMX** | the parts listed below | kdre76 ([baremetalx.de](https://baremetalx.de)) | GPL 3 |
| **WebUI** of BMC64 v5.7.0 | the page in the browser: the pages are theirs, with few changes; the server that serves them belongs to BMC64-NG | [aminch](https://github.com/aminch) | GPL 3 or later |
| **crt-pi** | the base of the CRT shader | davej | GPL 2 or later |
| **HQ2X** and **Scale2x** | the two filters of **Pixel Filter** | HQ2X is by Maxim Stepin, in the form written by Ludvig Strigeus and Sorgelig for the MiSTer project; Scale2x is by Andrea Mazzoleni | GPL 2 or later |
| **OpenCBM** | the connection to the real drives | Michael Klein, Nate Lawson, Spiro Trikaliotis, Wolfgang Moser, Joe Forster/STA and others | GPL 2 or later; BSD the code that runs in the drive |
| **nibtools** | the reading of `.nib` files | Pete Rittwage | GPL 3 |
| **libsmb2** | the connection to the NAS and the card sharing | Ronnie Sahlberg | LGPL 2.1 or later |
| **ZiFi-ESP32-S3-Zero** | the base of the card sharing with Windows | Andrew Lazarev | MIT |
| **wpa_supplicant** | WiFi | Jouni Malinen | BSD |
| **Firmware** of the Raspberry Pi and of the WiFi | the start of the board and the WiFi chip | Broadcom, Raspberry Pi, Cypress and Synaptics | their own; those of the WiFi are in the `firmware` folder of the card |
| **FatFs** | the files of the card and of the USB sticks | ChaN | its own, similar to BSD |
| **mbedtls** and the **Mozilla** certificates | encrypted connections | their authors | Apache 2.0, or GPL 2 or later; the certificates MPL 2.0 |
| **miniz** and **LZMA SDK** | `.zip` and `.7z` archives | Rich Geldreich; Igor Pavlov | MIT; public domain |
| **minimp3** | the music of the MP3 stations | lieff | CC0 |
| **Bescii Mono** | the typeface of the menu | Damian Vila | CC0 |

**From BMX** come the KMS video, the V3D and the CRT shaders, the audio, the SuperCPU, the WiFi fixes, the keyboard map editor, the mouse, the menu features, Quick Access, the screenshots, the WiC64, Mapping Mode, Overclocking and the hotkey choices for attaching, taking screenshots and opening the SID panel.

**The drive sounds** are those of VICE, except the disk going in and out and all those of the 1581: they come from the 1541 Ultimate-II+ by Gideon Zweijtzer (GPL 3). **The search in the file lists** follows the one of the Kung Fu Flash 2 by Kim Jørgensen.

### The archives and the radio stations

The Internet volumes and the Radio SID connect directly to these sites. The requests start from your Raspberry: the site sees the Internet address of your home and the name **BMC64-NG**, and CSDb also the e-mail address you typed. BMC64-NG reads the pages and files that the sites publish for everyone, one at a time, when you open them, and keeps no copies elsewhere. The rules of each site apply. Edicola 8-Bit has given its permission; BMC64-NG has no agreement with the others.

| volume or service | whose it is |
|---|---|
| **Edicola8bit** | [Edicola 8-Bit](https://www.edicola8bit.com) by Sovox, who gave permission to use the magazines of the site |
| **CSDB** | [CSDb](https://csdb.dk), The C64 Scene Database |
| **Plus4World** | [Plus/4 World](https://plus4world.com) |
| **Modland** | [Modland](https://modland.com) |
| **HVSC** | the [High Voltage SID Collection](https://www.hvsc.de) |
| **Zimmers** | [Zimmers.NET](http://www.zimmers.net/anonftp/pub/cbm/) |
| **Archive.org** | the *C64 Rom Collection By Ghostware* on [archive.org](https://archive.org) |
| **C64.COM** | [C64.COM](https://www.c64.com) |
| **Pouet** | [pouet.net](https://www.pouet.net); the files come from the sites where their authors put them |
| **scene.org** | the [scene.org](https://files.scene.org) archive, from the copy on [mirror.netcologne.de](https://mirror.netcologne.de/scene.org/) |
| the SID radio stations | [The SID Station](https://c64radio.com), [DeepSID](https://deepsid.chordian.net) by Chordian, [SLAY Radio](https://www.slayradio.org), [Nectarine](https://scenemusic.net), [SceneSat](https://scenesat.com) |
| the other radio stations | [CVGM.net](https://www.cvgm.net), [CGM UK DemoScene Radio](http://www.lmp.d2g.com), [ModFM](https://www.modules.pl), [Kaaosradio](https://kaaosradio.fi), [Radio PARALAX](https://www.radio-paralax.de) |
| the temperature | [Open-Meteo](https://open-meteo.com) (data under the CC BY 4.0 licence) |

### Thanks

To those who report faults and test on real hardware, something we cannot always do ourselves:

| who | for what |
|---|---|
| **retro8bits** | the reports and requests from #1 to #6, from #9 to #16 and #18: the picture scaling, the presets of the CRT shader and the Pixel Filter, the EasyFlash cartridges, the SID Player and the loading of its files in advance, the favourites, the C128 starting in the right mode, the CMD ROM, the card sharing with Linux and with FTP, **Switch**, the first line of the menu, the memory and the cartridges of the VIC-20, the `.zip` and `.7z` archives, the screenshots, the Kernal that stays with its C64 model |
| **firefly555** | reports #7 and #8, about building from the sources |
| **Demian1969** | request #17, the page in the browser |
| **Nekksys** | request #19, the printer in the menu |
| **Andrea** | the tests with a real 1541 and with a XUM1541 on an Arduino Pro Micro; the data, the patch and the maps of the Tynemouth keyboard |
| **Dario** | the test of the Keyrah V3 on a Raspberry Pi 5 |
| **Francesco** | the loan of the C64 Ultimate for the tests |
| **Papaxx** | the tests of BMC64-NG |
