<p align="center"><img src="https://raw.githubusercontent.com/bonna79/MiSTer_MediaCenter/main/docs/mmc.png" alt="MiSTer Media Center" width="720"></p>

> Sviluppato con l'aiuto dell'intelligenza artificiale (Claude di Anthropic). / Developed with the help of AI (Anthropic's Claude).

**MiSTer MediaCenter 4.7** trasforma il MiSTer in un lettore per DVD-Video, Video CD, Super Video CD, video DivX/Xvid/MP4/MKV e musica, da disco, SD, USB, rete e server Jellyfin, e ora anche per i **canali TV in diretta via internet (IPTV)**, su HDMI e su CRT a 15 kHz.

**Novità della 4.7:**

- **IPTV:** la nuova voce **IPTV** nell'elenco delle sorgenti apre le liste di canali M3U (`.m3u`, `.m3u8`) messe nella cartella `/media/fat/IPTV` o scritte in `mediacenter.ini` (`MC_IPTV=`). Funziona con le liste gratuite come [Free-TV/IPTV](https://github.com/Free-TV/IPTV) e [iptv-org](https://github.com/iptv-org/iptv). I canali H.264 progressivi in 720p e 1080p usano l'acceleratore FPGA; ◄► cambiano canale, ▲▼ la traccia audio. Menu e comandi dell'IPTV sono in tutte le 7 lingue del menu.
- **Sintonizza canali:** la prima riga di ogni lista prova tutti i canali e scrive una nuova lista, `<nome> (sintonizzati).m3u`, con solo quelli che si vedono bene, uno per nome.
- **Numeri dei canali:** nelle liste sintonizzate e nei preferiti i canali sono numerati 001, 002…; durante un canale si sceglie il numero con 3 cifre da una tastiera USB o da un ricevitore IR che funziona come tastiera.
- **Preferiti:** **Y** in una lista di canali aggiunge o toglie il canale; la voce **Preferiti** raccoglie i preferiti di tutte le liste.
- **Canali a 50 immagini al secondo** mostrati a 25 regolari, e **lettura della rete separata** (fino a 3 secondi avanti): niente più scatti quando la rete ritarda.
- **Main allineato alla Release ufficiale 20261203** di Main_MiSTer e **colore in composito/S-Video a 480i** nel menu di MMC (il Main non applica più `yc.txt` al proprio menu).
- **Cambio della traccia audio nei file:** la nuova traccia ora si sente (prima in alcuni file restava muta).
- **Jellyfin 10.8:** video e musica ora partono anche con un server Jellyfin 10.8 (prima "Server Jellyfin non raggiungibile", [segnalazione #4](https://github.com/bonna79/MiSTer_MediaCenter/issues/4)).
- **Nuova immagine** con la scritta Ver. 4.7 H264 Jellyfin IPTV.

Cambiano il Main `MiSTer_MediaCenter` e il lettore `mediacenter`; il core del menu `menu_mediacenter.rbf` è lo stesso della 4.6.2. **Dopo l'aggiornamento riavvia il MiSTer**, perché cambia il Main.

**Come aggiungere le liste gratuite e come funziona la sintonizzazione:** sezione [IPTV](https://github.com/bonna79/MiSTer_MediaCenter#iptv) del README.

**Documentazione completa (PDF):** [italiano](https://github.com/bonna79/MiSTer_MediaCenter/releases/download/v4.7/MMC_4.7_documentazione_completa_IT.pdf) · [English](https://github.com/bonna79/MiSTer_MediaCenter/releases/download/v4.7/MMC_4.7_documentation_complete_EN.pdf). I PDF sono anche nella cartella [docs](https://github.com/bonna79/MiSTer_MediaCenter/tree/main/docs).

Provata su un MiSTer vero dal 22 al 25 dicembre 2026, su CRT Sony Trinitron (SCART RGB) e HDMI insieme:

| Prova | Risultato |
| --- | --- |
| Liste Free-TV Italia (circa 440 canali) e iptv-org Italia (circa 410) | Si aprono, i gruppi e i canali si scorrono, ◄► cambiano canale |
| Sintonizza canali | Funziona: restano i canali che si vedono, senza doppioni |
| Numeri dei canali da tastiera USB | Funzionano |
| Canali H.264 720p e 1080p a 25 e 30 fps (Boing, Food Network) | Acceleratore acceso; Boing 0,3% e Food Network 0,6% di immagini non mostrate |
| Canali 720p a 50 fps (Canale 5, Italia 1) | Canale 5: 24,9 immagini al secondo regolari, nessuna in ritardo (prima 16,5) |
| Canali Mediaset con (G) | Si chiudono a tratti: il server risponde "HTTP 451" (blocco geografico), non dipende da MMC |

Dettagli nel [README](https://github.com/bonna79/MiSTer_MediaCenter#novità-della-versione-47). Le novità della 4.6.3 e delle versioni precedenti sono nel [README](https://github.com/bonna79/MiSTer_MediaCenter#novità-della-versione-463).

**Ringraziamenti:**

- **Umberto Parisi** (rmonic79) dei **Beceri Videoludici**: la funzione Regola CRT è stata possibile grazie al suo lavoro su [MiSTer CRT Adjust](https://github.com/rmonic79/MiSTer-CRT-Adjust). Vi consiglio di seguire il loro canale YouTube: [I Beceri Videoludici](https://youtube.com/@rmonic79_ibecerivideoludici).
- **Max Riptide**, per le numerose prove fatte e i suggerimenti.
- **mad4gith**, per le idee suggerite per migliorare MMC.
- **FDA**, per il supporto tecnico e l'aiuto a chiudere il seme 12 del core FPGA.

**Installazione:** estrai `MiSTer_MediaCenter.zip` nella cartella principale della SD: contiene tutto quello che serve a MMC. Aggiorna sempre tutti i file insieme. **Dalla 4.6.3, 4.6.2, 4.6.1 o 4.6:** lancia **Update_Mister_Media_Center** dal menu Scripts oppure estrai lo zip sopra i file vecchi, poi riavvia (il Main è cambiato); `MiSTer.ini` e `mediacenter.ini` restano come sono. **Dalla 4.0:** cancella anche il vecchio script `/media/fat/Scripts/mediacenter.sh` (altrimenti negli Scripts compaiono due voci). Chi non ha ancora lo script lo scarica una volta via ssh: `cd /media/fat/Scripts && curl -sSfL --cacert /etc/ssl/certs/cacert.pem -O https://raw.githubusercontent.com/bonna79/MiSTer_MediaCenter/main/Scripts/Update_Mister_Media_Center.sh` ([guida](https://github.com/bonna79/MiSTer_MediaCenter#installare-o-aggiornare-con-lo-script)).

| File | Cartella |
| --- | --- |
| `MiSTer_MediaCenter` (Main) | `/media/fat/` |
| `mediacenter` (lettore ARM) | `/media/fat/linux/` |
| `menu_mediacenter.rbf` (core del menu) | `/media/fat/linux/` |
| `Mister_Media_Center.sh` (script del lettore) | `/media/fat/Scripts/` |
| `Update_Mister_Media_Center.sh` (script che installa o aggiorna) | `/media/fat/Scripts/` |
| `libdvdcss.so.2` | `/media/fat/dvdcss/` |
| `Mister_Media_Center.mgl` (voce nell'elenco dei core) | `/media/fat/_Utility/` |
| `MMC_MiSTer_ini.txt` (righe per `MiSTer.ini`) | `/media/fat/` |

MD5 dei file nello zip: `MiSTer_MediaCenter` c3338179191f18996e9823c3e8901f5d, `mediacenter` 44cb7100cda65f2d101e94761d12b38f, `menu_mediacenter.rbf` 4e9b7bb85f167409ec1c2f5157a112a8, `Mister_Media_Center.sh` 395f18116ad0a3156ccc3500e551e2d2, `Update_Mister_Media_Center.sh` ea5d56246f3cb799fe00e7830cd4f0c4, `libdvdcss.so.2` 7a140afb27296b1a7417358bbcc44cfd, `Mister_Media_Center.mgl` 751b315ebc12185445e40a785e44f404.

Copia in `/media/fat/MiSTer.ini` le righe di `MMC_MiSTer_ini.txt`: `vga_scaler=0`, `forced_scandoubler=0` (e `composite_sync=1` con la SCART) in `[MiSTer]`, `main=MiSTer_MediaCenter` in `[menu]` e `main=MiSTer_Physical-CD` in `[A0CD-*]`. **Non mettere `main=MiSTer_MediaCenter` nella sezione `[MiSTer]`: va solo in `[menu]`.** **Con `direct_video=1` (convertitori HDMI→VGA, scaler esterni come RetroTINK) MMC non usa la sua uscita CRT:** sulla VGA arriva l'immagine dello scaler, Regola CRT non ha effetto e l'elenco può uscire ingrandito o tagliato. Per un CRT a 15 kHz sull'uscita analogica DB-15 lascia `direct_video=0` ([dettagli](https://github.com/bonna79/MiSTer_MediaCenter#uscita-video-hdmi-e-crt-a-15-khz)). Il Main di [MiSTer Physical Disc](https://github.com/Anime0t4ku/Main_MiSTer_Physical_Disc/releases), per i giochi su disco, si scarica dal suo progetto. Riavvia il MiSTer. Guida completa nel [README](https://github.com/bonna79/MiSTer_MediaCenter#installazione).

**I vostri commenti sono molto preziosi:** scrivetemi, anche quando funziona tutto. In caso di problemi apri una segnalazione in [Issues](https://github.com/bonna79/MiSTer_MediaCenter/issues) con foto dello schermo e i file `/tmp/mediacenter.log`, `/tmp/mediacenter_main.log` e `/tmp/mediacenter_crt`.

---

**English:** **MiSTer MediaCenter 4.7** turns the MiSTer into a player for DVD-Video, Video CD, Super Video CD, DivX/Xvid/MP4/MKV video and music, from disc, SD, USB, network and Jellyfin server, and now also for **live TV channels over the internet (IPTV)**, over HDMI and on a 15 kHz CRT.

**What's new in 4.7:**

- **IPTV:** the new **IPTV** entry in the source list opens the M3U channel lists (`.m3u`, `.m3u8`) put in the `/media/fat/IPTV` folder or written in `mediacenter.ini` (`MC_IPTV=`). It works with free lists such as [Free-TV/IPTV](https://github.com/Free-TV/IPTV) and [iptv-org](https://github.com/iptv-org/iptv). Progressive H.264 channels in 720p and 1080p use the FPGA accelerator; ◄► change channel, ▲▼ the audio track. The IPTV menus and controls are in all 7 menu languages.
- **Tune channels:** the first row of every list tries all the channels and writes a new list, `<name> (sintonizzati).m3u`, with only the ones that play well, one per name.
- **Channel numbers:** in tuned lists and in the favorites the channels are numbered 001, 002…; during a channel you pick the number with 3 digits on a USB keyboard or on an IR receiver that works as a keyboard.
- **Favorites:** **Y** in a channel list adds or removes the channel; the **Favorites** entry gathers the favorites of all lists.
- **Channels at 50 pictures per second** shown at a steady 25, and **separate network reading** (up to 3 seconds ahead): no more stutter when the network is late.
- **Main aligned with the official Release 20261203** of Main_MiSTer and **colour on composite/S-Video at 480i** in the MMC menu (the Main no longer applies `yc.txt` to its own menu).
- **Audio track switch in files:** the new track is now heard (before, in some files, it stayed silent).
- **Jellyfin 10.8:** videos and music now play with a Jellyfin 10.8 server too (before "Jellyfin server not reachable", [issue #4](https://github.com/bonna79/MiSTer_MediaCenter/issues/4)).
- **New image** with the text Ver. 4.7 H264 Jellyfin IPTV.

The `MiSTer_MediaCenter` Main and the `mediacenter` player change; the menu core `menu_mediacenter.rbf` is the same as in 4.6.2. **Restart the MiSTer after updating**, because the Main changes.

**How to add the free lists and how tuning works:** [IPTV](https://github.com/bonna79/MiSTer_MediaCenter/blob/main/README_EN.md#iptv) section of the README.

**Complete documentation (PDF):** [English](https://github.com/bonna79/MiSTer_MediaCenter/releases/download/v4.7/MMC_4.7_documentation_complete_EN.pdf) · [italiano](https://github.com/bonna79/MiSTer_MediaCenter/releases/download/v4.7/MMC_4.7_documentazione_completa_IT.pdf). The PDFs are also in the [docs](https://github.com/bonna79/MiSTer_MediaCenter/tree/main/docs) folder.

Tested on a real MiSTer from December 22 to 25, 2026, on a Sony Trinitron CRT (SCART RGB) and HDMI together:

| Test | Result |
| --- | --- |
| Free-TV Italy (about 440 channels) and iptv-org Italy (about 410) lists | They open, groups and channels scroll, ◄► change channel |
| Tune channels | Works: the channels that play remain, without duplicates |
| Channel numbers from a USB keyboard | They work |
| H.264 channels 720p and 1080p at 25 and 30 fps (Boing, Food Network) | Accelerator on; Boing 0.3% and Food Network 0.6% of pictures not shown |
| 720p channels at 50 fps (Canale 5, Italia 1) | Canale 5: 24.9 steady pictures per second, none late (before 16.5) |
| Mediaset channels with (G) | They close now and then: the server replies "HTTP 451" (geo-block), not caused by MMC |

Details in the [README](https://github.com/bonna79/MiSTer_MediaCenter/blob/main/README_EN.md#whats-new-in-version-47). What's new in 4.6.3 and earlier versions is in the [README](https://github.com/bonna79/MiSTer_MediaCenter/blob/main/README_EN.md#whats-new-in-version-463).

**Thanks:** Umberto Parisi (rmonic79) of the Beceri Videoludici, whose work on [MiSTer CRT Adjust](https://github.com/rmonic79/MiSTer-CRT-Adjust) made CRT Adjust possible ([YouTube channel](https://youtube.com/@rmonic79_ibecerivideoludici)); Max Riptide for the many tests and suggestions; mad4gith for the ideas to improve MMC; FDA for the technical support and the help in closing timing on seed 12 of the FPGA core.

**Install:** extract `MiSTer_MediaCenter.zip` to the root of the SD card: it holds everything MMC needs. Always update all files together (**from 4.6.3, 4.6.2, 4.6.1 or 4.6:** start **Update_Mister_Media_Center** from the Scripts menu or extract the zip over the old files, then restart (the Main changed); `MiSTer.ini` and `mediacenter.ini` stay as they are; **from 4.0:** also delete the old script `/media/fat/Scripts/mediacenter.sh`, otherwise Scripts shows two entries): Main `MiSTer_MediaCenter` to `/media/fat/`, ARM player `mediacenter` and menu core `menu_mediacenter.rbf` to `/media/fat/linux/`, scripts `Mister_Media_Center.sh` and `Update_Mister_Media_Center.sh` to `/media/fat/Scripts/`, `libdvdcss.so.2` to `/media/fat/dvdcss/`, `Mister_Media_Center.mgl` to `/media/fat/_Utility/`, `MMC_MiSTer_ini.txt` to `/media/fat/` (MD5s as in the Italian table above). If you do not have the update script yet, download it once over ssh: `cd /media/fat/Scripts && curl -sSfL --cacert /etc/ssl/certs/cacert.pem -O https://raw.githubusercontent.com/bonna79/MiSTer_MediaCenter/main/Scripts/Update_Mister_Media_Center.sh` ([guide](https://github.com/bonna79/MiSTer_MediaCenter/blob/main/README_EN.md#installing-or-updating-with-the-script)). Copy the lines of `MMC_MiSTer_ini.txt` into `/media/fat/MiSTer.ini`. **Do not put `main=MiSTer_MediaCenter` in the `[MiSTer]` section: it goes only in `[menu]`.** **With `direct_video=1` (HDMI→VGA converters, external scalers such as RetroTINK) MMC does not use its own CRT output:** VGA gets the scaler's picture, CRT Adjust has no effect and the list may look enlarged or cut. For a 15 kHz CRT on the DB-15 analog output keep `direct_video=0` ([details](https://github.com/bonna79/MiSTer_MediaCenter/blob/main/README_EN.md#video-output-hdmi-and-15-khz-crt)). The [MiSTer Physical Disc](https://github.com/Anime0t4ku/Main_MiSTer_Physical_Disc/releases) Main, for game discs, is downloaded from its own project. Restart the MiSTer. Full guide in the [README](https://github.com/bonna79/MiSTer_MediaCenter/blob/main/README_EN.md#installation).

**Your feedback is very valuable:** write to me, even when everything works. If there are problems, open a report on [Issues](https://github.com/bonna79/MiSTer_MediaCenter/issues) with photos of the screen and the `/tmp/mediacenter.log`, `/tmp/mediacenter_main.log` and `/tmp/mediacenter_crt` files.
