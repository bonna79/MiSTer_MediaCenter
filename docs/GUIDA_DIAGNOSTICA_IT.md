# MiSTer MediaCenter: guida alla diagnostica

Questa guida serve quando qualcosa non va: spiega come raccogliere le informazioni giuste con lo script **Diagnostica_Mister_Media_Center** e cosa scrivere nella segnalazione, così il problema si capisce subito, senza un lungo scambio di domande e risposte.

English version: [TROUBLESHOOTING_GUIDE_EN.md](TROUBLESHOOTING_GUIDE_EN.md)

## 1. Prima regola: non riavviare il MiSTer

I registri (log) del lettore e del Main stanno in memoria, nella cartella `/tmp`: **un riavvio o uno spegnimento li cancella**. Anche riaprire MMC cancella il registro del lettore della volta prima. Quando vedi il problema, lascia acceso il MiSTer e lancia subito lo script. Se hai già riavviato, fai succedere di nuovo il problema e poi lancia lo script.

## 2. A cosa serve lo script

`Diagnostica_Mister_Media_Center.sh` (lo stesso script in inglese è `Diagnostics_Mister_Media_Center.sh`) raccoglie in un solo file di testo tutto quello che serve per capire il problema, e controlla da solo gli errori di configurazione che abbiamo già visto più volte. Non cambia niente sul MiSTer e non manda il rapporto su internet: scrive solo un file sulla SD.

Cosa scrive nel rapporto:

- **Versioni:** l'impronta MD5 del Main, del lettore e del core del menu, confrontata con quelle delle release dalla 3.0 in poi. Così si sa con certezza quale versione c'è (per esempio "4.7"), se è una build di prova, e se ci sono file di versioni diverse mescolati. Dice anche quale Main sta girando davvero, quello di MMC o un altro.
- **MiSTer.ini:** se `main=MiSTer_MediaCenter` è nella sezione `[menu]` (dove deve stare) o, per errore, in `[MiSTer]`, e se per il menu c'è `fb_terminal=2`, che arriva dal blocco CRT di altri script (per esempio quello di MAME). Legge il file come il Main: le sezioni nell'ordine in cui sono scritte, e vale l'ultimo valore.
- **Uscite video:** cosa esce dalla VGA, calcolato dalle impostazioni del menu (`vga_scaler`, `direct_video`, `forced_scandoubler`), insieme al modo video che il Main misura davvero sull'uscita del core (per esempio "720x480i 15.73 kHz 59.94 Hz"):
  - con `vga_scaler=1` sulla VGA esce lo **scaler**, cioè la stessa immagine dell'HDMI alla risoluzione di `video_mode` (di solito 31 kHz o più), e Regola CRT non ha effetto;
  - con `direct_video=1`, quando MMC è aperto, sulla VGA esce lo **scaler** a 640x240 o 640x288 (15 kHz), oppure a 640x480 o 640x576 (31 kHz) con `forced_scandoubler=1`: Regola CRT non ha effetto e l'elenco esce ingrandito o tagliato. È giusto solo con un adattatore HDMI→VGA o uno scaler esterno collegato all'HDMI;
  - con `forced_scandoubler=1` il menu di MMC esce a **31 kHz** (480p/576p): giusto per un monitor VGA, ma un CRT a 15 kHz resta nero o fuori sincronia;
  - altrimenti sulla VGA c'è l'uscita CRT di MMC a **15 kHz**: giusta per un televisore CRT, ma un monitor VGA a 31 kHz non la mostra.

  Se il modo misurato non è quello atteso, lo scrive. Controlla anche `yc.txt`: la riga `MENU_59.9i`, con il Main di MMC prima della 4.7, faceva uscire il menu a 480i in bianco e nero in composito e S-Video.
- **mediacenter.ini**, le liste IPTV e il numero dei preferiti.
- **Dispositivi e sistema:** lettore ottico USB, dispositivi USB, unità montate, spazio libero sulla SD, rete e internet, ora del sistema, memoria, gli ultimi messaggi del sistema (dmesg) su USB, dischi e rete.
- **Log:** le ultime righe di `/tmp/mediacenter.log` (il lettore), `/tmp/mediacenter_main.log` (il Main) e `/tmp/Update_Mister_Media_Center.log` (l'aggiornamento), e la misura dell'uscita in `/tmp/mediacenter_crt`.

**Privacy:** nel rapporto le password, le chiavi, i codici, i nomi dell'utente e del server Jellyfin, i nomi delle cartelle di rete e del Wi-Fi, gli indirizzi e-mail, i numeri di serie dei dispositivi USB e gli indirizzi delle schede di rete (MAC) sono nascosti con `***`. Negli indirizzi sono nascosti il nome utente e la password scritti prima di `@`, le cartelle tra il nome del server e l'ultima parte (dove le liste IPTV a pagamento mettono nome utente e password, per esempio `http://server/live/UTENTE/PASSWORD/123.ts`) e la parte dopo `?`. La chiave di accesso a Jellyfin non viene mai copiata. Restano visibili i nomi e i percorsi dei file riprodotti (comprese le cartelle), i titoli, i nomi delle liste e dei canali IPTV, e l'indirizzo dei server, perché servono a capire il problema: rileggi il file prima di pubblicarlo.

## 3. Come si usa

1. Fai succedere il problema (o lascia il MiSTer com'è, se è appena successo).
2. Torna al menu del MiSTer, apri **Scripts** e lancia **Diagnostica_Mister_Media_Center**. Dura qualche secondo. Alla fine, se compare "Press any key to continue", premi un tasto per tornare al menu.
3. Sullo schermo leggi il riassunto. Ogni riga comincia con:
   - `OK`: va bene;
   - `!!`: avviso, c'è qualcosa da controllare e spesso la riga dice cosa fare;
   - `--`: solo un'informazione.

   Se le righe sono tagliate o spariscono subito, non importa: sono tutte anche nel rapporto.
4. Il rapporto completo è in `/media/fat/MMC_diagnostica/MMC_diagnostica_<data>_<ora>.txt`. Se la SD non si può scrivere, va in `/tmp` (`/tmp/MMC_diagnostica_<data>_<ora>.txt`; lo script scrive il percorso alla fine): in questo caso copialo prima di spegnere, perché un riavvio lo cancella, con `scp 'root@INDIRIZZO_DEL_MISTER:/tmp/MMC_diagnostica_*.txt' .`
5. Copialo sul computer:
   - togli la SD (a MiSTer spento, quando hai finito) e aprila sul computer: la cartella è `MMC_diagnostica`;
   - oppure dal terminale del computer, con il MiSTer acceso (metti l'indirizzo del tuo MiSTer; la password normale di `root` è `1`):
     ```sh
     scp 'root@INDIRIZZO_DEL_MISTER:/media/fat/MMC_diagnostica/*.txt' .
     ```
6. Apri una segnalazione nella pagina [Issues](https://github.com/bonna79/MiSTer_MediaCenter/issues), allega il rapporto e aggiungi le informazioni della sezione 4.

Se lo script non c'è ancora nel menu Scripts, scaricalo una volta via ssh (collegandoti al MiSTer dal computer con `ssh root@INDIRIZZO_DEL_MISTER`):

```sh
cd /media/fat/Scripts && curl -sSfL --cacert /etc/ssl/certs/cacert.pem -O https://raw.githubusercontent.com/bonna79/MiSTer_MediaCenter/main/Scripts/Diagnostica_Mister_Media_Center.sh
```

## 4. Cosa scrivere nella segnalazione

Lo script non può sapere cosa c'è fuori dal MiSTer: la VGA, per esempio, non riceve nessuna informazione dal monitor. Queste informazioni le devi scrivere tu.

**Il problema**

- Cosa hai fatto, cosa ti aspettavi e cosa è successo.
- Cosa stavi riproducendo:
  - un disco: titolo, tipo (DVD, Video CD, CD audio), PAL o NTSC, originale o masterizzato (DVD-R, CD-R), protetto o no, regione del DVD;
  - un file: nome, formato, risoluzione e immagini al secondo, se le sai;
  - da dove: lettore ottico USB, SD, chiavetta USB, cartella di rete (SMB o NFS), Jellyfin (con la versione del server), IPTV (lista e canale).
- Succede sempre o ogni tanto? Succedeva anche con la versione precedente?
- **Foto o video dello schermo**, che aiutano moltissimo.

**Schermi e collegamenti fisici**, per ogni schermo collegato:

- **Che schermo è:** televisore CRT a 15 kHz, monitor professionale (PVM/BVM), monitor arcade multifrequenza (15/25/31 kHz), monitor VGA a 31 kHz, televisore o monitor HDMI, proiettore. Marca e modello.
- **Se è un CRT:** accetta sia 50 Hz sia 60 Hz (PAL e NTSC)? In che paese è stato venduto?
- **Da quale uscita del MiSTer:** HDMI, VGA della scheda I/O (uscita analogica), adattatore HDMI→VGA (direct video).
- **Con quale cavo e quale segnale:** VGA→SCART RGB (con sincronismo composito o separato), componente YPbPr, S-Video, composito, VGA, sincronismo sul verde (sync on green), HDMI.
- **Tutto quello che c'è in mezzo**, anche se sembra non contare: convertitori HDMI→VGA, scaler esterni (RetroTINK, OSSC, Morph e simili), transcodificatori (da RGB a componente o S-Video), commutatori o selettori SCART, splitter HDMI, schede di acquisizione video, sintoamplificatori, soundbar o estrattori audio HDMI, estrattori di sincronismo (sync stripper), isolatori di massa, prolunghe, adattatori.
- Se gli apparecchi sono collegati alla stessa presa o ciabatta.

**L'audio:** da dove esce (HDMI, jack analogico della scheda I/O, uscita ottica, SCART, amplificatore).

**Il MiSTer**

- La scheda: DE10-Nano originale o scheda compatibile (per esempio MiSTer Pi, QMTech, MiSTer Multisystem), che a volte ha un'uscita analogica o SCART sua.
- Scheda I/O (modello o versione), hub USB (alimentato o no), lettore ottico (marca e modello), pad (modello e come è collegato: USB, Bluetooth, adattatore), tastiera o ricevitore per telecomando IR, rete (cavo o Wi-Fi).
- Allega anche il tuo `MiSTer.ini`: il rapporto ne riporta solo alcune righe.

Puoi copiare questo modello:

```text
Problema:
Cosa riproducevo e da dove:
Succede sempre / ogni tanto:
Succedeva con la versione precedente:
Schermo 1 (tipo, marca e modello):
  accetta 50 e 60 Hz:
  uscita del MiSTer:
  cavo e segnale:
  apparecchi in mezzo:
Schermo 2:
Audio esce da:
MiSTer (scheda, scheda I/O, hub, lettore ottico, pad, rete):
Allegati: rapporto della diagnostica, MiSTer.ini, foto o video
```

## 5. Problemi frequenti e soluzioni

| Cosa vedi | Causa probabile | Cosa fare |
| --- | --- | --- |
| CRT nero o fuori sincronia nel menu di MMC | `forced_scandoubler=1` (31 kHz) per il menu | `forced_scandoubler=0` in `[MiSTer]` e nessuna riga `forced_scandoubler` in `[menu]` |
| Monitor VGA a 31 kHz nero nel menu di MMC | sulla VGA c'è l'uscita a 15 kHz per i CRT | `forced_scandoubler=1` in `[MiSTer]` e nessuna riga `forced_scandoubler=0` in `[menu]`, oppure usa l'HDMI |
| Regola CRT cambia i numeri ma l'immagine non si sposta, oppure l'elenco esce ingrandito o tagliato | `direct_video=1` o `vga_scaler=1`: sulla VGA c'è lo scaler | per un CRT sull'uscita analogica: `direct_video=0` e `vga_scaler=0` |
| Il menu di MMC sul CRT si vede male dopo aver installato altri script (per esempio MAME) | `fb_terminal=2` per il menu, dal blocco CRT di quegli script | metti un `;` davanti alla riga `fb_terminal=2` |
| Con la SCART l'immagine rotola o non si aggancia | `composite_sync=0` | togli `composite_sync=0` (il valore normale è 1) |
| Menu a 480i in bianco e nero in composito o S-Video | riga `MENU_59.9i` in `yc.txt` con il Main di MMC prima della 4.7 | aggiorna alla 4.7, oppure cancella la riga `MENU_59.9i` |
| Il disco non parte da solo, oppure compare il menu normale del MiSTer | `main=MiSTer_MediaCenter` non è in `[menu]`, oppure manca `PHYSICAL_DISC_BOOT=1` | copia le righe di `MMC_MiSTer_ini.txt` in `MiSTer.ini`, poi riavvia |
| Comportamenti strani dopo un aggiornamento | file di versioni diverse | lancia **Update_Mister_Media_Center** e riavvia |
| I DVD protetti non si aprono | manca `libdvdcss.so.2` in `/media/fat/dvdcss/` | estrai di nuovo lo zip o lancia l'aggiornamento |
| Jellyfin o IPTV non raggiungibili | rete o internet assenti | controlla le righe "rete" e "internet" del rapporto |
| Un canale IPTV (per esempio di Mediaset) si ferma ogni tanto | il server rifiuta il video ("HTTP 451", blocco geografico: il canale si vede solo in alcuni paesi) | non dipende da MMC |
| Video a scatti | dipende da formato e risoluzione | allega il rapporto: `mediacenter.log` dice quante immagini sono state saltate e quanto tempo è servito per preparare ogni immagine; vedi anche [Formati e risoluzioni consigliate](../README.md#formati-e-risoluzioni-consigliate) |

Il resto delle impostazioni è spiegato nel README, in [Uscita video: HDMI e CRT a 15 kHz](../README.md#uscita-video-hdmi-e-crt-a-15-khz) e in [Installazione](../README.md#installazione).
