# BMC64-NG V2.0 — Tutte le scorciatoie

Sono le scorciatoie della [guida](BMC64-NG%20%E2%80%94%20Guida.md), da sole.

Quasi tutte le scorciatoie sono **ALT** con un altro tasto; lo **SHIFT** in più dà la seconda funzione. Le altre sono in [I tasti senza ALT](#i-tasti-senza-alt). I tasti che non sono in questo capitolo arrivano al Commodore.

## Dove valgono

Nelle tabelle la colonna **dove** dice le macchine. **Tutte** vuol dire C64 (anche con la SuperCPU), C64 Ultimate, C64 DTV, C128, VIC-20, Plus/4, Plus4Emu, PET e MEGA65, con la macchina che gira e il menu chiuso. In cinque posti valgono regole loro:

| dove sei | che cosa va |
|---|---|
| nel menu e negli elenchi di file | i tasti di [Dentro il menu](#dentro-il-menu) e di [Negli elenchi di file](#negli-elenchi-di-file); con ALT solo su e giù a blocchi |
| nel SID Player e nella Radio SID | di quelle con ALT, solo le combinazioni della tabella [La stessa combinazione in tre posti](#la-stessa-combinazione-in-tre-posti) |
| sul C64 GS | solo **ALT** con **C**, **R**, **O** ed **ESC**, anche con lo SHIFT. Le altre dicono **NOT ON C64 GS** |
| sul MEGA65 | i dischetti sono del suo **Freeze Menu**: **ALT** coi numeri da **1** a **9** lo ricorda. Il registratore non c'è. I suoi tasti sono in [La tastiera del MEGA65](BMC64-NG%20%E2%80%94%20Guida.md#la-tastiera-del-mega65) |
| sulla MAX Machine | **ALT** con **C**, **R**, **O**, **J** ed **ESC** (anche con lo SHIFT), il volume, il silenzio, le scanline, **ALT + \\** e i tasti della sezione [Il nastro](#il-nastro). Le altre dicono **NOT ON MAX MACHINE** |

## La stessa combinazione in tre posti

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

## Dentro il menu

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

## Negli elenchi di file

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

## Programmi, dischi e cartucce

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

## Il modello del drive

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

## Il nastro

Per le macchine col registratore: tutte, tranne il C64 DTV, il MEGA65, e il C64 e il C128 con la SuperCPU accesa. Senza un nastro montato compare **NO TAPE**.

| tasti | cosa fa |
|---|---|
| **ALT + T**, **ALT + SHIFT + T** | monta e smonta il nastro |
| **ALT + su** | PLAY |
| **ALT + giù** | STOP |
| **ALT + destra**, **ALT + sinistra** | avanti e indietro veloce |
| **ALT + SHIFT + destra**, **ALT + SHIFT + sinistra** | avanti e indietro, a doppia velocità |
| **ALT + CANC** | azzera il contanastro |

## Reset, riavvio e spegnimento

| tasti | cosa fa | dove |
|---|---|---|
| **ALT + R** | reset **duro**: svuota la memoria, è quello che fa ripartire un gioco | tutte, e il C64 GS |
| **ALT + SHIFT + R** | reset **dolce**: la memoria resta, utile per guardare un programma | tutte, e il C64 GS |
| **ALT + ESC** | riavvia il Raspberry | dappertutto a menu chiuso, anche nel SID Player e nella Radio SID |
| **ALT + SHIFT + ESC** | spegne il Raspberry | dappertutto a menu chiuso, anche nel SID Player e nella Radio SID |

I due reset chiedono conferma: la domanda si toglie con **Prefs** > **Confirm Reset from Emulator**. Riavvio e spegnimento si premono due volte: la tabella di [Spegnere e riavviare](BMC64-NG%20%E2%80%94%20Guida.md#spegnere-e-riavviare) ha anche i pulsanti e i tasti di accensione.

## Video e barra di stato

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

## Suono, velocità e joystick

| tasti | cosa fa | dove |
|---|---|---|
| **ALT + +**, **ALT + −** | il volume | tutte |
| **ALT + M** | silenzio | tutte |
| **ALT + S** | apre il SID Player; lì **ALT + SHIFT + S** lo ferma | C64 e C64 Ultimate; non con la SuperCPU |
| **ALT + W** | warp, la massima velocità | tutte |
| **ALT + SHIFT + J** | libera le porte joystick, e di nuovo le rimette com'erano: la barra dice **JOYPORTS OFF** e **JOYPORTS ON**, sul VIC-20 **JOYPORT OFF** e **JOYPORT ON** | le stesse di **ALT + J**, e il VIC-20 |
| **ALT + J** | scambia le porte joystick | C64, C64 Ultimate, C64 DTV, C128, Plus/4, Plus4Emu e MEGA65. Il VIC-20 ha una porta sola, il PET nessuna |

## I tasti senza ALT

| tasti | cosa fa | dove |
|---|---|---|
| **F12**, **SUPER** | il menu | dappertutto; SUPER non con **Maxi Positional** e **Tynemouth** |
| **C= + F7**, **CTRL + F7** | il menu, per chi usa la tastiera del C64 | dappertutto. Questi e gli altri tasti rapidi si scelgono: [I tasti rapidi](BMC64-NG%20%E2%80%94%20Guida.md#i-tasti-rapidi) |
| **C= + F7**, tenuti 5 secondi | il modo video sicuro: [Se lo schermo resta nero](BMC64-NG%20%E2%80%94%20Guida.md#se-lo-schermo-resta-nero) | dappertutto |
| **ESC** | annulla la domanda di riavvio o di spegnimento; se non ce n'è, è RUN/STOP del Commodore | a macchina che gira |
| **Fn + F10** (tenuti un attimo) sul Pi 400, il tasto di accensione del 500 e del 500+, il pulsante del Pi 5 | spengono il Raspberry: [Spegnere e riavviare](BMC64-NG%20%E2%80%94%20Guida.md#spegnere-e-riavviare) | dappertutto |
| **F9**, **F10**, **F11**, **PAUSA**, **FINE**, **PAG GIÙ**, **BLOC SCORR** | i tasti in più del C128, nella tabella qui sotto; con la **Maxi Positional** solo **F11** e **PAUSA**, con la **Tynemouth** anche **BLOC SCORR** e **CAPS LOCK** | C128 |
| il mouse | sceglie, apre, torna indietro e scorre: [Il menu](BMC64-NG%20%E2%80%94%20Guida.md#il-menu) | nel menu |
| le frecce, le lettere, i numeri e i tasti F | i comandi della musica: [Suonare](#il-sid-player), [Le voci e i lati](#il-sid-player) e [I tasti della radio](#la-radio-sid) | SID Player e Radio SID |

## Il SID Player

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
| **I** | mette sotto le voci il nome dello strumento; premuto ancora, torna il modello del SID: [I nomi degli strumenti](BMC64-NG%20%E2%80%94%20Guida.md#i-nomi-degli-strumenti) |
| **C** | passa fra **Stereo** e **Mono**, la stessa scelta di **Sound** > **Channels** |
| **H** | passa fra 50 e 60 Hz mentre il brano suona: [I 50 e i 60 Hz](BMC64-NG%20%E2%80%94%20Guida.md#i-50-e-i-60-hz) |
| **A** | mette in pausa la musica e mostra tutti i tasti; **A** o **ESC** tornano alla musica, da dov'era. La prima volta che il lettore compare dopo l'accensione, la scritta **A: KEYS** in basso lo ricorda per 20 secondi |
| **Q**, due volte entro 3 secondi | ferma la musica ed esce dal lettore, come **ALT + SHIFT + S**; nel lettore scelto con **Machine** > **Switch** invece riapre l'elenco dei file |

**V**, **T**, **N** e **I** si trovano anche nel menu, nella cartella **SID Player**: **Show VU meters**, **Show tune time**, **Show tune info** e **Show instrument names**. Con **Save settings** il lettore riparte come lo hai lasciato.

**Il tempo** torna a 00:00 quando il brano ricomincia da capo, e al punto giusto quando riprende da metà. In pochi brani la ripetizione non si riconosce, e il tempo va avanti.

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

| tasti | cosa fa |
|---|---|
| da **1** a **9**, e **0** | spengono e riaccendono un SID intero; lo 0 è il decimo |
| **L** | cambia che cosa fanno i numeri: il lato da cui esce il SID, poi le singole voci (nei brani fino a quattro SID), poi di nuovo acceso e spento. Lo dice la riga in basso, e sotto le barre diventa giallo quello che i numeri cambiano |
| **CTRL** o **C=** e un numero | sposta quel SID: a sinistra (**L**), al centro (**C**), a destra (**R**) |
| **SHIFT** e un numero | spegne e riaccende una voce, nei brani fino a quattro SID: 1-3 sono del primo SID, 4-6 del secondo, 7-9 del terzo, **0**, **−** e **+** del quarto |
| **F1**...**F10** | spostano un SID, come **CTRL** e un numero |

Coi brani a più di quattro SID le barre sono più strette: tre per ogni SID, fino a 30. Lì le voci non si spengono una per una. Sulla tastiera del C64 F2, F4, F6 e F8 si fanno con lo SHIFT.

## La Radio SID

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
| **I** | non va: **SID STATIONS ONLY** | [i nomi degli strumenti](BMC64-NG%20%E2%80%94%20Guida.md#i-nomi-degli-strumenti) |
| **A** | mette in pausa e mostra tutti i tasti; **A** o **ESC** tornano alla musica | lo stesso |

Qui **ALT + sinistra**, **ALT + destra**, **,** e **.** dicono **NOT IN THE RADIO**; **Z**, **X**, **C**, **H** e **Q** non fanno niente.

Col joystick: destra e sinistra cambiano stazione, su e giù il volume, Fire mette in pausa.

## I tasti del Commodore 128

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
