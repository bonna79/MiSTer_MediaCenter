<p align="center"><img src="https://raw.githubusercontent.com/bonna79/MiSTer_MediaCenter/main/docs/mmc.png" alt="MiSTer Media Center" width="720"></p>

> Sviluppato con l'aiuto dell'intelligenza artificiale (Claude di Anthropic). / Developed with the help of AI (Anthropic's Claude).

**MiSTer MediaCenter 4.7.1** trasforma il MiSTer in un lettore per DVD-Video, Video CD, Super Video CD, video DivX/Xvid/MP4/MKV e musica, da disco, SD, USB, rete e server Jellyfin, e per i canali TV in diretta via internet (IPTV), su HDMI e su CRT a 15 kHz.

**Novità della 4.7.1: la diagnostica**

- **Script di diagnostica:** nel menu Scripts ci sono **Diagnostica_Mister_Media_Center** (in italiano) e **Diagnostics_Mister_Media_Center** (lo stesso script in inglese). Quando qualcosa non va, raccoglie in un solo file versioni, impostazioni, uscite video, dispositivi, rete e log, e segnala da solo gli errori di configurazione più comuni.
- **CRT o monitor VGA:** dice se dalla VGA esce un segnale a 15 kHz, a 31 kHz o l'immagine dello scaler.
- **Privacy:** lo script non cambia le impostazioni e non manda il rapporto su internet. Password, chiavi, codici, nomi utente (anche negli indirizzi delle liste IPTV a pagamento) e numeri di serie sono nascosti con `***`. I titoli e i percorsi dei file, i nomi dei canali e gli indirizzi dei server restano visibili: rileggi il file prima di pubblicarlo.
- **Guida alla diagnostica:** [italiano](https://github.com/bonna79/MiSTer_MediaCenter/blob/main/docs/GUIDA_DIAGNOSTICA_IT.md) · [English](https://github.com/bonna79/MiSTer_MediaCenter/blob/main/docs/TROUBLESHOOTING_GUIDE_EN.md), con cosa scrivere sui collegamenti e sugli apparecchi usati e le soluzioni ai problemi più comuni.

MMC ha le stesse funzioni della 4.7: il Main `MiSTer_MediaCenter` e il lettore `mediacenter` sono ricompilati senza modifiche (cambiano il numero di build e la data); il core del menu `menu_mediacenter.rbf` è lo stesso della 4.6.2. **Dopo l'aggiornamento riavvia il MiSTer**, perché il file del Main cambia.

**Se arrivi dalla 4.6.3 o da una versione precedente** trovi anche le novità della 4.7: canali TV in diretta (IPTV), sintonizzazione, numeri dei canali, preferiti e Jellyfin 10.8. Sono nel [README](https://github.com/bonna79/MiSTer_MediaCenter#novità-della-versione-47).

**Documentazione completa (PDF):** [italiano](https://github.com/bonna79/MiSTer_MediaCenter/releases/download/v4.7.1/MMC_4.7.1_documentazione_completa_IT.pdf) · [English](https://github.com/bonna79/MiSTer_MediaCenter/releases/download/v4.7.1/MMC_4.7.1_documentation_complete_EN.pdf), con la nuova pagina sulla diagnostica. I PDF sono anche nella cartella [docs](https://github.com/bonna79/MiSTer_MediaCenter/tree/main/docs).

Lo script è stato provato su un MiSTer vero il 27 dicembre 2026, con un CRT Sony Trinitron (SCART RGB). Dettagli nel [README](https://github.com/bonna79/MiSTer_MediaCenter#novità-della-versione-471).

**Ringraziamenti:**

- **Umberto Parisi** (rmonic79) dei **Beceri Videoludici**: la funzione Regola CRT è stata possibile grazie al suo lavoro su [MiSTer CRT Adjust](https://github.com/rmonic79/MiSTer-CRT-Adjust). Vi consiglio di seguire il loro canale YouTube: [I Beceri Videoludici](https://youtube.com/@rmonic79_ibecerivideoludici).
- **Max Riptide**, per le numerose prove fatte e i suggerimenti.
- **mad4gith**, per le idee suggerite per migliorare MMC.
- **FDA**, per il supporto tecnico e l'aiuto a chiudere il seme 12 del core FPGA.

**Installazione:** estrai `MiSTer_MediaCenter.zip` nella cartella principale della SD: contiene tutto quello che serve a MMC. Aggiorna sempre tutti i file insieme. **Dalla 4.7, 4.6.3, 4.6.2, 4.6.1 o 4.6:** lancia **Update_Mister_Media_Center** dal menu Scripts oppure estrai lo zip sopra i file vecchi, poi riavvia (il Main è cambiato); `MiSTer.ini` e `mediacenter.ini` restano come sono. **Dalla 4.0:** cancella anche il vecchio script `/media/fat/Scripts/mediacenter.sh` (altrimenti negli Scripts compaiono due voci). Chi non ha ancora lo script lo scarica una volta via ssh: `cd /media/fat/Scripts && curl -sSfL --cacert /etc/ssl/certs/cacert.pem -O https://raw.githubusercontent.com/bonna79/MiSTer_MediaCenter/main/Scripts/Update_Mister_Media_Center.sh` ([guida](https://github.com/bonna79/MiSTer_MediaCenter#installare-o-aggiornare-con-lo-script)).

| File | Cartella |
| --- | --- |
| `MiSTer_MediaCenter` (Main) | `/media/fat/` |
| `mediacenter` (lettore ARM) | `/media/fat/linux/` |
| `menu_mediacenter.rbf` (core del menu) | `/media/fat/linux/` |
| `Mister_Media_Center.sh` (script del lettore) | `/media/fat/Scripts/` |
| `Update_Mister_Media_Center.sh` (script che installa o aggiorna) | `/media/fat/Scripts/` |
| `Diagnostica_Mister_Media_Center.sh` (diagnostica in italiano) | `/media/fat/Scripts/` |
| `Diagnostics_Mister_Media_Center.sh` (diagnostica in inglese) | `/media/fat/Scripts/` |
| `libdvdcss.so.2` | `/media/fat/dvdcss/` |
| `Mister_Media_Center.mgl` (voce nell'elenco dei core) | `/media/fat/_Utility/` |
| `MMC_MiSTer_ini.txt` (righe per `MiSTer.ini`) | `/media/fat/` |

MD5 dei file nello zip: `MiSTer_MediaCenter` d96348716655e5b8a5ccf2500f347d4e, `mediacenter` db84fd4c229e319b732ca4067b67487c, `menu_mediacenter.rbf` 4e9b7bb85f167409ec1c2f5157a112a8, `Mister_Media_Center.sh` 395f18116ad0a3156ccc3500e551e2d2, `Update_Mister_Media_Center.sh` ea5d56246f3cb799fe00e7830cd4f0c4, `Diagnostica_Mister_Media_Center.sh` e `Diagnostics_Mister_Media_Center.sh` eadef0cba5e43775e803390df95a49ad, `libdvdcss.so.2` 7a140afb27296b1a7417358bbcc44cfd, `Mister_Media_Center.mgl` 751b315ebc12185445e40a785e44f404.

Copia in `/media/fat/MiSTer.ini` le righe di `MMC_MiSTer_ini.txt`: `vga_scaler=0`, `forced_scandoubler=0` (e `composite_sync=1` con la SCART) in `[MiSTer]`, `main=MiSTer_MediaCenter` in `[menu]` e `main=MiSTer_Physical-CD` in `[A0CD-*]`. **Non mettere `main=MiSTer_MediaCenter` nella sezione `[MiSTer]`: va solo in `[menu]`.** **Con `direct_video=1` (convertitori HDMI→VGA, scaler esterni come RetroTINK) MMC non usa la sua uscita CRT:** sulla VGA arriva l'immagine dello scaler, Regola CRT non ha effetto e l'elenco può uscire ingrandito o tagliato. Per un CRT a 15 kHz sull'uscita analogica DB-15 lascia `direct_video=0` ([dettagli](https://github.com/bonna79/MiSTer_MediaCenter#uscita-video-hdmi-e-crt-a-15-khz)). Il Main di [MiSTer Physical Disc](https://github.com/Anime0t4ku/Main_MiSTer_Physical_Disc/releases), per i giochi su disco, si scarica dal suo progetto. Riavvia il MiSTer. Guida completa nel [README](https://github.com/bonna79/MiSTer_MediaCenter#installazione).

**I vostri commenti sono molto preziosi:** scrivetemi, anche quando funziona tutto. In caso di problemi, **senza riavviare**, lancia **Diagnostica_Mister_Media_Center** dal menu Scripts e apri una segnalazione in [Issues](https://github.com/bonna79/MiSTer_MediaCenter/issues) con il rapporto che crea in `/media/fat/MMC_diagnostica` e le foto dello schermo ([guida](https://github.com/bonna79/MiSTer_MediaCenter/blob/main/docs/GUIDA_DIAGNOSTICA_IT.md)).

---

**English:** **MiSTer MediaCenter 4.7.1** turns the MiSTer into a player for DVD-Video, Video CD, Super Video CD, DivX/Xvid/MP4/MKV video and music, from disc, SD, USB, network and Jellyfin server, and for live TV channels over the internet (IPTV), over HDMI and on a 15 kHz CRT.

**What's new in 4.7.1: diagnostics**

- **Diagnostics script:** the Scripts menu has **Diagnostics_Mister_Media_Center** (in English) and **Diagnostica_Mister_Media_Center** (the same script in Italian). When something goes wrong, it gathers versions, settings, video outputs, devices, network and logs in one file, and points out the most common configuration mistakes by itself.
- **CRT or VGA monitor:** it says whether VGA carries a 15 kHz signal, a 31 kHz one or the scaler's picture.
- **Privacy:** the script does not change the settings and does not send the report over the internet. Passwords, keys, codes, user names (also inside the addresses of paid IPTV lists) and serial numbers are hidden with `***`. File titles and paths, channel names and server addresses stay visible: read the file before publishing it.
- **Troubleshooting guide:** [English](https://github.com/bonna79/MiSTer_MediaCenter/blob/main/docs/TROUBLESHOOTING_GUIDE_EN.md) · [italiano](https://github.com/bonna79/MiSTer_MediaCenter/blob/main/docs/GUIDA_DIAGNOSTICA_IT.md), with what to write about the connections and devices used and the fixes for the most common problems.

MMC has the same functions as 4.7: the `MiSTer_MediaCenter` Main and the `mediacenter` player are rebuilt without changes (the build number and the date change); the menu core `menu_mediacenter.rbf` is the same as in 4.6.2. **Restart the MiSTer after updating**, because the Main file changes.

**If you come from 4.6.3 or an earlier version** you also get what 4.7 brought: live TV channels (IPTV), channel tuning, channel numbers, favorites and Jellyfin 10.8. See the [README](https://github.com/bonna79/MiSTer_MediaCenter/blob/main/README_EN.md#whats-new-in-version-47).

**Complete documentation (PDF):** [English](https://github.com/bonna79/MiSTer_MediaCenter/releases/download/v4.7.1/MMC_4.7.1_documentation_complete_EN.pdf) · [italiano](https://github.com/bonna79/MiSTer_MediaCenter/releases/download/v4.7.1/MMC_4.7.1_documentazione_completa_IT.pdf), with the new page about diagnostics. The PDFs are also in the [docs](https://github.com/bonna79/MiSTer_MediaCenter/tree/main/docs) folder.

The script was tested on a real MiSTer on December 27, 2026, with a Sony Trinitron CRT (SCART RGB). Details in the [README](https://github.com/bonna79/MiSTer_MediaCenter/blob/main/README_EN.md#whats-new-in-version-471).

**Thanks:** Umberto Parisi (rmonic79) of the Beceri Videoludici, whose work on [MiSTer CRT Adjust](https://github.com/rmonic79/MiSTer-CRT-Adjust) made CRT Adjust possible ([YouTube channel](https://youtube.com/@rmonic79_ibecerivideoludici)); Max Riptide for the many tests and suggestions; mad4gith for the ideas to improve MMC; FDA for the technical support and the help in closing timing on seed 12 of the FPGA core.

**Install:** extract `MiSTer_MediaCenter.zip` to the root of the SD card: it holds everything MMC needs. Always update all files together (**from 4.7, 4.6.3, 4.6.2, 4.6.1 or 4.6:** start **Update_Mister_Media_Center** from the Scripts menu or extract the zip over the old files, then restart (the Main changed); `MiSTer.ini` and `mediacenter.ini` stay as they are; **from 4.0:** also delete the old script `/media/fat/Scripts/mediacenter.sh`, otherwise Scripts shows two entries): Main `MiSTer_MediaCenter` to `/media/fat/`, ARM player `mediacenter` and menu core `menu_mediacenter.rbf` to `/media/fat/linux/`, scripts `Mister_Media_Center.sh`, `Update_Mister_Media_Center.sh`, `Diagnostics_Mister_Media_Center.sh` and `Diagnostica_Mister_Media_Center.sh` to `/media/fat/Scripts/`, `libdvdcss.so.2` to `/media/fat/dvdcss/`, `Mister_Media_Center.mgl` to `/media/fat/_Utility/`, `MMC_MiSTer_ini.txt` to `/media/fat/` (the MD5s are in the Italian part above). If you do not have the update script yet, download it once over ssh: `cd /media/fat/Scripts && curl -sSfL --cacert /etc/ssl/certs/cacert.pem -O https://raw.githubusercontent.com/bonna79/MiSTer_MediaCenter/main/Scripts/Update_Mister_Media_Center.sh` ([guide](https://github.com/bonna79/MiSTer_MediaCenter/blob/main/README_EN.md#installing-or-updating-with-the-script)). Copy the lines of `MMC_MiSTer_ini.txt` into `/media/fat/MiSTer.ini`. **Do not put `main=MiSTer_MediaCenter` in the `[MiSTer]` section: it goes only in `[menu]`.** **With `direct_video=1` (HDMI→VGA converters, external scalers such as RetroTINK) MMC does not use its own CRT output:** VGA gets the scaler's picture, CRT Adjust has no effect and the list may look enlarged or cut. For a 15 kHz CRT on the DB-15 analog output keep `direct_video=0` ([details](https://github.com/bonna79/MiSTer_MediaCenter/blob/main/README_EN.md#video-output-hdmi-and-15-khz-crt)). The [MiSTer Physical Disc](https://github.com/Anime0t4ku/Main_MiSTer_Physical_Disc/releases) Main, for game discs, is downloaded from its own project. Restart the MiSTer. Full guide in the [README](https://github.com/bonna79/MiSTer_MediaCenter/blob/main/README_EN.md#installation).

**Your feedback is very valuable:** write to me, even when everything works. If there are problems, **without restarting**, run **Diagnostics_Mister_Media_Center** from the Scripts menu and open an issue on [Issues](https://github.com/bonna79/MiSTer_MediaCenter/issues) with the report it creates in `/media/fat/MMC_diagnostics` and photos of the screen ([guide](https://github.com/bonna79/MiSTer_MediaCenter/blob/main/docs/TROUBLESHOOTING_GUIDE_EN.md)).
