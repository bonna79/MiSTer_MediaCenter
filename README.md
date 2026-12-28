# MiSTer MediaCenter (MMC)

**Italiano** · [English](README_EN.md)

<p align="center"><img src="docs/mmc.png" alt="MiSTer Media Center Ver. 4.7 H264 Jellyfin IPTV 1080p: DVD, MP3, DivX, Video CD, Super Video CD, CD Audio" width="720"></p>

> Questo progetto è stato sviluppato con l'aiuto dell'intelligenza artificiale: il codice e la documentazione sono stati scritti con Claude, l'IA di Anthropic, e provati da rgm su un MiSTer vero.

## Cos'è

MiSTer MediaCenter (MMC) trasforma il MiSTer FPGA (DE10-Nano) in un lettore multimediale per dischi e file video e audio. Un solo programma, con gli stessi comandi, riproduce DVD-Video, Video CD, Super Video CD, video DivX/Xvid/MP4 e musica.

È pensato per i formati a **risoluzione standard**, quella di un DVD o più bassa, e per due tipi di schermo:

- **televisori LCD**, con il collegamento HDMI, alla risoluzione del televisore;
- **soprattutto televisori CRT**, con l'uscita analogica VGA a **15 kHz**: il video arriva al CRT con il suo segnale originale, 576i per i DVD PAL e 480i per gli NTSC, senza conversioni, e l'immagine si adatta al televisore con Regola CRT.

Le due uscite funzionano insieme: lo stesso video va al televisore LCD in HDMI e al CRT in VGA.

Il processore ARM del MiSTer legge e decodifica dischi e file. L'FPGA si occupa dell'uscita video: ingrandisce l'immagine per l'HDMI e genera il segnale a 15 kHz per il CRT.

Legge dal lettore ottico USB, dalla scheda SD, dalle chiavette USB e dalle cartelle di rete e da un server Jellyfin; dalla 4.7 riceve anche i canali TV in diretta via internet (IPTV), e dalla 4.8 apre i video dei siti internet con un link incollato sul telefono.

Il pacchetto è formato da queste parti:

| File | Dove va sulla SD | Cosa fa |
| --- | --- | --- |
| `MiSTer_MediaCenter` | `/media/fat/` | Il Main, il programma principale del MiSTer, usato nel menu. Quando inserisci un disco lo riconosce: dischi video e DVD dati li apre con il lettore, i giochi li avvia con il core giusto |
| `mediacenter` | `/media/fat/linux/` | Il lettore vero e proprio, che gira sull'ARM |
| `Mister_Media_Center.sh` | `/media/fat/Scripts/` | Lo script che compare in **Scripts**: apre il lettore per scegliere file da SD, USB, rete o Jellyfin (fino alla 4.0 si chiamava `mediacenter.sh`) |
| `Update_Mister_Media_Center.sh` | `/media/fat/Scripts/` | Lo script che installa o aggiorna MMC scaricando l'ultima release da GitHub (dalla 4.6.1 è nello zip) |
| `Diagnostica_Mister_Media_Center.sh` | `/media/fat/Scripts/` | Lo script che raccoglie versioni, impostazioni e log in un rapporto da allegare alle segnalazioni (vedi la [guida alla diagnostica](docs/GUIDA_DIAGNOSTICA_IT.md)); `Diagnostics_Mister_Media_Center.sh` è lo stesso script in inglese |
| `menu_mediacenter.rbf` | `/media/fat/linux/` | Il core del menu di MMC: il menu normale del MiSTer più la conversione dei colori, l'uscita a 15 kHz per il CRT e, dalla 3.0, l'acceleratore H.264 per il 1080p |
| `libdvdcss.so.2` | `/media/fat/dvdcss/` | La libreria per leggere i DVD protetti |
| `Mister_Media_Center.mgl` | `/media/fat/_Utility/` | La voce **Mister_Media_Center** nella cartella Utility dell'elenco dei core: apre MMC dal menu del MiSTer (dalla 4.6.3) |
| `MMC_MiSTer_ini.txt` | `/media/fat/` | Le righe da copiare in `MiSTer.ini` (non è un `MiSTer.ini`: copia solo le righe) |

Il vecchio `vcd_player` delle prime versioni non serve più: il lettore Video CD è dentro `mediacenter`.

## Novità della versione 4.7.1

La 4.7.1 aggiunge la **diagnostica**: uno script che, quando qualcosa non va, raccoglie in un solo file tutto quello che serve per capire il problema, e una guida che spiega come usarlo. MMC ha le stesse funzioni della 4.7: il Main `MiSTer_MediaCenter` e il lettore `mediacenter` sono ricompilati senza modifiche (cambiano il numero di build e la data) e il core del menu `menu_mediacenter.rbf` è lo stesso della 4.6.2.

- **Script di diagnostica:** nel menu Scripts ci sono **Diagnostica_Mister_Media_Center** (in italiano) e **Diagnostics_Mister_Media_Center** (lo stesso script in inglese). Lo script:
  - riconosce la versione del Main, del lettore e del core del menu, e dice se ci sono file di versioni diverse mescolati;
  - controlla in `MiSTer.ini` gli errori di configurazione più comuni e riporta le righe di `mediacenter.ini`;
  - dice se dalla VGA esce un segnale a **15 kHz** (televisore CRT) o a **31 kHz** (monitor VGA), o l'immagine dello scaler;
  - controlla lettore ottico, dispositivi USB, spazio sulla SD, rete e internet, e aggiunge le ultime righe dei registri (log).
- **Rapporto da allegare alle segnalazioni:** è un file di testo in `/media/fat/MMC_diagnostica` (`/media/fat/MMC_diagnostics` con lo script in inglese). Lo script non cambia le impostazioni e non manda il rapporto su internet. Password, chiavi, codici, nomi utente (anche negli indirizzi delle liste IPTV a pagamento) e numeri di serie sono nascosti con `***`; i titoli e i percorsi dei file, i nomi dei canali e gli indirizzi dei server restano visibili: rileggi il file prima di pubblicarlo.
- **Guida alla diagnostica:** in [italiano](docs/GUIDA_DIAGNOSTICA_IT.md) e in [inglese](docs/TROUBLESHOOTING_GUIDE_EN.md), con cosa scrivere sui collegamenti e sugli apparecchi usati e le soluzioni ai problemi più comuni. C'è una pagina anche nella documentazione PDF.

**Come si usa:** subito dopo il problema, **senza riavviare**, lancia lo script dal menu Scripts, poi allega il rapporto a una segnalazione (vedi [Segnalare un problema](#segnalare-un-problema)).

**Aggiornare dalla 4.7:** lancia **Update_Mister_Media_Center** dal menu Scripts, oppure estrai lo zip della 4.7.1 sopra i file vecchi. Il file del Main cambia, quindi **riavvia il MiSTer**. `MiSTer.ini` e `mediacenter.ini` restano come sono.

Lo script è stato provato su un MiSTer vero il 27 dicembre 2026, con un CRT Sony Trinitron (SCART RGB): riconosce la versione, misura l'uscita a 480i (15,74 kHz) e nasconde i numeri di serie e i percorsi delle liste IPTV.

## Novità della versione 4.7

La 4.7 aggiunge la **TV in diretta via internet (IPTV)** da liste di canali gratuite, con la **sintonizzazione** che tiene solo i canali che si vedono bene, i **numeri dei canali**, i **preferiti** e una **nuova immagine**. Cambiano il Main `MiSTer_MediaCenter` e il lettore `mediacenter`; il core del menu `menu_mediacenter.rbf` è lo stesso della 4.6.2.

- **IPTV:** la nuova voce **IPTV** nell'elenco delle sorgenti apre le liste di canali M3U (file `.m3u` e `.m3u8`) che metti nella cartella `/media/fat/IPTV`, oppure gli indirizzi scritti in `mediacenter.ini`. I canali arrivano in http e https. Come aggiungere le liste gratuite e come si usa: vedi [IPTV](#iptv).
  - Un canale H.264 progressivo in 720p o 1080p usa l'acceleratore FPGA, come i file.
  - Se un canale ha più qualità, MMC sceglie la migliore fino a 720 righe; se non c'è, la più bassa.
  - ◄► passano al canale precedente o successivo della lista, ▲▼ cambiano la traccia audio.
  - I menu e i comandi dell'IPTV sono in tutte le lingue del menu: italiano, inglese, spagnolo, francese, tedesco, giapponese e cinese.
- **Sintonizza canali:** la prima riga di ogni lista prova tutti i canali, senza mostrarli, e scrive una nuova lista con solo quelli che si vedono bene, uno per nome (il più compatibile). Così non si scorrono migliaia di righe con canali doppi o spenti.
- **Numeri dei canali:** nelle liste sintonizzate e nei preferiti i canali sono numerati 001, 002, 003… Durante un canale scrivi il numero a 3 cifre con una tastiera USB o con un ricevitore per telecomando IR che funziona come una tastiera, e MMC passa a quel canale.
- **Preferiti:** in una lista di canali **Y** aggiunge o toglie il canale dai preferiti (un `*` davanti al nome lo segna). La voce **Preferiti**, che compare prima delle liste appena c'è un preferito, raccoglie i preferiti di tutte le liste.
- **Canali a 50 immagini al secondo:** si vedono a 25 immagini al secondo regolari, senza scatti. Prima le immagini saltate erano irregolari.
- **Lettura della rete separata:** durante un canale in diretta la rete viene letta a parte, fino a 3 secondi avanti. Quando la rete ritarda per poco, il video non si ferma più a scatti.
- **Main allineato alla Release ufficiale di Main_MiSTer del 3 dicembre 2026** (`Release 20261203`), con le novità ufficiali per i core.
- **Colore in composito e S-Video a 480i nel menu di MMC:** con un file `yc.txt` che conteneva la riga del menu ufficiale (`MENU_59.9i`), il menu di MMC a 480i usciva in bianco e nero. Ora il Main di MMC non applica `yc.txt` al proprio menu.
- **Cambio della traccia audio nei file:** con ▲▼ la nuova traccia ora si sente. Prima, in alcuni file, restava muta.
- **Jellyfin 10.8:** con un server Jellyfin 10.8 i video e la musica ora partono. Prima si sfogliava tutto, ma aprendo un contenuto compariva "Server Jellyfin non raggiungibile".
- **Nuova immagine** con la scritta Ver. 4.7 H264 Jellyfin IPTV.

**Aggiornare dalla 4.6.3:** lancia **Update_Mister_Media_Center** dal menu Scripts, oppure estrai lo zip della 4.7 sopra i file vecchi. Cambia il Main, quindi **riavvia il MiSTer**. `MiSTer.ini` e `mediacenter.ini` restano come sono.

Provata su un MiSTer vero dal 22 al 25 dicembre 2026, su CRT Sony Trinitron (SCART RGB) e HDMI insieme:

| Prova | Risultato |
| --- | --- |
| Liste Free-TV Italia (circa 440 canali) e iptv-org Italia (circa 410) | Si aprono, i gruppi e i canali si scorrono, ◄► cambiano canale |
| Sintonizza canali | Funziona: restano i canali che si vedono, senza doppioni |
| Numeri dei canali da tastiera USB | Funzionano |
| Canali H.264 720p e 1080p a 25 e 30 fps (Boing, Food Network) | Acceleratore acceso; Boing 0,3% e Food Network 0,6% di immagini non mostrate |
| Canali 720p a 50 fps (Canale 5, Italia 1) | Canale 5: 24,9 immagini al secondo regolari, nessuna in ritardo (prima 16,5) |
| Canali Mediaset con (G) | Si chiudono a tratti: il server risponde "HTTP 451" (blocco geografico), non dipende da MMC |

## Novità della versione 4.6.3

La 4.6.3 aggiunge il **menu in giapponese e in cinese semplificato**, la **bandiera della lingua** nella pagina Impostazioni, una voce per **aprire MMC dall'elenco dei core del MiSTer** e una **nuova immagine**. Cambiano il Main `MiSTer_MediaCenter` e il lettore `mediacenter`; il core del menu `menu_mediacenter.rbf` è lo stesso della 4.6.2.

- **Menu in giapponese e in cinese semplificato:** oltre a italiano, inglese, spagnolo, francese e tedesco. Si sceglie dalla pagina **Impostazioni**, riga **Lingua menu** (日本語, 简体中文), oppure con una riga in `mediacenter.ini`: `MC_LANG=ja` o `MC_LANG=zh`. Valgono per elenchi, comandi durante il video di DVD, Video CD, Super Video CD, DivX/Xvid, MKV e MP4, Jellyfin, Regola CRT e Impostazioni.
  - I caratteri vengono dal carattere libero Noto Sans CJK, disegnati in anticipo per ogni dimensione usata dai menu, così si leggono bene sia sul CRT a 15 kHz sia sul televisore LCD in HDMI.
  - Nei menu in giapponese e in cinese le righe sono un po' più alte, per dare spazio ai caratteri.
  - La schermata audio resta in inglese, e i nomi dei file restano come sono scritti sul disco.
- **Bandiera della lingua:** nella pagina Impostazioni, accanto al nome della lingua del menu c'è la sua bandiera (Italia, Regno Unito, Spagna, Francia, Germania, Giappone, Cina), disegnata a pixel con colori pieni e un bordo chiaro, ben visibile anche sul CRT.
- **MMC dall'elenco dei core:** il file `Mister_Media_Center.mgl` va in `/media/fat/_Utility`. Nel menu del MiSTer compare nella cartella **Utility** dell'elenco dei core: sceglierlo apre MMC come lo script dagli Scripts, con la sua immagine e l'elenco dei file.
  - Lo apre il Main di MMC, quindi funziona dal menu del MiSTer (con `main=MiSTer_MediaCenter` nella sezione `[menu]`).
  - Se lo scegli mentre gira un core che usa un altro Main (quello ufficiale o quello di Physical Disc), il MiSTer scrive "No rbf found!": torna prima al menu.
  - Se un disco o lo stesso MMC sono già in funzione, non ne apre un secondo.
- **Nuova immagine** con la scritta Ver. 4.6.3 H264 Jellyfin Client 1080 P. Compare solo quando apri MMC dallo script o dal file MGL. Quando MMC parte da solo per un DVD, un Video CD, un CD o DVD dati o un altro disco, l'immagine non si vede: si apre subito il video o l'elenco dei file.

**Aggiornare dalla 4.6.2:** lancia **Update_Mister_Media_Center** dal menu Scripts, oppure estrai lo zip della 4.6.3 sopra i file vecchi. Cambia il Main, quindi poi **riavvia il MiSTer**. `MiSTer.ini` e `mediacenter.ini` restano come sono.

Provata su un MiSTer vero dal 23 al 24 novembre 2026, su CRT Sony Trinitron (SCART RGB) e HDMI insieme:

| Prova | Risultato |
| --- | --- |
| Menu in giapponese e in cinese, anche dalla pagina Impostazioni | Si legge molto bene sul CRT e sul televisore LCD |
| Bandiera accanto a Lingua menu | Funziona |
| MMC dal file MGL nel menu del MiSTer | Si apre come dallo script |
| MGL scelto dentro un core normale e dentro un core A0CD (altro Main) | "No rbf found!", come previsto |
| Disco all'accensione: DVD video, DVD dati con DivX, XviD e MKV | Partono da soli come prima |
| One Piece 1080p con salti | Acceleratore sempre acceso, 0 immagini perse dall'FPGA |

## Novità della versione 4.6.2

La 4.6.2 corregge due problemi: **l'acceleratore 1080p si spegneva dopo alcuni salti** nel video e **i file più grandi di 2 GB non comparivano negli elenchi**. Cambiano il core del menu `menu_mediacenter.rbf` e il lettore `mediacenter`. Il Main nasce dagli stessi sorgenti della 4.6.1.

- **Acceleratore sempre acceso dopo i salti:** con PgGiù/PgSu (avanti e indietro veloce) e con sinistra/destra, dopo alcuni salti l'FPGA poteva ricevere ancora comandi del punto di prima. Rispondeva "unexpected command" e il lettore spegneva l'acceleratore fino alla fine del file: il 1080p diventava a scatti. Il problema c'era anche nella 4.6.1.
  - Ora dopo ogni salto il core svuota per intero la coda dei comandi vecchi prima di ripartire (mc_acc tiene il motore fermo 1024 cicli invece di 32).
  - Il nuovo core usa il **seed 16** del fitter, l'unico che rispetta tutti i tempi a 100 °C e a -40 °C, nei modelli lento e veloce del chip, sia in setup che in hold (margine minimo +0,094 ns). Il controllo dei semi ora guarda tutti questi casi, non uno solo.
- **File oltre i 2 GB negli elenchi:** film MKV o MP4 più grandi di 2 GB non comparivano, nemmeno in una cartella semplice. Ora si vedono e si aprono come gli altri, anche oltre i 4 GB. La stessa correzione vale per le immagini DVD `.iso`.
- **Nuova immagine** con la scritta Ver. 4.6.2 H264 Jellyfin Client 1080 P, mostrata solo quando si apre lo script dagli Scripts.

**Aggiornare dalla 4.6.1:** lancia **Update_Mister_Media_Center** dal menu Scripts, oppure estrai lo zip della 4.6.2 sopra i file vecchi. Cambia il core del menu, quindi poi **riavvia il MiSTer**. `MiSTer.ini` e `mediacenter.ini` restano come sono.

Provata su un MiSTer vero il 21 e il 22 novembre 2026, in due giri (il secondo dopo aver spento del tutto il MiSTer), su CRT Sony Trinitron (SCART RGB) e HDMI insieme:

| Prova | Risultato |
| --- | --- |
| One Piece 1080p, 567 s con circa 38 salti | Acceleratore sempre acceso, 0 immagini perse dall'FPGA, 1,8% non mostrate (tutte attorno ai salti) |
| One Piece 720p dopo lo spegnimento, circa 24 salti | Acceleratore sempre acceso, 0 perse, 2,7% non mostrate (attorno ai salti) |
| HTC (scene pesanti) senza salti | 0% non mostrate, 300 immagini su 300 ogni 10 secondi |
| File unico oltre i 4 GB (5 h 34 min), più di un'ora con salti fino a 5 h 23 min | Si vede nell'elenco; acceleratore sempre acceso, 116.241 immagini, 0 perse, 0,4% non mostrate |
| DVD originale (menu, capitoli, salti, cambio audio) | Funziona come prima |

## Novità della versione 4.6.1

La 4.6.1 aggiunge il **menu in spagnolo, francese e tedesco**, rende più leggibili sul CRT le scritte della **schermata audio** e mette nello zip lo **script che installa o aggiorna MMC**. Cambiano solo il lettore `mediacenter` e gli script: il Main e il core del menu nascono dagli stessi sorgenti della 4.6.

- **Menu in spagnolo, francese e tedesco:** oltre all'italiano e all'inglese. Si sceglie dalla pagina **Impostazioni**, riga **Lingua menu** (Italiano, English, Español, Français, Deutsch), oppure con una riga in `mediacenter.ini`: `MC_LANG=es`, `MC_LANG=fr` o `MC_LANG=de`. Valgono per tutto quello che vale per l'inglese: elenchi, comandi durante il video di DVD, Video CD, Super Video CD, DivX/Xvid, MKV e MP4, schermata audio, Jellyfin, Regola CRT e Impostazioni.
  - Il carattere piccolo dei menu ha ora le **lettere accentate** (à, é, ñ, ç, ü, ß…), quindi le parole si leggono intere anche sul CRT.
  - I nomi dei file restano come sono scritti sul disco.
  - Cinese e giapponese arriveranno più avanti: servono migliaia di caratteri e un carattere più grande.
- **Schermata audio più leggibile sul CRT:** la riga dei tasti in basso (Start Play, Select Pausa, B Stop…) e le scritte sotto i pulsanti (◄ L Select B R ►) ora sono **gialle** (FFFF00) invece che grigio scuro. Le scritte dell'equalizzatore restano come prima.
- **Script per installare o aggiornare MMC nello zip:** `Update_Mister_Media_Center.sh` va in `/media/fat/Scripts` insieme a `Mister_Media_Center.sh`. Dal menu **Scripts** scarica l'ultima release da GitHub: su un MiSTer senza MMC installa tutto, se MMC c'è già sostituisce solo i file cambiati. Come si usa è spiegato in [Installare o aggiornare con lo script](#installare-o-aggiornare-con-lo-script).

**Aggiornare dalla 4.6:** lancia **Update_Mister_Media_Center** dal menu Scripts (se non ce l'hai ancora, vedi [Installare o aggiornare con lo script](#installare-o-aggiornare-con-lo-script)), oppure estrai lo zip della 4.6.1 sopra i file vecchi. Poi riavvia il MiSTer. `MiSTer.ini` e `mediacenter.ini` restano come sono.

Provata su un MiSTer vero il 14 e il 15 novembre 2026, su CRT Sony Trinitron (SCART RGB) e HDMI insieme:

| Prova | Risultato |
| --- | --- |
| Menu in spagnolo, francese e tedesco, anche dalla pagina Impostazioni | Funziona |
| Lettere accentate nei menu | Funzionano |
| Schermata audio con la riga dei tasti e le scritte dei pulsanti gialle | Funziona |
| Aggiornamento con lo script: Main in uso e lettore sostituiti, seconda volta "Hai gia' la versione v4.6" | Funziona |
| Promemoria dello script quando `MiSTer.ini` non avvia ancora il Main di MMC | Funziona |

## Novità della versione 4.6

La 4.6 aggiunge il **menu in inglese**, la pagina **Impostazioni**, il **ritardo audio regolabile durante il film** e i **sottotitoli testo** per i file. Cambia solo il lettore `mediacenter`: il Main e il core del menu sono gli stessi della 4.5.

- **Menu in inglese:** con `MC_LANG=en` in `mediacenter.ini`, oppure dalla pagina Impostazioni, le scritte di MMC sono in inglese: elenchi, comandi durante il video, schermata audio, Jellyfin e Regola CRT. Senza questa riga resta tutto in italiano come prima.
- **Pagina Impostazioni:** la voce **Impostazioni** nell'elenco delle sorgenti, prima di Regola CRT, permette di scegliere senza scrivere a mano nel file:
  - **Lingua menu:** italiano o inglese (dalla 4.6.1 anche spagnolo, francese e tedesco). Vale subito dopo il salvataggio.
  - **Lingua audio** e **Sottotitoli:** la lingua preferita per i DVD e per i file (italiano, inglese, francese, tedesco, spagnolo, giapponese). I sottotitoli si possono anche spegnere.
  - **Ritardo audio:** da -1000 a +1000 ms, a passi di 10 ms. Un valore positivo sposta l'audio più tardi.
  - **Interlacciato:** Sì (ideale per CRT) oppure No. È l'impostazione `MC_FIELDS`.
  - Un collegamento a **Regola CRT** per dimensioni e posizione.
  - **A** salva, **B** annulla. Si salvano in `mediacenter.ini` solo le righe cambiate, le altre restano come sono. Lingua audio, sottotitoli, ritardo e interlacciato valgono dal prossimo video.
- **Riquadro Start durante il film:** **Start** apre un riquadro con tre righe. **▲▼** scelgono la riga e **◄►** cambiano il valore.
  - **Formato:** come prima (Auto, 4:3, 16:9, Cinema 1,85:1, Anamorfico 2,35:1, Pieno, Pan & scan).
  - **Ritardo audio:** a passi di 10 ms. Mentre lo cambi il film va in pausa, così l'audio non salta. **A** (Applica) lo conferma, risincronizza l'audio e lo salva in `mediacenter.ini`. Se chiudi senza A il ritardo resta quello di prima.
  - **Interlacciato:** Sì o No, subito. Viene salvato anche questo.
- **Sottotitoli testo per i file:**
  - **File esterni** `.srt`, `.ass`, `.ssa` e `.vtt` accanto al video, con lo stesso nome: `film.srt`, oppure con la lingua nel nome, come `film.ita.srt` o `film.en.srt`. I file `.srt` salvati da Windows con le lettere accentate si leggono correttamente.
  - **Tracce dentro i file:** SRT, ASS/SSA e WebVTT negli **MKV**, sottotitoli testo (mov_text) negli **MP4**.
  - Il tasto **A** passa da spenti alla traccia 1, alla 2 e così via. Nella barra dei comandi si vede la traccia, per esempio "Sott. 1/2 ita".
  - Se non hai scelto una lingua nelle Impostazioni, un file esterno si accende da solo. Con una lingua scelta parte la traccia di quella lingua.
  - I sottotitoli sono disegnati sopra il video, quindi funzionano anche con l'acceleratore 1080p e sul CRT. Si nascondono mentre ci sono i comandi a schermo.
  - I sottotitoli a immagini (PGS dei Blu-ray, VobSub, DVB) nei file non sono ancora supportati. Quelli dei DVD funzionano come prima.
- **Nuova immagine** con la scritta Ver. 4.6 H264 Jellyfin Client 1080 P, mostrata solo quando si apre lo script dagli Scripts.

**Aggiornare dalla 4.5:** estrai lo zip della 4.6 sopra i file vecchi. Basterebbe sostituire `/media/fat/linux/mediacenter`, perché il Main e il core sono gli stessi della 4.5. `MiSTer.ini` e `mediacenter.ini` restano come sono.

Provata su un MiSTer vero il 14 novembre 2026, su CRT Sony Trinitron (SCART RGB) e HDMI insieme:

| Prova | Risultato |
| --- | --- |
| Menu in inglese con `MC_LANG=en` | Funziona |
| Pagina Impostazioni | Funziona |
| Riquadro Start con formato, ritardo audio e interlacciato | Funziona |
| Sottotitoli esterni `.srt` | Funzionano |
| Sottotitoli dentro MKV (SRT, ASS) e MP4 | Funzionano |
| Ritardo audio dal riquadro Start durante un DVD | Funziona |
| Immagine 4.6 all'apertura dello script, Build 225 | Funziona |

## Novità della versione 4.5

La 4.5 aggiunge il collegamento a **Jellyfin**, una nuova schermata audio, i CD audio dentro MMC e altri formati audio, e allinea il Main a quello ufficiale del MiSTer. Il core del menu è lo stesso della 4.0.

- **Client Jellyfin:** MMC si collega a un server [Jellyfin](https://jellyfin.org) della rete di casa, per esempio sul Mac o sul PC, e mostra film, serie e musica, con **Continua a guardare**. Il codice è scritto apposta per MMC sulle API pubbliche di Jellyfin.
  - MMC trova il server da solo nella rete, oppure il suo indirizzo si scrive in `mediacenter.ini` (`MC_JELLYFIN=`). Il primo accesso si fa con il codice **Quick Connect** oppure con utente e password.
  - I file che MMC sa leggere arrivano così come sono: un H.264 1080p usa l'acceleratore FPGA come un file sulla SD.
  - Gli altri (HEVC, AV1, VP9, 10 bit, 4K…) li converte il server in H.264. Per i video a 24/25 immagini al secondo chiede **1080p a 8 Mbit/s**, per quelli più veloci **720p a 6 Mbit/s**, e quelli oltre i 30 fps il server li porta a 30. Sono valori che l'acceleratore regge con margine.
  - MMC riprende dal punto in cui ti eri fermato, anche se l'avevi lasciato in Jellyfin sul computer. La ripresa parte dall'immagine chiave precedente, senza scatti.
  - La musica si ascolta nella schermata audio, con i nomi di album e brani.
  - Per installare e configurare il server segui la [documentazione ufficiale di Jellyfin](https://jellyfin.org/docs/general/installation/) e la pagina su [Quick Connect](https://jellyfin.org/docs/general/server/quick-connect/). I dettagli per MMC sono nella sezione [Jellyfin](#jellyfin).
- **Nuova schermata audio:** onde stereo (blu il canale sinistro, rosso il destro), il tempo, i comandi e un **equalizzatore a 6 bande** (60, 170, 470, 1,3k, 3,6k e 10k Hz) con il **volume** da 0 a -5 dB.
  - L'equalizzatore si apre con **Y** e le regolazioni restano salvate in `/media/fat/linux/mediacenter_eq.cfg`.
  - **A** accende il salvaschermo e **B** ferma subito il suono.
  - La schermata è larga 640 punti per stare dentro il CRT. `MC_AUDIO_W=720` in `mediacenter.ini` la riporta a tutta larghezza, `MC_AUDIO_SIMPLE=1` rimette la schermata vecchia.
- **CD audio dentro MMC:** il CD nel lettore e le immagini `.bin`/`.cue` audio si ascoltano nella schermata audio, con i nomi dal **CD-Text** e i brani di seguito senza pause. Se in `MiSTer.ini` non c'è `AUDIOCD=`, il Main apre i CD audio con MMC.
- **Altri formati audio:** file **Opus** e moduli tracker (**MOD, XM, S3M, IT**, MED, MTM, 669, OKT, STM…) con [libxmp](https://github.com/libxmp/libxmp) 4.6.3 (licenza MIT).
- **Main allineato a quello ufficiale dell'11 novembre 2026** ([Main_MiSTer](https://github.com/MiSTer-devel/Main_MiSTer)): arrivano la nuova mappatura dei controller (**joymap v4**), il force feedback chiesto dai core e le novità di Minimig/CD32, Atari ST, Apple IIgs e degli altri core uscite dopo il 16 ottobre. Le parti di MMC (riconoscimento dei dischi, conversione dei colori, CRT) restano come prima.
- **Lo script ora si chiama `Mister_Media_Center.sh`** (prima `mediacenter.sh`): fa le stesse cose, cambia solo il nome. Il nome non ha spazi perché il Main del MiSTer non avvia gli script con spazi nel nome.
- **Nuova immagine** con la scritta Ver. 4.5 H264 Jellyfin Client 1080 P, mostrata 3 secondi solo quando si apre lo script dagli Scripts. Quando parte un DVD, un Video CD o un CD audio si va subito al disco, come nelle versioni precedenti.

**Aggiornare dalla 4.0:** estrai lo zip della 4.5 sopra i file vecchi e cancella il vecchio script `/media/fat/Scripts/mediacenter.sh`, altrimenti negli Scripts compaiono due voci. Poi riavvia il MiSTer. `MiSTer.ini` e `mediacenter.ini` restano come sono.

Provata su un MiSTer vero l'11 e il 12 novembre 2026, su CRT Sony Trinitron (SCART RGB) e HDMI insieme, con il server Jellyfin ufficiale su un Mac mini M2 Pro:

| Prova | Risultato |
| --- | --- |
| Controller con la nuova mappatura (joymap v4), nel menu e in MMC | Funzionano |
| DVD originale, CD audio, DVD dati, CRT a 15 kHz | Funzionano come nella 4.0 |
| CD audio, file Opus, moduli tracker, schermata audio con equalizzatore e volume | Funzionano |
| Jellyfin: Inuyasha H.264 1440x810 MKV, file originale con l'acceleratore | 1410 s, 0,0% di immagini non mostrate, nessuna persa dall'FPGA |
| Jellyfin: Tears of Steel H.264 1728x720, file originale | 734 s con lo 0,0% di immagini non mostrate |
| Jellyfin: video HEVC a 30 fps convertito dal server in 720p | 0,8% di immagini non mostrate |
| Jellyfin: video HEVC a 59,94 fps convertito in 720p a 30 fps | 0,3% di immagini non mostrate |
| Jellyfin: ripresa dal punto lasciato | 48 immagini pronte in 0,24 s, nessuna saltata, audio pulito |
| Jellyfin: musica FLAC e MP3 | File originali nella schermata audio, nessun problema |

## Novità della versione 4.0

La 4.0 porta nell'FPGA anche la lettura del **CABAC**, la parte più pesante della decodifica H.264: fino alla 3.6 la faceva l'ARM, che poi mandava al core circa 1 MB di comandi per ogni immagine. Ora l'ARM manda al core solo i byte compressi del video e non fa quasi più niente.

- **Il lettore CABAC nell'FPGA:** un nuovo blocco del core (`acc_parse`, con il decodificatore aritmetico `cab_dec`) legge le slice CABAC bit per bit, ricava i tipi di macroblocco, i vettori di movimento, le previsioni intra e i coefficienti, e passa al motore gli stessi comandi che prima scriveva l'ARM. L'ARM lavora 0,3-0,4 ms per immagine invece di 1,7-26,7 ms, e scrive in memoria 10-20 KB per immagine invece di 0,5-1,3 MB.
- **Tre clock separati:** il motore gira a 100 MHz, il lettore CABAC a 85,7 MHz e il resto del core a 108 MHz, con code di passaggio fra le zone. Così ogni parte rispetta i tempi anche con il chip pieno al 94%.
- **Più margine nelle scene pesanti:** HTC.mp4 (1080p a 30 fps), il file più al limite con la 3.6, passa da 6 a 1 immagine in ritardo e l'ARM da 26,7 a 0,4 ms per immagine. L'attesa della memoria dell'FPGA scende in tutti i file provati.
- **Stesse immagini della 3.6:** le immagini fatte con il CABAC nell'FPGA sono state confrontate in simulazione con quelle della 3.6 su 11 video di prova: identiche byte per byte.
- **Sempre una strada di ritorno:** i video H.264 CAVLC usano l'acceleratore come nella 3.6. Se il lettore CABAC trova una slice rovinata, il CABAC torna sull'ARM fino alla prossima immagine IDR. `MC_NOCABAC=1` in `mediacenter.ini` fa leggere il CABAC all'ARM come nella 3.6 (solo per i confronti).
- **Nuova immagine** con la scritta Ver. 4.0 H264 1080P e il numero della build, mostrata 3 secondi quando si avvia lo script mediacenter dagli Scripts.

Il core del menu della 4.0 usa il 94% della logica (39.305 ALM), il 43% dei blocchi di memoria interna e il 74% dei moltiplicatori dell'FPGA. Rispetta tutti i tempi a 100 °C e a -40 °C, nei modelli lento e veloce del chip (seed 12 del fitter, margine minimo +0,014 ns sull'uscita HDMI). Il lettore e il core vanno aggiornati insieme: con un core più vecchio il lettore lascia il CABAC all'ARM.

Provata su un MiSTer vero il 9 novembre 2026, su CRT Sony Trinitron (SCART RGB, 480i) e HDMI insieme. Tutte le prove dal menu, con l'audio sempre pulito e nessuna immagine persa dall'FPGA:

| Prova | 3.6 | 4.0 |
| --- | --- | --- |
| One Piece Episodio 940, H.264 1920x1080 | 0,0%, ARM 12,3 ms per immagine | **0,1%**, nessuna in ritardo, ARM **0,3 ms** |
| HTC.mp4, H.264 1920x1080 a 29,97 fps, tutto | 0,2%, 6 in ritardo, ARM 26,7 ms (al limite) | **0,1%**, 1 in ritardo, ARM **0,4 ms** |
| Tears of Steel, H.264 1728x720 2,40:1 | 0,0%, ARM 3,8 ms | **0,1%**, 3 in ritardo nei primi secondi, ARM **0,3 ms** |
| One Piece Episodio 938, H.264 1280x720 | 0,1%, ARM 1,7 ms | **0,1%**, nessuna in ritardo, ARM **0,3 ms** |
| Inuyasha, H.264 1440x810, MKV da DVD-R | 0,0%, ARM 5,6 ms | **0,0%**, nessuna in ritardo, ARM **0,4 ms** |
| Sega intro, H.264 lossless (lo fa l'ARM) | logo visibile | logo visibile, nessuna in ritardo |
| DivX 576x432, DVD originale con menu, tracce audio e sottotitoli, Video CD | funzionano | funzionano come prima |

## Novità della versione 3.6

La 3.6 porta l'acceleratore H.264 nell'FPGA anche ai video **720p**, **810p** e ai film in formato cinema come **Tears of Steel (1728x720)**, e lo rende più veloce nel 1080p.

- **Acceleratore anche per 720p, 810p e altre larghezze:** fino alla 3.5 l'FPGA ricostruiva solo i video larghi 1920 punti. Ora prende tutti i video H.264 a 8 bit, 4:2:0, progressivi da 1024x400 a 2048x1088. Il core del menu copia poi l'immagine nel framebuffer portandola alla misura dello schermo, con gli stessi punti e le stesse righe che sceglieva l'ARM. Tears of Steel passa dal 29,6% di immagini non mostrate allo 0,0%, e l'ARM da circa 41 ms a 3,8 ms per immagine. Con un core del menu più vecchio il lettore spegne da solo l'acceleratore per queste misure.
- **Video 1440x810 con l'acceleratore:** per esempio gli MKV di Inuyasha. Il core restringe l'immagine a 960x405 con lo stesso restringimento 3:2 del 1080p; all'ARM restano circa 6 ms per immagine invece di 17.
- **FPGA più veloce nel 1080p:** il motore legge le finestre di riferimento del macroblocco successivo mentre calcola quello attuale, legge con una finestra sola i blocchi piccoli vicini con lo stesso vettore e il filtro anti-blocchi scrive due parole per volta in memoria. HTC.mp4 passa da 23,5 a 20,3 ms di lavoro dell'FPGA per immagine (-14%): più margine per le scene pesanti.
- **Partenza più sicura:** con l'acceleratore il lettore prepara 48 immagini prima di partire (prima 24) e tiene sempre liberi 10 posti dell'FPGA; HTC.mp4 non ha più immagini in ritardo all'inizio (prima 6). Senza acceleratore ne prepara 24 (prima 12) e le aspetta anche dopo un salto: un 720p con due salti passa da 5 immagini in ritardo a nessuna.
- **Film più larghi del 16:9 anche senza acceleratore:** quando il video lo decodifica l'ARM, un film 2,40:1 ristretto alla sua finestra resta in YUV (i colori li converte l'FPGA) e il restringimento usa le istruzioni NEON del processore: il disegno di un'immagine passa da 14,3 a 7,8 ms.
- **Nuova immagine** con la scritta Ver. 3.6, mostrata 3 secondi solo quando si avvia lo script mediacenter dagli Scripts (non quando parte un DVD, un Video CD o un Super Video CD).

Il core del menu della 3.6 usa il 78% della logica, il 37% dei blocchi di memoria interna e l'85% dei moltiplicatori dell'FPGA, e rispetta i tempi a 108 MHz a 100 °C e a -40 °C (seed 9 del fitter, margine +0,066 ns). Il lettore e il core vanno aggiornati insieme.

Provata su un MiSTer vero il 29–31 ottobre 2026, su CRT Sony Trinitron (SCART RGB, 480i) e HDMI insieme. Tutte le prove dal menu, con l'audio sempre pulito:

| Prova | Prima | 3.6 |
| --- | --- | --- |
| Tears of Steel, H.264 1728x720 2,40:1, i primi 241 s, con le scene più pesanti, da USB | 29,6% di immagini non mostrate, ARM circa 41 ms per immagine (al limite) | **0,0%**, nessuna in ritardo, nessuna persa dall'FPGA, ARM 3,8 ms |
| One Piece Episodio 938, H.264 1280x720, 156 s | 0,3% (3.5, senza acceleratore) | **0,1%** (nei primi secondi), nessuna in ritardo, nessuna persa dall'FPGA, ARM 1,7 ms |
| Inuyasha, H.264 1440x810, 627 s, dal DVD | 0,2%, 10 in ritardo, ARM 16,9 ms (3.5) | **0,0%**, 2 in ritardo (due pause di lettura del disco), nessuna persa dall'FPGA, ARM 5,6 ms |
| One Piece Episodio 940, H.264 1920x1080, 788 s | 0,3% (3.5) | **0,0%**, nessuna in ritardo, nessuna persa dall'FPGA |
| HTC.mp4, 1080p 29,97: lavoro dell'FPGA per immagine | 23,5 ms (3.5) | **20,3 ms** (-14%), 0,1% di immagini non mostrate |
| HTC.mp4, partenza | 6 immagini in ritardo nei primi secondi | **nessuna** |
| Video 720p decodificato dall'ARM (VisionQuest, prima dell'acceleratore per il 720p) con due salti | 0,5%, 5 in ritardo | **0,2%**, nessuna in ritardo |

Le immagini che il core disegna con l'acceleratore sono state confrontate prima in simulazione con quelle di FFmpeg e del lettore: identiche punto per punto (16 casi di ridimensionamento; Tears of Steel: 210 immagini nel modello e 6 nel motore Verilog).

## Novità della versione 3.5

La 3.5 completa l'acceleratore della 3.0: l'immagine 1080p è più pulita, i video 1080p a 30 immagini al secondo sono fluidi e il menu sopra il video non li rallenta più.

- **Filtro anti-blocchi (deblocking) nell'FPGA:** il core del menu ora fa anche il filtro che l'H.264 usa per nascondere i bordi dei blocchi, e calcola da solo quanto filtrare ogni bordo: all'ARM non costa niente. Spariti i punti viola, verdi e gialli che si vedevano nelle scene veloci con la neve. `MC_NODEBLOCK=1` in `mediacenter.ini` lo spegne (solo per i confronti).
- **1080p a 30 immagini al secondo fluido:** HTC.mp4 (1080p 29,97, 4,5 Mbit/s) passa dal 12,4% di immagini non mostrate della 3.0 allo 0,1%. Il lettore riusa prima le pagine dello schermo, scrive i comandi direttamente nella memoria che legge l'FPGA e tiene 24 immagini decodificate in anticipo; all'inizio e dopo un salto aspetta di averle pronte (al massimo un secondo).
- **Menu sopra il 1080p senza scatti:** la barra, il menu e le scritte del lettore sopra un video accelerato li mescola il core del menu mentre copia l'immagine. Prima lo faceva l'ARM, circa 5 ms per immagine, e a 30 immagini al secondo con il menu aperto qualche immagine veniva scartata. Ora all'ARM restano 0,3 ms.
- **Subito dopo l'accensione il video aspetta la fine dell'avvio:** nei primi 30–40 secondi la MiSTer esegue ancora i suoi script di avvio, e un 1080p partito in quel momento scattava. Ora il lettore mostra "La MiSTer sta finendo l'avvio" con i secondi trascorsi e fa partire il video da solo quando l'avvio è finito (al massimo 60 secondi); B torna indietro. Se la MiSTer è accesa da più tempo il video parte subito. `MC_NOBOOTWAIT=1` toglie l'attesa.
- **Il video ha la precedenza sugli altri programmi** mentre suona; alla fine tutto torna come prima. `MC_NOPRIO=1` la toglie.
- **MiSTer Remote in pausa durante il video:** nei primi minuti dopo l'accensione cataloga i giochi e usava il 20–30% della CPU. Il lettore lo mette in pausa mentre un video suona e lo fa ripartire alla fine. `MC_NOPAUSE=1` lo lascia stare.
- **Diagnosi nel log:** il bitrate del video, i picchi del decoder, il tempo per disegnare ogni immagine, gli altri programmi che usano la CPU e i comandi mescolati dal core.
- **Nuova immagine** con la scritta Ver. 3.5, e il numero della build in basso.

**Fin dove arriva il 1080p.** Con l'acceleratore l'ARM deve ancora leggere il flusso H.264, e il suo lavoro cresce con il bitrate del video. Dalle prove, i limiti per un video fluido sono circa **6 Mbit/s a 30 immagini al secondo**, **8,5–9 Mbit/s a 25** e **9–9,5 Mbit/s a 24**: sono stime ricavate dalle misure, non provate una per una. Oltre, il video va ma con molte immagini non mostrate (un 1080p a 30 immagini al secondo e 11 Mbit/s ne perde circa due su tre; l'audio resta pulito). Per andare oltre l'ARM servirebbe leggere il flusso nell'FPGA: è un obiettivo per la versione 4.0.

Provata su un MiSTer vero il 25–28 ottobre 2026, su CRT Sony Trinitron (SCART RGB, 480i) e HDMI insieme:

| Prova | Risultato |
| --- | --- |
| HTC.mp4, 1080p 29,97, 4,5 Mbit/s, 147 s, con il menu aperto più volte | 0,1% di immagini non mostrate (3.0: 12,4%), nessuna immagine persa dall'FPGA; menu pulito su HDMI e CRT |
| HTC.mp4 subito dopo l'accensione | Attesa della fine dell'avvio di 18 s, poi 0,3% di immagini non mostrate (senza attesa: 6,8%) |
| One Piece Episodio 940, 1080p 23,976 | 0,3% di immagini non mostrate, ARM 7,9 ms per immagine in media |
| Scene con la neve di HTC.mp4 | Spariti i punti colorati che si vedevano senza il filtro anti-blocchi |
| 1080p 29,97 a 6 Mbit/s | 0,3–1,4% di immagini non mostrate secondo la prova: è il limite a 30 immagini al secondo |
| 1080p 29,97 a 11 Mbit/s | 64,7% di immagini non mostrate, audio pulito: oltre il limite |
| 720p H.264, One Piece Episodio 938, 166 s | 0,3% di immagini non mostrate, come nella 3.0 (senza acceleratore) |
| DVD PAL, Star Wars Episodio III | 576i 50 Hz sul CRT, menu e film come nella 3.0 |

I dettagli tecnici sono nella [scheda tecnica dell'acceleratore](docs/SCHEDA_TECNICA_ACCELERATORE_IT.md).

## Novità della versione 3.0

La 3.0 riproduce i video **1080p H.264** fluidi, su HDMI e su CRT: l'FPGA del MiSTer aiuta l'ARM a decodificarli.

- **Acceleratore H.264 nell'FPGA:** il core del menu contiene un motore che ricostruisce le immagini dei video H.264. L'ARM legge il file e decifra il video (la parte che solo un processore sa fare bene), poi manda all'FPGA i comandi di ogni immagine; l'FPGA ricostruisce l'immagine nella sua memoria e la copia da sola nel framebuffer. Prima l'ARM impiegava circa 44 ms per immagine, più del tempo disponibile (41,7 ms a 24 immagini al secondo); ora gliene bastano in media 5–15.
- **1080p fluido:** One Piece 1920x1080 a 23,976 immagini al secondo, nei tratti senza salti, ha 240 immagini mostrate su 240 ogni 10 secondi, contro circa il 14% di immagini non mostrate della 2.8. Panoramiche orizzontali e verticali fluide su HDMI e CRT.
- **Anche nel formato 4:3 con Start:** l'FPGA restringe l'immagine a 1280 punti (Auto e gli altri formati) o a 960 (4:3), e il cambio di formato durante il film non spegne l'acceleratore.
- **Quando si usa:** solo per i video H.264 a 8 bit, 4:2:0, progressivi, larghi 1920 punti. Tutto il resto (DVD, Video CD, DivX, 720p, H.264 interlacciato o a 10 bit, HEVC) va come nella 2.8, con il decoder dell'ARM. Se l'acceleratore trova un problema torna da solo al decoder normale dallo stesso punto del film, e lo scrive nel log. `MC_NOACC=1` in `mediacenter.ini` lo spegne.
- **Diagnosi nel log:** ogni 10 secondi una riga `diag acceleratore` dice quante immagini sono state mandate e disegnate, i tempi dell'ARM e dell'FPGA, l'attesa della memoria e le immagini in ritardo o perse.
- **Chiavetta USB elencata una volta sola:** se il sistema monta la stessa chiavetta su due cartelle (`/media/usb0` e `/media/usb1`), l'elenco delle sorgenti la mostra una volta sola.
- **Video CD giusto sul CRT:** i Video CD da disco ora li riproduce lo stesso lettore dei Super Video CD (FFmpeg). Sul CRT l'immagine 4:3 occupa tutto lo schermo, senza le bande nere ai lati che comparivano prima, i dischi PAL vanno a 576i 50 Hz e con Start si apre il riquadro Formato. Menu del disco e capitoli funzionano come prima. `MC_VCD_OLD=1` in `mediacenter.ini` rimette il vecchio lettore.
- **Nuova immagine** con la scritta Ver. 3.0 1080 P, mostrata 3 secondi solo quando si avvia lo script mediacenter a mano (non quando parte un DVD, un Super Video CD o un Video CD).

Il motore non ha ancora il filtro anti-blocchi (deblocking) dell'H.264: come già nella 2.8 per il 1080p, l'immagine è quella della modalità leggera. Il filtro è il prossimo passo.

Provata su un MiSTer vero il 24 ottobre 2026, su CRT Sony Trinitron (SCART RGB, 480i 59,94 Hz) e HDMI insieme, con One Piece Episodio 940 1080p H.264:

| Prova | Risultato |
| --- | --- |
| Riproduzione continua, 238 s | 5724 immagini disegnate dall'FPGA, nessuna persa né in ritardo; ARM in media 5–13 ms per immagine |
| Prova lunga con salti avanti e indietro, 449 s | 10365 immagini mostrate; nei tratti senza salti 240 su 240 ogni 10 secondi; le poche non mostrate sono tutte subito dopo i salti |
| Cambio di formato con Start (Auto, 16:9, 4:3 e ritorno) | Fluido in tutti i formati, l'acceleratore resta acceso; su 265 s con salti e cambi il 2,6% di immagini non mostrate (attorno ai salti) |
| Scene pesanti (panoramiche, esplosioni) | FPGA al lavoro circa 30 ms per immagine su 41,7, nessuna immagine in ritardo |
| DVD e DivX dopo l'aggiornamento | Come nella 2.8 (l'acceleratore non si accende) |
| Chiavetta USB montata due volte | Elencata una volta sola |
| Video CD PAL da disco sul CRT | Immagine 4:3 a tutto schermo senza bande laterali, riquadro Formato con Start funzionante |

Alla prima riproduzione dopo l'accensione i primi secondi possono scattare un poco (il file viene letto per la prima volta dalla SD); dalla seconda volta no.

## Novità della versione 2.8

La 2.8 dà a ogni film il suo formato giusto sul CRT e permette di cambiarlo durante la visione.

- **Formato giusto per ogni film sul CRT:** il core del menu mette le bande nere alla proporzione vera dell'immagine (4:3, 16:9, 1,85:1, 2,35:1 e le altre), non più solo al 16:9. Le immagini più strette del 4:3 hanno le bande ai lati.
- **Formato e Pan & scan in Regola CRT:** due voci nuove. **Formato**: Auto (quello che dichiara il disco o il file), Pieno (stirato senza bande), 4:3, 16:9, Anamorfico 2,35:1, Cinema 1,85:1; vale anche per l'HDMI. **Pan & scan** (solo CRT): l'immagine riempie l'altezza e i lati vengono tagliati. Si salvano in `mediacenter.ini` (`MC_CRT_ASPECT`, `MC_CRT_PANSCAN`).
- **Riquadro Formato durante il film:** premi **Start** mentre il film va e compare il riquadro Formato. Con ◄ ► (o ▲ ▼) cambi formato e l'immagine cambia subito, su CRT e HDMI; **A**, **Start** o **B** lo chiudono, e si chiude da solo dopo 6 secondi. La scelta resta salvata. Le voci sono Auto, 4:3, 16:9, Cinema 1,85:1, Anamorfico 2,35:1, Pieno e Pan & scan.
- **Elenchi a 720 punti:** gli elenchi e Regola CRT ora usano un'immagine di 720x576 (PAL) o 720x480 (NTSC), la risoluzione giusta per il CRT. Le scritte restano al centro, nei 640 punti di prima, quindi le regolazioni del CRT non cambiano.
- **Corretto: banda colorata in alto sul CRT.** Se il Main rispondeva in ritardo, per esempio subito dopo un cambio di Modo 15 kHz, il lettore passava al disegno di riserva per tutta la sessione e sopra al film poteva restare una banda azzurra o gialla. Ora riprova al video successivo, aspetta di più dopo un cambio di modo e fuori dal film dipinge sempre il nero.
- **1080p:** mentre il lettore riproduce, il Main resta fermo e lascia i due core dell'ARM al decoder; per i video 1920x1080 il core del menu copia da solo l'immagine nel framebuffer (zero-copy, `MC_NOZC=1` lo spegne). Nella 2.8 il 1080p era ancora sconsigliato (circa il 14% di immagini non mostrate): la 3.0 lo rende fluido con l'acceleratore H.264 nell'FPGA.

Provata su un MiSTer vero il 23 e 24 ottobre 2026, su CRT Sony Trinitron (SCART RGB) e HDMI insieme: DVD di prova della geometria con i cerchi rotondi in 4:3 e in 16:9; bande nere corrette anche dopo i cambi di Modo 15 kHz; riquadro Formato durante il film ed elenchi a 720x480; One Piece 1080p con circa il 14% di immagini non mostrate.

## Novità della versione 2.7

La 2.7 porta l'uscita per il CRT allo standard di un vero lettore DVD.

- **CRT a 720 punti, come un lettore DVD:** l'uscita a 15 kHz ora lavora a 13,5 MHz con 720 punti per riga, lo standard dei DVD (ITU-R BT.601). Un DVD arriva al CRT punto per punto, senza essere ristretto; le altre larghezze vengono adattate con un filtro orizzontale che fonde i punti vicini. Gli elenchi restano larghi 640 punti, al centro, con le scritte intere.
- **Comandi del lettore dentro il bordo rosso:** la riga dei comandi, la barra di stato e le domande a schermo restano dentro l'area segnata dal bordo rosso di Regola CRT; se la riga dei comandi non ci sta va su due righe. Il video resta a 720 punti pieni.
- **Modo 15 kHz Auto dagli fps del video:** in Auto il lettore sceglie lo standard dalla velocità del video: 25 o 50 immagini al secondo escono a 576i 50 Hz (PAL), 23,976, 29,97 o 59,94 a 480i 60 Hz (NTSC). I video escono sempre interlacciati, con tutte le righe. I modi fissi scelti in Regola CRT valgono come prima.
- **DVD in YUV:** anche i colori dei DVD ora li converte l'FPGA, come per i file. Sottotitoli e pulsanti dei menu vengono disegnati direttamente in YUV. L'ARM lavora meno: circa 4–6 ms per immagine. Con `MC_NOYUV=1` si torna al disegno in RGB.
- **Video 720p a piena risoluzione:** i video H.264 a 1280x720 ora usano tutte le 720 righe (prima 360, ingrandite dallo scaler). Le scritte sono più nitide su HDMI e su CRT, e il video resta fluido. Solo i video oltre le 720 righe (1080p) usano ancora metà delle righe.
- **DVD dopo un video 720p:** un DVD riprodotto dopo un video 720p, senza riavviare lo script, partiva a metà risoluzione (720x288). Ora parte sempre a 720x576 (PAL) o 720x480 (NTSC).
- **Immagine di MMC all'avvio:** quando apri lo script **mediacenter** compare per 3 secondi l'immagine di MMC (un tasto la salta; `MC_SPLASH=0` in `mediacenter.ini` la spegne). Con un disco inserito il lettore parte subito.
- **`MC_FIELDS=1` consigliato con il CRT:** vedi [Impostazioni del lettore](#4-impostazioni-del-lettore-facoltative).

Provata su un MiSTer vero il 19 e 20 ottobre 2026, su CRT Sony Trinitron (SCART RGB) e HDMI insieme: Star Wars Episodio III e Shrek 2 PAL con menu e comandi dentro il bordo rosso; Star Wars in YUV con 4454 immagini e nessuna saltata; MP4 H.264 720p a 23,976 fps a 1280x720 pieni, 9528 immagini e una sola non mostrata (0,1%), con scritte perfette sul CRT a 480i; DVD dopo il 720p di nuovo a 720x576.

## Novità della versione 2.6

- **Video più larghi dello schermo molto più fluidi:** un MKV H.264 a 1440x810 perdeva il 63,8% delle immagini, ora l'1,4%. Il lettore restringe l'immagine mentre la copia, senza convertire i colori: la conversione la fa l'FPGA, come per i video a 720p.
- **Ritorno da un gioco PSX (o di un'altra console) con il Main di Physical Disc:** se il menu è rimasto al Main di Physical Disc, lo script **mediacenter** lo riconosce e rimette al suo posto il Main di MMC. Come funziona in [Dopo un gioco con il Main di Physical Disc](#dopo-un-gioco-con-il-main-di-physical-disc).
- **Pubblicità e trailer dei DVD senza immagine:** su alcuni DVD (per esempio Shrek 2) dopo la scelta della lingua si sentivano l'audio e i sottotitoli dei trailer, ma l'immagine restava ferma sul menu. Dopo un pezzo del disco con solo audio, il lettore scartava tutte le immagini come "troppo avanti". Ora le mostra a tempo con l'audio. La stessa correzione fa ripartire bene l'animazione dei menu dal secondo giro in poi.
- **Diagnosi delle immagini:** per 30 secondi dopo ogni salto o cambio di parte del disco, il log scrive ogni secondo quante immagini arrivano, quante vengono mostrate e quante scartate, con il motivo.
- Nel pacchetto c'è anche `MMC_MiSTer_ini.txt`, con le righe da copiare in `MiSTer.ini`.

Provata su un MiSTer vero il 18 ottobre 2026: MKV 1440x810 fluido (3763 immagini, 44 non mostrate); Shrek 2 PAL su CRT con le pubblicità visibili (1775 immagini, 2 saltate); Star Wars Episodio III con menu, capitoli e cambi audio come nella 2.5; gioco PSX e poi script mediacenter con il core MMC di nuovo sul CRT.

## Novità della versione 2.5

La 2.5 è dedicata soprattutto ai televisori CRT e ai DVD.

- **Regola CRT:** una nuova schermata, l'ultima voce dello script **mediacenter**, adatta l'immagine al tuo CRT senza aprire il televisore. Regola **Larghezza**, **Posizione orizzontale**, **Altezza**, **Posizione verticale**, **Modo 15 kHz** e **Filtro tremolio**, e mostra la risoluzione **Misurata** sull'uscita. Dettagli in [Regola CRT](#regola-crt-geometria). Questa funzione è stata possibile grazie al lavoro di Umberto Parisi dei [Beceri Videoludici](https://youtube.com/@rmonic79_ibecerivideoludici) (vedi [Ringraziamenti](#ringraziamenti)).
- **DVD interlacciati veri sul CRT:** il core del menu cambia immagine solo all'inizio di un semiquadro. I DVD PAL a 576i 50 Hz e gli NTSC a 480i 60 Hz scorrono fluidi, senza righe che saltano e senza immagini spezzate.
- **Elenchi disegnati per il CRT:** l'elenco dei file e Regola CRT sono disegnati a 640 punti con le righe del modo del CRT, con titoli e voci in grassetto. Le scritte restano intere e leggibili anche a 15 kHz.
- **Filtro tremolio** nel core FPGA: le scritte bianche sottili non sfarfallano più sull'uscita interlacciata.
- **Comandi e sottotitoli leggibili sul CRT:** caratteri più grandi, comandi su due righe con una riga per audio e sottotitoli, e i sottotitoli si spostano sopra i comandi quando sono visibili.
- **Righe di diagnosi nel log** (`mediacenter: diag ...`): per ogni scatto dicono quante immagini sono saltate e perché (lettura del disco, decodifica, disegno, audio). Servono a capire i problemi dalle vostre prove. `MC_DIAG=0` in `mediacenter.ini` le spegne.

Correzioni:

- **CRT dopo un gioco:** tornando al menu dopo un core, il MiSTer caricava il menu di serie e il CRT mostrava solo fruscio o l'avviso "modify MiSTer.ini" fino allo spegnimento. Ora il Main di MMC ricarica sempre il suo core del menu.
- **DVD sul CRT con righe che saltavano e immagini spezzate** ogni 10-15 secondi: corretto nel core, che usa l'indirizzo della nuova pagina solo quando è stabile, e nel lettore.
- **Cambio della traccia audio** dal 5.1 al commento a 2 canali: l'immagine si fermava per circa 5 secondi. Ora il video non aspetta mai e il nuovo audio parte dal punto del film.
- **DVD avviato dallo script mediacenter** più lento (18% di immagini saltate): ora il lettore usa tutti e due i core dell'ARM, comunque venga avviato.
- **Piccoli scatti durante il film** (100-200 ms): il lettore chiedeva lo stato del DVD a libdvdnav mentre questa leggeva il disco, e restava fermo ad aspettare. Ora lo stato lo copia chi legge il disco.
- **Menu dei DVD:** la scelta dei capitoli non scatta più, perché i pulsanti evidenziati vengono preparati una volta sola invece che a ogni immagine. Le scritte del menu appaiono subito e complete, invece che al secondo giro della musica: il lettore fa uscire dal decodificatore l'ultima immagine del menu appena il disco segnala la fine della sequenza video, come fanno i lettori da tavolo.
- **Tasti del joypad scritti sopra il menu del DVD:** la console di Linux ora resta nascosta mentre il lettore è aperto.
- **Disco che ripartiva da solo** dopo stop e uscita: il Main ignora il disco nel lettore finché non viene tolto.

Provata su un MiSTer vero il 17 e 18 ottobre 2026, su CRT Sony Trinitron via SCART RGB (anche su un secondo CRT): DVD PAL protetto con menu, scelta dei capitoli e tre tracce audio con il commento; 3709 immagini di film con solo 3 saltate; DivX e MP4.

## Novità della versione 2.1

- **Uscita a 15 kHz per i CRT funzionante:** il video del lettore ora arriva al televisore CRT dalla VGA analogica (provato con cavo SCART RGB su un Trinitron). Con la 2.0 sul CRT si vedeva solo lo sfondo del menu, perché il Main non avvisava il core del menu che c'era un'immagine da mostrare.
- **Main aggiornato** al Main ufficiale del MiSTer del 16 ottobre 2026: correzioni per l'HDMI (riconoscimento del televisore, `vsync_adjust=2`) e tutte le novità per gli altri core.
- Con `vga_scaler=0` non compare più l'avviso "If you see this, then you need to modify MiSTer.ini" sopra il lettore.

Correzioni:

- **CRT senza immagine:** con la 2.0, sull'uscita VGA senza scaler si vedeva solo il fruscio del menu. Il Main scriveva in modo sbagliato il bit che dice al core "c'è un'immagine di Linux da mostrare" (errore del Main ufficiale, corretto il 1° ottobre 2026). Ora il core lo riceve e porta il video al CRT.
- **DivX tagliati a destra su HDMI:** un video 576x432 veniva raddoppiato a 1152 punti, ma con un televisore a 720p il riquadro 4:3 è largo 960 punti e lo scaler, in questa modalità, non sa rimpicciolire: si vedevano solo i primi 960 punti. Ora il lettore prepara l'immagine già della misura del riquadro.
- **Avviso sopra il lettore:** il Main ufficiale mostra sulla VGA un avviso quando c'è il framebuffer di Linux e lo scaler è spento, perché il menu di serie non sa mostrarlo. Il core di MMC invece lo mostra, quindi l'avviso con MMC non compare più.

Provata su un MiSTer vero (16 ottobre 2026): DVD e DivX su HDMI a 720p e su CRT a 15 kHz interlacciato, sia con il Main ufficiale precedente sia con l'ultimo Main ufficiale installato come `/media/fat/MiSTer`, quello usato dagli altri core.

## Come funziona (parte tecnica)

Il MiSTer ha due parti: un processore **ARM** Cortex-A9 a due core a 800 MHz, con Linux, e un'**FPGA** che genera le uscite video. MMC divide il lavoro così: l'ARM legge e decodifica, l'FPGA mostra. Solo per i video H.264 1080p, dalla 3.0, l'FPGA fa anche la parte più pesante della decodifica.

### Lato ARM

**Il Main (`MiSTer_MediaCenter`)** è il Main del MiSTer con in più il riconoscimento dei dischi:

- quando inserisci un disco lo esamina una volta: DVD-Video, Video CD, Super Video CD e DVD dati con file video li apre con il lettore, i giochi li avvia con il core della console;
- riceve dal lettore i comandi `fb_cmd3` (formato e dimensioni del framebuffer, pagina da mostrare, Regola CRT, modo a 15 kHz) e li passa all'FPGA;
- misura il segnale che esce davvero dal core e lo scrive in `/tmp/mediacenter_crt`;
- se trova caricato il menu di serie, per esempio tornando da un gioco, ricarica il core di MMC.

**Il lettore (`mediacenter`)** è un programma unico per dischi e file, che usa tutti e due i core dell'ARM:

- un thread legge il disco: i DVD con libdvdnav e libdvdcss (menu, pulsanti, capitoli, fermi immagine), i Video CD e Super Video CD direttamente dai settori;
- FFmpeg decodifica il video (MPEG-1, MPEG-2, MPEG-4, H.264…) in un thread a parte, e l'audio (AC3, DTS, MPEG, AAC…);
- l'audio va all'uscita audio del MiSTer, e il video si regola sull'orologio dell'audio per restare sincronizzato;
- nei DVD interlacciati il lettore fonde i due semiquadri di ogni immagine (con `MC_FIELDS=1` li tiene separati: il CRT li riceve intatti e sull'HDMI li fonde lo scaler del Main);
- sottotitoli, pulsanti dei menu DVD e comandi a schermo vengono disegnati sopra l'immagine;
- ogni immagine, DVD compresi, viene copiata nel framebuffer, una zona della memoria DDR condivisa con l'FPGA, in formato YUV 4:2:2, senza convertire i colori.

Il framebuffer ha tre pagine: l'ARM scrive la prossima immagine in una pagina mentre l'FPGA ne mostra un'altra, poi dice al Main quale mostrare (`fb_cmd3 page`). Con un video H.264 a 720p l'ARM impiega circa 30 ms per decodificare un'immagine e 5,5 ms per copiarla, su 41,7 ms disponibili a 24 immagini al secondo.

### Lato FPGA (core `menu_mediacenter.rbf`)

È il core del menu del MiSTer con due aggiunte, che leggono lo stesso framebuffer dalla memoria DDR:

- **HDMI:** lo scaler del MiSTer porta l'immagine in YUV fino all'uscita, la converte in RGB alla fine e la ingrandisce alla risoluzione del televisore (`video_mode`) con le proporzioni giuste. La conversione dei colori nell'FPGA toglie all'ARM circa 16 ms per immagine.
- **CRT a 15 kHz (modulo `mc_out`):** genera da solo il segnale per il CRT, indipendente dall'HDMI, a 13,5 MHz con 720 punti per riga come un lettore DVD: 576i o 480i per i video, secondo il DVD PAL o NTSC o gli fps del file, oppure 288p o 240p se forzati in Regola CRT. Converte i colori, porta l'immagine a 720 punti (i DVD punto per punto, le altre larghezze con un filtro che fonde i punti vicini), aggiunge le bande nere ai film 16:9 e applica Regola CRT ridisegnando l'immagine nel nuovo riquadro senza toccare il sincronismo, così il CRT non perde mai l'aggancio. Cambia pagina solo all'inizio di un semiquadro e solo quando l'indirizzo è stabile, così l'immagine non si spezza. Il filtro tremolio fa la media di ogni riga con quella sotto.

- **Acceleratore H.264 (moduli `mc_acc`, `acc_engine`, `mc_zc`, dalla 3.0):** per i video H.264 in alta definizione (dalla 3.6 da 1024x400 a 2048x1088: 720p, 810p, 1080p) FFmpeg sull'ARM legge il video (CABAC, vettori di movimento, coefficienti) ma non ricostruisce le immagini: scrive per ogni immagine i comandi del motore (circa 1 MB) in un anello di memoria. Il motore nell'FPGA, a 108 MHz, li legge dalla memoria DDR e ricostruisce le immagini (trasformata inversa, predizione intra, compensazione del movimento con i pesi delle immagini B) in 64 posti da 4 MB della memoria; poi il blocco zero-copy porta l'immagine alla misura dello schermo (restringe il 1080p a 1280 o 960 punti, ricampiona le altre misure) e la scrive nel framebuffer in YUV. L'ARM non tocca più i pixel. Con il core 3.0 il core del menu usa il 55% della logica, il 17% della memoria interna e l'85% dei moltiplicatori dell'FPGA. Il funzionamento completo, per chi vuole modificarlo o migliorarlo, è nella [scheda tecnica dell'acceleratore](docs/SCHEDA_TECNICA_ACCELERATORE_IT.md) ([English](docs/TECHNICAL_SHEET_ACCELERATOR_EN.md)).
- **Lettore CABAC nell'FPGA (moduli `acc_parse`, `cab_dec`, dalla 4.0):** per i video CABAC l'ARM non legge più il video: scrive nell'anello solo i byte compressi di ogni slice (comando A6, 10-20 KB per immagine). `acc_parse` li legge a 85,7 MHz e genera gli stessi comandi che prima scriveva l'ARM; il motore ora gira a 100 MHz, il resto del core a 108 MHz. Il lettore usa il CABAC nell'FPGA solo se il core lo dichiara (bit 22 della parola 20); i video CAVLC, una slice rovinata (fino alla prossima IDR) o `MC_NOCABAC=1` fanno tornare il lavoro all'ARM come nella 3.6. Il core 4.0 usa il 94% della logica, il 43% della memoria interna e il 74% dei moltiplicatori.

Le due uscite funzionano insieme: la stessa immagine va all'HDMI e alla VGA nello stesso momento. L'audio è uno solo e arriva insieme all'HDMI, all'uscita analogica e a quella ottica.

L'FPGA non ha spazio per un decodificatore H.264 completo: per questo divide il lavoro con l'ARM, che legge il video, e solo per l'H.264 a 8 bit progressivo da 1024x400 a 2048x1088 (720p, 810p, 1080p). Gli altri video li decodifica tutti l'ARM.

## Novità della versione 2.0

- **Colori convertiti dall'FPGA:** il core del menu converte i colori da YUV a RGB, lavoro che prima faceva l'ARM. I video MP4 in H.264 a 720p ora sono fluidi: le immagini non mostrate scendono dal 10% a circa il 2%.
- **Audio e video sincronizzati:** il video aspetta l'audio quando serve, con un piccolo rallentamento invece di uno scatto. Il cambio della traccia audio durante il film (per esempio da 5.1 a commento stereo) avviene senza interruzioni.
- **Super Video CD:** dischi con i menu PBC, e ora anche immagini `.bin` + `.cue` copiate sulla SD.
- **Uscita VGA a 15 kHz per i CRT** dal core del menu, insieme all'HDMI.
- **Convivenza con il Main di Physical Disc:** i giochi su disco ora li gestisce il Main di Physical Disc dentro i core delle console; MMC si occupa di dischi video e file.
- **File di impostazioni** `/media/fat/linux/mediacenter.ini` per regolare il lettore senza toccare gli script.
- I video più larghi dello schermo (per esempio 1440x810) ora si vedono interi, ristretti alla larghezza dello schermo.

## Convivenza con MiSTer Physical Disc

MMC funziona insieme al Main di [MiSTer Physical Disc](https://github.com/Anime0t4ku/Main_MiSTer_Physical_Disc) di Anime0t4ku (`MiSTer_Physical-CD`), da installare a parte. Ognuno fa la sua parte:

| Chi | Dove lavora | Cosa fa |
| --- | --- | --- |
| **MiSTer MediaCenter** | Nel menu del MiSTer | Riconosce il disco inserito. DVD-Video, Video CD, Super Video CD e DVD dati li apre con il lettore; i giochi li avvia con il core di `_Physical Disc Cores` |
| **MiSTer Physical Disc** | Dentro i core delle console | Legge il disco del gioco: subcanale Q, protezione LibCrypt della PSX, CD+G per il karaoke sul Mega CD, immagini CHD |

Il MiSTer passa da un Main all'altro da solo, secondo le righe `main=` di `MiSTer.ini`.

### Configurazione per usarli insieme

Servono tutti e due i Main nella cartella principale della SD:

| File | Da dove |
| --- | --- |
| `/media/fat/MiSTer_MediaCenter` | Da questo progetto ([Releases](../../releases)) |
| `/media/fat/MiSTer_Physical-CD` | Da [MiSTer Physical Disc](https://github.com/Anime0t4ku/Main_MiSTer_Physical_Disc/releases) |

Poi in `/media/fat/MiSTer.ini` aggiungi queste righe (se le sezioni ci sono già, correggi solo la riga `main=`):

```ini
; Menu del MiSTer: MiSTer MediaCenter riconosce i dischi
; e apre DVD, Video CD, Super Video CD e file video
[menu]
main=MiSTer_MediaCenter
PHYSICAL_DISC_BOOT=1

; Core dei giochi su disco (_Physical Disc Cores): il Main
; di Physical Disc legge il disco (PSX, Saturn, Mega CD...)
[A0CD-*]
main=MiSTer_Physical-CD
```

Riavvia il MiSTer. Da quel momento:

1. nel menu lavora MiSTer MediaCenter: inserisci un DVD o un Video CD e parte il lettore; inserisci un gioco e MMC avvia il core giusto;
2. appena parte il core del gioco, il MiSTer passa da solo al Main di Physical Disc, che legge il disco;
3. quando esci dal gioco e torni al menu, il MiSTer torna da solo a MiSTer MediaCenter (se a volte non succede, vedi [Dopo un gioco con il Main di Physical Disc](#dopo-un-gioco-con-il-main-di-physical-disc)).

Attenzione:

- ogni sezione accetta **una sola** riga `main=`: se ce ne sono due vale solo l'ultima, quindi non mettere i due Main nella stessa sezione;
- se il file del Main di Physical Disc sulla SD ha un altro nome, scrivi quello dopo `main=`;
- senza la sezione `[A0CD-*]` i giochi partono ma il disco non viene letto;
- `PHYSICAL_DISC_BOOT=1` è facoltativo: fa partire all'accensione il disco già nel lettore;
- le opzioni del Main di Physical Disc (per esempio `MEGACD_SUBCODE_LOG`) vanno nella sezione `[A0CD-*]`.

Le altre impostazioni sono spiegate in [Installazione](#3-modifica-mediafatmisterini).

Se inserisci un DVD mentre sei in un gioco, esci al menu del MiSTer: lì MMC lo riconosce e lo fa partire.

### Dopo un gioco con il Main di Physical Disc

A volte, uscendo da un gioco (per esempio un gioco PSX con OSD → **Reset/Exit**), il menu resta al Main di Physical Disc invece di tornare a MiSTer MediaCenter. Il Main di Physical Disc carica il menu normale del MiSTer, senza la parte di MMC per il CRT. Te ne accorgi così: sul televisore HDMI si vede il menu, mentre sul CRT compare l'avviso "If you see this, then you need to modify MiSTer.ini".

Dalla versione 2.6 lo script **mediacenter** se ne accorge da solo:

1. lanci **mediacenter** da **Scripts** come sempre;
2. se nel menu sta lavorando un altro Main, lo script scrive per qualche secondo "Riavvio il Main di MiSTer MediaCenter", chiude quel Main e avvia `MiSTer_MediaCenter`;
3. il Main di MMC ricarica il suo core del menu e il CRT torna a posto;
4. **lancia di nuovo mediacenter da Scripts**: questa seconda volta il lettore parte normalmente, sia in HDMI sia sul CRT.

Serve solo questo secondo avvio, nient'altro: niente riavvii del MiSTer e niente modifiche a `MiSTer.ini`. Lo script lo fa solo se in `MiSTer.ini`, nella sezione `[menu]`, c'è `main=MiSTer_MediaCenter`. Nel file `/tmp/mediacenter_main.log` resta la riga `script: menu run by ...` con il Main che ha trovato.

## Cosa riproduce

| Disco o file | Come si avvia | Funzioni |
| --- | --- | --- |
| DVD-Video, anche originali protetti (CSS) | Parte da solo quando inserisci il disco | Menu del disco, capitoli, tracce audio, sottotitoli, avanti e indietro veloce |
| Video CD 1.0, 1.1 e 2.0 | Parte da solo quando inserisci il disco | Menu PBC, capitoli, canale audio |
| Super Video CD | Parte da solo quando inserisci il disco | Menu PBC, capitoli, tracce audio, avanti e indietro veloce |
| Immagini di Super Video CD `.bin` + `.cue` | Da **Scripts → Mister_Media_Center**, aprendo il file `.cue` | Come il disco, con i menu |
| DVD dati (DVD-R o DVD+R) con DivX, MP4, MP3… | Quando inserisci il disco si apre da solo l'elenco dei file | Come per i file |
| Video DivX, Xvid, MP4, MKV, MPEG e VOB | Da **Scripts → Mister_Media_Center**, scegliendo SD, USB o rete | Tracce audio, sottotitoli testo (file `.srt`, `.ass`, `.vtt` esterni e tracce dentro MKV e MP4), capitoli (o salti di 60 secondi), avanti e indietro veloce |
| Immagini DVD `.iso` e cartelle `VIDEO_TS` | Da **Scripts → Mister_Media_Center** | Come un DVD |
| Musica MP1, MP2, MP3, Ogg, Opus, FLAC, WAV e AAC; moduli tracker MOD, XM, S3M, IT (e MED, MTM, 669, OKT, STM...) | Da **Scripts → Mister_Media_Center** | I brani di una cartella si ascoltano di seguito, come un album |
| CD audio (anche CD Extra) e immagini `.bin`/`.cue` audio | Parte da solo nella schermata audio di `mediacenter` (oppure con il core indicato in `AUDIOCD=` o con [MiSTer Hi-Fi](https://github.com/Anime0t4ku/MiSTer_Hi-Fi)) | Brani di seguito senza pause, nomi dal CD-Text, ◄► brano, L/R veloce |
| Film, serie e musica di un server [Jellyfin](https://jellyfin.org) (per esempio sul Mac o sul PC) | Da **Scripts → Mister_Media_Center → Jellyfin** | Il file originale arriva così com'è: acceleratore FPGA, CRT, schermata audio, sottotitoli e tracce audio come per un file sulla SD; riprende dal punto lasciato |
| Canali TV in diretta via internet (IPTV), dalle liste M3U gratuite | Da **Scripts → Mister_Media_Center → IPTV** (dalla 4.7) | Gruppi di canali, ◄► canale precedente/successivo, tracce audio, acceleratore FPGA per il 720p e il 1080p, sintonizzazione che tiene solo i canali che si vedono bene, numeri dei canali, preferiti. Vedi [IPTV](#iptv) |
| Video che stanno su un sito internet, con un link http o https | Da **Scripts → Mister_Media_Center → Video da internet** (dalla 4.8) | Il link si incolla sul telefono e il video parte sulla TV; pausa e stop anche dal telefono, ultimi 30 link da riaprire con il pad. Vedi [Video da internet](#video-da-internet) |
| Giochi PSX, Saturn, Mega CD, PC Engine CD… | Partono da soli, con i core di `_Physical Disc Cores` | Gestiti dal Main di Physical Disc |

I CD-R con file DivX o MP3 non partono da soli: si aprono da **Scripts → Mister_Media_Center → Disco nel lettore**.

### Jellyfin

MMC si collega a un server [Jellyfin](https://jellyfin.org) della rete di casa, quello ufficiale, installato per esempio sul Mac o sul PC dove tieni film e musica. La voce **Jellyfin** è nell'elenco delle sorgenti.

- **Il server:** MMC lo cerca da solo nella rete. Se non lo trova, scrivi il suo indirizzo in `mediacenter.ini`, per esempio `MC_JELLYFIN=http://192.168.0.10:8096`.
- **L'accesso, la prima volta:** MMC mostra un codice di 6 cifre. In Jellyfin sul computer apri **Profilo → Quick Connect** e scrivi il codice. Quick Connect si accende in **Pannello di controllo → Generale**. In alternativa scrivi utente e password in `mediacenter.ini` (`MC_JELLYFIN_USER`, `MC_JELLYFIN_PASS`). La chiave che Jellyfin dà a MMC resta in `/media/fat/linux/mediacenter_jellyfin.cfg`: cancellalo per scollegare la MiSTer.
- **Cosa arriva:** il file originale, se MMC lo legge (H.264 fino a 1920x1080 a 8 bit, MPEG-2, DivX/Xvid, VC-1, con audio AC3, DTS, AAC, MP3, FLAC…). Solo i formati che MMC non legge (HEVC/H.265, AV1, VP9, H.264 a 10 bit, 4K, audio TrueHD) li converte il server in H.264 con audio AC3: 1080p a 8 Mbit/s per i video fino a 25 immagini al secondo, 720p a 6 Mbit/s per quelli più veloci (oltre i 30 fps portati a 30). Per convertire serve un computer abbastanza potente.
- **Il server:** per installarlo e configurarlo segui la [documentazione ufficiale di Jellyfin](https://jellyfin.org/docs/general/installation/), con la pagina per il [Mac](https://jellyfin.org/docs/general/installation/macos). Per convertire con la scheda video del computer vedi [Hardware Acceleration](https://jellyfin.org/docs/general/post-install/transcoding/hardware-acceleration/).
- **Continua a guardare:** MMC dice a Jellyfin dove ti sei fermato. Riaprendo il titolo chiede se riprendere da lì, e la stessa posizione la vedi anche in Jellyfin sul computer.

### IPTV

MMC riceve i canali TV che le emittenti trasmettono in diretta su internet, dalle liste di canali in formato **M3U**. La voce **IPTV** compare nell'elenco delle sorgenti appena c'è almeno una lista o un canale preferito (con `MC_IPTV=0` nel `mediacenter.ini` non compare mai).

**Dove vanno le liste:**

- nella cartella `/media/fat/IPTV` della SD: ogni file `.m3u` o `.m3u8` è una lista;
- oppure in `mediacenter.ini`, con file o indirizzi http/https separati da `;`, per esempio `MC_IPTV=https://esempio.it/lista.m3u;/media/usb0/mia.m3u`. MMC scarica di nuovo la lista ogni volta che la apri. Una riga del `mediacenter.ini` può essere lunga al massimo 255 caratteri: bastano due indirizzi come quelli qui sotto; per averne di più scarica le liste nella cartella.

**Liste gratuite:** si trovano liste pubbliche con i canali che le emittenti trasmettono gratis e in chiaro su internet. Due raccolte molto usate, per l'Italia:

- [Free-TV/IPTV](https://github.com/Free-TV/IPTV), lista Italia: `https://raw.githubusercontent.com/Free-TV/IPTV/master/playlists/playlist_italy.m3u8`
- [iptv-org](https://github.com/iptv-org/iptv), canali italiani: `https://raw.githubusercontent.com/iptv-org/iptv/master/streams/it.m3u`

Ci sono anche le liste di altri paesi: cambia `italy` o `it` nell'indirizzo, come scritto nelle pagine dei due progetti. Per metterle sulla SD:

- scarica il file con il browser sul computer (tasto destro sul link, "Salva link con nome") e copialo nella cartella `IPTV` della SD;
- oppure, collegato al MiSTer via ssh, scaricalo direttamente:

```sh
mkdir -p /media/fat/IPTV && cd /media/fat/IPTV
curl -sSfL --cacert /etc/ssl/certs/cacert.pem -o italia_freetv.m3u8 https://raw.githubusercontent.com/Free-TV/IPTV/master/playlists/playlist_italy.m3u8
curl -sSfL --cacert /etc/ssl/certs/cacert.pem -o italia_iptvorg.m3u https://raw.githubusercontent.com/iptv-org/iptv/master/streams/it.m3u
```

- oppure scrivi gli indirizzi in `mediacenter.ini`, così la lista è sempre quella aggiornata:

```ini
MC_IPTV=https://raw.githubusercontent.com/Free-TV/IPTV/master/playlists/playlist_italy.m3u8;https://raw.githubusercontent.com/iptv-org/iptv/master/streams/it.m3u
```

Usa solo liste di canali gratuiti e legali. I canali e i loro indirizzi cambiano spesso: un canale che oggi non si apre può tornare domani, e la lista si aggiorna scaricandola di nuovo.

**Come si usa:**

- Scegli la lista. Se la lista divide i canali in due o più gruppi (`group-title`), dopo **Sintonizza canali** compaiono **Tutti i canali**, i gruppi e in fondo **Altri canali** (quelli senza gruppo). Con un solo gruppo o nessuno compaiono subito i canali: è il caso delle due liste qui sopra.
- Scegli il canale con **A** o **Start**; **Y** lo aggiunge o lo toglie dai preferiti (vedi sotto). Mentre guardi un canale ◄► passano al canale precedente o successivo dello stesso elenco, le cifre di una tastiera USB scelgono il canale per numero, ▲▼ cambiano la traccia audio, **B** torna alla lista, **X** esce. In diretta non ci sono né la pausa né l'avanti e indietro veloce.
- Se un canale si interrompe da solo, MMC lo riapre fino a 3 volte di seguito ("Riconnessione...").
- Un canale con più qualità viene aperto nella migliore fino a 720 righe: è il massimo che il MiSTer mostra bene, e il 1080p a 50 immagini al secondo è troppo pesante. `MC_IPTV_MAX=576` (o `480`) sceglie una qualità più leggera; `MC_IPTV_MAX=0` toglie il limite.
- Nelle liste Free-TV, **(G)** dopo il nome indica un canale bloccato fuori dall'Italia (geo-blocked). Il server di questi canali a volte rifiuta il video anche in Italia (risponde "HTTP 451"): il canale si chiude a tratti, e MMC non può farci niente.
- I link a YouTube e Twitch, e i canali rtmp, rtsp o udp, vengono saltati: il lettore non li legge.
- I certificati dei siti https non vengono controllati (sul MiSTer manca l'elenco delle autorità), come fa la maggior parte dei lettori IPTV.

**Numeri dei canali:** nelle liste sintonizzate e nei **Preferiti** ogni canale ha un numero, 001, 002, 003…, nell'ordine in cui lo vedi. Se la lista ha dei gruppi, ogni gruppo e **Tutti i canali** contano da 001. Mentre un canale è in onda (non nella lista: apri prima un canale con **A**) scrivi il numero con 3 cifre, entro 5 secondi, con una tastiera USB (anche il tastierino numerico) o con un ricevitore per telecomando IR che funziona come una tastiera USB: per esempio `0`, `1`, `2` porta al canale 012. Sopra al video compare "Canale 01-" mentre scrivi; le cifre in più vengono ignorate. Se il numero non c'è compare "Canale non presente". Con il pad non si scrivono numeri.

**Preferiti:** in una lista di canali premi **Y** sul canale per aggiungerlo ai preferiti: davanti al nome compare `*`. Un'altra **Y** lo toglie. Nella lista dei canali **Y** serve solo per i preferiti e non apre il canale: per aprirlo usa **A** o **Start**. Nell'elenco delle liste e dei gruppi **Y** apre come **A**. Finché c'è almeno un preferito, la voce **Preferiti** compare per prima nell'elenco delle liste: raccoglie i canali di tutte le liste, numerati, e dentro **Y** toglie il canale dai preferiti. I preferiti sono salvati in `/media/fat/linux/mediacenter_iptv_preferiti.m3u` (al massimo 999) e restano anche se cancelli o rifai le liste. Quando togli l'ultimo, il file viene cancellato. Un preferito è legato all'indirizzo del canale: se la lista aggiornata cambia l'indirizzo, nella lista il canale perde il `*` e nei Preferiti resta quello vecchio (toglilo con **Y** e aggiungi quello nuovo).

**Sintonizza canali:** è la prima riga di ogni lista (non dei **Preferiti**). MMC prova tutti i canali della lista, senza mostrarli (fino a 12 secondi ciascuno, 3 alla volta), e guarda come è fatto il video di ognuno. Lo schermo mostra quanti canali ha provato e quanti vanno bene. Alla fine scrive in `/media/fat/IPTV` una nuova lista, **`<nome della lista> (sintonizzati).m3u`**, che compare nell'elenco delle liste (se avevi una sola lista e nessun preferito, torna alle sorgenti e riapri **IPTV**). Nella nuova lista:

- restano i canali che si vedono bene: quelli fino a 30 immagini al secondo (H.264 in 720p e 1080p con l'acceleratore; sull'ARM, senza acceleratore, fino a 720x576 oppure progressivi fino a 1280x720 punti, come il 960x540), i 720p H.264 a 50 immagini al secondo con l'acceleratore, e le radio;
- vengono tolti i canali che non si aprono, quelli in HEVC (H.265), i 1080p a 50 immagini al secondo, i 50 immagini al secondo senza acceleratore, gli HD interlacciati e gli altri canali troppo grandi per l'ARM, che il MiSTer non mostra bene;
- dei canali con lo stesso nome (per esempio "Rai 1" e "Rai 1 HD", o "Italia 1 (720p)" e "Italia 1 (1080p)") ne resta uno, il più compatibile: prima il 720p fino a 30 immagini al secondo, poi il 1080p fino a 30, poi la definizione standard, poi il 720p a 50, infine le altre misure. A parità vince il primo della lista.

Ogni canale scarica fino a circa 3 MB di video: con una lista grande, come quella di Free-TV (circa 440 canali), il traffico può superare 1 GB. **B** ferma la sintonizzazione e salva: i canali non ancora provati restano nella nuova lista (anche qui uno per nome), così non si perde niente. La lista si scrive solo se almeno un canale funziona: se lo fermi prima, o se nessun canale va, non viene scritto niente. Se rifai la sintonizzazione, la nuova lista sostituisce la precedente. Con le liste dove quasi tutti i canali stanno sullo stesso server, che spesso permette una sola connessione, MMC prova un canale alla volta; `MC_IPTV_SCAN_THREADS=1`, `2` o `3` sceglie quanti canali provare insieme.

### Video da internet

Un video che sta su un sito si vede sulla TV incollando il suo link **sul telefono**. Va bene qualsiasi smartphone, tablet o computer con un browser: non serve installare niente e non serve il Bluetooth. Il telefono (in Wi-Fi) e il MiSTer (in Wi-Fi o con il cavo) devono stare sulla stessa rete di casa.

1. Sul MiSTer apri **Scripts → Mister_Media_Center → Video da internet**. Sulla TV compaiono un indirizzo, per esempio `http://192.168.0.47:8090`, e un codice QR.
2. Inquadra il codice QR con la fotocamera del telefono, oppure scrivi l'indirizzo nel browser: si apre la pagina di MMC.
3. Copia il link del video, incollalo nella pagina e premi **Riproduci sulla TV**.

Dalla pagina puoi anche mettere in pausa, riprendere e fermare il video. La pagina e i menu sono in italiano, inglese, spagnolo, francese, tedesco, giapponese e cinese: la pagina segue la lingua del telefono, e la puoi cambiare in alto a destra.

**Ultimi video:** MMC ricorda gli ultimi 30 link. Li riapri dal telefono oppure dalla TV con il pad: **A** apre, **Y** cancella la riga, **B** torna indietro.

**Cosa funziona:**

- i link diretti http e https a un video o a un brano (`.mp4`, `.mkv`, `.m3u8`, `.mp3`…), anche in diretta;
- molte pagine che contengono un video: MMC legge la pagina, cerca il video e, se ci sono più qualità, sceglie la migliore fino a 720 righe (`MC_IPTV_MAX` cambia questo limite, come per l'IPTV);
- H.264 fino a 1920x1080, meglio il 720p fino a 30 immagini al secondo, con l'acceleratore FPGA come per i file.

**Cosa non funziona:** YouTube, Twitch, i siti in abbonamento protetti (Netflix e simili), le pagine che creano il link del video solo con JavaScript, e i video in HEVC (H.265), VP9 e AV1.

**Se il video si ferma:** MMC scarica fino a 10 secondi in anticipo. Se il sito è più lento del video, compare **ATTENDO LA RETE** e il video riparte da solo appena sono arrivati almeno 3 secondi. Alcuni siti non permettono di spostarsi nel video: lì l'avanti e l'indietro non fanno niente, la pausa sì.

**Sicurezza:** la pagina funziona solo nella rete di casa e solo mentre **Video da internet** è aperto. Non ha una password: chi è collegato alla tua rete può usarla. I link restano sulla SD in `/media/fat/linux/mediacenter_internet.m3u`; cancella il file per svuotare l'elenco. `MC_WEB=0` in `mediacenter.ini` toglie la voce.

## Formati e risoluzioni consigliate

MMC è fatto per i video a risoluzione standard. Queste sono le risoluzioni massime consigliate:

| Formato | Risoluzione massima consigliata | Risultato |
| --- | --- | --- |
| DVD-Video (MPEG-2) | 720x576 (PAL), 720x480 (NTSC) | Perfetto |
| Video CD (MPEG-1) | 352x288 (PAL), 352x240 (NTSC) | Perfetto |
| Super Video CD (MPEG-2) | 480x576 (PAL), 480x480 (NTSC) | Perfetto |
| DivX, Xvid (MPEG-4) | 720x576 | Fluido |
| MP4, MKV in H.264 a 8 bit | 1280x720 | Fluido |
| MP4, MKV in H.264 a 8 bit progressivo | 1920x1080 (fino a 2048x1088), con l'acceleratore nell'FPGA: dalla 3.6 anche 720p, 810p e film come 1728x720 | Fluido |
| Musica | Qualsiasi | Perfetta |

**I video oltre i 720p che non sono H.264 a 8 bit progressivo (fino a 2048x1088), quelli in H.264 a 10 bit (Hi10p) e quelli in HEVC/H.265 sono sconsigliati.** Si riproducono, con l'audio sempre fluido, ma il MiSTer non riesce a mostrare tutti i fotogrammi e l'immagine scatta. Misure fatte su un MiSTer vero:

| Video | Fotogrammi non mostrati |
| --- | --- |
| DVD (MPEG-2 720x576) | meno dell'1% |
| H.264 8 bit 1280x720 | 0,1% con l'acceleratore della 3.6 (One Piece Episodio 938); senza, 0,1% a piena risoluzione nella 2.7 (1,4–2,5% nelle versioni precedenti, il 10% prima che l'FPGA convertisse i colori) |
| H.264 8 bit 1728x720 (2,40:1) | 0,0% con l'acceleratore della 3.6 (Tears of Steel; 29,6% prima) |
| H.264 8 bit 1440x810 | 0,0% con l'acceleratore della 3.6 (circa 1,4% senza, era circa 65% fino alla 2.5) |
| H.264 8 bit 1920x1080 | 0% nei tratti senza salti con l'acceleratore della 3.0 (circa 14% nella 2.8, One Piece) |
| H.264 10 bit (Hi10p) 1280x720 | circa 78% (misurato con la versione 1.0) |

Con un video H.264 a 720p l'ARM impiega circa 30 ms per decodificare un'immagine, su 41,7 ms disponibili a 24 immagini al secondo. Per questo la conversione dei colori, che occupava altri 16 ms, è passata all'FPGA: ora l'ARM copia l'immagine in 5,5 ms.

Il limite è nell'hardware, da tutte e due le parti:

- **ARM:** tutta la decodifica avviene sul processore ARM Cortex-A9 a 800 MHz del DE10-Nano, che non ha un decodificatore video hardware. Basta per DVD e DivX, non per l'H.264 in alta definizione.
- **FPGA:** non ha spazio per un decodificatore H.264 completo, e non ne esiste uno libero adatto al MiSTer. Dalla 3.0 ricostruisce le immagini dei video H.264 1080p mentre l'ARM legge il video; per il resto si occupa dell'uscita video (conversione dei colori, ingrandimento per l'HDMI e segnale a 15 kHz).

Sul CRT, poi, l'alta definizione non serve: l'immagine viene comunque riportata a 480 o 576 righe.

Per guardare un video HD conviene convertirlo, per esempio con HandBrake, a risoluzione DVD: codifica H.264, profilo High, 8 bit, oppure Xvid. Non usare H.264 a 10 bit (Hi10p) né HEVC/H.265.

## Uscita video: HDMI e CRT a 15 kHz

- **HDMI (televisore LCD):** lo scaler dell'FPGA ingrandisce il video alla risoluzione impostata con `video_mode` in `MiSTer.ini`, con le proporzioni giuste (4:3, 16:9, 2.35:1 con le bande nere).
- **VGA a 15 kHz (televisore CRT):** il core `menu_mediacenter.rbf` manda il video al CRT con il suo segnale originale. Gli elenchi del lettore escono a 480i (576i con `menu_pal=1` in `MiSTer.ini`); un DVD esce interlacciato a 576i (PAL) o 480i (NTSC), come da un lettore DVD, e con il modo Auto il CRT cambia frequenza da solo; un film in 16:9 viene mostrato con le bande nere sopra e sotto (letterbox).

MMC non ha bisogno di forzare niente: HDMI e CRT funzionano con le impostazioni normali del MiSTer. Basta che nella parte generale `[MiSTer]` di `MiSTer.ini` lo scaler non sia collegato alla VGA:

```ini
[MiSTer]
vga_scaler=0          ; la VGA porta il segnale del core, non quello dello scaler
forced_scandoubler=0  ; il CRT riceve 15 kHz
composite_sync=1      ; solo con cavo SCART (sincronismo composito)
video_mode=0          ; risoluzione dell'HDMI, per esempio 1280x720
```

Nella sezione `[menu]` **non** mettere `vga_scaler=1`, `video_mode`, `direct_video` o altre forzature dello scaler: valgono solo per il menu, dove gira MMC, e prendono il posto delle impostazioni generali. Con `vga_scaler=1` e un `video_mode` a 240 righe, per esempio, sul CRT arriva l'immagine dello scaler, stretta e tagliata ai lati.

> ⚠️ **Con `direct_video=1` MMC non usa la sua uscita CRT.** `direct_video=1` serve per i convertitori HDMI→VGA e per gli scaler esterni (per esempio RetroTINK). Con questa impostazione, quando gira MMC il MiSTer manda sulla VGA l'immagine del suo scaler: Regola CRT non ha effetto e l'elenco può uscire ingrandito o tagliato. Per usare MMC su un CRT a 15 kHz collegato all'uscita analogica DB-15 lascia `direct_video=0`. Se ti serve `direct_video=1`, regola l'immagine dai comandi del televisore e lascia Regola CRT a 0 e Modo 15 kHz su Auto.

Provata da rgm su un televisore Sony Trinitron con cavo SCART RGB: DVD e DivX centrati e interi, interlacciati a 576i; nello stesso momento HDMI a 720p corretto.

### Regola CRT (geometria)

Se il CRT ha la geometria sballata, l'immagine si può stringere, allargare e spostare senza toccare i trimmer del televisore. Apri lo script **mediacenter** e scegli l'ultima voce, **Regola CRT (dimensioni e posizione)**. Compare un'immagine di prova con un bordo rosso: regola **Larghezza**, **Posizione orizzontale**, **Altezza** e **Posizione verticale** finché il bordo tocca i lati dello schermo.

| Tasto | Cosa fa |
| --- | --- |
| ▲ ▼ | Sceglie la voce |
| ◄ ► | Cambia il valore di un passo (L / R di quattro passi) |
| A | Salva in `mediacenter.ini` ed esce |
| B | Esce senza salvare |
| Y | Riporta tutto a zero |

Le regolazioni valgono per il video del lettore sull'uscita a 15 kHz; l'HDMI non cambia. Il core del menu ridisegna l'immagine nel nuovo riquadro senza cambiare il sincronismo, quindi il CRT non perde mai l'aggancio e i colori restano quelli originali. Questa funzione è stata possibile grazie al lavoro di Umberto Parisi (rmonic79) dei Beceri Videoludici: viene dal suo [MiSTer CRT Adjust](https://github.com/rmonic79/MiSTer-CRT-Adjust), adattato al modo in cui MMC disegna l'immagine. Seguite il loro canale YouTube, [I Beceri Videoludici](https://youtube.com/@rmonic79_ibecerivideoludici).

Nella stessa schermata ci sono quattro voci gestite dal core FPGA del menu:

| Voce | Valori |
| --- | --- |
| **Modo 15 kHz** | **Auto** (576i per i DVD PAL e i video a 25/50 fps, 480i per i DVD NTSC e i video a 23,976/29,97/59,94 fps; elenchi in 480i o 576i secondo `menu_pal`), oppure fisso **576i PAL**, **288p PAL**, **480i NTSC**, **240p NTSC** |
| **Filtro tremolio** | **Auto** (acceso negli elenchi interlacciati, spento sul video e a 288p/240p), **Spento**, **Acceso** |
| **Formato** | **Auto** (quello che dichiara il disco o il file), **Pieno** (stirato senza bande), **4:3**, **16:9**, **Anamorfico 2,35:1**, **Cinema 1,85:1**; vale anche per l'HDMI. Si cambia anche durante il film con **Start** |
| **Pan & scan** | Solo CRT: l'immagine riempie l'altezza e i lati vengono tagliati |

Il filtro fonde ogni riga con quella sotto: le scritte bianche sottili non sfarfallano più sull'uscita interlacciata. Sul video resta spento in Auto perché i comandi e i sottotitoli sono già ammorbiditi dal lettore, e il film resta nitido.

Sotto le voci compare **Misurata**: la risoluzione che il Main misura davvero sull'uscita del core (per esempio `720x576i 15.63 kHz 50.0 Hz`). La stessa riga, con il modo atteso, finisce anche in `/tmp/mediacenter.log`.

Gli elenchi e la schermata Regola CRT usano un'immagine larga 720 punti con le righe del modo scelto: 480 in Auto (576 con `menu_pal=1`), oppure 576, 288, 480 o 240, con le scritte nei 640 punti centrali. Il CRT la mostra punto per punto e le scritte restano intere; in HDMI viene ingrandita. Con `MC_MENU_HD=1` in `mediacenter.ini` gli elenchi tornano a 1280x720 come nella versione 2.1.

## Prove su un MiSTer vero

Prove fatte da rgm su un MiSTer DE10-Nano con lettore USB Pioneer BDR-TD05, uscita HDMI a 1280x720, fino al 20 ottobre 2026; CRT Sony Trinitron via SCART RGB.

| Prova | Risultato |
| --- | --- |
| DVD PAL originale protetto (Star Wars Episodio III) | Fluido. Menu, capitoli, tracce audio, sottotitoli, avanti e indietro veloce funzionanti |
| DVD con tre tracce audio (inglese 5.1, italiano, commento stereo) | 4289 immagini, 2 saltate. Audio sincronizzato con il labiale; cambio di traccia durante il film senza scatti |
| Video CD | Perfetti, partono da soli quando si inserisce il disco |
| Super Video CD (immagine `.bin` + `.cue` dalla SD) | Menu e tutte e tre le voci di prova funzionanti |
| DVD-R dati con file DivX e MKV | L'elenco dei file si apre da solo, video a tutto schermo |
| MP4 H.264 720p (anime, 23,976 immagini al secondo) | Fluido, 1,4–2,5% di immagini non mostrate, audio sincronizzato, colori corretti con la conversione nell'FPGA |
| MKV H.264 1440x810, versione 2.6 | Intero e fluido, audio e video perfetti: 3763 immagini, 44 non mostrate (1,4%; con la 2.5 era il 63,8%) |
| DVD su CRT (VGA 15 kHz, SCART RGB), versione 2.1 | Immagine centrata e intera, 576i; menu del DVD e film corretti |
| DivX 576x432 su HDMI 720p e su CRT, versione 2.1 | Intero su tutte e due le uscite (prima della 2.1 era tagliato a destra su HDMI) |
| Ultimo Main ufficiale (16 ottobre 2026) come `/media/fat/MiSTer`, versione 2.1 | Funziona tutto, nessun problema |
| DVD PAL protetto su CRT a 576i 50 Hz, versione 2.5 | Fluido: 3709 immagini, 3 saltate; salti tra capitoli senza problemi |
| Menu del DVD su CRT, versione 2.5 | Menu e scelta dei capitoli fluidi, scritte subito complete |
| Cambio della traccia audio su CRT, versione 2.5 | Dal 5.1 al commento a 2 canali e ritorno senza scatti |
| DVD avviato dallo script mediacenter, versione 2.5 | Fluido come con il disco inserito |
| Ritorno al menu dopo un gioco, su CRT, versione 2.5 | Il CRT mostra subito il menu di MMC |
| Regola CRT, versione 2.5 | Larghezza, posizioni, altezza, modo e filtro funzionanti; misura 480i 60 Hz negli elenchi e 576i 50 Hz nei DVD PAL |
| DVD PAL protetto con pubblicità dopo la scelta della lingua (Shrek 2), versione 2.6 | Pubblicità con immagine, audio e sottotitoli; poi menu e film. 1775 immagini, 2 saltate |
| Gioco PSX con il Main di Physical Disc, poi script mediacenter, versione 2.6 | Lo script rimette il Main di MMC; al secondo avvio il CRT mostra il lettore |
| Comandi del lettore su CRT con Regola CRT, versione 2.7 | Star Wars e Shrek 2: menu e comandi dentro il bordo rosso, video a 720 punti pieni |
| DVD PAL in YUV su CRT e HDMI, versione 2.7 | Star Wars Episodio III: 4454 immagini, nessuna saltata; menu, sottotitoli e colori corretti |
| MP4 H.264 720p a piena risoluzione, versione 2.7 | 1280x720 su HDMI, 480i sul CRT in Auto: 9528 immagini, una sola non mostrata (0,1%); scritte perfette sul CRT |
| DVD dopo un video 720p, versione 2.7 | Di nuovo a 720x576: 4752 immagini, una saltata |
| Convivenza con il Main di Physical Disc | DVD e Video CD con MMC; un gioco PSX PAL con LibCrypt (The Legend of Dragoon) parte da solo e funziona con il Main di Physical Disc |

Le prove della 3.0 (1080p con l'acceleratore) sono nella sezione [Novità della versione 3.0](#novità-della-versione-30).

Da provare: Super Video CD letto da un disco masterizzato.

## Installazione

### 1. Scarica i file

Dalla pagina [Releases](../../releases) scarica `MiSTer_MediaCenter.zip` ed estrailo nella cartella principale della SD (`/media/fat`). Le cartelle dello zip sono già organizzate come sulla SD. Lo zip contiene tutto quello che serve a MMC: Main, lettore, script, il file MGL per l'elenco dei core, core del menu, la libreria per i DVD protetti e `MMC_MiSTer_ini.txt` con le righe per `MiSTer.ini`. Il Main di Physical Disc, per i giochi, si scarica dal suo progetto. Aggiornali sempre insieme, perché la conversione dei colori nell'FPGA richiede il Main e il core della stessa versione. Dopo aver copiato il Main o il core riavvia il MiSTer.

#### Installare o aggiornare con lo script

`Update_Mister_Media_Center.sh` scarica l'ultima release da GitHub. Su un MiSTer senza MMC installa tutto; se MMC c'è già, sostituisce solo i file cambiati. Va messo in `/media/fat/Scripts` e si lancia dal menu Scripts, senza dover premere niente. Controlla il file scaricato (dimensione, impronta sha256 data da GitHub e test dello zip) e salva i vecchi file in `/media/fat/linux/mmc_backup`. Se cambiano il Main o il core, chiede di riavviare. Non modifica mai `MiSTer.ini` né `mediacenter.ini`; se in `MiSTer.ini` manca `main=MiSTer_MediaCenter` nella sezione `[menu]`, ricorda di copiare le righe di `MMC_MiSTer_ini.txt`. Usa `curl`, `unzip` e i certificati https che ci sono già nel Linux del MiSTer, mai collegamenti non sicuri. Dalla 4.6.1 lo script è nello zip, nella cartella `Scripts`: chi ha già estratto lo zip della 4.6.1 o successiva lo trova nel menu Scripts. Chi non lo ha ancora lo scarica una volta via ssh, oppure lo copia dal computer nella cartella `Scripts` della SD:

```
cd /media/fat/Scripts && curl -sSfL --cacert /etc/ssl/certs/cacert.pem -O https://raw.githubusercontent.com/bonna79/MiSTer_MediaCenter/main/Scripts/Update_Mister_Media_Center.sh
```

**Prima installazione con lo script**, su un MiSTer senza MMC:

1. Metti lo script in `/media/fat/Scripts`, con il comando sopra oppure copiandolo dal computer.
2. Lancia **Update_Mister_Media_Center** dal menu **Scripts**. Lo script scarica lo zip, lo controlla e copia tutti i file al loro posto; alla fine scrive cosa ha fatto.
3. Copia le righe di `/media/fat/MMC_MiSTer_ini.txt` in `/media/fat/MiSTer.ini` (vedi il punto 3). Lo script te lo ricorda finché nella sezione `[menu]` manca `main=MiSTer_MediaCenter`.
4. Riavvia il MiSTer.

**Aggiornare con lo script:** lancia **Update_Mister_Media_Center** dal menu Scripts quando esce una nuova versione. Se hai già l'ultima, lo script lo dice e non cambia niente. Se sostituisce il Main o il core del menu, alla fine chiede di riavviare il MiSTer. Se qualcosa va storto (niente rete, file scaricato non corretto, SD piena) si ferma prima di cambiare i file e lo scrive sullo schermo. Il registro di quello che ha fatto è in `/tmp/Update_Mister_Media_Center.log` e i file sostituiti restano in `/media/fat/linux/mmc_backup` fino all'aggiornamento successivo.

#### Aggiornare estraendo lo zip

**Aggiornare dalla 4.7 alla 4.7.1:** con lo script, oppure estrai lo zip della 4.7.1 sopra i file vecchi. Il file del Main cambia: poi riavvia il MiSTer.

**Aggiornare dalla 4.6.3 alla 4.7:** con lo script, oppure estrai lo zip della 4.7 sopra i file vecchi. Cambia il Main: poi riavvia il MiSTer. Per l'IPTV crea la cartella `/media/fat/IPTV` e mettici le liste (vedi [IPTV](#iptv)).

**Aggiornare dalla 4.6.2 alla 4.6.3:** con lo script, oppure estrai lo zip della 4.6.3 sopra i file vecchi. Cambia il Main: poi riavvia il MiSTer.

**Aggiornare dalla 4.6.1 alla 4.6.2:** con lo script, oppure estrai lo zip della 4.6.2 sopra i file vecchi. Cambia il core del menu: poi riavvia il MiSTer.

**Aggiornare dalla 4.6 alla 4.6.1:** con lo script, oppure estrai lo zip della 4.6.1 sopra i file vecchi. Poi riavvia il MiSTer.

**Aggiornare dalla 4.5 alla 4.6:** estrai lo zip della 4.6 sopra i file vecchi. Il Main e il core sono gli stessi della 4.5. Poi riavvia il MiSTer.

**Aggiornare dalla 4.0 alla 4.5:** estrai lo zip della 4.5 sopra i file vecchi, cancella il vecchio script `/media/fat/Scripts/mediacenter.sh` (ora si chiama `Mister_Media_Center.sh`) e riavvia il MiSTer.

**Aggiornare dalla 2.8 alla 3.0:** estrai lo zip della 3.0 sopra i file vecchi e riavvia il MiSTer. Servono insieme il lettore `mediacenter` e il core `menu_mediacenter.rbf` della 3.0: l'acceleratore 1080p è nel core, e con un core vecchio il lettore usa il decoder normale come nella 2.8. `MiSTer.ini` e `mediacenter.ini` restano come sono.

La versione più recente si scarica dalla pagina [Actions](../../actions). Apri l'ultima compilazione riuscita (spunta verde) di **Build MiSTer MediaCenter** e scarica `MiSTer_MediaCenter` e `mediacenter_arm`. Il core del menu è nella compilazione **Build MediaCenter menu core**, file `mediacenter_rbf`.

Installa a parte anche il Main di [MiSTer Physical Disc](https://github.com/Anime0t4ku/Main_MiSTer_Physical_Disc/releases), se vuoi giocare con i dischi originali.

### 2. Controlla dove sono i file

| File | Posizione sulla SD |
| --- | --- |
| `MiSTer_MediaCenter` | `/media/fat/MiSTer_MediaCenter` |
| `mediacenter` | `/media/fat/linux/mediacenter` |
| `Mister_Media_Center.sh` | `/media/fat/Scripts/Mister_Media_Center.sh` |
| `Update_Mister_Media_Center.sh` | `/media/fat/Scripts/Update_Mister_Media_Center.sh` |
| `Diagnostica_Mister_Media_Center.sh` | `/media/fat/Scripts/Diagnostica_Mister_Media_Center.sh` |
| `Diagnostics_Mister_Media_Center.sh` | `/media/fat/Scripts/Diagnostics_Mister_Media_Center.sh` |
| `Mister_Media_Center.mgl` | `/media/fat/_Utility/Mister_Media_Center.mgl` |
| `menu_mediacenter.rbf` | `/media/fat/linux/menu_mediacenter.rbf` |
| `MiSTer_Physical-CD` (Main di Physical Disc) | `/media/fat/MiSTer_Physical-CD` |

Il Main originale (`/media/fat/MiSTer`) non viene toccato.

Per i DVD protetti serve la libreria `libdvdcss.so.2` nella cartella `/media/fat/dvdcss/`. Lo zip la contiene già: è la [libdvdcss di VideoLAN](https://www.videolan.org/developers/libdvdcss.html) (licenza GPL) per ARM, la stessa provata sul MiSTer con i DVD protetti. È la stessa posizione usata da [MiSTer_DVD](https://github.com/owenb321/MiSTer_DVD) e dal suo script `install_dvdcss`. In alcuni paesi la legge vieta di aggirare la protezione dei DVD: verifica le regole del tuo paese. Senza questo file si leggono solo i DVD non protetti.

### 3. Modifica `/media/fat/MiSTer.ini`

Aggiungi queste righe, oppure correggile se ci sono già:

```ini
[menu]
main=MiSTer_MediaCenter
PHYSICAL_DISC_BOOT=1

[A0CD-*]
main=MiSTer_Physical-CD
```

> ⚠️ **Non mettere `main=MiSTer_MediaCenter` nella sezione `[MiSTer]` in cima al file: va solo in `[menu]`.**

- **`[menu]`** fa usare MiSTer MediaCenter nel menu del MiSTer, che è dove vengono riconosciuti i dischi.
- **`[A0CD-*]`** fa usare il Main di Physical Disc dentro i core di `_Physical Disc Cores` (PSX, Saturn, Mega CD…). Senza questa riga i giochi partono ma il disco non viene letto, e sullo schermo compare un avviso. Se il file del Main di Physical Disc nella SD ha un altro nome, scrivi quello.
- **Ogni sezione accetta una sola riga `main=`:** se ce ne sono due, vale solo l'ultima. Non mettere tutti e due i Main nella stessa sezione.
- **`PHYSICAL_DISC_BOOT=1`** è facoltativo: all'accensione fa partire il disco che è già nel lettore, come una console accesa con il disco dentro.
- Le opzioni del Main di Physical Disc, come `MEGACD_SUBCODE_LOG` e `MEGACD_CDDA_PACED`, vanno nella sezione `[A0CD-*]`.
- Per l'HDMI e il CRT non servono righe in `[menu]`: vedi [Uscita video](#uscita-video-hdmi-e-crt-a-15-khz) per le impostazioni generali.

Altre impostazioni facoltative, nella sezione `[menu]`:

| Impostazione | Valori | Effetto |
| --- | --- | --- |
| `DVD=` | `MEDIACENTER`, `HYBRID`, `FPGA` | Sceglie cosa apre i DVD-Video. Se manca, usa `mediacenter`; se `mediacenter` non è installato, apre il core [MiSTer_DVD](https://github.com/owenb321/MiSTer_DVD) |
| `AUDIOCD=` | `MEDIACENTER`, `PSX`, `A0CD-Saturn`, `A0CD-MegaCD`, `MISTERHIFI`, … | Sceglie il programma o il core per i CD audio. Se manca, usa `mediacenter`; se `mediacenter` non è installato, il core PSX. Con `A0CD-MegaCD` i CD+G del karaoke si vedono sul Mega CD |
| `PHYSICAL_DISC_MGL=` | `0`, `1` | Con `0` il riconoscimento automatico dei dischi è spento |

Dopo le modifiche riavvia il MiSTer.

### 4. Impostazioni del lettore (facoltative)

Il lettore legge le sue impostazioni dal file di testo `/media/fat/linux/mediacenter.ini`, una per riga. Il file non serve: crealo solo se vuoi cambiare qualcosa. Le impostazioni più comuni (lingua, ritardo audio, interlacciato) si scelgono anche dalla pagina **Impostazioni** nell'elenco delle sorgenti, che scrive il file da sola.

```ini
# sposta l'audio di 50 millisecondi più tardi
MC_AV_OFFSET=0.05
```

Con un CRT collegato consigliamo questa configurazione: `MC_FIELDS=1` lascia i DVD interlacciati come sono, e le righe `MC_CRT_` le scrive da sola la schermata Regola CRT (questi sono i valori di rgm, ognuno avrà i suoi).

```ini
# DVD interlacciati: semiquadri intatti sul CRT, fusi dallo scaler sull'HDMI
MC_FIELDS=1
# scritte da Regola CRT (nessuna riga MC_CRT_MODE = modo Auto)
MC_CRT_HSIZE=-3
MC_CRT_HPOS=-1
MC_CRT_VSIZE=-8
MC_CRT_VPOS=2
```

| Impostazione | Effetto |
| --- | --- |
| `MC_AV_OFFSET=0.05` | Sposta l'audio più tardi (valore positivo) o più presto (negativo), in secondi. Serve con i televisori che ritardano l'immagine |
| `MC_CRT_HSIZE`, `MC_CRT_HPOS`, `MC_CRT_VSIZE`, `MC_CRT_VPOS`, `MC_CRT_MODE`, `MC_CRT_FILTER`, `MC_CRT_ASPECT`, `MC_CRT_PANSCAN` | Le regolazioni di [Regola CRT](#regola-crt-geometria), scritte dalla schermata stessa |
| `MC_FIELDS=1` | DVD e video interlacciati: il lettore non fonde i due semiquadri. Il CRT li riceve intatti, come da un vero lettore DVD (più nitido e più fluido nel movimento); sull'HDMI li fonde lo scaler del Main, senza pettini. Consigliato con il CRT. Senza questa riga il lettore fonde le righe per tutte e due le uscite |
| `MC_NOYUV=1` | Fa convertire i colori all'ARM invece che all'FPGA |
| `MC_NOACC=1` | Spegne l'acceleratore H.264: i video 720p, 810p e 1080p li decodifica l'ARM (per il 1080p come nella 2.8) |
| `MC_NOBOOTWAIT=1` | Subito dopo l'accensione il video parte senza aspettare la fine dell'avvio della MiSTer |
| `MC_NOPRIO=1` | Il video non ha la precedenza sugli altri programmi |
| `MC_NOPAUSE=1` | MiSTer Remote non viene messo in pausa durante il video |
| `MC_VCD_OLD=1` | Video CD da disco con il vecchio lettore Video CD, come nella 2.8 (sul CRT con le bande ai lati) |
| `MC_NOZC=1` | Video 1080p senza acceleratore: l'immagine la copia l'ARM invece del core del menu (zero-copy spento) |
| `MC_MENU_HD=1` | Elenchi a 1280x720 come nella versione 2.1, invece che disegnati per il CRT |
| `MC_DIAG=0` | Spegne le righe di diagnosi `mediacenter: diag` nel log |
| `MC_SPLASH=0` | Spegne l'immagine di MMC all'avvio dallo script o dal file MGL |
| `MC_LANG=en` | Scritte di MMC in inglese; `es` spagnolo, `fr` francese, `de` tedesco (dalla 4.6.1), `ja` giapponese, `zh` cinese semplificato (dalla 4.6.3) |
| `MC_AUDIO_LANG=en` | Lingua audio preferita per DVD e file: `it`, `en`, `fr`, `de`, `es`, `ja` |
| `MC_SUB_LANG=it` | Lingua dei sottotitoli preferita per DVD e file (stessi codici), `off` per spegnerli |
| `MC_JELLYFIN=http://192.168.0.10:8096` | Indirizzo del server Jellyfin, se MMC non lo trova da solo. `MC_JELLYFIN=0` toglie la voce Jellyfin |
| `MC_JELLYFIN_USER=nome`, `MC_JELLYFIN_PASS=password` | Accesso a Jellyfin con utente e password invece del codice Quick Connect |
| `MC_IPTV=https://.../lista.m3u;/media/usb0/mia.m3u` | Liste IPTV in più, oltre ai file della cartella `/media/fat/IPTV`: file o indirizzi http/https separati da `;`. `MC_IPTV=0` toglie la voce IPTV (dalla 4.7) |
| `MC_IPTV_MAX=720` | Altezza massima della qualità scelta per i canali IPTV che ne hanno più di una: 720 se manca la riga, `576` o `480` per canali più leggeri, `0` nessun limite |
| `MC_IPTV_SCAN_THREADS=3` | Quanti canali prova insieme **Sintonizza canali** (da 1 a 3). Senza la riga: 3, oppure 1 se quasi tutti i canali della lista stanno sullo stesso server |
| `MC_WEB=0` | Toglie la voce **Video da internet** (dalla 4.8) |

Le stesse impostazioni si possono dare anche come variabili d'ambiente, come quelle per i test qui sotto.

## Comandi

Si usa il controller, con i tasti del menu del MiSTer.

| Tasto | Nell'elenco dei file | Durante la riproduzione |
| --- | --- | --- |
| A | Apre | Cambia i sottotitoli (DVD e file) |
| B | Torna indietro | Stop; nei Super Video CD torna al primo menu |
| Start | | Play; mentre il film va apre il riquadro con Formato, Ritardo audio e Interlacciato |
| Select | | Pausa |
| ◄ ► | Pagina precedente/successiva | Capitolo precedente/successivo; senza capitoli salta di 60 secondi; nella musica cambia brano |
| ▲ ▼ | Su e giù | Cambia traccia audio, oppure il canale (stereo, sinistro, destro) |
| L / R | | Indietro / avanti veloce |
| Y | Nella lista dei canali IPTV: aggiunge o toglie il preferito. In **Video da internet**: cancella il link dall'elenco | DVD, Video CD e Super Video CD: menu del disco |
| X | Esce | Esce (conferma con A) |

Durante un canale IPTV ◄► passano al canale precedente o successivo della lista, ▲▼ cambiano la traccia audio, le cifre di una tastiera USB scelgono il canale per numero e **B** torna alla lista; in diretta non ci sono né la pausa né l'avanti e indietro veloce.

Nel menu di un DVD la croce sceglie il pulsante, **A** o **Start** lo conferma e **Y** torna al film. Nel menu di un Video CD o di un Super Video CD le frecce ▲▼ scelgono la voce, **A** la avvia e **Start** apre quella predefinita.

## Copia dei dischi su CD-R

Copiare i giochi in file CHD e riscriverli su CD-R, mantenendo il subcanale Q e la protezione LibCrypt della PSX, non è compito di MMC. Se ne occupa [MiSTer-Disc-Tools](https://github.com/bonna79/MiSTer-Disc-Tools), un programma separato che si installa a parte. I CHD con il subcanale si giocano con il Main di Physical Disc.

## Segnalare un problema

I vostri commenti sono molto preziosi: provate MMC con i vostri dischi e televisori e scrivetemi, anche quando funziona tutto. In caso di problemi mandatemi i log.

Il modo più semplice: subito dopo il problema, **senza riavviare**, lancia **Diagnostica_Mister_Media_Center** dal menu Scripts e allega il rapporto che crea. La [guida alla diagnostica](docs/GUIDA_DIAGNOSTICA_IT.md) spiega come si usa, cosa scrivere sui collegamenti e sugli apparecchi usati, e le soluzioni ai problemi più comuni.

Apri una segnalazione nella pagina [Issues](../../issues) e allega:

1. cosa hai fatto e cosa è successo: disco o file, titolo, regione (PAL o NTSC);
2. **foto o video dello schermo**, che aiutano molto a capire il problema;
3. se non hai usato lo script, i file `/tmp/mediacenter.log`, `/tmp/mediacenter_main.log` e `/tmp/mediacenter_crt`, da copiare prima di spegnere il MiSTer, perché la cartella `/tmp` si svuota a ogni riavvio;
4. il tipo di uscita video (HDMI o VGA a 15 kHz) e le righe di `MiSTer.ini` che hai cambiato.

## Per chi sviluppa

### Variabili per i test

| Variabile | Effetto |
| --- | --- |
| `MC_ARMSCALE=1` | Ingrandisce l'immagine con l'ARM invece che con lo scaler dell'FPGA |
| `MC_NOVSYNC=1` | Disegna senza aspettare la sincronia verticale |
| `MC_SLOWDRAW=1` | Disegna le immagini con il vecchio metodo, riga per riga |
| `MC_DEBUG=1` | Scrive nel log gli eventi della navigazione nei DVD |
| `MC_FULLQUALITY=1` | Disattiva la modalità leggera dei video H.264/HEVC in alta definizione (deblocking spento, oltre le 720 righe metà delle righe ingrandite dallo scaler FPGA e, sopra i 30 fps, solo le immagini di riferimento) |
| `MC_ACC_RING=so` | Acceleratore: l'anello dei comandi in una zona fissa della memoria invece che nelle pagine del lettore (per confrontare i tempi) |
| `MC_NODEBLOCK=1` | Acceleratore: l'FPGA non fa il filtro anti-blocchi, come nella 3.0 (per i confronti) |
| `MC_NOCABAC=1` | Acceleratore: il CABAC lo legge l'ARM come nella 3.6, invece dell'FPGA (per i confronti) |
| `MC_NOCOREOSD=1` | Acceleratore: i comandi del lettore sopra l'immagine li mescola l'ARM invece del core (per i confronti) |
| `MC_ACC_COPY=1` | Acceleratore: ogni immagine viene copiata nell'anello dei comandi, come prima, invece di essere scritta direttamente (per confrontare i tempi) |
| `MC_TEST=...` | Prova senza schermo né controller: tasti simulati e immagini salvate in `/tmp/mc_<secondi>.ppm`. Con un file `.cue` riproduce un'immagine di Super Video CD come se fosse nel lettore |

Per misurare la velocità di decodifica usa `/media/fat/linux/mediacenter --bench <file>` oppure `--bench /dev/sr0`. Analizza al massimo il primo minuto del file (Ctrl+C lo ferma prima). Se il risultato supera il 100% del tempo reale, il file si può riprodurre.

Durante la riproduzione `mediacenter` imposta il framebuffer di Linux alla dimensione dell'immagine con il comando `fb_cmd3`, che esiste solo in questo Main. Lo scaler poi lo allarga allo schermo con le proporzioni corrette. Le immagini più larghe dello schermo vengono ristrette dall'ARM, perché lo scaler sa solo ingrandire. Con un altro Main l'immagine viene ingrandita dall'ARM.

### Compilazione

Il workflow `.github/workflows/build.yml` compila il Main e il lettore a ogni push con GCC ARM 10.2 (`arm-none-linux-gnueabihf`). Un commit con `[release]` nel messaggio, oppure un tag `v*`, pubblica una release con lo zip; il numero di versione è nel file `VERSION`. Il workflow `.github/workflows/fpga.yml` compila il core del menu (`fpga/menu`) con Quartus 17.0.

In locale `make` compila il Main. `mediacenter` richiede FFmpeg 6.1.2, libdvdread 6.1.3, libdvdnav 6.1.1 e libxmp 4.6.3, compilati in statico per l'ARM, e Mbed TLS 3.6.8 per l'https dell'IPTV (da compilare prima di FFmpeg, che allora accende l'https):

```sh
git clone --depth 1 -b v3.6.8 --recurse-submodules --shallow-submodules https://github.com/Mbed-TLS/mbedtls.git mbedtls-src
tools/mediacenter/build_mbedtls.sh mbedtls-src "$PWD/ffmpeg-arm"
git clone --depth 1 -b n6.1.2 https://github.com/FFmpeg/FFmpeg.git ffmpeg-src
tools/mediacenter/build_ffmpeg.sh ffmpeg-src ffmpeg-arm
curl -fsSL https://download.videolan.org/pub/videolan/libdvdread/6.1.3/libdvdread-6.1.3.tar.bz2 | tar -xj
curl -fsSL https://download.videolan.org/pub/videolan/libdvdnav/6.1.1/libdvdnav-6.1.1.tar.bz2 | tar -xj
tools/mediacenter/build_dvdnav.sh libdvdread-6.1.3 libdvdnav-6.1.1 dvdnav-arm
curl -fsSLO http://archive.ubuntu.com/ubuntu/pool/universe/libx/libxmp/libxmp_4.6.3.orig.tar.gz && tar -xzf libxmp_4.6.3.orig.tar.gz
tools/mediacenter/build_libxmp.sh libxmp-4.6.3 xmp-arm
make mediacenter FFMPEG=$PWD/ffmpeg-arm DVDNAV=$PWD/dvdnav-arm XMP=$PWD/xmp-arm
```

## Ringraziamenti

- **Umberto Parisi** (rmonic79) dei **Beceri Videoludici**: la funzione Regola CRT è stata possibile grazie al suo lavoro su [MiSTer CRT Adjust](https://github.com/rmonic79/MiSTer-CRT-Adjust). Lo ringrazio e vi consiglio di seguire il loro canale YouTube: [I Beceri Videoludici](https://youtube.com/@rmonic79_ibecerivideoludici).
- **Max Riptide**, per le numerose prove fatte e i suggerimenti.
- **mad4gith**, per le idee suggerite per migliorare MMC.
- **FDA**, per il supporto tecnico e l'aiuto a chiudere il seme 12 del core FPGA.

## Provenienza e licenza

MiSTer MediaCenter deriva da [Main_MiSTer](https://github.com/MiSTer-devel/Main_MiSTer), dal core del menu del MiSTer e dal supporto ai dischi fisici di Physical Disc di Anime0t4ku. Usa FFmpeg, libdvdread, libdvdnav, libxmp e, per i canali IPTV in https, Mbed TLS (licenza Apache-2.0). I caratteri giapponesi e cinesi dei menu sono disegnati dal carattere Noto Sans CJK (SIL Open Font License 1.1). È distribuito con licenza GPL-3.0, come i progetti da cui deriva: vedi [LICENSE](LICENSE) e [NOTICE](NOTICE).
