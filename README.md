# BMC64-NG

**A bare-metal Commodore emulator for the Raspberry Pi 3, 4, 400, 5 and 500, built on VICE 3.10.**

There's no Linux underneath: the Pi boots straight into the Commodore.

**Community:** [BMC64-NG & BMC64 Italia (Bare Metal Commodore Raspberry PI)](https://www.facebook.com/groups/254366965503854), the Facebook group for BMC64-NG and the original BMC64, for discussion and help.

> **Learn the shortcut keys: they make a huge difference.** About 60 ALT key combinations handle tapes, disks, cartridges, resets, video, sound and the SID player without opening the menu. **[Read them all here](docs/Shortcut-Keys.md)** ([in italiano](docs/Tasti-rapidi.md)).

## Highlights

- **Cycle-exact C64 by default.** It uses VICE's most accurate C64 (x64sc). The standard C64 is one menu away.
- **C128 on two monitors.**
  - The 40-column VIC-II screen goes on one HDMI port and the 80-column VDC screen on the other (Video > Active Display > Dual HDMI), from the Pi 4 on.
  - Video > Main HDMI Output swaps which port is the main one.
- **SID Player for .SID tunes, stereo, up to 8 SIDs.**
  - There's a VU bar for every voice: 12 bars with a four-SID tune, 24 narrower ones with eight SIDs.
  - You can mute single voices (keys 1-9, 0, - and +) or whole SIDs (ALT + 1-4, ALT + 1-8 with eight SIDs).
  - F1-F4 (F1-F8 with eight SIDs) place each SID on the left, in the centre or on the right.
  - The left and right arrows change file, ALT + left and right change tune, the , and . keys jump 10 seconds back and forward, and up and down set the volume.
  - A play list, like the favourites: each tune plays as long as HVSC's `Songlengths.md5` says, then the next file starts.
  - Made for anyone who enjoys SID music or works with it.
- **Radio SID, the radios of SID music.** A machine of its own in the Switch menu, with 24 stations out of the box (The SID Station, DeepSID, SLAY Radio, Nectarine, SceneSat, five radios that play SIDs together with Amiga and console music, and 14 HVSC stations whose real SIDs are played by our reSID) and up to 40 with your own in `radio-sid.txt`, with VU meters, the date, the time and the temperature of your city.
- **reSIDfp**, the more accurate SID engine, next to reSID (Sound > SID Engine), and in the player the S key switches between the two while the tune plays.
- **SIDs on the other cores.** The emulator's own core no longer computes the SIDs: the Pi's other cores do it, with the same sound sample by sample, so reSIDfp keeps up with four-SID tunes even at the Pi 4's stock clock.
- **The Commodore 64 DTV**, the C64 Direct-to-TV joystick, as a machine of its own (VICE's x64dtv), with the games of the flash ROM of your own DTV, and `.prg` files and disks started as on the C64.
- **Composite video on the Pi 3 and the Pi 4 B**, PAL and NTSC; on the Pi 4 B scaled and composed in hardware by the GPU.
- **Main output on HDMI 0 or HDMI 1**, whichever you prefer.
- **720p or 1080p**, one entry of the Video menu, and from the Pi 4 on **CRT shaders** drawn by the Pi's GPU, with presets of your own.
- **Pixel Filter**: Scale2x and HQ2X round off the steps of diagonals and curves (Video > Pixel Filter, Off by default).
- **Audio everywhere.** HDMI on the Pi 3, 4, 400, 5 and 500, the 3.5 mm jack on the Pi 3 and the Pi 4 B, and USB DACs, which can be plugged in while running (on the Pi 3 the USB DAC is experimental).
- **A two-line status bar.** The second line shows temperature, CPU and GPU clocks, emulation speed and the time (ALT + SHIFT + O).
- **About 60 ALT shortcuts** for the things you do every day: the full list is in [Shortcut Keys](docs/Shortcut-Keys.md).
- **4:3 / 16:9 with one key** (ALT + \\).
- **The SuperCPU 64 as a cartridge** of the C64 and the C128, plugged in from the menu as the real one, with the free VICE ROM or the real CMD ROM.
- **Favourites and file management.** F4 adds a file to the favourites and ALT + F opens them, each machine has its own list, Sort A-Z and Sort Z-A put it in order and SPACE moves one up or down; F2 renames and F8 deletes files and folders, as on the Ultimate-II+.
- **Favourite Machines.** Machine > Favourite Machines... keeps up to 16 machines set up like the entries of the Switch menu, the SID Player and the Radio SID included, ready to switch to.
- **Network volumes in the file browser.** Next to SD, USB and NAS: the Edicola 8-Bit magazines (www.edicola8bit.com, by Sovox, who gave permission), CSDb, Plus/4 World, Modland, Zimmers, Archive.org, C64.COM, the High Voltage SID Collection, Pouet and scene.org, read only, opened and started like the files of the card.
- **Network on every machine.** Wi-Fi chosen from the menu, a static address if you want one, the card opened to your PC under a name that tells the model, such as `\\BMC64-NG-400\sdcard`, over FTP and in the browser too, your games from a NAS as on the MiSTer, the temperature of your city at the top of the menu, and a modem for BBSes on the C64, C128, Plus/4 and VIC-20.

## Machines

| Machine | Notes |
|---|---|
| Commodore 64 | cycle exact (default) or standard (on the Pi 3 the standard one); models include C64C, SX-64 and C64 GS |
| SuperCPU 64 | the CMD accelerator at 20 MHz, a cartridge of the C64 and of the C128 (in C64 mode) |
| Commodore 128 | one or two monitors |
| VIC-20 | |
| Plus/4 | two emulators: VICE and Plus4Emu |
| PET | |
| Commodore 64 DTV | the C64 Direct-to-TV joystick (VICE's x64dtv); its games come from the flash ROM of your own DTV |

## Hardware

- **Raspberry Pi 3 (3 B, 3 B+ and 3 A+), 4, 400, 5 and 500.** The Pi 3 has the standard C64 (no cycle exact), reSID (no reSIDfp), Scanlines instead of the CRT shader and one HDMI output, so the C128 has no dual HDMI there; its 64-bit kernels, `kernel8-rpi3.img`, are on the same card as the others, and `config.txt` picks them.
- **Keyboards.**
  - The built-in keyboards of the Pi 400 and Pi 500 work, and so do ordinary USB PC keyboards, Logitech keyboards with the Bolt receiver included.
  - Keyboard > Layout offers US, Italian, British and German (with Mapping set to Symbolic).
  - On the C128, the PC numeric keypad is the C128 keypad.
- **Monitors.** HDMI, or a PC VGA monitor through an HDMI-to-VGA adapter, on either HDMI port (Video > VGA Monitor On). Every machine has 1024x768 modes at 50 and 60 Hz.
- **Two USB floppy drives.** They appear in the file browser as FLP1 and FLP2. Put files or disk images on a floppy with your PC and use them from BMC64-NG.
- **Real Commodore drives** through an XUM1541 adapter. Use your own 1541, 1571 or 1581 with your own 5.25" and 3.5" disks (ALT + 7 for drive 8, ALT + SHIFT + 7 for drive 9). An XUM1541 built on an Arduino Pro Micro works too: a user runs it with a real 1541, through machine changes and restarts of the Raspberry. BMC64-NG is tested with a ZoomFloppy.

## Getting started

1. Take a microSD card from a well-known, reliable brand.
2. Format it as **FAT32** with a normal cluster (allocation unit) size: **32 KB**, as the SD Association's SD Card Formatter does, or the Windows default.
   - **Do not use 512-byte clusters.** The Raspberry Pi then reads its own start-up files and the kernel in tiny pieces: a Pi 4 or 400 waits 9-10 seconds before BMC64-NG even begins, and with a 32 GB card it took 45 seconds. With normal clusters, power-on to the BASIC prompt takes about 11 seconds. Changing machine restarts the Pi, so it gets the same benefit.
   - For cards bigger than 32 GB use a tool such as FAT32Format.
3. Download the full archive of the latest release, such as `BMC64-NG V1.8.7z`, from the [Releases](https://github.com/lroby74/BMC64-NG/releases) page and copy its **whole content** onto the card.
4. Copy the Commodore ROMs into the machine folders of the card: see [ROM files](#rom-files) below.
5. Put the card in the Pi and switch it on. It starts as a PAL Commodore 64 (cycle exact; on the Pi 3 the standard one) on HDMI, 1080p at 50 Hz; Machine > Switch changes machine and video mode.

**The safety timer.** After you change machine or resolution (Machine > Switch), press a key within 15 seconds to keep the new setting. If you don't, BMC64-NG goes back to the previous one by itself (switching to the SID Player has no timer). Leave *Safety timer (15s)* on until your screen and resolution setup is stable.

## ROM files

BMC64-NG does not include the Commodore ROMs. You must supply them from a legal source, for example the official VICE 3.10 (its machine folders: `data/C64`, `data/DRIVES` and so on in the source package) or C64 Forever. Every machine folder of the card has a `PUT_ROMS_HERE.txt` file with the names it needs. The names must be exactly these, as in VICE 3.10, and the simplest way is to copy each VICE folder whole into the folder of the same name.

```text
C64/
    kernal-901227-03.bin           KERNAL
    basic-901226-01.bin            BASIC
    chargen-901225-01.bin          character generator
    (the other C64 models use the other KERNAL files of the VICE folder)
C64DTV/
    kernal-901227-03.bin           KERNAL
    basic-901226-01.bin            BASIC
    chargen-901225-01.bin          character generator
    dtvrom.bin                     the flash ROM with the games, from your own DTV
                                   (without it the DTV starts as a C64, in BASIC)
C128/
    kernal-318020-05.bin           KERNAL
    basiclo-318018-04.bin          BASIC low
    basichi-318019-04.bin          BASIC high
    chargen-390059-01.bin          character generator
    kernal64-901227-03.bin         KERNAL of the C64 mode
    basic64-901226-01.bin          BASIC of the C64 mode
    (optional: a 16 or 32 KB function ROM for the U36 socket, such as The Servant)
VIC20/
    kernal.901486-07.bin           KERNAL, PAL
    kernal.901486-06.bin           KERNAL, NTSC
    basic-901486-01.bin            BASIC
    chargen-901460-03.bin          character generator
PET/
    kernal-4.901465-22.bin         KERNAL
    basic-4.901465-23-20-21.bin    BASIC 4
    edit-4-80-b-50Hz.901474-04.bin editor
    characters-2.901447-10.bin     character generator
    (the other PET models use the other files of the VICE folder)
PLUS4/
    kernal-318004-05.bin           KERNAL, PAL
    kernal-318005-05.bin           KERNAL, NTSC
    basic-318006-01.bin            BASIC
    3plus1-317053-01.bin           3-plus-1 low
    3plus1-317054-01.bin           3-plus-1 high
SCPU64/
    scpu64                         the SuperCPU ROM that comes with VICE
    chargen-901225-01.bin          character generator
    (optional: the CMD SuperCPU ROM, version 1.4 or 2.04, with Load SuperCPU ROM...)
DRIVES/
    dos1541-325302-01+901229-05.bin  1541
    dos1541ii-251968-03.bin        1541-II
    dos1570-315090-01.bin          1570
    dos1571-310654-05.bin          1571
    dos1581-318045-02.bin          1581
    dos1551-318008-01.bin          1551 (Plus/4)
    dos2000-cs-33cc6f.bin          CMD FD-2000 (not in the VICE folder)
    dos4000-fd-350022.bin          CMD FD-4000 (not in the VICE folder)
    (the PET drives and the others: the rest of the VICE folder)
PLUS4EMU/                          (from the roms folder of Plus4Emu)
    p4kernal.rom                   KERNAL, PAL
    p4_ntsc.rom                    KERNAL, NTSC
    p4_basic.rom                   BASIC
    3plus1.rom                     3-plus-1
    dos1541.rom, dos1551.rom, dos1581.rom   drives
```

## Finding files

In any file list, type the first letters of a name: the list narrows as you type, and ENTER takes you to the first one. The ? and * wildcards work too.

## Updating

Every release has two archives:
- the full one, such as `BMC64-NG V1.8.7z`, for a new card;
- the update, such as `BMC64-NG Update V1.8.7z`, with only the files that changed since the previous release: the kernels, the guides and the keyboard maps that changed (the `.vkm` files in the machine folders). Copy its whole content onto your card and replace the files that are already there, the maps too: with the new kernels and the old maps some keys do not work. If you skipped a release, apply its update first, or start again from the full archive.

The update never contains `config.txt`, `cmdline.txt`, `machines.txt`, `wpa_supplicant.conf`, `user_config.txt` or the `settings*.txt` files: they hold your own settings. Replace one of them only when the release notes say so. Neither archive contains ROMs, and the ones already on your card stay where they are.

**Tip: copy a new release with SD Card Sharing**, without taking the microSD out of the Pi. Choose SD Card Sharing... in the main menu and, from your PC, open the `sdcard` folder of the Pi (for example `\\192.168.1.50\sdcard`, with the address shown in the window: see The card from your PC below). Copy the content of the update into it and replace the files; keep the window open until the copy has finished (if a copy stops, retry it). Then close it with Stop Sharing or ESC and restart with Reboot BMC64-NG in System options: the Pi starts again with the new kernels.

The first line of About tells which version is on the card.

## Guides

The PDF guides in [docs/](docs/) describe every menu and every shortcut, in English and Italian. Reading them is highly recommended. The shortcuts alone are also in [Shortcut Keys](docs/Shortcut-Keys.md) and [Tasti rapidi](docs/Tasti-rapidi.md).

## Building from source

The kernels can be built on Linux (Debian, Ubuntu, or Ubuntu under WSL) for the Pi 3 (3 B, 3 B+ and 3 A+), for the Pi 4 and 400 and for the Pi 5 and 500: see [BUILDING.md](BUILDING.md).

## Community

For discussion and help there is the Facebook group for BMC64-NG and the original BMC64: [BMC64-NG & BMC64 Italia (Bare Metal Commodore Raspberry PI)](https://www.facebook.com/groups/254366965503854).

Report bugs and request features on the [issues page](https://github.com/lroby74/BMC64-NG/issues) of this repository, not on the tracker of the original BMC64.

## Buy me a beer

If you like what you're using, you can buy me a beer via PayPal: **Lroby74@gmail.com**

## All features

BMC64-NG runs the whole of VICE 3.10, not a simplified rewrite, and it puts fidelity first: if the real Commodore did something strange, BMC64-NG does it too. Keys are given where they help; the full list is in [Shortcut Keys](docs/Shortcut-Keys.md).

### Machines

- **Cycle-exact or standard C64.** The cycle-exact C64 reproduces the VIC-II cycle by cycle, as demos and games that push the chip need, and keeps up even on a Pi 4 at stock frequency. In the Switch menu you choose C64 and then Cycle Exact or Standard (the standard VICE C64, lighter; the Pi 3 has this one only). The Engine line of About tells which one is running, VICE 3.10 x64sc or VICE 3.10 x64: it comes from the emulator inside the kernel that started, not from the menu.
- **C64 GS console.** Pick the cartridge-only console in the C64 Model... menu. As on the real console, only the menu, reset, restart, shutdown, cartridge and status bar keys work, and the others say NOT ON C64 GS.
- **The SuperCPU 64 as a cartridge.** In the main menu the SuperCPU 64 folder, right above Ram Expansion Unit (REU), plugs the CMD accelerator in or out, and the C64 restarts from power off, as with the real one; JiffyDOS Switch and Turbo Switch (20 MHz) are the two switches of the real cartridge. Its ROM is the free one that comes with VICE, or the CMD one (1.4 or 2.04) with Load SuperCPU ROM...; with the CMD ROM autostart puts programs straight into RAM, also from disk images. On the C128 the SuperCPU 64 (C64 mode) folder does the same in C64 mode, without 80 columns and CP/M as on the real machine. As with the real one, with it on many games and freezers do not work, and the tape and snapshots are not available: for normal games switch it off.
- **The Switch menu as a tree.** You choose the computer, then Cycle Exact or Standard for the C64 and VICE or Plus4Emu for the Plus/4, then PAL 50 Hz or NTSC 60 Hz, then the resolution; a level with only one choice is skipped, and the Machine Switch OSD page has the same levels.
- **The C128 function ROM socket (U36).** The Internal Function ROM (U36) folder, right after Ram Expansion Unit (REU), sets what is in the socket (None, ROM, RAM or RTC) and loads its file from the C128 folder, for example The Servant; the C128 restarts from power off, and the ROM stays when the REU or a cartridge is used.
- **Autostart on the C128 in the program's own mode.** Autostart looks at the file and chooses C64 mode or C128 mode, and at the end the reset key goes back to the C128, as on the real machine.
- **C128 with both screens.** It has the 40-column VIC-II screen and the 80-column VDC screen, on one monitor or two.
- **Plus/4 with two engines.** Choose the VICE Plus/4 or Plus4Emu, which is considered more faithful.
- **The right NTSC KERNAL.** The VIC-20 NTSC modes start the American KERNAL (901486-06), which centres the screen as on a real NTSC VIC-20, and the PAL modes start the European one (901486-07). The Plus/4 and the C16 in NTSC start the NTSC KERNAL (318005-05) too. If you choose a different ROM in the menu, it stays.
- **The model you are running.** On the PET and the Plus/4 the model entry of the menu says what is running, for example Model: 8032 or Model: Plus/4 (PAL). The first line of the main menu names the emulator and the model with the names of the Switch menu, for example C64 Cycle Exact, C64C Cycle Exact, SX-64 Standard, C128DCR, PET 8032 or PLUS/4 Plus4Emu.
- **The VIC-20 memory from the file name.** As in the TOSEC and Gamebase collections, a name with BLK1, BLK1,BLK5, BK1 to BK5, 8K, 16K, 35K, UNEXP or the Gamebase addresses (2000 4000 6000 A000 B000) sets the memory expansion before the program starts; Memory > Set from file name turns this off. Cartridges named `.20` to `.b0`, the TOSEC `.crt` files and the Gamebase cartridges in `.prg` files (such as `Galaxian-a000.prg`) start with autostart, together with their companion chips, and [SYS n] in the name types SYS n once the VIC-20 is on. ALT + C also recognizes the special cartridges: Mega-Cart, Behr-Bonz, Final Expansion, UltiMem and Vic Flash Plugin.
- **PET speed and width.** The PETs without a CRTC (2001-NB to 3032B) make 60 Hz frames like the real ones and run at 100% in the 50 Hz video modes too, showing 5 frames out of 6. On the 8032, 8096, 8296 and SuperPET the 80-column text is as wide as the 40-column one, with black at the sides, and in text mode the borders stay around the real rows.
- **The PetSpeed key.** In the PET Machine menu, PetSpeed dongle puts on the tape port the key that the PetSpeed compiler wants in order to start. As on the real thing the key takes the port: while it is there, the tape recorder is not.
- **PET demos that reprogram the screen.** A `.prg` started with Autostart Prg... finds memory as after a real LOAD from the drive, so the *No Pets Allowed* demo on the 4032 runs to the end. If a program leaves the CRTC without vertical sync the machine does not stop: like the real monitor the screen keeps redrawing and the menu answers. If the frame gets shorter the picture keeps its size and the emulation its full speed, and if a program reprograms the CRTC the picture stays in the middle of the screen, also after a reset.
- **The Commodore 64 DTV.** The C64 Direct-to-TV, the joystick with a C64 and its games inside (VICE's x64dtv). In the Switch menu the C64DTV folder has the same video entries as the C64 Std, PAL and NTSC. The flash ROM with the games is not included: take it from your own DTV and put it in the `C64DTV` folder of the card as `dtvrom.bin`, or choose it with Machine > ROMs... > Load DTV Flash ROM...; without it the DTV starts as a C64, in BASIC. With the games ROM, Autostart Prg/Disk... also starts separate files (`.prg`, `.d64` and the others) as on the C64, and PRG files bigger than 64 KB, up to the 2 MB of the DTV's RAM.
- **The PET drives as in VICE on the PC.** The drive model chosen with Change Model... no longer goes back to the 2031 at every disk: it changes only if that drive cannot read the image (a D64 brings the 2031, a D67 the 2040, a D80 the 8050, a D82 the 8250). Like the real one, the 2040 (DOS 1) reads a disk only after the I command: `OPEN 15,8,15,"I":CLOSE 15`.
- **The C128 starts in C128 mode.** A C64 mode left in the saved settings by the autostart of a C64 program is removed at startup: the C128 starts in C128 mode like the real one.
- **The later VICE fixes.** Besides VICE 3.10, BMC64-NG has the fidelity fixes the VICE developers made after it, up to 13 December 2026: among them the snapshots of the CMD drives and of the tapes (T64 too), the VIC-20 that no longer stays interlaced from NTSC to PAL, the virtual drive that answers 66, ILLEGAL TRACK OR SECTOR for a block outside the disk, the Super Expander and the Mikro Assembler of the VIC-20 that really detach, the REL files in P00 folders, the time of day of the CIAs, the SD card of the MMC64, the new IEEE-488 patch of the PET 2001 KERNAL, the snapshots of the drives, the datasette and the C128 2 MHz mode, the CIA serial register, the VIA lines of the drives, the VIC-20 and the PET after Load Snapshot, the unused port pins of the 1571 that the Super Snapshot 5 and Action Replay 5 fast loaders look at, the C128 VDC and its custom C64 KERNAL, two TED registers, the VIC-20 joystick and keyboard, the PET's original 80-column editor, a drive ROM chosen from the menu that reaches the running drive at once, and, on the C64C models of the cycle-exact C64, the right dots on a sprite that changes from multicolor to high resolution in the middle of a line.

### Video and screens

- **Adjustable scanlines.** Set them from 0 to 100 for the look of a tube monitor; ALT + SHIFT + "+" and ALT + SHIFT + "−" change them on the fly.
- **Aspect ratio on custom modes.** On the 768x545 and 768x525 modes, which run at the machine's exact frequency, BMC64-NG reads the TV's real shape at power-on and assumes 16:9 if the TV doesn't say. 16:9 then fills the screen and 4:3 comes out really 4:3, as at 720p.
- **Picture adjustments.** Set brightness, contrast, colour and gamma, and the geometry: width, height and centring.
- **Picture scaling on the Pi 4 and Pi 5.** Video > Scaling Interpolation chooses how the picture is enlarged: On (the default) softens it with a filter, Off keeps it sharp, and Low is in between: it blends the step from one pixel to the next over about half a pixel, so text and diagonals stay sharp and show fewer steps. **To use Low, turn the CRT shader off** (CRT Shader > Enable CRT Shader? = No): with the shader on, the shader draws the picture and Low works like On. The `scaling_kernel` option of `config.txt` is a firmware setting for the older Raspberry Pi models and is not used on the Pi 4 and Pi 5, where BMC64-NG draws the picture itself. Save settings keeps the choice. On the Pi 3 there is only the soft filter: Low and On do the same thing, and Off keeps the pixels sharp.
- **Pixel Filter.** Video > Pixel Filter (Off by default) doubles the picture before enlarging it and rounds off the steps of diagonals and curves, with Scale2x (no mixed colours) or HQ2X (as on the MiSTer). With it on the CRT shader does not work and Scaling Interpolation chooses how the result is enlarged; there is no filter with composite, and on the Pi 5 it works for the C64, the SuperCPU, the C128 in 40 columns and the Plus/4. The real Commodore does not do this: for fidelity leave it Off.
- **720p or 1080p.** Video > HDMI Resolution chooses between the two for the running machine, PAL or NTSC as it is now, and the menu asks to restart. In the Switch menu every machine has both entries next to each other. A new card made with the full archive starts at 1080p.
- **CRT shader presets.** The CRT Shader menu adjusts the shader, and Save as preset... keeps the adjustments in a `.crt` file of the `/crt` folder, with the name you type. If you choose another preset with changes not saved, the menu asks what to do with them. Save settings remembers the preset, or the adjustments changed by hand. The full archive comes with four presets: Default, All on, Faint scanlines (the scanlines almost invisible and the horizontal filter off) and No scanlines (no scanlines, no horizontal filter and no Bloom).
- **No slowdown past the edges.** When H Center, V Center or a wider picture push the image a little past the screen edges, the part outside is simply cut and the emulation doesn't slow down.
- **The CRT shader at full speed.** On the Pi 4 and 400 at 1080p the GPU draws a 720p frame and the scaler brings it to 1080p with a soft filter, so the shader effects no longer halve the speed. From the Pi 4 on, if the GPU cannot draw a frame in time (many effects on together), it draws a smaller one, just small enough to fit, and the machine stays at 100% with a slightly softer picture; on the Pi 5 and 500 that frame is only narrower.
- **The CRT shader with the picture moved.** If H Center or V Center take part of the picture off the screen (on the VIC-20, to hide a border), the shader stays on and works on the part you see.
- **C128 40/80 columns.** The VIC-II and VDC screens are two separate outputs, each with its own adjustments. ALT + PRTSCN switches between them like the little switch on the monitors, and ALT + SHIFT + PRTSCN or ALT + F7 is the 40/80 DISPLAY key of the real keyboard.
- **C128 on two monitors.** Set Second Display Present to On before choosing Video > Active Display > Dual HDMI. From the Pi 4 on the scaler drives the second HDMI without restarting, with Scaling Interpolation on both screens, on the Pi 5 and 500 with Main HDMI Output on HDMI 1 too; if it cannot (for example without a monitor at power-on), DUAL HDMI: ENTER TO REBOOT appears and the menu asks to restart. Each screen then fills its own TV in 4:3 or 16:9, and ALT + SHIFT + \\ switches the shape of the other screen.
- **Main HDMI Output.** The HDMI audio follows the main screen to the port you choose in Video > Main HDMI Output; the menu asks to restart, and the choice holds from then on. On the C128 with two monitors it swaps the two screens.
- **VGA Monitor On.** Video > VGA Monitor On tells which port the VGA monitor and its adapter are on: None (the default), HDMI 0 or HDMI 1. From then on the Switch entries with VGA in their name send the picture to the VGA monitor and the others to the HDMI monitor, in one step and one restart, and C= + F7 held for 5 seconds goes back to the HDMI monitor. With None the Switch leaves the port alone. On the C128 with two monitors the Switch entry decides where the VIC-II goes, and the VDC goes on the other.
- **Screenshots to the card.** SUPER + PRTSCN (the Windows or raspberry logo key, together with PRTSCN), or Take screenshot in Prefs > Screenshots, saves a picture in the `/screenshots` folder of the card. Capture point says which image is taken: Emulator, the Commodore screen as it is; Scaled, already enlarged; CRT, the default, with the CRT shader; Screen, what reaches the monitor. Size and Format (PNG or PPM) are in the same menu. The machine stops for the time it takes to write to the card, then it goes on from where it was.
- **The GPU's scaler on the Pi 3.** On HDMI and composite the scaler of the GPU (HVS) composes and enlarges the picture, not the processor; if it cannot, the third core does it as before.
- **A 4K TV on the second HDMI of the Pi 4 and 400.** At 24, 25 or 30 Hz it goes through the scaler too, and the CRT shader stays on the V3D.
- **Composite video on the Pi 3 and the Pi 4 B.** In the Switch menu every machine also has 576p Composite under PAL 50 Hz and 480p Composite under NTSC 60 Hz: video and sound come out of the 3.5 mm jack (4-pole AV cable) with the real machine's signal, 50 or 60 Hz, and on the Pi 4 B the GPU's scaler composes the picture in hardware, interpolation included. The status bars are drawn for the composite lines, and C= + F7 held for 5 seconds goes back to HDMI.
- **System Mode: PAL or NTSC on the fly.** On all the machines but the PET, with the Pi 3 as with the Pi 4, 400, 5 and 500, the first entry of the Video menu, System Mode, or ALT+H from the keyboard, switches between PAL 50 Hz and NTSC 60 Hz. The C64 Cycle Exact and the Plus/4 change without restarting, and the running program stays in memory; the C64, the C128, the C64 DTV, the VIC-20 and Plus4Emu restart as at power on. On HDMI at 720p or 1080p on the Pi 4, 400, 5 and 500 the screen follows at 50 or 60 Hz; on the Pi 3, on composite and in the other modes the screen changes at the next start.
- **CRT shader settings that stay.** Horizontal Filtering and Sigma X stay as you saved them, also after a restart.
- **The Pi 5 and the 500 wait for the scaler.** As on the Pi 4 and the 400, a frame is no longer rewritten while the screen is still showing it.

### Sound and SID

- **reSID and reSIDfp.** Sound > SID Engine offers ReSIDfp next to ReSid, which stays the default, and both emulate the 6581 of the first C64s and the 8580 of the later ones. ReSIDfp is VICE's newest and most faithful SID engine: its combined waveforms come from measurements of real chips, its 6581 filter has the chip's distortion, and it needs a little more computing power.
- **reSIDfp settings.** The reSIDfp Settings folder sets Combined Waveforms (Weak, Average, Strong), Filter Curve, Filter Range and Old Caps (2200pF) for the 6581, and Filter Curve for the 8580. The sound changes when you close the menu, and Save settings keeps it all.
- **6581 profiles by composer.** reSIDfp Settings > 6581 > Composer Profile... gives the 6581 filter the Filter Range of the chip a composer wrote on: Rob Hubbard, Martin Galway, Jeroen Tel and others. The profile in use has (*) next to it, None puts back the default values, and Save settings keeps it.
- **Optional background hiss.** reSIDfp Settings > Background Noise adds the faint hiss heard in recordings of real C64s, from OFF (the default) to 100% in steps of 10%. You hear it mostly when nothing is playing, for example at the BASIC prompt. Each SID has its own hiss, independent of the others, so with two, three or four SIDs they add up as they would with that many real chips.
- **reSID filter settings.** Sound > reSID Filter Settings has Passband % (default 90), Gain % (default 97) and Filter Bias (mV) for the 6581 and for the 8580, applied to every SID of that model. Passband and Gain count only when SID Resampling is set to Resampling or Fast Resampling.
- **SID resampling.** Sound > SID Resampling defaults to Resampling, the most faithful mode, without the noise the other modes add to high notes. Fast Resampling sounds the same but uses more memory and takes longer to get ready; Interpolation and Fast cost the Pi less and are less faithful.
- **The resampling table only once.** With Resampling and Fast Resampling reSID prepares a table for its filter, a big one with Fast Resampling. It is now kept in memory for all the SIDs and reused: after the first time, the next file of the play list and a sampling already used start without preparing it again. The sound is the same.
- **Plus/4, PET and VIC-20 SID Card.** These machines have no SID, and as back then you add one on a cartridge. Sound > SID Card (off by default) sets the model (6581 or 8580), the address (`$FD40` or `$FE80` on the Plus/4, `$8F00` or `$E900` on the PET, `$9800` or `$9C00` on the VIC-20), the filter and the SID Card Engine (ReSid or ReSIDfp); on the VIC-20 also SID Card Clock (VIC20 or C64). The cartridge is added to the machine's own sound, as on the real hardware. Channels (Mono by default, Stereo puts the machine on the left and the SID on the right), SID Card Resampling and the reSID Filter Settings are there too.
- **8580 + Digi Boost.** SID Model, SID2 Model and SID Card Model also offer 8580 + Digi Boost: the 8580 with the modification that makes digitized samples audible, which on a plain 8580 can barely be heard. It works with reSID and reSIDfp.
- **Stereo with multiple SIDs.** With two SIDs the first plays on the left and the second on the right; with three, the first plays left, the third right and the second in the centre. Sound > Channels switches between Stereo, the default, and Mono on the C64, C128 and SuperCPU.
- **SIDs on the other cores.** With the C64, the SuperCPU and the C128 the emulator's own core no longer computes the SIDs, not even a single one: it queues the work and the other cores of the Pi do it, and the sound is identical, sample by sample. The same is done for the SID Card of the VIC-20, the Plus/4 and the PET. reSIDfp, which needs more computing, has the headroom it needs, and the diagnostic report says how much each core computed.
- **USB DAC at any time.** With Sound > Audio out set to USB DAC, the sound moves to the DAC as soon as you plug it in and back to HDMI when you unplug it, and DACs that only work at 48 kHz work too, on every machine including Plus4Emu. If a DAC drops out for a moment, as some cheap ones do, the sound waits three seconds before going back to HDMI and carries on if the DAC returns.
- **Audio out where it is.** Sound > Audio out has the Jack choice only on the Pi 3 and the Pi 4 B, which have the headphone jack; on the Pi 3 the USB DAC is experimental.
- **Audio out of the SID Player and the Radio SID.** Their Audio out is kept apart from the other machines' (`audio_out_sid`), so the music can go, for example, to a USB transmitter that acts as a sound card for Bluetooth headphones (Pi 4 and Pi 5) while the C64 stays on HDMI.
- **DACs and headphones with more channels.** Mono sound comes out of the two front channels on devices with 4, 6 or 8 channels too, like 7.1 headphones.
- **Volume without distortion.** ALT + + and ALT + − set the volume and ALT + M mutes, with + and − on the number row or the keypad. 100% is the sound as it is, with no amplification, and at the limits the status bar says VOLUME 100% MAX or MUTE.
- **The SID Card in stereo or mono.** On the VIC-20, the Plus/4 and the PET, with the SID Card, Sound > Channels chooses Mono (the default, as on the real thing) or Stereo (the machine on the left and the SID on the right), with SID Card Resampling and the reSID Filter Settings.
- **24-bit and mono USB DACs.** With 24-bit DACs every sample is written whole, and stereo sound on a mono DAC is read from the right place.

### SID player

- **Built-in .SID player.** Copy your .SID files into the `/sids` folder on the card, then press ALT + S to browse and play them, including tunes for two and three SIDs. ALT + SHIFT + S stops the tune and resets.
- **The SID player as a machine of its own.** In the Switch menu the SID Player folder restarts the Raspberry as the SID player, and it stays so at the next power-ons. At start the list of the `/sids` folder opens by itself, and BASIC never shows up. The player has its own settings, kept apart from the C64's, and a simpler menu, without Model..., Tape, Cartridge, Drives and Scaling Interpolation. When changing tune, file or SID settings takes time, it says so (WAIT UP TO 20S) before the music stops.
- **Four-SID tunes.** The player also plays 4-SID files (PSID v4E, the SID-Wizard ones) with 12 VU bars. Under each group it shows the SID number, model and side, for example "1 8580 L".
- **Eight-SID tunes.** Files with up to eight SIDs play too, such as The Tuneful Eight, four 2-SID tunes written to play together on eight SIDs: 24 VU bars half as wide, with the SID number, side and model under each group, odd SIDs on the left and even ones on the right at the start. F1 to F8 change the side of each SID and ALT + 1 to ALT + 8 turn whole SIDs off and on; single voices can't be muted. These tunes start on reSID, in Fast mode on the Pi 4 and 400, with the SIDs split among the cores; S switches them to reSIDfp, which with eight SIDs on the Pi 4 needs CPU Clock at +20% (at the stock clock stay on reSID). Leaving the player brings back the engine you chose.
- **The model of each SID.** With tunes for more SIDs each SID plays with the model written in the file, up to the eighth; if the file does not say, with the model of the first SID.
- **reSID or reSIDfp while the tune plays.** In the player the S key (without ALT) switches between reSID and reSIDfp, and the engine name shows for a second in the volume line. The choice stays for the other tunes until you leave the player.
- **Tune controls.** ALT + left and right (C= + CRSR on a C64 keyboard), or ALT + , and ALT + ., go to the previous and next tune of the file, and the left and right arrows to the previous and next file. The , and . keys jump 10 seconds back or forward; press them again to jump further (three presses make 30 seconds). P pauses and resumes, and M mutes, with or without ALT. The up and down arrows, or ALT + + and ALT + −, set the volume.
- **Play list.** In the .SID file list F4 (SHIFT + F3 on a C64 keyboard) adds the file under the cursor to the play list, or removes it; a star on the right shows which files are in it. Play list... in the SID Player folder of the menu shows it: ENTER plays from that file on, F4, F8 or DEL removes one. At the top, Sort A-Z and Sort Z-A put it in order, and SPACE, up and down move a file; the file that plays stays the same and the next file follows the new order. The list is `playlist.txt` in the root of the card, one file per line.
- **How long each tune plays.** If the card has HVSC's `Songlengths.md5` (in the `DOCUMENTS` folder of HVSC, or next to the .sid files), each tune of the play list plays as long as it says; otherwise as long as Default tune length in the SID Player folder (1, 2, 3, 5 or 10 minutes, 3 by default). Then the next file starts, and after the last one the first.
- **The file before and after.** The left and right arrows, or SHIFT + , and SHIFT + ., go to the previous and the next file: of the play list when it plays, otherwise of the same folder.
- **A random file.** R plays a random file: from the play list when it plays, otherwise from the folder of the file that plays, never the current one.
- **The joystick in the player.** On port 1 or 2: right and left go to the next and the previous file, Fire + right and left to the next and the previous tune of the same file, up and down set the volume, and Fire alone pauses and resumes.
- **Mute voices or whole SIDs.** Keys 1 to 3 turn the voices of the first SID off and on, 4 to 6 those of the second, 7 to 9 the third, and 0, − and + the fourth; ALT + 1 to ALT + 4 do the same for whole SIDs. Leaving the player turns every voice back on.
- **Left, centre or right.** F1 to F4 move the first to fourth SID to the next side with each press (L, C, R, then L again), and a notice shows the change. The sides hold for all tunes with the same number of SIDs until you leave the player; with Sound > Channels set to Mono there are no sides, and F1-F4 say CHANNELS: MONO.
- **Time, rate and volume.** The third line shows the music time, which stops on pause and restarts at zero with each tune, and the play rate: PAL 50Hz, NTSC 60Hz, or CIA with the value the tune put in the timer. When you change the volume, a horizontal segmented bar shows it for a second under the SID labels, with the percentage on its right and MUTE in red at zero.
- **Show or hide.** V, T and N show and hide the VU meters, the tune time and the lines with the tune name.
- **Aspect ratio in the player.** The \\ key switches between 4:3 and 16:9 without ALT; on an Italian keyboard both the \\ key next to 1 and the < > key next to the left SHIFT do it. Outside the player, \\ without ALT stays a C64 key.
- **Player screen and keys.** Inside the player the status bar stays hidden so it doesn't cover the bars, and ALT + W does nothing, since a tune can't be heard at double speed. Other ALT keys that don't apply show NOT IN SID PLAYER.
- **The previous and next file already loaded.** With Preload next/prev file on (the default) the player reads the previous and the next file in the background while the tune plays: the next or the previous file starts at once, from the network volumes too.

### Radio SID

- **A machine of its own.** In the Switch menu the Radio SID folder has the video entries of the C64: choosing one restarts the Raspberry as the Radio SID, a SID player that plays the radios of SID music, and it stays so at the next power-ons. A C64 entry of the Switch menu goes back. It needs the network.
- **24 stations out of the box.** The SID Station (with a spare address), DeepSID Infinity Radio, SLAY Radio, Nectarine Demoscene Radio and SceneSat, five radios that play SIDs together with Amiga and console music (CVGM.net, CGM UK DemoScene Radio, ModFM, Kaaosradio Chiptune and Radio PARALAX), and 14 HVSC stations: HVSC: GAMES, HVSC: DEMOS and twelve composers. DeepSID Infinity Radio and the HVSC stations pick a tune of the High Voltage SID Collection at random and play the real SID with our reSID, from the tune's start song for as long as it lasts, then another one.
- **Your own stations.** `radio-sid.txt`, in the root of the card, adds MP3 stations or a folder of the HVSC, up to 40 stations in all.
- **The screen.** The station name, the VU meters (with the MP3 stations 6 bars per channel, split by frequency from bass to treble; with the SIDs 3), the date, the time, the tune that plays (on two lines when it is long) and, if you chose a city, the temperature. With the SIDs the time of the tune is there too.
- **The keys.** Left and right (as the joystick) go to the previous and next station, and STATION 2 OF 24 appears at the bottom; ALT + S (or Radio SID > Station...) opens the list of the stations, and ENTER switches to the chosen one; ALT + C (or Weather city list...) opens the list of the 194 capitals of the world for the temperature; up and down set the volume; P and Fire pause and resume; R picks a random station. The player keys that change tune or jump in a tune say NOT IN THE RADIO.
- **Smooth playback.** An MP3 station collects six seconds of music before it plays. In pause it keeps filling its buffer, and on resume it plays at once, from where it was.
- **RADIO-LOG.TXT.** In the root of the card, like NET-LOG.TXT, it tells what the stream of an MP3 station does, one line per event: the connection, the answer, when it starts to play, every gap with the network speed of the seconds before, and every 10 seconds the speed of the network and of the station. It is written when the menu opens and when the station changes, never while it plays.
- **Bands, mute and engine.** With MP3 stations each of the six bands of a channel shows its upper frequency, and keys 1 and 2 mute the left and the right channel; on the SID stations S switches between reSID and reSIDfp, and the radio remembers it.

### Disks, tapes and cartridges

- **Up to four drives.** Drives 8, 9, 10 and 11 work at the same time, with fifteen disk image formats: `.d64` `.d67` `.d71` `.d80` `.d81` `.d82` `.d1m` `.d2m` `.d4m` `.g64` `.g71` `.g41` `.p64` `.x64` `.dhd`. `.nib` images (the low-level copies made with nibtools, protected disks included) are attached and started like the others: BMC64-NG converts them to `.g64` in the `/nib-g64` folder with the nibconv code of nibtools (not in Plus4Emu, which does not read `.g64` files). ALT + 8 and ALT + 9 attach a disk to drive 8 or 9, and with SHIFT they detach it.
- **A model for each drive.** Each drive can be a 1541, 1541-II, 1570, 1571, 1581 or none, and the Plus/4 adds the 1551. ALT and a number key set the model of drive 8, and ALT + SHIFT and a number key that of drive 9.
- **The sound of the disk going in and out.** With Prefs > Drive sound emulation on, attaching and detaching an image makes the sound of the disk going into and out of the real drive, along with the motor and the head. These sounds come from the Ultimate-II+; the 1581 has its own set, quieter, as a 3.5" drive is.
- **True 1541 emulation.** The drive runs its own processor and program, like the original, so fast loaders and the copy protections of vintage games work.
- **Drives that talk to each other.** With two or more drives on, programs that make two drives talk on the serial cable without going through the computer work: before touching the cable a drive brings the others up to its time, as the computer does with the drives. With one drive nothing changes; with two or more drives on, the Raspberry does a little more computing.
- **Card folders in Plus4Emu.** In Plus4Emu, turn on IEC FileSystem for Drive 8 or Drive 9 to read the files in the card's folder; the choice is saved.
- **Blank disks.** Create new, empty disk images from the menu.
- **The disk at every power-on.** Drives > Default disk chooses an image and a unit (8, 9, 10 or 11). At every power-on that image is attached by itself, if the unit is empty, and if the unit is off it is switched on by itself. By default there is no image.
- **Keep disks at boot.** With Drives > Keep disks at boot set to Yes, Save settings remembers the disks attached to drives 8 to 11 and attaches them again at every power-on.
- **Tapes with recorder controls.** `.tap` and `.t64` tapes come with a tape counter and recorder keys: ALT + ↑ is PLAY, ALT + ↓ is STOP, ALT + → fast-forwards and ALT + ← rewinds, twice as fast with SHIFT. ALT + DEL resets the counter.
- **Cartridges at power-on too.** Insert `.crt` and `.bin` cartridges with ALT + C and remove them with ALT + SHIFT + C. On the C64 and C128, Cartridge > Set current cart default makes the inserted cartridge start at every power-on and saves by itself; choose it again after removing the cartridge to undo it.
- **EasyFlash saves.** What a game writes into the flash goes back into its `.crt` file, with Cartridge > Save EasyFlash Now or by itself when you remove or change the cartridge. It also saves when you power off, restart or switch machine. The `.crt` is rewritten only if the game wrote to the flash: a game that only reads leaves its file untouched. Cartridge > EasyFlash Write CRT and EasyFlash Optimize CRT are the two VICE settings for it (both on by default): with Write CRT off the file is never touched by itself, and with Optimize CRT off the saved file keeps the empty blocks too.
- **Magic Desk Plus saves.** On the C64 and C128, what the program writes to the cartridge's SRAM and EEPROM stays in two files next to the `.crt`, with the same name and the extensions `.srm` and `.eep`. Cartridge > Save Magic Desk Plus Now writes them at once, and Auto-save Magic Desk Plus, on by default, writes them by itself when the cartridge is detached or another one is attached, and also when you power off, restart or switch machine.
- **Programs and autostart.** Load `.prg` programs directly, or pick a PRG or disk file with ALT + A and it starts by itself. With true drive emulation, VICE puts the `.prg` on a disk it writes in the card's root, such as `autostart-PLUS4.d64`; you can delete it, and it comes back next time. On the PET, Autostart Prg... starts `.prg` files.
- **PRG loading.** The PRG loading item of the main menu says how a `.prg` starts with autostart: Via disk image, the default, or Direct to RAM, which always puts it straight into RAM, even with the drive on.
- **Long file names.** Disks, tapes, cartridges and programs with names up to 255 characters, the most the card allows, attach and start from the menu like any other file.
- **Search in file lists.** Type the first letters: already as you type, with no ENTER, only the files and folders that start that way remain, and ENTER takes you to the first one. Case doesn't matter, ? stands for any single character, and `*lair` finds names that contain "lair". If no name starts that way, the search looks inside the names, so `12` finds `DrL-12-850.reu`.
- **REU memory expansion.** The REU goes from 512 KB to 16 MB: ALT + E turns it on and off and ALT + SHIFT + E changes its size. Games and demos that use it load their .REU image from the `/REU` folder with ALT + 0, and ALT + SHIFT + 0 detaches the file while the REU stays on.
- **REU contents saved.** With Ram Expansion Unit (REU) > Ram Image (optional) > Auto-save image turned on (it is off by default), BMC64-NG rewrites the .REU file when you power off, restart or switch machine. Pulling the plug doesn't save, and for game images such as Dragon's Lair it's best left off.
- **.zip and .7z files as folders.** In the file lists of the card, the USB sticks and the NAS a `.zip` or a `.7z` opens like a folder: the disks, programs, cartridges and tapes inside start or attach as outside, and a disk written by a program goes back into the archive.
- **Autostart Prg/Disk/Crt/Tape.** The autostart entry also starts `.crt` cartridges and `.tap` tapes. As on the U2+, a cartridge switches the REU off only if it uses the REU's addresses (`$DF00`-`$DFFF`).
- **More VIC-20 cartridges.** A 32K `.20` and a 16K `.60` start with autostart, and the 4K `.30`, `.50` and `.70` chips attach.

### Real hardware and USB

- **Real Commodore drives.** An XUM1541 adapter connects a real 1541, 1571 or 1581 so you can read your original disks (ALT + 7 for drive 8, ALT + SHIFT + 7 for drive 9). Several drives can be daisy-chained on different device numbers, and a Pi1541, which emulates a 1541 and a 1581, works too.
- **XUM1541 on an Arduino Pro Micro.** It works too: a user runs it with a real 1541, through machine changes and restarts of the Raspberry. BMC64-NG is tested with a ZoomFloppy.
- **Programs with their own fast loader on a real drive.** Many games and copiers put a loader of their own into the drive, which talks to the computer on wires the XUM1541 adapter does not carry: through the adapter they cannot work, as with VICE on a PC. The machine does not stop: the drive finishes the file by itself (FAST STOP on the status bar) and Reset puts everything back, with the Pi1541 disk still attached.
- **Drive on XUM1541: Pi1541, Commodore or both.** In the Drives menu you say what is on the XUM1541 adapter. With Commodore, for a real 1541 or another Commodore drive, the drive gets the line reset as on a real Commodore: at power-on, at every machine switch and at every reset, so a drive left stuck by the previous machine starts again by itself. With Pi1541 + Commodore you keep a Commodore drive and a Pi1541 on the same cable, each with its own number: resets work as with the Pi1541, and at power-on the line is pulled only if a drive was left stuck. With Pi1541, the default, resets do not touch the line, so the Pi1541 keeps its disk. It is one choice for all machines, kept by itself without Save settings.
- **Directory of Drive on XUM1541.** In the Drives menu it shows the directory of the disk in each drive on the XUM1541 adapter, one drive after the other, read straight from the disk sectors as copy programs do: every entry, also the ones the BASIC LOAD"$" does not show (some disks, like the Super Kit 1541, have characters in their names that stop LIST halfway, on a real C64 too). It reads 1541, 1570, 1571 and 1581 disks.
- **Reset Drive on XUM1541.** In the Drives menu it puts the adapter back on its feet and restarts every drive on it, and the page says how it went, drive by drive. A Pi1541 restarts with the UJ command and keeps its image. A Commodore drive gets the line reset, held until the drive takes it (up to 3 seconds): Bus reset taken, N ms says it restarted; Bus reset not taken, 3 s that the reset wire does not reach it (the cable, or the reset input of the drive), and the UJ command is tried; does not answer that it must be switched off and on.
- **The fast loader with two drives on the cable.** The BMC64-NG fast loader uses a wire that every drive switched on hears, so it works only with one drive alone on the cable. With another drive switched on the file loads at normal speed, and the status bar says so, for example FAST OFF: DRIVE 9 ON BUS TOO.
- **Real Drive: Try the fast loader.** In the Drives menu it loads the first file of the disk twice, with the BMC64-NG fast loader and the usual way, and says how fast each one is and whether the bytes are the same (a 1541 alone on the cable).
- **The real drive, faster and steadier.** The bytes written to the real drive go out in blocks of 64 (before, three USB transfers for each byte); the speed in the status bar no longer counts the time the machine waits for the USB, as in VICE; and a Warp you switched on stays on while the real drive loads. With a Commodore drive attached to the XUM1541 but switched off, the machine no longer waits at power-on: after a few seconds it says DEVICE NOT PRESENT, the next calls answer at once without stopping the machine or the Wi-Fi, and once the drive is switched on the first LOAD finds it. On the Pi 3, if the real drive does not answer for 15 seconds the exchange gives up, the real drive is switched off and the machine goes on.
- **The real drive without the drive ROMs.** Change Model... of a unit has the Real drive entry, like ALT + 7, even when the card has no drive ROMs.
- **The XUM that arrives late.** With the real drive saved, at power-on and after a machine change the XUM1541 is waited for up to 12 seconds, then the unit goes back to the emulated drive and NO XUM FOUND appears. An XUM built on a Pro Micro takes about 10 seconds to show up, a ZoomFloppy 3.
- **USB devices after a restart.** A device that does not make itself known after a restart or a machine switch is tried again by itself: up to three times on the Pi 5 and 500, up to four on the Pi 4 and 400. At startup the USB waits for the devices as long as BMC64 5.4.5 does, a little less than before.
- **USB mice that declare the buttons before the pointer** (for example the Microsoft 045e:0737): the buttons work and the pointer moves right, and a mouse with an unusual descriptor no longer stops the Raspberry.
- **A USB device unplugged while the Raspberry was sending it data** (for example the Caps Lock LED to a keyboard) no longer stops the Raspberry.
- **USB Off at Restart.** On the Pi 4 and 400, if a USB device does not answer after a restart or a machine switch until you unplug it, this entry of the main menu switches all the USB sockets off before every restart made from the menu, for 1.0 to 5.0 seconds, like unplugging the devices. Off by default; ENTER asks to restart, and that restart already uses the new choice.
- **USB and GPIO joysticks.** USB joysticks and gamepads work on up to four ports, ten with the V8 adapter, and so do vintage joysticks through an adapter on the Pi's pins. ALT + J swaps the two joystick ports.
- **Gamepad buttons.** Joyports > Configure USB Gamepad 1... (and 2, 3, 4): Mapping Mode on Automatic, the default, uses the right profile for the pads BMC64-NG knows and a generic one for the others. On Custom the assignments are yours and they stay: Assignments by Button... gives a function to each button, Assignments by Function... a button to each function, and Clear a Button... removes an assignment.
- **Gamepad POTs.** On the same page POT X and POT Y have their Up and Down values, and the computer really reads these numbers: the Up ones at rest, the Down ones with the button pressed. With Hat+POTX/Y Paddles the analog axes of the gamepad reach the SID as paddles.
- **Autofire.** Right below Joyports, the Autofire menu has Port 1 and Port 2 (one port on the VIC-20): Off, the default, Slow or Fast. With Slow and Fast, while you hold the fire button down, the port fires by itself about 7 or 14 times a second, whatever joystick is on it. It is kept with Save settings.
- **Userport joystick adapters.** Joyports > Userport Joystick Adapter adds joystick ports on the userport, with the adapter types VICE 3.10 has for each machine: CGA, PET, OEM, HIT, Kingsoft, Starbyte and WOJ on the C64 and C128; CGA, PET, OEM and WOJ on the VIC-20 and the PET; Synergy and WOJ on the Plus/4 with VICE. The V8 adapter (C64, SuperCPU, C128, VIC-20 and PET) has eight joysticks, for the programs written for it: Port 3 and Port 4 are the first two, and the V8 Ports 5-10 folder has the others. The type you save comes back at the next start.
- **Mouse.** In Joyports, set Port 1 or Port 2 to USB Mouse. Mouse > Type says which mouse it is: the Commodore 1351 by default, then NEOS, Amiga, Atari CX-22, Atari ST, SmartMouse, Micromys and the Commodore 1350, which the computer reads as a joystick. Sensitivity (%) sets how much it moves, from 10 to 200.
- **Spinner as a paddle.** On the C64, C128 and VIC-20, Joyports > Port 1 or Port 2 > USB Spinner (Paddle) turns the wheel of a USB mouse into a paddle, as the MiSTer does. A spinner that the Pi sees as a mouse with a wheel works too, such as the one on the TAITO EGRET II mini: each click moves the paddle one step, from 0 to 255, and any mouse button is the paddle button. Spinner Sensitivity, in the same menu, sets how far each click moves it, from 25% to 400%.
- **The XUM1541 on the Pi 3.** Behind the board's USB hub every transfer goes in two steps (split transfers), and the USB controller no longer gives them up too early. Every XUM failure is written to `XUM-GUASTI.TXT`, which stays from one boot to the next.
- **Slow USB devices on a hub, on the Pi 3.** Keyboards, mice and joysticks on a USB 2.0 hub with a single transaction translator no longer block: their split transfers go one at a time, as that hub wants.
- **XInput pads of other brands.** Pads and wireless dongles that talk like an Xbox pad get their driver from the type of their interface; the EasySMX wireless dongle (`2F24:0091`) gets the Xbox 360 profile.

### Keyboard and controls

- **Keyboard maps.** There are positional and symbolic keyboard maps, and US, IT, UK and DE layouts.
- **Keyrah V3.** In Keyboard, Mapping has a Keyrah V3 choice (after Custom) on the C64, cycle exact and standard, also with the SuperCPU: the map made for the Keyrah V3, which sends Page Down, End and Backslash for the C64 keys =, £ and up arrow. Save settings keeps it. It needs a Keyrah V3 with firmware 260918 or later: with older firmware (up to 241121-1) no program based on Circle, this one included, sees any key. The firmware is free on the Individual Computers wiki (https://wiki.icomp.de/wiki/Keyrah_V3). In USB-LOG.TXT the old firmware shows the Keyrah V3 with six int3-0-0 interfaces and no keyboard, and the new one shows two int3-1-1 and the keyboards ukbd1 and ukbd2. With the firmware updated as the wiki says, the Keyrah V3 works perfectly on a Raspberry Pi 5: thanks to Dario for the test.
- **The C128 keyboard on a Tynemouth adapter.** In Keyboard, Mapping has a Tynemouth choice (after Keyrah V3) on the C64, the C128, the VIC-20 and the Plus/4, with Andrea's maps for the C128 keyboard on the Tynemouth in normal mode. With `tynemouth=1` in `cmdline.txt` the SHIFT symbols (`SHIFT + @`, `*`, `+` and `£`), RUN/STOP + RESTORE and SHIFT + CLR HOME work with the real keys too; C= + @ (and `*`, `+`, `:`, `£` and the up arrow) types the graphic character without changing the character set, SHIFT + £ is F13, CTRL + F1-F8 use the real CTRL, the left arrow types the arrow on the C64 and the VIC-20, and on the C128 F3 held for more than a second is the 40/80 DISPLAY key. CTRL + a key works with adapters like this one, which release CTRL in the same USB report as the key.
- **A real C64 keyboard on the Plus/4.** On the VICE Plus/4 and on Plus4Emu, with the Positional and Maxi Positional mappings, every key of a C64 keyboard on a Keyrah V2 or on the GPIO gives what is written on it: SHIFT + CRSR, SHIFT + F1, F3, F5 and F7 (F2, F4, F6 and HELP), the up and left arrows and the pi sign as on the C64, and SHIFT + left arrow is ESC. Before, the GPIO had the C16 layout and Plus4Emu had other maps. The maps are the `rpi_pos.vkm` and `rpi_maxi_pos.vkm` files of the `PLUS4` and `PLUS4EMU` folders: copy them together with the kernels.
- **Caps Lock LED.** Keyboard > Caps Lock LED chooses what the LED of USB keyboards does: Shift Lock (the default: it follows the machine's SHIFT LOCK), Always On or Off, for the boards that turn a real Commodore keyboard into a USB keyboard.
- **The joystick port from the file name.** A file with (J1) or (J2) in its name moves the joystick to port 1 or port 2 when it starts, as ALT + J does (the Batocera convention); a file without the tag puts the ports back. Not on the VIC-20 and the PET, which have one port.
- **Your own keyboard map.** In Keyboard, set Mapping to Custom and open Mapping Editor...: one row for every key of the machine (C64, C128, VIC-20, SuperCPU, PET and Plus/4 with VICE), and ENTER and then the PC key to give it. Save & Apply saves it and uses it at once, and Restore Defaults... goes back to the Positional one.
- **Caps Lock.** The Caps Lock of a USB keyboard is SHIFT LOCK on every machine and with every mapping, as in VICE, also together with a real C64 keyboard on a Keyrah. On the C128 the CAPS LOCK key stays on ALT + F4.
- **The C128's extra keys.** ESC, TAB, ALT, CAPS LOCK, HELP, LINE FEED, 40/80 DISPLAY and NO SCROLL are on ALT + F1 to ALT + F8, in the order of the real machine. Seven also have a key of their own: F9 ESC, F10 TAB, F11 40/80 DISPLAY, End HELP, Page Down LINE FEED, Scroll Lock NO SCROLL, Pause CAPS LOCK.
- **RESTORE key.** The RESTORE key is there, the one that triggers the non-maskable interrupt on the real C64. PgUp is a second RESTORE in the Symbolic and Maxi mappings too (C64, C128 also in C64 mode, VIC-20 and SuperCPU), as in VICE, so the RESTORE of the Keyrah V2 works with every mapping. The Plus/4 and the PET have no RESTORE, as on the real machines, and the Restore key line of the Keyboard menu says none on this machine.
- **Keyboard as joystick.** Keyset turns keys you choose into a joystick. PotX and PotY are the second and third button, for the games that use them, as on USB gamepads.
- **Restart and shutdown from the real C64 keyboard.** In the Keyboard menu, the C= + F1…F12 and CTRL + F1…F12 hotkeys can be Reboot BMC64-NG or Power Off BMC64-NG, for the C64 keyboard on a Keyrah, which has neither ALT nor a power key. The hotkey asks REBOOT? or POWER OFF? at the bottom: the same hotkey again within five seconds confirms, ESC (RUN/STOP on the C64 keyboard) cancels.
- **More hotkey choices.** The same hotkeys can also be Attach Tape, Attach Cart, Attach Drive 8, 9, 10 or 11 (the file list while the machine runs), Screenshot, SID OSD (a box with the SID entries of the Sound menu, changed with the arrow keys while the music plays), SD Card Sharing, Machine Switch OSD (the machine folders of the Switch menu), Favourite Machines or SID Player OSD (the list of the .SID files, like ALT + S, also from a real C64 keyboard). The same functions can be put on the gamepad buttons, in Assignments by Button... and Assignments by Function...
- **The PET keyboard like the C64.** On the PET, Mapping also has the map with the C64 keys, named after the running model (PET 4032 (C64 Keys), PET 8032 (C64 Keys) and so on): each key of a C64 keyboard gives the key written on it.
- **Italian, British and German PET keyboards.** On the PET, Layout chooses US, Italiana, British or Deutsch with Mapping set to Symbolic, on the graphics and on the business models.
- **CTRL with adapters that release it together with the key.** A CTRL held before a key stays held while that key is down, so CTRL + 1…8 (the colours) work with adapters such as the Tynemouth in normal mode.

### Menu and usability

- **One-key menu.** F12 opens and closes the menu; the arrow keys move, ENTER chooses, and a letter jumps to the next entry that starts with it (S for Sound). ALT + ↑ and ALT + ↓ jump by blocks, like PgUp and PgDn, on the Pi 400, 500 and 500+ keyboards and on USB keyboards. Save settings keeps your setup for the next start.
- **Back where you left it.** F12 opens the menu again on the last item you touched, with the folders open as you left them.
- **A faster menu.** A key held down repeats after 0.3 seconds and speeds up to one row per frame, 50 rows a second at 50 Hz.
- **Favourite Machines.** Machine > Favourite Machines... keeps up to 16 machines set up like the entries of the Switch menu, the SID Player and the Radio SID included: Switch to this machine, Rename, Move up and Remove, and Add current machine or Add from Switch list... to add one. The list is `favmachines.txt` on the card, and Favourite Machines is also one of the choices of the C= and CTRL hotkeys.
- **Quick Access.** SPACE on a switch, a choice, a button or a number of the main menu puts it in one of the ten slots of Quick Access..., at the top of the menu, and ENTER on a slot takes you to its entry, opening the folders. ESC in the main menu goes to Quick Access..., and a second ESC closes the menu.
- **Mouse in the menu.** Inside the menu the pointer picks the row, the left button is ENTER and the right one goes back; the wheel scrolls the list and changes the numbers. With the menu closed the mouse belongs to the Commodore. Prefs > Mouse in Menu turns it off.
- **Menu size.** Prefs > Menu Scale % sets the size of the menu, from 75 to 115%, and Row Gap px the space between the rows.
- **Favourites.** In the file lists F4 (SHIFT + F3 on the C64 keyboard) adds the file under the cursor to the favourites or removes it, and a favourite shows a star. Favourites..., under Autostart in the main menu, lists them, and ALT + F opens them directly: ENTER starts the chosen one, F4, F8 or Del remove it. There is room for 200, on the card and on USB sticks. At the top of the list Sort A-Z and Sort Z-A put them in order by name (case does not matter), and SPACE picks one up (MOVE appears on the right) to move it with up and down; SPACE or ENTER drops it. The order stays in `favourites.txt`, and a new favourite goes to the bottom. Each machine has its own list, in the `favourites.txt` of its folder on the card (`C64`, `C128`, `VIC20`, `PLUS4` and `PET`); the first time, it starts from a copy of the old list in the root of the card. The SID Player has the play list instead.
- **Rename and delete.** In the file lists F2 renames and F8 or Del deletes files and folders (SHIFT + F1 and SHIFT + F7 on the C64 keyboard), on the card, on the NAS and on USB sticks. Delete asks first, with the cursor on Cancel; a file in use and the files the Pi needs to start are not touched.
- **Inside images and text files.** In a file list, ← goes to the folder above and → enters the one under the cursor; → on a disk image shows its programs, and ENTER starts one. ENTER on a text file shows it, up to 8 KB.
- **Long names scroll.** A name too long for its line scrolls while the cursor is on it, in the menus and in the file lists.
- **Shortcut list in the menu.** The Shortcut Keys entry shows the list of shortcuts, always up to date.
- **Status bar.** It shows drives 8 and 9 with a green power LED and a red activity LED, the current track including half tracks, and the tape counter; ALT + O hides it and brings it back. The CPU temperature and the CPU and GPU clocks show at the top of the menu as well as on the second line (ALT + SHIFT + O), which also shows the time, hours and minutes (--:-- until it arrives from the network).
- **The resolution at the top of the menu.** The first line of the main menu ends with the resolution going out at that moment, for example C64 PAL 50Hz HDMI 1080p; on the Pi 3 too it is the screen's resolution, 1080p or 720p.
- **The temperature of your city.** Network > Weather, on every machine, takes the name of a city (Turin or, in Italian, Torino), and its temperature shows at the top of the menu, right of the time, updated every minute. With the field empty it says Insert your city here.
- **Date and time.** The top of the main menu shows the date and time from the network (NTP), with the time zone and daylight saving of the Network menu; files seen through SD Card Sharing get the same time.
- **The time server from the menu.** Network > NTP has Enable NTP, on by default, Server 1 (pool.ntp.org), Server 2, the spare one, and Sync interval. Save & Apply works at once, without a restart, and Sync now asks for the time now.
- **Files without a network.** Until the time arrives, the files the Pi writes on the card take the most recent date among the files in the root of the card. Before, Windows showed them as 1601.
- **The lights of each drive model.** Each drive shows the lights of its real model: two round lights on the 1541, 1541-II and 1570 (green power on the left, red activity on the right), two wide bars on the 1571 with the red power light on the left, and two bars on the 1581 with the red one on the left, switched by the drive's DOS. The track shows with its half track (18.0, 18.5).
- **Warp speed.** ALT + W runs the machine as fast as the Pi allows, to skip long loading times.
- **Machine snapshots.** Save the exact state of the machine and pick it up later.
- **Hard and soft reset.** ALT + R is a hard reset that clears memory, the one that restarts a game; ALT + SHIFT + R is a soft reset that keeps memory, handy for changing or studying code in memory.
- **Pi restart and shutdown.** ALT + ESC restarts the Pi and ALT + SHIFT + ESC shuts it down, each after a second press to confirm; ESC alone cancels. On the Pi 500 and 500+ the power button works too, and on the Pi 400 Fn + F10. They also work with the menu open, and in the SID player. In the menu, Reboot BMC64-NG and Power Off BMC64-NG are in the System options folder, right below Reset.
- **Overclock and underclock.** CPU Clock... sets the CPU from -20% to +20% of the stock frequency of that Raspberry (on the Pi 3 up to +10%), and GPU Clock... raises the GPU by 10% or 20%, with frequencies that have already been tested. The choice belongs to the Pi it was made on: the same card in another Pi starts at that Pi's frequencies.
- **Overclocking...** For those who want to go beyond CPU Clock and GPU Clock, this item of the main menu (from the Pi 4 on) has Voltage Offset, Temperature Limit, Core Clock and V3D Clock. Apply & Reboot writes them to config.txt and restarts, and Restore Defaults sets Auto again. `force_turbo` is never written from here.
- **The warranty bit.** The firmware sets it for good when it finds `force_turbo=1` together with a raised voltage, and BMC64-NG never writes the two together.
- **The fan.** A fan on the Pi 5 connector, or on pin 8 (GPIO 14) of the Pi 4, is set with the Fan item of the main menu: Auto, the default, works like Raspberry Pi OS, or by hand from 0% to 100%. With `gpiofanpin=` in cmdline.txt, a fan on another pin switches on and off by itself with the temperature.
- **Your own lines for config.txt.** The lines of `user_config.txt`, in the root of the card, go at the end of `config.txt` at every machine switch and win over those of the machine's profile (`[PAL]` and `[NTSC]` for the PAL or NTSC machines only). The BMC64-NG archives never contain this file, so an update never touches it.
- **ROMs from the right folder.** The pages that load a machine ROM open in the folder of that machine, and Change ROM... of the drives in DRIVES.
- **The version.** The first line of About tells which version is on the card.
- **System options.** Reboot BMC64-NG and Power Off BMC64-NG are in the System options folder, right below Reset.
- **Hard Reset puts back what autostart changed.** The joystick port chosen by (J1) or (J2) and the VIC-20 memory chosen from the file name go back as they were before the autostart.
- **Load Snapshot brings the screen back.** After loading a snapshot the screen goes on with the program, also with snapshots saved by earlier versions.
- **The menu no longer flips an entry by itself.** Entries that close the menu when they change, like SuperCPU 64 and System Mode, no longer change again at the next opening of the menu.
- **+25% and +30% on the Pi 5 and the 500, SDRAM Clock on the Pi 3.** On the Pi 5 and the 500 CPU Clock and GPU Clock go up to +30%; on the Pi 3 SDRAM Clock... sets the memory to -10%, Stock or +10%.

### Network

- **Network on every machine.** Cable or Wi-Fi on all machines, on the Pi 3, 4, 400, 5 and 500 (Network > Network Device; the 3 A+ has no Ethernet port). The Pi 3 B uses the three `brcmfmac43430-sdio` files in `/firmware`, already on the card. On the Pi 5 and 500 the Wi-Fi uses the three `brcmfmac43455-sdio.raspberrypi,5-model-b` files in `/firmware`, already on the card. The Pi 400 has a different Wi-Fi chip and uses the three `brcmfmac43456-sdio` files, also in `/firmware`; if the chip cannot start, the WiFi SSID window says why and the machine keeps running.
- **Wired network on the Pi 5 of revision 1.7.** These boards have a different Ethernet chip (MaxLinear MXL86110 instead of the Broadcom BCM54213PE): BMC64-NG sets up each one in its own way, and the PHY ID line of NET-LOG.TXT tells which chip is there.
- **Wi-Fi from the menu.** Network > WiFi Settings > WiFi SSID scans without restarting and lists the networks with band (MHz), channel (CH) and signal (RSSI). Set WiFi Country Code to your country (IT for Italy), then Enter Password & Reboot: Save & Reboot saves, switches to Wi-Fi and restarts.
- **DHCP or a static address.** IP Address Mode (reboot) is DHCP by default, and the Static IP, Netmask, Gateway and DNS fields show what the router gave; set it to Static to type your own. The Pi shows up on the router with a name that tells the model: BMC64-NG-3, BMC64-NG-3P (Pi 3 B+), BMC64-NG-3A (Pi 3 A+), BMC64-NG-4, BMC64-NG-400, BMC64-NG-5, BMC64-NG-500, BMC64-NG-500P (Pi 500+), BMC64-NG-CM4 or BMC64-NG-CM5, so two of them on the same network each have their own.
- **Daylight saving time.** Daylight Saving (reboot), under Timezone (reboot), is Off, On or Auto (EU), which follows the European rules by itself.
- **The card from your PC.** SD Card Sharing... in the main menu opens the microSD to your home PC without taking it out of the Pi. In Windows File Explorer type `\\BMC64-NG-400\sdcard`, with the name of your Pi, or `\\` and the address shown in the box; the user is bmc64 and the password bmc64 (Network > Sharing Password changes it). The emulation pauses while the card is shared, attached disks are saved first, and the files the machine is using can't be deleted or overwritten. While sharing is on, the Pi also shows up with its name in the Network folder of File Explorer. If a read or a write from the PC fails, the exact reason goes into SMB-LOG.TXT on the card. If a transfer from the card stops half-way, the card reader puts itself back in order and does it again, as Linux does, and SMB-LOG.TXT says so. Stop Sharing ends it. From Linux the card opens with `smb://` and the address, with `/sdcard/` at the end, or with `mount -t cifs`.
- **The card over FTP.** While SD Card Sharing is open the card can also be reached over FTP, at the address of the Also FTP: line, with the same user and password. There is no encryption: use it at home.
- **The card in the browser.** While SD Card Sharing is open, with the emulation paused, the WebUI of BMC64 v5.6.0 opens in the browser of the PC or of the phone, at the address of the Also WEB: line, with the password of the sharing: the state of the Raspberry, and the files of the card to download, upload, rename and delete, attach to the drives or start. Without encryption (HTTP): for use at home.
- **Copies that reach the end.** Long copies from Windows to the card over Wi-Fi no longer stop half-way: the Wi-Fi chip that stopped sending is started again, the TCP puts packets that arrive out of order back in line and resends a missing piece at every acknowledgement, and on the Pi 3 and Pi 4 the Wi-Fi no longer gives up its turn at every packet while the emulator works. The Radio SID and the NAS gain from it too. If a copy fails anyway, retry it, as the sharing window says.
- **A modem like the Ultimate II+.** On the C64 and C128, Network > Modem (SwiftLink), off by default because it takes `$DE00` (leave it off with an EasyFlash), is a SwiftLink at `DE00`, where CCGMS expects it. Dial a BBS with `ATDT` and the address with its port, for example `ATDT bbs.retrocampus.com:6510`; without a port, port 80 is called. Incoming calls arrive on port 3000: the modem rings every 3 seconds, up to 10 times, ATA answers, and ATS0=1 answers by itself. Commands, responses and registers are those of the Ultimate II+, and so is the line: DSR is on while a call is connected, and DCD is always on.
- **A modem on the Plus/4 and the VIC-20.** On the Plus/4 the modem is the built-in ACIA at `$FD00`, as in the original BMC64: always there with VICE, and with Plus4Emu when Network is chosen, only on the models that have the ACIA (Plus/4 and V364). On the VIC-20 it sits on the userport, as device 2 of the KERNAL: Network > Modem (Userport), off by default, and Modem Baud (300, 1200 or 2400; 300 by default), the same as in the terminal program. The userport holds one device, as on the real machine: switching the modem on switches the userport joystick adapter off, and the other way round.
- **The WiC64.** On the C64, with HTTPS too: the WiFi module on the userport, for the programs written for it. Network > WiC64 has Enabled, Default server, Time zone, Remote timeout and Network reporting. It uses the Pi's network, which must be on. The userport holds one thing only, as on the real machine.
- **Games from a NAS, as on the MiSTer.** The NAS item of the main menu takes the NAS address, user name and password (empty for a guest) and the SMB version (Auto, or 2.0 to 3.1.1). NAS Path holds the share and the folder the browser starts from, one for each machine; like the other fields it is empty until you type it, for example `Mister\games\C64` on a MiSTer NAS. In the file browser the first line chooses the volume: SD, USB or NAS. Disks, tapes, cartridges and programs work as from the card, up to 32 MB; what a game saves goes back to the NAS when the drive light goes off, or to the card's `NAS-NON-SALVATI` folder if the NAS doesn't answer.
- **The Edicola 8-Bit magazines.** In the file browser the first line chooses the volume, and next to SD, USB and NAS there is E8B: the tapes and programs of the newsstand magazines collected by Edicola 8-Bit (www.edicola8bit.com, by Sovox, who gave permission). The folders are the system (C64, C16 and VIC20), the series, the issue and the game; every issue also has the `(numero completo)` folder with the whole tapes as they came out. The catalog is downloaded the first time and kept in the `edicola8bit` folder of the card. Read only; it needs the network with Internet.
- **CSDb.** On the C64, the C128 and the SID Player the CSDB volume opens CSDb (csdb.dk): the latest releases, Latest additions and the charts, with the releases from 101 to 500 in their own folder. Every release is a folder with the files CSDb keeps for it, a `.zip` opens like a folder, the SIDs the release uses come from the HVSC, and a group's release has an All by folder with all its releases. Releases for other machines have a label, such as [C128], [SCPU], [REU], [EF], [IDE64] or [DTV], and Search CSDb... looks for a word (C128, SCPU, REU, EF, IDE64 and DTV work as filters).
- **Plus/4 World.** On the Plus/4 and the C16 the P4W volume opens the archive of Plus/4 World (plus4world.com) with the folders of the site: Games and Tapes by letter, Software by category, New Stuff and Top List. If the site does not answer, it says so: Plus/4 World is not answering now: try later.
- **More archives.** The Modland volume has the C64 SIDs of modland.com, on the C64 and in the SID Player; the Zimmers volume the Commodore programs of www.zimmers.net, in the folder of the running machine (`.gz` files are unpacked and `.zip` files open like folders); on the C64 the Archive.org volume (the C64 Rom Collection By Ghostware, by initial) and the C64.COM volume (the games and demos of the site, by letter).
- **The High Voltage SID Collection.** On the C64 and in the SID Player the HVSC volume (www.hvsc.de, over HTTPS) has more than 60,000 SIDs in the DEMOS, GAMES and MUSICIANS folders, played like the ones on the card. The first time it downloads the list of the SIDs (5 MB); it needs the time from the network (NTP, on by default), and it is not there with the SuperCPU.
- **Search in the network volumes.** Edicola8bit, the HVSC and CSDb have a search: type a word, and the results go into a Results folder with that word. These volumes are read only and need the network with Internet; the Raspberry presents itself to the sites as BMC64-NG.
- **Disclaimer on the network volumes.** The network volumes open public archives run by others. The feature is meant for homebrew software, public domain software and demoscene productions; those archives, though, may also hold games or programs still under copyright. BMC64-NG does not host them and is not responsible for them: what to open and use is the choice, and the responsibility, of the user.
- **The network log.** Each time you open the menu, if something new happened, the card writes in NET-LOG.TXT what the network did: when the cable lost the link and when it came back, how many seconds it stayed down, the address from the router and its renewals, the Wi-Fi. Nothing is written while you play.
- **Pouet and scene.org.** Two more network volumes on every machine: the demoscene productions of pouet.net (Latest releases, Top, Demos, Games, Intros and Search Pouet...) and the files.scene.org archive.
- **Machine folders in the network volumes.** The root of Edicola8bit, CSDB, Plus4World, Zimmers, Archive.org, C64.COM, Pouet and scene.org has the folders of the machines the site has, the running one first.
- **CSDb results as on the site.** Every result of Search CSDb... is named as on csdb.dk: the label, the name, the type, the group and the date. The search box of CSDb, Pouet, C64.COM and Plus4World also has a Category line: All, Demos, Games or Other.
- **CSDb asks for your e-mail.** The rules of the CSDb service want every program to say how to reach whoever uses it: the first time you open the CSDB volume a box asks for your e-mail, which stays on your card in `csdb.txt` and goes to CSDb with every request. Network > CSDb E-mail changes or removes it; without an e-mail CSDb is not called.

### Safety and diagnostics

- **15-second safety timer.** After you change machine, resolution or refresh rate in the Switch menu, press any key within 15 seconds to keep it, or the previous one comes back by itself (switching to the SID Player has no timer). Safety timer (15s), at the bottom of the Switch menu, turns this off after a confirmation, but then a mode your monitor can't show leaves the screen black until you fix `config.txt` on a PC.
- **HDMI fallback at power-on.** If the port chosen in Video > Main HDMI Output has no monitor or doesn't respond at power-on, the picture goes to the other port.
- **The signal always comes out.** On the Pi 3 the firmware chooses HDMI or composite at every power-on; on the Pi 4 B, without an HDMI TV at power-on the composite turns on, and an HDMI TV brings HDMI back.
- **NOT SAVED warning.** If the .REU file can't be written, for example because it's read-only, the Pi stays on at power-off and shows NOT SAVED; asking again powers it off anyway.
- **NO XUM FOUND warning.** Without the XUM1541 adapter, ALT + 7 shows NO XUM FOUND and the drive stays as it was.
- **PASSI.TXT.** In this version the watchdog is off. PASSI.TXT on the card keeps the last things the machine started and finished (the start-up, the menu entries, the hotkeys). If the Raspberry freezes, after the restart that run is called PASSI-PRIMA.TXT: open an issue on [GitHub](https://github.com/lroby74/BMC64-NG/issues) and attach it with BMC64-DIAG.TXT.
- **Power in the report.** BMC64-DIAG.TXT also says whether the firmware has seen an under-voltage and which firmware is on the card. If the alimentazione line says sottotensione (under-voltage), the first suspect is the power supply or the cable.
- **USB-LOG.TXT on the Pi 4 and 400.** Every start also says whether it comes from a power-on or from a restart without switching off, and the version of the firmware of the USB chip (VIA VL805), so the logs of two Raspberry Pis can be compared.
- **More in the report.** BMC64-DIAG.TXT also gives the last reports of the USB keyboards and pads, how the F12 menu went the last time it was open, and the load of the cores while playing.

## Known issues

- **System Mode on composite video.** On the composite output, ALT+H and the System Mode entry do not switch the signal between 50 and 60 Hz while the machine runs: the new frequency is taken at the next start. On HDMI the switch works on the fly. We will look at it for the next version.

## To do

- 15 kHz CRT monitors through VGA666, Pi2SCART, RGB-Pi 1 and RGB-Pi 2.

## Credits and license

BMC64-NG builds on the work of:
- BMC64 by Randy Rossi & [aminch](https://github.com/aminch), with the WebUI of BMC64 v5.6.0, written by aminch, for the card in the browser;
- BMX by kdre76 (baremetalx.de), for the KMS video, V3D and the CRT shaders, audio, the SuperCPU, the Wi-Fi fixes, the keyboard map editor, the mouse, the menu features, Quick Access, screenshots, the WiC64, Mapping Mode, Overclocking and the attach, screenshot and SID OSD hotkey choices;
- VICE by the VICE Team;
- Circle by Rene Stange, and circle-stdlib by Stephan Mühlstrasser;
- Plus4Emu by Istvan Varga;
- reSID by Dag Lem, and reSIDfp by Antti S. Lankila and Leandro Nini;
- **[Claude Code](https://claude.com/claude-code) (Max plan), used inside VS Code**, which wrote the code of BMC64-NG.

Thanks also to the people who report bugs and test on real hardware, which we cannot always do ourselves:
- retro8bits, for the reports on the picture scaling and the CRT shader presets, the EasyFlash saving and the SID Player menu, and for the issues on the Pixel Filter, the favourites, the C128 autostart and the CMD ROM of the SuperCPU, and for the requests of the play list, of the order of the favourites and of a favourites list for each machine, of the FTP access to the card, of the C64 version on the top line of the menu, of the VIC-20 memory from the file name, of the .zip and .7z files as folders, of the preload of the SID Player and of the screenshots with the Pixel Filter, for the reports on the SID Player tune keys and on the SuperCPU still shown in the Switch menu, and for the tests of the VIC-20 cartridges and memory from the file name;
- Dario, for testing the Keyrah V3 on a Raspberry Pi 5;
- Andrea, for the tests with a real 1541 and an XUM1541 on an Arduino Pro Micro, and for the data, the patch and the maps of the Tynemouth keyboard adapter;
- firefly555, for the reports on building from the public sources;
- Demian1969, for the request of the WebUI while the card is shared;
- Papaxx, one of the BMC64-NG testers;
- Sovox, for the permission to bring the magazines of Edicola 8-Bit (www.edicola8bit.com) to the E8B volume;
- the archives and the radios that the network volumes and the Radio SID open: CSDb, Plus/4 World, Modland, Zimmers, Archive.org, C64.COM, Pouet, scene.org, the High Voltage SID Collection, DeepSID and the stations of the Radio SID.

### On the use of AI

The code of BMC64-NG was written with Claude Code, and it could not have been done without it. That is stated here first, so that nobody has to go looking for it.

What matters is not who typed it, but what was checked. Every change was tested before it reached a release: the real kernels running in QEMU, the emulator code built and run on a PC, Windows as the real client of SD Card Sharing, and then real Raspberry Pi 3, 4, 400, 5 and 500 hardware with real monitors, drives and joysticks. Ideas that looked right on paper were measured and dropped: the GPU underclock was removed after it halved the speed, so GPU Clock now only goes up; and where the hardware sets a limit, the guides say so, such as reSIDfp with eight SIDs on a Pi 4 at the stock clock.

The two objections this kind of note usually gets deserve an answer.

*"We tried AI and the results were a disaster."* — The difference is not the model, it is the environment. In a chat window you paste a file in and get a file out that nobody runs. Here the assistant had a shell: it built the kernels, ran them on test benches and got contradicted by them, again and again, before anything went on a card.

*"AI code is unmaintainable."* — Judge it by what it does: it runs the whole of VICE 3.10 on bare metal, and every release is tested on the hardware before it is published. The [issues page](https://github.com/lroby74/BMC64-NG/issues) is open.

BMC64-NG is licensed under the GNU General Public License v3 ([LICENSE](LICENSE)). VICE, in `third_party/vice-3.10`, is licensed under the GNU GPL v2 or later. Inside there are also miniz (MIT license), mbedtls (Apache 2.0) and the Mozilla certificates (MPL 2.0).
