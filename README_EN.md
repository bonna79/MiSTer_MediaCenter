# MiSTer MediaCenter (MMC)

[Italiano](README.md) · **English**

<p align="center"><img src="docs/mmc.png" alt="MiSTer Media Center Ver. 4.7 H264 Jellyfin IPTV 1080p: DVD, MP3, DivX, Video CD, Super Video CD, CD Audio" width="720"></p>

> This project was developed with the help of artificial intelligence: the code and the documentation were written with Claude, Anthropic's AI, and tested by rgm on a real MiSTer.

## What it is

MiSTer MediaCenter (MMC) turns the MiSTer FPGA (DE10-Nano) into a media player for video and audio discs and files. One program, with the same controls, plays DVD-Video, Video CDs, Super Video CDs, DivX/Xvid/MP4 video and music.

It is made for **standard-definition** formats, at DVD resolution or lower, and for two kinds of screen:

- **LCD TVs**, through HDMI, at the TV's resolution;
- **above all CRT TVs**, through the analog VGA output at **15 kHz**: the video reaches the CRT as its original signal, 576i for PAL DVDs and 480i for NTSC ones, with no conversion, and the picture is fitted to the TV with CRT Adjust.

Both outputs work at the same time: the same video goes to the LCD TV over HDMI and to the CRT over VGA.

The MiSTer's ARM processor reads and decodes discs and files. The FPGA handles the video output: it scales the picture for HDMI and generates the 15 kHz signal for the CRT.

It reads from the USB optical drive, the SD card, USB sticks and network shares and from a Jellyfin server; since 4.7 it also plays live TV channels over the internet (IPTV), and since 4.8 it opens videos from websites with a link pasted on the phone.

The package is made of these parts:

| File | Where it goes on the SD card | What it does |
| --- | --- | --- |
| `MiSTer_MediaCenter` | `/media/fat/` | The Main, the MiSTer's main program, used in the menu. When you insert a disc it recognizes it: video discs and data DVDs open with the player, games start with the right core |
| `mediacenter` | `/media/fat/linux/` | The player itself, which runs on the ARM |
| `Mister_Media_Center.sh` | `/media/fat/Scripts/` | The script shown in **Scripts**: it opens the player to pick files from SD, USB, network or Jellyfin (up to 4.0 it was called `mediacenter.sh`) |
| `Update_Mister_Media_Center.sh` | `/media/fat/Scripts/` | The script that installs or updates MMC by downloading the latest release from GitHub (in the zip from 4.6.1) |
| `Diagnostics_Mister_Media_Center.sh` | `/media/fat/Scripts/` | The script that gathers versions, settings and logs into a report to attach to problem reports (see the [troubleshooting guide](docs/TROUBLESHOOTING_GUIDE_EN.md)); `Diagnostica_Mister_Media_Center.sh` is the same script in Italian |
| `menu_mediacenter.rbf` | `/media/fat/linux/` | MMC's menu core: the normal MiSTer menu plus the colour conversion, the 15 kHz output for the CRT and, from 3.0, the H.264 accelerator for 1080p |
| `libdvdcss.so.2` | `/media/fat/dvdcss/` | The library for reading protected DVDs |
| `Mister_Media_Center.mgl` | `/media/fat/_Utility/` | The **Mister_Media_Center** entry in the Utility folder of the core list: opens MMC from the MiSTer menu (from 4.6.3) |
| `MMC_MiSTer_ini.txt` | `/media/fat/` | The lines to copy into `MiSTer.ini` (it is not a `MiSTer.ini`: copy only the lines) |

The old `vcd_player` from the first versions is no longer needed: the Video CD player is inside `mediacenter`.

The player's on-screen texts are in Italian unless you choose another menu language: English (from 4.6), Spanish, French or German (from 4.6.1), Japanese or Simplified Chinese (from 4.6.3).

## What's new in version 4.7.1

4.7.1 adds **diagnostics**: a script that, when something goes wrong, gathers in one file everything needed to understand the problem, and a guide that explains how to use it. MMC has the same functions as 4.7: the `MiSTer_MediaCenter` Main and the `mediacenter` player are rebuilt without changes (the build number and the date change) and the `menu_mediacenter.rbf` menu core is the same as in 4.6.2.

- **Diagnostics script:** the Scripts menu has **Diagnostics_Mister_Media_Center** (in English) and **Diagnostica_Mister_Media_Center** (the same script in Italian). The script:
  - recognises the version of the Main, the player and the menu core, and says if files of different versions are mixed;
  - checks `MiSTer.ini` for the most common configuration mistakes and includes the lines of `mediacenter.ini`;
  - says whether VGA carries a **15 kHz** signal (CRT TV), a **31 kHz** one (VGA monitor) or the scaler's picture;
  - checks the optical drive, USB devices, free space on the SD card, network and internet, and adds the last lines of the logs.
- **Report to attach to problem reports:** it is a text file in `/media/fat/MMC_diagnostics` (`/media/fat/MMC_diagnostica` with the Italian script). The script does not change the settings and does not send the report over the internet. Passwords, keys, codes, user names (also inside the addresses of paid IPTV lists) and serial numbers are hidden with `***`; file titles and paths, channel names and server addresses stay visible: read the file before publishing it.
- **Troubleshooting guide:** in [English](docs/TROUBLESHOOTING_GUIDE_EN.md) and in [Italian](docs/GUIDA_DIAGNOSTICA_IT.md), with what to write about the connections and devices used and the fixes for the most common problems. The PDF documentation has a page about it too.

**How to use it:** right after the problem, **without restarting**, run the script from the Scripts menu, then attach the report to a problem report (see [Reporting a problem](#reporting-a-problem)).

**Updating from 4.7:** run **Update_Mister_Media_Center** from the Scripts menu, or extract the 4.7.1 zip over the old files. The Main file changes, so **restart the MiSTer** afterwards. `MiSTer.ini` and `mediacenter.ini` stay as they are.

The script was tested on a real MiSTer on December 27, 2026, with a Sony Trinitron CRT (SCART RGB): it recognises the version, measures the 480i output (15.74 kHz) and hides the serial numbers and the paths of the IPTV lists.

## What's new in version 4.7

4.7 adds **live TV over the internet (IPTV)** from free channel lists, with **channel tuning** that keeps only the channels that play well, **channel numbers**, **favorites** and a **new image**. The `MiSTer_MediaCenter` Main and the `mediacenter` player change; the `menu_mediacenter.rbf` menu core is the same as in 4.6.2.

- **IPTV:** the new **IPTV** entry in the source list opens the M3U channel lists (`.m3u` and `.m3u8` files) that you put in the `/media/fat/IPTV` folder, or the addresses written in `mediacenter.ini`. Channels arrive over http and https. How to add the free lists and how to use it: see [IPTV](#iptv).
  - A progressive H.264 channel in 720p or 1080p uses the FPGA accelerator, like files do.
  - If a channel has several qualities, MMC picks the best one up to 720 lines; if there is none, the lowest.
  - ◄► go to the previous or next channel of the list, ▲▼ change the audio track.
  - The IPTV menus and controls are in all the menu languages: Italian, English, Spanish, French, German, Japanese and Chinese.
- **Tune channels:** the first row of every list tries all the channels, without showing them, and writes a new list with only the ones that play well, one per name (the most compatible). No more scrolling through thousands of rows with duplicate or dead channels.
- **Channel numbers:** in tuned lists and in the favorites the channels are numbered 001, 002, 003… During a channel, type the 3-digit number on a USB keyboard or on an IR remote receiver that works as a keyboard, and MMC switches to that channel.
- **Favorites:** in a channel list **Y** adds the channel to the favorites or removes it (a `*` before the name marks it). The **Favorites** entry, which appears before the lists as soon as there is one favorite, gathers the favorites of all lists.
- **Channels at 50 pictures per second:** they play at a steady 25 pictures per second, without judder. Before, the skipped pictures were uneven.
- **Separate network reading:** during a live channel the network is read on its own, up to 3 seconds ahead. When the network is briefly late, the video no longer stutters.
- **Main aligned with the official Main_MiSTer Release of December 3, 2026** (`Release 20261203`), with the official changes for the cores.
- **Colour on composite and S-Video at 480i in the MMC menu:** with a `yc.txt` file holding the official menu line (`MENU_59.9i`), the MMC menu at 480i came out in black and white. Now the MMC Main does not apply `yc.txt` to its own menu.
- **Audio track switch in files:** with ▲▼ the new track is now heard. Before, in some files, it stayed silent.
- **Jellyfin 10.8:** with a Jellyfin 10.8 server, videos and music now play. Before, browsing worked, but opening an item showed "Jellyfin server not reachable".
- **New image** with the text Ver. 4.7 H264 Jellyfin IPTV.

**Updating from 4.6.3:** run **Update_Mister_Media_Center** from the Scripts menu, or extract the 4.7 zip over the old files. The Main changes, so **restart the MiSTer** afterwards. `MiSTer.ini` and `mediacenter.ini` stay as they are.

Tested on a real MiSTer from December 22 to 25, 2026, on a Sony Trinitron CRT (SCART RGB) and HDMI together:

| Test | Result |
| --- | --- |
| Free-TV Italy (about 440 channels) and iptv-org Italy (about 410) lists | They open, groups and channels scroll, ◄► change channel |
| Tune channels | Works: the channels that play remain, without duplicates |
| Channel numbers from a USB keyboard | They work |
| H.264 channels 720p and 1080p at 25 and 30 fps (Boing, Food Network) | Accelerator on; Boing 0.3% and Food Network 0.6% of pictures not shown |
| 720p channels at 50 fps (Canale 5, Italia 1) | Canale 5: 24.9 steady pictures per second, none late (before 16.5) |
| Mediaset channels with (G) | They close now and then: the server replies "HTTP 451" (geo-block), not caused by MMC |

## What's new in version 4.6.3

Version 4.6.3 adds the **menu in Japanese and Simplified Chinese**, the **flag of the language** on the Settings page, an entry to **open MMC from the MiSTer core list** and a **new picture**. The `MiSTer_MediaCenter` Main and the `mediacenter` player change; the menu core `menu_mediacenter.rbf` is the same as in 4.6.2.

- **Menu in Japanese and Simplified Chinese:** besides Italian, English, Spanish, French and German. Choose it on the **Settings** page, **Menu language** row (日本語, 简体中文), or with a line in `mediacenter.ini`: `MC_LANG=ja` or `MC_LANG=zh`. It applies to the lists, the controls during DVD, Video CD, Super Video CD, DivX/Xvid, MKV and MP4 video, Jellyfin, CRT Adjust and Settings.
  - The characters come from the free Noto Sans CJK font, drawn in advance for every size the menus use, so they read well both on the 15 kHz CRT and on the LCD TV over HDMI.
  - In the Japanese and Chinese menus the rows are a little taller, to make room for the characters.
  - The audio screen stays in English, and file names stay as they are written on the disc.
- **Language flag:** on the Settings page, the flag of the menu language sits beside its name (Italy, United Kingdom, Spain, France, Germany, Japan, China), drawn as pixel art with solid colours and a light frame, easy to see on the CRT too.
- **MMC from the core list:** the file `Mister_Media_Center.mgl` goes in `/media/fat/_Utility`. In the MiSTer menu it appears in the **Utility** folder of the core list: choosing it opens MMC like the script from Scripts, with its picture and the file list.
  - The MMC Main opens it, so it works from the MiSTer menu (with `main=MiSTer_MediaCenter` in the `[menu]` section).
  - If you choose it while a core runs with another Main (the official one or the Physical Disc one), the MiSTer shows "No rbf found!": go back to the menu first.
  - If a disc or MMC itself is already running, it does not open a second one.
- **New picture** with the words Ver. 4.6.3 H264 Jellyfin Client 1080 P. It shows only when you open MMC from the script or from the MGL file. When MMC starts by itself for a DVD, a Video CD, a data CD or DVD or another disc, the picture is not shown: the video or the file list opens straight away.

**Updating from 4.6.2:** start **Update_Mister_Media_Center** from the Scripts menu, or extract the 4.6.3 zip over the old files. The Main changes, so then **restart the MiSTer**. `MiSTer.ini` and `mediacenter.ini` stay as they are.

Tested on a real MiSTer from 23 to 24 November 2026, on a Sony Trinitron CRT (SCART RGB) and HDMI together:

| Test | Result |
| --- | --- |
| Japanese and Chinese menus, also from the Settings page | Read very well on the CRT and on the LCD TV |
| Flag beside Menu language | Working |
| MMC from the MGL file in the MiSTer menu | Opens as from the script |
| MGL chosen inside a normal core and inside an A0CD core (other Main) | "No rbf found!", as expected |
| Disc at power-on: video DVD, data DVD with DivX, XviD and MKV | Start by themselves as before |
| One Piece 1080p with jumps | Accelerator always on, 0 pictures lost by the FPGA |

## What's new in version 4.6.2

Version 4.6.2 fixes two problems: **the 1080p accelerator turned off after some jumps** in the video and **files larger than 2 GB did not appear in the lists**. The menu core `menu_mediacenter.rbf` and the `mediacenter` player change. The Main is built from the same sources as in 4.6.1.

- **Accelerator stays on after jumps:** with PgDn/PgUp (fast forward and rewind) and with left/right, after some jumps the FPGA could still receive commands from the previous position. It answered "unexpected command" and the player turned the accelerator off until the end of the file, so 1080p became jerky. The problem was also in 4.6.1.
  - Now after every jump the core empties the whole queue of old commands before starting again (mc_acc holds the engine for 1024 cycles instead of 32).
  - The new core uses fitter **seed 16**, the only one that meets all timing at 100 °C and -40 °C, in the slow and fast models of the chip, for both setup and hold (smallest margin +0.094 ns). The seed check now looks at all these cases, not just one.
- **Files over 2 GB in the lists:** MKV or MP4 films larger than 2 GB did not appear, not even in a plain folder. Now they are listed and open like the others, also beyond 4 GB. The same fix applies to DVD `.iso` images.
- **New picture** with the words Ver. 4.6.2 H264 Jellyfin Client 1080 P, shown only when the script is opened from Scripts.

**Updating from 4.6.1:** start **Update_Mister_Media_Center** from the Scripts menu, or extract the 4.6.2 zip over the old files. The menu core changes, so then **restart the MiSTer**. `MiSTer.ini` and `mediacenter.ini` stay as they are.

Tested on a real MiSTer on 21 and 22 November 2026, in two rounds (the second after switching the MiSTer fully off), on a Sony Trinitron CRT (SCART RGB) and HDMI at the same time:

| Test | Result |
| --- | --- |
| One Piece 1080p, 567 s with about 38 jumps | Accelerator always on, 0 pictures lost by the FPGA, 1.8% not shown (all around the jumps) |
| One Piece 720p after power-off, about 24 jumps | Accelerator always on, 0 lost, 2.7% not shown (around the jumps) |
| HTC (heavy scenes) without jumps | 0% not shown, 300 of 300 pictures every 10 seconds |
| Single file over 4 GB (5 h 34 min), over an hour with jumps up to 5 h 23 min | Listed; accelerator always on, 116,241 pictures, 0 lost, 0.4% not shown |
| Original DVD (menus, chapters, jumps, audio switch) | Works as before |

## What's new in version 4.6.1

Version 4.6.1 adds **Spanish, French and German menus**, makes the **audio screen** text easier to read on a CRT and puts the **script that installs or updates MMC** in the zip. Only the `mediacenter` player and the scripts change: the Main and the menu core are built from the same sources as in 4.6.

- **Spanish, French and German menus:** in addition to Italian and English. Choose it on the **Settings** page, **Menu language** row (Italiano, English, Español, Français, Deutsch), or with a line in `mediacenter.ini`: `MC_LANG=es`, `MC_LANG=fr` or `MC_LANG=de`. They cover everything English covers: lists, controls during DVD, Video CD, Super Video CD, DivX/Xvid, MKV and MP4 playback, audio screen, Jellyfin, CRT Adjust and Settings.
  - The small menu font now has **accented letters** (à, é, ñ, ç, ü, ß…), so words read in full on a CRT too.
  - File names stay as they are written on the disc.
  - Chinese and Japanese will come later: they need thousands of characters and a bigger font.
- **Audio screen easier to read on a CRT:** the keys line at the bottom (Start Play, Select Pause, B Stop…) and the captions under the buttons (◄ L Select B R ►) are now **yellow** (FFFF00) instead of dark grey. The equalizer labels stay as before.
- **Install or update script in the zip:** `Update_Mister_Media_Center.sh` goes in `/media/fat/Scripts` next to `Mister_Media_Center.sh`. From the **Scripts** menu it downloads the latest release from GitHub: on a MiSTer without MMC it installs everything, if MMC is already there it replaces only the files that changed. How to use it is explained in [Installing or updating with the script](#installing-or-updating-with-the-script).

**Updating from 4.6:** start **Update_Mister_Media_Center** from the Scripts menu (if you do not have it yet, see [Installing or updating with the script](#installing-or-updating-with-the-script)), or extract the 4.6.1 zip over the old files. Then restart the MiSTer. `MiSTer.ini` and `mediacenter.ini` stay as they are.

Tested on a real MiSTer on 14 and 15 November 2026, on a Sony Trinitron CRT (SCART RGB) and HDMI at the same time:

| Test | Result |
| --- | --- |
| Spanish, French and German menus, also from the Settings page | Working |
| Accented letters in the menus | Working |
| Audio screen with yellow keys line and button captions | Working |
| Update with the script: Main in use and player replaced, second run "You already have version v4.6" | Working |
| Script reminder when `MiSTer.ini` does not start the MMC Main yet | Working |

## What's new in version 4.6

Version 4.6 adds an **English menu**, the **Settings** page, an **audio delay you can adjust during the film** and **text subtitles** for files. Only the `mediacenter` player changes: the Main and the menu core are the same as in 4.5.

- **English menu:** with `MC_LANG=en` in `mediacenter.ini`, or from the Settings page, MMC's text is in English: lists, controls during the video, audio screen, Jellyfin and CRT Adjust. Without this line everything stays in Italian as before.
- **Settings page:** the **Settings** entry in the list of sources, before CRT Adjust, lets you choose without editing the file by hand:
  - **Menu language:** Italian or English (from 4.6.1 also Spanish, French and German). It applies at once after saving.
  - **Audio language** and **Subtitles:** the preferred language for DVDs and files (Italian, English, French, German, Spanish, Japanese). Subtitles can also be turned off.
  - **Audio delay:** from -1000 to +1000 ms, in 10 ms steps. A positive value moves the sound later.
  - **Interlaced:** Yes (best for CRT) or No. This is the `MC_FIELDS` setting.
  - A link to **CRT Adjust** for size and position.
  - **A** saves, **B** cancels. Only the changed lines are written to `mediacenter.ini`; the others stay as they are. Audio language, subtitles, delay and interlaced apply from the next video.
- **Start box during the film:** **Start** opens a box with three rows. **▲▼** choose the row and **◄►** change the value.
  - **Format:** as before (Auto, 4:3, 16:9, Cinema 1.85:1, Anamorphic 2.35:1, Full, Pan & scan).
  - **Audio delay:** in 10 ms steps. While you change it the film pauses, so the sound does not jump. **A** (Apply) confirms it, lines the sound up again and saves it to `mediacenter.ini`. If you close without A, the delay stays as it was.
  - **Interlaced:** Yes or No, at once. This is saved too.
- **Text subtitles for files:**
  - **External files** `.srt`, `.ass`, `.ssa` and `.vtt` next to the video, with the same name: `film.srt`, or with the language in the name, such as `film.ita.srt` or `film.en.srt`. `.srt` files saved on Windows with accented letters are read correctly.
  - **Tracks inside files:** SRT, ASS/SSA and WebVTT in **MKV**, text subtitles (mov_text) in **MP4**.
  - The **A** button goes from off to track 1, track 2 and so on. The controls bar shows the track, for example "Sott. 1/2 ita" (with the English menu: "Subs 1/2 ita").
  - If you have not chosen a language in Settings, an external file turns on by itself. With a language chosen, the track in that language starts.
  - Subtitles are drawn over the video, so they also work with the 1080p accelerator and on the CRT. They hide while the on-screen controls are shown.
  - Picture subtitles (Blu-ray PGS, VobSub, DVB) in files are not supported yet. DVD subtitles work as before.
- **New picture** with the words Ver. 4.6 H264 Jellyfin Client 1080 P, shown only when the script is opened from Scripts.

**Updating from 4.5:** extract the 4.6 zip over the old files. Replacing `/media/fat/linux/mediacenter` would be enough, because the Main and the core are the same as in 4.5. `MiSTer.ini` and `mediacenter.ini` stay as they are.

Tested on a real MiSTer on 14 November 2026, on a Sony Trinitron CRT (SCART RGB) and HDMI together:

| Test | Result |
| --- | --- |
| English menu with `MC_LANG=en` | Working |
| Settings page | Working |
| Start box with format, audio delay and interlaced | Working |
| External `.srt` subtitles | Working |
| Subtitles inside MKV (SRT, ASS) and MP4 | Working |
| Audio delay from the Start box during a DVD | Working |
| 4.6 picture when the script opens, Build 225 | Working |

## What's new in version 4.5

Version 4.5 adds the **Jellyfin** connection, a new audio screen, audio CDs inside MMC and more audio formats, and brings the Main up to date with the official MiSTer Main. The menu core is the same as in 4.0.

- **Jellyfin client:** MMC connects to a [Jellyfin](https://jellyfin.org) server on your home network, for example on a Mac or PC, and shows movies, series and music, with **Continue watching**. The code is written for MMC from Jellyfin's public API.
  - MMC finds the server on the network by itself, or you write its address in `mediacenter.ini` (`MC_JELLYFIN=`). The first sign-in uses a **Quick Connect** code or a user name and password.
  - Files MMC can read arrive as they are: an H.264 1080p file uses the FPGA accelerator just like a file on the SD card.
  - The others (HEVC, AV1, VP9, 10-bit, 4K…) are converted to H.264 by the server. For video at 24/25 frames per second MMC asks for **1080p at 8 Mbit/s**, for faster video **720p at 6 Mbit/s**, and video above 30 fps is brought down to 30 by the server. These are values the accelerator handles with room to spare.
  - MMC resumes where you stopped, even if you stopped in Jellyfin on the computer. Resuming starts from the previous key picture, without stutter.
  - Music plays in the audio screen, with album and track names.
  - To install and set up the server, follow the [official Jellyfin documentation](https://jellyfin.org/docs/general/installation/) and the [Quick Connect](https://jellyfin.org/docs/general/server/quick-connect/) page. The MMC details are in the [Jellyfin](#jellyfin) section.
- **New audio screen:** stereo waves (blue the left channel, red the right), the time, the controls and a **6-band equalizer** (60, 170, 470, 1.3k, 3.6k and 10k Hz) with **volume** from 0 to -5 dB.
  - **Y** opens the equalizer, and the settings are saved in `/media/fat/linux/mediacenter_eq.cfg`.
  - **A** turns on the screen saver and **B** stops the sound at once.
  - The screen is 640 dots wide so it fits inside the CRT. `MC_AUDIO_W=720` in `mediacenter.ini` brings back the full width, `MC_AUDIO_SIMPLE=1` the old screen.
- **Audio CDs inside MMC:** the CD in the drive and audio `.bin`/`.cue` images play in the audio screen, with names from **CD-Text** and tracks one after the other without gaps. When `AUDIOCD=` is not in `MiSTer.ini`, the Main opens audio CDs with MMC.
- **More audio formats:** **Opus** files and tracker modules (**MOD, XM, S3M, IT**, MED, MTM, 669, OKT, STM…) through [libxmp](https://github.com/libxmp/libxmp) 4.6.3 (MIT licence).
- **Main up to date with the official Main of 11 November 2026** ([Main_MiSTer](https://github.com/MiSTer-devel/Main_MiSTer)): it brings the new controller mapping (**joymap v4**), force feedback requested by cores, and the Minimig/CD32, Atari ST, Apple IIgs and other core updates released after 16 October. The MMC parts (disc detection, colour conversion, CRT) stay as before.
- **The script is now called `Mister_Media_Center.sh`** (before: `mediacenter.sh`): it does the same things, only the name changes. The name has no spaces because the MiSTer Main does not start scripts with spaces in their name.
- **New picture** with the words Ver. 4.5 H264 Jellyfin Client 1080 P, shown for 3 seconds only when the script is opened from Scripts. When a DVD, a Video CD or an audio CD starts, it goes straight to the disc, as in earlier versions.

**Updating from 4.0:** extract the 4.5 zip over the old files and delete the old script `/media/fat/Scripts/mediacenter.sh`, otherwise Scripts shows two entries. Then restart the MiSTer. `MiSTer.ini` and `mediacenter.ini` stay as they are.

Tested on a real MiSTer on 11 and 12 November 2026, on a Sony Trinitron CRT (SCART RGB) and HDMI together, with the official Jellyfin server on a Mac mini M2 Pro:

| Test | Result |
| --- | --- |
| Controllers with the new mapping (joymap v4), in the menu and in MMC | Working |
| Original DVD, audio CD, data DVD, 15 kHz CRT | Working as in 4.0 |
| Audio CD, Opus files, tracker modules, audio screen with equalizer and volume | Working |
| Jellyfin: Inuyasha H.264 1440x810 MKV, original file with the accelerator | 1410 s, 0.0% of pictures not shown, none lost by the FPGA |
| Jellyfin: Tears of Steel H.264 1728x720, original file | 734 s with 0.0% of pictures not shown |
| Jellyfin: HEVC video at 30 fps converted by the server to 720p | 0.8% of pictures not shown |
| Jellyfin: HEVC video at 59.94 fps converted to 720p at 30 fps | 0.3% of pictures not shown |
| Jellyfin: resume where you left off | 48 pictures ready in 0.24 s, none skipped, clean sound |
| Jellyfin: FLAC and MP3 music | Original files in the audio screen, no problems |

## What's new in version 4.0

4.0 also moves the reading of **CABAC**, the heaviest part of H.264 decoding, into the FPGA: up to 3.6 the ARM did it, then sent the core about 1 MB of commands for every picture. Now the ARM sends the core only the compressed bytes of the video and has almost nothing left to do.

- **The CABAC reader in the FPGA:** a new block of the core (`acc_parse`, with the arithmetic decoder `cab_dec`) reads the CABAC slices bit by bit, works out the macroblock types, motion vectors, intra predictions and coefficients, and hands the engine the same commands the ARM used to write. The ARM spends 0.3-0.4 ms per picture instead of 1.7-26.7 ms, and writes 10-20 KB per picture to memory instead of 0.5-1.3 MB.
- **Three separate clocks:** the engine runs at 100 MHz, the CABAC reader at 85.7 MHz and the rest of the core at 108 MHz, with queues between the zones. This way every part meets timing even with the chip 94% full.
- **More headroom in heavy scenes:** HTC.mp4 (1080p at 30 fps), the file closest to the limit with 3.6, goes from 6 late pictures to 1 and the ARM from 26.7 to 0.4 ms per picture. The FPGA's memory wait drops on every file tested.
- **The same pictures as 3.6:** the pictures made with CABAC in the FPGA were compared in simulation with those of 3.6 on 11 test videos: identical byte for byte.
- **Always a way back:** CAVLC H.264 video uses the accelerator as in 3.6. If the CABAC reader finds a damaged slice, CABAC goes back to the ARM until the next IDR picture. `MC_NOCABAC=1` in `mediacenter.ini` has the ARM read CABAC as in 3.6 (for comparisons only).
- **New picture** reading Ver. 4.0 H264 1080P with the build number, shown for 3 seconds when the mediacenter script is started from Scripts.

The 4.0 menu core uses 94% of the FPGA's logic (39,305 ALMs), 43% of the internal memory blocks and 74% of the multipliers. It meets all timing at 100 °C and -40 °C, in the slow and fast models of the chip (fitter seed 12, smallest margin +0.014 ns on the HDMI output). The player and the core must be updated together: with an older core the player leaves CABAC to the ARM.

Tested on a real MiSTer on 9 November 2026, on a Sony Trinitron CRT (SCART RGB, 480i) and HDMI together. Every test from the menu, with the sound always clean and no picture lost by the FPGA:

| Test | 3.6 | 4.0 |
| --- | --- | --- |
| One Piece Episode 940, H.264 1920x1080 | 0.0%, ARM 12.3 ms per picture | **0.1%**, none late, ARM **0.3 ms** |
| HTC.mp4, H.264 1920x1080 at 29.97 fps, whole file | 0.2%, 6 late, ARM 26.7 ms (at the limit) | **0.1%**, 1 late, ARM **0.4 ms** |
| Tears of Steel, H.264 1728x720 2.40:1 | 0.0%, ARM 3.8 ms | **0.1%**, 3 late in the first seconds, ARM **0.3 ms** |
| One Piece Episode 938, H.264 1280x720 | 0.1%, ARM 1.7 ms | **0.1%**, none late, ARM **0.3 ms** |
| Inuyasha, H.264 1440x810, MKV from DVD-R | 0.0%, ARM 5.6 ms | **0.0%**, none late, ARM **0.4 ms** |
| Sega intro, lossless H.264 (done by the ARM) | logo visible | logo visible, none late |
| DivX 576x432, original DVD with menus, audio tracks and subtitles, Video CD | work | work as before |

## What's new in version 3.6

3.6 brings the H.264 accelerator in the FPGA to **720p** and **810p** video and to cinema-format films such as **Tears of Steel (1728x720)**, and makes it faster on 1080p.

- **Accelerator for 720p, 810p and other widths too:** up to 3.5 the FPGA only rebuilt video 1920 pixels wide. Now it takes all 8-bit, 4:2:0, progressive H.264 video from 1024x400 to 2048x1088. The menu core then copies the picture into the frame buffer at the size of the screen, taking the same pixels and lines the ARM used to take. Tears of Steel goes from 29.6% of pictures not shown to 0.0%, and the ARM from about 41 ms to 3.8 ms per picture. With an older menu core the player turns the accelerator off by itself for these sizes.
- **1440x810 video with the accelerator:** for example Inuyasha's MKVs. The core narrows the picture to 960x405 with the same 3:2 narrowing as 1080p; the ARM spends about 6 ms per picture instead of 17.
- **Faster FPGA on 1080p:** the engine reads the reference windows of the next macroblock while it calculates the current one, reads small neighbouring blocks with the same vector through a single window, and the deblocking filter writes two words at a time to memory. HTC.mp4 goes from 23.5 to 20.3 ms of FPGA work per picture (-14%): more headroom for heavy scenes.
- **Safer start:** with the accelerator the player prepares 48 pictures before starting (before, 24) and always keeps 10 FPGA places free; HTC.mp4 no longer has late pictures at the start (before, 6). Without the accelerator it prepares 24 (before, 12) and waits for them after a seek too: a 720p with two seeks goes from 5 late pictures to none.
- **Films wider than 16:9 without the accelerator too:** when the ARM decodes the video, a 2.40:1 film narrowed to its window stays in YUV (the FPGA converts the colours) and the narrowing uses the processor's NEON instructions: drawing a picture goes from 14.3 to 7.8 ms.
- **New picture** reading Ver. 3.6, shown for 3 seconds only when the mediacenter script is started from Scripts (not when a DVD, Video CD or Super Video CD starts).

The 3.6 menu core uses 78% of the FPGA's logic, 37% of the internal memory blocks and 85% of the multipliers, and meets timing at 108 MHz at 100 °C and -40 °C (fitter seed 9, margin +0.066 ns). The player and the core must be updated together.

Tested on a real MiSTer on 29–31 October 2026, on a Sony Trinitron CRT (SCART RGB, 480i) and HDMI together. Every test from the menu, with the sound always clean:

| Test | Before | 3.6 |
| --- | --- | --- |
| Tears of Steel, H.264 1728x720 2.40:1, the first 241 s, with the heaviest scenes, from USB | 29.6% of pictures not shown, ARM about 41 ms per picture (at the limit) | **0.0%**, none late, none lost by the FPGA, ARM 3.8 ms |
| One Piece Episode 938, H.264 1280x720, 156 s | 0.3% (3.5, no accelerator) | **0.1%** (in the first seconds), none late, none lost by the FPGA, ARM 1.7 ms |
| Inuyasha, H.264 1440x810, 627 s, from the DVD | 0.2%, 10 late, ARM 16.9 ms (3.5) | **0.0%**, 2 late (two disc read pauses), none lost by the FPGA, ARM 5.6 ms |
| One Piece Episode 940, H.264 1920x1080, 788 s | 0.3% (3.5) | **0.0%**, none late, none lost by the FPGA |
| HTC.mp4, 1080p 29.97: FPGA work per picture | 23.5 ms (3.5) | **20.3 ms** (-14%), 0.1% of pictures not shown |
| HTC.mp4, start | 6 late pictures in the first seconds | **none** |
| 720p video decoded by the ARM (VisionQuest, before the 720p accelerator) with two seeks | 0.5%, 5 late | **0.2%**, none late |

The pictures the core draws with the accelerator were first compared in simulation with FFmpeg's and the player's: identical pixel for pixel (16 resizing cases; Tears of Steel: 210 pictures in the model and 6 in the Verilog engine).

## What's new in version 3.5

3.5 completes 3.0's accelerator: the 1080p picture is cleaner, 1080p video at 30 pictures per second plays smoothly and the menu over the video no longer slows it down.

- **Deblocking filter in the FPGA:** the menu core now also runs the filter H.264 uses to hide the edges of the blocks, and works out by itself how much to filter each edge: it costs the ARM nothing. The purple, green and yellow dots seen in fast scenes with snow are gone. `MC_NODEBLOCK=1` in `mediacenter.ini` turns it off (for comparisons only).
- **Smooth 1080p at 30 pictures per second:** HTC.mp4 (1080p 29.97, 4.5 Mbit/s) goes from 12.4% of pictures not shown in 3.0 to 0.1%. The player reuses the screen pages sooner, writes the commands straight into the memory the FPGA reads, and keeps 24 pictures decoded ahead; at the start and after a seek it waits until they are ready (one second at most).
- **Menu over 1080p without stutter:** the player's bar, menu and text over an accelerated video are blended by the menu core while it copies the picture. Before, the ARM did it, about 5 ms per picture, and at 30 pictures per second with the menu open a few pictures were dropped. Now the ARM spends 0.3 ms.
- **Right after power-on the video waits for start-up to end:** for the first 30–40 seconds the MiSTer is still running its start-up scripts, and a 1080p started then stuttered. Now the player shows "La MiSTer sta finendo l'avvio" with the seconds gone by and starts the video by itself when start-up is over (60 seconds at most); B goes back. If the MiSTer has been on for longer the video starts at once. `MC_NOBOOTWAIT=1` removes the wait.
- **The video comes before the other programs** while it plays; at the end everything goes back as before. `MC_NOPRIO=1` removes it.
- **MiSTer Remote paused during the video:** in the first minutes after power-on it catalogues the games and took 20–30% of the CPU. The player pauses it while a video plays and starts it again at the end. `MC_NOPAUSE=1` leaves it alone.
- **Diagnostics in the log:** the video's bitrate, the decoder's peaks, the time to draw each picture, the other programs using the CPU and the controls blended by the core.
- **New picture** reading Ver. 3.5, with the build number at the bottom.

**How far 1080p goes.** With the accelerator the ARM still has to parse the H.264 stream, and its work grows with the video's bitrate. From the tests, the limits for a smooth video are about **6 Mbit/s at 30 pictures per second**, **8.5–9 Mbit/s at 25** and **9–9.5 Mbit/s at 24**: estimates worked out from the measurements, not each one tested. Beyond that the video plays but with many pictures not shown (a 1080p at 30 pictures per second and 11 Mbit/s loses about two in three; the sound stays clean). Going beyond the ARM would need the stream to be parsed in the FPGA: a goal for version 4.0.

Tested on a real MiSTer on 25–28 October 2026, on a Sony Trinitron CRT (SCART RGB, 480i) and HDMI together:

| Test | Result |
| --- | --- |
| HTC.mp4, 1080p 29.97, 4.5 Mbit/s, 147 s, with the menu opened several times | 0.1% of pictures not shown (3.0: 12.4%), no picture lost by the FPGA; menu clean on HDMI and CRT |
| HTC.mp4 right after power-on | 18 s waiting for start-up to end, then 0.3% of pictures not shown (without the wait: 6.8%) |
| One Piece Episode 940, 1080p 23.976 | 0.3% of pictures not shown, ARM 7.9 ms per picture on average |
| Snow scenes of HTC.mp4 | The coloured dots seen without the deblocking filter are gone |
| 1080p 29.97 at 6 Mbit/s | 0.3–1.4% of pictures not shown depending on the run: the limit at 30 pictures per second |
| 1080p 29.97 at 11 Mbit/s | 64.7% of pictures not shown, sound clean: beyond the limit |
| 720p H.264, One Piece Episode 938, 166 s | 0.3% of pictures not shown, as in 3.0 (no accelerator) |
| PAL DVD, Star Wars Episode III | 576i 50 Hz on the CRT, menu and film as in 3.0 |

The technical details are in the [accelerator's technical sheet](docs/TECHNICAL_SHEET_ACCELERATOR_EN.md).

## What's new in version 3.0

3.0 plays **1080p H.264** video smoothly, over HDMI and on the CRT: the MiSTer's FPGA helps the ARM decode it.

- **H.264 accelerator in the FPGA:** the menu core holds an engine that rebuilds the pictures of H.264 video. The ARM reads the file and parses the video (the part only a processor does well), then sends the FPGA the commands for each picture; the FPGA rebuilds the picture in its own memory and copies it into the frame buffer by itself. Before, the ARM needed about 44 ms per picture, more than the time available (41.7 ms at 24 pictures per second); now 5–15 ms on average are enough.
- **Smooth 1080p:** One Piece 1920x1080 at 23.976 pictures per second, in stretches without seeks, shows 240 of 240 pictures every 10 seconds, against about 14% of pictures not shown in 2.8. Horizontal and vertical pans are smooth on HDMI and CRT.
- **Also in the 4:3 format chosen with Start:** the FPGA narrows the picture to 1280 pixels (Auto and the other formats) or to 960 (4:3), and changing the format during the film does not turn the accelerator off.
- **When it is used:** only for 8-bit, 4:2:0, progressive H.264 video 1920 pixels wide. Everything else (DVD, Video CD, DivX, 720p, interlaced or 10-bit H.264, HEVC) plays as in 2.8, with the ARM decoder. If the accelerator meets a problem it goes back to the normal decoder by itself from the same point of the film, and says so in the log. `MC_NOACC=1` in `mediacenter.ini` turns it off.
- **Diagnostics in the log:** every 10 seconds a `diag acceleratore` line gives the pictures sent and drawn, the ARM and FPGA times, the memory wait and the pictures late or lost.
- **USB stick listed once:** if the system mounts the same stick on two folders (`/media/usb0` and `/media/usb1`), the source list shows it only once.
- **Video CD right on the CRT:** Video CDs from the drive are now played by the same player as Super Video CDs (FFmpeg). On the CRT the 4:3 picture fills the screen, without the black bars at the sides that appeared before, PAL discs run at 576i 50 Hz and Start opens the format box. Disc menus and chapters work as before. `MC_VCD_OLD=1` in `mediacenter.ini` brings back the old player.
- **New picture** reading Ver. 3.0 1080 P, shown for 3 seconds only when the mediacenter script is started by hand (not when a DVD, Super Video CD or Video CD starts it).

The engine does not have H.264's deblocking filter yet: as already in 2.8 for 1080p, the picture is the light-mode one. The filter is the next step.

Tested on a real MiSTer on 24 October 2026, on a Sony Trinitron CRT (SCART RGB, 480i 59.94 Hz) and HDMI together, with One Piece Episode 940 1080p H.264:

| Test | Result |
| --- | --- |
| Continuous playback, 238 s | 5724 pictures drawn by the FPGA, none lost or late; ARM 5–13 ms per picture on average |
| Long test with seeks forward and back, 449 s | 10365 pictures shown; in stretches without seeks 240 of 240 every 10 seconds; the few not shown are all right after the seeks |
| Format change with Start (Auto, 16:9, 4:3 and back) | Smooth in every format, the accelerator stays on; over 265 s with seeks and changes 2.6% of pictures not shown (around the seeks) |
| Heavy scenes (pans, explosions) | FPGA working about 30 ms per picture of 41.7, no picture late |
| DVD and DivX after the update | As in 2.8 (the accelerator does not start) |
| USB stick mounted twice | Listed once |
| PAL Video CD from the drive on the CRT | Full-screen 4:3 picture without side bars, format box with Start working |

On the first playback after power-on the first seconds may stutter a little (the file is read from the SD card for the first time); from the second time on they do not.

## What's new in version 2.8

2.8 gives every film its right shape on the CRT and lets you change it while watching.

- **The right shape for every film on the CRT:** the menu core puts the black bars at the picture's real aspect (4:3, 16:9, 1.85:1, 2.35:1 and others), no longer only at 16:9. Pictures narrower than 4:3 get bars at the sides.
- **Formato and Pan & scan in CRT Adjust:** two new entries. **Formato** (format): Auto (what the disc or file declares), Pieno (stretched, no bars), 4:3, 16:9, Anamorfico 2.35:1, Cinema 1.85:1; it applies to HDMI too. **Pan & scan** (CRT only): the picture fills the height and the sides are cut. Both are saved in `mediacenter.ini` (`MC_CRT_ASPECT`, `MC_CRT_PANSCAN`).
- **Format box during the film:** press **Start** while the film plays and the Formato box appears. ◄ ► (or ▲ ▼) change the format and the picture changes at once, on CRT and HDMI; **A**, **Start** or **B** close it, and it closes by itself after 6 seconds. The choice stays saved. The entries are Auto, 4:3, 16:9, Cinema 1.85:1, Anamorfico 2.35:1, Pieno and Pan & scan.
- **Lists 720 pixels wide:** the lists and CRT Adjust now use a 720x576 (PAL) or 720x480 (NTSC) picture, the right resolution for the CRT. The text stays centred, in the same 640 pixels as before, so the CRT adjustments do not change.
- **Fixed: coloured band at the top of the CRT.** When the Main answered late, for example right after a change of 15 kHz mode, the player switched to its fallback drawing for the whole session and a cyan or yellow band could stay above the film. Now it tries again at the next video, waits longer after a mode change and always paints black outside the film.
- **1080p:** while the player plays, the Main rests and leaves both ARM cores to the decoder; for 1920x1080 videos the menu core copies the picture into the frame buffer by itself (zero-copy, `MC_NOZC=1` turns it off). In 2.8 1080p was still not recommended (about 14% of the pictures not shown): 3.0 makes it smooth with the H.264 accelerator in the FPGA.

Tested on a real MiSTer on 23 and 24 October 2026, on a Sony Trinitron CRT (SCART RGB) and HDMI together: geometry test DVD with round circles in 4:3 and 16:9; correct black bars even after 15 kHz mode changes; format box during the film and lists at 720x480; One Piece 1080p with about 14% of the pictures not shown.

## What's new in version 2.7

2.7 brings the CRT output to the standard of a real DVD player.

- **720-pixel CRT output, like a DVD player:** the 15 kHz output now runs at 13.5 MHz with 720 pixels per line, the DVD standard (ITU-R BT.601). A DVD reaches the CRT pixel for pixel, without being narrowed; other widths are fitted with a horizontal filter that blends neighbouring pixels. The lists stay 640 pixels wide, centred, with whole text.
- **Player controls inside the red border:** the controls line, the status bar and on-screen questions stay inside the area marked by the red border of CRT Adjust; if the controls line does not fit it goes on two lines. The video stays a full 720 pixels.
- **Auto 15 kHz mode from the video's frame rate:** in Auto the player picks the standard from the video's speed: 25 or 50 pictures per second go out at 576i 50 Hz (PAL), 23.976, 29.97 or 59.94 at 480i 60 Hz (NTSC). Videos always go out interlaced, with all their lines. Fixed modes chosen in CRT Adjust work as before.
- **DVDs in YUV:** the FPGA now converts the colours of DVDs too, as for files. Subtitles and menu buttons are drawn directly in YUV. The ARM works less: about 4–6 ms per picture. `MC_NOYUV=1` goes back to RGB drawing.
- **720p videos at full resolution:** 1280x720 H.264 videos now use all 720 lines (before, 360 enlarged by the scaler). Text is sharper on HDMI and on the CRT, and the video stays smooth. Only videos above 720 lines (1080p) still use half of the lines.
- **DVD after a 720p video:** a DVD played after a 720p video, without restarting the script, started at half resolution (720x288). Now it always starts at 720x576 (PAL) or 720x480 (NTSC).
- **MMC picture at start:** when you open the **mediacenter** script the MMC picture shows for 3 seconds (a key skips it; `MC_SPLASH=0` in `mediacenter.ini` turns it off). With a disc inserted the player starts straight away.
- **`MC_FIELDS=1` recommended with a CRT:** see [Player settings](#4-player-settings-optional).

Tested on a real MiSTer on 19 and 20 October 2026, on a Sony Trinitron CRT (SCART RGB) and HDMI together: Star Wars Episode III and Shrek 2 PAL with menus and controls inside the red border; Star Wars in YUV with 4454 pictures and none dropped; 720p H.264 MP4 at 23.976 fps at a full 1280x720, 9528 pictures and only one not shown (0.1%), with perfect text on the CRT at 480i; a DVD after the 720p back at 720x576.

## What's new in version 2.6

- **Videos wider than the screen much smoother:** a 1440x810 H.264 MKV lost 63.8% of its pictures, now 1.4%. The player narrows the picture while copying it, without converting the colours: the FPGA does the conversion, as for 720p videos.
- **Back from a PSX game (or another console) with the Physical Disc Main:** if the menu was left to the Physical Disc Main, the **mediacenter** script notices and puts the MMC Main back in its place. How it works in [After a game with the Physical Disc Main](#after-a-game-with-the-physical-disc-main).
- **DVD adverts and trailers without picture:** on some DVDs (for example Shrek 2), after choosing the language you heard the trailers' sound and saw their subtitles, but the picture stayed on the menu. After a part of the disc with sound only, the player dropped every picture as "too far ahead". Now it shows them in time with the sound. The same fix makes menu animations restart properly from the second loop on.
- **Picture diagnosis:** for 30 seconds after every jump or change of part of the disc, the log writes every second how many pictures arrive, how many are shown and how many are dropped, and why.
- The package also holds `MMC_MiSTer_ini.txt`, with the lines to copy into `MiSTer.ini`.

Tested on a real MiSTer on 18 October 2026: 1440x810 MKV smooth (3763 pictures, 44 not shown); Shrek 2 PAL on a CRT with the adverts visible (1775 pictures, 2 dropped); Star Wars Episode III with menus, chapters and audio changes as in 2.5; a PSX game and then the mediacenter script with the MMC core back on the CRT.

## What's new in version 2.5

Version 2.5 is mostly about CRT TVs and DVDs.

- **CRT Adjust:** a new screen, the last entry of the **mediacenter** script, fits the picture to your CRT without opening the TV. It sets **Width**, **Horizontal position**, **Height**, **Vertical position**, **15 kHz mode** and **Flicker filter**, and shows the resolution **measured** on the output. Details in [CRT Adjust](#crt-adjust-geometry). This feature was made possible by the work of Umberto Parisi of [Beceri Videoludici](https://youtube.com/@rmonic79_ibecerivideoludici) (see [Thanks](#thanks)).
- **True interlaced DVDs on the CRT:** the menu core changes picture only at the start of a field. PAL DVDs at 576i 50 Hz and NTSC ones at 480i 60 Hz play smoothly, with no jumping lines and no torn pictures.
- **Lists drawn for the CRT:** the file list and CRT Adjust are drawn 640 pixels wide with the lines of the CRT mode, with bold titles and entries. Text stays whole and readable at 15 kHz too.
- **Flicker filter** in the FPGA core: thin white text no longer flickers on the interlaced output.
- **Controls and subtitles readable on the CRT:** larger characters, controls on two rows with a line for audio and subtitles, and subtitles move above the controls while these are shown.
- **Diagnosis lines in the log** (`mediacenter: diag ...`): for every stutter they say how many pictures were dropped and why (disc read, decoding, drawing, sound). They help understand problems from your tests. `MC_DIAG=0` in `mediacenter.ini` turns them off.

Fixes:

- **CRT after a game:** back in the menu after a core, the MiSTer loaded the stock menu and the CRT showed only noise or the "modify MiSTer.ini" warning until power off. The MMC Main now always reloads its own menu core.
- **DVDs on the CRT with jumping lines and torn pictures** every 10-15 seconds: fixed in the core, which takes the new page address only once it is stable, and in the player.
- **Audio track change** from 5.1 to the 2-channel commentary: the picture stopped for about 5 seconds. The video now never waits and the new sound starts at the film's position.
- **DVD started from the mediacenter script** slower (18% of pictures dropped): the player now uses both ARM cores however it is started.
- **Small stutters during the film** (100-200 ms): the player asked libdvdnav for the DVD state while it was reading the disc, and had to wait. The state is now copied by the disc reader.
- **DVD menus:** chapter selection no longer stutters, because highlighted buttons are prepared once instead of for every picture. Menu text appears at once and complete, instead of on the second loop of the music: the player pushes the menu's last picture out of the decoder as soon as the disc signals the end of the video sequence, like set-top players.
- **Joypad keys written over the DVD menu:** the Linux console now stays hidden while the player is open.
- **Disc starting again by itself** after stop and exit: the Main ignores the disc in the drive until it is removed.

Tested on a real MiSTer on 17 and 18 October 2026, on Sony Trinitron CRTs over SCART RGB (also on a second CRT): protected PAL DVD with menus, chapter selection and three audio tracks with the commentary; 3709 film pictures with only 3 dropped; DivX and MP4.

## What's new in version 2.1

- **Working 15 kHz output for CRTs:** the player's video now reaches the CRT TV from the analog VGA output (tested with a SCART RGB cable on a Trinitron). With 2.0 the CRT only showed the menu background, because the Main never told the menu core there was a picture to show.
- **Main updated** to the official MiSTer Main of 16 October 2026: HDMI fixes (TV detection, `vsync_adjust=2`) and everything new for the other cores.
- With `vga_scaler=0` the "If you see this, then you need to modify MiSTer.ini" warning no longer appears over the player.

Fixes:

- **CRT with no picture:** with 2.0, on the VGA output without the scaler you only saw the menu's noise. The Main wrote the bit that tells the core "there is a Linux picture to show" the wrong way (a bug in the official Main, fixed on 1 October 2026). Now the core receives it and brings the video to the CRT.
- **DivX cut on the right over HDMI:** a 576x432 video was doubled to 1152 pixels, but on a 720p TV the 4:3 window is 960 pixels wide and the scaler, in this mode, cannot shrink: only the first 960 pixels were shown. Now the player prepares the picture already at the window's size.
- **Warning over the player:** the official Main shows a warning on the VGA when the Linux frame buffer is on and the scaler is off, because the stock menu cannot show it. MMC's core does show it, so with MMC the warning no longer appears.

Tested on a real MiSTer (16 October 2026): DVD and DivX over HDMI at 720p and on a CRT at 15 kHz interlaced, both with the previous official Main and with the latest official Main installed as `/media/fat/MiSTer`, the one used by the other cores.

## How it works (technical part)

The MiSTer has two halves: a dual-core 800 MHz Cortex-A9 **ARM** processor running Linux, and an **FPGA** that generates the video outputs. MMC splits the work like this: the ARM reads and decodes, the FPGA shows. Only for 1080p H.264 video, from 3.0, the FPGA also does the heaviest part of decoding.

### ARM side

**The Main (`MiSTer_MediaCenter`)** is the MiSTer Main with disc detection added:

- when you insert a disc it examines it once: DVD-Video, Video CD, Super Video CD and data DVDs with video files are opened with the player, games are started with the console's core;
- it receives the player's `fb_cmd3` commands (frame buffer format and size, page to show, CRT Adjust, 15 kHz mode) and passes them to the FPGA;
- it measures the signal actually coming out of the core and writes it to `/tmp/mediacenter_crt`;
- if it finds the stock menu loaded, for example when coming back from a game, it reloads the MMC core.

**The player (`mediacenter`)** is a single program for discs and files, using both ARM cores:

- one thread reads the disc: DVDs through libdvdnav and libdvdcss (menus, buttons, chapters, still pictures), Video CDs and Super Video CDs straight from the sectors;
- FFmpeg decodes the video (MPEG-1, MPEG-2, MPEG-4, H.264…) in a thread of its own, and the sound (AC3, DTS, MPEG, AAC…);
- the sound goes to the MiSTer's audio output, and the video follows the audio clock to stay in sync;
- with interlaced DVDs the player blends the two fields of each picture (`MC_FIELDS=1` keeps them apart: the CRT gets them whole and on HDMI the Main's scaler blends them);
- subtitles, DVD menu buttons and on-screen controls are drawn over the picture;
- every picture is copied to the frame buffer, an area of DDR memory shared with the FPGA, in YUV 4:2:2 format, without converting the colours.

The frame buffer has three pages: the ARM writes the next picture into one page while the FPGA shows another, then tells the Main which one to show (`fb_cmd3 page`). With a 720p H.264 video the ARM takes about 30 ms to decode a picture and 5.5 ms to copy it, out of the 41.7 ms available at 24 pictures per second.

### FPGA side (`menu_mediacenter.rbf` core)

It is the MiSTer menu core with two additions, which read the same frame buffer from DDR memory:

- **HDMI:** the MiSTer scaler carries the picture in YUV up to the output, converts it to RGB at the end and enlarges it to the TV's resolution (`video_mode`) with the right shape. Converting the colours in the FPGA saves the ARM about 16 ms per picture.
- **15 kHz CRT (`mc_out` module):** generates the CRT signal by itself, independent of HDMI, at 13.5 MHz with 720 pixels per line like a DVD player: 576i or 480i for video, following a PAL or NTSC DVD or the file's frame rate, or 288p or 240p when forced in CRT Adjust. It converts the colours, brings the picture to 720 pixels (DVDs pixel for pixel, other widths with a filter that blends neighbouring pixels), adds black bars to 16:9 films and applies CRT Adjust by redrawing the picture in the new rectangle without touching the sync, so the CRT never loses lock. It changes page only at the start of a field and only once the address is stable, so the picture never tears. The flicker filter averages each line with the one below.

The two outputs work together: the same picture goes to HDMI and VGA at the same time. There is a single sound stream, which reaches HDMI, the analog output and the optical output together.

- **H.264 accelerator (modules `mc_acc`, `acc_engine`, `mc_zc`, from 3.0):** for high-definition H.264 video (from 3.6, 1024x400 to 2048x1088: 720p, 810p, 1080p) FFmpeg on the ARM reads the video (CABAC, motion vectors, coefficients) but does not rebuild the pictures: for each picture it writes the engine's commands (about 1 MB) into a ring in memory. The engine in the FPGA, at 108 MHz, reads them from DDR memory and rebuilds the pictures (inverse transform, intra prediction, motion compensation with the weights of B pictures) in 64 slots of 4 MB; then the zero-copy block brings the picture to the size of the screen (it narrows 1080p to 1280 or 960 pixels and resamples the other sizes) and writes it into the frame buffer in YUV. The ARM no longer touches the pixels. With the 3.0 core the menu core uses 55% of the FPGA's logic, 17% of its internal memory and 85% of its multipliers. How it all works, for anyone who wants to change or improve it, is in the [accelerator technical sheet](docs/TECHNICAL_SHEET_ACCELERATOR_EN.md) ([Italiano](docs/SCHEDA_TECNICA_ACCELERATORE_IT.md)).
- **CABAC reader in the FPGA (modules `acc_parse`, `cab_dec`, from 4.0):** for CABAC video the ARM no longer reads the video: it writes into the ring only the compressed bytes of each slice (command A6, 10-20 KB per picture). `acc_parse` reads them at 85.7 MHz and produces the same commands the ARM used to write; the engine now runs at 100 MHz, the rest of the core at 108 MHz. The player uses the FPGA CABAC reader only when the core declares it (bit 22 of word 20); CAVLC video, a damaged slice (until the next IDR) or `MC_NOCABAC=1` send the work back to the ARM as in 3.6. The 4.0 core uses 94% of the logic, 43% of the internal memory and 74% of the multipliers.

The FPGA has no room for a complete H.264 decoder: that is why it shares the work with the ARM, which reads the video, and only for progressive 8-bit H.264 from 1024x400 to 2048x1088 (720p, 810p, 1080p). All other video is decoded by the ARM.

## What's new in version 2.0

- **Colours converted by the FPGA:** the menu core converts colours from YUV to RGB, work the ARM used to do. 720p H.264 MP4 video now plays smoothly: frames not shown drop from 10% to about 2%.
- **Audio and video in sync:** the picture waits for the sound when needed, slowing down slightly instead of stuttering. Changing audio track during a film (for example from 5.1 to a stereo commentary) is seamless.
- **Super Video CD:** discs with PBC menus, and now also `.bin` + `.cue` images copied to the SD card.
- **15 kHz VGA output for CRTs** from the menu core, alongside HDMI.
- **Living alongside the Physical Disc Main:** game discs are now handled by the Physical Disc Main inside the console cores; MMC takes care of video discs and files.
- **Settings file** `/media/fat/linux/mediacenter.ini` to adjust the player without editing scripts.
- Videos wider than the screen (for example 1440x810) are now shown whole, narrowed to the screen width.

## Living alongside MiSTer Physical Disc

MMC works together with Anime0t4ku's [MiSTer Physical Disc](https://github.com/Anime0t4ku/Main_MiSTer_Physical_Disc) Main (`MiSTer_Physical-CD`), installed separately. Each does its own part:

| Who | Where it works | What it does |
| --- | --- | --- |
| **MiSTer MediaCenter** | In the MiSTer menu | Recognizes the inserted disc. DVD-Video, Video CDs, Super Video CDs and data DVDs open with the player; games start with the `_Physical Disc Cores` core |
| **MiSTer Physical Disc** | Inside the console cores | Reads the game disc: Q subchannel, PSX LibCrypt protection, CD+G karaoke on the Mega CD, CHD images |

The MiSTer switches between the two Mains by itself, following the `main=` lines in `MiSTer.ini`.

### Setup to use them together

Both Mains go in the root of the SD card:

| File | Where from |
| --- | --- |
| `/media/fat/MiSTer_MediaCenter` | This project ([Releases](../../releases)) |
| `/media/fat/MiSTer_Physical-CD` | [MiSTer Physical Disc](https://github.com/Anime0t4ku/Main_MiSTer_Physical_Disc/releases) |

Then add these lines to `/media/fat/MiSTer.ini` (if the sections already exist, only fix the `main=` line):

```ini
; MiSTer menu: MiSTer MediaCenter recognizes discs
; and opens DVDs, Video CDs, Super Video CDs and video files
[menu]
main=MiSTer_MediaCenter
PHYSICAL_DISC_BOOT=1

; Game disc cores (_Physical Disc Cores): the Physical
; Disc Main reads the disc (PSX, Saturn, Mega CD...)
[A0CD-*]
main=MiSTer_Physical-CD
```

Restart the MiSTer. From then on:

1. MiSTer MediaCenter runs in the menu: insert a DVD or a Video CD and the player starts; insert a game and MMC starts the right core;
2. as soon as the game core starts, the MiSTer switches by itself to the Physical Disc Main, which reads the disc;
3. when you leave the game and go back to the menu, the MiSTer switches back to MiSTer MediaCenter by itself (if sometimes it does not, see [After a game with the Physical Disc Main](#after-a-game-with-the-physical-disc-main)).

Note:

- each section takes **a single** `main=` line: if there are two only the last one counts, so do not put both Mains in the same section;
- if the Physical Disc Main file on your SD card has another name, write that after `main=`;
- without the `[A0CD-*]` section games start but the disc is not read;
- `PHYSICAL_DISC_BOOT=1` is optional: it starts the disc already in the drive at power-on;
- Physical Disc Main options (for example `MEGACD_SUBCODE_LOG`) go in the `[A0CD-*]` section.

The other settings are explained in [Installation](#3-edit-mediafatmisterini).

If you insert a DVD while a game is running, go back to the MiSTer menu: MMC recognizes it there and starts it.

### After a game with the Physical Disc Main

Sometimes, when you leave a game (for example a PSX game with OSD → **Reset/Exit**), the menu stays with the Physical Disc Main instead of going back to MiSTer MediaCenter. The Physical Disc Main loads the normal MiSTer menu, without MMC's CRT part. You can tell because the HDMI TV shows the menu, while the CRT shows the notice "If you see this, then you need to modify MiSTer.ini".

Since version 2.6 the **mediacenter** script notices this by itself:

1. start **mediacenter** from **Scripts** as usual;
2. if another Main is running the menu, the script shows "Riavvio il Main di MiSTer MediaCenter" (restarting the MiSTer MediaCenter Main) for a few seconds, closes that Main and starts `MiSTer_MediaCenter`;
3. the MMC Main reloads its menu core and the CRT is back to normal;
4. **start mediacenter from Scripts again**: this second time the player starts normally, on both HDMI and the CRT.

Only this second start is needed: no MiSTer restart and no change to `MiSTer.ini`. The script does this only when the `[menu]` section of `MiSTer.ini` has `main=MiSTer_MediaCenter`. The file `/tmp/mediacenter_main.log` keeps the line `script: menu run by ...` with the Main it found.

## What it plays

| Disc or file | How it starts | Features |
| --- | --- | --- |
| DVD-Video, protected originals included (CSS) | Starts by itself when you insert the disc | Disc menus, chapters, audio tracks, subtitles, fast forward and rewind |
| Video CD 1.0, 1.1 and 2.0 | Starts by itself when you insert the disc | PBC menus, chapters, audio channel |
| Super Video CD | Starts by itself when you insert the disc | PBC menus, chapters, audio tracks, fast forward and rewind |
| Super Video CD `.bin` + `.cue` images | From **Scripts → Mister_Media_Center**, opening the `.cue` file | As the disc, with its menus |
| Data DVDs (DVD-R or DVD+R) with DivX, MP4, MP3… | The file list opens by itself when you insert the disc | As for files |
| DivX, Xvid, MP4, MKV, MPEG and VOB video | From **Scripts → Mister_Media_Center**, choosing SD, USB or network | Audio tracks, text subtitles (external `.srt`, `.ass`, `.vtt` files and tracks inside MKV and MP4), chapters (or 60-second jumps), fast forward and rewind |
| DVD `.iso` images and `VIDEO_TS` folders | From **Scripts → Mister_Media_Center** | As a DVD |
| MP1, MP2, MP3, Ogg, Opus, FLAC, WAV and AAC music; MOD, XM, S3M, IT tracker modules (and MED, MTM, 669, OKT, STM...) | From **Scripts → Mister_Media_Center** | The tracks of a folder play one after the other, like an album |
| Audio CDs (CD Extra too) and audio `.bin`/`.cue` images | Start by themselves in the `mediacenter` audio screen (or with the core set in `AUDIOCD=` or with [MiSTer Hi-Fi](https://github.com/Anime0t4ku/MiSTer_Hi-Fi)) | Tracks play with no gaps, names from CD-Text, ◄► track, L/R fast |
| Movies, series and music from a [Jellyfin](https://jellyfin.org) server (for example on a Mac or PC) | From **Scripts → Mister_Media_Center → Jellyfin** | The original file arrives as it is: FPGA accelerator, CRT, audio screen, subtitles and audio tracks as for a file on the SD card; resumes where you left off |
| Live TV channels over the internet (IPTV), from free M3U lists | From **Scripts → Mister_Media_Center → IPTV** (since 4.7) | Channel groups, ◄► previous/next channel, audio tracks, FPGA accelerator for 720p and 1080p, tuning that keeps only the channels that play well, channel numbers, favorites. See [IPTV](#iptv) |
| Videos on a website, with an http or https link | From **Scripts → Mister_Media_Center → Internet video** (since 4.8) | Paste the link on the phone and the video plays on the TV; pause and stop from the phone too, the last 30 links can be opened again with the pad. See [Internet video](#internet-video) |
| PSX, Saturn, Mega CD, PC Engine CD… games | Start by themselves, with the `_Physical Disc Cores` | Handled by the Physical Disc Main |

CD-Rs with DivX or MP3 files do not start by themselves: open them from **Scripts → Mister_Media_Center → Disco nel lettore**.

### Jellyfin

MMC connects to a [Jellyfin](https://jellyfin.org) server on the home network (the official one), installed for example on the Mac or PC that holds your movies and music. The **Jellyfin** entry is in the source list.

- **The server:** MMC finds it on the network by itself. If it does not, write its address in `mediacenter.ini`, for example `MC_JELLYFIN=http://192.168.0.10:8096`.
- **Signing in, the first time:** MMC shows a 6-digit code. In Jellyfin on the computer open **Profile → Quick Connect** and type the code. Quick Connect is turned on in **Dashboard → General**. Or write user and password in `mediacenter.ini` (`MC_JELLYFIN_USER`, `MC_JELLYFIN_PASS`). The key Jellyfin gives MMC is kept in `/media/fat/linux/mediacenter_jellyfin.cfg`: delete it to disconnect the MiSTer.
- **What is sent:** the original file, when MMC reads it (H.264 up to 1920x1080 8-bit, MPEG-2, DivX/Xvid, VC-1, with AC3, DTS, AAC, MP3, FLAC… audio). Only the formats MMC cannot read (HEVC/H.265, AV1, VP9, 10-bit H.264, 4K, TrueHD audio) are converted by the server to H.264 with AC3 audio: 1080p at 8 Mbit/s for video up to 25 frames per second, 720p at 6 Mbit/s for faster video (above 30 fps brought down to 30). Converting needs a reasonably powerful computer.
- **The server:** to install and set it up, follow the [official Jellyfin documentation](https://jellyfin.org/docs/general/installation/), with the [Mac](https://jellyfin.org/docs/general/installation/macos) page. For conversion with the computer's graphics card see [Hardware Acceleration](https://jellyfin.org/docs/general/post-install/transcoding/hardware-acceleration/).
- **Continue watching:** MMC tells Jellyfin where you stopped. Opening the title again asks whether to resume from there, and Jellyfin on the computer shows the same position.

### IPTV

MMC receives the TV channels that broadcasters stream live on the internet, from channel lists in **M3U** format. The **IPTV** entry appears in the source list as soon as there is at least one list or one favorite channel (with `MC_IPTV=0` in `mediacenter.ini` it never appears).

**Where the lists go:**

- in the `/media/fat/IPTV` folder of the SD card: every `.m3u` or `.m3u8` file is a list;
- or in `mediacenter.ini`, with files or http/https addresses separated by `;`, for example `MC_IPTV=https://example.com/list.m3u;/media/usb0/mine.m3u`. MMC downloads the list again every time you open it. A line of `mediacenter.ini` can be at most 255 characters long: two addresses like the ones below fit; for more, download the lists into the folder.

**Free lists:** there are public lists with the channels that broadcasters stream free-to-air on the internet. Two widely used collections, for Italy:

- [Free-TV/IPTV](https://github.com/Free-TV/IPTV), Italy list: `https://raw.githubusercontent.com/Free-TV/IPTV/master/playlists/playlist_italy.m3u8`
- [iptv-org](https://github.com/iptv-org/iptv), Italian channels: `https://raw.githubusercontent.com/iptv-org/iptv/master/streams/it.m3u`

There are lists for other countries too: change `italy` or `it` in the address, as the pages of the two projects explain. To put them on the SD card:

- download the file with the browser on the computer (right click on the link, "Save link as") and copy it to the `IPTV` folder of the SD card;
- or, connected to the MiSTer over ssh, download it directly:

```sh
mkdir -p /media/fat/IPTV && cd /media/fat/IPTV
curl -sSfL --cacert /etc/ssl/certs/cacert.pem -o italia_freetv.m3u8 https://raw.githubusercontent.com/Free-TV/IPTV/master/playlists/playlist_italy.m3u8
curl -sSfL --cacert /etc/ssl/certs/cacert.pem -o italia_iptvorg.m3u https://raw.githubusercontent.com/iptv-org/iptv/master/streams/it.m3u
```

- or write the addresses in `mediacenter.ini`, so the list is always the up-to-date one:

```ini
MC_IPTV=https://raw.githubusercontent.com/Free-TV/IPTV/master/playlists/playlist_italy.m3u8;https://raw.githubusercontent.com/iptv-org/iptv/master/streams/it.m3u
```

Use only lists of free, legal channels. Channels and their addresses change often: a channel that does not open today may come back tomorrow, and the list is updated by downloading it again.

**How to use it:**

- Pick the list. If the list splits the channels into two or more groups (`group-title`), after **Tune channels** come **All channels**, the groups and at the bottom **Other channels** (those without a group). With one group or none the channels appear right away: that is the case of the two lists above.
- Pick the channel with **A** or **Start**; **Y** adds it to the favorites or removes it (see below). While watching a channel ◄► go to the previous or next channel of the same list, the digits of a USB keyboard pick the channel by number, ▲▼ change the audio track, **B** returns to the list, **X** exits. On a live channel there is no pause and no fast forward or rewind.
- If a channel stops by itself, MMC reopens it up to 3 times in a row ("Reconnecting...").
- A channel with several qualities is opened in the best one up to 720 lines: that is the most the MiSTer shows well, and 1080p at 50 pictures per second is too heavy. `MC_IPTV_MAX=576` (or `480`) picks a lighter quality; `MC_IPTV_MAX=0` removes the limit.
- In the Free-TV lists, **(G)** after the name marks a channel blocked outside Italy (geo-blocked). The server of these channels sometimes refuses the video in Italy too (it replies "HTTP 451"): the channel closes now and then, and MMC can do nothing about it.
- Links to YouTube and Twitch, and rtmp, rtsp or udp channels, are skipped: the player does not read them.
- The certificates of https sites are not checked (the MiSTer has no list of authorities), as most IPTV players do.

**Channel numbers:** in tuned lists and in **Favorites** every channel has a number, 001, 002, 003…, in the order you see it. If the list has groups, every group and **All channels** count from 001. While a channel is playing (not in the list: open a channel with **A** first), type the number with 3 digits, within 5 seconds, on a USB keyboard (the numeric keypad too) or on an IR remote receiver that works as a USB keyboard: for example `0`, `1`, `2` goes to channel 012. "Channel 01-" appears over the video while you type; extra digits are ignored. If the number does not exist, "No such channel" appears. Numbers cannot be typed with the pad.

**Favorites:** in a channel list press **Y** on the channel to add it to the favorites: `*` appears before its name. Another **Y** removes it. In the channel list **Y** is only for favorites and does not open the channel: use **A** or **Start** to open it. In the list of lists and of groups **Y** opens like **A**. As long as there is at least one favorite, the **Favorites** entry comes first among the lists: it gathers the channels of all lists, numbered, and inside it **Y** removes the channel from the favorites. Favorites are saved in `/media/fat/linux/mediacenter_iptv_preferiti.m3u` (999 at most) and stay even if you delete or redo the lists. When you remove the last one, the file is deleted. A favorite is tied to the channel's address: if the updated list changes the address, the channel loses its `*` in the list and Favorites keeps the old one (remove it with **Y** and add the new one).

**Tune channels:** it is the first row of every list (not of **Favorites**). MMC tries every channel of the list, without showing it (up to 12 seconds each, 3 at a time), and looks at how its video is made. The screen shows how many channels it has tried and how many are good. At the end it writes in `/media/fat/IPTV` a new list, **`<list name> (sintonizzati).m3u`**, which appears among the lists (if you had only one list and no favorites, go back to the sources and open **IPTV** again). In the new list:

- the channels that play well remain: those up to 30 pictures per second (H.264 in 720p and 1080p with the accelerator; on the ARM, without the accelerator, up to 720x576 or progressive up to 1280x720 pixels, like 960x540), H.264 720p at 50 pictures per second with the accelerator, and radio stations;
- the channels that do not open are removed, along with HEVC (H.265) channels, 1080p at 50 pictures per second, 50 pictures per second without the accelerator, interlaced HD and the other channels too large for the ARM, which the MiSTer does not show well;
- of the channels with the same name (for example "Rai 1" and "Rai 1 HD", or "Italia 1 (720p)" and "Italia 1 (1080p)") one remains, the most compatible: first 720p up to 30 pictures per second, then 1080p up to 30, then standard definition, then 720p at 50, and last the other sizes. On a tie the first in the list wins.

Each channel downloads up to about 3 MB of video: with a large list, like the Free-TV one (about 440 channels), the traffic can go over 1 GB. **B** stops the tuning and saves: the channels not yet tried stay in the new list (here too one per name), so nothing is lost. The list is written only if at least one channel works: if you stop before that, or no channel plays, nothing is written. If you tune again, the new list replaces the previous one. With lists where almost all channels are on the same server, which often allows only one connection, MMC tries one channel at a time; `MC_IPTV_SCAN_THREADS=1`, `2` or `3` sets how many channels are tried together.

### Internet video

A video on a website plays on the TV when you paste its link **on the phone**. Any smartphone, tablet or computer with a browser will do: there is nothing to install and no Bluetooth is needed. The phone (on Wi-Fi) and the MiSTer (on Wi-Fi or by cable) must be on the same home network.

1. On the MiSTer open **Scripts → Mister_Media_Center → Internet video**. The TV shows an address, for example `http://192.168.0.47:8090`, and a QR code.
2. Scan the QR code with the phone's camera, or type the address in the browser: the MMC page opens.
3. Copy the link of the video, paste it in the page and press **Play on the TV**.

From the page you can also pause, resume and stop the video. The page and the menus are in Italian, English, Spanish, French, German, Japanese and Chinese: the page follows the language of the phone, and you can change it at the top right.

**Recent videos:** MMC remembers the last 30 links. Open them again from the phone, or on the TV with the pad: **A** opens, **Y** deletes the row, **B** goes back.

**What works:**

- direct http and https links to a video or a song (`.mp4`, `.mkv`, `.m3u8`, `.mp3`…), live streams too;
- many pages that contain a video: MMC reads the page, looks for the video and, when there are several qualities, picks the best one up to 720 lines (`MC_IPTV_MAX` changes this limit, as for IPTV);
- H.264 up to 1920x1080, best at 720p up to 30 pictures per second, with the FPGA accelerator as for files.

**What does not work:** YouTube, Twitch, protected subscription sites (Netflix and the like), pages that create the link of the video only with JavaScript, and HEVC (H.265), VP9 and AV1 videos.

**If the video stops:** MMC downloads up to 10 seconds ahead. When the site is slower than the video, **WAITING FOR NETWORK** appears and the video goes on by itself as soon as at least 3 seconds have arrived. Some sites do not allow moving inside the video: there fast forward and rewind do nothing, pause works.

**Safety:** the page works only on the home network and only while **Internet video** is open. It has no password: whoever is connected to your network can use it. The links stay on the SD card in `/media/fat/linux/mediacenter_internet.m3u`; delete the file to empty the list. `MC_WEB=0` in `mediacenter.ini` removes the entry.

## Formats and recommended resolutions

MMC is made for standard-definition video. These are the recommended maximum resolutions:

| Format | Recommended maximum resolution | Result |
| --- | --- | --- |
| DVD-Video (MPEG-2) | 720x576 (PAL), 720x480 (NTSC) | Perfect |
| Video CD (MPEG-1) | 352x288 (PAL), 352x240 (NTSC) | Perfect |
| Super Video CD (MPEG-2) | 480x576 (PAL), 480x480 (NTSC) | Perfect |
| DivX, Xvid (MPEG-4) | 720x576 | Smooth |
| MP4, MKV in 8-bit H.264 | 1280x720 | Smooth |
| MP4, MKV in progressive 8-bit H.264 | 1920x1080 (up to 2048x1088), with the accelerator in the FPGA: from 3.6 also 720p, 810p and films such as 1728x720 | Smooth |
| Music | Any | Perfect |

**Video above 720p that is not progressive 8-bit H.264 (up to 2048x1088), 10-bit H.264 (Hi10p) and HEVC/H.265 are not recommended.** They play, with smooth audio, but the MiSTer cannot show every frame and the picture stutters. Measured on a real MiSTer:

| Video | Frames not shown |
| --- | --- |
| DVD (MPEG-2 720x576) | less than 1% |
| 8-bit H.264 1280x720 | 0.1% with the 3.6 accelerator (One Piece Episode 938); without it, 0.1% at full resolution in 2.7 (1.4–2.5% in earlier versions, 10% before the FPGA converted the colours) |
| 8-bit H.264 1728x720 (2.40:1) | 0.0% with the 3.6 accelerator (Tears of Steel; 29.6% before) |
| 8-bit H.264 1440x810 | 0.0% with the 3.6 accelerator (about 1.4% without it, was about 65% up to 2.5) |
| 8-bit H.264 1920x1080 | 0% in stretches without seeks with the 3.0 accelerator (about 14% in 2.8, One Piece) |
| 10-bit H.264 (Hi10p) 1280x720 | about 78% (measured with version 1.0) |

With a 720p H.264 video the ARM needs about 30 ms to decode a picture, out of 41.7 ms available at 24 pictures per second. That is why the colour conversion, which took another 16 ms, moved to the FPGA: the ARM now copies the picture in 5.5 ms.

The limit is in the hardware, on both sides:

- **ARM:** all decoding runs on the DE10-Nano's 800 MHz ARM Cortex-A9, which has no hardware video decoder. It is enough for DVDs and DivX, not for high-definition H.264.
- **FPGA:** there is no room for a complete H.264 decoder, and no free one suited to the MiSTer exists. From 3.0 it rebuilds the pictures of 1080p H.264 video while the ARM reads the video; otherwise it handles the video output (colour conversion, scaling for HDMI and the 15 kHz signal).

On a CRT, high definition brings nothing anyway: the picture is brought back to 480 or 576 lines.

To watch an HD video, convert it to DVD resolution, for example with HandBrake: H.264 encoder, High profile, 8-bit, or Xvid. Avoid 10-bit H.264 (Hi10p) and HEVC/H.265.

## Video output: HDMI and 15 kHz CRT

- **HDMI (LCD TV):** the FPGA scaler enlarges the video to the resolution set with `video_mode` in `MiSTer.ini`, with the right shape (4:3, 16:9, 2.35:1 with black bars).
- **15 kHz VGA (CRT TV):** the `menu_mediacenter.rbf` core sends the video to the CRT as its original signal. The player's lists come out at 480i (576i with `menu_pal=1` in `MiSTer.ini`); a DVD comes out interlaced at 576i (PAL) or 480i (NTSC), as from a DVD player, and in Auto mode the CRT changes frequency by itself; a 16:9 film is shown with black bars above and below (letterbox).

MMC does not need to force anything: HDMI and CRT work with the MiSTer's normal settings. The general `[MiSTer]` part of `MiSTer.ini` just needs the scaler not to be sent to the VGA:

```ini
[MiSTer]
vga_scaler=0          ; VGA carries the core's signal, not the scaler's
forced_scandoubler=0  ; the CRT gets 15 kHz
composite_sync=1      ; only with a SCART cable (composite sync)
video_mode=0          ; HDMI resolution, for example 1280x720
```

Do **not** put `vga_scaler=1`, `video_mode`, `direct_video` or other scaler overrides in the `[menu]` section: they apply only to the menu, where MMC runs, and replace the general settings. With `vga_scaler=1` and a 240-line `video_mode`, for example, the CRT gets the scaler's picture, narrow and cut at the sides.

> ⚠️ **With `direct_video=1` MMC does not use its own CRT output.** `direct_video=1` is for HDMI→VGA converters and external scalers (for example RetroTINK). With it, while MMC runs the MiSTer sends its scaler's picture to VGA: CRT Adjust has no effect and the list may look enlarged or cut. To use MMC on a 15 kHz CRT connected to the DB-15 analog output keep `direct_video=0`. If you need `direct_video=1`, adjust the picture with the TV's controls and leave CRT Adjust at 0 and 15 kHz mode on Auto.

Tested by rgm on a Sony Trinitron TV with a SCART RGB cable: DVD and DivX centred and whole, interlaced at 576i; at the same time HDMI at 720p correct.

### CRT Adjust (geometry)

If the CRT's geometry is off, the picture can be narrowed, widened and moved without touching the TV's trimmers. Open the **mediacenter** script and pick the last entry, **Regola CRT (dimensioni e posizione)**. A test picture with a red border appears: adjust **Larghezza** (width), **Posizione orizzontale** (horizontal position), **Altezza** (height) and **Posizione verticale** (vertical position) until the border touches the sides of the screen.

| Button | What it does |
| --- | --- |
| ▲ ▼ | Picks the entry |
| ◄ ► | Changes the value by one step (L / R by four steps) |
| A | Saves to `mediacenter.ini` and exits |
| B | Exits without saving |
| Y | Resets everything to zero |

The adjustments apply to the player's video on the 15 kHz output; HDMI does not change. The menu core redraws the picture in the new rectangle without changing the sync, so the CRT never loses lock and the colours stay the original ones. This feature was made possible by the work of Umberto Parisi (rmonic79) of Beceri Videoludici: it comes from his [MiSTer CRT Adjust](https://github.com/rmonic79/MiSTer-CRT-Adjust), adapted to the way MMC draws the picture. Follow their YouTube channel, [I Beceri Videoludici](https://youtube.com/@rmonic79_ibecerivideoludici).

The same screen has four entries handled by the menu's FPGA core:

| Entry | Values |
| --- | --- |
| **Modo 15 kHz** (15 kHz mode) | **Auto** (576i for PAL DVDs and 25/50 fps videos, 480i for NTSC DVDs and 23.976/29.97/59.94 fps videos; lists in 480i or 576i following `menu_pal`), or fixed **576i PAL**, **288p PAL**, **480i NTSC**, **240p NTSC** |
| **Filtro tremolio** (flicker filter) | **Auto** (on for interlaced lists, off for video and at 288p/240p), **Spento** (off), **Acceso** (on) |
| **Formato** (format) | **Auto** (what the disc or file declares), **Pieno** (stretched, no bars), **4:3**, **16:9**, **Anamorfico 2.35:1**, **Cinema 1.85:1**; it applies to HDMI too. It can also be changed during the film with **Start** |
| **Pan & scan** | CRT only: the picture fills the height and the sides are cut |

The filter blends every line with the one below it: thin white text no longer flickers on the interlaced output. In Auto it stays off for video because the player already smooths the controls and subtitles, and the film stays sharp.

Below the entries, **Misurata** (measured) shows the mode the Main actually measures on the core's output (for example `720x576i 15.63 kHz 50.0 Hz`). The same line, with the expected mode, also goes to `/tmp/mediacenter.log`.

The lists and the CRT Adjust screen use a picture 720 pixels wide with the lines of the chosen mode: 480 in Auto (576 with `menu_pal=1`), or 576, 288, 480 or 240, with the text in the middle 640 pixels. The CRT shows it pixel for pixel and the text stays whole; HDMI enlarges it. With `MC_MENU_HD=1` in `mediacenter.ini` the lists go back to 1280x720 as in version 2.1.

## Tested on a real MiSTer

Tests run by rgm on a DE10-Nano MiSTer with a Pioneer BDR-TD05 USB drive, HDMI output at 1280x720, up to 20 October 2026; Sony Trinitron CRT over SCART RGB.

| Test | Result |
| --- | --- |
| Protected original PAL DVD (Star Wars Episode III) | Smooth. Menus, chapters, audio tracks, subtitles, fast forward and rewind work |
| DVD with three audio tracks (English 5.1, Italian, stereo commentary) | 4289 pictures, 2 skipped. Sound in sync with the lips; changing track during the film without stutter |
| Video CDs | Perfect, they start by themselves when the disc is inserted |
| Super Video CD (`.bin` + `.cue` image from the SD card) | Menu and all three test entries work |
| Data DVD-R with DivX and MKV files | The file list opens by itself, full-screen video |
| 720p H.264 MP4 (anime, 23.976 pictures per second) | Smooth, 1.4–2.5% of pictures not shown, sound in sync, correct colours with the FPGA conversion |
| 1440x810 H.264 MKV, version 2.6 | Whole and smooth, sound and picture perfect: 3763 pictures, 44 not shown (1.4%; 63.8% with 2.5) |
| DVD on a CRT (15 kHz VGA, SCART RGB), version 2.1 | Picture centred and whole, 576i; DVD menu and film correct |
| 576x432 DivX over HDMI 720p and on a CRT, version 2.1 | Whole on both outputs (before 2.1 it was cut on the right over HDMI) |
| Latest official Main (16 October 2026) as `/media/fat/MiSTer`, version 2.1 | Everything works, no problems |
| Protected PAL DVD on CRT at 576i 50 Hz, version 2.5 | Smooth: 3709 pictures, 3 dropped; chapter skips with no problems |
| DVD menus on CRT, version 2.5 | Menus and chapter selection smooth, text complete at once |
| Audio track change on CRT, version 2.5 | From 5.1 to the 2-channel commentary and back with no stutter |
| DVD started from the mediacenter script, version 2.5 | As smooth as with the disc inserted |
| Back to the menu after a game, on CRT, version 2.5 | The CRT shows the MMC menu at once |
| CRT Adjust, version 2.5 | Width, positions, height, mode and filter work; measures 480i 60 Hz in lists and 576i 50 Hz with PAL DVDs |
| Protected PAL DVD with adverts after the language choice (Shrek 2), version 2.6 | Adverts with picture, sound and subtitles; then menu and film. 1775 pictures, 2 dropped |
| Player controls on a CRT with CRT Adjust, version 2.7 | Star Wars and Shrek 2: menus and controls inside the red border, video a full 720 pixels |
| PAL DVD in YUV on CRT and HDMI, version 2.7 | Star Wars Episode III: 4454 pictures, none dropped; menus, subtitles and colours correct |
| 720p H.264 MP4 at full resolution, version 2.7 | 1280x720 on HDMI, 480i on the CRT in Auto: 9528 pictures, only one not shown (0.1%); perfect text on the CRT |
| DVD after a 720p video, version 2.7 | Back at 720x576: 4752 pictures, one dropped |
| PSX game with the Physical Disc Main, then the mediacenter script, version 2.6 | The script puts the MMC Main back; on the second start the CRT shows the player |
| Living alongside the Physical Disc Main | DVDs and Video CDs with MMC; a PAL PSX game with LibCrypt (The Legend of Dragoon) starts by itself and works with the Physical Disc Main |

The 3.0 tests (1080p with the accelerator) are in [What's new in version 3.0](#whats-new-in-version-30).

Still to test: Super Video CD read from a burned disc.

## Installation

### 1. Download the files

From the [Releases](../../releases) page download `MiSTer_MediaCenter.zip` and extract it to the root of the SD card (`/media/fat`). The folders in the zip already match the SD card layout. The zip holds everything MMC needs: the Main, the player, the script, the MGL file for the core list, the menu core, the library for protected DVDs and `MMC_MiSTer_ini.txt` with the lines for `MiSTer.ini`. The Physical Disc Main, for games, is downloaded from its own project. Always update them together, because the FPGA colour conversion needs the Main and the core of the same version. Restart the MiSTer after copying the Main or the core.

#### Installing or updating with the script

`Update_Mister_Media_Center.sh` downloads the latest release from GitHub. On a MiSTer without MMC it installs everything; if MMC is already there, it replaces only the files that changed. Put it in `/media/fat/Scripts` and start it from the Scripts menu; it needs no button presses. It checks the download (size, the sha256 given by GitHub and a zip test) and saves the old files in `/media/fat/linux/mmc_backup`. If the Main or the core changed, it asks you to restart. It never changes `MiSTer.ini` or `mediacenter.ini`; if `MiSTer.ini` has no `main=MiSTer_MediaCenter` in the `[menu]` section, it reminds you to copy the lines of `MMC_MiSTer_ini.txt`. It uses `curl`, `unzip` and the https certificates already in the MiSTer Linux, never insecure connections. From 4.6.1 the script is in the zip, in the `Scripts` folder: if you extracted the 4.6.1 zip or a later one, you find it in the Scripts menu. If you do not have it yet, download it once over ssh, or copy it from your computer into the `Scripts` folder of the SD card:

```
cd /media/fat/Scripts && curl -sSfL --cacert /etc/ssl/certs/cacert.pem -O https://raw.githubusercontent.com/bonna79/MiSTer_MediaCenter/main/Scripts/Update_Mister_Media_Center.sh
```

**First install with the script**, on a MiSTer without MMC:

1. Put the script in `/media/fat/Scripts`, with the command above or by copying it from your computer.
2. Start **Update_Mister_Media_Center** from the **Scripts** menu. The script downloads the zip, checks it and copies every file to its place; at the end it prints what it did.
3. Copy the lines of `/media/fat/MMC_MiSTer_ini.txt` into `/media/fat/MiSTer.ini` (see step 3). The script reminds you as long as the `[menu]` section has no `main=MiSTer_MediaCenter`.
4. Restart the MiSTer.

**Updating with the script:** start **Update_Mister_Media_Center** from the Scripts menu when a new version is out. If you already have the latest one, the script says so and changes nothing. If it replaces the Main or the menu core, at the end it asks you to restart the MiSTer. If something goes wrong (no network, downloaded file not correct, SD card full) it stops before changing any file and says so on screen. The log of what it did is in `/tmp/Update_Mister_Media_Center.log`, and the replaced files stay in `/media/fat/linux/mmc_backup` until the next update.

#### Updating by extracting the zip

**Updating from 4.7 to 4.7.1:** with the script, or extract the 4.7.1 zip over the old files. The Main file changes: then restart the MiSTer.

**Updating from 4.6.3 to 4.7:** with the script, or extract the 4.7 zip over the old files. The Main changes: then restart the MiSTer. For IPTV create the `/media/fat/IPTV` folder and put the lists in it (see [IPTV](#iptv)).

**Updating from 4.6.2 to 4.6.3:** with the script, or extract the 4.6.3 zip over the old files. The Main changes: then restart the MiSTer.

**Updating from 4.6.1 to 4.6.2:** with the script, or extract the 4.6.2 zip over the old files. The menu core changes: then restart the MiSTer.

**Updating from 4.6 to 4.6.1:** with the script, or extract the 4.6.1 zip over the old files. Then restart the MiSTer.

**Updating from 4.5 to 4.6:** extract the 4.6 zip over the old files. The Main and the core are the same as in 4.5. Then restart the MiSTer.

**Updating from 4.0 to 4.5:** extract the 4.5 zip over the old files, delete the old script `/media/fat/Scripts/mediacenter.sh` (it is now called `Mister_Media_Center.sh`) and restart the MiSTer.

**Updating from 2.8 to 3.0:** extract the 3.0 zip over the old files and restart the MiSTer. The 3.0 `mediacenter` player and `menu_mediacenter.rbf` core are needed together: the 1080p accelerator is in the core, and with an old core the player uses the normal decoder as in 2.8. `MiSTer.ini` and `mediacenter.ini` stay as they are.

The latest version is on the [Actions](../../actions) page. Open the latest successful run (green tick) of **Build MiSTer MediaCenter** and download `MiSTer_MediaCenter` and `mediacenter_arm`. The menu core is in the **Build MediaCenter menu core** run, file `mediacenter_rbf`.

Also install the [MiSTer Physical Disc](https://github.com/Anime0t4ku/Main_MiSTer_Physical_Disc/releases) Main separately if you want to play original game discs.

### 2. Check where the files are

| File | Location on the SD card |
| --- | --- |
| `MiSTer_MediaCenter` | `/media/fat/MiSTer_MediaCenter` |
| `mediacenter` | `/media/fat/linux/mediacenter` |
| `Mister_Media_Center.sh` | `/media/fat/Scripts/Mister_Media_Center.sh` |
| `Update_Mister_Media_Center.sh` | `/media/fat/Scripts/Update_Mister_Media_Center.sh` |
| `Diagnostica_Mister_Media_Center.sh` | `/media/fat/Scripts/Diagnostica_Mister_Media_Center.sh` |
| `Diagnostics_Mister_Media_Center.sh` | `/media/fat/Scripts/Diagnostics_Mister_Media_Center.sh` |
| `Mister_Media_Center.mgl` | `/media/fat/_Utility/Mister_Media_Center.mgl` |
| `menu_mediacenter.rbf` | `/media/fat/linux/menu_mediacenter.rbf` |
| `MiSTer_Physical-CD` (Physical Disc Main) | `/media/fat/MiSTer_Physical-CD` |

The original Main (`/media/fat/MiSTer`) is left untouched.

Protected DVDs need the `libdvdcss.so.2` library in `/media/fat/dvdcss/`. The zip already includes it: it is [VideoLAN's libdvdcss](https://www.videolan.org/developers/libdvdcss.html) (GPL licence) for ARM, the same one tested on the MiSTer with protected DVDs. This is the same location used by [MiSTer_DVD](https://github.com/owenb321/MiSTer_DVD) and its `install_dvdcss` script. In some countries the law forbids circumventing DVD copy protection: check the rules where you live. Without this file only unprotected DVDs play.

### 3. Edit `/media/fat/MiSTer.ini`

Add these lines, or correct them if they are already there:

```ini
[menu]
main=MiSTer_MediaCenter
PHYSICAL_DISC_BOOT=1

[A0CD-*]
main=MiSTer_Physical-CD
```

> ⚠️ **Do not put `main=MiSTer_MediaCenter` in the `[MiSTer]` section at the top of the file: it goes only in `[menu]`.**

- **`[menu]`** uses MiSTer MediaCenter in the MiSTer menu, which is where discs are recognized.
- **`[A0CD-*]`** uses the Physical Disc Main inside the `_Physical Disc Cores` (PSX, Saturn, Mega CD…). Without this line games start but the disc is not read, and a notice appears on screen. If the Physical Disc Main file on your SD card has another name, use that.
- **Each section takes a single `main=` line:** if there are two, only the last one counts. Do not put both Mains in the same section.
- **`PHYSICAL_DISC_BOOT=1`** is optional: at power-on it starts the disc already in the drive, like a console switched on with a disc inside.
- Physical Disc Main options, such as `MEGACD_SUBCODE_LOG` and `MEGACD_CDDA_PACED`, go in the `[A0CD-*]` section.
- HDMI and CRT need no lines in `[menu]`: see [Video output](#video-output-hdmi-and-15-khz-crt) for the general settings.

Other optional settings, in the `[menu]` section:

| Setting | Values | Effect |
| --- | --- | --- |
| `DVD=` | `MEDIACENTER`, `HYBRID`, `FPGA` | Chooses what opens DVD-Video. When missing, `mediacenter` is used; if `mediacenter` is not installed, the [MiSTer_DVD](https://github.com/owenb321/MiSTer_DVD) core opens |
| `AUDIOCD=` | `MEDIACENTER`, `PSX`, `A0CD-Saturn`, `A0CD-MegaCD`, `MISTERHIFI`, … | Chooses the program or core for audio CDs. When missing, `mediacenter` is used; if `mediacenter` is not installed, the PSX core. With `A0CD-MegaCD`, CD+G karaoke discs show on the Mega CD |
| `PHYSICAL_DISC_MGL=` | `0`, `1` | `0` turns automatic disc detection off |

Restart the MiSTer after the changes.

### 4. Player settings (optional)

The player reads its settings from the text file `/media/fat/linux/mediacenter.ini`, one per line. The file is not needed: create it only if you want to change something. The most common settings (language, audio delay, interlaced) can also be chosen from the **Settings** page in the list of sources, which writes the file by itself.

```ini
# move the sound 50 milliseconds later
MC_AV_OFFSET=0.05
```

With a CRT connected we recommend this setup: `MC_FIELDS=1` leaves interlaced DVDs as they are, and the CRT Adjust screen writes the `MC_CRT_` lines by itself (these are rgm's values, everyone will have their own).

```ini
# interlaced DVDs: whole fields on the CRT, blended by the scaler on HDMI
MC_FIELDS=1
# written by CRT Adjust (no MC_CRT_MODE line = Auto mode)
MC_CRT_HSIZE=-3
MC_CRT_HPOS=-1
MC_CRT_VSIZE=-8
MC_CRT_VPOS=2
```

| Setting | Effect |
| --- | --- |
| `MC_AV_OFFSET=0.05` | Moves the sound later (positive value) or earlier (negative), in seconds. Useful with TVs that delay the picture |
| `MC_CRT_HSIZE`, `MC_CRT_HPOS`, `MC_CRT_VSIZE`, `MC_CRT_VPOS`, `MC_CRT_MODE`, `MC_CRT_FILTER`, `MC_CRT_ASPECT`, `MC_CRT_PANSCAN` | The [CRT Adjust](#crt-adjust-geometry) settings, written by its screen |
| `MC_FIELDS=1` | Interlaced DVDs and videos: the player does not blend the two fields. The CRT gets them whole, as from a real DVD player (sharper and smoother in motion); on HDMI the Main's scaler blends them, with no combing. Recommended with a CRT. Without this line the player blends the lines for both outputs |
| `MC_NOYUV=1` | Has the ARM convert the colours instead of the FPGA |
| `MC_NOACC=1` | Turns off the H.264 accelerator: 720p, 810p and 1080p videos are decoded by the ARM (1080p as in 2.8) |
| `MC_NOBOOTWAIT=1` | Right after power-on the video starts without waiting for the MiSTer's start-up to end |
| `MC_NOPRIO=1` | The video does not come before the other programs |
| `MC_NOPAUSE=1` | MiSTer Remote is not paused during the video |
| `MC_VCD_OLD=1` | Video CDs from the drive with the old Video CD player, as in 2.8 (side bars on the CRT) |
| `MC_NOZC=1` | 1080p videos without the accelerator: the ARM copies the picture instead of the menu core (zero-copy off) |
| `MC_MENU_HD=1` | Lists at 1280x720 as in version 2.1, instead of drawn for the CRT |
| `MC_DIAG=0` | Turns off the `mediacenter: diag` diagnosis lines in the log |
| `MC_SPLASH=0` | Turns off the MMC picture when MMC starts from the script or the MGL file |
| `MC_LANG=en` | MMC's text in English; `es` Spanish, `fr` French, `de` German (from 4.6.1), `ja` Japanese, `zh` Simplified Chinese (from 4.6.3) |
| `MC_AUDIO_LANG=en` | Preferred audio language for DVDs and files: `it`, `en`, `fr`, `de`, `es`, `ja` |
| `MC_SUB_LANG=it` | Preferred subtitle language for DVDs and files (same codes), `off` to turn them off |
| `MC_JELLYFIN=http://192.168.0.10:8096` | Jellyfin server address, when MMC does not find it by itself. `MC_JELLYFIN=0` removes the Jellyfin entry |
| `MC_JELLYFIN_USER=name`, `MC_JELLYFIN_PASS=password` | Sign in to Jellyfin with user and password instead of the Quick Connect code |
| `MC_IPTV=https://.../list.m3u;/media/usb0/mine.m3u` | More IPTV lists, besides the files of the `/media/fat/IPTV` folder: files or http/https addresses separated by `;`. `MC_IPTV=0` removes the IPTV entry (since 4.7) |
| `MC_IPTV_MAX=720` | Maximum height (lines) of the quality picked for IPTV channels that have more than one: 720 without the line, `576` or `480` for lighter channels, `0` no limit |
| `MC_IPTV_SCAN_THREADS=3` | How many channels **Tune channels** tries together (1 to 3). Without the line: 3, or 1 if almost all channels of the list are on the same server |
| `MC_WEB=0` | Removes the **Internet video** entry (since 4.8) |

The same settings can also be given as environment variables, like the test variables below.

## Controls

Use the controller, with the MiSTer menu buttons.

| Button | In the file list | During playback |
| --- | --- | --- |
| A | Opens | Changes subtitles (DVD and files) |
| B | Goes back | Stop; on Super Video CDs goes back to the first menu |
| Start | | Play; while the film plays opens the box with Format, Audio delay and Interlaced |
| Select | | Pause |
| ◄ ► | Previous/next page | Previous/next chapter; without chapters jumps 60 seconds; in music changes track |
| ▲ ▼ | Up and down | Changes audio track, or the channel (stereo, left, right) |
| L / R | | Rewind / fast forward |
| Y | In the IPTV channel list: adds or removes the favorite. In **Internet video**: deletes the link from the list | DVD, Video CD and Super Video CD: disc menu |
| X | Exits | Exits (confirm with A) |

During an IPTV channel ◄► go to the previous or next channel of the list, ▲▼ change the audio track, the digits of a USB keyboard pick the channel by number and **B** returns to the list; on a live channel there is no pause and no fast forward or rewind.

In a DVD menu the D-pad picks the button, **A** or **Start** confirms it and **Y** returns to the film. In a Video CD or Super Video CD menu ▲▼ pick the entry, **A** starts it and **Start** opens the default one.

## Copying discs to CD-R

Dumping games to CHD files and writing them back to CD-R, keeping the Q subchannel and the PSX LibCrypt protection, is not MMC's job. [MiSTer-Disc-Tools](https://github.com/bonna79/MiSTer-Disc-Tools) does it: it is a separate program, installed on its own. CHD images with subchannel are played with the Physical Disc Main.

## Reporting a problem

Your feedback is very valuable: try MMC with your discs and TVs and write to me, even when everything works. If there are problems, send me the logs.

The easiest way: right after the problem, **without restarting**, run **Diagnostics_Mister_Media_Center** from the Scripts menu and attach the report it creates. The [troubleshooting guide](docs/TROUBLESHOOTING_GUIDE_EN.md) explains how to use it, what to write about the connections and devices used, and the fixes for the most common problems.

Open a report on the [Issues](../../issues) page and attach:

1. what you did and what happened: disc or file, title, region (PAL or NTSC);
2. **photos or a video of the screen**, which help a lot;
3. if you did not use the script, the `/tmp/mediacenter.log`, `/tmp/mediacenter_main.log` and `/tmp/mediacenter_crt` files, copied before switching the MiSTer off, because `/tmp` is cleared at every restart;
4. the video output (HDMI or 15 kHz VGA) and the `MiSTer.ini` lines you changed.

## For developers

### Test variables

| Variable | Effect |
| --- | --- |
| `MC_ARMSCALE=1` | Scales the picture on the ARM instead of the FPGA scaler |
| `MC_NOVSYNC=1` | Draws without waiting for vertical sync |
| `MC_SLOWDRAW=1` | Draws pictures the old way, line by line |
| `MC_DEBUG=1` | Logs DVD navigation events |
| `MC_FULLQUALITY=1` | Turns off the light mode for high-definition H.264/HEVC video (no deblocking, above 720 lines half of the lines enlarged by the FPGA scaler and, above 30 fps, only reference pictures) |
| `MC_ACC_RING=so` | Accelerator: the command ring in a fixed memory area instead of the player's pages (to compare times) |
| `MC_NODEBLOCK=1` | Accelerator: the FPGA does not run the deblocking filter, as in 3.0 (for comparisons) |
| `MC_NOCABAC=1` | Accelerator: the ARM reads CABAC as in 3.6, instead of the FPGA (for comparisons) |
| `MC_NOCOREOSD=1` | Accelerator: the ARM blends the player's controls over the picture instead of the core (for comparisons) |
| `MC_ACC_COPY=1` | Accelerator: every picture is copied into the command ring, as before, instead of being written straight into it (to compare times) |
| `MC_TEST=...` | Runs without screen or controller: simulated keys, pictures saved to `/tmp/mc_<seconds>.ppm`. With a `.cue` file it plays a Super Video CD image as if it were in the drive |

To measure decoding speed use `/media/fat/linux/mediacenter --bench <file>` or `--bench /dev/sr0`. It analyzes at most the first minute of the file (Ctrl+C stops it earlier). If the result is above 100% of real time, the file can be played.

During playback `mediacenter` sets the Linux framebuffer to the picture size with the `fb_cmd3` command, which only exists in this Main. The scaler then enlarges it to the screen with the right shape. Pictures wider than the screen are narrowed on the ARM, because the scaler can only enlarge. With another Main the picture is scaled on the ARM.

### Building

The `.github/workflows/build.yml` workflow builds the Main and the player on every push with ARM GCC 10.2 (`arm-none-linux-gnueabihf`). A commit with `[release]` in its message, or a `v*` tag, publishes a release with the zip; the version number is in the `VERSION` file. The `.github/workflows/fpga.yml` workflow builds the menu core (`fpga/menu`) with Quartus 17.0.

Locally, `make` builds the Main. `mediacenter` needs FFmpeg 6.1.2, libdvdread 6.1.3, libdvdnav 6.1.1 and libxmp 4.6.3, built statically for the ARM, plus Mbed TLS 3.6.8 for IPTV https (built before FFmpeg, which then turns https on):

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

## Thanks

- **Umberto Parisi** (rmonic79) of **Beceri Videoludici**: CRT Adjust was made possible by his work on [MiSTer CRT Adjust](https://github.com/rmonic79/MiSTer-CRT-Adjust). Thanks to him, and I recommend following their YouTube channel: [I Beceri Videoludici](https://youtube.com/@rmonic79_ibecerivideoludici).
- **Max Riptide**, for the many tests and suggestions.
- **mad4gith**, for the ideas suggested to improve MMC.
- **FDA**, for the technical support and the help in closing timing on seed 12 of the FPGA core.

## Origin and license

MiSTer MediaCenter derives from [Main_MiSTer](https://github.com/MiSTer-devel/Main_MiSTer), the MiSTer menu core and Anime0t4ku's Physical Disc support for physical discs. It uses FFmpeg, libdvdread, libdvdnav, libxmp and, for IPTV channels over https, Mbed TLS (Apache-2.0 license). The Japanese and Chinese characters of the menus are drawn from the Noto Sans CJK font (SIL Open Font License 1.1). It is distributed under the GPL-3.0 license, like the projects it derives from: see [LICENSE](LICENSE) and [NOTICE](NOTICE).
