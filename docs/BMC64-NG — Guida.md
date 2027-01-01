# BMC64-NG V2.0 — Guida

**Un computer Commodore dentro un Raspberry Pi**

Guida alla versione 2.0 di BMC64-NG, aggiornata il 28 dicembre 2026.

## Indice

- [Che cos'è](#che-cosè)
  - [Da dove viene](#da-dove-viene)
  - [Che cosa offre](#che-cosa-offre)
  - [Come si legge questa guida](#come-si-legge-questa-guida)
- [Che cosa serve](#che-cosa-serve)
  - [I Raspberry Pi](#i-raspberry-pi)
  - [Le differenze fra i modelli](#le-differenze-fra-i-modelli)
  - [Il resto](#il-resto)
- [Come si comincia](#come-si-comincia)
  - [1. Prepara la microSD](#1-prepara-la-microsd)
  - [2. Copia BMC64-NG sulla scheda](#2-copia-bmc64-ng-sulla-scheda)
  - [3. Aggiungi le ROM](#3-aggiungi-le-rom)
  - [4. Aggiungi i tuoi file](#4-aggiungi-i-tuoi-file)
  - [5. Accendi](#5-accendi)
  - [Real frequency o Safety frequency?](#real-frequency-o-safety-frequency)
  - [Se lo schermo resta nero](#se-lo-schermo-resta-nero)
  - [Spegnere e riavviare](#spegnere-e-riavviare)
  - [Aggiornare](#aggiornare)
- [Il menu](#il-menu)
  - [Le righe in cima](#le-righe-in-cima)
  - [Salvare le impostazioni](#salvare-le-impostazioni)
  - [La barra di stato](#la-barra-di-stato)
- [Le macchine](#le-macchine)
  - [Cambiare macchina](#cambiare-macchina)
  - [Il Safety timer](#il-safety-timer)
  - [Le righe per il tuo schermo](#le-righe-per-il-tuo-schermo)
  - [Le macchine preferite](#le-macchine-preferite)
  - [Il Commodore 64](#il-commodore-64)
  - [La SuperCPU 64](#la-supercpu-64)
  - [Il Commodore 64 DTV](#il-commodore-64-dtv)
  - [La MAX Machine](#la-max-machine)
  - [Il Commodore 128](#il-commodore-128)
  - [Il VIC-20](#il-vic-20)
  - [Il Plus/4 e Plus4Emu](#il-plus4-e-plus4emu)
  - [Il PET](#il-pet)
- [File, dischi, nastri e cartucce](#file-dischi-nastri-e-cartucce)
  - [Trovare un file](#trovare-un-file)
  - [Il File Manager](#il-file-manager)
  - [I preferiti](#i-preferiti)
  - [Far partire un programma](#far-partire-un-programma)
  - [I dischetti](#i-dischetti)
  - [Una cartella al posto del dischetto](#una-cartella-al-posto-del-dischetto)
  - [DolphinDOS](#dolphindos)
  - [I drive veri](#i-drive-veri)
  - [I nastri](#i-nastri)
  - [La stampante](#la-stampante)
  - [Le cartucce](#le-cartucce)
  - [La REU](#la-reu)
  - [Le istantanee](#le-istantanee)
- [Il video](#il-video)
  - [Risoluzione e porta HDMI](#risoluzione-e-porta-hdmi)
  - [PAL e NTSC senza riavviare](#pal-e-ntsc-senza-riavviare)
  - [Il quadro vero](#il-quadro-vero)
  - [L'immagine](#limmagine)
  - [L'effetto del tubo catodico](#leffetto-del-tubo-catodico)
  - [Il doppio schermo del C128](#il-doppio-schermo-del-c128)
  - [Il video composito](#il-video-composito)
  - [I monitor VGA](#i-monitor-vga)
  - [Le fotografie dello schermo](#le-fotografie-dello-schermo)
- [Il suono](#il-suono)
  - [Uscita e volume](#uscita-e-volume)
  - [Il SID](#il-sid)
  - [La SID Card](#la-sid-card)
  - [I rumori del drive e del registratore](#i-rumori-del-drive-e-del-registratore)
- [Il SID Player](#il-sid-player)
  - [Suonare](#suonare)
  - [I 50 e i 60 Hz](#i-50-e-i-60-hz)
  - [Le voci e i lati](#le-voci-e-i-lati)
  - [I nomi degli strumenti](#i-nomi-degli-strumenti)
  - [La playlist](#la-playlist)
- [La Radio SID](#la-radio-sid)
  - [I tasti della radio](#i-tasti-della-radio)
  - [Le stazioni](#le-stazioni)
  - [Lo schermo](#lo-schermo)
- [Joystick, mouse e tastiere](#joystick-mouse-e-tastiere)
  - [I joystick e i gamepad](#i-joystick-e-i-gamepad)
  - [La tastiera sullo schermo](#la-tastiera-sullo-schermo)
  - [Il mouse e lo spinner](#il-mouse-e-lo-spinner)
  - [La tastiera del PC](#la-tastiera-del-pc)
  - [La tastiera vera del C64](#la-tastiera-vera-del-c64)
  - [I tasti rapidi](#i-tasti-rapidi)
- [La rete](#la-rete)
  - [Accendere la rete](#accendere-la-rete)
  - [L'ora e il meteo](#lora-e-il-meteo)
  - [La scheda dal PC](#la-scheda-dal-pc)
  - [Il NAS](#il-nas)
  - [I volumi di Internet](#i-volumi-di-internet)
  - [Il modem e il WiC64](#il-modem-e-il-wic64)
- [Il C64 Ultimate](#il-c64-ultimate)
  - [Le sue impostazioni](#le-sue-impostazioni)
  - [Il turbo](#il-turbo)
  - [La memoria e il campionatore](#la-memoria-e-il-campionatore)
  - [I SID](#i-sid)
  - [La Command Interface](#la-command-interface)
  - [I servizi di rete](#i-servizi-di-rete)
  - [I file .cfg](#i-file-cfg)
  - [I colori](#i-colori)
  - [L'immagine del C64 Ultimate](#limmagine-del-c64-ultimate)
  - [Per chi programma](#per-chi-programma)
- [Il MEGA65](#il-mega65)
  - [La ROM e i file di sistema](#la-rom-e-i-file-di-sistema)
  - [La SD del MEGA65](#la-sd-del-mega65)
  - [I dischetti del MEGA65](#i-dischetti-del-mega65)
  - [Un 1581 vero](#un-1581-vero)
  - [La tastiera del MEGA65](#la-tastiera-del-mega65)
  - [Il mouse del MEGA65](#il-mouse-del-mega65)
  - [Il Matrix Mode](#il-matrix-mode)
  - [Le cartucce del MEGA65](#le-cartucce-del-mega65)
  - [Il suono del MEGA65](#il-suono-del-mega65)
  - [L'immagine del MEGA65](#limmagine-del-mega65)
  - [Che cosa non c'è](#che-cosa-non-cè)
- [Velocità e raffreddamento](#velocità-e-raffreddamento)
  - [CPU e GPU](#cpu-e-gpu)
  - [La microSD](#la-microsd)
  - [Il raffreddamento](#il-raffreddamento)
  - [La ventola](#la-ventola)
- [Se qualcosa non va](#se-qualcosa-non-va)
  - [I problemi più comuni](#i-problemi-più-comuni)
  - [I file di diagnosi](#i-file-di-diagnosi)
  - [Segnalare un difetto](#segnalare-un-difetto)
- [Le scorciatoie](#le-scorciatoie)
  - [Dove valgono](#dove-valgono)
  - [La stessa combinazione in tre posti](#la-stessa-combinazione-in-tre-posti)
  - [Dentro il menu](#dentro-il-menu)
  - [Negli elenchi di file](#negli-elenchi-di-file)
  - [Programmi, dischi e cartucce](#programmi-dischi-e-cartucce)
  - [Il modello del drive](#il-modello-del-drive)
  - [Il nastro](#il-nastro)
  - [Reset, riavvio e spegnimento](#reset-riavvio-e-spegnimento)
  - [Video e barra di stato](#video-e-barra-di-stato)
  - [Suono, velocità e joystick](#suono-velocità-e-joystick)
  - [I tasti senza ALT](#i-tasti-senza-alt)
  - [I tasti del Commodore 128](#i-tasti-del-commodore-128)
- [Crediti e licenze](#crediti-e-licenze)
  - [Il lavoro su cui si basa](#il-lavoro-su-cui-si-basa)
  - [Gli archivi e le radio](#gli-archivi-e-le-radio)
  - [Grazie](#grazie)

---

## Che cos'è

BMC64-NG trasforma un Raspberry Pi in un computer Commodore. Non è un programma che gira dentro Linux: **è l'unica cosa che gira nel Raspberry**. Non c'è un sistema operativo sotto, non c'è un desktop, non c'è niente da avviare. Accendi, e dopo una decina di secondi **hai davanti lo schermo blu del C64**.

Quando hai finito e il drive è fermo, togli la corrente, come si faceva nel 1982. Se preferisci non staccare la spina, il Raspberry si spegne anche dal menu, dalla tastiera e, dove c'è, dal pulsante di accensione: vedi [Spegnere e riavviare](#spegnere-e-riavviare).

### Da dove viene

BMC64-NG nasce dal **BMC64** di Randy Rossi, che ha avuto l'idea e l'ha fatta funzionare. BMC64-NG porta quell'idea sui Raspberry Pi più recenti, con tante comodità per chi lo usa tutti i giorni.

### Che cosa offre

- **L'emulazione è quella vera.** Sotto c'è **VICE 3.11**, l'emulatore Commodore che gli sviluppatori di demo usano come riferimento. Ed è il VICE intero. Il MEGA65 gira col motore di **Xemu**.
- **La fedeltà viene prima della comodità.** Se il Commodore vero faceva una cosa strana, qui la fa anche BMC64-NG. Un difetto che aveva anche la macchina originale non è un difetto da riparare: è come deve essere.
- **Il ciclo esatto.** Dal Pi 4 in poi il C64 è *cycle exact*: riproduce il comportamento del VIC-II ciclo per ciclo. Serve per le demo e per i giochi che spingono il chip grafico oltre le sue specifiche, e un Pi 4 lo regge alla sua frequenza normale, senza overclock.
- **Anche i drive veri.** Con un adattatore XUM1541 colleghi un **1541, un 1571 o un 1581 fisico**, anche più di uno in cascata se hanno numeri diversi, e leggi i tuoi dischetti originali. Va anche un Pi1541. Vedi [I drive veri](#i-drive-veri).
- **Due macchine moderne.** Il **C64 Ultimate**, col suo turbo fino a 77 MHz, e il **MEGA65**, sul Pi 4 e sul Pi 5.
- **Il SID in primo piano.** Due motori di emulazione, reSID e reSIDfp; un lettore di file `.sid`, compresa la musica scritta per più SID insieme, fino a dieci; una radio che suona la musica del SID.
- **La rete.** La scheda aperta al PC di casa, i giochi dal NAS, gli archivi Commodore di Internet dentro il navigatore dei file, il modem per le BBS.

### Come si legge questa guida

- Le voci del menu, i messaggi e i tasti sono in **grassetto**, scritti come sullo schermo, dove il menu è in inglese. Per questo una stessa cosa può avere due grafie: il motore reSID nel menu è **ReSid**, il sito CSDb è il volume **CSDB**.
- **Video** > **System Mode** vuol dire: la voce **System Mode** del menu **Video**.
- I file, le cartelle e i testi da scrivere a mano sono `così`.
- **Di fabbrica** è il valore che una voce ha su una scheda nuova.

---

## Che cosa serve

### I Raspberry Pi

In questa guida i nomi brevi valgono per famiglie di modelli. Quando una cosa riguarda un modello solo, il testo lo nomina per intero, per esempio «Pi 4 B» o «Pi 400».

| in questa guida | modelli | stato |
|---|---|---|
| **Pi 3** | Raspberry Pi 3 Model B, 3 Model B+ e 3 Model A+ | supportati, con qualche limite |
| **Pi 4** | Raspberry Pi 4 Model B e Raspberry Pi 400 | certificati |
| **Pi 5** | Raspberry Pi 5, 500 e 500+ | certificati |

**Certificato** vuol dire provato con tutte le macchine di questa guida. Le differenze che restano fra un modello certificato e l'altro sono nella tabella qui sotto. **Supportato, con qualche limite** vuol dire che il C64 è solo quello Standard e che mancano il C64 Ultimate, il MEGA65, il **CRT Shader** e le regolazioni di **Overclocking...** Le altre macchine ci sono tutte. Per un acquisto nuovo il consiglio è dal Pi 4 in poi.

### Le differenze fra i modelli

| che cosa | Pi 3 | Pi 4 | Pi 5 |
|---|---|---|---|
| C64 | Standard | Standard e Cycle Exact | Standard e Cycle Exact |
| C64 Ultimate e MEGA65 | no | sì | sì |
| effetto del tubo catodico | **Scanlines** | **CRT Shader** | **CRT Shader** |
| porte HDMI | una, HDMI normale | due, micro-HDMI | due, micro-HDMI |
| video composito e jack delle cuffie | sì | solo il Pi 4 B | no |
| DAC USB | sperimentale | sì | sì |
| rete | Ethernet e WiFi; il 3 A+ solo WiFi | Ethernet e WiFi | Ethernet e WiFi |
| pulsante di accensione | no | no; il Pi 400 ha **Fn + F10** | sì |
| **CPU Clock** | da -20% a +10% | da -20% a +20% | da -20% a +30% |
| **Overclocking...** | no | sì | sì |

Il Pi 3 ha una sola porta HDMI: il C128 mostra i suoi due schermi uno alla volta, oppure insieme con **Side-By-Side** o **PIP**. Il SID sul Pi 3 parte come sugli altri modelli, dal reSID con **Resampling**, e si può scegliere anche il motore **ReSIDfp**. Se il suono si interrompe, in **Sound** > **SID Resampling** scendi a **Fast Resampling** e poi a **Interpolation**, che chiedono meno calcolo. Nel SID Player il Pi 3 regge dieci SID anche col reSIDfp e il **Resampling**.

### Il resto

- **Una microSD** di una marca conosciuta, da 4 GB in su e sotto i 2 TB: BMC64-NG ne occupa circa 210 MB, il resto è per i tuoi file. Non serve una classe di velocità particolare.
- **L'alimentatore del tuo modello**: con una tensione troppo bassa il Raspberry rallenta.
- **Una tastiera USB.** Il Pi 400, il 500 e il 500+ ce l'hanno già.
- **Uno schermo**, col cavo giusto.

| modello | alimentatore |
|---|---|
| Pi 3 | 5,1 V e 2,5 A, micro USB |
| Pi 4 | 5,1 V e 3 A, USB-C |
| Pi 5 | 5,1 V e 5 A (27 W), USB-C |

| schermo | che cosa serve |
|---|---|
| HDMI | sul Pi 3 un cavo HDMI normale, sugli altri un cavo da **micro-HDMI** a HDMI |
| monitor VGA | un convertitore attivo da HDMI a VGA, quello con l'elettronica dentro: un cavo semplice non basta |
| televisore con l'ingresso composito (Pi 3 e Pi 4 B) | un cavo AV a **4 poli** da 3,5 mm per Raspberry Pi, con le spine RCA |

Tutto il resto è facoltativo: joystick, gamepad, mouse, DAC USB, adattatore XUM1541, rete. Se le porte USB non bastano va anche un hub, meglio se ha il suo alimentatore.

---

## Come si comincia

### 1. Prepara la microSD

La scheda deve essere in **FAT32**, con **una sola partizione**. È l'unico formato da cui il Raspberry sa partire. Con **exFAT** o **NTFS** BMC64-NG non viene nemmeno caricato, quindi non può dirti che cosa non va: lo schermo resta nero o, sui Pi 4 e 5, si ferma sulla schermata di diagnosi del Raspberry. **Le schede da 64 GB in su escono dalla fabbrica in exFAT**: vanno riformattate.

**Per verificarla** in Windows, clic destro sulla scheda in Esplora file, poi **Proprietà**: alla voce **File system** deve esserci **FAT32**.

**Per formattarla** usa **Raspberry Pi Imager**, il programma gratuito per Windows, macOS e Linux che trovi su [raspberrypi.com/software](https://www.raspberrypi.com/software/): come sistema operativo scegli **Cancella** (*Formatta scheda come FAT32*), poi la scheda, e **Scrivi**. Va bene con qualunque capienza. **SD Card Formatter** (della SD Association) va bene fino a 32 GB: le schede più grandi le formatta in exFAT.

Tutti e due cancellano l'intera scheda e rifanno una partizione sola. Serve quando la scheda aveva un altro sistema, per esempio Raspberry Pi OS: le partizioni sono più di una, formattare in Windows quella che si vede non basta, e il Raspberry può far partire Linux da quello che resta.

Lascia la dimensione dei cluster (l'unità di allocazione) che propone il programma, di solito 32 KB. **Niente cluster da 512 byte**: il Raspberry leggerebbe i suoi file di avvio a pezzettini, e un Pi 4 aspetterebbe da 10 a 45 secondi in più a ogni accensione.

### 2. Copia BMC64-NG sulla scheda

1. Dalla pagina delle versioni, [github.com/lroby74/BMC64-NG/releases](https://github.com/lroby74/BMC64-NG/releases), scarica l'archivio intero, **BMC64-NG.V2.0.7z**.
2. Scompattalo con 7-Zip e copia **tutto il contenuto** nella radice della scheda. Le cartelle delle macchine (`C64`, `C128`, `VIC20`...) e quelle per i tuoi file arrivano con l'archivio.

### 3. Aggiungi le ROM

Le ROM del Commodore **non sono nell'archivio**: sono di altri, e vanno prese da una fonte legale, per esempio le cartelle del VICE 3.11 ufficiale o C64 Forever. Copiale nella cartella della macchina **coi nomi esatti** del VICE.

Il modo più semplice: apri la cartella `data` del VICE e copia **i file che stanno dentro** ogni cartella in quella con lo stesso nome sulla scheda. I file di `data/C64` vanno in `C64`, quelli di `data/DRIVES` in `DRIVES`, e così le altre. Copia i file, non la cartella: `C64/C64` non funziona. In ogni cartella il file `PUT_ROMS_HERE.txt` dice quali servono.

| cartella | file che servono |
|---|---|
| `C64` | `kernal-901227-03.bin`, `basic-901226-01.bin`, `chargen-901225-01.bin` |
| `C128` | `kernal-318020-05.bin`, `basiclo-318018-04.bin`, `basichi-318019-04.bin`, `chargen-390059-01.bin`, `kernal64-901227-03.bin`, `basic64-901226-01.bin` |
| `VIC20` | `kernal.901486-07.bin` (PAL), `kernal.901486-06.bin` (NTSC), `basic-901486-01.bin`, `chargen-901460-03.bin` |
| `PLUS4` | `kernal-318004-05.bin` (PAL), `kernal-318005-05.bin` (NTSC), `basic-318006-01.bin`, `3plus1-317053-01.bin`, `3plus1-317054-01.bin` |
| `PLUS4EMU` | dalla cartella `roms` di Plus4Emu: `p4kernal.rom`, `p4_ntsc.rom`, `p4_basic.rom`, `3plus1.rom`, `dos1541.rom`, `dos1551.rom`, `dos1581.rom` |
| `PET` | `kernal-4.901465-22.bin`, `basic-4.901465-23-20-21.bin`, `edit-4-80-b-50Hz.901474-04.bin` (`50Hz` fa parte del nome), `characters-2.901447-10.bin`. Questi sono per il PET di fabbrica; gli altri modelli usano gli altri file della cartella del VICE |
| `C64DTV` | `kernal-901227-03.bin`, `basic-901226-01.bin`, `chargen-901225-01.bin`, gli stessi del C64, e `dtvrom.bin`, la flash coi giochi del tuo DTV |
| `SCPU64` | `scpu64`, senza estensione, la ROM libera del VICE, e `chargen-901225-01.bin` |
| `MEGA65` | `MEGA65.ROM`, la tua `920423.bin` con questo nome: [Il MEGA65](#il-mega65) |
| `PRINTER` | solo per i modelli veri della stampante: `mps803-D7811G-111-U32053A.bin`, `mps801.bin`, `cbm1526-325341-08.bin` (la MPS-802), `nl10.bin`; per il PET `2022-901472-04.bin`, `4023-325360-02.bin`, `8023-325320-02.bin` |
| `DRIVES` | `dos1541-325302-01+901229-05.bin`, `dos1541ii-251968-03.bin`, `dos1570-315090-01.bin`, `dos1571-310654-05.bin`, `dos1581-318045-02.bin`, `dos1551-318008-01.bin` |

Il C64 Ultimate non vuole altro: usa le ROM di `C64`.

Non trovi sulla scheda nemmeno le altre ROM di terzi e la musica: se le hai, le metti tu.

| che cosa | dove va | come si sceglie |
|---|---|---|
| JiffyDOS, DolphinDOS e altri Kernal | nella cartella della macchina | **Machine** > **ROMs...** > **Load Kernal ROM...** |
| la ROM del drive di JiffyDOS o DolphinDOS | in `DRIVES` | **Drives** > **Change ROM...**, poi il modello di drive |
| la ROM della CMD per la SuperCPU (`scpu-dos-1.4.bin`, `scpu-dos-2.04.bin`) | in `SCPU64` | **SuperCPU 64** > **Load SuperCPU ROM...**, al posto di `scpu64` |
| i drive CMD FD-2000 e FD-4000 | in `DRIVES`, coi nomi `dos2000-cs-33cc6f.bin` e `dos4000-fd-350022.bin` | **Change Model...**, nella cartella dell'unità |
| i file `.sid` | in `sids` | dal SID Player |

Un Kernal caricato così resta al modello scelto in **Machine** > **Model...**: gli altri modelli partono col loro, e tornando a quello ritrovi il tuo.

### 4. Aggiungi i tuoi file

| cartella | che cosa ci va |
|---|---|
| `disks` | le immagini dei dischetti |
| `tapes` | le immagini dei nastri |
| `carts` | le cartucce |
| `prg` | i programmi `.prg` |
| `sids` | la musica `.sid` |
| `reu` | le immagini della REU |
| `snapshots` | le istantanee |
| `prints` | quello che scrive la stampante; la cartella si fa da sola |
| `crt` | i preset del CRT Shader (non sono cartucce, anche se finiscono in `.crt`) |
| `C64U/SD` | i giochi e le demo del C64 Ultimate, con le loro cartelle |
| `MEGA65/SD` | i dischetti `.D81` e i programmi del MEGA65; le sue cartucce vanno in `carts/MEGA65` |

Dentro `disks`, `tapes`, `carts` e `snapshots` c'è una cartella per macchina, per esempio `disks/C64`: gli elenchi cominciano da lì (la SuperCPU 64 e il C64 DTV cominciano dalle cartelle del C64). Se preferisci tenere i file nella cartella della macchina, per esempio in `C64/disks`, cambia **Prefs** > **Look for files in**. Dal menu si raggiunge comunque qualunque cartella della scheda.

### 5. Accendi

Metti la scheda nel Raspberry, collega lo schermo e accendi. Dopo una decina di secondi compare un **Commodore 64 PAL** in HDMI, a 1080p e 50 Hz.

1. **F12** apre il menu. Ci si muove con le frecce, INVIO sceglie, F12 lo chiude.
2. **Machine** > **Switch** cambia macchina e modo video. Il Raspberry riparte: **premi un tasto entro 15 secondi** per tenere la scelta, se no torna quella di prima.
3. Quando le cose sono come ti piacciono, scegli **Save settings**: alla prossima accensione le ritrovi.

La voce **Shortcut Keys...** del menu elenca le scorciatoie da tastiera, su tre pagine: quelle con ALT, quelle delle liste dei file, per esempio copiare, incollare e rinominare, e quelle dei drive e del SID Player.

**Con un televisore composito** (Pi 3 e Pi 4 B) non collegare lo schermo HDMI: l'immagine e il suono escono dal jack. Il Pi 4 B se ne accorge da solo e riparte.

**Se mancano le ROM**, o una ha un nome sbagliato, compare **Emulator failed to start.** col nome della macchina. Togli la corrente, metti sulla scheda i file della tabella e riaccendi.

### Real frequency o Safety frequency?

Nello **Switch** ogni macchina ha le cartelle **(Real frequency)** e le cartelle **(Safety frequency)**.

**Real frequency** è la frequenza precisa della macchina vera e, se il tuo schermo la accetta, è la scelta consigliata. **Safety frequency** usa 50 o 60 Hz esatti: è più facile da accettare per alcuni schermi, ma non è la frequenza precisa della macchina vera.

Per provare una **Real frequency** lascia acceso il **Safety timer (15s)**: se lo schermo resta nero, BMC64-NG torna da solo alla scelta precedente. Quando hai verificato che le macchine **Real** che usi funzionano sul tuo schermo, mettile nelle **Favourite Machines** e, se vuoi, spegni il **Safety timer** per cambi più rapidi.

I particolari sono in [Cambiare macchina](#cambiare-macchina), [Il Safety timer](#il-safety-timer) e [Il quadro vero](#il-quadro-vero).

### Se lo schermo resta nero

- **Prova l'altra porta HDMI** e riaccendi. La principale è quella col nome HDMI0: sul Pi 4 B e sul Pi 5 è la più vicina alla presa dell'alimentazione; sulle tastiere 400, 500 e 500+ provale tutte e due.
- **Aspetta 15 secondi** senza toccare niente, se hai appena cambiato macchina o risoluzione: col **Safety timer (15s)** acceso, com'è di fabbrica, torna tutto com'era.
- **Premi C= e poi F7, tienili premuti per almeno 5 secondi, poi lascia F7.** BMC64-NG salva i dischetti e le cartucce, torna al C64 PAL in HDMI a 720p e riparte. Se lasci prima, si apre soltanto il menu. Le impostazioni di **Save settings** restano; `config.txt` e `cmdline.txt` si riscrivono.

Con una tastiera del PC il tasto C= è il **CTRL di sinistra**, oppure il tasto **SUPER** con la mappa **Maxi Positional**. Sulla tastiera del C64 è il suo tasto C=.

### Spegnere e riavviare

Con la macchina ferma puoi togliere la corrente. **Non farlo mentre qualcosa si sta scrivendo sulla scheda**: con la spia del drive accesa, nei secondi dopo un salvataggio, durante una copia dal PC. Se spegni o riavvii dal menu, coi tasti o col pulsante, BMC64-NG prima finisce di salvare dischetti, nastri e cartucce.

| da dove | spegne | riavvia |
|---|---|---|
| menu, su tutti i modelli | **System options** > **Power Off BMC64-NG**, poi **OK** | **System options** > **Reboot BMC64-NG**, poi **OK** |
| tastiera, su tutti i modelli | **ALT + SHIFT + ESC**, due volte | **ALT + ESC**, due volte |
| Pi 5 | il pulsante sulla scheda, due volte | dal menu o coi tasti |
| Pi 500 e 500+ | il tasto di accensione, due volte | dal menu o coi tasti |
| Pi 400 | **Fn + F10** (tenuti un attimo), due volte | dal menu o coi tasti |
| tastiera del C64, gamepad | un tasto rapido o un pulsante con **Power Off BMC64-NG**, due volte | un tasto rapido o un pulsante con **Reboot BMC64-NG**, due volte |

La prima pressione fa la domanda, **POWER OFF?** o **REBOOT?**; la **seconda, entro 5 secondi**, conferma. **ESC** annulla. I tasti rapidi si scelgono nel menu **Keyboard** ([I tasti rapidi](#i-tasti-rapidi)).

Se un file non si può scrivere, il Raspberry resta acceso e compare **NOT SAVED**; chiedendo di nuovo si spegne lo stesso.

### Aggiornare

Nella [pagina delle versioni](https://github.com/lroby74/BMC64-NG/releases) ogni versione ha due archivi: quello intero, per una scheda nuova, e l'**Update**, coi soli file cambiati dalla versione precedente.

1. Se la tua scheda è alla V1.8 scarica **BMC64-NG.Update.V2.0.7z**. Se è più vecchia, la strada più semplice è rifarla con l'archivio intero, tenendo da parte i tuoi file. Altrimenti copia uno dopo l'altro gli Update delle versioni di mezzo, dal più vecchio, e riavvia alla fine.
2. Copia **tutto** il contenuto sulla scheda, sostituendo i file che ci sono già. Non bastano i kernel: nell'Update ci sono anche le mappe della tastiera (i file `.vkm` nelle cartelle delle macchine), e coi kernel nuovi e le mappe vecchie alcuni tasti non vanno.
3. Riavvia. La prima riga di **About...** dice la versione: *BMC64-NG Ver. 2.0*.

**Le tue cose restano**: nell'Update non ci sono mai le impostazioni (`config.txt`, `cmdline.txt`, `machines.txt`, `user_config.txt`, `wpa_supplicant.conf` e i `settings*.txt`), le tue liste (`favourites.txt`, `favmachines.txt`, `playlist.txt`, `radio-sid.txt`), `nas.txt`, `csdb.txt`, le ROM e i tuoi file. Se hai cambiato a mano una mappa della tastiera di BMC64-NG, tienine una copia con un altro nome: l'Update la sostituisce.

**Il modo più comodo è la rete**: con **SD Card Sharing...** la scheda si apre dal PC senza toglierla dal Raspberry, e si possono sostituire anche i kernel mentre BMC64-NG è acceso. Tieni aperta la finestra della condivisione finché la copia non è finita, poi scegli **Reboot BMC64-NG**. Vedi [La scheda dal PC](#la-scheda-dal-pc).

---

## Il menu

**F12** apre e chiude il menu; la macchina aspetta. Il tasto **SUPER** (il logo di Windows o il lampone) fa lo stesso, tranne con le mappe **Maxi Positional** e **Tynemouth**, dove è il tasto Commodore. Tutti i tasti sono in [Dentro il menu](#dentro-il-menu).

- **Muoversi**: le frecce **su** e **giù** scelgono una voce, **INVIO** la apre o la cambia, **destra** e **sinistra** aprono e chiudono una cartella o cambiano un valore. Una lettera porta alla voce successiva che comincia con quella lettera.
- **Uscire e tornare**: riaprendo il menu ti ritrovi sull'ultima voce toccata, con le cartelle aperte come le avevi lasciate.
- **Quick Access...**, in cima al menu, ha dieci posti per le voci che usi di più. **SPAZIO** su una voce apre l'elenco dei posti, **INVIO** su un posto la mette lì; se il posto era occupato, la voce nuova prende il posto della vecchia. Un posto non si può svuotare: si riusa. Poi **INVIO** sul posto ti porta alla voce. I posti si salvano con **Save settings**.
- **Il mouse**: la freccia sceglie la riga, il tasto sinistro fa INVIO, il destro torna indietro, la rotella scorre e cambia i numeri. Si spegne con **Prefs** > **Mouse in Menu**.
- **La grandezza**: **Prefs** > **Menu Scale %** (da 75 a 115) e **Row Gap px** (lo spazio fra le righe, da 0 a 4).
- **I nomi lunghi** scorrono quando ci passi sopra. Con **INVIO** tenuto premuto ne vedi la fine: il ritardo si sceglie in **Prefs** > **Enter shows name end**.

### Le righe in cima

La prima riga dice che cosa sta girando: il modello, l'emulatore, lo standard video e l'uscita, per esempio **C64C Cycle Exact PAL 50Hz HDMI 720p**. In fondo c'è la risoluzione: **1080p**, **720p**, **576p** o **480p** in HDMI, **768p** coi modi VGA, **576p** o **480p** col composito. Se non ci sta tutto, la riga si accorcia. Con **50Hz HDMI** o **60Hz HDMI** va via la risoluzione, e se non basta anche il modello. Quando gli Hz hanno i decimali, o col composito, va via il modello e il nome dell'emulatore si accorcia, poi va via un decimale, e per ultima la risoluzione.

Sotto trovi la temperatura del chip del Raspberry, le frequenze della CPU e della GPU, e la data con l'ora, per esempio **Thu 17 Dec 2026  11:45:20**. L'ora arriva dalla rete: finché non arriva c'è scritto **Clock: waiting for network time**. Con una città scelta, a destra dell'ora c'è anche la temperatura del posto ([L'ora e il meteo](#lora-e-il-meteo)).

### Salvare le impostazioni

**Save settings** salva le scelte che hai fatto; senza salvarle, alla prossima accensione tornano quelle precedenti. Alcune voci si salvano da sole, e in quel caso questa guida lo dice.

Ogni macchina ha i suoi file nella radice della scheda: `settings.txt` per il C64, `settings-c128.txt`, `settings-vic20.txt`, `settings-plus4.txt`, `settings-plus4emu.txt`, `settings-pet.txt`, `settings-c64dtv.txt`, `settings-max.txt` per la MAX Machine, `settings-c64u.txt` per il C64 Ultimate, `settings-mega65.txt`, e `settings-sidplayer.txt` per il SID Player e la Radio SID. Quello che salvi su una macchina non tocca le altre.

### La barra di stato

**ALT + O** (la lettera O) toglie e rimette la barra in basso; **ALT + SHIFT + O** ne accende la seconda riga, con temperatura, frequenze, velocità e ora.

Nella prima riga le unità 8 e 9 hanno le spie del loro drive e la traccia dov'è la testina, con le mezze tracce (18.0, 18.5); in Plus4Emu e sul MEGA65 solo la traccia intera. Le spie sono quelle del drive vero:

| drive | spie |
|---|---|
| 1571, 1571CR | due barrette larghe: la rossa dell'accensione a sinistra, la verde del lavoro a destra |
| 1581 | due barrette: a destra la verde del lavoro; a sinistra la rossa, che accende il programma del drive e non vuol dire che sta lavorando |
| 1541, 1541-II, 1570, i CMD e i drive del PET | due tonde: la verde dell'accensione a sinistra, la rossa del lavoro a destra |
| 1551 | la verde dell'accensione tonda, a sinistra; la rossa del lavoro una barretta, a destra e più in basso |

Come sul drive vero, all'accensione, a ogni reset e quando scegli un altro modello la spia del lavoro resta accesa per circa un secondo: il drive sta controllando se stesso. Sul 1551 resta spenta; sul MEGA65 si accende un attimo, quando il drive compare nella barra.

Quando l'unità 8 o la 9 è un drive vero, o un Pi1541, sull'adattatore XUM1541, al posto delle spie c'è **XUM**: le spie sono quelle del drive. I posti per i drive sono due, per l'8 e il 9: le unità 10 e 11 nella barra non ci sono. Sul MEGA65 i due posti mostrano il numero che hanno in quel momento i suoi due drive. Nella barra ci sono anche il contanastro e gli avvisi, per esempio **NO TAPE** o **REU OFF**.

**Prefs** > **Show Status Bar** dice quando la barra si vede: **Never**, **Always**, oppure **On Activity**, solo mentre lavora un drive o il nastro. **Status Bar Padding** la stacca dal bordo dello schermo.

---

## Le macchine

| macchina | note |
|---|---|
| **Commodore 64** | **Cycle Exact** (la massima precisione) o **Standard** (più leggero). Sul Pi 3 c'è solo lo Standard |
| **Commodore 64 DTV** | il C64 Direct-to-TV, il joystick con dentro un C64 e i suoi giochi |
| **MAX Machine** | la Commodore del 1982 per il Giappone, parente stretta del C64: solo cartucce. [La MAX Machine](#la-max-machine) |
| **C64 Ultimate** | il C64 Cycle Exact col turbo fino a 77 MHz, gli UltiSID e la Command Interface. Pi 4 e Pi 5: [Il C64 Ultimate](#il-c64-ultimate) |
| **Commodore 128** | i due schermi, il VIC-II a 40 colonne e il VDC a 80 colonne; il modo C64 e il modo C128 |
| **Commodore VIC-20** | con le espansioni di memoria e le cartucce |
| **Commodore Plus/4** | due emulatori: quello del **VICE**, che fa anche il C16, il C232 e il V364, e **Plus4Emu** |
| **Commodore PET** | dal 2001 all'8296, e il SuperPET |
| **MEGA65** | il computer che riprende il Commodore 65. Pi 4 e Pi 5: [Il MEGA65](#il-mega65) |
| **SID Player** | il lettore di musica `.sid` |
| **Radio SID** | le radio della musica del SID |

Il **C64 GS**, il **C64C**, il **C64 old** e l'**SX-64** sono modelli del Commodore 64: li scegli con la voce **Model...** del menu **Machine**. La **SuperCPU 64** non è una macchina: è una cartuccia del C64 e del C128, con la sua cartella nel menu principale (il C64 Ultimate non ce l'ha).

### Cambiare macchina

**Machine** > **Switch** ha una cartella per macchina. Dentro si sceglie, nell'ordine:

1. la **macchina**: **VIC20**, **MAX Machine**, **C64**, **C64DTV**, **C128**, **Plus/4**, **PET**, **MEGA65**, **C64 Ultimate**, **SID Player** o **Radio SID**;
2. l'**emulatore**, dove ce n'è più di uno: **Standard** o **Cycle Exact** per il C64, **VICE** o **Plus4Emu** per il Plus/4;
3. lo **standard** e la **frequenza**, in quattro cartelle. Per il C64 sono **PAL 50.125 Hz (Real frequency)**, **PAL 50 Hz (Safety frequency)**, **NTSC 59.826 Hz (Real frequency)** e **NTSC 60 Hz (Safety frequency)**: parti dalla **Real frequency**, quella del computer vero, e passa alla **Safety frequency** solo se lo schermo non la aggancia ([Il quadro vero](#il-quadro-vero));
4. la **risoluzione**: **1080p**, **720p**, **768p VGA** e, sul Pi 3 e sul Pi 4 B, **576p Composite** (PAL) o **480p Composite** (NTSC), che stanno nelle cartelle **(Real frequency)**. Sugli altri modelli al loro posto ci sono **576p HDMI** e **480p HDMI**.

Un passo con una scelta sola si salta: sul Pi 3, per esempio, il C64 va dritto alle quattro cartelle. Scelta la voce, il Raspberry riparte in quella macchina.

### Il Safety timer

Dopo un cambio con lo **Switch** il Raspberry riparte e la barra di stato conta 15 secondi: serve se lo schermo non sa mostrare quello che hai scelto.

| che cosa fai | che cosa resta |
|---|---|
| premi un tasto della tastiera, o un pulsante del gamepad che vale un tasto (il menu, **Run/Stop**, un tasto assegnato) | la scelta nuova, anche alle prossime accensioni |
| niente | la macchina e il modo di prima: tornano da soli, con un altro riavvio |
| spegni durante il conto | alla prossima accensione il conto ricomincia |

La levetta e il fuoco del joystick e il mouse non confermano. Durante il conto la scelta nuova è già scritta sulla scheda, e quella di prima è da parte in `config.pre` e `cmdline.pre`; il `config-pi3.txt` di prima, che sul Pi 3 dice quale kernel parte, è in `config-pi3.pre`.

La voce **Safety timer (15s)**, in fondo al menu **Switch**, lo spegne per tutte le macchine, dopo una conferma. Senza il timer la scelta vale subito e non torna indietro: se lo schermo resta nero usa **C= + F7** ([Se lo schermo resta nero](#se-lo-schermo-resta-nero)), o correggi `config.txt` da un PC. Il SID Player e la Radio SID non hanno il conto. Il cambio da PAL a NTSC senza riavvio ha una regola sua: [PAL e NTSC senza riavviare](#pal-e-ntsc-senza-riavviare).

### Le righe per il tuo schermo

Le righe di `config.txt` che servono al tuo schermo, per esempio `hdmi_mode`, scrivile in `user_config.txt`, nella radice della scheda. A ogni cambio lo **Switch** le copia in fondo a `config.txt`, dopo le sue, nell'ordine in cui le hai scritte. Sotto `[PAL]` valgono solo per le macchine PAL, sotto `[NTSC]` solo per quelle NTSC, sotto `[ALL]` o prima di ogni sezione per tutte.

Quando una voce c'è due volte **vince l'ultima**: le tue righe vincono su quelle dello **Switch**, e fra le tue vince quella scritta più in basso. Per questo metti prima `[ALL]` e dopo le altre due:

```text
[ALL]
hdmi_mode=4
[PAL]
hdmi_mode=19
```

Qui le macchine PAL usano il modo 19 (720p a 50 Hz), perché `[PAL]` viene dopo; le NTSC il modo 4 (720p a 60 Hz). Con le due sezioni al contrario varrebbe 4 per tutte.

### Le macchine preferite

**Machine** > **Favourite Machines...** tiene fino a **64** macchine già pronte, ognuna col suo modo video. **Add current machine** aggiunge quella che gira, **Add from Switch list...** ne sceglie una dalle cartelle dello **Switch**. INVIO su una preferita apre **Switch to this machine**, **Rename**, **Move up** e **Remove**. La lista è nel file `favmachines.txt`.

Si aprono anche da un tasto rapido (**Favourite Machines**, nel menu **Keyboard**). Fra le funzioni dei pulsanti del gamepad non ci sono: lì c'è **Machine Switch OSD**, che apre le cartelle dello **Switch**.

### Il Commodore 64

**Machine** > **Model...** sceglie il modello, **Machine** > **ROMs...** un altro Kernal, un altro BASIC o un altro generatore di caratteri. Di fabbrica è un C64C, col SID 8580 e la CIA nuova.

Il **C64 GS** è la console a sole cartucce, e come sulla console vera la tastiera non c'è: si gioca col joystick o col gamepad, e **ALT + C** inserisce la cartuccia. Il menu c'è, con il video, il suono e il volume, le fotografie, i joystick, il cambio di macchina e di standard; sono grigi l'autostart, **Autostart Warp**, **PRG loading**, i preferiti, i drive e il nastro. I tasti che vanno sono in [Dove valgono](#dove-valgono).

### La SuperCPU 64

La cartella **SuperCPU 64** del C64, che nel C128 si chiama **SuperCPU 64 (C64 mode)**, sta subito sopra **Ram Expansion Unit (REU)**:

- **SuperCPU 64** la inserisce o la toglie: come con quella vera la macchina riparte da spenta. Inserirla stacca la cartuccia che c'era; un'altra si può attaccare dopo, dietro la sua porta passante.
- **Load SuperCPU ROM...** sceglie la ROM: la `scpu64` libera del VICE, o quella vera della CMD (`scpu-dos-1.4.bin`, `scpu-dos-2.04.bin`). Senza una ROM la SuperCPU non si accende.
- **JiffyDOS Switch** e **Turbo Switch (20 MHz)** sono i due interruttori della cartuccia, e valgono subito.

Dal Pi 4 in poi va a piena velocità. Il Pi 3 la usa col C64 Standard, l'unico che ha: non c'è niente da scegliere.

**Con che cosa va insieme**: la REU resta accesa accanto alla SuperCPU, e tutte e due si usano nello stesso momento. Il registratore e le istantanee con la SuperCPU accesa non vanno; un `.t64` parte lo stesso, perché è un contenitore di programmi. Come quella vera, la SuperCPU non va con tutto: molti giochi e i freezer come l'Action Replay usano istruzioni che il suo processore non ha, o contano su tempi diversi. Accendila per i programmi fatti per lei. Con la ROM della CMD l'autostart mette i programmi dritti in memoria. Sul C128 lavora solo in modo C64, e lo schermo a 80 colonne e il CP/M vogliono la SuperCPU spenta.

### Il Commodore 64 DTV

Con la `dtvrom.bin` del tuo DTV nella cartella `C64DTV`, o scelta con **Machine** > **ROMs...** > **Load DTV Flash ROM...**, il DTV parte col suo menu dei giochi. Senza, parte come un C64, nel BASIC.

**Autostart Prg/Disk...** fa partire anche i tuoi file, pure i `.prg` più grandi di 64 KB, fino ai 2 MB della memoria del DTV. Il DTV vero non ha la porta delle cartucce né il registratore, e qui quelle cartelle non ci sono.

Per arrivare al BASIC a mano tieni premuto **CTRL** mentre il DTV parte. Sulla tastiera del PC il CTRL del Commodore è **TAB** con le mappe **Positional** e **Symbolic**, il **CTRL di sinistra** con **Maxi Positional**; su una tastiera vera del C64 è il suo CTRL.

### La MAX Machine

La **MAX Machine** è il piccolo computer che la Commodore vendette in Giappone nel 1982. Ha il VIC-II e il SID del C64, 2 KB di memoria e nessuna ROM sua: quello che fa sta tutto nella cartuccia.

- **Si accende** da **Machine** > **Switch** > **MAX Machine**. C'è solo in NTSC, come quella vera.
- **Le cartucce** vanno in `carts/MAX`: i `.crt` fatti per la MAX Machine e le ROM da 4, 8, 12 e 16 KB. All'accensione si apre il loro elenco, se non ne hai già scelta una con **Set current cart default**. **ALT + C** inserisce una cartuccia, **ALT + SHIFT + C** la stacca.
- **Le cartucce, le ROM e le istantanee del C64** non sono fatte per la MAX Machine: non entrano, da qualunque parte le scegli, e compare **Not for MAX Machine / Ultimax**.
- **La tastiera, i due joystick e il registratore** sono gli stessi del C64. I drive, la stampante, il modem, la REU e il secondo SID non ci sono: la MAX Machine non ha dove collegarli.

### Il Commodore 128

- **I due schermi**: vedi [Il doppio schermo del C128](#il-doppio-schermo-del-c128).
- **Il modo giusto per ogni programma**: l'autostart guarda il file e sceglie da solo. Un `.prg` che si carica a `$0801` parte in modo C64, uno a `$1C01` o a `$4001` in modo C128, anche quando sta dentro un dischetto o un `.t64`. Un dischetto con il settore di avvio del C128 parte in modo C128; se scegli un programma dal suo elenco, conta l'indirizzo di quel programma. Dopo un reset, duro o dolce, la macchina torna al modo C128.
- **La ROM esterna** è una cartuccia: si attacca con **Attach External Function ROM raw...**, nella cartella **Cartridge**.
- **I tasti in più** (ESC, TAB, ALT, CAPS LOCK, HELP, LINE FEED, 40/80 DISPLAY, NO SCROLL) sono in [I tasti del Commodore 128](#i-tasti-del-commodore-128). Il tastierino numerico del PC è quello del C128.

**Lo zoccolo U36**, sulla scheda madre, tiene una ROM come The Servant, KeyDOS o BASIC 8. Copia il file, da 16 o 32 KB, nella cartella `C128`; nella cartella **Internal Function ROM (U36)** sceglilo con **Internal function ROM file...** e poi metti **Internal function ROM type** su **ROM**. A ogni cambio il C128 riparte da spento.

| **Internal function ROM type** | che cosa c'è nello zoccolo |
|---|---|
| **None** | niente |
| **ROM** | il file che hai scelto |
| **RAM** | 32 KB di memoria, vuota a ogni accensione |
| **RTC** | 32 KB di memoria con un orologio dentro, per i programmi che lo sanno leggere. L'ora è sempre quella del Raspberry, presa dalla rete; il resto della memoria si perde allo spegnimento |

Né la REU né le cartucce tolgono quello che c'è nello zoccolo. Le funzioni di The Servant per i dischi vogliono un dischetto nell'unità 8.

### Il VIC-20

**Machine** > **Memory** accende i blocchi di memoria. L'autostart lo fa da solo quando il nome del file dice che cosa serve, come nelle raccolte TOSEC e Gamebase. Le sigle in K dicono la memoria **aggiunta** ai 5 KB del VIC-20, non il totale:

| nel nome del file | che cosa si accende |
|---|---|
| `UNEXP`, `UNEXPANDED`, `5K` | niente: restano i 5 KB della macchina |
| `3K` | 3 KB a `$0400` |
| `8K` | 8 KB a `$2000` |
| `16K` | 16 KB: i blocchi a `$2000` e `$4000` |
| `24K` | 24 KB: i blocchi a `$2000`, `$4000` e `$6000` |
| `32K` | 32 KB: i 24 qui sopra e il blocco a `$A000` |
| `35K` | tutto: i 32 qui sopra e i 3 KB a `$0400` |
| `BLK0`, `RAM1-3` | i 3 KB a `$0400` |
| `BLK1`, `BLK2`, `BLK3`, `BLK5` | il blocco da 8 KB a `$2000`, `$4000`, `$6000`, `$A000`; anche insieme, come `BLK1+2` |
| `BK0`, `BK1`, `BK2`, `BK3`, `BK5`, oppure `_b1b2b3b5` | le stesse cose, scritte in breve |
| `2000`, `4000`, `6000`, `A000`, `B000` | il blocco di quell'indirizzo, come scrive Gamebase (`B000` è nel blocco a `$A000`). Gamebase scrive anche `a0000` e `b0000`, con uno zero in più: valgono lo stesso |

`BLK4` non c'è: a `$8000` il VIC-20 ha i caratteri, i colori e l'input/output, non un posto per la memoria. Se una sigla lo nomina, quella parte non accende niente.

Per esempio `Gorf (8K).prg` accende 8 KB in più, e in basso compare **MEMORY +8K**. Se scegli un programma dentro un'immagine valgono le sigle nel nome dell'immagine; se non ne ha, quelle nel nome del programma. **Memory** > **Set from file name** spegne la scelta automatica. Un reset duro rimette la memoria com'era prima dell'autostart.

Le cartucce partono con l'autostart, o si collegano con **ALT + C**:

- i file `.20`, `.30`, `.40`, `.50`, `.60`, `.70`, `.a0` e `.b0`, dove l'estensione è l'indirizzo. Se nella cartella ci sono gli altri chip dello stesso gioco, si collegano insieme;
- le `.crt` del VICE e quelle di TOSEC, e i `.prg` di Gamebase con l'indirizzo in fondo al nome (`Galaxian-a000.prg`);
- **ALT + C** riconosce anche Mega-Cart, Behr-Bonz, Vic Flash Plugin, UltiMem e Final Expansion.

Alcuni programmi partono con un comando SYS, e le raccolte lo scrivono nel nome del file, per esempio **[SYS 32592]**. L'autostart lo legge, e quando il BASIC è pronto scrive e fa partire `SYS 32592` al posto tuo. Nei modi NTSC parte da solo il Kernal americano, che mette lo schermo al centro.

### Il Plus/4 e Plus4Emu

La cartella **Plus/4** dello **Switch** ha due emulatori. **Plus4Emu** è dedicato al Plus/4; il **VICE** fa anche gli altri modelli della famiglia. Nei modi NTSC tutti e due partono col Kernal americano.

| che cosa | VICE | Plus4Emu |
|---|---|---|
| modelli | Plus/4, C16, C232 e V364, con **Model...** | Plus/4 |
| drive | quelli di [I dischetti](#i-dischetti), sulle unità da 8 a 11 | sulle unità 8 e 9 un 1541 o un 1551; montando un `.d81` diventano un 1581. Le unità 10 e 11 si possono montare anche loro |
| dischetti che non legge | nessuno | `.g64` e `.nib` |
| nastri che non legge | nessuno | `.t64`, e i `.tap` del C64 |
| **Load .PRG File...**, che carica senza far partire | non c'è | sì |
| cartucce, nastri, istantanee, modem, SID Card | sì | sì |
| **Create empty Disk** | tutti i formati | `.d64` e `.d81` |
| Suoni del drive, XUM1541, **PRG loading**, **Autostart Warp**, **Default disk**, **Flush disk writes**, **Mapping Editor...**, **Autofire**, **Saturation** | sì | non ci sono |

### Il PET

**Machine** > **Model...** sceglie il modello, e la tastiera cambia con lui.

- **L'autostart** prende i `.prg`.
- **I drive** sono quelli doppi e singoli del PET. Il modello scelto cambia da solo quando non legge l'immagine: una D64 porta al 2031, una D67 al 2040, una D80 all'8050, una D82 all'8250. Un drive doppio tiene due dischetti: il primo si monta con **Attach Disk...**, il secondo con **Attach Disk 8:1...** nella cartella **Drive 8**, **Attach Disk 9:1...** nella **Drive 9**, e così **10:1** e **11:1**. Coi drive singoli queste voci sono grigie.
- **Il 2040**, come quello vero, legge un dischetto solo dopo il comando di inizializzazione, da ripetere a ogni cambio di dischetto: `OPEN 15,8,15,"I":CLOSE 15`.
- **Il colore del monitor**: **Video** > **Color Palette** sceglie il verde o l'ambra.
- **PetSpeed dongle**, nel menu **Machine**, mette sulla porta del nastro la chiave che vuole il compilatore PetSpeed: finché c'è, il registratore non c'è.
- I modelli senza CRTC, dal **2001-NB** al **3032B**, fanno 60 quadri al secondo come quelli veri: uno schermo a 60 Hz li mostra tutti, uno a 50 Hz cinque su sei.

---

## File, dischi, nastri e cartucce

### Trovare un file

Ogni voce che apre un file mostra un elenco. INVIO sceglie, **destra** entra in una cartella, **sinistra** torna a quella sopra.

- **Cercare**: scrivi le prime lettere del nome (per esempio `dra`) e restano solo i file che cominciano così. Se non ce ne sono, la ricerca si rifà dentro ai nomi. Il punto interrogativo vale una lettera qualunque, l'asterisco quante ne vuoi: `*lair` trova i nomi che contengono «lair». **BACKSPACE** cancella l'ultima lettera scritta.
- **Guardare dentro**: **destra** su un'immagine (D64, NIB, T64, TAP...) mostra i programmi che contiene, e INVIO su uno lo fa partire (non in Plus4Emu). INVIO o **destra** su un file di testo lo mostrano, fino a 8 KB o 256 righe.
- **Rinominare e cancellare**: **F2** rinomina, **F8** o **CANC** cancella dopo una conferma; una cartella si cancella con tutto quello che ha dentro. Non si toccano i file che la macchina sta usando e quelli di avvio del Raspberry. Un file del NAS che un altro computer tiene aperto resta com'è, e il menu lo dice.
- **Copiare e spostare**: **CTRL + C** copia il file o la cartella sotto il cursore, **CTRL + X** lo taglia, **CTRL + V** lo incolla nella cartella dove sei, anche su un altro volume, per esempio dal NAS alla scheda. Si copia anche dai [volumi di Internet](#i-volumi-di-internet) e da dentro un archivio `.zip` o `.7z`; lì tagliare, cancellare e rinominare non si può. Mentre lavora, un riquadro dice che file è e a che punto è; **ESC** lo ferma, e i file già finiti restano. Un file può essere grande fino a 4 GB, il massimo per un singolo file sulla microSD. Sulla tastiera del C64, al posto di CTRL si usa **C=**.
- **Le proprietà**: **CTRL + P** apre un riquadro col nome intero del file o della cartella, la misura, quando è stato creato e quando è cambiato. Vale in tutti gli elenchi, anche nei preferiti e nella playlist. Con più file segnati dice quanti sono e la loro misura totale; quello che c'è dentro le cartelle non si conta. Di un file su un volume di Internet, la misura e le date si sanno solo dopo averlo copiato.
- **Più file insieme**: **CTRL + SPAZIO** segna il file sotto il cursore, o gli toglie il segno; **CTRL + A** li segna tutti; **CTRL + N** toglie tutti i segni. Copiare, tagliare e cancellare valgono allora per i file segnati. I segni valgono per la cartella aperta.
- **Se un nome c'è già** scegli tu che cosa fare: **Skip** salta quel file, **Rewrite** lo riscrive, **Skip All** e **Rewrite All** fanno lo stesso con tutti quelli che seguono, **Stop** finisce lì. Se un file non si può copiare, il riquadro propone **Skip**, **Skip All** e **Stop**.
- **Una copia nella stessa cartella**: se incolli un file, o una cartella, dove sta già, il riquadro **Make a copy** chiede il nome della copia. Il nome è già pronto (`demo copy.prg`) e lo cambi come vuoi. Con più file segnati, **Make all the copies** li copia tutti coi nomi proposti.
- **I file nascosti del Mac** (`._nome`) non compaiono negli elenchi.
- **Cambiare volume**: la prima riga dell'elenco apre la scelta del volume, la microSD o una delle altre fonti della tabella.

Due tasti da non confondere: **BACKSPACE** toglie una lettera dalla ricerca, **CANC** (**Del** sulle tastiere inglesi) e **F8** cancellano **il file**. Solo nella lista dei preferiti e nella playlist tolgono la riga, e il file resta.

| volume | che cos'è | nei percorsi |
|---|---|---|
| **SD** | la microSD | `SD:` |
| **USB1**, **USB2**, **USB3** | le chiavette USB | `USB:`, `USB2:`, `USB3:` |
| **FLP1**, **FLP2** | due lettori di floppy USB, con dischetti FAT scritti dal PC | `FLP1:`, `FLP2:` |
| **NAS** | il tuo NAS, se è impostato ([Il NAS](#il-nas)) | `NAS:` |
| gli archivi di Internet | [I volumi di Internet](#i-volumi-di-internet), in sola lettura | uno per sito |

**Gli archivi .zip e .7z si aprono come cartelle** sulla scheda, sulle chiavette e sul NAS; sui floppy no. Quello che un gioco salva su un dischetto dentro un archivio torna nell'archivio; se non riesce, il dischetto finisce nella cartella `ARCHIVI-NON-SALVATI`. Dentro un archivio non si rinomina e non si cancella. Un archivio più grande di 64 MB, o un file più grande di 32 MB, non si apre; lo stesso per gli archivi cifrati e per quelli dentro altri archivi. Nei `.7z` il limite di 32 MB vale per tutto il gruppo di file compressi insieme. Nei volumi di Internet anche i `.zip` si aprono come cartelle, ma niente si salva.

### Il File Manager

**File Manager...**, nel menu principale, mostra tutti i file della scheda, delle chiavette e del NAS, per metterli in ordine senza caricarne nessuno. Ci sono anche i volumi di Internet, per copiarne i file. INVIO entra in una cartella; su un file apre un riquadro, e **F6** (sulla tastiera del C64 **SHIFT + F5**) lo apre anche su una cartella.

| nel riquadro | che cosa fa |
|---|---|
| **View** | mostra un file di testo |
| **Copy** e **Cut** | lo prendono, per copiarlo o per spostarlo |
| **Paste here** | mette qui quello che hai preso |
| **Rename** e **Delete** | gli cambiano nome, o lo cancellano dopo una conferma |
| **Mark** | lo segna, per lavorare su più file insieme; **Unmark** toglie il segno |
| **Properties** | il nome intero, la misura e le date, come **CTRL + P** |

In cima all'elenco ci sono **New folder...**, che crea una cartella, e **Paste here**. Vanno anche i tasti di [Trovare un file](#trovare-un-file).

### I preferiti

In un elenco di file **F4** mette fra i preferiti il file sotto il cursore, o lo toglie; una stella a destra dice quali ci sono. **ALT + F**, o la voce **Favourites...**, apre la lista: INVIO fa partire quello scelto, **F4**, **F8** o **CANC** lo tolgono.

- **Sort A-Z** e **Sort Z-A** mettono la lista in ordine. **SPAZIO** prende una riga, **su** e **giù** la spostano, **SPAZIO** la lascia.
- Ogni macchina ha la sua lista (la SuperCPU 64, il C64 DTV e la MAX Machine usano quella del C64), fino a 200 file, nel file `favourites.txt` della sua cartella (il C64 DTV e la SuperCPU usano quello del C64, Plus4Emu quello del Plus/4): si può scrivere anche a mano, un percorso per riga.

### Far partire un programma

**ALT + A**, o la voce **Autostart Prg/Disk/Crt/Tape...**, fa partire da solo il file che scegli. Il nome della voce dice i formati della macchina:

| macchina | programmi | dischetti | cartucce | nastri |
|---|---|---|---|---|
| C64, C64 Ultimate, C128, VIC-20, Plus/4 (VICE) | sì | sì | sì | sì |
| C64 e C128 con la SuperCPU accesa | sì | sì | sì | no |
| C64 DTV | sì | sì | no | no |
| Plus4Emu | sì | sì | sì | no |
| PET | sì | no | no | no |
| MEGA65 | sì | sì | solo con **ALT + C** | no |
| C64 GS | no | no | solo con **ALT + C** | no |

- **Un file `.sid`**, sul C64 e sul C64 Ultimate, apre il [SID Player](#il-sid-player) e suona. Lì la voce si chiama **Autostart Prg/Disk/Crt/Tape/Sid...**; vale anche dai preferiti e dalla pagina web.
- **Autostart Warp** fa il caricamento alla massima velocità.
- **PRG loading** dice come parte un `.prg`. **Via disk image**, di fabbrica, lo mette in un dischetto nell'unità 8. **Direct to RAM**, di fabbrica sul C64 Ultimate, lo mette dritto in memoria; lo fa da solo anche se l'unità 8 è spenta, o se sul DTV il programma supera i 64 KB.
- **Il joystick giusto**: se il nome del file ha **(J1)** o **(J2)**, per esempio `Giana Sisters (J2).d64`, il joystick va da solo su quella porta. Un reset duro rimette le porte com'erano; con una cartuccia il reset le lascia così, e tornano com'erano quando la stacchi.

Il dischetto di **Via disk image** è un file nella radice della scheda, uno per macchina: `autostart-C64.d64`, `autostart-C128.d64`, `autostart-VIC20.d64`, `autostart-PLUS4.d64`, `autostart-PET.d64` e `autostart-C64DTV.d64`. Si rifà a ogni avvio: lo puoi cancellare quando vuoi.

**Warp Mode**, con **ALT + W**, fa correre la macchina più che può: serve a saltare i caricamenti lunghi.

### I dischetti

Le unità sono quattro: **8**, **9**, **10** e **11**. Per ognuna, nel menu **Drives**, c'è una cartella con **Attach Disk...** e **Detach Disk**. Coi tasti: **ALT + 8** e **ALT + 9** montano, con SHIFT smontano.

**I formati**: `.d64`, `.d67`, `.d71`, `.d80`, `.d81`, `.d82`, `.d1m`, `.d2m`, `.d4m`, `.g64`, `.g71`, `.p64`, `.x64`. Se ne montano altri due, che da qui non si creano: `.g41`, un altro nome del `.g64`, e `.dhd`, il disco fisso CMD HD, che vuole quel modello di drive e la sua ROM. Anche i `.nib`, le copie a basso livello di nibtools, si scelgono come gli altri: BMC64-NG ne fa una copia `.g64` nella cartella `nib-g64` e monta quella. Quello che un gioco salva resta nella copia: rimontando il `.nib` lo ritrovi. Per ripartire dal disco com'era, cancella la sua copia da `nib-g64`.

**I modelli**: **Change Model...** sceglie il drive di ogni unità, fra quelli che la macchina può avere e di cui c'è la ROM nella cartella `DRIVES`: 1541, 1541-II, 1570, 1571, 1571CR, 1581, i CMD FD-2000, FD-4000 e HD, il 1540 del VIC-20, il 1551 del Plus/4, i drive del PET. **None** toglie il drive, **Real drive** è un drive vero ([I drive veri](#i-drive-veri)). **Change ROM...** cambia la ROM di un modello.

Il drive ha il suo processore e il suo programma, come quello vero (**True Drive Emulation**): serve per i caricatori veloci e per le protezioni. **Drive sound emulation**, in **Prefs** (sul C64 Ultimate in **C64 Ultimate Settings** > **Audio Mixer**), fa sentire il motore, la testina e il dischetto che entra e che esce.

**Un dischetto vuoto**: **Drives** > **Create empty Disk**, si sceglie il formato, poi la cartella e il nome. L'estensione la mette BMC64-NG. Se nella cartella c'è già un dischetto con quel nome compare `File already exists`, e il dischetto resta com'è. Quando il dischetto è fatto, un riquadro propone di montarlo subito, con **Attach to Drive 8** e le altre unità, o **Not now**.

**Un dischetto già montato all'accensione**, in due modi:

- **Drives** > **Default disk**: **Disk image** sceglie l'immagine, **Drive** l'unità. Si salva con **Save settings**.
- **Drives** > **Keep disks at boot**: con **Yes** su un'unità, **Save settings** si ricorda il dischetto montato in quel momento, anche da una chiavetta.

Se valgono tutti e due per la stessa unità, vince il secondo.

**Quando si scrive sulla scheda**: **Prefs** > **Flush disk writes**. Con **On write**, di fabbrica, quello che il gioco salva va sulla scheda poco dopo che il drive ha finito. Con **On detach** ci va quando stacchi il dischetto: provalo se un gioco scatta subito dopo un salvataggio. **On write (log)** fa come **On write** e lo scrive in `vice.log`. La funzione **Flush Disks** dei [tasti rapidi](#i-tasti-rapidi) lo fa subito.

### Una cartella al posto del dischetto

Con **IEC FileSystem** acceso, nella cartella dell'unità, la macchina vede come un dischetto la cartella scelta con **Select IEC Dir...** C'è su C64, C64 DTV, C128, VIC-20, Plus/4 e Plus4Emu; sul PET no.

- **Va**: `LOAD`, `SAVE`, la directory con `LOAD"$",8`. Una sottocartella si apre con `OPEN 15,8,15,"CD:NOME":CLOSE 15`; allo stesso modo `CD` con la freccia a sinistra torna su, `MD:NOME` crea una cartella e `RD:NOME` la toglie. Un reset riporta alla cartella scelta nel menu. Su Plus4Emu `LOAD`, `SAVE` e la directory vanno, ma della cartella si vedono solo i file `.prg`, `.p00`, `.r00`, `.s00` e `.u00`, e non ci sono le sottocartelle né i comandi `CD`, `MD` e `RD`.
- **Non va**: tutto quello che lavora dentro il drive, perché su quell'unità la **True Drive Emulation** è spenta. Caricatori veloci e giochi protetti vogliono un'immagine vera.
- I nomi più lunghi di 16 caratteri si vedono accorciati, come su un dischetto.

### DolphinDOS

Il modo più rapido di caricare è **DolphinDOS**, coi tuoi file, su un C64 col 1541 o col 1541-II:

1. Copia il Kernal *DolphinDOS 3.0* nella cartella `C64` e la ROM del drive, *DolphinDOS 2.0 patched* (quella che dice *with RAM at $6000*), in `DRIVES`. Il nome dei file è libero.
2. **Drives** > **Drive 8** > **Change Model...**: 1541 o 1541-II.
3. **Machine** > **ROMs...** > **Load Kernal ROM...**: il Kernal.
4. **Drives** > **Change ROM...**, sul modello che hai scelto al punto 2: la ROM del drive.
5. **Drives** > **Drive 8** > **Options**: **True Drive Emulation** accesa, **Parallel Cable** su **Standard**, **RAM 6000** accesa e le altre RAM spente.
6. **Save settings**.

| un file di 140 blocchi da un 1541-II | secondi del C64 |
|---|---|
| Kernal e ROM del drive originali | 89,6 |
| JiffyDOS, nel Kernal e nel drive | 15,3 |
| DolphinDOS, come qui sopra | 4,4 |

I secondi sono quelli dell'orologio del C64, quindi uguali su ogni Raspberry. Con la ROM del drive *3.0*, o con **Parallel Cable** su **Dolphin DOS**, il file si carica lo stesso, ma lentamente.

### I drive veri

Un adattatore **XUM1541** sulla USB collega al Raspberry un 1541, un 1571 o un 1581 vero, o un Pi1541. Va su C64, C64 DTV, C128, VIC-20 e Plus/4 col VICE; il PET e Plus4Emu non lo usano. Sul MEGA65 fa da drive esterno: [Un 1581 vero](#un-1581-vero). BMC64-NG è provato con una ZoomFloppy; funziona anche una XUM1541 fatta con un Arduino Pro Micro, che dopo un'accensione ci mette una decina di secondi a farsi trovare.

> **Dove trovarla.** Papaxx, uno dei tester di BMC64-NG, ne costruisce una provata con BMC64-NG: [annuncio su Subito.it](https://www.subito.it/informatica/cavo-adattatore-xum1541-pc-usb-per-commodore-64-milano-229598311.htm) (Milano). Il link è qui su sua richiesta: non è un prodotto del progetto e non ha garanzie da parte nostra. L'hardware e il firmware della XUM1541 sono aperti (progetto OpenCBM).

1. Accendi il drive e collega l'adattatore.
2. **ALT + 7** mette il drive vero sull'unità 8, **ALT + SHIFT + 7** sulla 9. Dal menu, per qualunque unità: **Drives** > **Drive 8** > **Change Model...** > **Real drive**. Non servono le ROM dei drive.
3. **Drives** > **Drive on XUM1541** dice che cosa c'è sul cavo. Vale per tutte le macchine e si salva da sola:

| scelta | quando |
|---|---|
| **Pi1541** (di fabbrica) | un Pi1541: i reset non toccano il cavo, così l'immagine resta montata |
| **Commodore** | uno o più drive veri: il drive riceve il reset, come da un Commodore vero |
| **Pi1541 + Commodore** | tutti e due sullo stesso cavo, con numeri diversi |

Le altre voci stanno anche loro nel menu **Drives**:

- **Directory of Drive on XUM1541** legge la directory dai settori del dischetto: mostra anche i nomi che fermano il **LIST** del BASIC.
- **Reset Drive on XUM1541** rimette in piedi l'adattatore e fa ripartire i drive, e dice per ognuno com'è andata. Se un drive non risponde, spegnilo e riaccendilo.
- **Real Drive: Try the fast loader** misura il caricatore veloce di BMC64-NG.
- **Real Drive Fast Loading**, acceso di fabbrica, è il caricatore veloce. Lavora con un 1541, un 1570, un 1571 o un 1581, da solo sul cavo. Con un altro drive acceso compare **FAST OFF: DRIVE 9 ON BUS TOO** e il file si carica alla velocità normale.
- **Fast Loader Pause** aggiunge una pausa fra un blocco e l'altro del caricatore veloce: di fabbrica è **0 (1541)**, e si può portare a 1, 2 o 5 ms.
- **Real Drive Log**, spenta di fabbrica, scrive nel file `XUM.LOG` sulla scheda quello che succede sul cavo del drive vero.

**I limiti.** I giochi che portano nel drive un caricatore loro non possono andare attraverso l'adattatore, che non ha i fili che usano: il gioco si ferma, con **FAST STOP** se il caricatore veloce stava ancora leggendo il file, e un reset rimette tutto a posto. All'accensione la XUM si aspetta fino a 12 secondi, 3 sul Pi 3; se non c'è, compare **NO XUM FOUND** e il drive resta quello di prima. Una XUM fatta con un Pro Micro è pronta dopo una decina di secondi: sul Pi 3 premi **ALT + 7** quando è accesa. Se il drive è spento, la macchina risponde DEVICE NOT PRESENT; quando lo accendi, il primo LOAD lo trova.

### I nastri

**ALT + T**, o **Tape** > **Attach tape image...**, monta un nastro `.tap` o `.t64`; **ALT + SHIFT + T** lo smonta. Un `.tap` è un nastro vero, e si comanda come il registratore: con ALT e le frecce ([Il nastro](#il-nastro)) o da **Tape** > **Datasette controls (.tap)...** Un `.t64` è un contenitore di programmi senza il nastro: si carica, e i comandi non servono. Il contanastro è nella barra di stato. Quello che registri va nel file quando il motore si ferma; se non si può scrivere, la barra dice **TAPE NOT WRITTEN**. **Tape** > **Create empty Tape...** fa un nastro vuoto, e un riquadro propone di montarlo subito.

**Prefs** > **Tape sound emulation** fa sentire il nastro che carica (sul C64 Ultimate è in **C64 Ultimate Settings** > **Audio Mixer**; Plus4Emu non ce l'ha).

### La stampante

**Printer** > **Printer (device 4)** accende una stampante sull'unità 4, su tutte le macchine tranne Plus4Emu, il MEGA65 e la MAX Machine. Quello che il computer stampa arriva da solo nella cartella `prints` della scheda, un paio di secondi dopo l'ultima riga. Lo prendi con **SD Card Sharing**, dal browser o dalla scheda.

| voce | che cosa fa |
|---|---|
| **Printer (device 4)** | la stampante accesa o spenta; di fabbrica è spenta |
| **Model** | **Text file** scrive il testo in `print.txt`, in coda a quello che c'è già. I modelli veri, come **Commodore MPS-803** e **Star NL-10**, stampano anche la grafica e fanno un'immagine per ogni foglio: `print000.bmp`, `print001.bmp` e avanti. **Raw data file** tiene in `print.prn` i byte come arrivano: serve ai programmi che stampano in PostScript. Sul PET i modelli veri sono **Commodore 2022**, **4023** e **8023** |
| **File name** | il nome dei file; di fabbrica `print`. Può cominciare con una cartella, per esempio `geos/a`: se non c'è, si crea |
| **Finish the page** | finisce il foglio: la stampa dopo ne comincia un altro |

I modelli veri vogliono i loro caratteri: copia sulla scheda la cartella `PRINTER` che sta nella cartella `data` del VICE. Se manca il file, il menu dice quale. **Text file** e **Raw data file** non vogliono niente.

Dal BASIC si stampa così: `OPEN 4,4 : PRINT#4,"CIAO" : CLOSE 4`. In GEOS scegli il driver della stessa stampante, per esempio MPS-803 o Star NL-10: ogni pagina diventa un'immagine. **Save settings** lascia la stampante accesa anche alla prossima accensione.

### Le cartucce

**ALT + C** inserisce una cartuccia `.crt` o `.bin`, **ALT + SHIFT + C** la stacca. Sul Plus/4, con tutti e due gli emulatori, vanno bene anche le ROM senza intestazione, `.bin` e `.rom` da 4, 8, 16 e 32 KB, e partono anche dall'Autostart. Nel menu è la cartella **Cartridge**. L'Autostart di un dischetto, di un nastro o di un programma stacca la cartuccia inserita. Il PET e il C64 DTV non hanno la porta delle cartucce.

- **Ritrovarla all'accensione**: sul C64 e sul C128, **Cartridge** > **Set current cart default** salva la situazione del momento, con la cartuccia o senza. Si salva da sola.
- **EasyFlash**: quello che il gioco scrive torna nel suo `.crt` da solo, quando stacchi la cartuccia, spegni o cambi macchina; **Cartridge** > **Save EasyFlash Now** lo fa subito. Con **EasyFlash Write CRT** spento il file non si tocca mai da solo. Con **EasyFlash Optimize CRT** acceso il file salvato lascia fuori i blocchi vuoti. Sul C64 Ultimate vanno anche le EasyFlash da 2 e 4 MB: lì il gioco può salvare solo nel primo MB.
- **GMod2, MegaByter e TwoMegaByter**: quello che il gioco salva sta accanto al `.crt`, in un file `.eep` o `.fla`, e il `.crt` resta com'è. Sul C64 Ultimate la TwoMegaByter, da 2 MB, si legge e basta, come su quello vero.
- **Le cartucce del VIC-20**: Final Expansion, UltiMem e Vic Flash Plugin salvano nel loro file; la Mega-Cart in un file `.nvr` accanto.
- **Magic Desk Plus**: la memoria della cartuccia resta in due file accanto al `.crt`, `.srm` ed `.eep`. **Save Magic Desk Plus Now** e **Auto-save Magic Desk Plus**, nella stessa cartella, decidono quando.

**Per salvare, la cartuccia dev'essere in un posto dove si può scrivere**: la scheda, una chiavetta, il NAS. Da un volume di Internet il gioco parte, ma non salva, e un avviso lo dice: per salvare, il `.crt` va copiato sulla scheda.

### La REU

La REU è l'espansione di memoria del C64 e del C128. **ALT + E** la accende e la spegne. La misura si sceglie in **Ram Expansion Unit (REU)** > **Memory Size** (sul C64 Ultimate **REU** > **Size**): 128, 256 o 512 KB, 1, 2, 4, 8 o 16 MB. **ALT + SHIFT + E** passa fra le due più usate, 512 KB e 16 MB. La misura nuova vale dal reset, e la barra lo ricorda con **RESET TO USE**.

- **Le immagini .reu** dei giochi e delle demo vanno nella cartella `reu`: **ALT + 0** (zero) ne carica una, con una barra che avanza e alla fine quanti byte sono entrati; **ALT + SHIFT + 0** la stacca.
- **I giochi con più file .reu**, come Dragon's Lair FMV, nel C64 li caricano da soli. Quando fai partire un `.prg` che ha accanto due o più `.reu`, si accendono la REU, alla misura del più grande, e la **Command Interface** della cartuccia Ultimate-II+: il gioco passa da un file all'altro senza chiederti niente. Se **Ram Expansion Unit (REU)** > **Command Interface** è su **Off** invece che su **Auto**, i file si montano a mano con **ALT + 0**.
- **Un `.reu` solo accanto al programma** si carica quando fai partire il `.prg`: quello con lo stesso nome o, se nella cartella ci sono un solo `.prg` e un solo `.reu`, quello.
- **Auto-save image**, nella cartella **Ram Image (optional)**, riscrive il file con quello che la REU contiene quando spegni, riavvii o cambi macchina. Per i giochi lasciala spenta, com'è di fabbrica. **Save image now** e **Save image as...** lo fanno a mano.
- **Insieme a una cartuccia**: la REU resta accesa con le cartucce che non usano i suoi indirizzi (`$DF00`-`$DFFF`), come le Magic Desk, le Ocean e le GMod2, e con la SuperCPU. Con le altre, come Action Replay e Final Cartridge, resta attaccata una cosa sola, l'ultima che hai scelto.

### Le istantanee

Nella cartella **Snapshots** del menu, **Save Snapshot...** salva lo stato della macchina, memoria, chip, ROM e dischetti montati compresi, e **Load Snapshot...** lo riprende da lì. I file stanno nella cartella della macchina dentro `snapshots`.

- Le hanno tutte le macchine, DTV e Plus4Emu compresi, tranne il PET e il MEGA65. Con la SuperCPU accesa non vanno.
- Nell'istantanea del C128 ci sono tutti e due gli schermi, quello a 40 e quello a 80 colonne.
- **Il dischetto e il nastro**: se quello montato è uguale a quello dell'istantanea resta montato, e quello che il programma salva dopo va nel suo file. Se è diverso si stacca, e il drive lavora su quello dell'istantanea, che non ha un file: alla prima scrittura la barra dice **DISK 8 IS NOT SAVED (SNAPSHOT)**.
- **PAL e NTSC** (non in Plus4Emu): un'istantanea salvata in PAL con **True Drive Emulation** accesa vuole la macchina in PAL, e una in NTSC la vuole in NTSC. Se non corrispondono non si carica, e il menu dice che cosa premere.
- Un drive vero sulla XUM1541 non entra nell'istantanea: il suo dischetto e la sua testina restano dove sono.
- Sono fatte per i programmi: nel SID Player e nella Radio SID non riprendono la playlist né la stazione.

---

## Il video

Le voci di questo capitolo sono nel menu **Video**; solo le fotografie dello schermo stanno in **Prefs** > **Screenshots**. Sul C128, quelle che riguardano l'immagine sono divise nelle cartelle **VICII** e **VDC**, una per schermo.

### Risoluzione e porta HDMI

- **HDMI Resolution** passa fra **720p** e **1080p** per la macchina che gira, dopo un riavvio. Col composito, con la VGA e coi modi **576p** e **480p** la voce non c'è.
- **Main HDMI Output** (Pi 4 e Pi 5) sceglie su quale delle due porte va lo schermo principale, e con lui l'audio HDMI. Se all'accensione su quella porta non c'è un monitor, lo schermo va sull'altra.
- Un televisore 4K si collega a una qualunque delle due porte.

### PAL e NTSC senza riavviare

**System Mode**, la prima voce del menu **Video**, passa da **PAL 50 Hz** a **NTSC 60 Hz** e ritorno mentre la macchina è accesa. **ALT + H** fa lo stesso dalla tastiera, tranne sul C64 GS, dove c'è solo la voce del menu. La MAX Machine è solo NTSC e non ha né la voce né il tasto.

| macchina | che cosa succede |
|---|---|
| C64 e C64 GS in **Cycle Exact**, C64 Ultimate, Plus/4 col VICE e con Plus4Emu, MEGA65 | il programma resta in memoria e continua |
| C64 e C64 GS in **Standard** (sul Pi 3 sempre), C128, SuperCPU, C64 DTV, VIC-20 | la macchina riparte, e il programma in memoria si perde |
| PET dal 4016 in su | cambia la ROM dell'editor, a 50 o a 60 Hz: la macchina riparte, e il programma in memoria si perde |
| SID Player | il brano va avanti; basta il tasto **H**, senza ALT: [I 50 e i 60 Hz](#i-50-e-i-60-hz) |
| PET 2001 e serie 3000, Radio SID | niente: **ALT + H** non va |

**Lo schermo** segue la macchina in HDMI e con la VGA, sul Pi 4 e sul Pi 5, e sul composito del Pi 4 B. Negli altri casi (il Pi 3, due monitor sul C128) resta com'è fino al prossimo avvio, e l'immagine si adatta. Dalla frequenza vera si va alla frequenza vera, per esempio da 50.125 a 59.826 Hz; da 50 Hz esatti si va a 60 esatti.

**Quando il cambio resta.** Lo standard nuovo si vede subito. Dove lo schermo non segue la macchina (il Pi 3, due monitor sul C128) non c'è niente da confermare: la scelta si scrive subito sulla scheda, e col **Safety timer (15s)** acceso la prova dei 15 secondi si fa alla prossima accensione. Dove lo schermo segue la macchina, sulla scheda si scrive solo quando lo confermi:

| se | che cosa succede |
|---|---|
| **Safety timer (15s)** acceso, premi un tasto entro 15 secondi | il cambio resta, anche alle prossime accensioni: **SYSTEM MODE SAVED** |
| **Safety timer (15s)** acceso, non premi niente | la macchina torna da sola allo standard di prima, senza riavvio; sulla scheda non è cambiato niente |
| **Safety timer (15s)** spento | il cambio resta subito |
| compare **SYSTEM MODE UNTIL RESTART** | nello **Switch** non c'è la stessa macchina con l'altro standard: il cambio vale fino allo spegnimento |

### Il quadro vero

Un C64 PAL non fa 50 quadri al secondo: ne fa 50,125. Nelle cartelle **(Real frequency)** dello **Switch** lo schermo e la macchina vanno al passo dell'originale, e i programmi che misurano la velocità danno i valori giusti. Il numero sta nel nome della cartella:

| macchina | PAL | NTSC |
|---|---|---|
| C64, C128, SuperCPU, C64 DTV, C64 Ultimate, SID Player, Radio SID | 50.125 | 59.826 |
| VIC-20 | 50.036 | 60.285 |
| Plus/4 | 49.861 | 59.923 |
| PET | 49.875 | 60.060 |
| MEGA65 | 50.080 | 59.826 |

Le cartelle **PAL 50 Hz (Safety frequency)** e **NTSC 60 Hz (Safety frequency)** sono la riserva: lo schermo va a 50 o a 60 Hz esatti, che ogni televisore aggancia, e la macchina lo segue. Il C64 PAL va più lento di un quarto di punto percentuale.

- **Non tutti gli schermi agganciano la frequenza vera.** Se il tuo resta nero, dopo 15 secondi torna il modo di prima: scegli la stessa risoluzione nella cartella **(Safety frequency)**.
- **576p HDMI** e **480p HDMI** sono per un televisore a tubo collegato alla HDMI.
- **Col video composito** ogni macchina ha la frequenza della sua cartella, per esempio 50.125 Hz il C64 in PAL e 59.826 in NTSC. Il segnale per il televisore lo fa il Raspberry: circa 50,08 Hz in PAL e 60,05 in NTSC.

### L'immagine

- **Aspect 4:3** e **Aspect 16:9** scelgono le proporzioni; **ALT + \\** passa dall'una all'altra. Col composito non ci sono: le proporzioni le dà il televisore.
- **H Center**, **V Center**, **H Border (px)**, **V Border (px)**, **H Stretch Factor** e **V Stretch Factor** spostano, tagliano e allargano l'immagine. **Next H Integer Scale** e **Next V Integer Scale** la ingrandiscono di un numero intero di volte, così i pixel sono tutti uguali.
- **Color Adjustments...** regola luminosità, contrasto, gamma, tinta e saturazione. **Color Palette** cambia la tavolozza dei colori.

**Scaling Interpolation** dice come si ingrandisce l'immagine:

| scelta | effetto |
|---|---|
| **On** (di fabbrica) | morbida |
| **Low** | nitida, coi gradini appena smussati |
| **Off** | i pixel netti |

Sul Pi 3 **Low** e **On** fanno la stessa cosa. Con il **CRT Shader** acceso l'immagine la disegna lo shader, e **Low** vale come **On**: per usarlo, spegni lo shader.

**Pixel Filter** arrotonda i gradini delle diagonali prima di ingrandire: **Scale2x** senza mescolare i colori, **HQ2X** sfumandoli. Di fabbrica è **Off**, perché il Commodore vero non lo fa. Con il filtro acceso il **CRT Shader** non lavora; col composito il filtro non ha effetto. Sul Pi 4 vale per tutte le macchine, e sul Pi 3 anche, tranne le 80 colonne del C128 a 720p e coi modi VGA. Sul Pi 5 vale per il C64, il Plus/4 e lo schermo a 40 colonne del C128: le immagini più larghe di 384 pixel, come le 80 colonne, restano come sono.

### L'effetto del tubo catodico

**CRT Shader** (Pi 4 e Pi 5, non sul PET) imita un televisore a tubo: scanline, maschera dei fosfori, bagliore, curvatura e altro. Si accende con **Enable CRT Shader?**. Ogni effetto ha la sua cartella, per esempio **Scanlines**, **Phosphor Mask**, **Bloom** e **Geometry**. Più effetti accendi, più lavora la GPU: quando non ce la fa, lo shader disegna un'immagine più piccola e la ingrandisce, e si vede un po' più morbida. Se la velocità scende sotto il 100%, spegni qualche effetto.

- **Preset** sceglie una regolazione pronta: **Default**, **All on**, **Faint scanlines** (scanline quasi invisibili) e **No scanlines** (un'immagine pulita).
- **Save as preset...** salva le tue in un file della cartella `crt`. Se scegli un altro preset con delle modifiche non salvate, il menu chiede che cosa farne. I file dei preset finiscono in `.crt` come le cartucce, ma non sono cartucce.
- **ALT + SHIFT + +** e **ALT + SHIFT + −** alzano e abbassano le scanline. Se lo shader è spento, lo accende solo **ALT + SHIFT + +**.

Sul Pi 3, al posto dello shader, c'è **Scanlines**: **Off**, oppure dal 10% al 100% a passi del 10%. Col composito la voce non c'è.

### Il doppio schermo del C128

**Active Display** sceglie che cosa si vede:

| scelta | che cosa mostra |
|---|---|
| **VICII** | le 40 colonne |
| **VDC** | le 80 colonne |
| **Side-By-Side** | i due schermi affiancati |
| **PIP** | uno dentro l'altro; **PIP Location** e **Swap PIP** lo spostano e li scambiano |
| **Dual HDMI** | uno per monitor, sulle due porte HDMI (Pi 4 e Pi 5) |

**ALT + STAMP** passa dalle 40 alle 80 colonne, come il tasto dei monitor di allora. Con **Dual HDMI** si vedono già tutti e due, e il tasto lo ricorda con **BOTH SCREENS ARE ON**. Per **Dual HDMI** metti prima **Second Display Present** su **On**. Se compare **DUAL HDMI: ENTER TO REBOOT**, il secondo monitor non c'era all'accensione: INVIO riavvia.

### Il video composito

Sul Pi 3 e sul Pi 4 B l'immagine esce anche dal jack da 3,5 mm, con un cavo AV a 4 poli, per i televisori a tubo. Nello **Switch** ogni macchina ha **576p Composite** nella cartella PAL **(Real frequency)** e **480p Composite** in quella NTSC **(Real frequency)**. Sono i nomi del menu: il segnale che esce è quello dei Commodore, non interlacciato, con 288 righe in PAL e 240 in NTSC. Le regolazioni dell'immagine del composito sono separate da quelle della HDMI, e ce n'è una serie per il PAL e una per l'NTSC. Lo shader col composito non c'è.

**Sul Pi 4 B la HDMI e il composito non stanno accesi insieme**, e all'accensione decide lo schermo collegato:

- se non c'è un televisore HDMI, esce il composito (non da solo, però, con **VGA Monitor On** su **HDMI 0** o **HDMI 1**);
- se c'è un televisore HDMI acceso, esce la HDMI, **anche se nello Switch avevi scelto il composito**. Per usare il composito stacca il cavo HDMI.

Sul Pi 3 sceglie il firmware: la HDMI se c'è un televisore, se no il composito.

### I monitor VGA

Con un convertitore da HDMI a VGA va anche un monitor da PC. Nello **Switch** scegli **768p VGA** (1024x768). Il monitor deve agganciare la frequenza orizzontale: circa **40 kHz a 50 Hz** e circa **48 kHz a 60 Hz**. Uno che arriva solo a 31 kHz non ci riesce.

Se hai un monitor HDMI su una porta e uno VGA sull'altra, **Video** > **VGA Monitor On** dice su quale porta sta il VGA: **None**, **HDMI 0** o **HDMI 1**. Da lì le voci VGA dello **Switch** vanno sul monitor VGA e le altre sull'HDMI.

### Le fotografie dello schermo

**SUPER + STAMP**, o **Prefs** > **Screenshots** > **Take screenshot**, salva una fotografia nella cartella `screenshots`: `bmc64ng-0001.png` e avanti. Il numero è quello dopo il più alto che c'è già; finite le quattro cifre si va avanti con `bmc64ng-10000.png`. Nella stessa cartella del menu ci sono le opzioni:

| voce | scelte |
|---|---|
| **Capture point** | **Emulator**, lo schermo del Commodore com'è; **Scaled**, ingrandito; **CRT**, di fabbrica, con lo shader; **Screen**, quello che arriva al monitor |
| **Size** | **Original (HDMI limit)**, o una larghezza in pixel: 320, 640, 800, 1024, 1280, 1600, 1920, 2560 o 3840, fino a quella dello schermo |
| **Format** | **PNG** o **PPM** |

Con lo shader spento, e col composito, **CRT** è uguale a **Scaled**. Il **Pixel Filter** entra in tutte tranne **Emulator**.

---

## Il suono

### Uscita e volume

**Sound** > **Audio out** sceglie dove esce il suono:

| scelta | dove esce |
|---|---|
| **Auto**, **HDMI** | l'HDMI; col video composito, il jack |
| **Jack** (Pi 3 e Pi 4 B) | il jack da 3,5 mm |
| **USB DAC** | il DAC USB. Finché non c'è, l'HDMI |

Il DAC si usa solo con **USB DAC**: con le altre scelte resta muto anche se è collegato. Si può collegare anche a macchina accesa: il suono ci passa da solo, e torna sull'HDMI quando lo stacchi. Vanno i DAC a 16, 24 e 32 bit, mono, stereo e a più canali, anche se hanno un microfono: il formato lo sceglie BMC64-NG. Il Bluetooth del Raspberry non si usa; per una cuffia Bluetooth va un trasmettitore USB che si presenta come scheda audio, con **USB DAC**.

**ALT + +** e **ALT + −** regolano il volume, **ALT + M** lo silenzia. Il 100% è il suono com'è, senza amplificazione.

### Il SID

| voce del menu **Sound** | che cosa sceglie |
|---|---|
| **SID Model** | **6581**, il chip dei primi C64, **8580** o **8580 + Digi Boost**, che fa sentire i suoni campionati; il C64 DTV ha in più **DTV SID** |
| **SID Engine** | **ReSid**, di fabbrica, o **ReSIDfp**, più fedele; sul C64 DTV c'è solo **ReSid** |
| **SID Filter** | accende il filtro del chip |
| **SID Resampling** | la qualità della conversione del reSID: **Resampling**, di fabbrica, e **Fast Resampling** sono i più fedeli; **Interpolation** e **Fast** costano meno al Raspberry |
| **Number of SIDs** | quanti SID ha la macchina, da 1 a 10. C'è sul C64, sul C128 e sulla SuperCPU, non sul C64 Ultimate; lo stesso vale per le voci **SID2**, **SID 3 to SID 10** e **SFX** |
| **SID2 Address**, **SID2 Model** | l'indirizzo e il modello del secondo SID; quelli degli altri sono nella cartella **SID 3 to SID 10**. L'indirizzo va da `$D400` a `$D7E0` e da `$DE00` a `$DFE0`, a passi di `$20`; scegli quello che il programma cerca, spesso `$D420` o `$D500` |
| **Channels** | **Stereo**, ogni SID dal suo lato, o **Mono** |
| **SID Player Reverb** | il riverbero del SID Player e delle stazioni SID della radio: **Off**, di fabbrica, **Min**, **Mid** o **Max**. C'è sul C64 e sul C64 Ultimate; quando è acceso il suono è in stereo. Programmi e giochi suonano come sempre |
| **SFX Sound Expander** | la cartuccia della Commodore col suono FM, per i programmi che la usano; **SFX FM Chip** ne sceglie il chip, YM3526 o YM3812 |

Cambiando motore, modello o qualità il suono si ferma per qualche secondo, il tempo di rifare i filtri: la barra di stato dice **SID: WAIT UP TO 20S**. Nel SID Player l'avviso è nella riga in basso.

**reSID Filter Settings** regola il filtro del motore reSID, per il 6581 e per l'8580. Le modifiche si sentono quando chiudi il menu.

| voce | intervallo | di fabbrica | quando conta |
|---|---|---|---|
| **Passband %** | da 0 a 90 | 90 | con **Resampling** e **Fast Resampling** |
| **Gain %** | da 90 a 100 | 97 | con **Resampling** e **Fast Resampling** |
| **Filter Bias (mV)** | da -5000 a 5000 | 500 per il 6581, 0 per l'8580 | con ogni **SID Resampling** |

Col motore reSIDfp queste tre voci non contano. Lui ha le sue, in **reSIDfp Settings**:

- **Combined Waveforms**: **Weak**, **Average** o **Strong**, la forza delle forme d'onda combinate.
- **Background Noise**: il fruscio di fondo dei C64 veri, da **OFF** a 200%. Di fabbrica è al 100%, il livello scelto dagli autori.
- **Composer Profile...**, per il 6581: il filtro del chip su cui scriveva un musicista. L'elenco ne ha 58 (Rob Hubbard, Martin Galway, Jeroen Tel, Ben Daglish...). **None** rimette i valori di fabbrica.
- **Filter Curve**, **Filter Range** e **Old Caps (2200pF)**, per chi vuole regolare a mano. L'ultima mette nel filtro i condensatori da 2200 pF della scheda madre più vecchia del C64, la ASSY 326298.

### La SID Card

Il VIC-20, il Plus/4 col VICE e il PET non hanno il SID: come allora, lo si aggiunge con una cartuccia. Si accende con **Sound** > **SID Card**, spenta di fabbrica, e il suo suono si somma a quello della macchina.

| macchina | **SID Card Address** |
|---|---|
| VIC-20 | `$9800` o `$9C00` |
| Plus/4 (VICE) | `$FD40` o `$FE80` |
| PET | `$8F00` o `$E900` |

Le altre voci sono come quelle del SID del C64: **SID Card Model**, **SID Card Filter**, **SID Card Engine** e **SID Card Resampling**. **Channels** su **Stereo** mette la macchina a sinistra e il SID a destra. Sul VIC-20 **SID Card Clock** sceglie fra il clock del VIC-20 e quello del C64.

### I rumori del drive e del registratore

**Prefs** > **Drive sound emulation** e **Tape sound emulation** li accendono, ognuno col suo volume. In Plus4Emu non ci sono; il C64 DTV, la SuperCPU e il MEGA65, che non hanno il registratore, hanno solo quella del drive. Sul C64 Ultimate i volumi sono in **C64 Ultimate Settings** > **Audio Mixer**.

---

## Il SID Player

Il lettore suona i file `.sid`, compresi quelli scritti per più SID, fino a dieci. Dal Pi 4 in poi la musica gira su un C64 Cycle Exact, sul Pi 3 su un C64 Standard. Ci si arriva in due modi:

- **ALT + S** da un C64, o **SID Player** > **Load .SID file...**: apre l'elenco della cartella `sids`. **ALT + SHIFT + S** ferma la musica e torna al C64.
- **Machine** > **Switch** > **SID Player**: il Raspberry diventa un lettore di musica, e resta così anche alle accensioni dopo. Dall'elenco dei file **ESC** porta al menu principale. Si torna al C64 con una voce della cartella **C64** dello **Switch**. Ha le sue impostazioni, separate da quelle del C64.

**File e brano** sono due cose diverse: un file `.sid` può contenere più brani (i giochi di solito ne hanno diversi). In questa guida **file** è il `.sid`, **brano** è uno dei pezzi che ha dentro.

### Suonare

| tasti | cosa fa |
|---|---|
| **sinistra** e **destra** | il file prima e il file dopo, della playlist o della cartella |
| **Z** e **X**, o **ALT + sinistra** e **ALT + destra** | il brano prima e il brano dopo, nello stesso file |
| **,** (virgola) e **.** (punto) | 10 secondi indietro e 10 avanti nel brano, anche in pausa; premuti più volte si sommano |
| **J** e **K** | rallentano e accelerano il brano del 10% alla volta, dal 50 al 200%, con le note sempre alla stessa altezza. In basso a destra si legge, per esempio, **110%**; la velocità scelta vale fino all'uscita dal lettore |
| **B** | il riverbero, ogni volta un passo: **MIN**, **MID**, **MAX** e di nuovo **OFF**. Quando è acceso, in basso a destra c'è **REV**. È la stessa scelta di **Sound** > **SID Player Reverb** |
| **su** e **giù**, o **ALT + +** e **ALT + −** | il volume |
| **P** | pausa, e di nuovo per riprendere |
| **M** | silenzio |
| **R** | un file a caso |
| **S** | apre l'elenco dei file, per sceglierne un altro; **ESC** torna al brano |
| **E** | passa fra reSID e reSIDfp; nel C64 Ultimate c'è anche l'UltiSID |
| **F** | cambia il filtro dell'UltiSID, solo nel C64 Ultimate e mentre suona l'UltiSID |
| **V** | mostra e nasconde i VU meter |
| **T** | mostra e nasconde il tempo |
| **N** | mostra e nasconde il nome del brano |
| **I** | mette sotto le voci il nome dello strumento; premuto ancora, torna il modello del SID: [I nomi degli strumenti](#i-nomi-degli-strumenti) |
| **C** | passa fra **Stereo** e **Mono**, la stessa scelta di **Sound** > **Channels** |
| **H** | passa fra 50 e 60 Hz mentre il brano suona: [I 50 e i 60 Hz](#i-50-e-i-60-hz) |
| **A** | mette in pausa la musica e mostra tutti i tasti; **A** o **ESC** tornano alla musica, da dov'era. La prima volta che il lettore compare dopo l'accensione, la scritta **A: KEYS** in basso lo ricorda per 20 secondi |
| **Q**, due volte entro 3 secondi | ferma la musica ed esce dal lettore, come **ALT + SHIFT + S**; nel lettore scelto con **Machine** > **Switch** invece riapre l'elenco dei file |

**V**, **T**, **N** e **I** si trovano anche nel menu, nella cartella **SID Player**: **Show VU meters**, **Show tune time**, **Show tune info** e **Show instrument names**. Con **Save settings** il lettore riparte come lo hai lasciato.

**Il tempo** torna a 00:00 quando il brano ricomincia da capo, e al punto giusto quando riprende da metà. In pochi brani la ripetizione non si riconosce, e il tempo va avanti.

Cambiando file, brano o motore possono passare **fino a 20 secondi** prima che la musica riparta: in basso compare, per esempio, **NEXT FILE: WAIT UP TO 20S**. **Preload next/prev file** e **Preload whole folder**, nella cartella **SID Player**, leggono in anticipo i file di rete vicini e tutta la cartella, così al cambio non si aspetta la loro lettura, e sono accese di fabbrica. Le altre combinazioni con ALT sono in [La stessa combinazione in tre posti](#la-stessa-combinazione-in-tre-posti).

Coi comandi del **joystick**: destra e sinistra cambiano file, Fire + destra e sinistra cambiano brano, su e giù regolano il volume, Fire da solo mette in pausa.

**Con la tastiera del C64**, che ha due tasti CRSR invece di quattro frecce:

| tasti | cosa fa |
|---|---|
| **CRSR destra** | il file dopo |
| **SHIFT + CRSR destra** | il file prima |
| **X**, o **C= + CRSR destra** | il brano dopo |
| **Z**, o **C= + SHIFT + CRSR destra** | il brano prima |
| **CRSR giù** | abbassa il volume |
| **SHIFT + CRSR giù** | alza il volume |

### I 50 e i 60 Hz

In alto a destra il lettore scrive il passo del brano, per esempio **PAL 50Hz** o **NTSC 60Hz**. Un brano che dice il suo standard va sempre a quel passo, qualunque sia lo schermo; uno che non lo dice segue la macchina, e a 60 Hz va un quinto più veloce; se invece in alto c'è scritto **CIA**, il passo lo dà il brano, e a 60 Hz cambia solo di poco.

**H** porta lo schermo e il C64 da 50 a 60 Hz, e di nuovo **H** li riporta indietro. Con lo schermo agli stessi Hz del brano le barre si muovono più fluide. Il cambio vale fino allo spegnimento: all'accensione torna la voce scelta nello **Switch**.

**Sul Pi 3** lo schermo non cambia a macchina accesa. Lo stesso succede sul Pi 4 e 5 quando lo schermo non può cambiare al volo, per esempio con due monitor. Lì **H** sceglie gli Hz della prossima accensione, e in basso compare **60 HZ AT THE NEXT START**; premuta ancora, rimette la scelta di prima.

### Le voci e i lati

I VU meter hanno una barra per ogni voce; sotto c'è il numero del SID, il suo modello e il lato da cui esce, per esempio **1 8580 L**. Se il brano ha più SID e sono tutti dello stesso modello, il modello è scritto una volta sola, al centro.

| tasti | cosa fa |
|---|---|
| da **1** a **9**, e **0** | spengono e riaccendono un SID intero; lo 0 è il decimo |
| **L** | cambia che cosa fanno i numeri: il lato da cui esce il SID, poi le singole voci (nei brani fino a quattro SID), poi di nuovo acceso e spento. Lo dice la riga in basso, e sotto le barre diventa giallo quello che i numeri cambiano |
| **CTRL** o **C=** e un numero | sposta quel SID: a sinistra (**L**), al centro (**C**), a destra (**R**) |
| **SHIFT** e un numero | spegne e riaccende una voce, nei brani fino a quattro SID: 1-3 sono del primo SID, 4-6 del secondo, 7-9 del terzo, **0**, **−** e **+** del quarto |
| **F1**...**F10** | spostano un SID, come **CTRL** e un numero |

I tasti sono gli stessi con tutti i brani. **CTRL** e **C=** sono quelli del C64: sulla tastiera del PC **TAB** e **CTRL** di sinistra; con la **Maxi Positional** sono **CTRL** di sinistra e **SUPER**.

Attenzione a **F4**: nel lettore sposta il quarto SID, negli elenchi di file mette il `.sid` nella [playlist](#la-playlist).

Coi brani a più di quattro SID le barre sono più strette: tre per ogni SID, fino a 30. Lì le voci non si spengono una per una. Sulla tastiera del C64 F2, F4, F6 e F8 si fanno con lo SHIFT.

I lati che cambi valgono finché resti nel lettore. Coi brani a nove e dieci SID si usano i lati scritti nel file, se il file mette dei SID sia a sinistra sia a destra; in tutti gli altri casi i lati di partenza sono questi:

| SID nel brano | a sinistra | al centro | a destra |
|---|---|---|---|
| 1 | nessuno | 1 | nessuno |
| 2 | 1 | nessuno | 2 |
| 3 | 1 | 2 | 3 |
| 4 | 1, 2 | nessuno | 3, 4 |
| 5 | 1, 3 | 5 | 2, 4 |
| 6 | 1, 3, 5 | nessuno | 2, 4, 6 |
| 7 | 1, 3, 5 | 7 | 2, 4, 6 |
| 8 | 1, 3, 5, 7 | nessuno | 2, 4, 6, 8 |
| 9 | 1, 3, 5, 7 | 9 | 2, 4, 6, 8 |
| 10 | 1, 3, 5, 7, 9 | nessuno | 2, 4, 6, 8, 10 |

In basso a destra il lettore scrive sempre **STEREO** o **MONO**. In mono i lati non ci sono: tutti i SID escono da tutte e due le casse. Nel C64 Ultimate, con **SID Player Autoconfig** su **Disabled**, i lati li decide l'**Audio Mixer**: i tasti dei lati non li spostano, e compare **SIDES: SEE AUDIO MIXER**.

Alcuni brani usano anche un chip FM: l'SFX Sound Expander si accende da solo mentre suonano.

Ogni SID suona col modello scritto nel file, 6581 o 8580. Dove il file non lo dice, il primo SID usa **SID Model** e gli altri il modello del primo. I brani a più di quattro SID suonano col motore scelto nel menu **Sound**; sul Pi 3 partono col reSID nel modo **Fast**, e **E** passa al reSIDfp. Nel C64 Ultimate partono con l'UltiSID ([I SID](#i-sid)).

### I nomi degli strumenti

**I** mette sotto ogni voce il nome dello strumento che sta suonando, in quattro lettere. Un file `.sid` non dice che strumenti usa: BMC64-NG li riconosce da come suonano, e qualche volta sbaglia.

| nomi | che cosa sono |
|---|---|
| **KICK**, **SNAR**, **HIHT**, **CYMB**, **TOM** | la batteria: cassa, rullante, charleston, piatto, tom |
| **BASS** | il basso |
| **PIAN**, **EPIA**, **HRPS**, **ORGA** | pianoforte, piano elettrico, clavicembalo, organo |
| **GUIT**, **BANJ**, **PIZZ** | chitarra, banjo, archi pizzicati |
| **VIOL**, **CELL**, **PAD** | violino, violoncello, archi lenti |
| **TRUM**, **HORN**, **BRAS**, **SAXO** | tromba, corno, ottoni, sassofono |
| **FLUT**, **WHIS**, **OBOE**, **CLAR**, **HARM** | flauto, fischio, oboe, clarinetto, armonica |
| **BELL**, **GONG**, **XYLO**, **MARI**, **VIBR** | campana, gong, xilofono, marimba, vibrafono |
| **LEAD**, **SYNC**, **CHRD**, **WIND** | sintetizzatore, sintetizzatore tagliente, accordo, vento |

**I nomi si possono correggere.** Gli strumenti dei brani che ascolti coi nomi accesi vanno nel file `instruments.txt`, nella radice della scheda, uno per riga:

```text
3F0A12C9 09A1-8141 PIAN?
```

Il primo gruppo è il file `.sid`, il secondo il suono, poi c'è il nome; il punto interrogativo dice che è indovinato. Scrivi il nome giusto, quattro lettere al massimo, e togli il punto interrogativo: da lì in poi vale il tuo, anche per i suoni simili degli altri file (non per i bassi). Con un asterisco al posto del primo gruppo vale in tutti i brani, bassi compresi, ma solo per quel suono preciso. Gli strumenti nuovi si scrivono quando cambi file, quando esci dal lettore o quando apri il menu; le correzioni si leggono quando parte un file, o quando chiudi il menu.

**Se sai quali strumenti ha un brano**, scrivi una riga per ogni SID, con la chiocciola davanti al suo numero:

```text
3F0A12C9 @4 TRUM
3F0A12C9 @4 1:08 WHIS
3F0A12C9 @7.3 GUIT
```

La prima dà il nome al quarto SID, la seconda glielo cambia dal minuto 1:08 in poi, la terza vale solo per la terza voce del settimo SID. Valgono per tutti i brani del file, e vincono sui nomi indovinati. Le stesse righe si possono mettere in un `instruments.txt` accanto ai `.sid`, nella loro cartella: il lettore lo legge quando parte un file, dalla scheda, dalle chiavette e dal NAS. Se una riga è in tutti e due i file, vale quella nella radice della scheda.

### La playlist

In un elenco di file `.sid` **F4** mette nella playlist il file sotto il cursore, o lo toglie. **SID Player** > **Play list...** la mostra: INVIO suona da quel file in poi, e dopo l'ultimo si ricomincia dal primo. Si mette in ordine come i [preferiti](#i-preferiti), tiene fino a 500 file ed è nel file `playlist.txt` nella radice della scheda.

**Quanto dura un brano**: lo dice il file `.sid`, se è un file di versione 5, con le durate; se no il file `Songlengths.md5` dell'High Voltage SID Collection, se è nella cartella `DOCUMENTS` della raccolta o accanto ai `.sid`. Se manca, vale **Default tune length**, di fabbrica 3 minuti.

---

## La Radio SID

**Machine** > **Switch** > **Radio SID** trasforma il Raspberry in una radio della musica del SID. Vuole la rete accesa ([La rete](#la-rete)). Resta così anche alle accensioni dopo; si torna al C64 dallo **Switch**.

### I tasti della radio

Le stazioni sono di due tipi, e alcuni tasti cambiano: le **stazioni MP3** mandano musica già pronta, le **stazioni SID** mandano file `.sid` che suona il SID del Raspberry.

| tasti | sulle stazioni MP3 | sulle stazioni SID |
|---|---|---|
| **sinistra** e **destra** | la stazione prima e dopo | lo stesso |
| **su** e **giù**, o **ALT + +** e **ALT + −** | il volume | lo stesso |
| **P** | pausa, e di nuovo per riprendere | lo stesso |
| **M** | silenzio | lo stesso |
| **R** | una stazione a caso | lo stesso |
| **S**, **L** o **ALT + S** | l'elenco delle stazioni | lo stesso |
| **ALT + C** | l'elenco delle capitali, per la temperatura | lo stesso |
| **1** e **2** | spengono e riaccendono il canale sinistro e il destro | spengono e riaccendono le prime due voci |
| da **3** a **9**, **0**, **−** e **+** | non vanno | spengono e riaccendono le altre voci: tre per ogni SID, fino al quarto |
| **ALT + 1**...**ALT + 9**, **ALT + 0** (il decimo) | non vanno | spengono e riaccendono un SID |
| **E** | non va: **ENGINE: SID STATIONS ONLY** | passa fra reSID e reSIDfp; nel C64 Ultimate c'è anche l'UltiSID |
| **B** | non va: **REVERB: SID STATIONS ONLY** | il riverbero, come nel SID Player |
| **V** e **N** | mostrano e nascondono le barre e le scritte in alto | lo stesso; **T** fa lo stesso col tempo del brano |
| **I** | non va: **SID STATIONS ONLY** | [i nomi degli strumenti](#i-nomi-degli-strumenti) |
| **A** | mette in pausa e mostra tutti i tasti; **A** o **ESC** tornano alla musica | lo stesso |

Qui **ALT + sinistra**, **ALT + destra**, **,** e **.** dicono **NOT IN THE RADIO**; **Z**, **X**, **C**, **H** e **Q** non fanno niente.

Col joystick: destra e sinistra cambiano stazione, su e giù il volume, Fire mette in pausa.

### Le stazioni

BMC64-NG ne ha già 24:

- **cinque radio del SID**: The SID Station, DeepSID Infinity Radio, SLAY Radio, Nectarine Demoscene Radio, SceneSat Radio;
- **cinque che suonano anche la musica di Amiga e console**: CVGM.net, CGM UK DemoScene Radio, ModFM, Kaaosradio Chiptune, Radio PARALAX;
- **quattordici dell'High Voltage SID Collection**: i giochi, le demo e dodici compositori (Rob Hubbard, Martin Galway, Ben Daglish, David Whittaker, Chris Huelsbeck, Tim Follin, Jeroen Tel, Matt Gray, Jonathan Dunn, Reyn Ouwehand, Laxity, JCH).

DeepSID e quelle dell'HVSC sono stazioni SID: scelgono un brano a caso della raccolta. Le altre nove sono MP3: la radio aspetta sei secondi di musica prima di partire, così regge i momenti in cui la rete rallenta.

**Le tue stazioni** si scrivono in `radio-sid.txt`, nella radice della scheda, una per riga, fino a **64**:

```text
Nome della stazione|http://indirizzo/della/radio
Moon|HVSC:/MUSICIANS/M/Moon/
```

Dopo un'altra barra verticale si può mettere un indirizzo di riserva. Vanno le stazioni MP3 in HTTP, non quelle in HTTPS o in AAC. La seconda forma suona una cartella dell'HVSC. Le tue vengono dopo le altre: con una sola, l'ultima è **STATION 25 OF 25**.

### Lo schermo

In alto la stazione e il titolo, poi la data, l'ora e il formato: **MP3** con la qualità in kbit al secondo, per esempio **MP3 256K**, oppure lo standard del C64, per esempio **PAL 50Hz**. Le stazioni MP3 mostrano sei bande di frequenza per canale (100, 250, 630, 1.600, 5.000 e 20.000 Hz), quelle SID le voci del chip e il tempo del brano. In basso la temperatura della tua città, se l'hai scelta con **Weather city** ([L'ora e il meteo](#lora-e-il-meteo)).

---

## Joystick, mouse e tastiere

### I joystick e i gamepad

Nel menu **Joyports** si dice che cosa c'è su **Port 1** e su **Port 2**. **ALT + J** scambia le due porte. Il VIC-20 ha solo **Port 1**; il PET non ne ha, e i suoi joystick si collegano alla porta utente.

| scelta | che cosa c'è sulla porta | macchine |
|---|---|---|
| **USB Gamepad 1**...**4** | un gamepad USB | tutte |
| **GPIO Bank 1** e **2** | un joystick collegato ai pin del Raspberry. Il tipo di collegamento si sceglie nella cartella **GPIO** del menu principale, voce **Config** | tutte |
| **CURS + SPACE**, **CURS + LCTRL** | le frecce della tastiera; il fuoco è SPAZIO o CTRL di sinistra (C= sulla tastiera del C64). La tastiera del C64 ha due soli tasti cursore: su è SHIFT + CRSR giù, sinistra è SHIFT + CRSR destra | tutte |
| **NUMPAD 64825** | il tastierino: 8 su, 2 giù, 4 sinistra, 6 destra, 5 fuoco | tutte |
| **NUMPAD 17930** | il tastierino: 9 su, 3 giù, 7 sinistra, 1 destra, 0 fuoco. È la disposizione della porta 1 della Keyrah | tutte |
| **Custom Keyset 1** e **2** | i tasti che scegli tu, con **Configure Keyset 1...** e **2...**, nello stesso menu; **PotX** e **PotY** sono il secondo e il terzo pulsante (non in Plus4Emu né sul MEGA65) | tutte |
| **USB Mouse**, **USB Mouse (MicroMys)** | un mouse, non un joystick: [Il mouse e lo spinner](#il-mouse-e-lo-spinner) | tutte, tranne il C64 DTV, il PET e Plus4Emu; solo su **Port 1** e **Port 2** |
| **USB Spinner (Paddle)** | la rotella come paddle, non un joystick | C64, C128, VIC-20 e MEGA65 |

**I pulsanti di un gamepad**: **Configure USB Gamepad 1...** (e 2, 3, 4).

- **Mapping Mode** su **Automatic** usa il profilo giusto per i pad conosciuti (Xbox 360, M30, Nintendo Switch Pro) e uno generico per gli altri. Vanno anche i pad XInput di altre marche e i ricevitori che si presentano come un Nintendo Switch Pro.
- Su **Custom** decidi tu: **Assignments by Button...** dà una funzione a un pulsante, **Assignments by Function...** un pulsante a una funzione, **Clear a Button...** la toglie. **Reset to Default Bindings** torna ad **Automatic**.
- Oltre al joystick, un pulsante può aprire il menu, montare dischetti e cartucce (sul MEGA65 solo le cartucce), fare una fotografia, aprire **Machine Switch OSD** o **SID Player OSD**, riavviare o spegnere.
- **POT X** e **POT Y** sono il secondo e il terzo pulsante dei joystick che li hanno. I numeri che il gioco legge a riposo e col pulsante premuto si regolano con **POT X Up Value** e **POT X Down Value**, e con le due voci uguali di POT Y: di fabbrica 255 e 0. **Hat+POTX/Y Paddles** usa le levette analogiche come paddle.

Le scelte si salvano con **Save settings**.

L'**8BitDo SN30 Pro** Bluetooth va con l'**8BitDo USB Wireless Adapter 2**, con tutti i suoi pulsanti. Il ricevitore dell'**8BitDo M30 2.4G** può presentarsi come un pad Switch, coi pulsanti sbagliati: tieni premuti Home e la croce in giù per 5 secondi, finché i LED lampeggiano.

**Autofire** fa sparare la porta da sola finché tieni il fuoco: **Slow**, circa 7 colpi al secondo, o **Fast**, circa 14. Non c'è sul PET, su Plus4Emu e sul MEGA65.

**Joystick sulla porta utente** (C64, C64 DTV, C128, VIC-20, PET e Plus/4 col VICE): **Userport Joystick Adapter**, con **Enable** e **Adapter Type**. I tipi che la macchina non può avere sono grigi. L'adattatore **V8** ne porta otto, per i programmi scritti per lui: **Port 3** e **Port 4** sono i primi due, gli altri sei stanno nella cartella **V8 Ports 5-10**.

### La tastiera sullo schermo

Con un gamepad e senza tastiera si scrive lo stesso, con la tastiera del Commodore disegnata sullo schermo. C'è su tutte le macchine tranne il PET.

1. **Joyports** > **Configure USB Gamepad 1...** > **Mapping Mode** su **Custom**, poi **Assignments by Button...**: scegli un pulsante e dagli **Virtual Keyboard**. Salva con **Save settings**.
2. A macchina che gira quel pulsante apre la tastiera, e di nuovo la chiude.
3. La croce o la levetta spostano il cursore sui tasti, il **fuoco** preme quello scelto. SHIFT, C= e CTRL restano giù finché non li premi di nuovo, così si fanno le combinazioni.

Mentre la tastiera è aperta il joystick muove lei, non il gioco. **Prefs** > **Keyboard Transparency %** la rende più o meno trasparente.

### Il mouse e lo spinner

Metti **Port 1** o **Port 2** su **USB Mouse**. Nel menu **Mouse**, **Type** dice quale mouse vede il programma (1351 di fabbrica, 1350 (Joystick), NEOS, Amiga, Atari CX-22, Atari ST, SmartMouse, MicroMys) e **Sensitivity (%)** quanto si muove. Il MEGA65 ha tutti i tipi tranne lo SmartMouse, e uno in più: [Il mouse del MEGA65](#il-mouse-del-mega65). **USB Mouse (MicroMys)** aggiunge il tasto centrale e la rotella.

**USB Spinner (Paddle)** usa come paddle la rotella di un mouse USB o uno spinner: un tasto qualunque è il tasto della paddle. **Spinner Sensitivity** va da 25% a 400%. Il mouse e lo spinner non stanno insieme.

**Il pannello TAITO EGRET II mini** ha tutti e due: con **USB Spinner (Paddle)** si gioca con lo spinner, con **USB Mouse** con la trackball. Per i giochi fatti per una trackball metti **Type** su **Atari CX-22**. I due pulsanti grandi sono il fuoco.

### La tastiera del PC

Nel menu **Keyboard**, **Mapping** decide come i tasti del PC diventano quelli del Commodore:

| scelta | che cosa fa | macchine |
|---|---|---|
| **Positional** | ogni tasto vale quello che sta nello stesso posto sul Commodore | tutte |
| **Symbolic** | ogni tasto dà il segno che c'è scritto sopra. La voce **Layout** dice di che paese è la tastiera: **US**, **Italiana**, **British**, **Deutsch** o **Espanol** | tutte |
| **Maxi Positional** | la disposizione dei tasti del C64. Il tasto C= è **SUPER**, il CTRL è il CTRL di sinistra | tutte. Sul PET la voce porta il nome del modello, per esempio **PET 8032 (C64 Keys)** |
| **Custom** | la tua mappa | tutte, tranne Plus4Emu |
| **PETSCIIBOARD** | la tastiera PETSCIIBOARD: ogni tasto dà quello che c'è scritto sopra. Il tasto C= è il CTRL di sinistra, il CTRL è il CTRL di destra o ALT | C64, C64 DTV e MEGA65 |
| **Keyrah V3** | la tastiera del C64 con quell'adattatore | C64, C64 DTV e MEGA65 |
| **Tynemouth** | la tastiera del C64 o del C128 con quell'adattatore | C64, C64 DTV, C128, VIC-20, Plus/4 col VICE e MEGA65 |

Dove è scritto C64 vale anche per il C64 Ultimate.

**Mapping Editor...** fa la tua mappa, con **Mapping** su **Custom**: sulla riga di un tasto del Commodore premi INVIO e poi il tasto del PC. SHIFT + INVIO ne aggiunge un altro; BACKSPACE o CANC toglie quello che si vede, con lo SHIFT tutti. Si assegna un tasto alla volta: SHIFT, CTRL e ALT valgono da soli, le combinazioni come CTRL + A no. **Save & Apply** la salva nel file `user_pos.vkm` della cartella della macchina, **Restore Defaults...** torna come la **Positional**. La mappa è una per cartella: quella di `C64` vale per il C64 Standard, per il Cycle Exact e con la SuperCPU; il C64 DTV, il C128 e le altre macchine hanno la loro. Il MEGA65 usa quella del C64 finché non ne salvi una sua, che va in `MEGA65`.

I tasti che sul PC non esistono, di fabbrica:

| tasto del Commodore | tasto del PC |
|---|---|
| **C=** | CTRL di sinistra (SUPER con la **Maxi Positional**) |
| **CTRL** | TAB (CTRL di sinistra con la **Maxi Positional**) |
| **RESTORE** | STAMP o PAG SU; sul Plus/4 e sul PET, come su quelli veri, non c'è |
| **RUN/STOP** | ESC |
| **SHIFT LOCK** | CAPS LOCK; con la **Maxi Positional** e la **Tynemouth** non fa niente su C64, SuperCPU 64, C64 DTV, VIC-20 e Plus/4 |
| **£** | il tasto < > accanto allo SHIFT sinistro, con la **Positional** |

La riga **Restore key** del menu **Keyboard** dice quali tasti fanno RESTORE. **Caps Lock LED** sceglie la spia del Caps Lock: segue lo SHIFT LOCK, sempre accesa o sempre spenta.

**Sul PET** la mappa segue la tastiera del modello, grafica o business, e **Positional** e **Symbolic** sono la stessa. I segni che il PET non ha danno quello che danno sul C64.

**I tasti che il Commodore non ha**, come le lettere accentate, danno i segni che a quella tastiera mancano:

| Layout | tasto | da solo | con lo SHIFT |
|---|---|---|---|
| **Italiana** | **è** | `[` | `]` |
| **Italiana** | **ò** | `@` | `:` |
| **Italiana** | **à** | `#` | `"` |
| **Italiana** | **ù** | la freccia a sinistra | il pi greco |
| **Italiana** | **ì** | la freccia in su | la freccia in su |
| **British** | l'accento grave, accanto all'1 | la freccia a sinistra | il pi greco |
| **British** | **#** | `#` | il pi greco |
| **British** | la barra rovesciata | la sterlina | un carattere grafico |
| **Deutsch** | **ü** | `[` | `]` |
| **Deutsch** | **ö** | `@` | `:` |
| **Deutsch** | **ä** | la sterlina | `"` |
| **Deutsch** | **´** | `'` | la freccia a sinistra |
| **Deutsch** | **^** | la freccia in su | il pi greco |
| **Espanol** | **ñ** | `:` | `[` |
| **Espanol** | **´** | `;` | `]` |
| **Espanol** | l'accento grave, accanto alla P | `@` | la freccia in su |
| **Espanol** | **¡** | `-` | un carattere grafico |
| **Espanol** | **ç** | la sterlina | un carattere grafico |
| **Espanol** | **º** | la freccia a sinistra | il pi greco |

Il PET non ha la sterlina: al suo posto c'è la barra rovesciata. Con la tastiera business non ha nemmeno il pi greco, e con la **British** la freccia a sinistra è SHIFT + **−**. Sul Plus/4 dove c'è scritto la freccia a sinistra c'è **ESC**, e dove c'è scritto il pi greco c'è la freccia a sinistra.

### La tastiera vera del C64

**Keyrah V2**: il suo selettore ha tre posizioni. Mettilo **in basso** (*down* nel manuale della Keyrah), quella per gli emulatori: la spia collegata alla Keyrah si accende. Poi metti **Mapping** su **Positional**. Vanno tutti i tasti, e sul Plus/4 ognuno dà quello che c'è scritto sopra. Con il selettore in basso le due porte joystick della Keyrah sono:

| porta della Keyrah | scelta in **Joyports** |
|---|---|
| 1 | **NUMPAD 17930** |
| 2 | **NUMPAD 64825** |

**Keyrah V3**: metti **Mapping** su **Keyrah V3**. Serve il firmware **260918 o più recente**: col precedente la tastiera non si vede affatto, e nessun tasto risponde. Il firmware è gratuito sul sito di Individual Computers, alla pagina [Keyrah V3](https://wiki.icomp.de/wiki/Keyrah_V3): tieni premuto il pulsante della Keyrah, collegala al PC e copia `KeyrahV3.uf2` sul disco che compare.

**Tynemouth** (in modalità normale): aggiungi `tynemouth=1` in `cmdline.txt`, sulla stessa riga del resto e separato da uno spazio, e metti **Mapping** su **Tynemouth**.

- I caratteri grafici con lo SHIFT (**SHIFT + @**, **SHIFT + \***, **SHIFT + +**, **SHIFT + £**) escono come sul Commodore.
- **RUN/STOP + RESTORE**: tieni giù RUN/STOP, premi RESTORE e lascia per primo RUN/STOP.
- **40/80 DISPLAY** sul C128 è il tasto a scatto vero.
- I tasti rapidi **CTRL + F1**...**CTRL + F8** si fanno col suo CTRL; arrivano alla macchina quelli lasciati liberi.
- **Sul MEGA65** i tasti **ESC**, **TAB**, **CAPS LOCK** e **NO SCROLL** della tastiera del C128 sono quelli del MEGA65. L'adattatore manda lo stesso codice per **ESC** e per la freccia a sinistra: da solo è **ESC**, con lo SHIFT è la freccia.

### I tasti rapidi

La tastiera del C64 non ha ALT né il tasto di accensione. Per questo il menu **Keyboard** ha 24 tasti rapidi, da **C= + F1 Hotkey** a **C= + F12 Hotkey** e da **CTRL + F1 Hotkey** a **CTRL + F12 Hotkey**. A ognuno puoi dare una funzione: il menu, il warp, montare un dischetto o una cartuccia, lo **Switch**, le macchine preferite, il SID Player, la condivisione della scheda, il riavvio, lo spegnimento e altre.

- Di fabbrica **C= + F7** e **CTRL + F7** aprono il menu, gli altri sono liberi e arrivano alla macchina.
- Sulla tastiera del C64 i tasti pari si fanno con lo SHIFT: **CTRL + SHIFT + F1** vale **CTRL + F2**. Meglio CTRL di C=: C= e SHIFT insieme cambiano il set di caratteri.
- Il reset da un tasto rapido, o da un pulsante del gamepad, chiede conferma: la domanda si toglie con **Prefs** > **Confirm Reset from Emulator**.
- **SID OSD** apre un riquadro con le impostazioni del SID mentre la musica suona.
- Si salvano con **Save settings**.

---

## La rete

### Accendere la rete

Nel menu **Network**, **Network Device** sceglie **Off**, **Ethernet** o **WiFi**.

**Il WiFi**, nella cartella **WiFi Settings**:

1. **WiFi SSID** cerca le reti e le elenca col segnale: scegli la tua. Se la tua non è nell'elenco (per esempio sei lontano dal router), scegli **Type the network name...** e scrivi il suo nome.
2. **WiFi Security**: **WPA-PSK** se la rete ha una password, **None** se è aperta.
3. **WiFi Country Code** è il paese dove sei: premi **INVIO** e scrivi le due lettere, per esempio `IT`.
4. **Enter Password & Reboot** apre l'ultima finestra. Se la rete ha una password scrivila nel campo **WiFi PSK**: mentre la scrivi si vede in chiaro. Se è aperta **lascia il campo vuoto**.
5. **Save & Reboot**: il Raspberry riparte collegato. Da lì le password si vedono con gli asterischi.

**Se manca un file del chip WiFi**, la finestra dice quale. Prendilo dalla cartella `firmware` dell'archivio intero, copialo nella cartella `firmware` che sta nella radice della scheda e riavvia il Raspberry.

**L'indirizzo**: **IP Address Mode (reboot)** su **DHCP**, di fabbrica, lo prende dal router; su **Static** lo scrivi tu in **Static IP**, **Netmask**, **Gateway** e **DNS**.

**Il nome in rete** dice il modello. BMC64-NG dà lo stesso nome al router, a Windows e alla finestra della condivisione:

| modello | nome |
|---|---|
| Pi 3 B | `BMC64-NG-3` |
| Pi 3 B+ | `BMC64-NG-3P` |
| Pi 3 A+ | `BMC64-NG-3A` |
| Pi 4 B | `BMC64-NG-4` |
| Pi 400 | `BMC64-NG-400` |
| Pi 5 | `BMC64-NG-5` |
| Pi 500 | `BMC64-NG-500` |
| Pi 500+ | `BMC64-NG-500P` |

### L'ora e il meteo

L'ora arriva dalla rete. In Italia: **Timezone (reboot)** su **UTC+01:00** e **Daylight Saving (reboot)** su **Auto (EU)**. Nella cartella **NTP**, **Enable NTP** è acceso di fabbrica, **Server 1** e **Server 2** sono i server a cui la chiede, **Sync interval** ogni quanto, e **Sync now** la chiede subito.

**Network** > **Weather** > **Weather city**: scrivi la tua città e premi INVIO, o sceglila da **Weather city list...**, con le 194 capitali del mondo. Nella Radio SID la stessa lista si apre con **ALT + C**.

- La temperatura, in gradi Celsius, compare nel menu a destra dell'ora, per esempio **4.3C**. È chiesta ogni minuto.
- C'è su tutte le macchine, compresi il SID Player e la Radio SID. La città si salva da sola e si scrive una volta per macchina; il SID Player e la Radio SID ne hanno una in comune.
- Senza la rete, o se la città non si trova, la temperatura non compare. La Radio SID in quel caso scrive **CITY NOT FOUND**.
- Se ci sono più città con lo stesso nome, aggiungi la regione o il paese dopo una virgola: *Sant'Angelo, Campania*.

### La scheda dal PC

**SD Card Sharing...**, nel menu principale, apre la microSD agli altri computer della rete senza toglierla dal Raspberry. Mentre la finestra è aperta l'emulazione è ferma. **Chiudendola la condivisione finisce**: tienila aperta finché la copia non è terminata, e se una copia si ferma, rifalla. Possono volerci fino a 20 secondi prima che sia pronta.

La finestra mostra l'indirizzo, l'utente e la password. Al posto di `192.168.1.50` scrivi l'indirizzo che vedi lì:

| da dove | che cosa scrivere | che cosa chiede | che cosa vedi |
|---|---|---|---|
| **Windows**, Esplora file | `\\BMC64-NG-400` (il nome del tuo modello) o `\\192.168.1.50` | utente e password | la cartella **sdcard**, e **usb1**, **usb2** e **usb3** per le chiavette |
| **Linux**, gestore dei file | `smb://192.168.1.50/sdcard/` | utente e password | il contenuto della microSD |
| **un programma FTP** (FileZilla, WinSCP) | `ftp://192.168.1.50` | utente e password | il contenuto della microSD, e le chiavette nelle cartelle **USB1**, **USB2** e **USB3** |
| **il browser**, anche dal telefono | `http://192.168.1.50` | solo la password | la pagina di BMC64-NG |

L'utente è **bmc64** e la password di fabbrica è **bmc64**: valgono per tutti i modi di collegarsi. La password si cambia con **Network** > **Sharing Password**: vale dalla prossima volta che apri la condivisione, è una per macchina e resta con **Save settings**.

Le chiavette USB inserite nel Raspberry sono condivise come la scheda. I file che la macchina sta usando, per esempio un dischetto montato, non si cancellano e non si sovrascrivono. Windows mostra il Raspberry anche nella cartella **Rete**.

Da un terminale Linux si crea la cartella dove agganciare la scheda, e poi la si aggancia. Se hai cambiato la password, scrivi la tua:

```text
sudo mkdir -p /mnt/bmc64
sudo mount -t cifs //192.168.1.50/sdcard /mnt/bmc64 \
     -o username=bmc64,password=bmc64,vers=3.0
```

**La pagina nel browser** ha due parti:

- **Dashboard**: il modello, la temperatura del chip del Raspberry, lo spazio libero, e i pulsanti per il reset, il riavvio e lo spegnimento. **Disable Web UI** spegne la pagina; torna quando riapri **SD Card Sharing...**
- **Files**: scarica, carica, rinomina e cancella i file della scheda e delle chiavette, monta i dischetti, fa partire un programma (non sul MEGA65) e, sulle macchine C64, scrive un programma BASIC. I file di avvio, i kernel e quelli con le password da qui non si toccano: per aggiornare BMC64-NG usa Windows, Linux o l'FTP.

L'FTP e il browser non sono cifrati: usali solo in casa.

### Il NAS

Nella cartella **NAS** del menu principale:

1. **NAS IP Address**, **NAS User Name** e **NAS Password**. Senza utente e password si entra come ospite.
2. **NAS Path**: la condivisione e la cartella da cui partire, per esempio `giochi\C64`. Ogni macchina ha la sua: cambiarla sul C64 Ultimate, per esempio, non tocca quella del C64.
3. **Test NAS Connection**, poi **Save settings**.

Da lì, nella scelta del volume compare **NAS**, e i file si usano come quelli della scheda. Un file più grande di 32 MB dal NAS non si apre: copialo sulla scheda. Quello che un gioco salva torna sul NAS quando la spia del drive si spegne; se in quel momento il NAS non risponde, il dischetto si salva sulla scheda, nella cartella `NAS-NON-SALVATI`, e un avviso lo dice. **SMB Protocol** su **Auto** va bene quasi sempre; SMB1 non c'è. Con **SD Card Sharing** aperta il NAS si scollega, e poi si ricollega da solo.

### I volumi di Internet

Nella scelta del volume ci sono anche degli archivi di Internet, in sola lettura: si sfogliano come cartelle, e un file si scarica quando lo apri, fino a 32 MB. Per tenerti un file o una cartella prendili con **CTRL + C** e incollali sulla scheda, su una chiavetta o sul NAS con **CTRL + V**, fino a 500 file per cartella. Quali volumi vedi dipende dalla macchina:

| volume | che cosa c'è | macchine |
|---|---|---|
| **Edicola8bit** | le cassette e i dischetti delle riviste da edicola, per C64, VIC-20, C16 e Plus/4 | tutte, e il SID Player |
| **Zimmers** | l'archivio dei programmi Commodore | tutte |
| **Pouet** | le produzioni della demoscene | tutte |
| **scene.org** | l'archivio dei file della demoscene | tutte |
| **CSDB** | le uscite del C64 dal sito CSDb | C64, C64 DTV, C128 e il SID Player |
| **HVSC** | tutta l'High Voltage SID Collection, più di 60.000 brani | C64 e il SID Player |
| **Modland** | i SID dell'archivio Modland | C64 e il SID Player |
| **Archive.org** | una raccolta di giochi del C64 | C64 |
| **C64.COM** | i giochi e le demo del sito C64.COM | C64 |
| **Plus4World** | i programmi del C16 e del Plus/4 | Plus/4 col VICE, anche come C16, C232 e V364, e Plus4Emu |

**Tutte** vuol dire C64, C64 DTV, C128, VIC-20, Plus/4, Plus4Emu, PET e MEGA65; dove è scritto C64 vale anche il C64 Ultimate, e per **CSDB**, **Archive.org** e **C64.COM** anche la SuperCPU. Nei siti che tengono più computer la prima cartella è quella della macchina accesa. Le cartelle portano i nomi del sito: su Zimmers, per esempio, quella del MEGA65 è `C65-MEGA65`.

- **Cercare**: in fondo all'elenco c'è **Search...** col nome del sito. I risultati vanno in una cartella **Results**. Su CSDB, Pouet, C64.COM e Plus4World la riga **Category** tiene tutto (**All**), solo le demo (**Demos**), solo i giochi (**Games**) o il resto (**Other**).
- **La prima volta** che entri in un volume può volerci qualche secondo: BMC64-NG scarica l'elenco.
- **Quando un sito è lento** il riquadro conta i secondi, e **ESC** smette di aspettare. Dopo 45 secondi smette da solo.
- **Un sito che non risponde** lo dice: riprova più tardi.
- **HVSC** e **Pouet** vogliono l'ora giusta, che arriva dalla rete: tieni acceso **Enable NTP**.

**CSDB** chiede un indirizzo e-mail, come vogliono le regole del sito. Lo scrivi la prima volta, resta nel file `csdb.txt` della tua scheda e va a CSDb con ogni domanda; si cambia in **Network** > **CSDb E-mail**.

- Le uscite che non sono per il C64 normale hanno un'etichetta: `[C128]`, `[SCPU]`, `[REU]`, `[EF]` (EasyFlash), `[IDE64]` e `[DTV]`. La stessa parola aggiunta alla ricerca tiene solo quelle: `stunt car racer reu` con **Category** su **Games** dà i giochi con quel nome e l'etichetta `[REU]`.
- CSDb manda al più 200 risultati per domanda. BMC64-NG ne fa altre, con qualche pausa, per arrivare a quelli dopo. Se non bastano l'avviso dice quanti ne ha visti, per esempio **in the first 605: add more letters**: scrivi qualche lettera in più del nome.
- Nel C64 (Cycle Exact e Standard) dentro un'uscita ci sono anche i suoi SID, presi dall'HVSC; nella SuperCPU, nel C64 DTV e nel C128 no.

**Avvertenza.** Questi archivi sono pubblici e gestiti da altri. Ci trovi programmi liberi o di pubblico dominio, produzioni della demoscene, che restano dei loro autori, e anche programmi commerciali ancora coperti da copyright. BMC64-NG non li ospita e non ne risponde: che cosa aprire è una scelta, e una responsabilità, di chi lo usa.

### Il modem e il WiC64

**Il modem** collega i programmi per le BBS, come CCGMS, attraverso la rete del Raspberry. Si comporta come quello della Ultimate II+.

| macchina | dov'è | come si accende |
|---|---|---|
| C64 e C128 | sulla porta delle cartucce, a `$DE00`; l'indirizzo si cambia con **Modem Address** | **Network** > **Modem (SwiftLink)** |
| Plus/4 col VICE | dentro la macchina, a `$FD00` | è sempre pronto; il C16 e il C232 non ce l'hanno |
| Plus4Emu | dentro la macchina, a `$FD00` | è pronto quando **Network Device** non è su **Off**; con meno di 64 KB di memoria non c'è |
| VIC-20 | sulla porta utente | **Network** > **Modem (Userport)**, con la velocità del programma in **Modem Baud** |

Si chiama con `ATDT` e l'indirizzo, per esempio `ATDT bbs.retrocampus.com:6510`. Le chiamate in arrivo sono sulla porta 3000: `ATA` risponde, e con `ATS0=1` il modem risponde da solo.

**Il WiC64** (C64) è il modulo WiFi per la porta utente: **Network** > **WiC64** > **Enabled**, poi **Save & Apply**; con **Apply** vale fino allo spegnimento. **Default server**, **Time zone** e **Remote timeout (s)** sono le sue impostazioni; **Network reporting** dice che rete vedono i programmi, quella vera (**Actual adapter**) o una finta (**Emulated SSID/RSSI**). Col WiC64 vanno anche i giochi in rete di C64 Game Server ([github.com/mfidder2026/Commodore64_Gameserver](https://github.com/mfidder2026/Commodore64_Gameserver)): il server gira su un PC di casa, e nel gioco scrivi il tuo nome e l'indirizzo di quel PC.

**Che cosa non sta insieme**, come sulle macchine vere, dove una porta tiene una cosa sola:

| macchina | non insieme | che cosa succede |
|---|---|---|
| C64 e C128 | il modem e una EasyFlash, che usano gli stessi indirizzi | lascia spento il modem |
| C64 | il WiC64 e l'adattatore dei joystick sulla porta utente | il WiC64 non si accende, e compare **Userport already in use**: spegni prima l'adattatore |
| VIC-20 | il modem e l'adattatore dei joystick sulla porta utente | accendendo uno si spegne l'altro |

---

## Il C64 Ultimate

Il **C64 Ultimate** è una macchina a sé: un C64 Cycle Exact con dentro quello che il C64 Ultimate ha in più, cioè la CPU fino a 64 MHz (e 77, la velocità del Commodore 77), la REU, due **UltiSID**, il campionatore **Ultimate Audio** e la **Command Interface**, con cui i programmi leggono i file e usano la rete. Fa girare i giochi e le demo scritti per lui. C'è sul Pi 4 e sul Pi 5.

Si accende da **Machine** > **Switch** > **C64 Ultimate**. La cartella compare se sulla scheda c'è il suo kernel: `kernel8.img.c64u` per il Pi 4, `kernel_2712.img.c64u` per il Pi 5.

- **Le impostazioni sono sue**: stanno in `settings-c64u.txt` e `vicerc-c64u`, nella radice della scheda, e non si mescolano con quelle del C64.
- **La sua cartella è `C64U`**: ci stanno i preferiti. Le istantanee sono in `snapshots`, anche loro in una cartella `C64U`. Le ROM, le mappe della tastiera e le tavolozze le cerca lì e poi in `C64`: se il tuo C64 funziona, funziona anche lui.
- **L'Autostart e le liste dei dischi** cominciano dalla cartella del volume **SD**, che di fabbrica è `C64U/SD`.
- **I programmi `.prg`** vanno dritti in memoria, come sul C64 Ultimate vero: partono subito, e il dischetto che hai messo nel drive resta quello. Lo decide **PRG loading**, che qui è su **Direct to RAM**.

### Le sue impostazioni

Quello che il C64 Ultimate ha in più sta nel menu **C64 Ultimate Settings**, coi nomi e nell'ordine del C64 Ultimate vero. Vale subito, e **Save settings** lo conserva.

| cartella o voce | che cosa regola |
|---|---|
| **Video Configuration** | **System Mode** (PAL o NTSC) e **Palette Definition** (i colori) |
| **Audio Mixer** | i volumi e i lati degli UltiSID, del campionatore e dei rumori del drive e del nastro |
| **ROMs** | il Kernal, il BASIC e i caratteri: **Load Kernal ROM...**, **Load Basic ROM...**, **Load Chargen ROM...** |
| **REU** | l'espansione di memoria: tipo, misura, immagine, il file da caricare all'accensione |
| **Volumes** | quali cartelle vedono i programmi con la Command Interface |
| **Turbo Settings** | la velocità della CPU |
| **SID Addressing** | gli indirizzi dei due UltiSID |
| **UltiSID Configuration** | il filtro, le forme d'onda e i campioni di ogni UltiSID |
| **SID Player Behavior** | come il SID Player usa gli UltiSID |
| **Network Services** | la pagina web, l'FTP e gli altri servizi di rete; di fabbrica **Disabled** |
| **Command Interface** | accesa o spenta; di fabbrica **Disabled** |
| **Command Interface Name** | come si presenta ai programmi: **C64 Ultimate**, di fabbrica, o **Ultimate 64-II**. Qualche gioco mostra le figure a tanti colori solo a chi si presenta col secondo |
| **Ultimate Audio** | il campionatore, acceso o spento; di fabbrica **Disabled** |

In fondo, **Reset from Flash** rimette le impostazioni dell'ultimo **Save settings**, senza riavviare: serve quando un programma o un `.cfg` le ha cambiate.

Di solito non devi toccare niente: molti programmi portano con sé un file `.cfg` con le impostazioni che vogliono, e il C64 Ultimate lo legge da solo. Vedi [I file .cfg](#i-file-cfg).

### Il turbo

Con **Turbo Settings** il 6510 va fino a 77 MHz. Il VIC-II, i CIA e il SID restano alla loro velocità: i programmi corrono, la musica e lo schermo no.

| **Turbo Control** | chi decide la velocità |
|---|---|
| **Off** (di fabbrica) | nessuno: la CPU va a 1 MHz, come in un C64 |
| **Manual** | tu, con **CPU Speed** |
| **C64U Turbo Registers** | il programma, coi registri del C64 Ultimate |
| **TurboEnable Bit** | il programma, coi registri e col bit 0 di `$D030` |

**CPU Speed** va da 1 a 64 MHz nei 16 passi del C64 Ultimate; l'ultima scelta, **77 MHz (Commodore 77)**, è la velocità del Commodore 77 e vale quando la velocità la scegli tu: con **Manual**, e con **TurboEnable Bit** se il programma accende il turbo e basta. Un programma che sceglie da solo la velocità arriva a 64 MHz. **Badline Timing** dice se il VIC-II ferma la CPU per leggere la memoria: di fabbrica è **Enabled**, come sul C64; con **Disabled**, in **Manual**, la CPU non si ferma mai. Con **C64U Turbo Registers** e **TurboEnable Bit** decide il bit 7 di `$D031`, che dopo un reset vale 0. **SuperCPU Detect (D0BC)** fa trovare una SuperCPU ai programmi che la cercano. Con **Turbo Control** su **Off** queste tre voci sono grigie.

- **I caricamenti dai drive vanno a 1 MHz.** Finché il C64 parla coi drive la CPU rallenta da sola, e poi torna alla velocità scelta: vale per l'autostart e per un `LOAD` battuto a mano.
- **Dopo un reset** la CPU resta a 1 MHz per circa 4 secondi, come sul C64 Ultimate vero. Un programma avviato dal menu non aspetta: appena parte, quei secondi finiscono.
- **La ROM di una cartuccia si legge sempre a 1 MHz**, come sul C64 Ultimate: un gioco che gira dentro la cartuccia non corre col turbo, uno che si copia in RAM sì.
- **Il Raspberry ce la fa?** Lo dice la barra di stato: 100% è il tempo reale. I programmi più pesanti, a 64 e a 77 MHz, stanno meglio sul Pi 5.

### La memoria e il campionatore

**REU** > **RAM Expansion Unit** sceglie fra **Disabled** (di fabbrica), **Enabled** e **GeoRAM Mode**; **Size** va da 128 KB a 16 MB (il GeoRAM si ferma a 4 MB). **Ram Image (optional)** carica un file `.reu`. I tasti della REU sono quelli del C64: **ALT + E**, **ALT + SHIFT + E**, **ALT + 0** e **ALT + SHIFT + 0**. Una cartuccia che usa gli stessi indirizzi spegne la REU. **GeoRAM Mode** non convive con nessuna cartuccia: montarne una lo spegne, e accenderlo stacca la cartuccia.

INVIO su un file `.reu` in un elenco apre **Load into REU**: il file va nella REU dall'inizio, la REU si accende e la misura scelta resta, anche se il file è più piccolo. Se il file è più grande, la REU cresce da sola. Cambiare **Size** dopo non cancella quello che c'è dentro. La memoria è sempre di 16 MB: **Size** dice quanta ne vedono i registri della REU, mentre i programmi con la Command Interface e l'**Ultimate Audio** la usano tutta.

**REU Preload** su **Enabled** carica un file nella REU a ogni accensione, se **RAM Expansion Unit** è su **Enabled**: **REU Preload Image** è il file, **REU Preload Offset** il punto della REU da cui comincia. La via più corta è INVIO sul `.reu` e **Preload on Startup**, che scrive il file in **REU Preload Image**; poi si accende **REU Preload**. La barra dice com'è andata.

Col turbo acceso le copie della REU vanno molto più in fretta: fino a 8 byte per ciclo del C64, a 64 MHz.

**Ultimate Audio** è un campionatore: suona dalla memoria della REU, a 8 o 16 bit. Lo usano i giochi con la musica campionata.

### I SID

Il C64 Ultimate ha due **UltiSID**, i suoi SID. Con lo split ognuno può farne due o quattro, fino a otto SID in tutto.

**SID Addressing** dice dove li trovano i programmi:

| voce | che cosa fa |
|---|---|
| **UltiSID 1 Address**, **UltiSID 2 Address** | l'indirizzo di ogni UltiSID; di fabbrica `$D400` tutti e due, e suonano come uno solo |
| **UltiSID Range Split** | **Off**, **1/2** o **1/4**: ogni UltiSID ne fa uno, due o quattro |
| **Auto Address Mirroring** | ripete i SID negli indirizzi liberi, come sul C64; di fabbrica **Enabled** |

**UltiSID Configuration** dice come suonano. Le prime quattro voci ci sono due volte, una per ogni UltiSID:

| voce | che cosa fa |
|---|---|
| **Filter Curve** | il filtro: 8580, 6581 o uno di quelli della Ultimate-II+ |
| **Filter Resonance** | la risonanza, **Low** o **High** |
| **Combined Waveforms** | le forme d'onda combinate, del 6581 o dell'8580 |
| **Digis Level** | il volume dei campioni e delle voci parlate |
| **SID Emulation** | **UltiSID**, oppure **SID chips (VICE)** per suonare coi chip del menu **Sound** |

**Audio Mixer** ha i volumi, da **OFF** a +6 dB (**Vol Master**, e uno per ogni UltiSID e per ogni canale del campionatore), e, tranne che per **Vol Master**, il lato di ognuno, in undici posti da **Left 5** a **Right 5**. **Vol Drive 1**, **Vol Drive 2**, **Vol Tape Read** e **Vol Tape Write** sono i rumori dei drive 8 e 9 e del nastro: di fabbrica sono su **OFF**, e non si sentono.

**Il SID Player** suona con gli UltiSID i brani da uno a dieci SID. I SID che partono a sinistra e al centro sono dell'UltiSID 1, quelli a destra dell'UltiSID 2: valgono le voci di **UltiSID Configuration** e i volumi **Vol Master**, **Vol UltiSid 1** e **Vol UltiSid 2**. **E** passa da UltiSID a reSID e a reSIDfp, **F** prova uno dopo l'altro i sette filtri; uscendo dal lettore tornano quelli del menu. Sotto le barre, al posto del modello, c'è l'UltiSID che suona: **UltiSID 1** e **UltiSID 2**, scritti **Ulti 1** e **Ulti 2** nei brani a tre e quattro SID, **U1** e **U2** da cinque in su.

| **SID Player Behavior** | che cosa fa |
|---|---|
| **SID Player Autoconfig** | **Enabled** (di fabbrica): il lettore mette da solo i SID che il brano chiede. **Disabled**: il brano trova **SID Addressing** e **Audio Mixer** come li hai messi, e **F1**...**F8** non spostano i SID |
| **Allow Autoconfig uses UltiSid** | **Yes** (di fabbrica), o **No** per suonare coi chip del menu **Sound** |

### La Command Interface

È la porta con cui un programma chiede al C64 Ultimate di aprire un file, caricare la REU, cambiare i colori o parlare in rete. Metti **Command Interface** su **Enabled** se il programma la vuole; alcuni la accendono da soli.

I programmi vedono quattro volumi, che il menu **Volumes** porta dove vuoi:

| volume | di fabbrica |
|---|---|
| **SD** | la cartella `C64U/SD` della microSD |
| **USB0** | la prima chiavetta USB |
| **USB1** | la cartella `C64U/USB1` della microSD |
| **USB2** | la seconda chiavetta USB |

Ci trovano anche **Flash**, dove tengono le loro impostazioni (la cartella `C64U/FLASH` della microSD), **Temp**, per i file che servono solo mentre i programmi girano (la cartella `C64U/TEMP`, che si svuota a ogni accensione), e **NAS**, se lo hai impostato.

INVIO su un volume apre l'elenco delle cartelle della microSD, delle chiavette e del NAS: **(Use this dir)** sceglie quella dove sei. **Default volumes** rimette tutto com'era. Un gioco con la sua cartella di dati di solito si copia in `C64U/SD`; se lo fai partire da dentro la sua cartella, i suoi dati li trova dovunque sia, anche sul NAS. Dalla Command Interface i programmi possono anche montare i dischetti, caricare un `.cfg` e salvare la REU in un file.

**I giochi in rete** vogliono anche la rete accesa in **Network** > **Network Device**. Con quelli di C64 Game Server ([github.com/mfidder2026/Commodore64_Gameserver](https://github.com/mfidder2026/Commodore64_Gameserver)) si fa partire il server su un PC di casa, si avvia il dischetto del gioco e si scrivono il proprio nome e l'indirizzo di quel PC.

**Le richieste HTTP.** Un programma può chiedere una pagina a un server o mandargli dei dati con le richieste HTTP della Command Interface (il destinatario 6): i giochi le usano per le classifiche in rete. Serve la rete accesa in **Network** > **Network Device**. Gli indirizzi `https://` non si possono usare.

### I servizi di rete

**Network Services** apre il C64 Ultimate agli altri computer della rete di casa, coi servizi e la pagina web di quello vero. Di fabbrica sono spenti; vogliono la rete accesa in **Network** > **Network Device**.

| voce | porta | a che cosa serve |
|---|---|---|
| **Web Remote Control Service** | TCP 80 | la pagina web: caricare e far partire i programmi, montare i dischetti, cambiare le impostazioni; ha anche l'**API Explorer** per chi programma |
| **FTP File Service** | TCP 21 | i file dei volumi, con un programma FTP |
| **Ultimate DMA Service** | TCP 64 | i programmi per PC che mandano un `.prg` dritto in memoria |
| **Ultimate Ident Service** | UDP 64 | fa trovare il C64 Ultimate ai programmi che lo cercano in rete |

- **Network Password**: se scrivi una password, la chiedono la pagina web, l'FTP e il servizio DMA.
- **La pagina web** si apre nel browser col nome in rete del Raspberry, per esempio `http://bmc64-ng-400`, o col suo indirizzo ([Accendere la rete](#accendere-la-rete)). Il computer da cui la guardi dev'essere collegato a Internet, perché una parte della pagina viene da lì.
- **Dalla rete si vedono solo i quattro volumi** del menu **Volumes**, mai il resto della microSD. Un volume sul NAS non si vede. Se un volume è la radice della microSD, nella radice si vedono le cartelle e i file dei programmi, non i file con le password né i file di sistema.
- **Con SD Card Sharing aperto** questi servizi si fermano, e tornano quando lo chiudi.
- **Un `.cfg` li può accendere, e può cambiare o togliere la Network Password**: dopo aver usato un `.cfg` di altri guarda **Network Services**.
- **Non ci sono** il menu da Telnet né l'invio dell'immagine e del suono a un PC.

### I file .cfg

Molti giochi e demo hanno accanto un file `.cfg` con lo stesso nome: `gioco.prg` e `gioco.cfg`. Quando fai partire il programma, il C64 Ultimate legge il `.cfg`, si imposta da solo e scrive in basso **C64U SETTINGS** col nome del file. Se qualche voce non va, al posto del nome scrive quante, con **NOT SET**. Vale per i programmi, i dischetti, i nastri TAP e le cartucce CRT, dal menu, dai preferiti e dalla pagina web.

INVIO su un `.cfg` in un elenco di file apre due scelte: **Load Settings** lo applica e dice riga per riga che cosa ha fatto, **View** lo mostra.

**Anche il `.reu` si carica da solo**, quando fai partire un `.prg`: quello con lo stesso nome del programma o, se nella cartella ci sono un solo `.prg` e un solo `.reu`, quello. **Se i `.reu` sono più di uno**, come in Dragon's Lair FMV, e nessuno ha il nome del programma, si accendono da sole la REU, alla misura del più grande, e la **Command Interface**, e il gioco passa da un file all'altro senza chiederti niente.

Alcuni giochi si caricano in tre passi, dallo stesso elenco: INVIO sul `.cfg` e **Load Settings**, INVIO sul `.reu` e **Load into REU**, INVIO sul programma.

- **Le righe che qui non servono**, per esempio le luci, l'altoparlante interno o il Telnet, non fanno danni: **Load Settings** le segna con *no effect here*, sulla riga o, per una sezione intera, sul suo nome. Ogni riga sta sotto il nome della sua sezione: **Audio Mixer** sono i volumi dell'uscita audio; **Speaker Mixer**, con le stesse voci, è l'altoparlante dentro il C64 Ultimate.
- **Le righe sbagliate non fermano le altre.** Molti `.cfg` scrivono **Turbo Control** due volte, per l'Ultimate 64 e per il C64 Ultimate, e una delle due è sempre sbagliata.
- **La stampante**: la sezione **Printer Settings** la accende o la spegne (**IEC printer**) e sceglie fra testo, byte e fogli (**Output type**). È la stessa di **Printer** nel menu.
- **Le impostazioni durano fino allo spegnimento.** Un altro `.cfg` cambia solo le voci che scrive: le altre restano. **Save settings** le conserva, **Reset from Flash** le toglie.
- **Se qualcosa non torna**, `CFG-LOG.TXT` nella radice della scheda dice quale file ha letto, che cosa ha impostato e che cosa no.

### I colori

La tavolozza di fabbrica è **C64 Ultimate**, in **Video** > **Color Palette**. **Video Configuration** > **Palette Definition** ne sceglie un'altra fra i file `.vpl` della cartella `C64U`; **Off** torna a **Color Palette**. Questi colori vanno allo schermo come sono nel file: **Color Adjustments...** non li cambia.

INVIO su un file `.vpl` in un elenco apre **Apply Palette**, che vale fino al reset, e **Set as Default**, che copia il file in `C64U` e lo tiene.

Un file `.vpl` è un testo: 16 righe, una per colore, con tre numeri esadecimali (rosso, verde, blu); dopo `#` è commento. Se è guasto i colori non cambiano: **Apply Palette** mostra **Invalid palette file.**, mentre con **Palette Definition** e **Set as Default** compare **INVALID PALETTE FILE**.

### L'immagine del C64 Ultimate

Alle voci **1080p** e **720p** dello **Switch** l'immagine sta in un quadro 4:3 al centro dello schermo, 1440x1080 o 960x720 punti, e mostra 384 colonne per 270 righe in PAL e per 240 in NTSC, come il C64 Ultimate vero. **Aspect 4:3** e **Aspect 16:9** cambiano la larghezza; le righe restano queste, finché non cambi **V Border (px)**. Per tornare a questo quadro rimetti **Yes** in **Video** > **Apply scaling params at boot** e salva.

**ALT + H** passa da 50 a 60 Hz anche con un programma avviato: a 60 Hz va circa un quinto più veloce. Al primo reset il C64 prende lo standard nuovo per intero.

### Per chi programma

| indirizzo | che cosa c'è |
|---|---|
| `$D030`, bit 0 | con **TurboEnable Bit**: 1 accende il turbo |
| `$D031` | con **C64U Turbo Registers** o **TurboEnable Bit**: bit 0-3 la velocità, il valore più alto vale 64 MHz; bit 7 a 1 per non fermarsi sulle badline e sugli sprite; dopo un reset vale 0, cioè 1 MHz |
| `$D07A`, `$D07B` | con **C64U Turbo Registers** o **TurboEnable Bit**, scrivendo in `$D07A` si va a 1 MHz, in `$D07B` alla velocità di **CPU Speed**, al massimo 64 MHz senza **TurboEnable Bit** |
| `$D0BC` | con **SuperCPU Detect** acceso e una velocità sopra 1 MHz, il bit 7 è a 0, come su una SuperCPU; a 1 MHz si legge `$FF` |
| `$D036`, `$D038` | `$AB` in `$D038` e poi `$CD` in `$D036` accendono la Command Interface |
| `$D037` | `$11` porta `$D200`-`$D3FF` ai LED: le letture danno `$FF` |
| `$DF1C`-`$DF1F` | la Command Interface; `$DF1D` vale `$C9` |
| `$DF20`-`$DFFF` | **Ultimate Audio**, le voci da 0 a 6 |

Il comando `$15` (COPY_UI_PATH) dei due DOS della Command Interface dà la cartella da cui il menu ha fatto partire il programma, o quella del suo dischetto, e ci si sposta. Risponde **88,NO INFORMATION AVAILABLE** dopo un reset, e per cartucce, nastri, brani SID e programmi mandati dalla rete.

I tempi sono quelli misurati sul C64 Ultimate vero: i CIA e l'area di I/O rispondono al passo del C64, quindi un programma che legge solo i CIA non supera i 9 MHz circa.

---

## Il MEGA65

Il **MEGA65** è il computer che riprende il Commodore 65: BASIC 65, 80 colonne, CPU a 40 MHz, quattro SID. Qui gira col motore di **Xemu**, sul Pi 4 e sul Pi 5.

Si accende da **Machine** > **Switch** > **MEGA65**, con le quattro cartelle di ogni macchina: la frequenza vera è 50.080 Hz in PAL e 59.826 in NTSC ([Il quadro vero](#il-quadro-vero)). La cartella compare se sulla scheda c'è il suo kernel: `kernel8.img.mega65` per il Pi 4, `kernel_2712.img.mega65` per il Pi 5. Le sue impostazioni stanno in `settings-mega65.txt`. Sul Pi 4 B il MEGA65 esce anche in video composito, per un televisore a tubo ([Il video composito](#il-video-composito)).

La prima accensione è più lunga: il MEGA65 prepara la sua SD, riparte da solo e fa le domande di benvenuto, una volta sola.

### La ROM e i file di sistema

| file | dove va | a che cosa serve |
|---|---|---|
| `MEGA65.ROM` | in `MEGA65` o in `MEGA65/SD` | la ROM del MEGA65. È la tua `920423.bin` con questo nome; non è nell'archivio |
| i file `.M65` | in `MEGA65/SD` | il **Freeze Menu** e gli altri programmi di sistema, dalla cartella `sdcard-files` della release del tuo core |
| `HICKUP.M65` | in `MEGA65` o in `MEGA65/SD` | l'hypervisor, dalla cartella `extra` della stessa release |

Serve solo la ROM: i file `.M65` e `HICKUP.M65` sono dentro il motore, e i tuoi prendono il loro posto. Senza la tua ROM il MEGA65 parte con le **Open ROMs**, le ROM libere del progetto open-roms, che sono ancora incomplete: all'avvio compare la scritta **COULD NOT FIND ROM MEGA65.ROM** e poi partono quelle. Se `MEGA65.ROM` non è di 128 KB, in basso compare **BAD MEGA65.ROM: OPEN ROMS**. La scelta è anche in **Machine** > **ROM**: se scegli **MEGA65.ROM** e il file non c'è, compare **NO MEGA65.ROM: OPEN ROMS**.

Se la ROM è in tutti e due i posti vale quella di `MEGA65`. Se hai la scheda SD di un MEGA65 puoi copiarla com'è in `MEGA65/SD`, se ci sta tutta in `SD.IMG`.

**Machine** > **Mainboard** sceglie la scheda madre, **R6** (di fabbrica) o **R3**, quella dei primi esemplari. Cambiandola il MEGA65 riparte.

### La SD del MEGA65

La cartella `MEGA65/SD` della microSD è la SD del MEGA65: quello che ci metti, lui lo trova. Ci vanno le immagini `.D81`, i programmi e le sottocartelle, fino a otto una dentro l'altra.

- **I nomi** possono essere lunghi e con gli spazi. Il MEGA65 li mostra in maiuscolo: `Un nome lungo.d81` si scrive `UN NOME LUNGO.D81`. Il **Freeze Menu** mostra solo quelli più corti di 32 caratteri.
- **Ogni file** può arrivare a 32 MB.
- **Quello che il MEGA65 scrive resta**: nelle `.D81` i file, in `MEGA65/SD.IMG` il resto, cioè le scelte di **Configure** e i salvataggi del **Freeze Menu**. `SD.IMG` occupa 1 GB, oppure 512 o 256 MB se sulla scheda c'è poco spazio. Con meno di 384 MB liberi non nasce, e quelle scelte e quei salvataggi non restano. Per ricominciare da capo cancella `SD.IMG`.
- **Dopo che hai cambiato i file** l'accensione è più lunga, e la barra in basso dice a che punto è la copia. **MEGA65 SD FULL** vuol dire che non ci sta tutto.

### I dischetti del MEGA65

Le unità 8 e 9 sono i drive interni del MEGA65, e i dischetti si montano come sul MEGA65 vero:

- **Dal Freeze Menu**: tieni premuto **RESTORE** per un secondo, poi **0** per l'unità 8 o **1** per la 9. INVIO entra nelle cartelle, `/..` torna su, **F3** torna al programma.
- **Dal BASIC**: `MOUNT "NOME.D81"`, o `MOUNT "NOME.D81",U9`. `DIR U12` mostra la SD, `CHDIR "GIOCHI",U12` entra in una cartella, `CHDIR "..",U12` ne esce.
- **Dal menu di BMC64-NG**: **Autostart Prg/Disk...** su una `.D81` o una `.D64` fa partire il primo programma. La **freccia a destra** mostra i programmi che ha dentro, e INVIO ne sceglie uno. I programmi per il C64 partono in modo C64, da soli. I file si prendono anche dalle chiavette, dal NAS e dai [volumi di Internet](#i-volumi-di-internet).

Per questo i tasti dei drive delle altre macchine, come **ALT + 8**, qui rimandano al **Freeze Menu**.

Nella barra di stato ogni unità ha le due spie del 1581, la traccia e il nome del dischetto. La verde è accesa mentre il drive lavora; la rossa è sempre accesa, e lampeggia finché c'è un errore da leggere con `PRINT DS$`. Se cambi il numero delle unità, per esempio con `SET DISK 8 TO 12`, cambia anche nella barra.

### Un 1581 vero

Con un adattatore XUM1541 un **1581** fa da drive esterno, come il 1565 sul MEGA65 vero. Va anche un Pi1541 con una `.D81`; un 1541 o un 1571 no.

1. Nel **Freeze Menu** scegli il 1565 per il drive 1. BMC64-NG cerca il 1581 sulle unità dalla 8 alla 11.
2. Nel BASIC è l'unità 9: `DIR U9`. Nella barra di stato compare **XUM**.

**NO 1581 ON XUM** vuol dire che non l'ha trovato.

**Drives** > **Swap Drives** scambia le due unità: il 1581 diventa la 8, e i programmi che leggono solo dalla 8 lo usano come se fosse il drive interno. Se nel **Freeze Menu** non hai scelto il 1565, lo accende **Swap Drives**. L'**Autostart** di un dischetto spegne **Swap Drives**.

`HEADER "NOME",I1A,U9` sul 1581 formatta il dischetto; su una `.D81` riscrive solo la directory.

### La tastiera del MEGA65

Con la mappa di fabbrica, **Positional**:

| tasto del MEGA65 | tastiera del PC |
|---|---|
| **RUN/STOP** | **ESC** |
| **RESTORE** | **STAMP**, **PAG SU** o **PAG GIÙ** |
| **CTRL** | **TAB** |
| **MEGA** (il **C=**) | **CTRL** o **ALT** di sinistra |
| **ALT** | **AltGr** |
| **ESC** | **F9** |
| **TAB** | **F10** |
| **HELP** | **FINE** |
| **NO SCROLL** | **BLOC SCORR** |
| **F11** | **F11**; con **SHIFT** è l'**F12** del MEGA65, perché quello del PC apre il menu |
| **CAPS LOCK** | **PAUSA**; tiene la CPU a 40 MHz |
| **SHIFT LOCK** | **CAPS LOCK** |

**ALT** o **AltGr** con la lettera di una scorciatoia, per esempio **ALT + A** o **ALT + F**, esegue la scorciatoia di BMC64-NG: per **MEGA** e una lettera usa il **CTRL** di sinistra.

**Keyboard** > **Mapping** ha tutte le mappe del C64 ([La tastiera del PC](#la-tastiera-del-pc)), con **Layout** e il **Mapping Editor**. I tasti che il C64 non ha, cioè **ALT**, **ESC**, **TAB**, **HELP**, **NO SCROLL**, **CAPS LOCK** e **F11**, restano dove dice la tabella, se la mappa scelta non usa quel tasto del PC per altro. Con la **Maxi Positional** il **CAPS LOCK** del MEGA65 è sul **CAPS LOCK** del PC, e lo SHIFT LOCK non c'è. Nel **Mapping Editor** ci sono anche **F9** e **F13** del MEGA65, che di fabbrica non hanno un tasto del PC.

Va anche la tastiera vera del C64, coi suoi tasti. Con la Keyrah V3 e con la Tynemouth scegli la loro mappa ([La tastiera vera del C64](#la-tastiera-vera-del-c64)).

Nel **Freeze Menu**:

| tasto | che cosa fa |
|---|---|
| **0**, **1** | scelgono il dischetto delle unità 8 e 9 |
| **F3** | torna al programma |
| **F5** | reset |
| **F** | la frequenza della CPU |
| **V** | PAL o NTSC |
| **J** | scambia i joystick |
| **L** | carica un'altra ROM dalla SD, per esempio quella del C65; poi **Y** fa ripartire la macchina. Vale fino al primo **Soft Reset** o **Hard Reset** |
| **M**, **A**, **S** | il monitor, l'audio, l'editor degli sprite |

Con una ROM più vecchia della V920418, dopo certi giochi **F5** lascia i caratteri rovinati, come sul MEGA65 vero: li rimette a posto un **Hard Reset**.

Il menu **Machine** ha due reset particolari: **Reset holding RUN/STOP (Monitor)** apre il monitor, **Reset holding MEGA (GO64)** il modo C64.

### Il mouse del MEGA65

Metti **Port 1** o **Port 2**, nel menu **Joyports**, su **USB Mouse**. In **Mouse** > **Type** ci sono i mouse del C64, tranne lo SmartMouse, e uno che è solo del MEGA65:

| scelta | a che cosa serve |
|---|---|
| **1351** | è di fabbrica: lo vogliono il BASIC 65 e GEOS65, dove il driver si chiama **MEGA 1351** |
| **Amiga to 1351** | il MEGA65 riconosce un mouse Amiga e i programmi lo leggono come un 1351. Sul MEGA65 vero si sceglie in **Configure** |
| gli altri | come sul C64: [Il mouse e lo spinner](#il-mouse-e-lo-spinner) |

### Il Matrix Mode

**MEGA + TAB** (**CTRL** di sinistra + **F10**) apre il monitor seriale del MEGA65 sopra lo schermo, mentre il programma continua a girare. Gli stessi tasti lo chiudono.

| comando | che cosa fa |
|---|---|
| `r` | i registri |
| `m`, `M` | la memoria, 1 o 16 righe |
| `d`, `D` | il disassemblato |
| `s`, `f` | scrivono dei byte, riempiono una zona |
| `t1`, `t`, `t0` | ferma la CPU, fa un passo, la fa ripartire |
| `b`, `w` | il punto di arresto, il punto di osservazione |
| `g` | cambia il punto da cui la CPU esegue |
| `?` | il nome e la versione del monitor |

**F7** e `REJECT` cancellano la memoria del MEGA65, e `l` aspetta dei byte dalla porta seriale e blocca il monitor: sono fatti così anche sul MEGA65 vero.

### Le cartucce del MEGA65

**Cartridge** > **Attach...**, o **ALT + C**, elenca le cartucce di `carts/MEGA65`: i file `.crt` e `.bin` nel formato del MEGA65. Una cartuccia che si avvia da sola fa ripartire la macchina. **Detach**, o **ALT + SHIFT + C**, la stacca; per tornare al BASIC serve un **Hard Reset**. Le cartucce del C64 non vanno: compare **Not a MEGA65 cartridge**.

### Il suono del MEGA65

I quattro SID suonano col reSID, e il modello, 6581 o 8580, si sceglie in **Configure**. Nella cartella **Sound**, **SID Filter** accende il filtro del chip e **SID Resampling** sceglie la qualità: di fabbrica è **Resampling**, una delle due più fedeli. Se con tre o quattro SID il suono si spezza, scegli **Fast**, che costa meno al Raspberry.

All'accensione il suono è in mono, come sul MEGA65 vero. Per lo stereo apri il **Freeze Menu**, premi **A** (audio e volume) e poi **S**.

**Prefs** > **Drive sound emulation** aggiunge i rumori del drive.

### L'immagine del MEGA65

**ALT + H** e **Video** > **System Mode** passano da PAL a NTSC senza fermare il programma, e lo schermo segue. Succede anche quando a cambiare è il MEGA65, dal **Freeze Menu** o da un programma. Sul Pi 4 B va anche il video composito.

I colori sono quelli della sua tavolozza, fino a 256 insieme in ogni quadro; se un programma ne usa di più, quelli che non ci stanno prendono il colore più vicino.

### Che cosa non c'è

Il registratore, le istantanee, **Create empty Disk**, **Autofire**, **Color Adjustments...**, **IEC FileSystem**, i drive sulla porta IEC, e il secondo e il terzo pulsante dei pad (**POT X** e **POT Y**). Dalla pagina nel browser i file si copiano e non partono: si avviano dal menu. Nei tasti rapidi le scelte che non servono sono grigie.

---

## Velocità e raffreddamento

BMC64-NG lavora bene alle frequenze normali del Raspberry, quelle che il menu chiama **Stock**. Le voci di CPU e GPU sono nel menu principale e scrivono la scelta in `config.txt`, insieme al modello su cui l'hai fatta: un altro modello con la stessa scheda salta quelle righe e parte a **Stock**.

### CPU e GPU

| voce | Pi 3 | Pi 4 | Pi 5 |
|---|---|---|---|
| **CPU Clock...** | da -20% a +10% | da -20% a +20% | da -20% a +30% |
| **GPU Clock...** | fino a +20% | fino a +30% | fino a +30% |
| **SDRAM Clock...** | **Stock**, -10% o +10% | non c'è | non c'è |
| **Overclocking...** | non c'è | sì | sì |

Dopo la scelta il Raspberry riparte. **CPU Clock** accelera l'emulazione, **GPU Clock** lo shader CRT. **Overclocking...** ha quattro regolazioni fini: **Voltage Offset** (la tensione), **Temperature Limit**, **Core Clock** e **V3D Clock**, le due parti della GPU. **Apply & Reboot** le applica.

Alcune voci si escludono fra loro:

| se scegli | che cosa succede alle altre |
|---|---|
| **CPU Clock** sopra **Stock** | la tensione la decide lui, e **Voltage Offset** torna su **Auto** |
| **CPU Clock** sotto **Stock** | **Voltage Offset** non può alzare la tensione |
| **GPU Clock**, anche su **Stock** | **Core Clock** e **V3D Clock** tornano su **Auto** |
| **Core Clock** o **V3D Clock** | **GPU Clock** torna su **Stock** |
| sul Pi 3, **CPU Clock** sotto **Stock** | un **SDRAM Clock** a **+10%** torna su **Stock**, e il **+10%** non si può scegliere |

**Per tornare com'era**, in quest'ordine: **Overclocking...** > **Restore Defaults**, poi **Apply & Reboot**, che rimette le sue quattro voci su **Auto**; **GPU Clock** su **Stock**; **CPU Clock** su **Stock**; sul Pi 3 anche **SDRAM Clock** su **Stock**.

**È sicuro?** Ci sono quattro cose da distinguere:

- **La temperatura**: fra 80 e 85 gradi il Raspberry rallenta da solo la CPU, a 85 anche la GPU, e l'overclock non lavora finché non si raffredda. Il 3 B+ e il 3 A+ cominciano a rallentare prima. Non si rovina niente, ma l'emulazione va piano.
- **La stabilità**: non tutti gli esemplari reggono le frequenze più alte. A +25% e +30% molti Pi 5 si bloccano: in quel caso torna al +20%.
- **L'alimentazione**: più frequenza vuol dire più corrente. Con una tensione troppo bassa il Raspberry rallenta come per il caldo: usa l'alimentatore del tuo modello.
- **La garanzia**: quando `force_turbo=1` e una tensione alzata stanno insieme in `config.txt`, il firmware può segnarlo in modo permanente nel chip. BMC64-NG non le scrive mai insieme; non farlo a mano.

**La memoria del Pi 3** con **SDRAM Clock...** a +10% può rovinare i dati senza avvisare: se qualcosa non torna, rimetti **Stock**.

**Se il Raspberry non parte più**, metti la scheda nel PC, apri `config.txt` e cancella il blocco della voce che hai cambiato:

| voce | il blocco da cancellare, dalla riga BEGIN alla riga END |
|---|---|
| **CPU Clock** | `# BMC64-OVERCLOCK-BEGIN` ... `# BMC64-OVERCLOCK-END` |
| **GPU Clock** | `# BMC64-GPUCLOCK-BEGIN` ... `# BMC64-GPUCLOCK-END` |
| **SDRAM Clock** | `# BMC64-SDRAMCLOCK-BEGIN` ... `# BMC64-SDRAMCLOCK-END` |
| **Overclocking** | `# BMC64-OCEXTRA-BEGIN` ... `# BMC64-OCEXTRA-END` |

### La microSD

All'accensione BMC64-NG porta la scheda a **50 MHz**, il doppio della velocità di partenza, e controlla che legga bene. Se qualcosa non torna, o al primo errore più avanti, la rimette a 25 MHz da solo, senza perdere dati. `BMC64-DIAG.TXT` dice a quanto va. Per tenerla sempre a 25 MHz aggiungi `sd_highspeed=0` in `cmdline.txt`, sulla stessa riga del resto e separato da uno spazio.

### Il raffreddamento

Il Raspberry vuole aria, e il Pi 5 più degli altri. In una scocca chiusa, come quella di un C64, un dissipatore piccolo non basta: se l'emulazione rallenta, per prima cosa rimetti la GPU su **Stock**. La temperatura è in cima al menu e nella seconda riga della barra di stato.

### La ventola

La voce **Fan** regola la ventola subito, senza riavvio: **Auto**, o una velocità fissa da **0%** (ferma) a **100%**. In **Auto** segue la temperatura del chip:

| da questa temperatura | velocità | torna indietro sotto |
|---|---|---|
| meno di 50 gradi | ferma | sta ferma |
| 50 gradi | 30% | 45 gradi |
| 60 gradi | 50% | 55 gradi |
| 67,5 gradi | 70% | 62,5 gradi |
| 75 gradi | 100% | 70 gradi |

| ventola | come si comanda |
|---|---|
| Pi 5, collegata alla presa della ventola | la voce **Fan** |
| Pi 4 B e Pi 3, col filo di comando sul piedino 8 (GPIO 14), come la Case Fan ufficiale | la voce **Fan** |
| su un altro piedino GPIO | `gpiofanpin=` in `cmdline.txt`: vedi sotto |
| a due fili, su un piedino di alimentazione | non si comanda: gira sempre |

**Su un altro piedino**: apri `cmdline.txt` e aggiungi `gpiofanpin=` col numero del GPIO in fondo alla **prima riga**, dopo uno spazio. Le opzioni stanno tutte su quella riga: andando a capo non valgono. L'avviso **DO NOT EDIT** più in basso nel file non riguarda quello che aggiungi qui, che resta anche quando cambi macchina. Per il GPIO 18 la fine della riga diventa:

```text
... audio_out=hdmi gpiofanpin=18
```

Così la ventola si accende a 60 gradi e poi si spegne da sola. `gpiofanpin=` vince sulla voce **Fan**, che sparisce dal menu.

La voce **Fan** scrive da sola la sua scelta in `cmdline.txt`, per esempio `ventola=30` per il 30%: non serve farlo a mano. Il Pi 400, il 500 e il 500+ si raffreddano senza ventola.

---

## Se qualcosa non va

### I problemi più comuni

| problema | che cosa provare per prima cosa | poi |
|---|---|---|
| Lo schermo resta nero | sposta il cavo sull'altra porta HDMI, se c'è (il Pi 3 ne ha una sola), e riaccendi | [Se lo schermo resta nero](#se-lo-schermo-resta-nero) |
| Compare **Emulator failed to start.** | mancano le ROM della macchina, o hanno un altro nome: copiale | [Aggiungi le ROM](#3-aggiungi-le-rom) |
| L'emulazione va sotto il 100% | guarda la temperatura in cima al menu: se passa gli 80 gradi ci vuole più aria | rimetti la GPU su **Stock**, spegni qualche effetto del **CRT Shader** |
| Il menu **CRT Shader** dice **The Pi 5 scaler is off** | scegli **Turn the scaler on (reboot)** | il Raspberry riparte con lo shader |
| Alcuni tasti non fanno niente dopo un aggiornamento | ricopia tutto l'Update: mancano le mappe `.vkm` nuove | [Aggiornare](#aggiornare) |
| Una periferica USB non si fa riconoscere dopo un riavvio (Pi 4) | **USB Off at Restart**, nel menu principale, su **1.0 s**: spegne le prese per un secondo a ogni riavvio | prova un tempo più lungo |
| La rete non va | **Network** > **Network Device** non dev'essere su **Off** | per il WiFi controlla **WiFi Country Code** e **WiFi Security**: [Accendere la rete](#accendere-la-rete) |
| Windows non apre la scheda col nome | usa l'indirizzo che la finestra mostra | [La scheda dal PC](#la-scheda-dal-pc) |
| Il gioco non salva | usa una copia del dischetto non protetta da scrittura | un file di un volume di Internet va copiato sulla scheda |
| Compare **DISK 8 NOT WRITTEN** (o 9, 10, 11), **CARTRIDGE SAVE NOT WRITTEN** o **TAPECART NOT WRITTEN** | il salvataggio del gioco non è arrivato nel suo file: la microSD è piena, o il NAS non risponde. Plus4Emu non ha questi avvisi | libera un po' di spazio, o ricollega il NAS, e salva di nuovo dal gioco |
| Compare **FAST: ANOTHER FILE IS OPEN** | niente: il programma tiene aperto un altro file sul drive vero, e questo si carica alla velocità del drive | quando il programma chiude quel file, i caricamenti tornano veloci |
| Compare **The change was not saved** o **Not saved: no free space**, o le impostazioni non si salvano | la microSD è piena: libera un po' di spazio e riprova | i file di prima restano com'erano |

**Le periferiche USB che all'accensione non rispondono** si riprovano da sole, fino a tre volte. Sul Pi 3 A+ senza un hub no: stacca e riattacca la periferica, o riavvia.

### I file di diagnosi

BMC64-NG scrive nella radice della scheda dei file di testo che dicono che cosa è successo.

| file | che cosa dice | quando si scrive |
|---|---|---|
| `BMC64-DIAG.TXT` | il rapporto generale: modello, temperatura, alimentazione, schermo, suono, tastiere, gamepad, velocità | quando apri il menu |
| `PASSI.TXT` | le ultime cose che la macchina ha fatto | sempre; alla riaccensione quello di prima diventa `PASSI-PRIMA.TXT`. Dopo un blocco la sua ultima riga dice dove la macchina si era fermata |
| `USB-LOG.TXT` | le periferiche USB trovate, e i loro guasti | quando apri il menu |
| `NET-LOG.TXT` | la rete, il WiFi, il NAS e la condivisione | quando apri il menu, e durante la condivisione |
| `SMB-LOG.TXT` | gli errori di lettura e di scrittura della condivisione | a ogni errore, fino a 50; oltre i 32 KB ricomincia |
| `RADIO-LOG.TXT` | le stazioni MP3 della Radio SID | quando apri il menu o cambi stazione |
| `CFG-LOG.TXT` | i file `.cfg` del C64 Ultimate: che cosa hanno impostato e che cosa no | a ogni `.cfg` letto |
| `XUM-GUASTI.TXT` | i guasti del drive vero | a ogni guasto; oltre i 64 KB quello vecchio diventa `XUM-GUASTI-PRIMA.TXT` |
| `vice.log` | i messaggi del VICE | sempre; alla riaccensione quello di prima diventa `vice-prima.log` |

Sul Pi 3 A+ alcuni hanno un nome loro: `BMC64-DIAG-3A.TXT`, `PASSI-3A.TXT`, `vice-3A.log`.

La riga **alimentazione** di `BMC64-DIAG.TXT` dice se il Raspberry ha visto una tensione troppo bassa fra l'accensione e la fine dell'avvio: in quel caso il primo sospetto è l'alimentatore, o il cavo.

### Segnalare un difetto

Apri una segnalazione su [github.com/lroby74/BMC64-NG/issues](https://github.com/lroby74/BMC64-NG/issues). Scrivi il modello del Raspberry, la versione, la macchina e i passi per rifarlo. Allega sempre `BMC64-DIAG.TXT` (sul Pi 3 A+ `BMC64-DIAG-3A.TXT`); per un blocco anche `PASSI-PRIMA.TXT` e `vice-prima.log` (sul Pi 3 A+ `PASSI-3A-PRIMA.TXT` e `vice-3A-prima.log`), per la USB `USB-LOG.TXT`, per la rete `NET-LOG.TXT`. Per un gamepad, collegalo, accendi, premi qualche pulsante e muovi le levette, e solo dopo apri il menu: `BMC64-DIAG.TXT` lo descrive.

**Una segnalazione la legge chiunque: prima di allegare i file, guardali.** Possono contenere:

- in `NET-LOG.TXT`, gli indirizzi di rete (IP) e quelli delle schede di rete (MAC) del Raspberry e di altri apparecchi di casa, e col WiFi anche il nome della tua rete. Con un NAS ci sono anche i nomi delle cartelle e dei file che hai aperto da lì;
- in `RADIO-LOG.TXT`, l'indirizzo di rete (IP) del Raspberry;
- in `BMC64-DIAG.TXT`, la città del meteo;
- in `PASSI.TXT` e `vice.log`, i nomi delle cartelle e dei file che hai aperto, anche sul NAS;
- in `USB-LOG.TXT`, i numeri di serie delle periferiche.

Le password e l'indirizzo e-mail di CSDb nei registri non ci sono: dei tasti battuti in un campo di testo `BMC64-DIAG.TXT` dice solo che ci sono stati. Quello che non vuoi mostrare si può cancellare dal file con un editor di testo.

Per fare due chiacchiere c'è il gruppo Facebook [BMC64-NG & BMC64 Italia](https://www.facebook.com/groups/254366965503854).

---

## Le scorciatoie

Quasi tutte le scorciatoie sono **ALT** con un altro tasto; lo **SHIFT** in più dà la seconda funzione. Le altre sono in [I tasti senza ALT](#i-tasti-senza-alt). I tasti che non sono in questo capitolo arrivano al Commodore.

### Dove valgono

Nelle tabelle la colonna **dove** dice le macchine. **Tutte** vuol dire C64 (anche con la SuperCPU), C64 Ultimate, C64 DTV, C128, VIC-20, Plus/4, Plus4Emu, PET e MEGA65, con la macchina che gira e il menu chiuso. In cinque posti valgono regole loro:

| dove sei | che cosa va |
|---|---|
| nel menu e negli elenchi di file | i tasti di [Dentro il menu](#dentro-il-menu) e di [Negli elenchi di file](#negli-elenchi-di-file); con ALT solo su e giù a blocchi |
| nel SID Player e nella Radio SID | di quelle con ALT, solo le combinazioni della tabella [La stessa combinazione in tre posti](#la-stessa-combinazione-in-tre-posti) |
| sul C64 GS | solo **ALT** con **C**, **R**, **O** ed **ESC**, anche con lo SHIFT. Le altre dicono **NOT ON C64 GS** |
| sul MEGA65 | i dischetti sono del suo **Freeze Menu**: **ALT** coi numeri da **1** a **9** lo ricorda. Il registratore non c'è. I suoi tasti sono in [La tastiera del MEGA65](#la-tastiera-del-mega65) |
| sulla MAX Machine | **ALT** con **C**, **R**, **O**, **J** ed **ESC** (anche con lo SHIFT), il volume, il silenzio, le scanline, **ALT + \\** e i tasti della sezione [Il nastro](#il-nastro). Le altre dicono **NOT ON MAX MACHINE** |

### La stessa combinazione in tre posti

Vale sempre quella della schermata che hai davanti. Nel SID Player e nella Radio SID, di quelle con ALT, vanno **solo** le combinazioni di questa tabella: con le altre compare **NOT IN SID PLAYER**. Nella Radio SID **ALT + sinistra** e **destra**, **ALT + ,**, **ALT + .** e **ALT + SHIFT + S** dicono **NOT IN THE RADIO**.

| tasti | a macchina che gira | nel SID Player | nella Radio SID |
|---|---|---|---|
| **ALT + 1**...**ALT + 4** | il modello del drive 8 | spengono e riaccendono un SID | lo stesso, sulle stazioni SID |
| **ALT + 5**...**ALT + 7** | il modello del drive 8 | un SID, solo nei brani a più di quattro | come nel SID Player |
| **ALT + 8** | monta un dischetto | l'ottavo SID, solo nei brani a più di quattro | come nel SID Player |
| **ALT + 9**, **ALT + 0** | un dischetto nell'unità 9, un'immagine della REU | il nono e il decimo SID, solo nei brani che li hanno | come nel SID Player |
| **ALT + sinistra** e **destra** | il nastro | il brano prima e dopo | non va |
| **ALT + su** e **giù** | il nastro | non va | non va |
| **ALT + ,** e **ALT + .** | un avviso: non c'è un brano | il brano prima e dopo | non va |
| **ALT + P** | un avviso: non c'è un brano | pausa | pausa |
| **ALT + C** | inserisce una cartuccia | non va | l'elenco delle capitali |
| **ALT + S** | apre il SID Player, dal C64 e dal C64 Ultimate | l'elenco dei file | l'elenco delle stazioni |
| **ALT + SHIFT + S** | niente | ferma la musica | non va |
| **ALT + +**, **ALT + −**, **ALT + M** | il volume e il silenzio | lo stesso | lo stesso |
| **ALT + \\** | 4:3 o 16:9 | lo stesso | lo stesso |
| **ALT + H** | PAL 50 Hz o NTSC 60 Hz | lo stesso, come il tasto **H** | non va |
| **ALT + ESC**, **ALT + SHIFT + ESC** | riavvio e spegnimento | lo stesso | lo stesso |

Attenzione a due tasti che si somigliano: **ALT + O** con la **lettera O** è la barra di stato, **ALT + 0** con lo **zero** è l'immagine della REU.

### Dentro il menu

| tasti | cosa fa |
|---|---|
| **F12**, **SUPER** | aprono e chiudono il menu |
| **su**, **giù**, **INVIO** | scelgono una voce e la aprono |
| **destra**, **sinistra** | aprono e chiudono una cartella, cambiano un valore |
| **,** e **.** | cambiano un numero di poco, di solito di uno, anche dove sinistra e destra fanno passi più grandi |
| **ESC** | torna indietro. Nel menu principale va a **Quick Access...**, anche quando è vuoto, e di nuovo chiude. Sulla tastiera del C64 è la **freccia a sinistra** |
| **SPAZIO** | mette la voce in **Quick Access...**, se è un interruttore, una scelta, un pulsante o un numero |
| una lettera | la voce dopo che comincia con quella lettera; dopo l'ultima ricomincia dalla prima. Se non ce n'è nessuna, il cursore resta dov'è |
| **PAG SU** e **PAG GIÙ**, **F3** e **F5**, **ALT + su** e **ALT + giù** | su e giù a blocchi |
| **HOME** e **FINE**, **F1** e **F7** | in cima e in fondo |
| **INVIO** su un campo di testo | lo apre: compare il cursore e si scrive. Un altro **INVIO**, **su** o **giù** confermano; **ESC** rimette quello che c'era |
| **BACKSPACE** | in un campo di testo cancella il carattere prima del cursore |
| **AltGr** | in un campo di testo, i segni **[ ] { } @ # ~** delle tastiere italiana, tedesca e spagnola, con **Symbolic** |

Sulle tastiere del Pi 400 e del 500 **PAG SU**, **PAG GIÙ**, **HOME** e **FINE** si fanno con **Fn** e le frecce. Sul 500+ le combinazioni con Fn non arrivano a BMC64-NG: usa **ALT + su** e **ALT + giù**, **F1** e **F7**, che vanno su ogni tastiera.

### Negli elenchi di file

| tasti | cosa fa |
|---|---|
| lettere e cifre | cercano per nome |
| **BACKSPACE**, il tasto lungo sopra INVIO | cancella l'ultima lettera della ricerca |
| **INVIO** | sceglie il file; tenuto premuto mostra la fine di un nome lungo |
| **destra**, **sinistra** | entrano in una cartella o in un'immagine, e tornano indietro |
| **F2** | rinomina |
| **F4** | mette nei preferiti, o nella playlist se è un `.sid`; premuto di nuovo, toglie |
| **CTRL + C**, **CTRL + X**, **CTRL + V** | copiano, tagliano e incollano un file o una cartella; sulla tastiera del C64 si usa **C=** |
| **CTRL + SPAZIO**, **CTRL + A**, **CTRL + N** | segnano il file, tutti i file, nessun file; sulla tastiera del C64 si usa **C=** |
| **CTRL + P** | le proprietà del file o della cartella: il nome intero, la misura e le date; sulla tastiera del C64 si usa **C=** |
| **F6** (sulla tastiera del C64 **SHIFT + F5**) | nel File Manager apre il riquadro del file o della cartella |
| **SPAZIO** | nei preferiti e nella playlist prende una riga, per spostarla con **su** e **giù**; premuto di nuovo, la lascia |
| **F8**, o **CANC** (**Del** sulle tastiere inglesi) | cancellano **il file**, o tutti quelli segnati, dopo una conferma; nei preferiti e nella playlist tolgono solo la riga |

Sulla tastiera del C64 **F2**, **F4** e **F8** sono SHIFT con **F1**, **F3** e **F7**.

### Programmi, dischi e cartucce

| tasti | cosa fa | dove |
|---|---|---|
| **ALT + A** | autostart | tutte |
| **ALT + F** | i preferiti | tutte |
| **ALT + 8**, **ALT + SHIFT + 8** | monta e smonta il dischetto dell'unità 8 | tutte |
| **ALT + 9**, **ALT + SHIFT + 9** | monta e smonta il dischetto dell'unità 9 | tutte |
| **ALT + C**, **ALT + SHIFT + C** | inserisce e stacca la cartuccia | tutte, tranne il PET e il C64 DTV, che non hanno la porta; anche sul C64 GS |
| **ALT + E** | accende e spegne la REU | C64, C64 Ultimate e C128 |
| **ALT + SHIFT + E** | la REU da 512 KB o da 16 MB, dal prossimo reset | C64, C64 Ultimate e C128 |
| **ALT + 0** (zero), **ALT + SHIFT + 0** | carica e stacca un'immagine della REU | C64, C64 Ultimate e C128 |

### Il modello del drive

Senza SHIFT per l'unità 8, con SHIFT per l'unità 9. Per le unità 10 e 11, e sul PET, il modello si sceglie dal menu, con **Change Model...**

| tasti | C64, C64 Ultimate, C64 DTV, C128, VIC-20 | Plus/4 (VICE) | Plus4Emu |
|---|---|---|---|
| **ALT + 1** | nessuno | nessuno | nessuno |
| **ALT + 2** | 1541 | 1541 | 1541, e apre l'elenco dei `.d64` |
| **ALT + 3** | 1541-II | 1541-II | 1551, e apre l'elenco dei `.d64` |
| **ALT + 4** | 1570 | 1551 | 1581, e apre l'elenco dei `.d81` |
| **ALT + 5** | 1571 | 1571 | non c'è |
| **ALT + 6** | 1581 | 1581 | non c'è |
| **ALT + 7** | il drive vero sulla XUM1541 | il drive vero sulla XUM1541 | non c'è |

### Il nastro

Per le macchine col registratore: tutte, tranne il C64 DTV, il MEGA65, e il C64 e il C128 con la SuperCPU accesa. Senza un nastro montato compare **NO TAPE**.

| tasti | cosa fa |
|---|---|
| **ALT + T**, **ALT + SHIFT + T** | monta e smonta il nastro |
| **ALT + su** | PLAY |
| **ALT + giù** | STOP |
| **ALT + destra**, **ALT + sinistra** | avanti e indietro veloce |
| **ALT + SHIFT + destra**, **ALT + SHIFT + sinistra** | avanti e indietro, a doppia velocità |
| **ALT + CANC** | azzera il contanastro |

### Reset, riavvio e spegnimento

| tasti | cosa fa | dove |
|---|---|---|
| **ALT + R** | reset **duro**: svuota la memoria, è quello che fa ripartire un gioco | tutte, e il C64 GS |
| **ALT + SHIFT + R** | reset **dolce**: la memoria resta, utile per guardare un programma | tutte, e il C64 GS |
| **ALT + ESC** | riavvia il Raspberry | dappertutto a menu chiuso, anche nel SID Player e nella Radio SID |
| **ALT + SHIFT + ESC** | spegne il Raspberry | dappertutto a menu chiuso, anche nel SID Player e nella Radio SID |

I due reset chiedono conferma: la domanda si toglie con **Prefs** > **Confirm Reset from Emulator**. Riavvio e spegnimento si premono due volte: la tabella di [Spegnere e riavviare](#spegnere-e-riavviare) ha anche i pulsanti e i tasti di accensione.

### Video e barra di stato

| tasti | cosa fa | dove |
|---|---|---|
| **ALT + H** | PAL 50 Hz o NTSC 60 Hz, senza riavviare il Raspberry | tutte; il PET dal 4016 in su. Sul C64 GS solo dal menu |
| **ALT + \\** | 4:3 o 16:9 | tutte; non col composito |
| **ALT + SHIFT + \\** | lo stesso, sull'altro schermo | C128 con **Dual HDMI** |
| **ALT + SHIFT + +**, **ALT + SHIFT + −** | più e meno scanline | tutte, ma sul PET solo col Pi 3; non col composito |
| **ALT + STAMP** | lo schermo a 40 o a 80 colonne | C128; con **Dual HDMI** dice **BOTH SCREENS ARE ON** |
| **ALT + O** (lettera O) | la barra di stato | tutte, e il C64 GS |
| **ALT + SHIFT + O** | la sua seconda riga | tutte, e il C64 GS |
| **SUPER + STAMP** | una fotografia dello schermo | dappertutto; non con le mappe **Maxi Positional** e **Tynemouth**, dove SUPER è un tasto del Commodore |

**Il tasto della barra rovesciata**, quello del 4:3 e 16:9, sulle tastiere italiana e tedesca è il tasto dei segni **< >**, accanto allo SHIFT sinistro. Sulla britannica è nello stesso posto, sull'americana è sopra INVIO. Per **+** e **−** vanno i tasti della tastiera e quelli del tastierino numerico: conta il tasto, non il segno che darebbe con lo SHIFT.

### Suono, velocità e joystick

| tasti | cosa fa | dove |
|---|---|---|
| **ALT + +**, **ALT + −** | il volume | tutte |
| **ALT + M** | silenzio | tutte |
| **ALT + S** | apre il SID Player; lì **ALT + SHIFT + S** lo ferma | C64 e C64 Ultimate; non con la SuperCPU |
| **ALT + W** | warp, la massima velocità | tutte |
| **ALT + SHIFT + J** | libera le porte joystick, e di nuovo le rimette com'erano: la barra dice **JOYPORTS OFF** e **JOYPORTS ON**, sul VIC-20 **JOYPORT OFF** e **JOYPORT ON** | le stesse di **ALT + J**, e il VIC-20 |
| **ALT + J** | scambia le porte joystick | C64, C64 Ultimate, C64 DTV, C128, Plus/4, Plus4Emu e MEGA65. Il VIC-20 ha una porta sola, il PET nessuna |

### I tasti senza ALT

| tasti | cosa fa | dove |
|---|---|---|
| **F12**, **SUPER** | il menu | dappertutto; SUPER non con **Maxi Positional** e **Tynemouth** |
| **C= + F7**, **CTRL + F7** | il menu, per chi usa la tastiera del C64 | dappertutto. Questi e gli altri tasti rapidi si scelgono: [I tasti rapidi](#i-tasti-rapidi) |
| **C= + F7**, tenuti 5 secondi | il modo video sicuro: [Se lo schermo resta nero](#se-lo-schermo-resta-nero) | dappertutto |
| **ESC** | annulla la domanda di riavvio o di spegnimento; se non ce n'è, è RUN/STOP del Commodore | a macchina che gira |
| **Fn + F10** (tenuti un attimo) sul Pi 400, il tasto di accensione del 500 e del 500+, il pulsante del Pi 5 | spengono il Raspberry: [Spegnere e riavviare](#spegnere-e-riavviare) | dappertutto |
| **F9**, **F10**, **F11**, **PAUSA**, **FINE**, **PAG GIÙ**, **BLOC SCORR** | i tasti in più del C128, nella tabella qui sotto; con la **Maxi Positional** solo **F11** e **PAUSA**, con la **Tynemouth** anche **BLOC SCORR** e **CAPS LOCK** | C128 |
| il mouse | sceglie, apre, torna indietro e scorre: [Il menu](#il-menu) | nel menu |
| le frecce, le lettere, i numeri e i tasti F | i comandi della musica: [Suonare](#suonare), [Le voci e i lati](#le-voci-e-i-lati) e [I tasti della radio](#i-tasti-della-radio) | SID Player e Radio SID |

### I tasti del Commodore 128

Gli otto tasti in più del C128 stanno su **ALT + F1**...**ALT + F8**, nell'ordine della macchina vera. Sette hanno anche un tasto da solo. Sulle altre macchine **ALT** con un tasto F vale come il tasto F da solo.

| tasti | tasto del C128 | anche |
|---|---|---|
| **ALT + F1** | ESC | **F9** |
| **ALT + F2** | TAB | **F10** |
| **ALT + F3** | ALT | nessun altro |
| **ALT + F4** | CAPS LOCK | **PAUSA** |
| **ALT + F5** | HELP | **FINE** |
| **ALT + F6** | LINE FEED | **PAG GIÙ** |
| **ALT + F7**, o **ALT + SHIFT + STAMP** | 40/80 DISPLAY | **F11** |
| **ALT + F8** | NO SCROLL | **BLOC SCORR** |

---

## Crediti e licenze

**BMC64-NG** è di Cla-Bob Systems. È software libero, con licenza **GNU GPL versione 3**; i sorgenti sono su [github.com/lroby74/BMC64-NG](https://github.com/lroby74/BMC64-NG) e il testo della licenza si legge dalla voce **License...** del menu e nel file `LICENSE` della scheda. Le parti di altri autori tengono la loro licenza; GPL e LGPL sono quelle GNU.

### Il lavoro su cui si basa

| componente | che cosa fa qui | di chi è | licenza |
|---|---|---|---|
| **BMC64** | il progetto da cui nasce BMC64-NG | Randy Rossi e [aminch](https://github.com/aminch) | GPL 3; molti file Apache 2.0 |
| **VICE** 3.11 | l'emulatore | il VICE Team | GPL 2 o successiva |
| **Plus4Emu** | il secondo emulatore del Plus/4 | Istvan Varga | GPL 2 o successiva |
| **Xemu** | il motore del MEGA65 | Gábor Lénárt (LGB) e altri | GPL 2 o successiva |
| **Open ROMs** | le ROM libere del MEGA65 | il progetto open-roms | LGPL 3 |
| **mega65-core** | l'hardware del MEGA65 vero, coi sorgenti aperti: il monitor, il Matrix Mode, e come lavorano schermo, suono, DMA e tempi | Paul Gardner-Stephen e il progetto MEGA65 | LGPL 3 |
| **1541 Ultimate** | la base dell'UltiSID, della REU veloce, della Command Interface, della **Ultimate Audio** e dei servizi di rete del C64 Ultimate, con la sua pagina web | Gideon Zweijtzer | GPL 3 |
| **MicroHttpServer** | la lettura delle domande e delle risposte HTTP del C64 Ultimate | StarNight | BSD |
| **FTP daemon for lwIP** | la base del servizio FTP del C64 Ultimate | Florian Schulze | BSD |
| **Font Awesome Free** | i disegni dei pulsanti nella pagina web del C64 Ultimate | Fonticons | CC BY 4.0 |
| **UE2-C64U-Emulator** e **TRX64** | le regole e i tempi del C64 Ultimate | Jondalar | GPL 3 o successiva |
| **c64bridge** | le misure fatte su un C64 Ultimate vero | Christian Gleissner | GPL 2 |
| **Circle** | lo strato che fa girare tutto senza un sistema operativo | Rene Stange | GPL 3 o successiva |
| **circle-stdlib** | la libreria C e C++ sopra Circle | Stephan Mühlstrasser | GPL 3 |
| **reSID** | un motore del SID | Dag Lem | GPL 2 o successiva |
| **reSIDfp** | l'altro motore del SID | Dag Lem, Antti S. Lankila e Leandro Nini | GPL 2 o successiva |
| **BMX** | le parti elencate qui sotto | kdre76 ([baremetalx.de](https://baremetalx.de)) | GPL 3 |
| **WebUI** di BMC64 v5.7.0 | la pagina nel browser: le pagine sono le sue, con pochi cambi; il server che le serve è di BMC64-NG | [aminch](https://github.com/aminch) | GPL 3 o successiva |
| **crt-pi** | la base dello shader CRT | davej | GPL 2 o successiva |
| **HQ2X** e **Scale2x** | i due filtri della voce **Pixel Filter** | HQ2X è di Maxim Stepin, nella forma di Ludvig Strigeus e Sorgelig per il progetto MiSTer; Scale2x è di Andrea Mazzoleni | GPL 2 o successiva |
| **OpenCBM** | il collegamento coi drive veri | Michael Klein, Nate Lawson, Spiro Trikaliotis, Wolfgang Moser, Joe Forster/STA e altri | GPL 2 o successiva; BSD il codice che gira nel drive |
| **nibtools** | la lettura dei `.nib` | Pete Rittwage | GPL 3 |
| **libsmb2** | il collegamento al NAS e la condivisione della scheda | Ronnie Sahlberg | LGPL 2.1 o successiva |
| **ZiFi-ESP32-S3-Zero** | la base della condivisione della scheda con Windows | Andrew Lazarev | MIT |
| **wpa_supplicant** | il WiFi | Jouni Malinen | BSD |
| **Firmware** del Raspberry Pi e del WiFi | l'avvio della scheda e il chip del WiFi | Broadcom, Raspberry Pi, Cypress e Synaptics | le loro; quelle del WiFi sono nella cartella `firmware` della scheda |
| **FatFs** | i file della scheda e delle chiavette | ChaN | la sua, simile alla BSD |
| **mbedtls** e i certificati di **Mozilla** | i collegamenti cifrati | i loro autori | Apache 2.0, o GPL 2 o successiva; MPL 2.0 i certificati |
| **miniz** e **LZMA SDK** | gli archivi `.zip` e `.7z` | Rich Geldreich; Igor Pavlov | MIT; pubblico dominio |
| **minimp3** | la musica delle radio MP3 | lieff | CC0 |
| **Bescii Mono** | il carattere del menu | Damian Vila | CC0 |

**Da BMX** vengono il video KMS, il V3D e gli shader CRT, l'audio, la SuperCPU, le correzioni del WiFi, l'editor della mappa di tastiera, il mouse, le funzioni del menu, Quick Access, le fotografie dello schermo, il WiC64, Mapping Mode, Overclocking e le scelte dei tasti rapidi per montare, fotografare e aprire il riquadro del SID.

**I rumori dei drive** sono del VICE, tranne il dischetto che entra e che esce e tutti quelli del 1581: vengono dalla 1541 Ultimate-II+ di Gideon Zweijtzer (GPL 3). **La ricerca nelle liste dei file** segue quella della Kung Fu Flash 2 di Kim Jørgensen.

### Gli archivi e le radio

I volumi di Internet e la Radio SID si collegano direttamente a questi siti. Le richieste partono dal tuo Raspberry: il sito vede l'indirizzo Internet di casa tua e il nome **BMC64-NG**, e CSDb anche l'indirizzo e-mail che hai scritto. BMC64-NG legge le pagine e i file che i siti pubblicano per tutti, uno alla volta, quando li apri, e non ne tiene copie altrove. Valgono le regole di ogni sito. Edicola 8-Bit ha dato il permesso; con gli altri BMC64-NG non ha accordi.

| volume o servizio | di chi è |
|---|---|
| **Edicola8bit** | [Edicola 8-Bit](https://www.edicola8bit.com) di Sovox, che ha dato il permesso di usare le sue riviste |
| **CSDB** | [CSDb](https://csdb.dk), The C64 Scene Database |
| **Plus4World** | [Plus/4 World](https://plus4world.com) |
| **Modland** | [Modland](https://modland.com) |
| **HVSC** | la [High Voltage SID Collection](https://www.hvsc.de) |
| **Zimmers** | [Zimmers.NET](http://www.zimmers.net/anonftp/pub/cbm/) |
| **Archive.org** | la raccolta *C64 Rom Collection By Ghostware* su [archive.org](https://archive.org) |
| **C64.COM** | [C64.COM](https://www.c64.com) |
| **Pouet** | [pouet.net](https://www.pouet.net); i file vengono dai siti dove gli autori li hanno messi |
| **scene.org** | l'archivio [scene.org](https://files.scene.org), dalla copia di [mirror.netcologne.de](https://mirror.netcologne.de/scene.org/) |
| le radio del SID | [The SID Station](https://c64radio.com), [DeepSID](https://deepsid.chordian.net) di Chordian, [SLAY Radio](https://www.slayradio.org), [Nectarine](https://scenemusic.net), [SceneSat](https://scenesat.com) |
| le altre radio | [CVGM.net](https://www.cvgm.net), [CGM UK DemoScene Radio](http://www.lmp.d2g.com), [ModFM](https://www.modules.pl), [Kaaosradio](https://kaaosradio.fi), [Radio PARALAX](https://www.radio-paralax.de) |
| la temperatura | [Open-Meteo](https://open-meteo.com) (dati con licenza CC BY 4.0) |

### Grazie

A chi segnala i difetti e prova sul ferro vero, cosa che non sempre possiamo fare da soli:

| chi | per che cosa |
|---|---|
| **retro8bits** | le segnalazioni e le richieste dalla #1 alla #6, dalla #9 alla #16 e la #18: la scalatura dell'immagine, i preset dello shader CRT e il Pixel Filter, le EasyFlash, il SID Player e il caricamento in anticipo dei suoi file, i preferiti, il C128 che parte nel modo giusto, la ROM della CMD, la condivisione della scheda con Linux e con l'FTP, lo **Switch**, la prima riga del menu, la memoria e le cartucce del VIC-20, gli archivi `.zip` e `.7z`, le fotografie dello schermo, il Kernal che resta col suo modello di C64 |
| **firefly555** | le segnalazioni #7 e #8, sulla costruzione dai sorgenti |
| **Demian1969** | la richiesta #17, la pagina nel browser |
| **Nekksys** | la richiesta #19, la stampante nel menu |
| **Andrea** | le prove con un 1541 vero e con una XUM1541 su un Arduino Pro Micro; i dati, la patch e le mappe della tastiera Tynemouth |
| **Dario** | la prova della Keyrah V3 su un Raspberry Pi 5 |
| **Francesco** | il C64 Ultimate che ci ha prestato per le prove |
| **Papaxx** | le prove di BMC64-NG |
