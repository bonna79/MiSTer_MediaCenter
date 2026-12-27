#!/bin/bash
# MiSTer MediaCenter: diagnostic report. Run it from the Scripts menu right
# after a problem, WITHOUT restarting the MiSTer first: the logs of the player
# and of the Main are in memory (/tmp) and a restart deletes them.
# It changes nothing and sends nothing: it writes one text file on the SD card,
#   /media/fat/MMC_diagnostica/MMC_diagnostica_<date>_<time>.txt (Italian)
#   /media/fat/MMC_diagnostics/MMC_diagnostics_<date>_<time>.txt (English)
# to attach to a report (GitHub Issues), with a photo of the screen.
# Passwords, keys, user names, codes inside addresses, serial numbers and
# network card addresses (MAC) are hidden.

FAT=${MMC_DIAG_FAT:-/media/fat}   # (MMC_DIAG_FAT and MMC_DIAG_TMP: only for tests)
TMPD=${MMC_DIAG_TMP:-/tmp}
INI=$FAT/MiSTer.ini
MCINI=$FAT/linux/mediacenter.ini

# Language from the file name: the same script is in the zip twice,
# Diagnostica_Mister_Media_Center.sh (Italian) and
# Diagnostics_Mister_Media_Center.sh (English).
LANG_EN=0
case "$(basename "$0")" in Diagnostics*) LANG_EN=1 ;; esac
t() { if [ "$LANG_EN" = 1 ]; then printf '%s' "$2"; else printf '%s' "$1"; fi; }

NAME=MMC_diagnostica; [ "$LANG_EN" = 1 ] && NAME=MMC_diagnostics
OUTDIR=$FAT/$NAME
mkdir -p "$OUTDIR" 2>/dev/null
STAMP=$(date '+%Y%m%d_%H%M%S')
OUT=$OUTDIR/${NAME}_$STAMP.txt
if ! { : >"$OUT"; } 2>/dev/null; then
  OUT=$TMPD/${NAME}_$STAMP.txt
  { : >"$OUT"; } 2>/dev/null
fi

W=0   # warnings
r() { printf '%s\n' "$*" >>"$OUT"; }                       # report only
s() { printf '%s\n' "$*"; printf '%s\n' "$*" >>"$OUT"; }   # screen and report
ok() { s "  OK   $*"; }
warn() { W=$((W + 1)); s "  !!   $*"; }
info() { s "  --   $*"; }
head1() { s ""; s "== $* =="; }

# Hides passwords, keys and tokens of ini lines, and in addresses the
# user:password@ part, the folders between the server and the last name (paid
# IPTV lists put user name and password there: http://host/live/USER/PASS/1.ts)
# and the part after "?"; also tokens, the Jellyfin user name and id, serial
# numbers of the USB devices, MAC addresses, network share and Wi-Fi names,
# e-mail addresses and long codes at the end of an address.
mask() {
  sed -E \
    -e 's/(^|[^A-Za-z0-9])((TOKEN|API_KEY|X-EMBY-TOKEN|AUTHORIZATION|PASSWORD|PASSWD|PW)[[:space:]]*[=:][[:space:]]*"?)[^",;&[:space:]]+/\1\2***/Ig' \
    -e 's/(entrato come|signed in as) .*/\1 ***/' \
    -e 's#/Users/[^/?[:space:]"]+#/Users/***#g' \
    -e 's/(Serial ?Number[[:space:]]*[:=]?[[:space:]]*)[^[:space:]]+/\1***/Ig' \
    -e 's/(serial[[:space:]]*[:=][[:space:]]*)[^[:space:]]+/\1***/Ig' \
    -e 's/([0-9A-Fa-f]{2}:){5}[0-9A-Fa-f]{2}/**:**:**:**:**:**/g' \
    -e 's/^([[:space:]]*[A-Za-z0-9_]*(PASS|PASSWORD|KEY|TOKEN|SECRET|USER)[A-Za-z0-9_]*[[:space:]]*=).*/\1 ***/I' \
    -e 's#([A-Za-z][A-Za-z0-9+.-]*://)[^/[:space:]"]*@#\1***@#g' \
    -e 's#(://[^/[:space:]"]+)/[^[:space:]";?]*/([^/[:space:]";?]*)#\1/***/\2#g' \
    -e 's#(://[^?[:space:]";]*)\?[^;[:space:]"]*#\1?***#g' \
    -e 's/(Quick Connect, codice ).*/\1***/' \
    -e "s/(Jellyfin: server ).*(, versione)/\\1***\\2/" \
    -e "s/(Jellyfin: (trovato|il server ora e') [^ ]+ )\\(.*\\)\$/\\1(***)/" \
    -e 's#(\\\\[^\\[:space:]]+)\\[^[:space:]]+#\1\\***#g' \
    -e 's/(ssid[[:space:]]*[=:][[:space:]]*)(\[[^]]*\]|[^],[:space:]]+)/\1***/Ig' \
    -e 's/[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,}/***@***/g' \
    -e "s#(://[^/[:space:]\"']+/([^/[:space:]\"']+/)*)[A-Za-z0-9_-]{12,}([[:space:]\"',;?]|\$)#\\1***\\3#g"
}

# MiSTer.ini read like the Main does (cfg.cpp): ";" starts a comment, only
# letters, digits, spaces and []()-+/=#$@_,.!*:~ are kept (no BOM, CR, quotes), the
# section name is what is between "[" and "]" (case ignored), the sections in
# use are read in file order and the last value wins.
#   ini_get menu KEY  : the value the menu core gets ([MiSTer], [menu], [me*]...)
#   ini_get "=NAME" KEY : the value written in the section [NAME] only
ini_get() {
  awk -v want="$(echo "$1" | tr 'A-Z' 'a-z')" -v key="$(echo "$2" | tr 'A-Z' 'a-z')" '
    function used(n,  p) {
      if (substr(want, 1, 1) == "=") return n == substr(want, 2)
      if (n == "mister" || n == "menu") return 1
      p = index(n, "*"); return p && substr(n, 1, p - 1) == substr("menu", 1, p - 1)
    }
    function sec(l,  n) { n = substr(l, 2); sub(/\].*/, "", n); return tolower(n) }
    {
      l = $0; sub(/;.*/, "", l); gsub(/[^]A-Za-z0-9 \t[()+\/=#$@_,.!*:~-]/, "", l); sub(/^[ \t]+/, "", l); sub(/[ \t]+$/, "", l)
      if (substr(l, 1, 1) == "[") { act = used(sec(l)); next }
      if (substr(l, 1, 1) == "+") { if (!act) act = used(sec(l)); next }
      if (!act) next
      n = index(l, "="); if (!n) next
      k = tolower(substr(l, 1, n - 1)); gsub(/[ \t]/, "", k)
      if (k == key) { v = substr(l, n + 1); gsub(/^[ \t]+|[ \t]+$/, "", v); val = v }
    }
    END { print val }' "$INI" 2>/dev/null
}
menu_get() { ini_get menu "$1"; }

md5() { md5sum "$1" 2>/dev/null | cut -d' ' -f1; }

# MD5 of the files of the releases from 3.0 (from the published zips).
rel_main() {
  case "$1" in
    6093d9e11538951a00ade2d457bc4f99) echo 3.0 ;; 6369dc8894c0457a20fb141c77d10feb) echo 3.5 ;;
    43fb969bff645228ce022871881c2818) echo 3.6 ;; 6572cf1b2ea4473d9b18928c25bcbf0a) echo 4.0 ;;
    eb6e97a3a906a8ce4d172bb913a27d69) echo 4.5 ;; bc95274c5f16ceaa0f8e6dc920724897) echo 4.6 ;;
    707f1755cf905c3698cfee8f308556d4) echo 4.6.1 ;; 168953fa87c9b2dc7c82f38d0f79c358) echo 4.6.2 ;;
    c3338179191f18996e9823c3e8901f5d) echo 4.6.3 ;; 46320ac2aeb6966b84fa8ed46f8231ea) echo 4.7 ;;
    d96348716655e5b8a5ccf2500f347d4e) echo 4.7.1 ;;
    # @REL_MAIN@ (the release build writes this release here)
  esac
}
rel_player() {
  case "$1" in
    d6e7041e9c735b26ee6b974223fc5fbc) echo 3.0 ;; de30199d081738a2f34ca213fa80ca82) echo 3.5 ;;
    b248a8b763908c8918c90904b45e8121) echo 3.6 ;; c2fff8248f19dc4a89945ed3724ec774) echo 4.0 ;;
    c46efb131ba5947eaced0a9c08c89de6) echo 4.5 ;; 794d2af514165c55b403bda16ffb8733) echo 4.6 ;;
    75540c37c576ec8273679dbc48349f5f) echo 4.6.1 ;; 9471edda259c7f16cf19dd51cf22a272) echo 4.6.2 ;;
    44cb7100cda65f2d101e94761d12b38f) echo 4.6.3 ;; 5b9b4c52850c9e4a25c13f067514f509) echo 4.7 ;;
    db84fd4c229e319b732ca4067b67487c) echo 4.7.1 ;;
    # @REL_PLAYER@ (the release build writes this release here)
  esac
}
rel_rbf() {
  case "$1" in
    fb44f542c9bdc198b1d7a7aefc8db45d) echo 3.0 ;; 44436063f39d421595d4fbe889dd2731) echo 3.5 ;;
    fb0310932acf7eaf4d37276a0221a9fd) echo 3.6 ;; 7cb8175f995d5b72a49c2ef032fbc963) echo 4.0-4.6.1 ;;
    4e9b7bb85f167409ec1c2f5157a112a8) echo 4.6.2+ ;;   # still the core of the latest release
  esac
}
# Is the core the one of the player version? (one core serves several releases)
rbf_fits() { # rbf_fits range version
  case "$1" in
    4.0-4.6.1) case "$2" in 4.0|4.5|4.6|4.6.1) return 0 ;; esac ;;
    4.6.2+) case "$2" in 3.*|4.0|4.5|4.6|4.6.1) return 1 ;; *) return 0 ;; esac ;;
    *) [ "$1" = "$2" ] && return 0 ;;
  esac
  return 1
}

s "MiSTer MediaCenter - $(t 'diagnostica' 'diagnostics') - $(date '+%F %T')"
r "$(t 'Rapporto da allegare alla segnalazione, con una foto dello schermo.' 'Report to attach to the issue, with a photo of the screen.')"

# --- Versions -------------------------------------------------------------------
head1 "$(t 'Versioni' 'Versions')"
M_MAIN=$(md5 "$FAT/MiSTer_MediaCenter"); M_PLAY=$(md5 "$FAT/linux/mediacenter"); M_RBF=$(md5 "$FAT/linux/menu_mediacenter.rbf")
V_MAIN=$(rel_main "$M_MAIN"); V_PLAY=$(rel_player "$M_PLAY"); V_RBF=$(rel_rbf "$M_RBF")
showv() { # showv label file md5 version
  if [ -z "$3" ]; then warn "$1: $(t 'manca' 'missing') ($2)"
  elif [ -n "$4" ]; then ok "$1: $4 (MD5 $3)"
  else info "$1: $(t 'non e'"'"' di una release (build di prova o file modificato)' 'not from a release (test build or modified file)') (MD5 $3)"; fi
}
showv "Main MiSTer_MediaCenter" "$FAT/MiSTer_MediaCenter" "$M_MAIN" "$V_MAIN"
showv "$(t 'Lettore' 'Player') mediacenter" "$FAT/linux/mediacenter" "$M_PLAY" "$V_PLAY"
showv "Core menu_mediacenter.rbf" "$FAT/linux/menu_mediacenter.rbf" "$M_RBF" "$V_RBF"
if [ -n "$V_MAIN" ] && [ -n "$V_PLAY" ] && [ "$V_MAIN" != "$V_PLAY" ]; then
  warn "$(t "Main ($V_MAIN) e lettore ($V_PLAY) sono di versioni diverse: aggiorna tutti i file insieme (Update_Mister_Media_Center)." "Main ($V_MAIN) and player ($V_PLAY) are from different versions: update all files together (Update_Mister_Media_Center).")"
fi
if [ -n "$V_RBF" ] && [ -n "$V_PLAY" ] && ! rbf_fits "$V_RBF" "$V_PLAY"; then
  warn "$(t "Il core del menu ($V_RBF) non e' della stessa versione del lettore ($V_PLAY): aggiorna tutti i file insieme." "The menu core ($V_RBF) does not match the player version ($V_PLAY): update all files together.")"
fi
for f in Scripts/Mister_Media_Center.sh Scripts/Update_Mister_Media_Center.sh _Utility/Mister_Media_Center.mgl dvdcss/libdvdcss.so.2; do
  m=$(md5 "$FAT/$f")
  if [ -n "$m" ]; then r "  --   $f MD5 $m"; else
    case "$f" in
      dvdcss/*) warn "$(t "manca $f: i DVD protetti non si leggono" "$f missing: protected DVDs cannot be read")" ;;
      Scripts/Mister_Media_Center.sh) warn "$(t "manca $f" "$f missing")" ;;
      *) info "$(t "manca $f" "$f missing")" ;;
    esac
  fi
done
[ -f "$FAT/Scripts/mediacenter.sh" ] && warn "$(t "c'e' ancora il vecchio script Scripts/mediacenter.sh (4.0): cancellalo" "the old script Scripts/mediacenter.sh (4.0) is still there: delete it")"
for b in MiSTer_MediaCenter MiSTer; do
  [ -f "$FAT/$b" ] || continue
  d=$(grep -a -o -m1 '\$VER:[0-9]\{6\}' "$FAT/$b" 2>/dev/null | head -1 | cut -c6-)
  r "  --   $b: $(t 'data di compilazione' 'build date') ${d:-?}, MD5 $(md5 "$FAT/$b")"
done
RUN=""; DEL=0
for p in /proc/[0-9]*; do
  exe=$(readlink "$p/exe" 2>/dev/null)
  case "$exe" in "$FAT"/MiSTer*) RUN=$exe; break ;; esac
done
# replaced by an update while running: "... (deleted)" until the restart
case "$RUN" in *" (deleted)") RUN=${RUN% (deleted)}; DEL=1 ;; esac
[ "$DEL" = 1 ] && info "$(t "il Main in uso e' stato sostituito (aggiornamento): riavvia il MiSTer" "the Main in use has been replaced (update): restart the MiSTer")"
if [ "$RUN" = "$FAT/MiSTer_MediaCenter" ]; then ok "$(t 'Main in uso' 'Main in use'): $RUN"
elif [ -n "$RUN" ]; then warn "$(t "Main in uso: $RUN, non quello di MMC (controlla main= nella sezione [menu])" "Main in use: $RUN, not the MMC one (check main= in the [menu] section)")"
else info "$(t 'Main in uso: non trovato' 'Main in use: not found')"; fi
[ -f /MiSTer.version ] && r "  --   Linux MiSTer: $(cat /MiSTer.version 2>/dev/null)"
r "  --   Kernel: $(uname -r 2>/dev/null)"

# --- MiSTer.ini -----------------------------------------------------------------
head1 "MiSTer.ini"
if [ ! -f "$INI" ]; then warn "$(t "$INI non trovato" "$INI not found")"; else
  MAIN_MENU=$(ini_get menu main); MAIN_MISTER=$(ini_get "=mister" main)
  if [ "$MAIN_MENU" = "MiSTer_MediaCenter" ]; then ok "[menu] main=MiSTer_MediaCenter"
  else warn "$(t "[menu] main=${MAIN_MENU:-(manca)}: deve essere main=MiSTer_MediaCenter (copia le righe di MMC_MiSTer_ini.txt)" "[menu] main=${MAIN_MENU:-(missing)}: it must be main=MiSTer_MediaCenter (copy the lines of MMC_MiSTer_ini.txt)")"; fi
  [ "$MAIN_MISTER" = "MiSTer_MediaCenter" ] && warn "$(t 'main=MiSTer_MediaCenter e'"'"' nella sezione [MiSTer]: va tolto, deve stare solo in [menu]' 'main=MiSTer_MediaCenter is in the [MiSTer] section: remove it, it belongs only in [menu]')"
  [ "$(ini_get menu fb_terminal)" = 2 ] && warn "$(t "fb_terminal=2 per il menu (blocco CRT di altri script, per esempio MAME): cambia anche il menu di MMC; se il CRT si vede male metti un ; davanti alla riga" "fb_terminal=2 for the menu (CRT block of other scripts, for example MAME): it changes the MMC menu too; if the CRT looks wrong put a ; in front of the line")"
  grep -qiE '^[[:space:]]*\[video=' "$INI" && info "$(t "ci sono sezioni [video=...]: possono cambiare anche i valori qui sotto" "there are [video=...] sections: they can change the values below too")"
  ls "$FAT"/MiSTer_alt*.ini >/dev/null 2>&1 && info "$(t "ci sono file ini alternativi (MiSTer_alt_*.ini): se ne usi uno, allega anche quello" "there are alternative ini files (MiSTer_alt_*.ini): if you use one, attach it too")"
  PHYS=$(ini_get menu physical_disc_boot); [ -n "$PHYS" ] && r "  --   PHYSICAL_DISC_BOOT=$PHYS"
fi

# --- Video outputs ----------------------------------------------------------------
head1 "$(t 'Uscite video' 'Video outputs')"
DV=$(menu_get direct_video); VS=$(menu_get vga_scaler); FS=$(menu_get forced_scandoubler)
CS=$(menu_get composite_sync); VM=$(menu_get vga_mode); YP=$(menu_get ypbpr); VMODE=$(menu_get video_mode)
SOG=$(menu_get vga_sog)
# vga_mode=subcarrier: the Main sets composite_sync=1 and forced_scandoubler=0 (cfg.cpp)
case "$VM" in [Ss][Uu][Bb][Cc][Aa][Rr][Rr][Ii][Ee][Rr]) CS=1; FS=0 ;; esac
r "  --   $(t 'valori per il menu' 'values for the menu'): direct_video=${DV:-0} vga_scaler=${VS:-0} forced_scandoubler=${FS:-0} composite_sync=${CS:-1} vga_mode=${VM:-rgb} ypbpr=${YP:-0} vga_sog=${SOG:-0} video_mode=${VMODE:-?}"
EXP=""
if [ ! -f "$INI" ]; then
  info "$(t 'senza MiSTer.ini il menu non usa il Main di MMC' 'without MiSTer.ini the menu does not use the MMC Main')"
elif [ "${VS:-0}" = 1 ]; then
  EXP=scaler
  warn "$(t "VGA: vga_scaler=1, esce lo scaler (la stessa immagine dell'HDMI, alla risoluzione di video_mode, di solito 31 kHz o piu'), non l'uscita CRT di MMC: Regola CRT non ha effetto. Per un CRT a 15 kHz sulla VGA metti vga_scaler=0." "VGA: vga_scaler=1, it carries the scaler (the same picture as HDMI, at the video_mode resolution, usually 31 kHz or more), not the MMC CRT output: CRT Adjust has no effect. For a 15 kHz CRT on VGA set vga_scaler=0.")"
elif [ "${DV:-0}" = 1 ]; then
  EXP=scaler
  warn "$(t "VGA: direct_video=1, con MMC aperto esce lo scaler (640x240/288 a 15 kHz, 640x480/576 a 31 kHz con forced_scandoubler=1), non l'uscita CRT di MMC: Regola CRT non ha effetto e l'elenco esce ingrandito o tagliato. E' giusto solo con un adattatore HDMI->VGA o uno scaler esterno; per un CRT sull'uscita analogica metti direct_video=0." "VGA: direct_video=1, while MMC is open it carries the scaler (640x240/288 at 15 kHz, 640x480/576 at 31 kHz with forced_scandoubler=1), not the MMC CRT output: CRT Adjust has no effect and the list looks enlarged or cut. This is right only with an HDMI->VGA adapter or an external scaler; for a CRT on the analog output set direct_video=0.")"
elif [ "${DV:-0}" = 2 ]; then
  info "$(t "direct_video=2 (automatico): se l'HDMI va in un adattatore HDMI->VGA conosciuto, con MMC aperto sulla VGA esce lo scaler e Regola CRT non ha effetto; altrimenti come direct_video=0" "direct_video=2 (automatic): if HDMI goes into a known HDMI->VGA adapter, while MMC is open the VGA carries the scaler and CRT Adjust has no effect; otherwise as direct_video=0")"
elif [ "${FS:-0}" = 1 ]; then
  EXP=31
  warn "$(t "VGA: forced_scandoubler=1, il menu di MMC esce a 31 kHz (480p/576p): giusto per un monitor VGA, ma un CRT a 15 kHz resta nero o fuori sincronia." "VGA: forced_scandoubler=1, the MMC menu comes out at 31 kHz (480p/576p): right for a VGA monitor, but a 15 kHz CRT stays black or out of sync.")"
else
  EXP=15
  ok "$(t "VGA: uscita CRT di MMC a 15 kHz (240p/288p, 480i/576i): giusta per un CRT a 15 kHz; un monitor VGA a 31 kHz non la mostra (per quello serve forced_scandoubler=1)." "VGA: MMC CRT output at 15 kHz (240p/288p, 480i/576i): right for a 15 kHz CRT; a 31 kHz VGA monitor cannot show it (that needs forced_scandoubler=1).")"
fi
[ "$EXP" = 15 ] && [ "$CS" = 0 ] && info "$(t "composite_sync=0: con la SCART quasi tutti i televisori vogliono composite_sync=1 (il valore normale)" "composite_sync=0: with SCART almost every TV needs composite_sync=1 (the default)")"
if [ -s "$TMPD/mediacenter_crt" ]; then
  read -r CW CH CI CHZ CVZ <"$TMPD/mediacenter_crt"
  khz=${CHZ%%.*}
  r "  --   $(t "uscita del core misurata dal Main" "core output measured by the Main"): ${CW}x${CH}$( [ "$CI" = 1 ] && echo i || echo p ) ${CHZ} kHz ${CVZ} Hz"
  case "$khz" in
    ''|*[!0-9]*) ;;
    *) if [ "$EXP" = 15 ] && [ "$khz" -gt 20 ]; then warn "$(t "attesi 15 kHz ma il Main misura $CHZ kHz" "15 kHz expected but the Main measures $CHZ kHz")"
       elif [ "$EXP" = 31 ] && [ "$khz" -lt 20 ]; then warn "$(t "attesi 31 kHz ma il Main misura $CHZ kHz" "31 kHz expected but the Main measures $CHZ kHz")"; fi ;;
  esac
else
  info "$(t "$TMPD/mediacenter_crt manca: nessuna misura (dall'accensione il core del menu di MMC non e' stato caricato dal Main di MMC)" "$TMPD/mediacenter_crt missing: no measurement (since power-on the MMC menu core has not been loaded by the MMC Main)")"
fi
if [ -f "$FAT/yc.txt" ]; then
  if grep -qiE '^[[:space:]]*MENU_' "$FAT/yc.txt"; then
    case "$V_MAIN" in
      3.*|4.0|4.5|4.6|4.6.1|4.6.2|4.6.3) warn "$(t "yc.txt ha righe MENU_ (per esempio MENU_59.9i): con questo Main il menu a 480i in composito o S-Video puo' uscire in bianco e nero; aggiorna alla 4.7 o cancella la riga MENU_59.9i" "yc.txt has MENU_ lines (for example MENU_59.9i): with this Main the 480i menu on composite or S-Video can be black and white; update to 4.7 or delete the MENU_59.9i line")" ;;
      *) info "$(t "yc.txt ha righe MENU_: il Main di MMC dalla 4.7 non le applica al suo menu" "yc.txt has MENU_ lines: since 4.7 the MMC Main ignores them for its own menu")" ;;
    esac
  fi
  r "  --   yc.txt: $(grep -ciE '^[[:space:]]*[A-Za-z0-9]' "$FAT/yc.txt") $(t 'righe' 'lines')"
fi

# --- mediacenter.ini -----------------------------------------------------------------
head1 "mediacenter.ini"
if [ -f "$MCINI" ]; then
  grep -vE '^[[:space:]]*(;|#|$)' "$MCINI" | tr -d '\r' | mask | sed 's/^/  --   /' >>"$OUT"
  na=$(grep -cvE '^[[:space:]]*(;|#|$)' "$MCINI")
  if [ "$na" = 1 ]; then info "$(t "1 riga attiva (nel rapporto, password e codici nascosti)" "1 active line (in the report, passwords and codes hidden)")"
  else info "$(t "$na righe attive (nel rapporto, password e codici nascosti)" "$na active lines (in the report, passwords and codes hidden)")"; fi
else
  info "$(t 'non c'"'"'e'"'"' (si usano i valori normali)' 'not present (defaults are used)')"
fi
[ -f "$FAT/linux/mediacenter_jellyfin.cfg" ] && info "$(t 'Jellyfin: accesso salvato (la chiave non va nel rapporto)' 'Jellyfin: sign-in saved (the key is not in the report)')"
if [ -d "$FAT/IPTV" ]; then
  n=$(ls "$FAT/IPTV" 2>/dev/null | grep -ciE '\.m3u8?$')
  if [ "$n" = 1 ]; then info "IPTV: 1 $(t 'lista in' 'list in') $FAT/IPTV"; else info "IPTV: $n $(t 'liste in' 'lists in') $FAT/IPTV"; fi
  ls "$FAT/IPTV" 2>/dev/null | grep -iE '\.m3u8?$' | sed 's/^/  --     /' >>"$OUT"
fi
if [ -f "$FAT/linux/mediacenter_iptv_preferiti.m3u" ]; then
  n=$(grep -cvE '^[[:space:]]*(#|$)' "$FAT/linux/mediacenter_iptv_preferiti.m3u")
  if [ "$n" = 1 ]; then info "IPTV: 1 $(t 'preferito' 'favorite')"; else info "IPTV: $n $(t 'preferiti' 'favorites')"; fi
fi

# --- Devices, network, system -------------------------------------------------------------
head1 "$(t 'Dispositivi, rete, sistema' 'Devices, network, system')"
SR=$(ls /dev/sr* 2>/dev/null | tr '\n' ' ')
if [ -n "$SR" ]; then ok "$(t 'lettore ottico' 'optical drive'): $SR"; else info "$(t 'nessun lettore ottico USB trovato (/dev/sr*)' 'no USB optical drive found (/dev/sr*)')"; fi
r "  --   $(t 'dispositivi USB' 'USB devices'):"
if command -v lsusb >/dev/null 2>&1; then lsusb 2>/dev/null | mask | sed 's/^/  --     /' >>"$OUT"
else for d in /sys/bus/usb/devices/*; do [ -f "$d/product" ] && r "  --     $(cat "$d/idVendor" 2>/dev/null):$(cat "$d/idProduct" 2>/dev/null) $(cat "$d/manufacturer" 2>/dev/null) $(cat "$d/product" 2>/dev/null)"; done; fi
r "  --   $(t 'unita'"'"' montate' 'mounted drives'):"
grep -E ' /media/' /proc/mounts 2>/dev/null | awk '{print "  --     " $2 " " $3}' >>"$OUT"
FREE=$(df -Pk "$FAT" 2>/dev/null | awk 'NR==2 {print $4}')
case "$FREE" in
  ''|*[!0-9]*) ;;
  *) if [ "$FREE" -lt 102400 ]; then warn "$(t "SD quasi piena: $((FREE / 1024)) MB liberi" "SD card almost full: $((FREE / 1024)) MB free")"; else r "  --   SD: $((FREE / 1024)) MB $(t 'liberi' 'free')"; fi ;;
esac
GW=$(awk '$2 == "00000000" {print $1; exit}' /proc/net/route 2>/dev/null)
if [ -n "$GW" ]; then
  ok "$(t 'rete' 'network'): $GW, $(ip -4 addr show "$GW" 2>/dev/null | awk '/inet / {print $2; exit}')"
  if command -v nslookup >/dev/null 2>&1; then
    TO=""; command -v timeout >/dev/null 2>&1 && timeout 1 true 2>/dev/null && TO="timeout 5"
    if $TO nslookup github.com >/dev/null 2>&1; then ok "$(t 'internet: il nome github.com viene trovato' 'internet: the name github.com is found')"
    else warn "$(t 'internet: il nome github.com non viene trovato (DNS o internet assenti): IPTV e aggiornamenti non funzionano' 'internet: the name github.com is not found (no DNS or internet): IPTV and updates do not work')"; fi
  fi
else
  info "$(t 'nessuna rete (Jellyfin, IPTV, cartelle di rete e aggiornamenti non funzionano)' 'no network (Jellyfin, IPTV, network folders and updates do not work)')"
fi
Y=$(date +%Y)
[ "$Y" -lt 2025 ] 2>/dev/null && warn "$(t "ora del sistema sbagliata ($(date '+%F %T')): senza rete il MiSTer non sa l'ora" "wrong system time ($(date '+%F %T')): without network the MiSTer does not know the time")"
r "  --   $(t 'acceso da' 'up for') $(awk '{printf "%d min", $1 / 60}' /proc/uptime 2>/dev/null), $(t 'memoria libera' 'free memory') $(awk '/MemAvailable/ {printf "%d MB", $2 / 1024}' /proc/meminfo 2>/dev/null)"
r ""
r "  --   dmesg ($(t 'ultime righe su USB, dischi e rete' 'last lines about USB, discs and network')):"
dmesg 2>/dev/null | grep -iE 'usb|sr[0-9]|cdrom|scsi| sd[a-z]|i/o error|eth[0-9]|wlan|cifs' | tail -40 | mask | sed 's/^/  --     /' >>"$OUT"

# --- Logs -------------------------------------------------------------------------
head1 "$(t 'Log' 'Logs')"
for f in mediacenter.log mediacenter_main.log mediacenter_crt Update_Mister_Media_Center.log; do
  if [ -s "$TMPD/$f" ]; then
    nl=$(wc -l <"$TMPD/$f" | tr -d ' ')
    if [ "$nl" = 1 ]; then info "$TMPD/$f: 1 $(t 'riga' 'line')"; else info "$TMPD/$f: $nl $(t 'righe' 'lines')"; fi
  else
    case "$f" in
      mediacenter.log|mediacenter_main.log) warn "$(t "$TMPD/$f manca o e' vuoto: se hai riavviato dopo il problema, rifallo succedere e lancia di nuovo la diagnostica" "$TMPD/$f missing or empty: if you restarted after the problem, make it happen again and run the diagnostics again")" ;;
    esac
  fi
done
for f in mediacenter.log mediacenter_main.log mediacenter_crt Update_Mister_Media_Center.log; do
  [ -s "$TMPD/$f" ] || continue
  r ""
  r "----- $TMPD/$f ($(t 'ultime 800 righe' 'last 800 lines')) -----"
  tail -800 "$TMPD/$f" | tr -d '\r' | mask >>"$OUT"
done

s ""
if [ "$W" -gt 0 ]; then s "$(t "Avvisi: $W (righe con !!)" "Warnings: $W (lines with !!)")"; else s "$(t 'Nessun avviso.' 'No warnings.')"; fi
s "$(t 'Rapporto scritto in' 'Report written to'):"
s "  $OUT"
s "$(t 'Allegalo alla segnalazione su GitHub con una foto dello schermo e scrivi come sono collegati gli schermi (guida: GUIDA_DIAGNOSTICA_IT.md nella cartella docs del progetto su GitHub).' 'Attach it to your GitHub issue with a photo of the screen and describe how the screens are connected (guide: TROUBLESHOOTING_GUIDE_EN.md in the docs folder of the project on GitHub).')"
sync
sleep 5   # with the scripts shown in the OSD (fb_terminal=0) the menu comes back at the end
exit 0
