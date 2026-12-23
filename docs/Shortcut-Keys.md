# BMC64-NG V1.8 — All the shortcuts

These are the shortcuts of the [guide](BMC64-NG%20%E2%80%94%20Guide.md), on their own.

Almost all the shortcuts are **ALT** with another key; adding **SHIFT** gives the second function. The others are in [The keys without ALT](#the-keys-without-alt). The keys that are not in this chapter go to the Commodore.

## Where they work

In the tables, the **where** column names the machines. **All** means C64 (with the SuperCPU too), C64 DTV, C128, VIC-20, Plus/4, Plus4Emu and PET, with the machine running and the menu closed. Three places have rules of their own:

| where you are | what works |
|---|---|
| in the menu and in the lists of files | the keys of [Inside the menu](#inside-the-menu) and of [In the lists of files](#in-the-lists-of-files); with ALT only restart and power off |
| in the SID Player and in the Radio SID | only the combinations in the table [The same combination in three places](#the-same-combination-in-three-places) |
| on the C64 GS | only **ALT** with **C**, **R**, **O** and **ESC**, with SHIFT too. The others say **NOT ON C64 GS** |

## The same combination in three places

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

## Inside the menu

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

## In the lists of files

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

## Programs, disks and cartridges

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

## The drive model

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

## The tape

For the machines with a tape recorder: all except the C64 DTV and the C64 with the SuperCPU on. Without a tape attached, **NO TAPE** appears.

| keys | what they do |
|---|---|
| **ALT + T**, **ALT + SHIFT + T** | attaches and detaches the tape |
| **ALT + up** | PLAY |
| **ALT + down** | STOP |
| **ALT + right**, **ALT + left** | fast forward and rewind |
| **ALT + SHIFT + right**, **ALT + SHIFT + left** | forward and back, at double speed |
| **ALT + DELETE** | resets the tape counter |

## Reset, restart and power off

| keys | what they do | where |
|---|---|---|
| **ALT + R** | **hard** reset: it empties the memory, it is the one that starts a game again | all, and the C64 GS |
| **ALT + SHIFT + R** | **soft** reset: the memory stays, useful for looking at a program | all, and the C64 GS |
| **ALT + ESC** | restarts the Raspberry | everywhere, in the menu and in the SID players too |
| **ALT + SHIFT + ESC** | powers the Raspberry off | everywhere, in the menu and in the SID players too |

The two resets ask for a confirmation: turn the question off with **Prefs** > **Confirm Reset from Emulator**. Press restart and power off twice: the table in [Power off and restart](BMC64-NG%20%E2%80%94%20Guide.md#power-off-and-restart) also has the buttons and the power keys.

## Video and status bar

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

## Sound, speed and joysticks

| keys | what they do | where |
|---|---|---|
| **ALT + +**, **ALT + −** | the volume | all |
| **ALT + M** | mute | all |
| **ALT + S** | opens the SID Player; there **ALT + SHIFT + S** stops it | C64 |
| **ALT + W** | warp, full speed | all |
| **ALT + J** | swaps the joystick ports | C64, C64 DTV, C128, Plus/4 and Plus4Emu. The VIC-20 has only one port, the PET none |

## The keys without ALT

| keys | what they do | where |
|---|---|---|
| **F12**, **SUPER** | the menu | everywhere; SUPER not with **Maxi Positional** and **Tynemouth** |
| **C= + F7**, **CTRL + F7** | the menu, for those who use the C64 keyboard | everywhere. You choose these and the other hotkeys: [The hotkeys](BMC64-NG%20%E2%80%94%20Guide.md#the-hotkeys) |
| **C= + F7**, held for 5 seconds | the safe video mode: [If the screen stays black](BMC64-NG%20%E2%80%94%20Guide.md#if-the-screen-stays-black) | everywhere |
| **ESC** | cancels the restart or power off question; if there is none, it is RUN/STOP on the Commodore | with the machine running |
| **Fn + F10** on the Pi 400, the power key of the 500 and 500+, the button of the Pi 5 | power the Raspberry off: [Power off and restart](BMC64-NG%20%E2%80%94%20Guide.md#power-off-and-restart) | everywhere |
| **F9**, **F10**, **F11**, **PAUSE**, **END**, **PAGE DOWN**, **SCROLL LOCK** | the extra keys of the C128, in the table below | C128 |
| the mouse | chooses, opens, goes back and scrolls: [The menu](BMC64-NG%20%E2%80%94%20Guide.md#the-menu) | in the menu |
| the arrows, the letters, the digits and the F keys | the controls of the music: [Playing](#the-sid-player), [Voices and sides](#the-sid-player) and [The keys of the radio](#the-radio-sid) | SID Player and Radio SID |

## The SID Player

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

| keys | what they do |
|---|---|
| from **1** to **9** | turn a voice off and on again: 1-3 belong to the first SID, 4-6 to the second, 7-9 to the third |
| **0**, **−** and **+** | the three voices of the fourth SID |
| **ALT + 1**...**ALT + 4** | turn a whole SID off and on again |
| **F1**...**F4** | move a SID: to the left (**L**), to the centre (**C**), to the right (**R**) |

With tunes for more than four SIDs there are 24 bars, and they are narrower. The keys **ALT + 1**...**ALT + 8** and **F1**...**F8** work for all eight SIDs; single voices cannot be turned off. On the C64 keyboard F2, F4, F6 and F8 are made with SHIFT.

## The Radio SID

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

## The Commodore 128 keys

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
