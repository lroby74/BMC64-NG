# BMC64-NG V1.8 — Guide

**A Commodore computer inside a Raspberry Pi**

Guide to version 1.8 of BMC64-NG (17 December 2026), updated on 23 December 2026.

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
  - [The Commodore 128](#the-commodore-128)
  - [The VIC-20](#the-vic-20)
  - [The Plus/4 and Plus4Emu](#the-plus4-and-plus4emu)
  - [The PET](#the-pet)
- [Files, disks, tapes and cartridges](#files-disks-tapes-and-cartridges)
  - [Finding a file](#finding-a-file)
  - [Favourites](#favourites)
  - [Starting a program](#starting-a-program)
  - [Disks](#disks)
  - [A folder instead of the disk](#a-folder-instead-of-the-disk)
  - [DolphinDOS](#dolphindos)
  - [Real drives](#real-drives)
  - [Tapes](#tapes)
  - [Cartridges](#cartridges)
  - [The REU](#the-reu)
  - [Snapshots](#snapshots)
- [Video](#video)
  - [Resolution and HDMI port](#resolution-and-hdmi-port)
  - [PAL and NTSC without a restart](#pal-and-ntsc-without-a-restart)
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
  - [Voices and sides](#voices-and-sides)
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
- [Speed and cooling](#speed-and-cooling)
  - [CPU and GPU](#cpu-and-gpu)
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

BMC64-NG grows out of **BMC64** by Randy Rossi, who had the idea and made it work. This version brings that idea to the more recent Raspberry Pis, with an up-to-date emulation and many comforts for those who use it every day.

### What it offers

- **The emulation is the real one.** Underneath there is **VICE 3.10**, the Commodore emulator that demo developers use as their reference. Not a simplified rewrite: VICE, whole.
- **Faithfulness comes before comfort.** If the real Commodore did something odd, BMC64-NG does it too. A flaw that the original machine had is not a flaw to repair: it is how it should be.
- **The exact cycle.** From the Pi 4 on, the C64 is *cycle exact*: it reproduces the behaviour of the VIC-II cycle by cycle. Demos and games that push the graphics chip beyond its specifications need it, and a Pi 4 keeps up at its normal clock, without overclocking.
- **Real drives too.** With a XUM1541 adapter you connect a **physical 1541, 1571 or 1581**, even more than one in a chain if they have different numbers, and you read your original disks. A Pi1541 works as well. See [Real drives](#real-drives).
- **The SID in the foreground.** The reSID emulation engine and, from the Pi 4 on, reSIDfp too; a player of `.sid` files, including music written for several SIDs together, up to eight; a radio that plays the music of the SID.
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

**Certified** means tried with all the machines in this guide. The differences that remain between one certified model and another are in the table below. **Supported, with some limits** means that all the machines are there, but the Cycle Exact C64, the reSIDfp engine, the **CRT Shader** and the settings of **Overclocking...** are not. If you are buying a new one, go for a Pi 4 or later.

### The differences between the models

| what | Pi 3 | Pi 4 | Pi 5 |
|---|---|---|---|
| C64 | Standard | Standard and Cycle Exact | Standard and Cycle Exact |
| SID engine | reSID | reSID and reSIDfp | reSID and reSIDfp |
| CRT effect | **Scanlines** | **CRT Shader** | **CRT Shader** |
| HDMI ports | one, normal HDMI | two, micro-HDMI | two, micro-HDMI |
| composite video and headphone jack | yes | Pi 4 B only | no |
| USB DAC | experimental | yes | yes |
| network | Ethernet and WiFi; the 3 A+ WiFi only | Ethernet and WiFi | Ethernet and WiFi |
| power button | no | no; the Pi 400 has **Fn + F10** | yes |
| **CPU Clock** | from -20% to +10% | from -20% to +20% | from -20% to +30% |
| **Overclocking...** | no | yes | yes |

With a single HDMI port, the C128 on the Pi 3 shows one screen at a time. On the Pi 3 the quality of the SID starts from **Fast Resampling**, and **Resampling** cannot be chosen: for tunes with many SIDs set **Sound** > **SID Resampling** to **Interpolation** or **Fast**, which ask for less computing.

### The rest

- **A microSD card** of a well-known brand, from 4 GB up and below 2 TB: BMC64-NG takes about 160 MB, the rest is for your files. It does not need a particular speed class.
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

Everything else is optional: joysticks, gamepads, mouse, USB DAC, XUM1541 adapter, network.

---

## Getting started

### 1. Prepare the microSD card

The card must have **a single FAT32 partition**. If the card held another system, for example Raspberry Pi OS, it has more than one partition: formatting the one you see in Windows is not enough, and the Raspberry may start Linux from what is left. **SD Card Formatter** (by the SD Association) erases everything and makes a single partition. It formats cards larger than 32 GB as exFAT, which does not work: for those, use a program such as FAT32Format.

Leave the cluster size (the allocation unit) that the program suggests, usually 32 KB. **No 512-byte clusters**: the Raspberry would read its boot files in tiny pieces, and a Pi 4 would wait 10 to 45 seconds longer at every power-on.

### 2. Copy BMC64-NG to the card

1. From the releases page, [github.com/lroby74/BMC64-NG/releases](https://github.com/lroby74/BMC64-NG/releases), download the full archive, **BMC64-NG.V1.8.7z** (15.8 MB).
2. Unpack it with 7-Zip and copy **everything inside** to the root of the card. The folders of the machines (`C64`, `C128`, `VIC20`...) and those for your files come with the archive.

### 3. Add the ROMs

The Commodore ROMs **are not in the archive**: they belong to others, and must come from a legal source, for example the folders of the official VICE 3.10 or C64 Forever. Copy them to the folder of the machine **with the exact names** used by VICE.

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
| `DRIVES` | `dos1541-325302-01+901229-05.bin`, `dos1541ii-251968-03.bin`, `dos1570-315090-01.bin`, `dos1571-310654-05.bin`, `dos1581-318045-02.bin`, `dos1551-318008-01.bin` |

The other ROMs that belong to third parties, and the music, are not on the card either: if you have them, you add them.

| what | where it goes | how to choose it |
|---|---|---|
| JiffyDOS, DolphinDOS and other kernals | in the folder of the machine | **Machine** > **ROMs...** > **Load Kernal ROM...** |
| the drive ROM of JiffyDOS or DolphinDOS | in `DRIVES` | **Drives** > **Change ROM...**, then the drive model |
| the CMD ROM for the SuperCPU (`scpu-dos-1.4.bin`, `scpu-dos-2.04.bin`) | in `SCPU64` | **SuperCPU 64** > **Load SuperCPU ROM...**, instead of `scpu64` |
| the CMD drives FD-2000 and FD-4000 | in `DRIVES`, with the names `dos2000-cs-33cc6f.bin` and `dos4000-fd-350022.bin` | **Change Model...**, in the folder of the unit |
| `.sid` files | in `sids` | from the SID Player |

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
| `crt` | presets of the CRT Shader (they are not cartridges, even though they end in `.crt`) |

Inside `disks`, `tapes`, `carts` and `snapshots` there is one folder per machine, for example `disks/C64`: the lists start from there. If you prefer to keep the files in the folder of the machine, for example in `C64/disks`, change **Prefs** > **Look for files in**. The menu reaches any folder of the card anyway.

### 5. Switch on

Put the card in the Raspberry, connect the screen and switch on. After about ten seconds a **PAL Commodore 64** appears on HDMI, at 1080p and 50 Hz.

1. **F12** opens the menu. Move with the arrow keys, ENTER chooses, F12 closes it.
2. **Machine** > **Switch** changes machine and video mode. The Raspberry restarts: **press a key within 15 seconds** to keep the choice, otherwise the previous one comes back.
3. When things are the way you like them, choose **Save settings**: you will find them again at the next power-on.

The menu item **Shortcut Keys...** lists the shortcut keys.

**With a composite television** (Pi 3 and Pi 4 B) do not connect the HDMI screen: picture and sound come out of the jack. The Pi 4 B notices by itself and restarts.

**If the ROMs are missing**, or one has the wrong name, **Emulator failed to start.** appears, with the name of the machine. Cut the power, put the files of the table on the card and switch on again.

### If the screen stays black

- **Try the other HDMI port** and switch on again. The main one is called HDMI0: on the Pi 4 B and on the Pi 5 it is the one closest to the power socket; on the 400, 500 and 500+ keyboards try both.
- **Wait 15 seconds** without touching anything, if you have just changed machine or resolution: everything goes back to how it was.
- **Hold C= and F7 for at least 5 seconds, then release F7.** BMC64-NG saves the disks and the cartridges, goes back to the PAL C64 on HDMI at 720p and restarts. If you release them sooner, only the menu opens. The settings of **Save settings** stay; `config.txt` and `cmdline.txt` are written again.

On a PC keyboard the C= key is the **left CTRL**, or the **SUPER** key with the **Maxi Positional** map. On the C64 keyboard it is its own C= key.

### Power off and restart

With the machine still you can cut the power. **Do not do it while something is being written to the card**: with the light of the drive on, in the seconds after a save, during a copy from the PC. If you power off or restart from the menu, with the keys or with the button, BMC64-NG first finishes saving disks, tapes and cartridges.

| from where | powers off | restarts |
|---|---|---|
| menu, on all models | **System options** > **Power Off BMC64-NG**, then **OK** | **System options** > **Reboot BMC64-NG**, then **OK** |
| keyboard, on all models | **ALT + SHIFT + ESC**, twice | **ALT + ESC**, twice |
| Pi 5 | the button on the board, twice | from the menu or with the keys |
| Pi 500 and 500+ | the power key, twice | from the menu or with the keys |
| Pi 400 | **Fn + F10**, twice | **SHIFT + Fn + F10**, twice |
| C64 keyboard, gamepad | a hotkey or a button set to **Power Off BMC64-NG**, twice | a hotkey or a button set to **Reboot BMC64-NG**, twice |

The first press asks the question, **POWER OFF?** or **REBOOT?**; the **second one, within 5 seconds**, confirms. **ESC** cancels. Choose the hotkeys in the **Keyboard** menu ([The hotkeys](#the-hotkeys)).

If a file cannot be written, the Raspberry stays on and **NOT SAVED** appears; asking again powers off anyway.

### Updating

On the [releases page](https://github.com/lroby74/BMC64-NG/releases) every version has two archives: the full one, for a new card, and the **Update**, with only the files changed since the previous version.

1. If your card is at V1.7, download **BMC64-NG.Update.V1.8.7z**. If it is older, the simplest way is to redo it with the full archive, after putting your files aside. Otherwise copy the Updates of the versions in between one after the other, starting from the oldest, and restart at the end.
2. Copy **everything** inside it to the card, replacing the files that are already there. The kernels are not enough: the Update also has the keyboard maps (the `.vkm` files in the folders of the machines), and with new kernels and old maps some keys do not work.
3. Restart. The first line of **About...** gives the version: *BMC64-NG Ver. 1.8*.

**Your things stay**: the Update never contains the settings (`config.txt`, `cmdline.txt`, `machines.txt`, `user_config.txt`, `wpa_supplicant.conf` and the `settings*.txt` files), your lists (`favourites.txt`, `favmachines.txt`, `playlist.txt`, `radio-sid.txt`), `nas.txt`, `csdb.txt`, the ROMs or your files. If you have edited one of the BMC64-NG keyboard maps by hand, keep a copy of it under another name: the Update replaces it.

**The handiest way is the network**: with **SD Card Sharing...** the card opens from the PC without taking it out of the Raspberry, and even the kernels can be replaced while BMC64-NG is on. Keep the sharing window open until the copy has finished, then choose **Reboot BMC64-NG**. See [The card from your PC](#the-card-from-your-pc).

**A Pi 3 A+ with a card at V1.7 or earlier** also needs `config-pi3.txt`: take it from the full archive, where it is outside the folders, and copy it to the root of the card in place of the one that is there. The old one looks for kernels that no longer exist, and the 3 A+ does not start. The other models do not need it.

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

The first line says what is running: the model, the emulator, the video standard and the output, for example **C64 Cycle Exact PAL 50Hz HDMI 1080p**. The resolution is there from the Pi 4 on: **720p** or **1080p** on HDMI, **768p** with the VGA modes, **576p** and **480p** with composite. On the Pi 3 only the output is written, **HDMI** or **Composite**. If it does not all fit, the less important parts disappear: first the decimals of the Hz, then the resolution, then the model.

Below it are the temperature of the Raspberry's chip, the CPU and GPU clocks, and the date with the time, for example **Thu 17 Dec 2026  11:45:20**. The time comes from the network: until it arrives, the line says **Clock: waiting for network time**. If you have chosen a city, its temperature is to the right of the time ([Time and weather](#time-and-weather)).

### Saving the settings

**Save settings** saves the choices you have made; if you do not save them, the next power-on goes back to the previous ones. Some items save themselves, and in that case this guide says so.

Each machine has its own file in the root of the card: `settings.txt` for the C64, `settings-c128.txt`, `settings-vic20.txt`, `settings-plus4.txt`, `settings-plus4emu.txt`, `settings-pet.txt`, `settings-c64dtv.txt`, and `settings-sidplayer.txt` for the SID Player and the Radio SID. What you save on one machine does not touch the others.

### The status bar

**ALT + O** (the letter O) removes the bar at the bottom and puts it back; **ALT + SHIFT + O** turns on its second line, with temperature, clocks, speed and time.

On the first line, units 8 and 9 have the lights of their drive and the track where the head is, with the half tracks (18.0, 18.5). The lights are those of the real drive:

| drive | lights |
|---|---|
| 1571, 1571CR | two wide bars: the red power light on the left, the green activity light on the right |
| 1581 | two bars: on the right the green activity light; on the left the red one, which the program of the drive turns on and which does not mean that the drive is working |
| 1541, 1541-II, 1570, 1551, the CMD drives and those of the PET | two round ones: the green power light on the left, the red activity light on the right |

Units 10 and 11, and real drives or the Pi1541 on the XUM1541, have no lights in the bar. Next to them are the tape counter and the notices, for example **NO TAPE** or **REU OFF**.

**Prefs** > **Show Status Bar** says when the bar is shown: **Never**, **Always**, or **On Activity**, only while a drive or the tape is working. **Status Bar Padding** moves it away from the edge of the screen.

---

## The machines

| machine | notes |
|---|---|
| **Commodore 64** | **Cycle Exact** (the highest accuracy) or **Standard** (lighter). On the Pi 3 there is only the Standard one |
| **Commodore 64 DTV** | the C64 Direct-to-TV, the joystick with a C64 and its games inside |
| **Commodore 128** | both screens, the 40-column VIC-II and the 80-column VDC; C64 mode and C128 mode |
| **Commodore VIC-20** | with the memory expansions and the cartridges |
| **Commodore Plus/4** | two emulators: the **VICE** one, which also does the C16, the C232 and the V364, and **Plus4Emu** |
| **Commodore PET** | from the 2001 to the 8296, and the SuperPET |
| **SID Player** | the player of `.sid` music |
| **Radio SID** | the radio stations of SID music |

The **C64 GS**, the **C64C**, the **C64 old** and the **SX-64** are models of the Commodore 64: choose them with the item **Model...** of the **Machine** menu. The **SuperCPU 64** is not a machine: it is a cartridge for the C64 and the C128, with its own folder in the main menu.

### Changing machine

**Machine** > **Switch** has one folder per machine. Inside, choose in this order:

1. the **machine**: **VIC20**, **C64**, **C64DTV**, **C128**, **Plus/4**, **PET**, **SID Player** or **Radio SID**;
2. the **emulator**, where there is more than one: **Standard** or **Cycle Exact** for the C64, **VICE** or **Plus4Emu** for the Plus/4;
3. the **standard**: **PAL 50 Hz** or **NTSC 60 Hz**;
4. the **resolution**: **1080p**, **720p**, **768p VGA** and, on the Pi 3 and on the Pi 4 B, **576p Composite** (PAL) or **480p Composite** (NTSC).

A step with only one choice is skipped: on the Pi 3, for example, the C64 goes straight to PAL and NTSC. Once you have chosen, the Raspberry restarts in that machine.

### The Safety timer

After a change with **Switch** the Raspberry restarts and the status bar counts 15 seconds: it is there in case the screen cannot show what you have chosen.

| what you do | what stays |
|---|---|
| you press a key of the keyboard, or a gamepad button that stands for a key (the menu, **Run/Stop**, an assigned key) | the new choice, at the next power-ons too |
| nothing | the previous machine and mode: they come back by themselves, with another restart |
| you power off during the count | at the next power-on the count starts again |

The stick and the fire button of the joystick, and the mouse, do not confirm. During the count the new choice is already written on the card, and the previous one is kept aside in `config.pre` and `cmdline.pre`.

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

**Machine** > **Favourite Machines...** holds up to **16** machines ready to go, each with its video mode. **Add current machine** adds the one that is running, **Add from Switch list...** picks one from the **Switch** folders. ENTER on a favourite opens **Switch to this machine**, **Rename**, **Move up** and **Remove**. The list is in the file `favmachines.txt`.

They also open from a hotkey (**Favourite Machines**, in the **Keyboard** menu). They are not among the functions of the gamepad buttons: there you have **Machine Switch OSD**, which opens the **Switch** folders.

### The Commodore 64

**Machine** > **Model...** chooses the model, **Machine** > **ROMs...** another Kernal, another BASIC or another character generator. The factory setting is a C64C, with the 8580 SID and the new CIA.

The **C64 GS** is the console that only takes cartridges, and like the real console it has no keyboard: you play with the joystick or the gamepad, and **ALT + C** inserts the cartridge. The menu is there, with the video, the sound and the volume, the screenshots, the joysticks, the change of machine and of standard; autostart, the favourites, the drives and the tape are greyed out. The keys that work are in [Where they work](#where-they-work).

### The SuperCPU 64

The **SuperCPU 64** folder of the C64, which on the C128 is called **SuperCPU 64 (C64 mode)**, is right above **Ram Expansion Unit (REU)**:

- **SuperCPU 64** inserts or removes it: as with the real one, the machine restarts from power-off. Inserting it detaches the cartridge that was there; another one can be attached afterwards, behind its pass-through port.
- **Load SuperCPU ROM...** chooses the ROM: the free `scpu64` of VICE, or the real CMD one (`scpu-dos-1.4.bin`, `scpu-dos-2.04.bin`). Without a ROM the SuperCPU does not turn on.
- **JiffyDOS Switch** and **Turbo Switch (20 MHz)** are the two switches of the cartridge, and they work at once.

From the Pi 4 on it runs at full speed. The Pi 3 uses it with the Standard C64, the only one it has: there is nothing to choose.

**What it goes together with**: the REU stays on next to the SuperCPU, and you use both at the same time. The tape recorder and the snapshots do not work with the SuperCPU on. Like the real one, the SuperCPU does not work with everything: many games, and freezers such as the Action Replay, use instructions that its processor does not have, or rely on different timings. Turn it on for the programs made for it. With the CMD ROM, autostart puts programs straight into memory. On the C128 it only works in C64 mode, and the 80-column screen and CP/M need the SuperCPU off.

### The Commodore 64 DTV

With the `dtvrom.bin` of your DTV in the `C64DTV` folder, or chosen with **Machine** > **ROMs...** > **Load DTV Flash ROM...**, the DTV starts with its own games menu. Without it, it starts like a C64, in BASIC.

**Autostart Prg/Disk...** runs your files too, including `.prg` files larger than 64 KB, up to the 2 MB of the DTV memory. The real DTV has neither a cartridge port nor a tape recorder, and here those folders are not there.

To reach BASIC by hand, hold **CTRL** while the DTV starts. On a PC keyboard the CTRL of the Commodore is **TAB** with the **Positional** and **Symbolic** maps, the **left CTRL** with **Maxi Positional**; on a real C64 keyboard it is its own CTRL.

### The Commodore 128

- **The two screens**: see [The two screens of the C128](#the-two-screens-of-the-c128).
- **The right mode for each program**: autostart looks at the file and chooses by itself. A `.prg` that loads at `$0801` starts in C64 mode, one at `$1C01` or `$4001` in C128 mode; a disk with the C128 boot sector starts in C128 mode. After a reset, hard or soft, the machine goes back to C128 mode.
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
| `UNEXP`, `UNEXPANDED` | nothing: only the 5 KB of the machine |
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

For example `Gorf (8K).prg` turns on 8 more KB, and at the bottom **MEMORY +8K** appears. **Memory** > **Set from file name** turns the automatic choice off. A hard reset puts the memory back as it was before the autostart.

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
| **Load .PRG File...**, which loads without running | not there | yes |
| cartridges, tapes, snapshots, modem | yes | yes |
| SID Card, drive sounds, XUM1541, **PRG loading**, **Autostart Warp**, **Create empty Disk**, **Default disk**, **Flush disk writes**, **Mapping Editor...**, **Autofire** | yes | not there |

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
- **Looking inside**: **right** on an image (D64, T64, TAP...) shows the programs it contains, and ENTER on one of them starts it. ENTER on a text file shows it, up to 8 KB.
- **Renaming and deleting**: **F2** renames, **F8** or **DELETE** deletes after a confirmation; a folder is deleted with everything inside it. The files that the machine is using and the boot files of the Raspberry cannot be touched.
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

**.zip and .7z archives open like folders** on the card, on the USB sticks and on the NAS; not on the floppies. What a game saves to a disk inside an archive goes back into the archive; if that fails, the disk ends up in the `ARCHIVI-NON-SALVATI` folder. Inside an archive you cannot rename or delete. An archive larger than 64 MB, or a file larger than 32 MB, does not open, and a notice says so; the same goes for encrypted archives and for those inside other archives. In the Internet volumes `.zip` files open like folders too, but nothing is saved.

### Favourites

In a list of files **F4** adds the file under the cursor to the favourites, or removes it; a star on the right marks the ones that are there. **ALT + F**, or the item **Favourites...**, opens the list: ENTER starts the chosen one, **F4**, **F8** or **DELETE** remove it.

- **Sort A-Z** and **Sort Z-A** put the list in order. **SPACE** picks up a line, **up** and **down** move it, **SPACE** drops it.
- Each machine has its own list, up to 200 files, in the file `favourites.txt` of its folder: you can also write it by hand, one path per line.

### Starting a program

**ALT + A**, or the item **Autostart Prg/Disk/Crt/Tape...**, starts the file you choose by itself. The name of the item gives the formats of the machine:

| machine | programs | disks | cartridges | tapes |
|---|---|---|---|---|
| C64, C128, VIC-20, Plus/4 (VICE) | yes | yes | yes | yes |
| C64 and C128 with the SuperCPU on | yes | yes | yes | no |
| C64 DTV, Plus4Emu | yes | yes | no | no |
| PET | yes | no | no | no |
| C64 GS | no | no | only with **ALT + C** | no |

- **Autostart Warp** does the loading at full speed.
- **PRG loading** says how a `.prg` starts. **Via disk image**, the factory setting, puts it on a disk in unit 8. **Direct to RAM** puts it straight into memory; this also happens by itself if unit 8 is off, or if on the DTV the program is larger than 64 KB.
- **The right joystick**: if the file name has **(J1)** or **(J2)**, for example `Giana Sisters (J2).d64`, the joystick goes to that port by itself. A hard reset puts the ports back as they were.

The disk of **Via disk image** is a file in the root of the card, one per machine: `autostart-C64.d64`, `autostart-C128.d64`, `autostart-VIC20.d64`, `autostart-PLUS4.d64`, `autostart-PET.d64` and `autostart-C64DTV.d64`. It is made again at every start: you can delete it whenever you like.

**Warp**, with **ALT + W**, makes the machine run as fast as it can: use it to skip long loading times.

### Disks

There are four units: **8**, **9**, **10** and **11**. Each one has a folder in the **Drives** menu, with **Attach Disk...** and **Detach Disk**. With the keys: **ALT + 8** and **ALT + 9** attach, with SHIFT they detach.

**The formats**: `.d64`, `.d67`, `.d71`, `.d80`, `.d81`, `.d82`, `.d1m`, `.d2m`, `.d4m`, `.g64`, `.g71`, `.p64`, `.x64`. Two more can be attached but not created here: `.g41`, another name for `.g64`, and `.dhd`, the CMD HD hard disk, which needs that drive model and its ROM. The `.nib` files, the low-level copies made by nibtools, are chosen like the others: BMC64-NG makes a `.g64` copy in the `nib-g64` folder and attaches that. The copy is made again every time you attach the `.nib`: if a game has to save, attach the `.g64`.

**The models**: **Change Model...** chooses the drive of each unit, among those that the machine can have and whose ROM is in the `DRIVES` folder: 1541, 1541-II, 1570, 1571, 1571CR, 1581, the CMD FD-2000, FD-4000 and HD, the 1540 of the VIC-20, the 1551 of the Plus/4, the drives of the PET. **None** removes the drive, **Real drive** is a real drive ([Real drives](#real-drives)). **Change ROM...** changes the ROM of a model.

The drive has its own processor and its own program, like the real one (**True Drive Emulation**): fast loaders and copy protections need it. **Drive sound emulation**, in **Prefs**, lets you hear the motor, the head, and the disk going in and out.

**An empty disk**: **Drives** > **Create empty Disk**, choose the format, then the folder and the name. BMC64-NG adds the extension.

**A disk already attached at power-on**, in two ways:

- **Drives** > **Default disk**: **Disk image** chooses the image, **Drive** the unit. Save it with **Save settings**.
- **Drives** > **Keep disks at boot**: with **Yes** on a unit, **Save settings** remembers the disk attached at that moment, even from a USB stick.

If both apply to the same unit, the second one wins.

**When the card is written**: **Prefs** > **Flush disk writes**. With **On write**, the factory setting, what the game saves goes to the card shortly after the drive has finished. With **On detach** it goes there when you detach the disk: try it if a game stutters right after saving. **On write (log)** does the same as **On write** and writes it to `vice.log`. The **Flush Disks** function of the [hotkeys](#the-hotkeys) does it at once.

### A folder instead of the disk

With **IEC FileSystem** on, in the folder of the unit, the machine sees the folder chosen with **Select IEC Dir...** as a disk. It is there on the C64, C64 DTV, C128, VIC-20, Plus/4 and Plus4Emu; not on the PET.

- **It does**: `LOAD`, `SAVE`, the directory with `LOAD"$",8`. A subfolder opens with `OPEN 15,8,15,"CD:NAME":CLOSE 15`; in the same way, `CD` with the left arrow goes back up, `MD:NAME` makes a folder and `RD:NAME` removes it. A reset goes back to the folder chosen in the menu.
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

A **XUM1541** adapter on USB connects a real 1541, 1571 or 1581, or a Pi1541, to the Raspberry. It works on the C64, C64 DTV, C128, VIC-20 and Plus/4 with VICE; the PET and Plus4Emu do not use it. BMC64-NG is tested with a ZoomFloppy; a XUM1541 made with an Arduino Pro Micro works too, and takes about ten seconds to be found after a power-on.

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
- **Real Drive Fast Loading**, on from the factory, is the fast loader. It works with a 1541 alone on the cable. With another drive switched on, **FAST OFF: DRIVE 9 ON BUS TOO** appears and the file loads at normal speed.

**Limits.** Games that bring their own loader into the drive cannot work through the adapter, which does not have the wires they use: **FAST STOP** appears, and a reset puts everything right. If the XUM is not there, **NO XUM FOUND** appears and the drive stays the one it was. If the drive is switched off, the machine answers DEVICE NOT PRESENT; when you switch it on, the first LOAD finds it.

### Tapes

**ALT + T**, or **Tape** > **Attach tape image...**, attaches a `.tap` or `.t64` tape; **ALT + SHIFT + T** detaches it. A `.tap` is a real tape, and you control it like the recorder: with ALT and the arrows ([The tape](#the-tape)) or from **Tape** > **Datasette controls (.tap)...** A `.t64` is a container of programs without the tape: it loads, and the controls are not needed. The tape counter is in the status bar. **Tape** > **Create empty Tape...** makes an empty tape.

**Prefs** > **Tape sound emulation** lets you hear the tape loading.

### Cartridges

**ALT + C** inserts a `.crt` or `.bin` cartridge, **ALT + SHIFT + C** detaches it. In the menu it is the **Cartridge** folder. The PET and the C64 DTV have no cartridge port.

- **Finding it again at power-on**: **Cartridge** > **Set current cart default** saves the present situation, with or without a cartridge. It saves itself.
- **EasyFlash**: what the game writes goes back to its `.crt` by itself, when you detach the cartridge, power off or change machine; **Cartridge** > **Save EasyFlash Now** does it at once. With **EasyFlash Write CRT** off the file is never touched by itself. With **EasyFlash Optimize CRT** on, the saved file leaves out the empty blocks.
- **Magic Desk Plus**: the memory of the cartridge stays in two files next to the `.crt`, `.srm` and `.eep`. **Save Magic Desk Plus Now** and **Auto-save Magic Desk Plus**, in the same folder, decide when.

**To save, the cartridge must be in a place that can be written**: the card, a USB stick, the NAS. From an Internet volume the game starts, but it does not save, and a notice says so: to save, copy the `.crt` to the card.

### The REU

The REU is the memory expansion of the C64 and the C128. **ALT + E** turns it on and off. Choose the size in **Ram Expansion Unit (REU)** > **Memory Size**: 128, 256 or 512 KB, 1, 2, 4, 8 or 16 MB. **ALT + SHIFT + E** switches between the two most used ones, 512 KB and 16 MB. The new size applies from the reset, and the bar reminds you with **RESET TO USE**.

- **The .reu images** of games and demos go in the `reu` folder: **ALT + 0** (zero) loads one, **ALT + SHIFT + 0** detaches it.
- **Auto-save image**, in the **Ram Image (optional)** folder, rewrites the file with what the REU holds when you power off, restart or change machine. For games leave it off, as it is from the factory. **Save image now** and **Save image as...** do it by hand.
- **Together with a cartridge**: the REU stays on with the cartridges that do not use its addresses (`$DF00`-`$DFFF`), such as Magic Desk, Ocean and GMod2, and with the SuperCPU. With the others, such as Action Replay and Final Cartridge, only one stays attached, the last one you chose.

### Snapshots

In the **Snapshots** folder of the menu, **Save Snapshot...** saves the state of the machine, including memory, chips, ROMs and attached disks, and **Load Snapshot...** takes it up again from there. The files are in the folder of the machine inside `snapshots`.

- All the machines have them, the DTV and Plus4Emu too, except the PET. They do not work with the SuperCPU on.
- A real drive on the XUM1541 is not part of the snapshot: its disk and its head stay where they are.
- They are made for programs: in the SID Player and in the Radio SID they do not take up the playlist or the station.

---

## Video

The items in this chapter are in the **Video** menu. On the C128, those that concern the picture are split into the **VICII** and **VDC** folders, one per screen.

### Resolution and HDMI port

- **HDMI Resolution** switches between **720p** and **1080p** for the machine that is running, after a restart. The item is not there with composite and with VGA.
- **Main HDMI Output** (Pi 4 and Pi 5) chooses which of the two ports carries the main screen, and with it the HDMI sound. If there is no monitor on that port at power-on, the screen goes to the other one.
- A 4K television connects to either of the two ports.

### PAL and NTSC without a restart

**System Mode**, the first item of the **Video** menu, goes from **PAL 50 Hz** to **NTSC 60 Hz** and back while the machine is on. **ALT + H** does the same from the keyboard, except on the C64 GS, where there is only the menu item.

| machine | what happens |
|---|---|
| C64 and C64 GS in **Cycle Exact**, Plus/4 with VICE | the program stays in memory and carries on |
| C64 and C64 GS in **Standard** (always, on the Pi 3), C128, C64 DTV, VIC-20, Plus4Emu | the machine restarts, and the program in memory is lost |
| PET, SID Player, Radio SID | the item is not there, and **ALT + H** does not work |

**The screen** follows the machine on HDMI at 720p and at 1080p, on the Pi 4 and on the Pi 5. In the other cases (the Pi 3, composite, VGA, two monitors on the C128) it stays as it is until the next start, and the picture adapts.

**When the change stays.** You see the new standard at once; it is written to the card only when you confirm it:

| if | what happens |
|---|---|
| **Safety timer (15s)** is on, and you press a key within 15 seconds | the change stays, at the next power-ons too: **SYSTEM MODE SAVED** |
| **Safety timer (15s)** is on, and you press nothing | the machine goes back to the previous standard by itself, without a restart; nothing has changed on the card |
| **Safety timer (15s)** is off | the change stays at once |
| **SYSTEM MODE UNTIL RESTART** appears | **Switch** does not have the same machine with the other standard: the change lasts until you power off |

### The picture

- **Aspect 4:3** and **Aspect 16:9** choose the proportions; **ALT + \\** goes from one to the other. They are not there with composite: the television sets the proportions.
- **H Center**, **V Center**, **H Border**, **V Border**, **H Stretch Factor** and **V Stretch Factor** move, crop and stretch the picture. **Next H Integer Scale** and **Next V Integer Scale** enlarge it by a whole number of times, so that the pixels are all the same.
- **Color Adjustments...** sets brightness, contrast, gamma, tint and saturation. **Color Palette** changes the colour palette.

**Scaling Interpolation** says how the picture is enlarged:

| choice | effect |
|---|---|
| **On** (factory setting) | soft |
| **Low** | sharp, with the steps slightly smoothed |
| **Off** | hard-edged pixels |

On the Pi 3 **Low** and **On** do the same thing. With the **CRT Shader** on, the shader draws the picture, and **Low** counts as **On**: to use it, turn the shader off.

**Pixel Filter** rounds the steps of the diagonals before enlarging: **Scale2x** without mixing the colours, **HQ2X** by blending them. The factory setting is **Off**, because the real Commodore does not do it. With the filter on, the **CRT Shader** does not work; the filter is not there with composite. On the Pi 3 and on the Pi 4 it works for all the machines. On the Pi 5 it works for the C64, the Plus/4 and the 40-column screen of the C128: pictures wider than 384 pixels, such as the 80 columns, stay as they are.

### The CRT effect

**CRT Shader** (Pi 4 and Pi 5) imitates a tube television: scanlines, phosphor mask, bloom, curvature and more. Turn it on with **Enable CRT Shader?**. Each effect has its own folder, for example **Scanlines**, **Phosphor Mask**, **Bloom** and **Geometry**. The more effects you turn on, the harder the GPU works: when it cannot keep up, the shader draws a smaller picture and enlarges it, and it looks a little softer. If the speed drops below 100%, turn some effects off.

- **Preset** chooses a ready-made setting: **Default**, **All on**, **Faint scanlines** (almost invisible scanlines) and **No scanlines** (a clean picture).
- **Save as preset...** saves your own in a file of the `crt` folder. If you choose another preset with unsaved changes, the menu asks what to do with them. The preset files end in `.crt` like cartridges, but they are not cartridges.
- **ALT + SHIFT + +** and **ALT + SHIFT + −** raise and lower the scanlines; if the shader is off, they turn it on.

On the Pi 3, instead of the shader, there is **Scanlines**, from 0 to 100.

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

On the Pi 3 and on the Pi 4 B the picture also comes out of the 3.5 mm jack, with a 4-pole AV cable, for tube televisions. In **Switch** each machine has **576p Composite** in the **PAL 50 Hz** folder and **480p Composite** in the **NTSC 60 Hz** folder. These are the names in the menu: the signal that comes out is that of the Commodores, non-interlaced, with 288 lines in PAL and 240 in NTSC. The picture settings of composite are separate from those of HDMI. The shader is not there with composite.

**On the Pi 4 B, HDMI and composite are never on together**, and at power-on the connected screen decides:

- if there is no HDMI television, composite comes out;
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

The DAC is used only with **USB DAC**: with the other choices it stays silent even if it is connected. You can also connect it while the machine is on: the sound moves to it by itself, and goes back to HDMI when you unplug it. DACs with 16 or 24 bits, mono, stereo and with more channels all work. The Bluetooth of the Raspberry is not used; for Bluetooth headphones use a USB transmitter that shows up as a sound card, with **USB DAC**.

**ALT + +** and **ALT + −** set the volume, **ALT + M** mutes it. 100% is the sound as it is, without amplification.

### The SID

| item of the **Sound** menu | what it chooses |
|---|---|
| **SID Model** | **6581**, the chip of the first C64s, **8580** or **8580 + Digi Boost**, which lets you hear sampled sounds |
| **SID Engine** | **ReSid**, the factory setting, or **ReSIDfp**, more faithful and heavier (Pi 4 and Pi 5) |
| **SID Filter** | turns on the filter of the chip |
| **SID Resampling** | the quality of the conversion of reSID: **Resampling**, the factory setting, and **Fast Resampling** are the most faithful; **Interpolation** and **Fast** cost the Raspberry less. On the Pi 3 it starts from **Fast Resampling** |
| **Dual SID**, **SID2 Address**, **SID2 Model** | the second SID, its address and its model. The address goes from `$D400` to `$D7E0` and from `$DE00` to `$DFE0`, in steps of `$20`; choose the one the program looks for, often `$D420` or `$D500` |
| **Channels** | **Stereo**, each SID on its own side, or **Mono** |

When you change engine, model or quality the sound stops for a few seconds, the time it takes to rebuild the filters: the status bar says **SID: WAIT UP TO 15S**. In the SID Player it can take up to 20 seconds, and the notice is in the bottom line.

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

The other items are like those of the SID of the C64: **SID Card Model**, **SID Card Filter**, **SID Card Engine** (reSIDfp is there on the Pi 4 and on the Pi 5) and **SID Card Resampling**. **Channels** set to **Stereo** puts the machine on the left and the SID on the right. On the VIC-20 **SID Card Clock** chooses between the clock of the VIC-20 and that of the C64.

### The sounds of the drive and of the tape recorder

**Prefs** > **Drive sound emulation** and **Tape sound emulation** turn them on, each with its own volume. They are not in Plus4Emu.

---

## The SID Player

The player plays `.sid` files, including those written for several SIDs, up to eight. From the Pi 4 on the music runs on a Cycle Exact C64, on the Pi 3 on a Standard one. There are two ways to get to the player:

- **ALT + S** from a C64, or **SID Player** > **Load .SID file...**: it opens the list of the `sids` folder. **ALT + SHIFT + S** stops the music and goes back to the C64.
- **Machine** > **Switch** > **SID Player**: the Raspberry becomes a music player, and stays one at the next power-ons too. From the list of tunes **ESC** goes to the main menu. Go back to the C64 with an item of the **C64** folder of **Switch**. It has its own settings, separate from those of the C64.

**File and tune** are two different things: a `.sid` file can hold several tunes (games usually have a few). In this guide the **file** is the `.sid`, a **tune** is one of the pieces inside it.

### Playing

| keys | what they do |
|---|---|
| **left** and **right** | the previous file and the next file, of the playlist or of the folder |
| **ALT + left** and **ALT + right**, or **ALT + ,** and **ALT + .** | the previous tune and the next tune, in the same file |
| **,** (comma) and **.** (full stop) | 10 seconds back and 10 forward in the tune; pressed several times they add up |
| **up** and **down**, or **ALT + +** and **ALT + −** | the volume |
| **P** | pause, and again to resume |
| **M** | mute |
| **R** | a random file |
| **S** | switches between reSID and reSIDfp (Pi 4 and Pi 5) |
| **V** | shows and hides the VU meters |
| **T** | shows and hides the time |
| **N** | shows and hides the name of the tune |

When you change file, tune or engine, **up to 20 seconds** can pass before the music starts again: at the bottom you see, for example, **NEXT FILE: WAIT UP TO 20S**. There is no wait with files already in memory: **Preload next/prev file** and **Preload whole folder**, in the **SID Player** folder, read the nearby files and the whole folder in advance, and are on from the factory. The other combinations with ALT are in [The same combination in three places](#the-same-combination-in-three-places).

With the **joystick**: right and left change file, Fire + right and left change tune, up and down set the volume, Fire alone pauses.

**With the C64 keyboard**, which has two CRSR keys instead of four arrows:

| keys | what they do |
|---|---|
| **CRSR right** | the next file |
| **SHIFT + CRSR right** | the previous file |
| **C= + CRSR right** | the next tune |
| **C= + SHIFT + CRSR right** | the previous tune |
| **CRSR down** | turns the volume down |
| **SHIFT + CRSR down** | turns the volume up |

### Voices and sides

The VU meters have one bar for each voice; below are the number of the SID, its model and the side it comes out of, for example **1 8580 L**.

| keys | what they do |
|---|---|
| from **1** to **9** | turn a voice off and on again: 1-3 belong to the first SID, 4-6 to the second, 7-9 to the third |
| **0**, **−** and **+** | the three voices of the fourth SID |
| **ALT + 1**...**ALT + 4** | turn a whole SID off and on again |
| **F1**...**F4** | move a SID: to the left (**L**), to the centre (**C**), to the right (**R**) |

Mind **F4**: in the player it moves the fourth SID, in the lists of files it adds the `.sid` to the [playlist](#the-playlist).

With tunes for more than four SIDs there are 24 bars, and they are narrower. The keys **ALT + 1**...**ALT + 8** and **F1**...**F8** work for all eight SIDs; single voices cannot be turned off. On the C64 keyboard F2, F4, F6 and F8 are made with SHIFT.

At the start the sides are these, and those you change last as long as you stay in the player:

| SIDs in the tune | on the left | in the centre | on the right |
|---|---|---|---|
| 1 | none | 1 | none |
| 2 | 1 | none | 2 |
| 3 | 1 | 2 | 3 |
| 4 | 1, 2 | none | 3, 4 |
| 5 | 1, 3, 5 | none | 2, 4 |
| 6 | 1, 3, 5 | none | 2, 4, 6 |
| 7 | 1, 3, 5, 7 | none | 2, 4, 6 |
| 8 | 1, 3, 5, 7 | none | 2, 4, 6, 8 |

With **Sound** > **Channels** set to **Mono** there are no sides.

Each SID plays with the model written in the file, 6581 or 8580; where the file does not say, **SID Model** applies. Tunes for more than four SIDs always start with reSID: with reSIDfp, the **S** key, a Pi 4 that is not overclocked cannot keep up.

### The playlist

In a list of `.sid` files **F4** adds the file under the cursor to the playlist, or removes it. **SID Player** > **Play list...** shows it: ENTER plays from that file on, and after the last one it starts again from the first. It is put in order like the [favourites](#favourites), holds up to 500 files and is in the file `playlist.txt` in the root of the card.

**How long a tune lasts** is written in the file `Songlengths.md5` of the High Voltage SID Collection, if it is in the `DOCUMENTS` folder of the collection or next to the `.sid` files. If it is missing, **Default tune length** applies, 3 minutes from the factory.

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
| **ALT + S** | the list of the stations | the same |
| **ALT + C** | the list of the capitals, for the temperature | the same |
| **1** and **2** | turn the left and the right channel off and on again | turn the first two voices off and on again |
| from **3** to **9**, **0**, **−** and **+** | do not work | turn the other voices off and on again, as in the SID Player |
| **ALT + 1**...**ALT + 4** (up to **8**, in tunes for more than four SIDs) | do not work | turn a SID off and on again |
| **S** | does not work: **ENGINE: SID STATIONS ONLY** | switches between reSID and reSIDfp |

The keys of the player that change tune say **NOT IN THE RADIO** here.

With the joystick: right and left change station, up and down the volume, Fire pauses.

### The stations

BMC64-NG already has 24:

- **five SID radio stations**: The SID Station, DeepSID Infinity Radio, SLAY Radio, Nectarine Demoscene Radio, SceneSat Radio;
- **five that also play Amiga and console music**: CVGM.net, CGM UK DemoScene Radio, ModFM, Kaaosradio Chiptune, Radio PARALAX;
- **fourteen from the High Voltage SID Collection**: the games, the demos and twelve composers (Rob Hubbard, Martin Galway, Ben Daglish, David Whittaker, Chris Huelsbeck, Tim Follin, Jeroen Tel, Matt Gray, Jonathan Dunn, Reyn Ouwehand, Laxity, JCH).

DeepSID and the HVSC ones are SID stations: they pick a random tune of the collection. The other nine are MP3: the radio waits for six seconds of music before it starts, so that it can bridge the moments when the network slows down.

**Your own stations** go in `radio-sid.txt`, in the root of the card, one per line, up to **40 in all** with the 24 that are already there:

```text
Name of the station|http://address/of/the/radio
Moon|HVSC:/MUSICIANS/M/Moon/
```

After another vertical bar you can put a backup address. MP3 stations over HTTP work, those over HTTPS or in AAC do not. The second form plays a folder of the HVSC. Yours come after the others: with only one, the last is **STATION 25 OF 25**.

### The screen

At the top the title and the station, then the date, the time and the format: **MP3** with the quality in kbit per second, for example **MP3 256K**, or the standard of the C64, for example **PAL 50Hz**. The MP3 stations show six frequency bands per channel (100, 250, 630, 1,600, 5,000 and 20,000 Hz), the SID ones the voices of the chip and the time of the tune. At the bottom is the temperature of your city, if you have chosen it with **Weather city** ([Time and weather](#time-and-weather)).

---

## Joysticks, mouse and keyboards

### Joysticks and gamepads

The **Joyports** menu says what is on **Port 1** and on **Port 2**. **ALT + J** swaps the two ports.

| choice | what is on the port | machines |
|---|---|---|
| **USB Gamepad 1**...**4** | a USB gamepad | all |
| **GPIO Bank 1** and **2** | a joystick connected to the pins of the Raspberry. The type of wiring is chosen in the **GPIO** folder of the main menu, item **Config** | all |
| **CURS + SPACE**, **CURS + LCTRL** | the arrow keys of the keyboard; fire is SPACE or the left CTRL | all |
| **NUMPAD 64825** | the numeric keypad: 8 up, 2 down, 4 left, 6 right, 5 fire | all |
| **NUMPAD 17930** | the numeric keypad: 9 up, 3 down, 7 left, 1 right, 0 fire. It is the layout of port 1 of the Keyrah | all |
| **Custom Keyset 1** and **2** | the keys you choose, with **Configure Keyset 1...** and **2...**, in the same menu; **PotX** and **PotY** are the second and third button | all |
| **USB Mouse**, **USB Mouse (MicroMys)** | a mouse, not a joystick: [The mouse and the spinner](#the-mouse-and-the-spinner) | all except Plus4Emu |
| **USB Spinner (Paddle)** | the wheel as a paddle, not a joystick | C64, C128 and VIC-20 |

**The buttons of a gamepad**: **Configure USB Gamepad 1...** (and 2, 3, 4).

- **Mapping Mode** set to **Automatic** uses the right profile for the pads it knows (Xbox 360, M30, Nintendo Switch Pro) and a generic one for the others. XInput pads of other brands work too.
- With **Custom** you decide: **Assignments by Button...** gives a function to a button, **Assignments by Function...** a button to a function, **Clear a Button...** removes it. **Reset to Default Bindings** goes back to **Automatic**.
- Besides the joystick, a button can open the menu, attach disks and cartridges, take a screenshot, open **Machine Switch OSD** or **SID Player OSD**, restart or power off.
- **POT X** and **POT Y** are the second and third button of the joysticks that have them. The numbers that the game reads at rest and with the button pressed are set with **Up Value** and **Down Value**: 255 and 0 from the factory. **Hat+POTX/Y Paddles** uses the analogue sticks as paddles.

The choices are saved with **Save settings**. The receiver of the **8BitDo M30 2.4G** can show up as a Switch pad, with the wrong buttons: hold Home and down on the D-pad for 5 seconds, until the LEDs flash.

**Autofire** makes the port fire by itself while you hold the button: **Slow**, about 7 shots per second, or **Fast**, about 14.

**Joysticks on the user port** (C64, C128, VIC-20, PET and Plus/4 with VICE): **Userport Joystick Adapter**, with **Enable** and **Adapter Type**. The types that the machine cannot have are greyed out. The **V8** adapter takes eight joysticks, for the programs written for it: **Port 3** and **Port 4** are the first two, the other six are in the **V8 Ports 5-10** folder.

### The keyboard on the screen

With a gamepad and no keyboard you can still type, with the Commodore keyboard drawn on the screen. All the machines have it except the PET.

1. **Joyports** > **Configure USB Gamepad 1...** > **Mapping Mode** set to **Custom**, then **Assignments by Button...**: choose a button and give it **Virtual Keyboard**. Save with **Save settings**.
2. With the machine running, that button opens the keyboard, and closes it again.
3. The D-pad or the stick moves the cursor over the keys, **fire** presses the chosen one. SHIFT, C= and CTRL stay down until the next press, so you can make combinations.

While the keyboard is open the joystick moves it, not the game. **Prefs** > **Keyboard Transparency %** makes it more or less transparent.

### The mouse and the spinner

Set **Port 1** or **Port 2** to **USB Mouse**. In the **Mouse** menu, **Type** says which mouse the program sees (1351 from the factory, 1350, NEOS, Amiga, Atari CX-22, Atari ST, SmartMouse, MicroMys) and **Sensitivity (%)** how much it moves.

**USB Spinner (Paddle)** uses the wheel of a USB mouse, or a spinner such as that of the TAITO EGRET II mini panel, as a paddle: any button is the button of the paddle. **Spinner Sensitivity** goes from 25% to 400%. The mouse and the spinner cannot be used together.

### The PC keyboard

In the **Keyboard** menu, **Mapping** decides how the keys of the PC become those of the Commodore:

| choice | what it does | machines |
|---|---|---|
| **Positional** | each key counts as the one in the same place on the Commodore | all |
| **Symbolic** | each key gives the sign printed on it. The item **Layout** says which country the keyboard is from: **US**, **Italiana**, **British** or **Deutsch** | all |
| **Maxi Positional** | the layout of the C64 keys. The C= key is **SUPER**, CTRL is the left CTRL | all. On the PET the item has the name of the model, for example **PET 8032 (C64 Keys)** |
| **Custom** | your own map | all except Plus4Emu |
| **PETSCIIBOARD** | the PETSCIIBOARD keyboard: each key gives what is written on it. The C= key is the left CTRL, CTRL is the right CTRL or ALT | C64 and C64 DTV |
| **Keyrah V3** | the C64 keyboard with that adapter | C64 and C64 DTV |
| **Tynemouth** | the C64 or C128 keyboard with that adapter | C64, C64 DTV, C128, VIC-20 and Plus/4 with VICE |

**Mapping Editor...** makes your own map, with **Mapping** set to **Custom**: on the line of a Commodore key press ENTER and then the PC key. SHIFT + ENTER adds another one; BACKSPACE or DELETE removes the one shown, with SHIFT all of them. **Save & Apply** saves it in the file `user_pos.vkm` of the folder of the machine, **Restore Defaults...** goes back to **Positional**. There is one map per folder: the one in `C64` applies to the Standard C64, to the Cycle Exact one and with the SuperCPU; the C64 DTV, the C128 and the other machines have their own.

The keys that do not exist on the PC, from the factory:

| Commodore key | PC key |
|---|---|
| **C=** | left CTRL (SUPER with **Maxi Positional**) |
| **CTRL** | TAB (left CTRL with **Maxi Positional**) |
| **RESTORE** | PRINT SCREEN or PAGE UP; the Plus/4 and the PET, like the real ones, do not have it |
| **RUN/STOP** | ESC |
| **SHIFT LOCK** | CAPS LOCK |
| **£** | the < > key next to the left SHIFT, with **Positional** |

The **Restore key** line of the **Keyboard** menu says which keys make RESTORE. **Caps Lock LED** chooses the Caps Lock light: it follows SHIFT LOCK, or is always on or always off.

**On the PET** the map follows the keyboard of the model, graphics or business, and **Positional** and **Symbolic** are the same. The signs that the PET does not have give what they give on the C64.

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

### The hotkeys

The C64 keyboard has neither ALT nor a power key. That is why the **Keyboard** menu has 24 hotkeys, from **C= + F1 Hotkey** to **C= + F12 Hotkey** and from **CTRL + F1 Hotkey** to **CTRL + F12 Hotkey**. You can give each one a function: the menu, warp, attaching a disk or a cartridge, **Switch**, the favourite machines, the SID Player, sharing the card, the restart, the power off and others.

- From the factory **C= + F7** and **CTRL + F7** open the menu, the others are free and reach the machine.
- On the C64 keyboard the even keys are made with SHIFT: **CTRL + SHIFT + F1** counts as **CTRL + F2**. Use CTRL rather than C=: C= and SHIFT together change the character set.
- The reset from a hotkey, or from a gamepad button, asks for confirmation: **Prefs** > **Confirm Reset from Emulator** removes the question.
- **SID OSD** opens a panel with the SID items while the music plays.
- They are saved with **Save settings**.

---

## The network

### Turning the network on

In the **Network** menu, **Network Device** chooses **Off**, **Ethernet** or **WiFi**.

**WiFi**, in the **WiFi Settings** folder:

1. **WiFi SSID** looks for the networks and lists them with their signal: choose yours.
2. **WiFi Security**: **WPA-PSK** if the network has a password, **None** if it is open.
3. **WiFi Country Code** is the country you are in: type the two letters, for example `GB`.
4. **Enter Password & Reboot** opens the last window. If the network has a password, type it in the **WiFi PSK** field: while you type, it is shown in clear. If the network is open, **leave the field empty**.
5. **Save & Reboot**: the Raspberry restarts connected. From then on the passwords are shown as asterisks.

**If a file of the WiFi chip is missing**, the window says which one. Take it from the `firmware` folder of the full archive, copy it to the `firmware` folder in the root of the card and restart the Raspberry.

**The address**: **IP Address Mode (reboot)** set to **DHCP**, the factory setting, gets it from the router; set to **Static**, you type it in **Static IP**, **Netmask**, **Gateway** and **DNS**.

**The network name** tells the model. BMC64-NG gives the same name to the router, to Windows and to the sharing window:

| model | name |
|---|---|
| Pi 3 B, 3 B+ and 3 A+ | `BMC64-NG` |
| Pi 4 B | `BMC64-NG-4` |
| Pi 400 | `BMC64-NG-400` |
| Pi 5 | `BMC64-NG-5` |
| Pi 500 | `BMC64-NG-500` |
| Pi 500+ | `BMC64-NG-500P` |

### Time and weather

The time comes from the network. Set **Timezone (reboot)** to your time zone, and **Daylight Saving (reboot)** to the rule of your country: **Auto (EU)** for Europe. In the **NTP** folder, **Enable NTP** is on from the factory, **Server 1** and **Server 2** are the servers it asks, **Sync interval** is how often, and **Sync now** asks at once.

**Network** > **Weather** > **Weather city**: type your city and press ENTER, or choose it from **Weather city list...**, with the 194 capitals of the world. In the Radio SID the same list opens with **ALT + C**.

- The temperature, in degrees Celsius, appears in the menu to the right of the time, for example **4.3C**. It is asked for every minute.
- It is there on all the machines, the SID Player and the Radio SID included. The city saves itself, and you type it once for each machine; the SID Player and the Radio SID share one.
- Without the network, or if the city is not found, the temperature does not appear. In that case the Radio SID writes **CITY NOT FOUND**.
- If several cities have the same name, add the region or the country after a comma: *Sant'Angelo, Campania*.

### The card from your PC

**SD Card Sharing...**, in the main menu, opens the microSD card to the other computers of the network without taking it out of the Raspberry. While the window is open the emulation is stopped. **Closing it ends the sharing**: keep it open until the copy has finished, and if a copy stops, do it again. It can take up to 20 seconds before it is ready.

The window shows the address, the user and the password. In place of `192.168.1.50` type the address you see there:

| from where | what to type | what it asks for | what you see |
|---|---|---|---|
| **Windows**, File Explorer | `\\BMC64-NG-400` (the name of your model) or `\\192.168.1.50` | user and password | the **sdcard** folder |
| **Linux**, file manager | `smb://192.168.1.50/sdcard/` | user and password | the contents of the microSD card |
| **an FTP program** (FileZilla, WinSCP) | `ftp://192.168.1.50` | user and password | the contents of the microSD card |
| **the browser**, from a phone too | `http://192.168.1.50` | only the password | the BMC64-NG page |

The user is **bmc64** and the factory password is **bmc64**: they are the same everywhere. Change the password with **Network** > **Sharing Password**: it applies from the next time you open the sharing, there is one for each machine and **Save settings** keeps it.

The USB sticks are not shared. The files that the machine is using, for example an attached disk, are neither deleted nor overwritten. Windows also shows the Raspberry in the **Network** folder.

From a Linux terminal, make the folder where the card will be mounted, then mount it. If you have changed the password, type yours:

```text
sudo mkdir -p /mnt/bmc64
sudo mount -t cifs //192.168.1.50/sdcard /mnt/bmc64 \
     -o username=bmc64,password=bmc64,vers=3.0
```

**The page in the browser** has two parts:

- **Dashboard**: the model, the temperature of the Raspberry's chip, the free space, and the buttons for the reset, the restart and the power off. **Disable Web UI** turns the page off; it comes back when you open **SD Card Sharing...** again.
- **Files**: downloads, uploads, renames and deletes files, attaches disks, starts a program and, on the C64 machines, types in a BASIC program. The boot files, the kernels and the files with passwords cannot be touched from here: to update BMC64-NG use Windows, Linux or FTP.

FTP and the browser are not encrypted: use them only at home.

### The NAS

In the **NAS** folder of the main menu:

1. **NAS IP Address**, **NAS User Name** and **NAS Password**. Without user and password you log in as a guest.
2. **NAS Path**: the share and the folder to start from, for example `games\C64`. Each machine has its own.
3. **Test NAS Connection**, then **Save settings**.

From then on **NAS** appears in the choice of the volume, and the files are used like those of the card. A file larger than 32 MB does not open from the NAS: copy it to the card. What a game saves goes back to the NAS; if the NAS does not answer at that moment, the disk is saved on the card, in the `NAS-NON-SALVATI` folder. **SMB Protocol** set to **Auto** is almost always right; there is no SMB1. With **SD Card Sharing** open the NAS disconnects, and then connects again by itself.

### The Internet volumes

The choice of the volume also has some Internet archives, read-only: you browse them like folders, and a file is downloaded when you open it, up to 32 MB. Which ones you see depends on the machine:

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

**All** means C64, C64 DTV, C128, VIC-20, Plus/4, Plus4Emu and PET; where it says C64, the SuperCPU counts too. On the sites that hold several computers, the first folder is that of the machine that is on. The folders carry the names of the site: on Zimmers, for example, there is also `C65-MEGA65`, which is a category of the archive, not a machine of BMC64-NG.

- **Searching**: at the bottom of the list there is **Search...** with the name of the site. The results go in a **Results** folder. On CSDB, Pouet, C64.COM and Plus4World the **Category** line keeps everything (**All**), only the demos (**Demos**), only the games (**Games**) or the rest (**Other**).
- **The first time** you enter a volume it can take a few seconds: BMC64-NG downloads the list.
- **A site that does not answer** says so: try again later.
- **HVSC** and **Pouet** need the right time, which comes from the network: keep **Enable NTP** on.

**CSDB** asks for an e-mail address, as the rules of the site require. You type it the first time, it stays in the file `csdb.txt` of your card and goes to CSDb with every request; change it in **Network** > **CSDb E-mail**.

- The releases that are not for the plain C64 have a label: `[C128]`, `[SCPU]`, `[REU]`, `[EF]` (EasyFlash), `[IDE64]` and `[DTV]`. The same word added to the search keeps only those: `stunt car racer reu` with **Category** set to **Games** gives the games with that name and the `[REU]` label.
- CSDb sends at most 200 results per search, and the filters work on those. If there are more, the notice says **in the first 200: add more letters**: type a few more letters of the name.
- Inside a release there are also its SIDs, taken from the HVSC.

**Please note.** These archives are public and run by others. In them you find free or public domain programs, productions of the demoscene, which remain the property of their authors, and also commercial programs still covered by copyright. BMC64-NG does not host them and is not answerable for them: what to open is a choice, and a responsibility, of the person using it.

### The modem and the WiC64

**The modem** connects BBS programs, such as CCGMS, through the network of the Raspberry. It behaves like the one of the Ultimate II+.

| machine | where it is | how to turn it on |
|---|---|---|
| C64 and C128 | on the cartridge port, at `$DE00` | **Network** > **Modem (SwiftLink)** |
| Plus/4 with VICE | inside the machine, at `$FD00` | it is always ready; the C16 and the C232 do not have it |
| Plus4Emu | inside the machine, at `$FD00` | it is ready when **Network Device** is not **Off** |
| VIC-20 | on the user port | **Network** > **Modem (Userport)**, with the speed of the program in **Modem Baud** |

To call, use `ATDT` and the address, for example `ATDT bbs.retrocampus.com:6510`. Incoming calls are on port 3000: `ATA` answers, and with `ATS0=1` the modem answers by itself.

**The WiC64** (C64) is the WiFi module for the user port: **Network** > **WiC64** > **Enabled**, then **Save & Apply**; with **Apply** it lasts until you power off. **Default server**, **Time zone** and **Remote timeout (s)** are its settings; **Network reporting** says which network the programs see, the real one (**Actual adapter**) or a made-up one (**Emulated SSID/RSSI**).

**What does not go together**, as on the real machines, where a port holds only one thing:

| machine | not together | what happens |
|---|---|---|
| C64 and C128 | the modem and an EasyFlash, which use the same addresses | leave the modem off |
| C64 | the WiC64 and the joystick adapter on the user port | the WiC64 does not turn on, and **Userport already in use** appears: turn the adapter off first |
| VIC-20 | the modem and the joystick adapter on the user port | turning one on turns the other off |

---

## Speed and cooling

BMC64-NG works well at the normal clocks of the Raspberry, those the menu calls **Stock**. The items of this chapter are in the main menu and write your choice to `config.txt`, together with the model you made it on: another model with the same card skips those lines and starts at **Stock**.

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
| Pi 4 B, with the control wire on pin 8 (GPIO 14), like the official Case Fan | the **Fan** item |
| on another GPIO pin | `gpiofanpin=` in `cmdline.txt`: see below |
| two-wire, on a power pin | it cannot be controlled: it always runs |

**On another pin**: open `cmdline.txt` and add `gpiofanpin=` with the number of the GPIO at the end of the **first line**, after a space. All the options are on that line: on a new line they do not count. For GPIO 18 the end of the line becomes:

```text
... audio_out=hdmi gpiofanpin=18
```

This way the fan switches on at 60 degrees and then switches off by itself. `gpiofanpin=` wins over the **Fan** item, which disappears from the menu.

The **Fan** item writes its choice to `cmdline.txt` by itself, for example `ventola=30` for 30%: there is no need to do it by hand. The Pi 400, the 500 and the 500+ are cooled without a fan, and the Pi 3 does not have the item.

---

## If something goes wrong

### The most common problems

| problem | what to try first | then |
|---|---|---|
| The screen stays black | move the cable to the other HDMI port and switch on again | [If the screen stays black](#if-the-screen-stays-black) |
| **Emulator failed to start.** appears | the ROMs of the machine are missing, or have another name: copy them | [Add the ROMs](#3-add-the-roms) |
| The emulation goes below 100% | look at the temperature at the top of the menu: above 80 degrees it needs more air | put the GPU back to **Stock**, turn off some of the **CRT Shader** effects |
| The **CRT Shader** menu says **The Pi 5 scaler is off** | choose **Turn the scaler on (reboot)** | the Raspberry restarts with the shader |
| Some keys do nothing after an update | copy the whole Update again: the new `.vkm` maps are missing | [Updating](#updating) |
| A USB device is not recognised after a restart (Pi 4) | **USB Off at Restart**, in the main menu, set to **1.0 s**: it turns the sockets off for a second at every restart | try a longer time |
| The network does not work | **Network** > **Network Device** must not be **Off** | for WiFi check **WiFi Country Code** and **WiFi Security**: [Turning the network on](#turning-the-network-on) |
| Windows does not open the card by name | use the address shown in the window | [The card from your PC](#the-card-from-your-pc) |
| The game does not save | use a copy of the disk that is not write-protected | with `.nib` files attach the `.g64`; a file of an Internet volume has to be copied to the card |

**USB devices that do not answer at power-on** are tried again by themselves: up to three times on the Pi 5, on the 500 and on the 500+, up to four on the Pi 4 B and on the 400. Not on the Pi 3: unplug the device and plug it in again, or restart.

### The diagnostic files

BMC64-NG writes text files in the root of the card that say what has happened. They are in Italian.

| file | what it says | when it is written |
|---|---|---|
| `BMC64-DIAG.TXT` | the general report: model, temperature, power, screen, sound, keyboards, gamepads, speed | when you open the menu |
| `PASSI.TXT` | the last things the machine did | always; at the next power-on the previous one becomes `PASSI-PRIMA.TXT`. After a lock-up its last line says where the machine had stopped |
| `USB-LOG.TXT` | the USB devices found, and their faults | when you open the menu |
| `NET-LOG.TXT` | the network, the WiFi, the NAS and the sharing | when you open the menu, and during the sharing |
| `SMB-LOG.TXT` | the read and write errors of the sharing | at every error; above 32 KB it starts again |
| `RADIO-LOG.TXT` | the MP3 stations of the Radio SID | when you open the menu or change station |
| `XUM-GUASTI.TXT` | the faults of the real drive | at every fault; above 64 KB the old one becomes `XUM-GUASTI-PRIMA.TXT` |
| `vice.log` | the messages of VICE | always; at the next power-on the previous one becomes `vice-prima.log` |

On the Pi 3 A+ some have a name of their own: `BMC64-DIAG-3A.TXT`, `PASSI-3A.TXT`, `vice-3A.log`.

In `BMC64-DIAG.TXT` the **alimentazione** (power) line says whether the Raspberry has seen a voltage that is too low: in that case the first suspect is the power supply, or the cable.

### Reporting a fault

Open an issue on [github.com/lroby74/BMC64-NG/issues](https://github.com/lroby74/BMC64-NG/issues). Write the model of the Raspberry, the version, the machine and the steps to reproduce it. Always attach `BMC64-DIAG.TXT`; for a lock-up also `PASSI-PRIMA.TXT`, for USB `USB-LOG.TXT`, for the network `NET-LOG.TXT`. For a gamepad, connect it, press some buttons and move the sticks, then open the menu: `BMC64-DIAG.TXT` describes it.

**Anyone can read an issue: look at the files before you attach them.** They may contain:

- in `NET-LOG.TXT`, the network addresses (IP) and those of the network cards (MAC) of the Raspberry and of other devices at home, and with WiFi also the name of your network;
- in `BMC64-DIAG.TXT`, the city of the weather;
- in `PASSI.TXT` and `vice.log`, the names of the folders and files you have opened, on the NAS too;
- in `USB-LOG.TXT`, the serial numbers of the devices.

Passwords and the CSDb e-mail address are not in the logs. You can delete from the file what you do not want to show, with a text editor.

For a chat there is the Facebook group [BMC64-NG & BMC64 Italia](https://www.facebook.com/groups/254366965503854).

---

## The shortcuts

Almost all the shortcuts are **ALT** with another key; adding **SHIFT** gives the second function. The others are in [The keys without ALT](#the-keys-without-alt). The keys that are not in this chapter go to the Commodore.

### Where they work

In the tables, the **where** column names the machines. **All** means C64 (with the SuperCPU too), C64 DTV, C128, VIC-20, Plus/4, Plus4Emu and PET, with the machine running and the menu closed. Three places have rules of their own:

| where you are | what works |
|---|---|
| in the menu and in the lists of files | the keys of [Inside the menu](#inside-the-menu) and of [In the lists of files](#in-the-lists-of-files); with ALT only restart and power off |
| in the SID Player and in the Radio SID | only the combinations in the table [The same combination in three places](#the-same-combination-in-three-places) |
| on the C64 GS | only **ALT** with **C**, **R**, **O** and **ESC**, with SHIFT too. The others say **NOT ON C64 GS** |

### The same combination in three places

The one that counts is always that of the screen in front of you. In the SID Player and in the Radio SID **only** the combinations in this table work: with the others, and where the table says *does not work*, **NOT IN SID PLAYER** or **NOT IN THE RADIO** appears.

| keys | with the machine running | in the SID Player | in the Radio SID |
|---|---|---|---|
| **ALT + 1**...**ALT + 4** | the model of drive 8 | turn a SID off and on | the same, on the SID stations |
| **ALT + 5**...**ALT + 7** | the model of drive 8 | a SID, only in tunes for more than four | as in the SID Player |
| **ALT + 8** | attaches a disk | the eighth SID, only in tunes for more than four | as in the SID Player |
| **ALT + left** and **right** | the tape | previous and next tune | does not work |
| **ALT + up** and **down** | the tape | does not work | does not work |
| **ALT + ,** and **ALT + .** | nothing | previous and next tune | does not work |
| **ALT + P** | nothing | pause | pause |
| **ALT + C** | inserts a cartridge | does not work | the list of the capitals |
| **ALT + S** | opens the SID Player (C64) | the list of the files | the list of the stations |
| **ALT + SHIFT + S** | nothing | stops the music | does not work |
| **ALT + +**, **ALT + −**, **ALT + M** | the volume and mute | the same | the same |
| **ALT + \\** | 4:3 or 16:9 | the same | the same |
| **ALT + ESC**, **ALT + SHIFT + ESC** | restart and power off | the same | the same |

Mind two keys that look alike: **ALT + O** with the **letter O** is the status bar, **ALT + 0** with the **zero** is the REU image.

### Inside the menu

| keys | what they do |
|---|---|
| **F12**, **SUPER** | open and close the menu |
| **up**, **down**, **ENTER** | choose an item and open it |
| **right**, **left** | open and close a folder, change a value |
| **,** and **.** | change a number in smaller steps |
| **ESC** | goes back. In the main menu it goes to **Quick Access...**, even when that is empty, and again it closes. On the C64 keyboard it is the **left arrow** key |
| **SPACE** | puts the item in **Quick Access...** |
| a letter | the next item that begins with that letter; after the last one it starts again from the first. If there is none, the cursor stays where it is |
| **PAGE UP** and **PAGE DOWN**, **F3** and **F5**, **ALT + up** and **ALT + down** | up and down by blocks |
| **HOME** and **END**, **F1** and **F7** | to the top and to the bottom |
| **BACKSPACE** | in a text field, deletes the last character |
| **AltGr** | in a text field, the signs **[ ] { } @ # ~** of the Italian and German keyboards, with **Symbolic** |

On the keyboards of the Pi 400 and of the 500, **PAGE UP**, **PAGE DOWN**, **HOME** and **END** are **Fn** with the arrows. On the 500+ the combinations with Fn do not reach BMC64-NG: use **ALT + up** and **ALT + down**, **F1** and **F7**, which work on every keyboard.

### In the lists of files

| keys | what they do |
|---|---|
| letters and digits | search by name |
| **BACKSPACE**, the long key above ENTER | deletes the last letter of the search |
| **ENTER** | chooses the file; held down, it shows the end of a long name |
| **right**, **left** | enter a folder or an image, and go back |
| **F2** | renames |
| **F4** | adds to the favourites, or to the playlist if it is a `.sid` |
| **F8**, or **DELETE** | delete **the file**, after a confirmation; in the favourites and in the playlist they only remove the line |

On the C64 keyboard **F2**, **F4** and **F8** are SHIFT with **F1**, **F3** and **F7**.

### Programs, disks and cartridges

| keys | what they do | where |
|---|---|---|
| **ALT + A** | autostart | all |
| **ALT + F** | the favourites | all |
| **ALT + 8**, **ALT + SHIFT + 8** | attaches and detaches the disk of unit 8 | all |
| **ALT + 9**, **ALT + SHIFT + 9** | attaches and detaches the disk of unit 9 | all |
| **ALT + C**, **ALT + SHIFT + C** | inserts and detaches the cartridge | all except the PET and the C64 DTV, which do not have the port; on the C64 GS too |
| **ALT + E** | turns the REU on and off | C64 and C128 |
| **ALT + SHIFT + E** | a 512 KB or a 16 MB REU, from the next reset | C64 and C128 |
| **ALT + 0** (zero), **ALT + SHIFT + 0** | loads and detaches a REU image | C64 and C128 |

### The drive model

Without SHIFT for unit 8, with SHIFT for unit 9. For units 10 and 11, and on the PET, choose the model from the menu, with **Change Model...**

| keys | C64, C64 DTV, C128, VIC-20 | Plus/4 (VICE) | Plus4Emu |
|---|---|---|---|
| **ALT + 1** | none | none | none |
| **ALT + 2** | 1541 | 1541 | 1541, and opens the list of `.d64` files |
| **ALT + 3** | 1541-II | 1541-II | 1551, and opens the list of `.d64` files |
| **ALT + 4** | 1570 | 1551 | 1581, and opens the list of `.d81` files |
| **ALT + 5** | 1571 | 1571 | not available |
| **ALT + 6** | 1581 | 1581 | not available |
| **ALT + 7** | the real drive on the XUM1541 | the real drive on the XUM1541 | not available |

### The tape

For the machines with a tape recorder: all except the C64 DTV and the C64 with the SuperCPU on. Without a tape attached, **NO TAPE** appears.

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
| **ALT + ESC** | restarts the Raspberry | everywhere, in the menu and in the SID players too |
| **ALT + SHIFT + ESC** | powers the Raspberry off | everywhere, in the menu and in the SID players too |

The two resets ask for a confirmation: turn the question off with **Prefs** > **Confirm Reset from Emulator**. Press restart and power off twice: the table in [Power off and restart](#power-off-and-restart) also has the buttons and the power keys.

### Video and status bar

| keys | what they do | where |
|---|---|---|
| **ALT + H** | PAL 50 Hz or NTSC 60 Hz, without restarting the Raspberry | all except the PET. On the C64 GS only from the menu |
| **ALT + \\** | 4:3 or 16:9 | all; not with composite |
| **ALT + SHIFT + \\** | the same, on the other screen | C128 with **Dual HDMI** |
| **ALT + SHIFT + +**, **ALT + SHIFT + −** | more and fewer scanlines | all, on the Pi 4 and on the Pi 5; not with composite |
| **ALT + PRINT SCREEN** | the 40 or the 80 column screen | C128 |
| **ALT + O** (letter O) | the status bar | all, and the C64 GS |
| **ALT + SHIFT + O** | its second line | all, and the C64 GS |
| **SUPER + PRINT SCREEN** | a screenshot | everywhere; not with the **Maxi Positional** and **Tynemouth** maps, where SUPER is a key of the Commodore |

**The backslash key**, the one for 4:3 and 16:9, is above ENTER on an American keyboard and next to the left SHIFT on a British one; in the same place, the Italian and German keyboards have the **< >** key. For **+** and **−** use the keys of the keyboard or those of the keypad: what counts is the key, not the sign it would give with SHIFT.

### Sound, speed and joysticks

| keys | what they do | where |
|---|---|---|
| **ALT + +**, **ALT + −** | the volume | all |
| **ALT + M** | mute | all |
| **ALT + S** | opens the SID Player; there **ALT + SHIFT + S** stops it | C64 |
| **ALT + W** | warp, full speed | all |
| **ALT + J** | swaps the joystick ports | C64, C64 DTV, C128, Plus/4 and Plus4Emu. The VIC-20 has only one port, the PET none |

### The keys without ALT

| keys | what they do | where |
|---|---|---|
| **F12**, **SUPER** | the menu | everywhere; SUPER not with **Maxi Positional** and **Tynemouth** |
| **C= + F7**, **CTRL + F7** | the menu, for those who use the C64 keyboard | everywhere. You choose these and the other hotkeys: [The hotkeys](#the-hotkeys) |
| **C= + F7**, held for 5 seconds | the safe video mode: [If the screen stays black](#if-the-screen-stays-black) | everywhere |
| **ESC** | cancels the restart or power off question; if there is none, it is RUN/STOP on the Commodore | with the machine running |
| **Fn + F10** on the Pi 400, the power key of the 500 and 500+, the button of the Pi 5 | power the Raspberry off: [Power off and restart](#power-off-and-restart) | everywhere |
| **F9**, **F10**, **F11**, **PAUSE**, **END**, **PAGE DOWN**, **SCROLL LOCK** | the extra keys of the C128, in the table below | C128 |
| the mouse | chooses, opens, goes back and scrolls: [The menu](#the-menu) | in the menu |
| the arrows, the letters, the digits and the F keys | the controls of the music: [Playing](#playing), [Voices and sides](#voices-and-sides) and [The keys of the radio](#the-keys-of-the-radio) | SID Player and Radio SID |

### The Commodore 128 keys

The eight extra keys of the C128 are on **ALT + F1**...**ALT + F8**, in the order of the real machine. Seven of them also have a key of their own. On the other machines **ALT** with an F key is the same as the F key.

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
| **VICE** 3.10 | the emulator | the VICE Team | GPL 2 or later |
| **Plus4Emu** | the second Plus/4 emulator | Istvan Varga | GPL 2 or later |
| **Circle** | the layer that runs everything without an operating system | Rene Stange | GPL 3 or later |
| **circle-stdlib** | the C and C++ library on top of Circle | Stephan Mühlstrasser | GPL 3 |
| **reSID** | a SID engine | Dag Lem | GPL 2 or later |
| **reSIDfp** | the other SID engine | Dag Lem, Antti S. Lankila and Leandro Nini | GPL 2 or later |
| **BMX** | the parts listed below | kdre76 ([baremetalx.de](https://baremetalx.de)) | GPL 3 |
| **WebUI** of BMC64 v5.6.0 | the page in the browser: the pages are theirs, with few changes; the server that serves them belongs to BMC64-NG | [aminch](https://github.com/aminch) | GPL 3 or later |
| **crt-pi** | the base of the CRT shader | davej | GPL 2 or later |
| **HQ2X** and **Scale2x** | the two filters of **Pixel Filter** | HQ2X is by Maxim Stepin, in the form written by Ludvig Strigeus and Sorgelig for the MiSTer project; Scale2x is by Andrea Mazzoleni | GPL 2 or later |
| **OpenCBM** | the connection to the real drives | Michael Klein, Nate Lawson, Spiro Trikaliotis, Wolfgang Moser, Joe Forster/STA and others | GPL 2 or later; BSD the code that runs in the drive |
| **nibtools** | the reading of `.nib` files | Pete Rittwage | GPL 3 |
| **libsmb2** | the connection to the NAS | Ronnie Sahlberg | LGPL 2.1 or later |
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
| **retro8bits** | the reports and requests from #1 to #6 and from #9 to #16: the picture scaling, the presets of the CRT shader and the Pixel Filter, the EasyFlash cartridges, the SID Player and the loading of its files in advance, the favourites, the C128 starting in the right mode, the CMD ROM, the card sharing with Linux and with FTP, **Switch**, the first line of the menu, the memory and the cartridges of the VIC-20, the `.zip` and `.7z` archives, the screenshots |
| **firefly555** | reports #7 and #8, about building from the sources |
| **Demian1969** | request #17, the page in the browser |
| **Andrea** | the tests with a real 1541 and with a XUM1541 on an Arduino Pro Micro; the data, the patch and the maps of the Tynemouth keyboard |
| **Dario** | the test of the Keyrah V3 on a Raspberry Pi 5 |
| **Papaxx** | the tests of BMC64-NG |
