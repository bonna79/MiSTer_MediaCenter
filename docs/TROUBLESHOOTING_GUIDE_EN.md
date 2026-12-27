# MiSTer MediaCenter: troubleshooting guide

Use this guide when something goes wrong. It explains how to collect the right information with the **Diagnostics_Mister_Media_Center** script and what to write when you report the problem, so it can be understood at once, without a long exchange of questions.

Versione italiana: [GUIDA_DIAGNOSTICA_IT.md](GUIDA_DIAGNOSTICA_IT.md)

## 1. First rule: do not restart the MiSTer

The player and Main logs are kept in memory, in the `/tmp` folder: **a restart or power-off erases them**. Opening MMC again also erases the previous player log. When you see the problem, leave the MiSTer on and run the script straight away. If you have already restarted, make the problem happen again and then run the script.

## 2. What the script does

`Diagnostics_Mister_Media_Center.sh` (the same script in Italian is `Diagnostica_Mister_Media_Center.sh`) gathers everything needed to understand the problem into one text file, and checks by itself for the setup mistakes we have already seen several times. It changes nothing on the MiSTer and does not send the report over the internet: it only writes one file to the SD card.

What goes into the diagnostic report:

- **Versions:** the MD5 fingerprint of the Main, the player and the menu core, compared with those of the releases from 3.0 on. This shows for certain which version is installed (for example "4.7"), whether it is a test build, and whether files from different versions are mixed. It also says which Main is actually running, the MMC one or another.
- **MiSTer.ini:** whether `main=MiSTer_MediaCenter` is in the `[menu]` section (where it belongs) or, by mistake, in `[MiSTer]`, and whether the menu gets `fb_terminal=2`, which comes from the CRT block of other scripts (for example the MAME one). It reads the file the way the Main does: sections in the order they are written, and the last value wins.
- **Video outputs:** what comes out of the VGA, worked out from the menu settings (`vga_scaler`, `direct_video`, `forced_scandoubler`), together with the video mode the Main actually measures on the core's output (for example "720x480i 15.73 kHz 59.94 Hz"):
  - with `vga_scaler=1` the VGA carries the **scaler**, that is, the same picture as HDMI at the `video_mode` resolution (usually 31 kHz or more), and CRT Adjust has no effect;
  - with `direct_video=1`, while MMC is open, the VGA carries the **scaler** at 640x240 or 640x288 (15 kHz), or 640x480 or 640x576 (31 kHz) with `forced_scandoubler=1`: CRT Adjust has no effect and the list looks enlarged or cut. This is right only with an HDMI→VGA adapter or an external scaler on HDMI;
  - with `forced_scandoubler=1` the MMC menu comes out at **31 kHz** (480p/576p): right for a VGA monitor, but a 15 kHz CRT stays black or out of sync;
  - otherwise the VGA carries the MMC CRT output at **15 kHz**: right for a CRT TV, but a 31 kHz VGA monitor cannot show it.

  If the measured mode is not the expected one, the report says so. It also checks `yc.txt`: with the MMC Main before 4.7, the `MENU_59.9i` line made the 480i menu black and white on composite and S-Video.
- **mediacenter.ini**, the IPTV lists and the number of favorites.
- **Devices and system:** USB optical drive, USB devices, mounted drives, free space on the SD card, network and internet, system clock, memory, and the latest system messages (dmesg) about USB, discs and network.
- **Logs:** the last lines of `/tmp/mediacenter.log` (the player), `/tmp/mediacenter_main.log` (the Main) and `/tmp/Update_Mister_Media_Center.log` (the update), and the output measurement in `/tmp/mediacenter_crt`.

**Privacy:** in the report, passwords, keys, codes, the Jellyfin user and server names, the names of network folders and Wi-Fi, e-mail addresses, the serial numbers of USB devices and the network card addresses (MAC) are hidden with `***`. In web addresses, the user name and password written before `@` are hidden, and so are the folders between the server name and the last part (where paid IPTV lists put the user name and password, for example `http://server/live/USER/PASSWORD/123.ts`) and the part after `?`. The Jellyfin access key is never copied. The names and paths of the files played (including the folders), the titles, the names of the IPTV lists and channels, and the server addresses stay visible, because they help to understand the problem: read the file before you publish it.

## 3. How to use it

1. Make the problem happen (or leave the MiSTer as it is, if it has just happened).
2. Go back to the MiSTer menu, open **Scripts** and run **Diagnostics_Mister_Media_Center**. It takes a few seconds. At the end, if "Press any key to continue" appears, press a key to go back to the menu.
3. Read the summary on screen. Each line starts with:
   - `OK`: fine;
   - `!!`: warning, something to check, and the line often says what to do;
   - `--`: just information.

   If the lines are cut or disappear quickly, it does not matter: they are all in the report too.
4. The full report is in `/media/fat/MMC_diagnostics/MMC_diagnostics_<date>_<time>.txt`. If the SD card cannot be written, it goes to `/tmp` (`/tmp/MMC_diagnostics_<date>_<time>.txt`; the script shows the path at the end): in that case copy it before switching off, because a restart erases it, with `scp 'root@MISTER_ADDRESS:/tmp/MMC_diagnostics_*.txt' .`
5. Copy it to your computer:
   - take out the SD card (with the MiSTer off, when you are done) and open it on the computer: the folder is `MMC_diagnostics`;
   - or, from a terminal on the computer with the MiSTer on (use your MiSTer's address; the default `root` password is `1`):
     ```sh
     scp 'root@MISTER_ADDRESS:/media/fat/MMC_diagnostics/*.txt' .
     ```
6. Open an issue on the [Issues](https://github.com/bonna79/MiSTer_MediaCenter/issues) page, attach the report and add the information in section 4.

If the script is not yet in the Scripts menu, download it once over ssh (connect from the computer with `ssh root@MISTER_ADDRESS`):

```sh
cd /media/fat/Scripts && curl -sSfL --cacert /etc/ssl/certs/cacert.pem -O https://raw.githubusercontent.com/bonna79/MiSTer_MediaCenter/main/Scripts/Diagnostics_Mister_Media_Center.sh
```

## 4. What to write in the issue

The script cannot know what is outside the MiSTer: the VGA output, for example, gets no information back from the monitor. You need to write this yourself.

**The problem**

- What you did, what you expected and what happened.
- What you were playing:
  - a disc: title, type (DVD, Video CD, audio CD), PAL or NTSC, original or burned (DVD-R, CD-R), protected or not, DVD region;
  - a file: name, format, resolution and frames per second, if you know them;
  - from where: USB optical drive, SD card, USB stick, network folder (SMB or NFS), Jellyfin (with the server version), IPTV (list and channel).
- Does it happen every time or now and then? Did it also happen with the previous version?
- **A photo or video of the screen**, which helps a lot.

**Screens and physical connections**, for each connected screen:

- **What screen it is:** 15 kHz CRT TV, professional monitor (PVM/BVM), multi-sync arcade monitor (15/25/31 kHz), 31 kHz VGA monitor, HDMI TV or monitor, projector. Brand and model.
- **If it is a CRT:** does it accept both 50 Hz and 60 Hz (PAL and NTSC)? Which country was it sold in?
- **Which MiSTer output:** HDMI, VGA on the I/O board (analog output), HDMI→VGA adapter (direct video).
- **Which cable and signal:** VGA→SCART RGB (composite or separate sync), component YPbPr, S-Video, composite, VGA, sync on green, HDMI.
- **Everything in between**, even if it seems unimportant: HDMI→VGA converters, external scalers (RetroTINK, OSSC, Morph and similar), transcoders (RGB to component or S-Video), SCART switches or selectors, HDMI splitters, video capture cards, AV receivers, soundbars or HDMI audio extractors, sync strippers, ground loop isolators, extension cables, adapters.
- Whether the devices are plugged into the same socket or power strip.

**Sound:** where it goes (HDMI, the I/O board's analog jack, optical output, SCART, amplifier).

**The MiSTer**

- The board: original DE10-Nano or a compatible board (for example MiSTer Pi, QMTech, MiSTer Multisystem), which sometimes has its own analog or SCART output.
- I/O board (model or version), USB hub (powered or not), optical drive (brand and model), controller (model and how it is connected: USB, Bluetooth, adapter), keyboard or IR remote receiver, network (cable or Wi-Fi).
- Also attach your `MiSTer.ini`: the report copies only a few of its lines.

You can copy this template:

```text
Problem:
What I was playing and from where:
Happens every time / now and then:
Happened with the previous version:
Screen 1 (type, brand and model):
  accepts 50 and 60 Hz:
  MiSTer output:
  cable and signal:
  devices in between:
Screen 2:
Sound goes to:
MiSTer (board, I/O board, hub, optical drive, controller, network):
Attached: diagnostic report, MiSTer.ini, photo or video
```

## 5. Common problems and fixes

| What you see | Likely cause | What to do |
| --- | --- | --- |
| CRT black or out of sync in the MMC menu | `forced_scandoubler=1` (31 kHz) for the menu | `forced_scandoubler=0` in `[MiSTer]` and no `forced_scandoubler` line in `[menu]` |
| 31 kHz VGA monitor black in the MMC menu | the VGA carries the 15 kHz output for CRTs | `forced_scandoubler=1` in `[MiSTer]` and no `forced_scandoubler=0` line in `[menu]`, or use HDMI |
| CRT Adjust changes the numbers but the picture does not move, or the list looks enlarged or cut | `direct_video=1` or `vga_scaler=1`: the VGA carries the scaler | for a CRT on the analog output: `direct_video=0` and `vga_scaler=0` |
| The MMC menu looks wrong on the CRT after installing other scripts (for example MAME) | `fb_terminal=2` for the menu, from those scripts' CRT block | put a `;` in front of the `fb_terminal=2` line |
| On SCART the picture rolls or does not lock | `composite_sync=0` | remove `composite_sync=0` (the default is 1) |
| 480i menu in black and white on composite or S-Video | `MENU_59.9i` line in `yc.txt` with the MMC Main before 4.7 | update to 4.7, or delete the `MENU_59.9i` line |
| A disc does not start by itself, or the normal MiSTer menu appears | `main=MiSTer_MediaCenter` is not in `[menu]`, or `PHYSICAL_DISC_BOOT=1` is missing | copy the lines of `MMC_MiSTer_ini.txt` into `MiSTer.ini`, then restart |
| Odd behaviour after an update | files from different versions | run **Update_Mister_Media_Center** and restart |
| Protected DVDs do not open | `libdvdcss.so.2` missing from `/media/fat/dvdcss/` | extract the zip again or run the update |
| Jellyfin or IPTV unreachable | no network or internet | check the "network" and "internet" lines of the report |
| An IPTV channel (for example a Mediaset one) stops now and then | the server refuses the video ("HTTP 451", geo-block: the channel is only available in some countries) | not caused by MMC |
| Choppy video | depends on format and resolution | attach the report: `mediacenter.log` says how many pictures were skipped and how long each picture took to prepare; see also [Formats and recommended resolutions](../README_EN.md#formats-and-recommended-resolutions) |

The other settings are explained in the README, in [Video output: HDMI and 15 kHz CRT](../README_EN.md#video-output-hdmi-and-15-khz-crt) and [Installation](../README_EN.md#installation).
