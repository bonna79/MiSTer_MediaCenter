// vcd_player - Video CD playback for MiSTer Physical Disc Support.
//
// Standalone framebuffer application launched by MiSTer Main (graphical script
// path) when a Video CD is inserted, or manually from Scripts/video_cd.sh.
//
// Video CDs carry MPEG-1 program streams (MPEG-1 video + MPEG-1 Layer II audio)
// in Mode 2 Form 2 sectors on tracks 2..N. None of the console cores contain an
// MPEG-1 decoder, so the stream is decoded in software on the HPS (pl_mpeg) and
// drawn to the Linux framebuffer that Main routes to the video output while the
// application runs. Audio is sent to the MiSTer ALSA output through aplay.
//
// Video CDs have no region lock: PAL (352x288 @ 25 fps) and NTSC
// (352x240 @ 29.97 fps) discs are both handled by the same decoder path.
//
// Usage: vcd_player [device]   (default: first /dev/srN that opens)
//
// Controls (gamepad buttons of the MiSTer menu mapping): any button shows the
// controls and a progress bar at the bottom of the screen for 10 seconds.
//   Start = play, Select = pause, B = stop, D-pad right/left = next/previous
//   chapter, R/L = fast forward/rewind 10x, X then A = exit to the menu.
// The OSD/Menu button still stops the player at once, like any other
// graphical script (MiSTer Main kills the process by name).

#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <unistd.h>
#include <linux/cdrom.h>
#include <linux/fb.h>
#include <linux/input.h>
#include <scsi/sg.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/kd.h>
#include <termios.h>
#include <ucontext.h>

#define PL_MPEG_IMPLEMENTATION
#include "pl_mpeg.h"

// Language of the text on screen: Italian, or with MC_LANG in
// mediacenter.ini (read by the MediaCenter before anything is drawn) English
// (en), Spanish (es), French (fr) or German (de). TR() gives the text of an
// Italian one listed here in that language (columns of tr_table in this
// order), and the Italian text itself when MC_LANG is not one of them or the
// text is not listed. Accented letters are Latin-1 bytes (octal escapes),
// drawn by vcd_font_latin1.h and by the audio screen's font. Japanese (ja)
// and Simplified Chinese (zh) are UTF-8, drawn by vcd_font_cjk.h; the audio
// screen's font has no CJK glyphs, so it shows English then (TRA()).
#define LANG_IT 0
#define LANG_EN 1
#define LANG_ES 2
#define LANG_FR 3
#define LANG_DE 4
#define LANG_JA 5
#define LANG_ZH 6
#define LANG_COUNT 7
static const char *const lang_codes[LANG_COUNT] = { "it", "en", "es", "fr", "de", "ja", "zh" };
static int lang_cache = -1; // -1: read MC_LANG again (MediaCenter's Impostazioni)
static int lang_id(void)
{
	if (lang_cache < 0)
	{
		const char *e = getenv("MC_LANG");
		lang_cache = LANG_IT;
		for (int i = 1; e && i < LANG_COUNT; i++)
			if (!strncasecmp(e, lang_codes[i], 2)) lang_cache = i;
	}
	return lang_cache;
}
static int lang_en(void) { return lang_id() == LANG_EN; }

static const char *const tr_table[][LANG_COUNT] =
{
	// playback controls (VCD, files, DVD)
	{ "Pausa", "Pause", "Pausa", "Pause", "Pause", "一時停止", "暂停" },
	{ "Capitolo", "Chapter", "Cap\355tulo", "Chapitre", "Kapitel", "チャプター", "章节" },
	{ "Esci", "Exit", "Salir", "Quitter", "Beenden", "終了", "退出" },
	{ "Scelta", "Choose", "Elegir", "Choisir", "W\344hlen", "選択", "选择" },
	{ "Conferma", "Confirm", "Confirmar", "Valider", "Best\344tigen", "決定", "确定" },
	{ "Pagina", "Page", "P\341gina", "Page", "Seite", "ページ", "翻页" },
	{ "Indietro", "Back", "Atr\341s", "Retour", "Zur\374ck", "戻る", "返回" },
	{ "Sottotitoli", "Subtitles", "Subt\355tulos", "Sous-titres", "Untertitel", "字幕", "字幕" },
	{ "Torna al film", "Back to film", "Volver al v\355deo", "Retour au film", "Zur\374ck zum Film", "映画に戻る", "返回影片" },
	{ "Chiudi", "Close", "Cerrar", "Fermer", "Schlie\337en", "閉じる", "关闭" },
	{ "Uscire dal Video CD?", "Exit the Video CD?", "\277Salir del Video CD?", "Quitter le Vid\351o CD ?", "Video-CD beenden?", "ビデオCDを終了しますか?", "退出视频CD?" },
	{ "Uscire dal DVD?", "Exit the DVD?", "\277Salir del DVD?", "Quitter le DVD ?", "DVD beenden?", "DVDを終了しますか?", "退出DVD?" },
	{ "Uscire dal %s?", "Exit the %s?", "\277Salir del %s?", "Quitter le %s ?", "%s beenden?", "%sを終了しますか?", "退出%s?" },
	{ "Tornare all'elenco?", "Back to the list?", "\277Volver a la lista?", "Retour \340 la liste ?", "Zur\374ck zur Liste?", "リストに戻りますか?", "返回列表?" },
	{ "Scelta: %d", "Choice: %d", "Opci\363n: %d", "Choix : %d", "Auswahl: %d", "選択: %d", "选择: %d" },
	{ "PAUSA", "PAUSE", "PAUSA", "PAUSE", "PAUSE", "一時停止", "暂停" },
	{ "AVANTI 10x", "FORWARD 10x", "AVANCE 10x", "AVANCE 10x", "VOR 10x", "早送り 10x", "快进 10x" },
	{ "INDIETRO 10x", "REWIND 10x", "RETROCESO 10x", "RETOUR 10x", "ZUR\334CK 10x", "巻き戻し 10x", "快退 10x" },
	{ "Audio Sinistro", "Audio Left", "Audio izquierdo", "Audio gauche", "Audio links", "音声 左", "左声道" },
	{ "Audio Destro", "Audio Right", "Audio derecho", "Audio droit", "Audio rechts", "音声 右", "右声道" },
	{ "Capitolo %d/%d", "Chapter %d/%d", "Cap\355tulo %d/%d", "Chapitre %d/%d", "Kapitel %d/%d", "チャプター %d/%d", "章节 %d/%d" },
	{ "Altro tasto: Annulla", "Other key: Cancel", "Otra tecla: cancelar", "Autre touche : annuler", "Andere Taste: Abbruch", "他のキー: キャンセル", "其他键: 取消" },
	{ "Senza audio", "No audio", "Sin audio", "Sans audio", "Ohne Ton", "音声なし", "无音频" },
	{ "  Sott. no", "  Subs off", "  Subt. no", "  Sous-t. non", "  UT aus", "  字幕 オフ", "  字幕 关" },
	{ "  Sott. %d/%d%s", "  Subs %d/%d%s", "  Subt. %d/%d%s", "  Sous-t. %d/%d%s", "  UT %d/%d%s", "  字幕 %d/%d%s", "  字幕 %d/%d%s" },
	{ "MENU DVD", "DVD MENU", "MEN\332 DVD", "MENU DVD", "DVD-MEN\334", "DVDメニュー", "DVD菜单" },
	// lists
	{ "Disco nel lettore", "Disc in the drive", "Disco en la unidad", "Disque dans le lecteur", "Disc im Laufwerk", "ドライブのディスク", "光驱中的光盘" },
	{ "SD: Musica", "SD: Music", "SD: M\372sica", "SD: Musique", "SD: Musik", "SD: 音楽", "SD: 音乐" },
	{ "SD: tutta la scheda", "SD: whole card", "SD: toda la tarjeta", "SD: toute la carte", "SD: ganze Karte", "SD: カード全体", "SD: 整张卡" },
	{ "Rete (CIFS)", "Network (CIFS)", "Red (CIFS)", "R\351seau (CIFS)", "Netzwerk (CIFS)", "ネットワーク (CIFS)", "网络 (CIFS)" },
	{ "Regola CRT (dimensioni e posizione)", "CRT Adjust (size and position)", "Ajuste CRT (tama\361o y posici\363n)", "R\351glage CRT (taille et position)", "CRT-Einstellung (Gr\366\337e und Lage)", "CRT調整 (サイズと位置)", "CRT调整 (大小和位置)" },
	{ "Nessun file video o audio qui", "No video or audio files here", "No hay archivos de v\355deo o audio", "Aucun fichier vid\351o ou audio ici", "Keine Video- oder Audiodateien", "動画・音声ファイルがありません", "此处没有视频或音频文件" },
	{ "A Apri  B Indietro  \x10\x11 Pagina  X Esci",
	  "A Open  B Back  \x10\x11 Page  X Exit",
	  "A Abrir  B Atr\341s  \020\021 P\341gina  X Salir",
	  "A Ouvrir  B Retour  \020\021 Page  X Quitter",
	  "A \326ffnen  B Zur\374ck  \020\021 Seite  X Beenden",
	  "A 開く  B 戻る  \x10\x11 ページ  X 終了",
	  "A 打开  B 返回  \x10\x11 翻页  X 退出" },
	{ "A Apri  B Indietro  Y Preferito  \x10\x11 Pagina  X Esci",
	  "A Open  B Back  Y Favorite  \x10\x11 Page  X Exit",
	  "A Abrir  B Atr\341s  Y Favorito  \020\021 P\341gina  X Salir",
	  "A Ouvrir  B Retour  Y Favori  \020\021 Page  X Quitter",
	  "A \326ffnen  B Zur\374ck  Y Favorit  \020\021 Seite  X Beenden",
	  "A 開く  B 戻る  Y お気に入り  \x10\x11 ページ  X 終了",
	  "A 打开  B 返回  Y 收藏  \x10\x11 翻页  X 退出" },
	{ "A Apri  B Indietro  Y Preferito  X Esci", "A Open  B Back  Y Favorite  X Exit", "A Abrir  B Atr\341s  Y Favorito  X Salir", "A Ouvrir  B Retour  Y Favori  X Quitter", "A \326ffnen  B Zur\374ck  Y Favorit  X Beenden", "A 開く  B 戻る  Y お気に入り  X 終了", "A 打开  B 返回  Y 收藏  X 退出" },
	{ "A Apri  B Indietro  X Esci", "A Open  B Back  X Exit", "A Abrir  B Atr\341s  X Salir", "A Ouvrir  B Retour  X Quitter", "A \326ffnen  B Zur\374ck  X Beenden", "A 開く  B 戻る  X 終了", "A 打开  B 返回  X 退出" },
	{ "Scegli la sorgente", "Choose the source", "Elige la fuente", "Choisissez la source", "Quelle w\344hlen", "ソースを選択", "选择来源" },
	{ "Nessun disco leggibile", "No readable disc", "Ning\372n disco legible", "Aucun disque lisible", "Keine lesbare Disc", "読み取れるディスクがありません", "没有可读取的光盘" },
	{ "La MiSTer sta finendo l'avvio", "The MiSTer is finishing its start-up", "El MiSTer est\341 terminando de arrancar", "Le MiSTer termine son d\351marrage", "Der MiSTer startet noch", "MiSTerの起動を待っています", "MiSTer正在完成启动" },
	{ "Il video parte da solo  (%d s)", "The video starts by itself  (%d s)", "El v\355deo empieza solo  (%d s)", "La vid\351o d\351marre seule  (%d s)", "Das Video startet von selbst  (%d s)", "動画は自動で始まります  (%d秒)", "视频将自动播放  (%d秒)" },
	{ "B Indietro", "B Back", "B Atr\341s", "B Retour", "B Zur\374ck", "B 戻る", "B 返回" },
	{ "%s - traccia %d", "%s - track %d", "%s - pista %d", "%s - piste %d", "%s - Titel %d", "%s - トラック %d", "%s - 音轨 %d" },
	// Regola CRT and the format box
	{ "Larghezza", "Width", "Anchura", "Largeur", "Breite", "幅", "宽度" },
	{ "Pos. orizzontale", "Horiz. position", "Pos. horizontal", "Pos. horizontale", "Pos. horizontal", "水平位置", "水平位置" },
	{ "Altezza", "Height", "Altura", "Hauteur", "H\366he", "高さ", "高度" },
	{ "Pos. verticale", "Vert. position", "Pos. vertical", "Pos. verticale", "Pos. vertikal", "垂直位置", "垂直位置" },
	{ "Modo 15 kHz", "15 kHz mode", "Modo 15 kHz", "Mode 15 kHz", "15-kHz-Modus", "15kHzモード", "15kHz模式" },
	{ "Filtro tremolio", "Flicker filter", "Filtro parpadeo", "Anti-scintillement", "Flimmerfilter", "ちらつき軽減", "防闪烁" },
	{ "Formato", "Format", "Formato", "Format", "Format", "画面比率", "画面比例" },
	{ "Spento", "Off", "Apagado", "Arr\352t", "Aus", "オフ", "关" },
	{ "Acceso", "On", "Encendido", "Marche", "An", "オン", "开" },
	{ "Pieno", "Full", "Completo", "Plein", "Voll", "フル", "全屏" },
	{ "Anamorfico 2,35:1", "Anamorphic 2.35:1", "Anam\363rfico 2,35:1", "Anamorphose 2,35:1", "Anamorph 2,35:1", "シネスコ 2.35:1", "宽银幕 2.35:1" },
	{ "Cinema 1,85:1", "Cinema 1.85:1", "Cine 1,85:1", "Cin\351ma 1,85:1", "Kino 1,85:1", "ビスタ 1.85:1", "电影 1.85:1" },
	{ "Regola CRT", "CRT Adjust", "Ajuste CRT", "R\351glage CRT", "CRT-Einstellung", "CRT調整", "CRT调整" },
	{ "Il bordo rosso deve toccare i lati", "The red border must touch the sides", "El borde rojo debe tocar los lados", "Le bord rouge doit toucher les c\364t\351s", "Der rote Rand muss die Seiten ber\374hren", "赤い枠を画面の端に合わせる", "红框应贴住屏幕边缘" },
	{ "Misurata: %s", "Measured: %s", "Medida: %s", "Mesur\351e : %s", "Gemessen: %s", "測定値: %s", "测量值: %s" },
	{ "non ancora", "not yet", "a\372n no", "pas encore", "noch nicht", "未測定", "尚未测量" },
	{ "Su/Giu Scegli  \x10\x11 Cambia", "Up/Down Choose  \x10\x11 Change", "Arr/Ab Elegir  \020\021 Cambiar", "Haut/Bas Choisir  \020\021 Modifier", "Auf/Ab W\344hlen  \020\021 \304ndern", "上下 選択  \x10\x11 変更", "上下 选择  \x10\x11 更改" },
	{ "A Salva  B Annulla  Y Azzera", "A Save  B Cancel  Y Reset", "A Guardar  B Cancelar  Y Restaurar", "A Enregistrer  B Annuler  Y D\351faut", "A Speichern  B Abbruch  Y Zur\374cksetzen", "A 保存  B キャンセル  Y リセット", "A 保存  B 取消  Y 重置" },
	{ "Impossibile salvare il file ini", "Cannot save the ini file", "No se puede guardar el archivo ini", "Impossible d'enregistrer le fichier ini", "Ini-Datei kann nicht gespeichert werden", "iniファイルを保存できません", "无法保存ini文件" },
	// Jellyfin
	{ "Accesso rifiutato dal server", "Access refused by the server", "Acceso rechazado por el servidor", "Acc\350s refus\351 par le serveur", "Zugriff vom Server verweigert", "サーバーがアクセスを拒否しました", "服务器拒绝访问" },
	{ "Il server non conosce questa richiesta",
	  "The server does not know this request",
	  "El servidor no conoce esta petici\363n",
	  "Le serveur ne conna\356t pas cette requ\352te",
	  "Der Server kennt diese Anfrage nicht",
	  "サーバーが要求を認識しません",
	  "服务器无法识别此请求" },
	{ "Risposta del server non valida", "Invalid reply from the server", "Respuesta del servidor no v\341lida", "R\351ponse du serveur non valide", "Ung\374ltige Antwort vom Server", "サーバーの応答が無効です", "服务器响应无效" },
	{ "Server Jellyfin non raggiungibile", "Jellyfin server not reachable", "Servidor Jellyfin no accesible", "Serveur Jellyfin injoignable", "Jellyfin-Server nicht erreichbar", "Jellyfinサーバーに接続できません", "无法连接Jellyfin服务器" },
	{ "Utente o password non accettati", "User or password not accepted", "Usuario o contrase\361a no aceptados", "Utilisateur ou mot de passe refus\351", "Benutzer oder Passwort abgelehnt", "ユーザー名かパスワードが違います", "用户名或密码错误" },
	{ "Quick Connect e' spento nel server.",
	  "Quick Connect is off on the server.",
	  "Quick Connect est\341 apagado en el servidor.",
	  "Quick Connect d\351sactiv\351 sur le serveur.",
	  "Quick Connect ist am Server aus.",
	  "サーバーのQuick Connectがオフです。",
	  "服务器上的Quick Connect已关闭。" },
	{ "Accendilo in Jellyfin: Pannello di controllo",
	  "Turn it on in Jellyfin: Dashboard",
	  "Act\355valo en Jellyfin: Panel de control",
	  "Activez-le dans Jellyfin : Tableau de bord",
	  "In Jellyfin einschalten: Dashboard",
	  "Jellyfinでオンにする: ダッシュボード",
	  "请在Jellyfin中开启: 控制台" },
	{ "> Generale > Abilita Quick Connect,", "> General > Enable Quick Connect,", "> General > Habilitar Quick Connect,", "> G\351n\351ral > Activer Quick Connect,", "> Allgemein > Quick Connect aktivieren,", "> 一般 > Quick Connectを有効にする", "> 常规 > 启用Quick Connect," },
	{ "oppure scrivi in mediacenter.ini", "or write in mediacenter.ini", "o escribe en mediacenter.ini", "ou indiquez dans mediacenter.ini", "oder in mediacenter.ini eintragen", "またはmediacenter.iniに", "或在mediacenter.ini中写入" },
	{ "MC_JELLYFIN_USER e MC_JELLYFIN_PASS.", "MC_JELLYFIN_USER and MC_JELLYFIN_PASS.", "MC_JELLYFIN_USER y MC_JELLYFIN_PASS.", "MC_JELLYFIN_USER et MC_JELLYFIN_PASS.", "MC_JELLYFIN_USER und MC_JELLYFIN_PASS.", "MC_JELLYFIN_USERとMC_JELLYFIN_PASSを記入。", "MC_JELLYFIN_USER和MC_JELLYFIN_PASS。" },
	{ "Jellyfin: accesso", "Jellyfin: sign in", "Jellyfin: acceso", "Jellyfin: connexion", "Jellyfin: Anmeldung", "Jellyfin: ログイン", "Jellyfin: 登录" },
	{ "       Codice:   %s", "       Code:   %s", "       C\363digo:   %s", "       Code:   %s", "       Code:   %s", "       コード:   %s", "       代码:   %s" },
	{ "Sul computer apri Jellyfin, poi", "On the computer open Jellyfin, then", "En el ordenador abre Jellyfin y luego", "Sur l'ordinateur, ouvrez Jellyfin, puis", "Am Computer Jellyfin \366ffnen, dann", "パソコンでJellyfinを開き、", "在电脑上打开Jellyfin,然后" },
	{ "Profilo > Quick Connect e scrivi:", "Profile > Quick Connect and enter:", "Perfil > Quick Connect y escribe:", "Profil > Quick Connect et saisissez :", "Profil > Quick Connect und eingeben:", "プロフィール > Quick Connectで入力:", "个人资料 > Quick Connect并输入:" },
	{ "In attesa... (B per annullare)", "Waiting... (B to cancel)", "Esperando... (B para cancelar)", "En attente... (B pour annuler)", "Warte... (B zum Abbrechen)", "待機中... (Bでキャンセル)", "等待中... (B取消)" },
	{ "Cerco un server Jellyfin nella rete...",
	  "Looking for a Jellyfin server on the network...",
	  "Buscando un servidor Jellyfin en la red...",
	  "Recherche d'un serveur Jellyfin...",
	  "Suche Jellyfin-Server im Netzwerk...",
	  "ネットワークでJellyfinサーバーを検索中...",
	  "正在网络中搜索Jellyfin服务器..." },
	{ "Nessun server Jellyfin trovato.", "No Jellyfin server found.", "Ning\372n servidor Jellyfin encontrado.", "Aucun serveur Jellyfin trouv\351.", "Kein Jellyfin-Server gefunden.", "Jellyfinサーバーが見つかりません。", "未找到Jellyfin服务器。" },
	{ "Controlla che sia acceso, oppure scrivi",
	  "Check that it is on, or write",
	  "Comprueba que est\351 encendido, o escribe",
	  "V\351rifiez qu'il est allum\351, ou indiquez",
	  "Pr\374fen, ob er l\344uft, oder seine",
	  "電源が入っているか確認するか、",
	  "请确认服务器已开启,或在" },
	{ "in mediacenter.ini il suo indirizzo:", "its address in mediacenter.ini:", "su direcci\363n en mediacenter.ini:", "son adresse dans mediacenter.ini :", "Adresse in mediacenter.ini eintragen:", "mediacenter.iniにアドレスを記入:", "mediacenter.ini中写入其地址:" },
	{ "Continua a guardare", "Continue watching", "Seguir viendo", "Continuer \340 regarder", "Weiterschauen", "続きから見る", "继续观看" },
	{ "Riprendi da %s", "Resume from %s", "Reanudar desde %s", "Reprendre \340 %s", "Fortsetzen ab %s", "%sから再開", "从%s继续" },
	{ "Dall'inizio", "From the start", "Desde el principio", "Depuis le d\351but", "Von Anfang an", "最初から", "从头开始" },
	{ "Non riesco ad aprire questo titolo", "Cannot open this title", "No se puede abrir este t\355tulo", "Impossible d'ouvrir ce titre", "Titel kann nicht ge\366ffnet werden", "このタイトルを開けません", "无法打开此标题" },
	{ "Carico l'elenco...", "Loading the list...", "Cargando la lista...", "Chargement de la liste...", "Lade Liste...", "リストを読み込み中...", "正在加载列表..." },
	{ "Niente da riprodurre qui", "Nothing to play here", "Nada que reproducir aqu\355", "Rien \340 lire ici", "Nichts abzuspielen", "再生できるものがありません", "此处没有可播放的内容" },
	// IPTV
	{ "Tutti i canali", "All channels", "Todos los canales", "Toutes les cha\356nes", "Alle Sender", "すべてのチャンネル", "所有频道" },
	{ "Altri canali", "Other channels", "Otros canales", "Autres cha\356nes", "Weitere Sender", "その他のチャンネル", "其他频道" },
	{ "Nessun canale in questa lista", "No channels in this list", "No hay canales en esta lista", "Aucune cha\356ne dans cette liste", "Keine Sender in dieser Liste", "このリストにチャンネルがありません", "此列表中没有频道" },
	{ "Lista non disponibile", "List not available", "Lista no disponible", "Liste indisponible", "Liste nicht verf\374gbar", "リストを利用できません", "列表不可用" },
	{ "Canale non disponibile", "Channel not available", "Canal no disponible", "Cha\356ne indisponible", "Sender nicht verf\374gbar", "チャンネルを利用できません", "频道不可用" },
	{ "Apro il canale...", "Opening the channel...", "Abriendo el canal...", "Ouverture de la cha\356ne...", "\326ffne Sender...", "チャンネルを開いています...", "正在打开频道..." },
	{ "Riconnessione...", "Reconnecting...", "Reconectando...", "Reconnexion...", "Neu verbinden...", "再接続中...", "正在重新连接..." },
	{ "Audio", "Audio", "Audio", "Audio", "Audio", "音声", "音频" },
	{ "Preferiti", "Favorites", "Favoritos", "Favoris", "Favoriten", "お気に入り", "收藏" },
	{ "Preferiti pieni (999)", "Favorites list full (999)", "Lista de favoritos llena (999)", "Liste des favoris pleine (999)", "Favoritenliste voll (999)", "お気に入りがいっぱいです (999)", "收藏已满 (999)" },
	{ "Preferiti non salvati", "Favorites not saved", "Favoritos no guardados", "Favoris non enregistr\351s", "Favoriten nicht gespeichert", "お気に入りを保存できません", "收藏未保存" },
	{ "Canale non presente", "No such channel", "Canal inexistente", "Cha\356ne inexistante", "Sender nicht vorhanden", "そのチャンネルはありません", "频道不存在" },
	{ "IN DIRETTA", "LIVE", "EN DIRECTO", "EN DIRECT", "LIVE", "ライブ", "直播" },
	{ "Canale", "Channel", "Canal", "Cha\356ne", "Sender", "チャンネル", "频道" },
	{ "Sintonizza canali", "Tune channels", "Sintonizar canales", "Rechercher les cha\356nes", "Sender suchen", "チャンネルをスキャン", "扫描频道" },
	{ "Sintonizzo i canali...", "Tuning channels...", "Sintonizando canales...", "Recherche des cha\356nes...", "Sender werden gesucht...", "チャンネルをスキャン中...", "正在扫描频道..." },
	{ "Provati %d di %d", "Tried %d of %d", "Probados %d de %d", "Test\351es : %d sur %d", "Gepr\374ft: %d von %d", "確認済み %d / %d", "已检测 %d / %d" },
	{ "Compatibili: %d", "Compatible: %d", "Compatibles: %d", "Compatibles : %d", "Kompatibel: %d", "対応: %d", "兼容: %d" },
	{ "B Ferma e salva", "B Stop and save", "B Detener y guardar", "B Arr\352ter et enregistrer", "B Stoppen und speichern", "B 停止して保存", "B 停止并保存" },
	{ "Canali compatibili: %d su %d", "Compatible channels: %d of %d", "Canales compatibles: %d de %d", "Cha\356nes compatibles : %d sur %d", "Kompatible Sender: %d von %d", "対応チャンネル: %d / %d", "兼容频道: %d / %d" },
	{ "Salvata come:", "Saved as:", "Guardada como:", "Enregistr\351e sous :", "Gespeichert als:", "保存先:", "已保存为:" },
	{ "Nessun canale funziona", "No channel works", "Ning\372n canal funciona", "Aucune cha\356ne ne fonctionne", "Kein Sender funktioniert", "動作するチャンネルがありません", "没有可用的频道" },
	{ "Lista non salvata", "List not saved", "Lista no guardada", "Liste non enregistr\351e", "Liste nicht gespeichert", "リストを保存できません", "列表未保存" },
	{ "Non provati (tenuti): %d", "Not tried (kept): %d", "No probados (conservados): %d", "Non test\351es (conserv\351es) : %d", "Nicht gepr\374ft (behalten): %d", "未確認(保持): %d", "未检测(保留): %d" },
	// Video da internet
	{ "Video da internet", "Internet video", "V\355deo de internet", "Vid\351o d'internet", "Internet-Video", "インターネット動画", "网络视频" },
	{ "1 Inquadra il codice", "1 Scan the code", "1 Escanea el c\363digo", "1 Scannez le code", "1 Code scannen", "1 コードを読み取る", "1 扫描二维码" },
	{ "  o scrivi l'indirizzo", "  or type the address", "  o teclea la direcci\363n", "  ou tapez l'adresse", "  oder Adresse tippen", "  またはURLを入力", "  或输入网址" },
	{ "2 Incolla un link", "2 Paste a link", "2 Pega un enlace", "2 Collez un lien", "2 Link einf\374gen", "2 リンクを貼り付け", "2 粘贴链接" },
	{ "3 Premi Riproduci", "3 Press Play", "3 Pulsa Reproducir", "3 Appuyez sur Lire", "3 Abspielen dr\374cken", "3 再生を押す", "3 按播放" },
	{ "Stessa rete del MiSTer", "Same network as MiSTer", "Misma red que MiSTer", "M\352me r\351seau que MiSTer", "Selbes Netz wie MiSTer", "MiSTerと同じネットワーク", "与MiSTer同一网络" },
	{ "Nessuna rete", "No network", "Sin red", "Aucun r\351seau", "Kein Netzwerk", "ネットワークなし", "没有网络" },
	{ "Ultimi video", "Recent videos", "\332ltimos v\355deos", "Derni\350res vid\351os", "Letzte Videos", "最近の動画", "最近的视频" },
	{ "Nessun video ancora", "No videos yet", "A\372n no hay v\355deos", "Pas encore de vid\351o", "Noch keine Videos", "まだ動画がありません", "还没有视频" },
	{ "A Apri  B Indietro  Y Elimina  X Esci", "A Open  B Back  Y Delete  X Exit", "A Abrir  B Atr\341s  Y Borrar  X Salir", "A Lire  B Retour  Y Effacer  X Quitter", "A \326ffnen  B Zur\374ck  Y L\366schen  X Ende", "A 開く  B 戻る  Y 削除  X 終了", "A 打开  B 返回  Y 删除  X 退出" },
	{ "B Indietro  X Esci", "B Back  X Exit", "B Atr\341s  X Salir", "B Retour  X Quitter", "B Zur\374ck  X Beenden", "B 戻る  X 終了", "B 返回  X 退出" },
	{ "Apro il video...", "Opening the video...", "Abriendo el v\355deo...", "Ouverture de la vid\351o...", "Video wird ge\366ffnet...", "動画を開いています...", "正在打开视频..." },
	{ "B per annullare", "B to cancel", "B para cancelar", "B pour annuler", "B zum Abbrechen", "B でキャンセル", "按 B 取消" },
	{ "YouTube e Twitch non si aprono", "YouTube and Twitch cannot be opened", "YouTube y Twitch no se pueden abrir", "YouTube et Twitch : impossible", "YouTube und Twitch gehen nicht", "YouTubeとTwitchは開けません", "无法打开YouTube和Twitch" },
	{ "Link non raggiungibile", "Link cannot be reached", "Enlace no accesible", "Lien inaccessible", "Link nicht erreichbar", "リンクに接続できません", "无法访问该链接" },
	{ "Il sito rifiuta la richiesta", "The site refuses the request", "El sitio rechaza la petici\363n", "Le site refuse la demande", "Die Website lehnt ab", "サイトが拒否しました", "网站拒绝了请求" },
	{ "Nessun video in questa pagina", "No video in this page", "No hay v\355deo en esta p\341gina", "Aucune vid\351o dans cette page", "Kein Video auf dieser Seite", "このページに動画がありません", "此网页中没有视频" },
	{ "Formato non supportato o protetto", "Format not supported or protected", "Formato no compatible o protegido", "Format non g\351r\351 ou prot\351g\351", "Format nicht m\366glich oder gesch\374tzt", "対応していないか保護された形式", "格式不支持或受保护" },
	{ "Video troppo grande (oltre 1080)", "Video too large (above 1080)", "V\355deo demasiado grande (m\341s de 1080)", "Vid\351o trop grande (plus de 1080)", "Video zu gro\337 (\374ber 1080)", "動画が大きすぎます (1080超)", "视频太大 (超过1080)" },
	{ "Connessione interrotta", "Connection lost", "Conexi\363n interrumpida", "Connexion interrompue", "Verbindung unterbrochen", "接続が切れました", "连接中断" },
	{ "ATTENDO LA RETE", "WAITING FOR NETWORK", "ESPERANDO LA RED", "ATTENTE DU R\311SEAU", "WARTE AUF NETZWERK", "通信待ち", "等待网络" },
	// audio screen, audio CD, tracker modules
	{ "Rete", "Network", "Red", "R\351seau", "Netzwerk", "Network", "Network" },
	{ "Disco", "Disc", "Disco", "Disque", "Disc", "Disc", "Disc" },
	{ "Multicanale", "Multichannel", "Multicanal", "Multicanal", "Mehrkanal", "Multichannel", "Multichannel" },
	{ "Traccia %d di %d   \xb7   %s", "Track %d of %d   \xb7   %s", "Pista %d de %d   \267   %s", "Piste %d sur %d   \267   %s", "Titel %d von %d   \267   %s", "Track %d of %d   \xb7   %s", "Track %d of %d   \xb7   %s" },
	{ "IN PAUSA", "PAUSED", "EN PAUSA", "EN PAUSE", "PAUSE", "PAUSED", "PAUSED" },
	{ "FERMO", "STOPPED", "DETENIDO", "ARR\312T", "GESTOPPT", "STOPPED", "STOPPED" },
	{ "EQUALIZZATORE   \x83\x84 guadagno   \x81\x82 banda",
	  "EQUALIZER   \x83\x84 gain   \x81\x82 band",
	  "ECUALIZADOR   \203\204 ganancia   \201\202 banda",
	  "\311GALISEUR   \203\204 gain   \201\202 bande",
	  "EQUALIZER   \203\204 Pegel   \201\202 Band",
	  "EQUALIZER   \x83\x84 gain   \x81\x82 band",
	  "EQUALIZER   \x83\x84 gain   \x81\x82 band" },
	{ "EQUALIZZATORE   (Y per regolare)", "EQUALIZER   (Y to adjust)", "ECUALIZADOR   (Y para ajustar)", "\311GALISEUR   (Y pour r\351gler)", "EQUALIZER   (Y zum Einstellen)", "EQUALIZER   (Y to adjust)", "EQUALIZER   (Y to adjust)" },
	{ "Start Play  Select Pausa  B Stop  \x81 \x82 Brano  L/R Veloce  Y Equalizzatore  A Salvaschermo  X Esci",
	  "Start Play  Select Pause  B Stop  \x81 \x82 Track  L/R Fast  Y Equalizer  A Screensaver  X Exit",
	  "Start Play  Select Pausa  B Stop  \201 \202 Pista  L/R R\341pido  Y Ecualizador  A Salvapantallas  X Salir",
	  "Start Lecture  Select Pause  B Stop  \201 \202 Piste  L/R Rapide  Y \311galiseur  A Veille  X Quitter",
	  "Start Play  Select Pause  B Stop  \201 \202 Titel  L/R Schnell  Y Equalizer  A Bildschoner  X Beenden",
	  "Start Play  Select Pause  B Stop  \x81 \x82 Track  L/R Fast  Y Equalizer  A Screensaver  X Exit",
	  "Start Play  Select Pause  B Stop  \x81 \x82 Track  L/R Fast  Y Equalizer  A Screensaver  X Exit" },
	{ "A conferma     altro tasto annulla", "A confirm     other key cancel", "A confirmar     otra tecla cancela", "A valider     autre touche annule", "A best\344tigen     andere Taste Abbruch", "A confirm     other key cancel", "A confirm     other key cancel" },
	{ "1,3k", "1.3k", "1,3k", "1,3k", "1,3k", "1.3k", "1.3k" },
	{ "3,6k", "3.6k", "3,6k", "3,6k", "3,6k", "3.6k", "3.6k" },
	{ "Traccia %d", "Track %d", "Pista %d", "Piste %d", "Titel %d", "Track %d", "Track %d" },
	{ "CD audio", "Audio CD", "CD de audio", "CD audio", "Audio-CD", "Audio CD", "Audio CD" },
	{ "CD audio%s%s", "Audio CD%s%s", "CD de audio%s%s", "CD audio%s%s", "Audio-CD%s%s", "Audio CD%s%s", "Audio CD%s%s" },
	{ "CD  44,1 kHz  16 bit  Stereo", "CD  44.1 kHz  16 bit  Stereo", "CD  44,1 kHz  16 bit  Est\351reo", "CD  44,1 kHz  16 bit  St\351r\351o", "CD  44,1 kHz  16 bit  Stereo", "CD  44.1 kHz  16 bit  Stereo", "CD  44.1 kHz  16 bit  Stereo" },
	{ "%s  %s  %d canali", "%s  %s  %d channels", "%s  %s  %d canales", "%s  %s  %d canaux", "%s  %s  %d Kan\344le", "%s  %s  %d channels", "%s  %s  %d channels" },
	// Impostazioni
	{ "Impostazioni", "Settings", "Ajustes", "Param\350tres", "Einstellungen", "設定", "设置" },
	{ "Lingua menu", "Menu language", "Idioma del men\372", "Langue du menu", "Men\374sprache", "メニュー言語", "菜单语言" },
	{ "Lingua audio", "Audio language", "Idioma del audio", "Langue audio", "Audiosprache", "音声言語", "音频语言" },
	{ "Ritardo audio", "Audio delay", "Retardo de audio", "D\351calage audio", "Audioverz\366gerung", "音声の遅延", "音频延迟" },
	{ "Interlacciato", "Interlaced", "Entrelazado", "Entrelac\351", "Interlaced", "インターレース", "隔行扫描" },
	{ "Si (ideale per CRT)", "Yes (best for CRT)", "S\355 (ideal para CRT)", "Oui (id\351al pour CRT)", "Ja (ideal f\374r CRT)", "はい (CRT向け)", "是 (适合CRT)" },
	{ "Predefinita", "Default", "Predeterminado", "Par d\351faut", "Standard", "標準", "默认" },
	{ "Predefiniti", "Default", "Predeterminados", "Par d\351faut", "Standard", "標準", "默认" },
	{ "Spenti", "Off", "Desactivados", "D\351sactiv\351s", "Aus", "オフ", "关闭" },
	{ "Italiano", "Italian", "Italiano", "Italien", "Italienisch", "イタリア語", "意大利语" },
	{ "Inglese", "English", "Ingl\351s", "Anglais", "Englisch", "英語", "英语" },
	{ "Francese", "French", "Franc\351s", "Fran\347ais", "Franz\366sisch", "フランス語", "法语" },
	{ "Tedesco", "German", "Alem\341n", "Allemand", "Deutsch", "ドイツ語", "德语" },
	{ "Spagnolo", "Spanish", "Espa\361ol", "Espagnol", "Spanisch", "スペイン語", "西班牙语" },
	{ "Giapponese", "Japanese", "Japon\351s", "Japonais", "Japanisch", "日本語", "日语" },
	{ "A apre Regola CRT", "A opens CRT Adjust", "A abre Ajuste CRT", "A ouvre R\351glage CRT", "A \366ffnet CRT-Einstellung", "A でCRT調整を開く", "A 打开CRT调整" },
	{ "Subito dopo il salvataggio", "At once after saving", "Al guardar", "D\350s l'enregistrement", "Sofort nach dem Speichern", "保存後すぐ有効", "保存后立即生效" },
	{ "Vale dal prossimo video", "From the next video", "Desde el pr\363ximo v\355deo", "\300 partir de la prochaine vid\351o", "Ab dem n\344chsten Video", "次の動画から有効", "下一个视频起生效" },
	{ "A Salva  B Annulla", "A Save  B Cancel", "A Guardar  B Cancelar", "A Enregistrer  B Annuler", "A Speichern  B Abbruch", "A 保存  B キャンセル", "A 保存  B 取消" },
	{ "Si", "Yes", "S\355", "Oui", "Ja", "はい", "是" },
	{ "Applica", "Apply", "Aplicar", "Appliquer", "Anwenden", "適用", "应用" },
	{ "No", "No", "No", "Non", "Nein", "いいえ", "否" },
	{ "Menu", "Menu", "Men\372", "Menu", "Men\374", "メニュー", "菜单" },
	{ "MENU", "MENU", "MEN\332", "MENU", "MEN\334", "メニュー", "菜单" },
	{ "Audio Stereo", "Audio Stereo", "Audio est\351reo", "Audio st\351r\351o", "Audio Stereo", "ステレオ", "立体声" },
	{ "Stereo", "Stereo", "Est\351reo", "St\351r\351o", "Stereo", "Stereo", "Stereo" },
};

__attribute__((format_arg(1)))
static const char *TR(const char *it)
{
	int l = it ? lang_id() : LANG_IT;
	if (l == LANG_IT) return it;
	for (size_t i = 0; i < sizeof(tr_table) / sizeof(tr_table[0]); i++)
		if (!strcmp(tr_table[i][0], it)) return tr_table[i][l];
	return it;
}

// TR() for the audio screen (its font draws ASCII and Latin-1 only):
// English in place of Japanese and Chinese.
__attribute__((format_arg(1)))
static const char *TRA(const char *it)
{
	int l = it ? lang_id() : LANG_IT;
	if (l != LANG_JA && l != LANG_ZH) return TR(it);
	for (size_t i = 0; i < sizeof(tr_table) / sizeof(tr_table[0]); i++)
		if (!strcmp(tr_table[i][0], it)) return tr_table[i][LANG_EN];
	return it;
}

#define RAW_SECTOR 2352
#define FORM2_DATA 2324
#define READ_BATCH 32
#define VCD_INFO_LBA 150
#define MAX_TRACKS 99

static volatile sig_atomic_t quit_requested = 0;

static int console_fd = -1; // see console_take

// Last step reached, reported if the player crashes (see on_crash).
static const char *volatile stage = "start";
#define STAGE(name) do { stage = (name); fprintf(stderr, "vcd_player: %s\n", stage); } while (0)

static void on_crash(int sig, siginfo_t *info, void *ctx)
{
	char msg[200];
	unsigned long pc = 0, lr = 0;
#if defined(__arm__)
	ucontext_t *uc = (ucontext_t *)ctx;
	pc = uc->uc_mcontext.arm_pc;
	lr = uc->uc_mcontext.arm_lr;
#else
	(void)ctx;
#endif
	int n = snprintf(msg, sizeof(msg), "vcd_player: crashed (signal %d) during: %s pc=%08lx lr=%08lx addr=%p\n",
		sig, stage, pc, lr, info ? info->si_addr : NULL);
	if (n > 0 && write(2, msg, n) < 0) n = 0;
	if (console_fd >= 0) ioctl(console_fd, KDSETMODE, KD_TEXT);
	_exit(128 + sig);
}

// The Linux console of the screen (tty2 while a script runs) shares the
// frame buffer with the player: it drew the controller keys it received as
// text over the picture, and redrew its own text over it when it blanked
// or when the screen mode changed. The player puts it in graphics mode
// (the console stops drawing) without echo for as long as it runs.
static struct termios console_tio;
static int console_tio_ok;

static void console_release(void)
{
	if (console_fd < 0) return;
	tcflush(console_fd, TCIFLUSH); // the keys pressed meanwhile are not for the shell
	if (console_tio_ok) tcsetattr(console_fd, TCSANOW, &console_tio);
	ioctl(console_fd, KDSETMODE, KD_TEXT);
	close(console_fd);
	console_fd = -1;
}

static void console_take(void)
{
	if (console_fd >= 0 || getenv("MC_TEST")) return;
	console_fd = open("/dev/tty0", O_RDWR | O_NOCTTY | O_CLOEXEC);
	if (console_fd < 0) return;
	console_tio_ok = !tcgetattr(console_fd, &console_tio);
	if (console_tio_ok)
	{
		struct termios t = console_tio;
		t.c_lflag &= ~(ECHO | ECHONL | ICANON);
		tcsetattr(console_fd, TCSANOW, &t);
	}
	if (ioctl(console_fd, KDSETMODE, KD_GRAPHICS)) fprintf(stderr, "vcd_player: console graphics mode not set (%s)\n", strerror(errno));
	atexit(console_release);
}

static void on_signal(int sig)
{
	char msg[48];
	int n = snprintf(msg, sizeof(msg), "vcd_player: signal %d, closing\n", sig);
	if (n > 0 && write(2, msg, n) < 0) n = 0;
	quit_requested = 1;
}

// ---------------------------------------------------------------------------
// Optical drive access
// ---------------------------------------------------------------------------

typedef struct
{
	int start;
	int end; // exclusive
	int data;
} track_t;

static int cd_fd = -1;
static track_t tracks[MAX_TRACKS + 1];
static int track_first = 0, track_last = 0;

static int open_drive(const char *dev)
{
	if (dev && *dev) return open(dev, O_RDONLY | O_NONBLOCK | O_CLOEXEC);

	for (int i = 0; i < 8; i++)
	{
		char path[32];
		snprintf(path, sizeof(path), "/dev/sr%d", i);
		int fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
		if (fd >= 0) return fd;
	}
	return -1;
}

static int read_toc(void)
{
	struct cdrom_tochdr hdr;
	if (ioctl(cd_fd, CDROMREADTOCHDR, &hdr)) return -1;
	track_first = hdr.cdth_trk0;
	track_last = hdr.cdth_trk1;
	if (track_first < 1 || track_last > MAX_TRACKS || track_first > track_last) return -1;

	for (int t = track_first; t <= track_last + 1; t++)
	{
		struct cdrom_tocentry e;
		memset(&e, 0, sizeof(e));
		e.cdte_track = (t > track_last) ? CDROM_LEADOUT : t;
		e.cdte_format = CDROM_LBA;
		if (ioctl(cd_fd, CDROMREADTOCENTRY, &e)) return -1;
		int idx = (t > track_last) ? 0 : t;
		tracks[idx].start = e.cdte_addr.lba;
		tracks[idx].data = (e.cdte_ctrl & CDROM_DATA_TRACK) != 0;
	}

	for (int t = track_first; t <= track_last; t++)
	{
		tracks[t].end = (t < track_last) ? tracks[t + 1].start : tracks[0].start;
	}
	return 0;
}

// READ CD (0xBE) returning full 2352-byte sectors of any type.
static int read_raw_sg(int lba, int count, uint8_t *dst)
{
	uint8_t cdb[12] = { 0xBE, 0 };
	uint8_t sense[32];
	sg_io_hdr_t io;

	cdb[2] = (lba >> 24) & 0xFF;
	cdb[3] = (lba >> 16) & 0xFF;
	cdb[4] = (lba >> 8) & 0xFF;
	cdb[5] = lba & 0xFF;
	cdb[6] = (count >> 16) & 0xFF;
	cdb[7] = (count >> 8) & 0xFF;
	cdb[8] = count & 0xFF;
	cdb[9] = 0xF8; // sync + all headers + user data + EDC/ECC

	memset(&io, 0, sizeof(io));
	io.interface_id = 'S';
	io.cmd_len = sizeof(cdb);
	io.cmdp = cdb;
	io.dxfer_direction = SG_DXFER_FROM_DEV;
	io.dxferp = dst;
	io.dxfer_len = count * RAW_SECTOR;
	io.sbp = sense;
	io.mx_sb_len = sizeof(sense);
	io.timeout = 10000;

	if (ioctl(cd_fd, SG_IO, &io) < 0) return -1;
	if ((io.info & SG_INFO_OK_MASK) != SG_INFO_OK) return -1;
	return 0;
}

// Fallback for bridges that reject SG_IO pass-through.
static int read_raw_ioctl(int lba, uint8_t *dst)
{
	union
	{
		struct cdrom_msf msf;
		uint8_t buf[CD_FRAMESIZE_RAW];
	} u;
	int a = lba + CD_MSF_OFFSET;
	memset(&u, 0, sizeof(u));
	u.msf.cdmsf_min0 = a / (CD_SECS * CD_FRAMES);
	u.msf.cdmsf_sec0 = (a / CD_FRAMES) % CD_SECS;
	u.msf.cdmsf_frame0 = a % CD_FRAMES;
	if (ioctl(cd_fd, CDROMREADRAW, &u)) return -1;
	memcpy(dst, u.buf, RAW_SECTOR);
	return 0;
}

// Tests (MediaCenter's MC_TEST): sectors from a raw 2352-byte image file.
static int img_fd = -1;

static int read_raw(int lba, int count, uint8_t *dst)
{
	if (img_fd >= 0)
	{
		ssize_t len = (ssize_t)count * RAW_SECTOR;
		ssize_t n = pread(img_fd, dst, len, (off_t)lba * RAW_SECTOR);
		if (n < 0) n = 0;
		if (n < len) memset(dst + n, 0, len - n);
		return 0;
	}
	for (int attempt = 0; attempt < 3 && !quit_requested; attempt++)
	{
		if (!read_raw_sg(lba, count, dst)) return 0;
	}

	for (int i = 0; i < count; i++)
	{
		if (read_raw_ioctl(lba + i, dst + i * RAW_SECTOR)) memset(dst + i * RAW_SECTOR, 0, RAW_SECTOR);
	}
	return 0;
}

// Returns the user data of a raw sector and its length.
static const uint8_t *sector_payload(const uint8_t *raw, int *len)
{
	switch (raw[15])
	{
	case 1:
		*len = 2048;
		return raw + 16;
	case 2:
		// Mode 2 XA: sub-header byte 2 bit 5 selects Form 2.
		*len = (raw[18] & 0x20) ? FORM2_DATA : 2048;
		return raw + 24;
	default:
		*len = 0;
		return raw;
	}
}

static const char *detect_vcd_kind(void)
{
	uint8_t raw[RAW_SECTOR];
	int len = 0;
	if (read_raw(VCD_INFO_LBA, 1, raw)) return NULL;
	const uint8_t *p = sector_payload(raw, &len);
	if (len < 8) return NULL;
	if (!memcmp(p, "VIDEO_CD", 8)) return "Video CD";
	if (!memcmp(p, "SUPERVCD", 8)) return "Super Video CD";
	if (!memcmp(p, "HQ-VCD  ", 8)) return "HQ Video CD";
	return NULL;
}

// ---------------------------------------------------------------------------
// MPEG stream feed
// ---------------------------------------------------------------------------

// Each track is presented to pl_mpeg as a seekable file made of the 2324-byte
// user data of its sectors (Form 1 sectors are padded with zeros). Seeking lets
// pl_mpeg find the duration, jump to a time (chapters, fast forward/rewind)
// and resynchronise audio after a jump.
typedef struct
{
	int start;   // first sector of the stream (a track or a menu segment)
	int end;     // exclusive
	size_t pos;  // stream offset of the next byte to load
	size_t size; // stream size of the whole track
	uint8_t raw[READ_BATCH * RAW_SECTOR];
	uint8_t block[FORM2_DATA];
} feed_t;

static void sector_block(const uint8_t *raw, uint8_t *block)
{
	int len = 0;
	const uint8_t *p = sector_payload(raw, &len);
	if (len) memcpy(block, p, len);
	if (len < FORM2_DATA) memset(block + len, 0, FORM2_DATA - len);
}

static void feed_load(plm_buffer_t *buf, void *user)
{
	feed_t *f = (feed_t *)user;

	if (buf->discard_read_bytes) plm_buffer_discard_read_bytes(buf);

	size_t room = buf->capacity - buf->length;
	if (f->pos >= f->size || quit_requested)
	{
		buf->has_ended = TRUE;
		return;
	}
	if (!room) return;

	int first = (int)(f->pos / FORM2_DATA);
	int count = (f->end - f->start) - first;
	if (count > READ_BATCH) count = READ_BATCH;
	int need = (int)((room + f->pos % FORM2_DATA + FORM2_DATA - 1) / FORM2_DATA);
	if (count > need) count = need;
	if (count <= 0)
	{
		buf->has_ended = TRUE;
		return;
	}

	read_raw(f->start + first, count, f->raw);
	for (int i = 0; i < count && room; i++)
	{
		sector_block(f->raw + i * RAW_SECTOR, f->block);
		size_t off = f->pos % FORM2_DATA;
		size_t n = FORM2_DATA - off;
		if (n > room) n = room;
		memcpy(buf->bytes + buf->length, f->block + off, n);
		buf->length += n;
		room -= n;
		f->pos += n;
	}
}

static void feed_seek(plm_buffer_t *buf, size_t offset, void *user)
{
	(void)buf;
	feed_t *f = (feed_t *)user;
	f->pos = offset < f->size ? offset : f->size;
}

static size_t feed_tell(plm_buffer_t *buf, void *user)
{
	(void)buf;
	return ((feed_t *)user)->pos;
}

// ---------------------------------------------------------------------------
// Framebuffer output
// ---------------------------------------------------------------------------

static uint8_t *fb_mem = NULL;
static size_t fb_len = 0;
static int fb_w, fb_h, fb_stride, fb_bgr;
static uint8_t *frame_rgb = NULL;
static uint32_t *line_buf = NULL;
static int *x_map = NULL;
static int dst_x, dst_y, dst_w, dst_h, src_w, src_h;
// MiSTer MediaCenter: framebuffer in YUV 4:2:2 (16 bits per pixel, bytes
// Y0 U Y1 V) that the menu core converts, drawn by fb_present_yuv.
static int fb_yuv = 0;
static void (*fb_present_yuv)(void) = NULL;

// Black, also in YUV (Y 16, U and V 128).
static void fb_blank(uint8_t *mem, size_t len)
{
	if (!fb_yuv)
	{
		memset(mem, 0, len);
		return;
	}
	uint32_t *p = (uint32_t *)mem;
	for (size_t i = 0; i < len / 4; i++) p[i] = 0x80108010u;
}

// Physical address of the framebuffer (MiSTer MediaCenter's zero-copy), 0 unknown.
static unsigned long fb_phys;

static int fb_open(void)
{
	int fd = open("/dev/fb0", O_RDWR | O_CLOEXEC);
	if (fd < 0) return -1;

	struct fb_var_screeninfo var;
	struct fb_fix_screeninfo fix;
	if (ioctl(fd, FBIOGET_VSCREENINFO, &var) || ioctl(fd, FBIOGET_FSCREENINFO, &fix) ||
		var.bits_per_pixel != (fb_yuv ? 16u : 32u))
	{
		close(fd);
		return -1;
	}

	fb_w = var.xres;
	fb_h = var.yres;
	fb_stride = fix.line_length;
	fb_bgr = var.red.offset == 16; // byte order B,G,R,A in memory
	fb_len = (size_t)fb_stride * fb_h;
	fb_phys = (fix.smem_start >= 0x20000000UL && fix.smem_start < 0x40000000UL) ? fix.smem_start : 0;
	fprintf(stderr, "vcd_player: fb %dx%d stride %d bpp %d smem %u red.offset %d\n",
		fb_w, fb_h, fb_stride, var.bits_per_pixel, fix.smem_len, var.red.offset);
	// Never touch memory beyond what the driver reports for the framebuffer.
	if (fix.smem_len && fb_len > fix.smem_len)
	{
		fb_h = fix.smem_len / fb_stride;
		fb_len = (size_t)fb_stride * fb_h;
	}
	if (!fb_w || !fb_h || fb_stride < fb_w * (fb_yuv ? 2 : 4))
	{
		close(fd);
		return -1;
	}
	fb_mem = (uint8_t *)mmap(NULL, fb_len, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	close(fd);
	if (fb_mem == MAP_FAILED)
	{
		fb_mem = NULL;
		return -1;
	}

	fb_blank(fb_mem, fb_len);
	return 0;
}

static int have_frame = 0;

// Display aspect ratio of the picture. Video CD pictures are 4:3 regardless of
// the PAL/NTSC storage size; MediaCenter sets it per file.
static double fb_aspect = 4.0 / 3.0;
static double fb_layout_aspect = 0;
// Shape of a framebuffer pixel on screen (width / height): not 1 when the
// scaler stretches the framebuffer, as MediaCenter does for DVD pictures.
static double fb_par = 1.0;

// On-screen controls: a band at the bottom of the screen, blended over the
// picture. ovl_a is the coverage and ovl_v the grey level of each pixel.
static int ovl_y = 0, ovl_h = 0, ovl_shown = 0;
static int ovl_cap = 0, osd_ovl_y = 0, osd_ovl_h = 0; // the buffers' lines, the controls' band
static uint8_t *ovl_a = NULL, *ovl_v = NULL;
static unsigned ovl_gen; // counts the changes of ovl_a and ovl_v
static uint32_t *full_line = NULL;

static void fb_layout(int w, int h)
{
	double aspect = fb_aspect / fb_par; // in framebuffer pixels
	if (w == src_w && h == src_h && aspect == fb_layout_aspect) return;
	src_w = w;
	src_h = h;
	fb_layout_aspect = aspect;

	dst_h = fb_h;
	dst_w = (int)(fb_h * aspect + 0.5);
	if (dst_w > fb_w)
	{
		dst_w = fb_w;
		dst_h = (int)(fb_w / aspect + 0.5);
	}
	dst_x = (fb_w - dst_w) / 2;
	dst_y = (fb_h - dst_h) / 2;

	free(frame_rgb);
	free(line_buf);
	free(x_map);
	// 64-byte aligned: FFmpeg's NEON colour conversion (MediaCenter) stores
	// with 128-bit alignment hints and faults on a plain malloc block.
	frame_rgb = NULL;
	if (posix_memalign((void **)&frame_rgb, 64, (size_t)w * h * 4)) frame_rgb = NULL;
	// The converters leave the alpha byte alone: set it once, so rows can go
	// to the framebuffer as they are.
	if (frame_rgb) memset(frame_rgb, 0xFF, (size_t)w * h * 4);
	line_buf = (uint32_t *)malloc((size_t)dst_w * 4);
	x_map = (int *)malloc((size_t)dst_w * sizeof(int));
	for (int x = 0; x < dst_w; x++) x_map[x] = x * w / dst_w;

	fb_blank(fb_mem, fb_len);
}

static inline uint32_t blend_px(uint32_t px, uint8_t v, uint8_t a)
{
	uint32_t ia = 255 - a, va = (uint32_t)v * a + 128;
	uint32_t c0 = (px & 0xFF) * ia + va;
	uint32_t c1 = ((px >> 8) & 0xFF) * ia + va;
	uint32_t c2 = ((px >> 16) & 0xFF) * ia + va;
	// x / 255 without a division
	c0 = (c0 + (c0 >> 8)) >> 8;
	c1 = (c1 + (c1 >> 8)) >> 8;
	c2 = (c2 + (c2 >> 8)) >> 8;
	return 0xFF000000u | (c2 << 16) | (c1 << 8) | c0;
}

// Scaled video line for framebuffer row y, or NULL outside the picture.
static const uint32_t *video_line(int y, int *prev_sy)
{
	if (!have_frame || !frame_rgb || !line_buf || y < dst_y || y >= dst_y + dst_h) return NULL;
	// Picture as big as its place on screen (MediaCenter's native frame
	// buffer): its rows are copied straight, with no per-pixel work.
	static int slow_draw = -1;
	if (slow_draw < 0) slow_draw = getenv("MC_SLOWDRAW") != NULL;
	if (!slow_draw && dst_w == src_w && dst_h == src_h)
		return (const uint32_t *)(frame_rgb + (size_t)(y - dst_y) * src_w * 4);
	// Source position in 1/256 of a line. A screen row that falls between two
	// picture lines shows their average: with plain line repetition some
	// lines appear twice as thick and edges get a visible stair pattern.
	int pos = (int)(((int64_t)(y - dst_y) * src_h * 256 + 128) / dst_h) - 128;
	if (pos < 0) pos = 0;
	int sy = pos >> 8, frac = pos & 255;
	int mix = frac >= 64 && frac < 192 && sy + 1 < src_h;
	if (!mix && frac >= 192 && sy + 1 < src_h) sy++;
	int key = sy * 2 + mix;
	if (key != *prev_sy)
	{
		const uint32_t *src = (const uint32_t *)(frame_rgb + (size_t)sy * src_w * 4);
		if (mix)
		{
			const uint32_t *nxt = src + src_w;
			for (int x = 0; x < dst_w; x++)
			{
				uint32_t p = src[x_map[x]], q = nxt[x_map[x]];
				line_buf[x] = ((p & q) + (((p ^ q) & 0xFEFEFEFEu) >> 1)) | 0xFF000000u;
			}
		}
		else
		{
			for (int x = 0; x < dst_w; x++) line_buf[x] = src[x_map[x]] | 0xFF000000u;
		}
		*prev_sy = key;
	}
	return line_buf;
}

// Draws the last decoded picture and, in the bottom band, the controls.
static void fb_present(void)
{
	if (!fb_mem) return;
	if (fb_yuv && fb_present_yuv)
	{
		fb_present_yuv();
		return;
	}
	int prev_sy = -1;
	for (int y = 0; y < fb_h; y++)
	{
		const uint32_t *line = video_line(y, &prev_sy);
		uint8_t *row = fb_mem + (size_t)y * fb_stride;

		if (y >= ovl_y && full_line)
		{
			// Bottom band: always rewrite the whole row so the controls also
			// disappear from the black borders when they are hidden.
			memset(full_line, 0, (size_t)fb_w * 4);
			if (line) memcpy(full_line + dst_x, line, (size_t)dst_w * 4);
			if (ovl_shown)
			{
				const uint8_t *a = ovl_a + (size_t)(y - ovl_y) * fb_w;
				const uint8_t *v = ovl_v + (size_t)(y - ovl_y) * fb_w;
				for (int x = 0; x < fb_w; x++)
				{
					if (a[x]) full_line[x] = blend_px(full_line[x], v[x], a[x]);
				}
			}
			memcpy(row, full_line, (size_t)fb_w * 4);
		}
		else if (line)
		{
			memcpy(row + (size_t)dst_x * 4, line, (size_t)dst_w * 4);
		}
	}
}

static void fb_draw(plm_frame_t *frame)
{
	fb_layout(frame->width, frame->height);
	if (!frame_rgb || !line_buf || !x_map) return;

	if (fb_bgr) plm_frame_to_bgra(frame, frame_rgb, src_w * 4);
	else plm_frame_to_rgba(frame, frame_rgb, src_w * 4);
	have_frame = 1;
	fb_present();
}

// ---------------------------------------------------------------------------
// On-screen controls
// ---------------------------------------------------------------------------

#include "vcd_font.h"
#include "vcd_font_latin1.h"

// The glyph of a byte: ASCII from vcd_font, the accented letters of Latin-1
// from vcd_font_latin1; other bytes as before (their low 7 bits).
static const unsigned char *vcd_glyph(unsigned char c)
{
	if (c >= 0xA0)
	{
		const unsigned char *g = vcd_font_latin1[c - 0xA0];
		for (int i = 0; i < 8; i++)
			if (g[i]) return g;
	}
	return vcd_font[c & 0x7F];
}

// Japanese and Chinese characters (vcd_font_cjk.h): a box of 12x12 units of
// the 8x8 grid, starting 2 units above the 8x8 glyphs, 12 units across.
#include "vcd_font_cjk.h"
#define CJK_W 12

// Index in vcd_font_cjk.h of the character whose UTF-8 bytes (always 3)
// start s, or -1. Latin-1 text never has an accented letter from 0xE0 to
// 0xEF followed by two bytes from 0x80 to 0xBF, so it is not taken for one.
static int cjk_char(const char *s)
{
	const unsigned char *p = (const unsigned char *)s;
	if ((p[0] & 0xF0) != 0xE0 || (p[1] & 0xC0) != 0x80 || (p[2] & 0xC0) != 0x80) return -1;
	unsigned cp = (p[0] & 0x0F) << 12 | (p[1] & 0x3F) << 6 | (p[2] & 0x3F);
	int lo = 0, hi = CJK_N - 1;
	while (lo <= hi)
	{
		int m = (lo + hi) / 2;
		if (cjk_cp[m] == cp) return m;
		if (cjk_cp[m] < cp) lo = m + 1;
		else hi = m - 1;
	}
	return -1;
}

static int cjk_lang(void) { return lang_id() == LANG_JA || lang_id() == LANG_ZH; }

// Draws character i in a box w pixels wide and h tall with fill(x, y, w, h,
// c), Chinese shapes when the menus are in Chinese, Japanese ones otherwise:
// from the table of vcd_font_cjk.h made for that size, or else from the one
// nearest in size, a pixel of the box set when any pixel it covers is.
static void cjk_draw(int i, int x, int y, int w, int h, void (*fill)(int, int, int, int, uint32_t), uint32_t c)
{
	const cjk_size_t *t = &cjk_sizes[0];
	int best = 1 << 30;
	for (size_t k = 0; k < sizeof(cjk_sizes) / sizeof(cjk_sizes[0]); k++)
	{
		int d = abs(cjk_sizes[k].w - w) + abs(cjk_sizes[k].h - h);
		if (d < best) { best = d; t = &cjk_sizes[k]; }
	}
	int sw = t->w, sh = t->h, bpr = (sw + 7) / 8;
	const unsigned char *g = (lang_id() == LANG_ZH ? t->zh : t->ja) + (size_t)i * bpr * sh;
	for (int r = 0; r < h; r++)
	{
		int y0 = r * sh / h, y1 = (r + 1) * sh / h;
		if (y1 <= y0) y1 = y0 + 1;
		int run = -1;
		for (int col = 0; col <= w; col++)
		{
			int on = 0;
			if (col < w)
			{
				int x0 = col * sw / w, x1 = (col + 1) * sw / w;
				if (x1 <= x0) x1 = x0 + 1;
				for (int yy = y0; yy < y1 && !on; yy++)
					for (int xx = x0; xx < x1 && !on; xx++)
						on = (g[yy * bpr + xx / 8] >> (7 - xx % 8)) & 1;
			}
			if (on && run < 0) run = col;
			if (!on && run >= 0) { fill(x + run, y + r, col - run, 1, c); run = -1; }
		}
	}
}

// Glyphs of a text: 8x8 ones (ASCII and Latin-1 bytes) in *n8, Japanese and
// Chinese characters in *n12.
static void text_glyphs(const char *s, int *n8, int *n12)
{
	*n8 = *n12 = 0;
	while (*s)
	{
		if (cjk_char(s) >= 0) { (*n12)++; s += 3; }
		else { (*n8)++; s++; }
	}
}

// Cuts s to at most cells cells of 8 units (a Japanese or Chinese character
// takes one and a half) at a character boundary.
static void text_cut(char *s, int cells)
{
	int half = 0;
	char *p = s;
	while (*p)
	{
		int k = cjk_char(p) >= 0 ? 3 : 1, u = k == 3 ? 3 : 2;
		if (half + u > 2 * cells) break;
		half += u;
		p += k;
	}
	*p = 0;
}

#define OSD_TIMEOUT 10.0

// Sizes of the controls, in pixels of the frame buffer. "ui" is the unit
// across (1 for 640 wide, 2 for 1280, 3 for 1920); the 8x8 glyphs are drawn
// at sx2/2 pixels across and sy2/2 lines down per glyph pixel. A frame buffer
// of TV lines (a DVD's own 720x576 or 720x480, shown 1:1 on a CRT) gets
// larger glyphs, at least two lines per glyph line: a white stroke one line
// tall is in one field of the interlaced picture only and flickers.
static int ui = 1;
static int sx2 = 2, sy2 = 2;
static int legend_rows = 1; // the legend may take two rows
#define SX(n) ((n) * sx2 / 2)
#define SY(n) ((n) * sy2 / 2)

static void ovl_px(int x, int y, uint8_t v, uint8_t a)
{
	if (x < 0 || x >= fb_w || y < 0 || y >= ovl_h || !a) return;
	size_t i = (size_t)y * fb_w + x;
	unsigned da = ovl_a[i];
	unsigned under = da * (255 - a) / 255;
	unsigned ra = a + under;
	ovl_v[i] = (uint8_t)((v * a + ovl_v[i] * under) / ra);
	ovl_a[i] = (uint8_t)ra;
}

static void ovl_rect(int x, int y, int w, int h, uint8_t v, uint8_t a)
{
	for (int j = 0; j < h; j++)
		for (int i = 0; i < w; i++) ovl_px(x + i, y + j, v, a);
}

// Outline: tx pixels thick on the sides, ty lines at the top and bottom.
static void ovl_frame(int x, int y, int w, int h, int tx, int ty, uint8_t v, uint8_t a)
{
	ovl_rect(x + tx, y, w - 2 * tx, ty, v, a);
	ovl_rect(x + tx, y + h - ty, w - 2 * tx, ty, v, a);
	ovl_rect(x, y, tx, h, v, a);
	ovl_rect(x + w - tx, y, tx, h, v, a);
}

#define TEXT_A 235
#define SHADE_A 120
#define GLYPH_W 8

static int text_width(const char *s)
{
	int n8, n12;
	text_glyphs(s, &n8, &n12);
	return n8 * SX(GLYPH_W) + n12 * SX(CJK_W);
}

static void ovl_fill(int x, int y, int w, int h, uint32_t c) { ovl_rect(x, y, w, h, c & 0xFF, c >> 8); }

static void ovl_glyphs(int x, int y, const char *s, uint8_t v, uint8_t a)
{
	for (; *s; s++, x += SX(GLYPH_W))
	{
		int k = cjk_char(s);
		if (k >= 0)
		{
			cjk_draw(k, x, y - SY(2), SX(CJK_W), SY(CJK_W), ovl_fill, v | (uint32_t)a << 8);
			x += SX(CJK_W) - SX(GLYPH_W);
			s += 2;
			continue;
		}
		const unsigned char *g = vcd_glyph((unsigned char)*s);
		for (int c = 0; c < 8; c++)
			for (int r = 0; r < 8; r++)
				if ((g[c] >> r) & 1)
					ovl_rect(x + SX(c), y + SY(r), SX(c + 1) - SX(c), SY(r + 1) - SY(r), v, a);
	}
}

// Shadow offset: about half a glyph pixel, at least one pixel and one line.
static int shadow_x(void) { int d = SX(1) / 2; return d < 1 ? 1 : d; }
static int shadow_y(void) { int d = SY(1) / 2; return d < 1 ? 1 : d; }

// White text with a soft dark shadow so it stays readable on bright scenes.
static int ovl_text(int x, int y, const char *s)
{
	ovl_glyphs(x + shadow_x(), y + shadow_y(), s, 0, SHADE_A);
	ovl_glyphs(x, y, s, 255, TEXT_A);
	return x + text_width(s);
}

// Filled triangle w pixels wide and h lines tall, pointing right (dir > 0)
// or left.
static void ovl_triangle(int x, int y, int w, int h, int dir, uint8_t v, uint8_t a)
{
	for (int i = 0; i < w; i++)
	{
		int col = dir > 0 ? i : w - 1 - i;
		int half = (w - i) * h / (2 * w);
		ovl_rect(x + col, y + h / 2 - half, 1, 2 * half, v, a);
	}
}

enum { ST_PLAY, ST_PAUSE, ST_STOP, ST_FF, ST_REW };

// The state icons are one glyph tall (8 glyph pixels) and 6 glyph pixels
// across per triangle.
static int icon_width(int state)
{
	switch (state)
	{
	case ST_FF:
	case ST_REW: return 2 * SX(6);
	default: return SX(6);
	}
}

static void ovl_icon(int x, int y, int state, uint8_t v, uint8_t a)
{
	int w = SX(6), h = SY(8);
	switch (state)
	{
	case ST_PLAY: ovl_triangle(x, y, w, h, 1, v, a); break;
	case ST_PAUSE:
		ovl_rect(x, y, w / 3, h, v, a);
		ovl_rect(x + w - w / 3, y, w / 3, h, v, a);
		break;
	case ST_STOP: ovl_rect(x, y + (h - SY(6)) / 2, w, SY(6), v, a); break;
	case ST_FF:
		ovl_triangle(x, y, w, h, 1, v, a);
		ovl_triangle(x + w, y, w, h, 1, v, a);
		break;
	case ST_REW:
		ovl_triangle(x, y, w, h, -1, v, a);
		ovl_triangle(x + w, y, w, h, -1, v, a);
		break;
	}
}

static void icon_with_shadow(int x, int y, int state)
{
	ovl_icon(x + shadow_x(), y + shadow_y(), state, 0, SHADE_A);
	ovl_icon(x, y, state, 255, TEXT_A);
}

// Button name in an outlined box followed by its action.
#define LEGEND_H (SY(8) + 2 * SY(3))
static int legend_item(int x, int y, const char *button, const char *label, int draw)
{
	int padx = SX(3), pady = SY(3);
	label = TR(label);
	int bw = text_width(button) + 2 * padx;
	int bh = LEGEND_H;
	if (draw)
	{
		int tx = SX(1) < 1 ? 1 : SX(1), ty = SY(1) < 1 ? 1 : SY(1);
		ovl_frame(x + 1, y + 1, bw, bh, tx, ty, 0, SHADE_A / 2);
		ovl_rect(x, y, bw, bh, 255, 40);
		ovl_frame(x, y, bw, bh, tx, ty, 255, 190);
		ovl_text(x + padx, y + pady, button);
		ovl_text(x + bw + SX(3), y + pady, label);
	}
	return bw + SX(3) + text_width(label);
}

typedef const char *const legend_t[2];

// Playback; the "Y Menu" item is only shown when the disc has menus.
static legend_t legend_play[] =
{
	{ "START", "Play" },
	{ "SELECT", "Pausa" },
	{ "B", "Stop" },
	{ "\x10 \x11", "Capitolo" },
	{ "L", "\x10\x10" },
	{ "R", "\x11\x11" },
	{ "\x12 \x13", "Audio" },
	{ "X", "Esci" },
	{ "Y", "Menu" },
};

// Video CD 2.0 menu (selection list).
static legend_t legend_menu[] =
{
	{ "\x12 \x13", "Scelta" },
	{ "A", "Conferma" },
	{ "\x10 \x11", "Pagina" },
	{ "Y", "Indietro" },
	{ "B", "Stop" },
	{ "X", "Esci" },
};

// Columns of the frame buffer hidden at each side of a CRT. There the
// picture is 720 dots wide (plus Larghezza of Regola CRT) and the red border
// of Regola CRT, set to the edges of the screen, is 80 dots narrower: the
// commands and the status line stay inside it, with a small gap.
static int safe_x(void)
{
	const char *e = getenv("MC_CRT_HSIZE");
	int h = e ? atoi(e) : 0;
	if (h < -16) h = -16;
	if (h > 15) h = 15;
	return fb_w * 40 / (720 + 8 * h) + SX(8);
}

// One row of button items, centred, spread up to a maximum gap.
static void legend_one_row(int y, legend_t *legend, int n)
{
	int total = 0;
	for (int i = 0; i < n; i++) total += legend_item(0, 0, legend[i][0], legend[i][1], 0);
	int avail = fb_w - 2 * safe_x();
	int gap = n > 1 ? (avail - total) / (n - 1) : 0;
	if (gap > SX(14)) gap = SX(14);
	if (gap < SX(2)) gap = SX(2);
	int x = (fb_w - (total + gap * (n - 1))) / 2;
	for (int i = 0; i < n; i++) x += legend_item(x, y, legend[i][0], legend[i][1], 1) + gap;
}

// The legend row ending at y + LEGEND_H; with two rows available and a
// legend too wide for one, the first half goes on the row above.
static void legend_row(int y, legend_t *legend, int n)
{
	int total = 0;
	for (int i = 0; i < n; i++) total += legend_item(0, 0, legend[i][0], legend[i][1], 0) + SX(2);
	if (legend_rows < 2 || n < 2 || total <= fb_w - 2 * safe_x())
	{
		legend_one_row(y, legend, n);
		return;
	}
	int first = (n + 1) / 2;
	legend_one_row(y - LEGEND_H - SY(4), legend, first);
	legend_one_row(y, legend + first, n - first);
}

static void format_time(double t, char *out, size_t len)
{
	if (!(t > 0)) t = 0;
	int s = (int)t;
	if (s >= 3600) snprintf(out, len, "%d:%02d:%02d", s / 3600, (s / 60) % 60, s % 60);
	else snprintf(out, len, "%02d:%02d", s / 60, s % 60);
}

typedef struct
{
	int state;
	int confirm_exit;
	double time;
	double duration;
	int chapter;  // 1-based, 0 when unknown
	int chapters;
	int audio_mode; // 0 stereo, 1 left channel, 2 right channel
	int has_menu;   // disc menus: show "Y Menu"
	const char *audio_label; // replaces the channel name when set
	int menu;       // a menu is on screen
	int sel, sel_min, sel_max;
	const char *state_label; // replaces the state name when set
	legend_t *legend;        // replaces the playback legend when set
	int legend_n;
	const char *format_label; // MediaCenter: the format box in place of the legend
	const char *format_button; // its key's label (NULL: Chiudi)
	int live;       // MediaCenter IPTV: a live channel, only the time watched, no bar
} osd_info_t;

static const char *exit_question = "Uscire dal Video CD?";

// Lines of the controls, from the bottom: margin, legend row(s), progress
// bar, status line. Positions are in lines of the frame buffer.
// With two legend rows (large glyphs) the audio and subtitle names get a
// line of their own above the status line, so they are never cut short.
static void osd_positions(int *legend_y, int *bar_y, int *status_y, int *info_y)
{
	*legend_y = fb_h - SY(10) - LEGEND_H;
	int top = *legend_y - (legend_rows > 1 ? LEGEND_H + SY(4) : 0);
	*bar_y = top - SY(10);
	*status_y = *bar_y - SY(6) - SY(8);
	*info_y = legend_rows > 1 ? *status_y - SY(12) : *status_y;
}

static void osd_layout(void)
{
	ui = fb_w / 640;
	if (ui < 1) ui = 1;
	sx2 = sy2 = 2 * ui;
	legend_rows = 1;
	if (fb_w < 1000 && fb_h >= 400)
	{
		// TV lines: glyphs 12 pixels across, 20 lines (576) or 16 (480) tall
		sx2 = 3;
		sy2 = fb_h >= 540 ? 5 : 4;
		legend_rows = 2;
	}
	int legend_y, bar_y, status_y, info_y;
	osd_positions(&legend_y, &bar_y, &status_y, &info_y);
	ovl_y = info_y - SY(4);
	if (ovl_y < 0) ovl_y = 0;
	ovl_h = fb_h - ovl_y;
	// room for a taller band too (the MediaCenter's subtitles, ovl_band)
	ovl_cap = ovl_h > fb_h / 2 ? ovl_h : fb_h / 2;
	ovl_a = (uint8_t *)calloc((size_t)fb_w * ovl_cap, 1);
	ovl_v = (uint8_t *)calloc((size_t)fb_w * ovl_cap, 1);
	ovl_gen++;
	full_line = (uint32_t *)malloc((size_t)fb_w * 4);
	if (!ovl_a || !ovl_v || !full_line) ovl_y = fb_h;
	osd_ovl_y = ovl_y;
	osd_ovl_h = ovl_h;
}

// The band of the layer: from line top to the bottom (at most ovl_cap
// lines), or the controls' band (top < 0).
static void ovl_band(int top)
{
	if (!ovl_cap) return;
	if (top < 0) { ovl_y = osd_ovl_y; ovl_h = osd_ovl_h; return; }
	if (top < fb_h - ovl_cap) top = fb_h - ovl_cap;
	ovl_y = top;
	ovl_h = fb_h - top;
}

// Every line of the controls blended with the next one: their edges are
// then shared by the two fields of an interlaced output (and by the lines
// a scaler keeps), so nothing white flickers on a CRT.
static void ovl_smooth(void)
{
	for (int y = 0; y + 1 < ovl_h; y++)
	{
		uint8_t *a0 = ovl_a + (size_t)y * fb_w, *v0 = ovl_v + (size_t)y * fb_w;
		const uint8_t *a1 = a0 + fb_w, *v1 = v0 + fb_w;
		for (int x = 0; x < fb_w; x++)
		{
			if (a0[x] == a1[x] && v0[x] == v1[x]) continue;
			unsigned p = a0[x] * v0[x] + a1[x] * v1[x];
			unsigned a = a0[x] + a1[x];
			v0[x] = a ? (uint8_t)(p / a) : 0;
			a0[x] = (uint8_t)(a / 2);
		}
	}
}

static void osd_draw(const osd_info_t *info)
{
	int legend_y, bar_y, status_y, info_y;
	osd_positions(&legend_y, &bar_y, &status_y, &info_y);
	legend_y -= ovl_y;
	bar_y -= ovl_y;
	status_y -= ovl_y;
	info_y -= ovl_y;
	int mx = SX(24);
	if (mx < safe_x()) mx = safe_x();
	char buf[64], t1[16], t2[16];

	// A light shade towards the bottom keeps the white readable on bright
	// pictures while leaving the image visible.
	for (int y = 0; y < ovl_h; y++) memset(ovl_a + (size_t)y * fb_w, 100 * y / ovl_h, fb_w);

	int x;
	if (info->menu && !info->confirm_exit)
	{
		// Menu: the current choice, changed with up/down and taken with A.
		x = ovl_text(mx, status_y, TR("MENU"));
		snprintf(buf, sizeof(buf), TR("Scelta: %d"), info->sel);
		x = ovl_text(x + SX(16), status_y, buf);
		snprintf(buf, sizeof(buf), "(%d-%d)", info->sel_min, info->sel_max);
		ovl_text(x + SX(8), status_y, buf);
		legend_row(legend_y, legend_menu, sizeof(legend_menu) / sizeof(legend_menu[0]));
		return;
	}

	// Status line: state icon and name, chapter, audio, time.
	static const char *const names[] = { "PLAY", "PAUSA", "STOP", "AVANTI 10x", "INDIETRO 10x" };
	static const char *const audio[] = { "Audio Stereo", "Audio Sinistro", "Audio Destro" };
	format_time(info->time, t1, sizeof(t1));
	format_time(info->duration, t2, sizeof(t2));
	if (info->live) snprintf(buf, sizeof(buf), "%s", t1);
	else snprintf(buf, sizeof(buf), "%s / %s", t1, t2);
	int time_x = fb_w - mx - text_width(buf);
	ovl_text(time_x, status_y, buf);
	icon_with_shadow(mx, status_y, info->state);
	x = ovl_text(mx + icon_width(info->state) + SX(4), status_y, TR(info->state_label ? info->state_label : names[info->state]));
	if (info->chapters > 0 && info->chapter > 0)
	{
		snprintf(buf, sizeof(buf), TR("Capitolo %d/%d"), info->chapter, info->chapters);
		if (x + SX(16) + text_width(buf) < time_x) x = ovl_text(x + SX(16), status_y, buf);
	}
	if (info->state != ST_STOP)
	{
		const char *al = info->audio_label ? info->audio_label : TR(audio[info->audio_mode % 3]);
		char cut[96];
		snprintf(cut, sizeof(cut), "%s", al);
		int lx = legend_rows > 1 ? mx : x + SX(16);
		int ly = legend_rows > 1 ? info_y : status_y;
		int room = ((legend_rows > 1 ? fb_w - mx : time_x - SX(16)) - lx) / SX(GLYPH_W);
		if (room >= 0) text_cut(cut, room);
		if (room > 0) ovl_text(lx, ly, cut);
	}

	// Progress bar (none for a live channel).
	int bw = info->live ? 0 : fb_w - 2 * mx;
	int bh = SY(3);
	double f = info->duration > 0 ? info->time / info->duration : 0;
	if (f < 0) f = 0;
	if (f > 1) f = 1;
	int fill = (int)(bw * f);
	if (bw)
	{
		ovl_rect(mx + 1, bar_y + 1, bw, bh, 0, SHADE_A / 2);
		ovl_rect(mx, bar_y, bw, bh, 255, 80);
		ovl_rect(mx, bar_y, fill, bh, 255, TEXT_A);
		ovl_rect(mx + fill - SX(1), bar_y - SY(2), SX(3), bh + SY(4), 255, TEXT_A);
	}

	// Button legend, or the exit confirmation.
	if (info->confirm_exit)
	{
		const char *q = TR(exit_question);
		const char *other = TR("Altro tasto: Annulla");
		int w = text_width(q) + SX(16) + legend_item(0, 0, "A", "Conferma", 0) + SX(16) + text_width(other);
		if (w > fb_w - 2 * safe_x() && legend_rows > 1)
		{
			// two rows: the question above, the answers below
			ovl_text((fb_w - text_width(q)) / 2, legend_y - LEGEND_H - SY(4) + SY(3), q);
			w = legend_item(0, 0, "A", "Conferma", 0) + SX(16) + text_width(other);
			x = (fb_w - w) / 2;
		}
		else
		{
			x = (fb_w - w) / 2;
			x = ovl_text(x, legend_y + SY(3), q) + SX(16);
		}
		x += legend_item(x, legend_y, "A", "Conferma", 1) + SX(16);
		ovl_text(x, legend_y + SY(3), other);
	}
	else if (info->format_label)
	{
		// the format chosen during the film (MediaCenter's format_key)
		// (its line comes translated, with the setting and its value)
		const char *q = info->format_label;
		const char *b = info->format_button ? info->format_button : "Chiudi";
		int w = text_width(q) + SX(16) + legend_item(0, 0, "A", b, 0);
		x = (fb_w - w) / 2;
		x = ovl_text(x, legend_y + SY(3), q) + SX(16);
		legend_item(x, legend_y, "A", b, 1);
	}
	else if (info->legend)
	{
		legend_row(legend_y, info->legend, info->legend_n);
	}
	else
	{
		int n = sizeof(legend_play) / sizeof(legend_play[0]);
		legend_row(legend_y, legend_play, info->has_menu ? n : n - 1);
	}
}

static void osd_build(const osd_info_t *info)
{
	ovl_band(-1);
	memset(ovl_a, 0, (size_t)fb_w * ovl_h);
	memset(ovl_v, 0, (size_t)fb_w * ovl_h);
	osd_draw(info);
	ovl_smooth();
	ovl_gen++;
}

// ---------------------------------------------------------------------------
// Controller input
// ---------------------------------------------------------------------------

// While a graphical application runs, MiSTer Main turns the buttons of the
// menu mapping into key presses on its virtual keyboard: A = Enter, B = Esc,
// X = Tab, Y = Space, L = Page Up, R = Page Down, D-pad = arrows,
// Start = Play, Select = Pause. Only that device is read, so the raw gamepad
// codes (which differ between pads) never matter here.
#define MISTER_UINPUT_NAME "MiSTer virtual input"

static int input_fd = -1;
static double input_retry = 0;

static void input_open(void)
{
	for (int i = 0; i < 32 && input_fd < 0; i++)
	{
		char path[32], name[64] = { 0 };
		snprintf(path, sizeof(path), "/dev/input/event%d", i);
		int fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
		if (fd < 0) continue;
		if (ioctl(fd, EVIOCGNAME(sizeof(name) - 1), name) >= 0 && !strcmp(name, MISTER_UINPUT_NAME))
		{
			input_fd = fd;
			fprintf(stderr, "vcd_player: controls on %s\n", path);
		}
		else close(fd);
	}
}

// Next key press, 0 when there is none.
// Test builds feed keys from a script instead of the controller (>= 0: a key
// or none; < 0: read the controller).
static int (*input_hook)(double now) = NULL;
// More keys from elsewhere (MediaCenter IPTV: the digits of a keyboard),
// a key or 0.
static int (*input_extra)(double now) = NULL;

static int input_key(double now)
{
	if (input_hook)
	{
		int code = input_hook(now);
		if (code == 0 && input_extra) code = input_extra(now);
		if (code >= 0) return code;
	}
	if (input_extra)
	{
		int code = input_extra(now);
		if (code > 0) return code;
	}
	if (input_fd < 0)
	{
		if (now < input_retry) return 0;
		input_retry = now + 2.0;
		input_open();
		if (input_fd < 0) return 0;
	}

	struct input_event ev;
	for (;;)
	{
		ssize_t n = read(input_fd, &ev, sizeof(ev));
		if (n != (ssize_t)sizeof(ev))
		{
			if (n < 0 && errno != EAGAIN && errno != EINTR)
			{
				close(input_fd);
				input_fd = -1;
			}
			return 0;
		}
		if (ev.type == EV_KEY && ev.value == 1)
		{
			// in the log, to tell what arrived when something happens by itself
			fprintf(stderr, "vcd_player: tasto %d a %.1f s\n", ev.code, now);
			return ev.code;
		}
	}
}

// ---------------------------------------------------------------------------
// Audio output (aplay -> MiSTer ALSA)
// ---------------------------------------------------------------------------

#define AUDIO_RING (1 << 17) // stereo frames

static FILE *audio_pipe = NULL;
static int audio_rate = 0;
static int16_t audio_ring[AUDIO_RING * 2];
static volatile unsigned audio_rd = 0, audio_wr = 0;
static pthread_t audio_thread;
static volatile int audio_running = 0;
static pthread_mutex_t audio_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t audio_cond = PTHREAD_COND_INITIALIZER;

static void *audio_main(void *arg)
{
	(void)arg;
	int16_t chunk[2048 * 2];

	while (audio_running)
	{
		pthread_mutex_lock(&audio_lock);
		while (audio_running && audio_rd == audio_wr) pthread_cond_wait(&audio_cond, &audio_lock);
		unsigned n = 0;
		while (audio_rd != audio_wr && n < 2048)
		{
			unsigned i = audio_rd % AUDIO_RING;
			chunk[n * 2] = audio_ring[i * 2];
			chunk[n * 2 + 1] = audio_ring[i * 2 + 1];
			audio_rd++;
			n++;
		}
		pthread_mutex_unlock(&audio_lock);

		if (n && fwrite(chunk, 4, n, audio_pipe) != n) break;
	}
	return NULL;
}

static int audio_open(int samplerate)
{
	if (access("/usr/bin/aplay", X_OK) && access("/bin/aplay", X_OK))
	{
		fprintf(stderr, "vcd_player: aplay not found, playing without audio\n");
		return -1;
	}

	// aplay starts playing when its buffer is full (0.5 s by default): with
	// the sound sent only 0.3 s ahead of the picture, it came out 0.2 s
	// late. A 0.2 s buffer starts it in time.
	char cmd[160];
	snprintf(cmd, sizeof(cmd), "aplay -q -t raw -f S16_LE -c 2 -r %d --buffer-time=200000 --period-time=50000 - 2>/dev/null",
		samplerate);
	audio_pipe = popen(cmd, "w");
	if (!audio_pipe) return -1;
	audio_rate = samplerate;

	audio_running = 1;
	if (pthread_create(&audio_thread, NULL, audio_main, NULL))
	{
		audio_running = 0;
		pclose(audio_pipe);
		audio_pipe = NULL;
		return -1;
	}
	return 0;
}

static void audio_close(void)
{
	if (!audio_pipe) return;
	pthread_mutex_lock(&audio_lock);
	audio_running = 0;
	pthread_cond_signal(&audio_cond);
	pthread_mutex_unlock(&audio_lock);
	pthread_join(audio_thread, NULL);
	pclose(audio_pipe);
	audio_pipe = NULL;
}

static int16_t to_s16(float v)
{
	if (v > 1.0f) v = 1.0f;
	if (v < -1.0f) v = -1.0f;
	return (int16_t)(v * 32767.0f);
}

// Seconds of sound sent but not heard yet: in the ring, in the pipe, and in
// aplay and the ALSA buffer (0.2 s, full while playing, plus about half a
// period in aplay and in the writer thread).
static double audio_queued(void)
{
	if (!audio_pipe || !audio_rate) return 0;
	unsigned ring = audio_wr - audio_rd;
	int piped = 0;
	if (ioctl(fileno(audio_pipe), FIONREAD, &piped) < 0) piped = 0;
	return (ring + piped / 4) / (double)audio_rate + 0.25;
}

static void audio_flush(void)
{
	pthread_mutex_lock(&audio_lock);
	audio_rd = audio_wr;
	pthread_mutex_unlock(&audio_lock);
}

// ---------------------------------------------------------------------------
// Chapters
// ---------------------------------------------------------------------------

// Chapters are the entry points of ENTRIES.VCD (LBA 151): one per track on a
// simple disc, more on discs authored with chapters. Without that file the
// MPEG tracks themselves are the chapters.
#define ENTRIES_LBA 151
#define MAX_ENTRIES 500

typedef struct
{
	int track;
	int lba;
} entry_t;

static entry_t entries[MAX_ENTRIES];
static int num_entries = 0;

// Every ENTRIES.VCD entry as stored (track 0 when unusable), indexed like the
// entry play items of the Video CD 2.0 menus.
static entry_t entry_items[MAX_ENTRIES];
static int num_entry_items = 0;

static int from_bcd(uint8_t v)
{
	return (v >> 4) * 10 + (v & 0x0F);
}

static void read_entries(void)
{
	uint8_t raw[RAW_SECTOR];
	int len = 0;
	read_raw(ENTRIES_LBA, 1, raw);
	const uint8_t *p = sector_payload(raw, &len);
	if (len >= 12 && (!memcmp(p, "ENTRYVCD", 8) || !memcmp(p, "ENTRYSVD", 8)))
	{
		int n = (p[10] << 8) | p[11];
		if (n > MAX_ENTRIES) n = MAX_ENTRIES;
		for (int i = 0; i < n && 12 + 4 * i + 4 <= len; i++)
		{
			const uint8_t *e = p + 12 + 4 * i;
			int track = from_bcd(e[0]);
			int lba = (from_bcd(e[1]) * 60 + from_bcd(e[2])) * 75 + from_bcd(e[3]) - 150;
			if (track < 2 || track > track_last || !tracks[track].data) track = 0;
			else if (lba < tracks[track].start || lba >= tracks[track].end) track = 0;
			entry_items[num_entry_items].track = track;
			entry_items[num_entry_items].lba = lba;
			num_entry_items++;
			if (!track) continue;
			if (num_entries && lba <= entries[num_entries - 1].lba) continue;
			entries[num_entries].track = track;
			entries[num_entries].lba = lba;
			num_entries++;
		}
	}

	if (!num_entries)
	{
		for (int t = 2; t <= track_last && num_entries < MAX_ENTRIES; t++)
		{
			if (!tracks[t].data) continue;
			entries[num_entries].track = t;
			entries[num_entries].lba = tracks[t].start;
			num_entries++;
		}
	}
	printf("vcd_player: %d chapter(s)\n", num_entries);
}

// ---------------------------------------------------------------------------
// Playback
// ---------------------------------------------------------------------------

static plm_frame_t *pending_frame = NULL;
static plm_t *plm = NULL;
static feed_t feed;
static int cur_track = 0; // 0 while a menu segment plays
static int cur_start = 0, cur_end = 0;
static double cur_duration = 0;
static int cur_lead = 0; // empty sectors before the first MPEG pack of the track

static void on_video(plm_t *self, plm_frame_t *frame, void *user)
{
	(void)self;
	(void)user;
	// Only the most recent frame of a decode step is drawn, so a slow step
	// drops frames instead of falling further behind the audio.
	pending_frame = frame;
}

// Video CDs have a single stereo audio stream. Discs with two languages (or
// karaoke discs with and without the voice) put one on each channel, so the
// language is chosen by playing only the left or only the right channel.
static int audio_mode = 0; // 0 stereo, 1 left, 2 right

static void on_audio(plm_t *self, plm_samples_t *samples, void *user)
{
	(void)self;
	(void)user;
	if (!audio_pipe) return;

	pthread_mutex_lock(&audio_lock);
	for (unsigned i = 0; i < samples->count; i++)
	{
		if (audio_wr - audio_rd >= AUDIO_RING) audio_rd++; // overrun: drop oldest
		unsigned j = audio_wr % AUDIO_RING;
		int16_t l = to_s16(samples->interleaved[i * 2]);
		int16_t r = to_s16(samples->interleaved[i * 2 + 1]);
		if (audio_mode == 1) r = l;
		else if (audio_mode == 2) l = r;
		audio_ring[j * 2] = l;
		audio_ring[j * 2 + 1] = r;
		audio_wr++;
	}
	pthread_cond_signal(&audio_cond);
	pthread_mutex_unlock(&audio_lock);
}

static double now_seconds(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec + ts.tv_nsec / 1e9;
}

static void close_track(void)
{
	if (plm) plm_destroy(plm);
	plm = NULL;
	cur_track = 0;
	cur_start = cur_end = 0;
	cur_duration = 0;
}

static int track_lead(int start, int end);

// Opens the MPEG stream in sectors start..end-1: a track, or (track 0) a
// segment of the Video CD 2.0 menus.
static int open_stream(int start, int end, int track)
{
	close_track();
	if (end <= start) return -1;
	feed.start = start;
	feed.end = end;
	feed.pos = 0;
	feed.size = (size_t)(end - start) * FORM2_DATA;

	plm_buffer_t *buf = plm_buffer_create_with_callbacks(feed_load, feed_seek, feed_tell, feed.size, &feed);
	if (!buf) return -1;
	STAGE("create MPEG decoder");
	plm = plm_create_with_buffer(buf, 1);
	if (!plm) return -1;
	// The stream comes from the drive: wait for the stream headers instead of
	// probing (plm_probe skips data it has not seen yet).
	STAGE("read MPEG headers");
	if (!plm_has_headers(plm))
	{
		fprintf(stderr, "vcd_player: %s %d has no MPEG-1 stream\n", track ? "track" : "segment at", track ? track : start);
		close_track();
		return -1;
	}

	// Video CD sectors carry one system header per stream type, so the first
	// header usually announces only the video stream and pl_mpeg would never
	// create the audio decoder. Every Video CD has exactly one MPEG-1 video
	// stream (0xE0) and one MPEG-1 Layer II audio stream (0xC0): declare both
	// and let pl_mpeg rebuild its decoders, as plm_probe() would.
	plm->demux->num_video_streams = 1;
	plm->demux->num_audio_streams = 1;
	plm->has_decoders = FALSE;
	plm->video_packet_type = 0;
	plm->audio_packet_type = 0;
	plm_init_decoders(plm);

	STAGE("open audio");
	plm_set_video_decode_callback(plm, on_video, NULL);
	if (plm_get_num_audio_streams(plm) > 0 && (audio_pipe || !audio_open(plm_get_samplerate(plm) > 0 ? plm_get_samplerate(plm) : 44100)))
	{
		plm_set_audio_decode_callback(plm, on_audio, NULL);
		plm_set_audio_lead_time(plm, 0.1);
	}
	else
	{
		plm_set_audio_enabled(plm, 0);
	}

	cur_track = track;
	cur_start = start;
	cur_end = end;
	cur_lead = track_lead(start, end);
	STAGE("read duration");
	cur_duration = plm_get_duration(plm);
	if (!(cur_duration >= 0))
	{
		// Video CD streams are constant bit rate: 75 sectors per second.
		cur_duration = (end - start) / 75.0;
	}

	printf("vcd_player: %s %d, %dx%d @ %.3f fps, audio %d Hz, %.0f s\n", track ? "track" : "segment at", track ? track : start,
		plm_get_width(plm), plm_get_height(plm), plm_get_framerate(plm), plm_get_samplerate(plm), cur_duration);
	return 0;
}

static int open_track(int track)
{
	return open_stream(tracks[track].start, tracks[track].end, track);
}

// Video CD tracks start with a few empty sectors before the first MPEG pack.
static int track_lead(int start, int end)
{
	for (int lba = start; lba < end && lba < start + 300; lba += READ_BATCH)
	{
		int count = end - lba;
		if (count > READ_BATCH) count = READ_BATCH;
		read_raw(lba, count, feed.raw);
		for (int i = 0; i < count; i++)
		{
			int len = 0;
			const uint8_t *p = sector_payload(feed.raw + i * RAW_SECTOR, &len);
			if (len >= 4 && !p[0] && !p[1] && p[2] == 1 && p[3] == 0xBA) return lba + i - start;
		}
	}
	return 0;
}

static int next_data_track(int track, int dir)
{
	for (int t = track + dir; t >= 2 && t <= track_last; t += dir)
	{
		if (tracks[t].data) return t;
	}
	return 0;
}

// A Video CD stream is played at exactly 75 sectors per second, the 1x CD
// speed, so disc position and playing time convert directly.
static int time_to_lba(double t)
{
	if (t < 0) t = 0;
	return cur_start + cur_lead + (int)(t * 75.0);
}

static double lba_to_time(int lba)
{
	return (lba - cur_start - cur_lead) / 75.0;
}

// Index of the chapter that contains lba, -1 before the first one.
static int chapter_at(int lba)
{
	int c = -1;
	for (int i = 0; i < num_entries && entries[i].lba <= lba; i++) c = i;
	return c;
}

static int seek_to(double t, int exact)
{
	audio_flush();
	if (t < 0) t = 0;
	if (t > cur_duration) t = cur_duration;
	return plm_seek(plm, t, exact);
}

static void goto_entry(int e)
{
	if (e < 0 || e >= num_entries) return;
	if (entries[e].track != cur_track && open_track(entries[e].track)) return;
	double t = lba_to_time(entries[e].lba);
	if (t < 0.5) t = 0;
	seek_to(t, TRUE);
	printf("vcd_player: chapter %d/%d\n", e + 1, num_entries);
}

typedef struct
{
	int state;
	int confirm_exit;
	double osd_until;
	double ff_time;
	double ff_step;
	int dirty;
} player_t;

static double play_time(const player_t *p)
{
	if (!plm) return 0;
	return (p->state == ST_FF || p->state == ST_REW) ? p->ff_time : plm_get_time(plm);
}

static int first_track(void)
{
	return num_entries ? entries[0].track : next_data_track(1, 1);
}

static void pbc_start(player_t *p);
static int pbc_ok;

static void do_play(player_t *p)
{
	if (p->state == ST_STOP && pbc_ok)
	{
		pbc_start(p);
		return;
	}
	if (p->state == ST_STOP)
	{
		if (open_track(first_track())) return;
		audio_flush();
	}
	else if (p->state == ST_FF || p->state == ST_REW)
	{
		seek_to(p->ff_time, FALSE);
	}
	p->state = ST_PLAY;
}

static void pbc_stop(void);

static void do_stop(player_t *p)
{
	pbc_stop();
	close_track();
	audio_flush();
	have_frame = 0;
	p->state = ST_STOP;
	memset(fb_mem, 0, fb_len);
	fb_present();
}

static void do_chapter(player_t *p, int dir)
{
	if (p->state == ST_STOP || !plm || !cur_track) return;
	int now = time_to_lba(play_time(p)) + 38;
	int c = chapter_at(now);
	int target;
	if (dir > 0)
	{
		target = c + 1;
		if (target >= num_entries) return;
	}
	else
	{
		// Like a CD player: back to the start of this chapter, or to the
		// previous one when it has only just started.
		target = (c >= 0 && now - entries[c].lba > 3 * 75) ? c : c - 1;
		if (target < 0) target = 0;
	}
	goto_entry(target);
	if (p->state == ST_FF || p->state == ST_REW) p->state = ST_PLAY;
}

static void do_scan(player_t *p, int state)
{
	if (p->state == ST_STOP || !plm || !cur_track) return;
	if (p->state == state)
	{
		do_play(p);
		return;
	}
	if (p->state != ST_FF && p->state != ST_REW) p->ff_time = plm_get_time(plm);
	audio_flush();
	p->state = state;
	p->ff_step = 0;
}

// ---------------------------------------------------------------------------
// Video CD 2.0 menus (playback control, PBC)
// ---------------------------------------------------------------------------

// INFO.VCD gives the size of PSD.VCD, the menu segments and the PSD offset
// unit; LOT.VCD (LBA 152) gives the descriptor of the first list (LID 1);
// PSD.VCD (LBA 184) holds the lists. Lists point to each other by offset:
//   play list (0x10): items played in order, then wait and go to "next"
//   selection list (0x18/0x1A): a menu picture and numbered choices
//   end list (0x1F): end of playback
// Play items: 2..99 = track, 100..599 = entry point, 1000..2979 = segment.
#define LOT_LBA 152
#define PSD_LBA 184
#define SEGMENT_SECTORS 150
#define MAX_SEGMENTS 1980
#define PSD_OFS_DISABLED 0xFFFF
#define PSD_OFS_MULTI_DEF 0xFFFE
#define PSD_OFS_MULTI_DEF_NO_NUM 0xFFFD

static int pbc_ok = 0;
static uint8_t *psd = NULL;
static int psd_size = 0, psd_mult = 8;
static int pbc_first = PSD_OFS_DISABLED;
static int seg_first = 0, seg_count = 0;
static uint8_t seg_info[MAX_SEGMENTS];

static int be16(const uint8_t *p)
{
	return (p[0] << 8) | p[1];
}

static void read_pbc(void)
{
	uint8_t raw[RAW_SECTOR];
	int len = 0;
	read_raw(VCD_INFO_LBA, 1, raw);
	const uint8_t *p = sector_payload(raw, &len);
	// Video CD 2.0, or a Super Video CD (INFO.SVD has the same layout)
	int svd = len >= 2048 && (!memcmp(p, "SUPERVCD", 8) || !memcmp(p, "HQ-VCD  ", 8));
	if (len < 2048 || (!svd && (memcmp(p, "VIDEO_CD", 8) || p[8] < 2))) return;

	int size = (p[44] << 24) | (p[45] << 16) | (p[46] << 8) | p[47];
	if (size <= 0 || size > 256 * 1024) return;
	seg_first = (from_bcd(p[48]) * 60 + from_bcd(p[49])) * 75 + from_bcd(p[50]) - 150;
	psd_mult = p[51] ? p[51] : 8;
	seg_count = be16(p + 54);
	if (seg_count > MAX_SEGMENTS) seg_count = MAX_SEGMENTS;
	memcpy(seg_info, p + 56, seg_count);

	read_raw(LOT_LBA, 1, raw);
	p = sector_payload(raw, &len);
	if (len < 2048) return;
	for (int i = 0; i < 1023 && pbc_first == PSD_OFS_DISABLED; i++)
	{
		int ofs = be16(p + 2 + 2 * i);
		if (ofs != PSD_OFS_DISABLED) pbc_first = ofs;
	}
	if (pbc_first == PSD_OFS_DISABLED) return;

	int sectors = (size + 2047) / 2048;
	// zeros past the end: a short list at the end is read as far as d + 20
	psd = (uint8_t *)calloc((size_t)sectors * 2048 + 64, 1);
	if (!psd) return;
	for (int i = 0; i < sectors; i++)
	{
		read_raw(PSD_LBA + i, 1, raw);
		p = sector_payload(raw, &len);
		if (len >= 2048) memcpy(psd + i * 2048, p, 2048);
	}
	psd_size = size;
	pbc_ok = 1;
	printf("vcd_player: Video CD 2.0 menus, PSD %d bytes, %d segment(s)\n", psd_size, seg_count);
}

static const uint8_t *psd_list(int ofs)
{
	if (ofs < 0 || ofs >= PSD_OFS_MULTI_DEF_NO_NUM) return NULL;
	long pos = (long)ofs * psd_mult;
	if (pos + 8 > psd_size) return NULL; // the shortest list (end) is 8 bytes
	return psd + pos;
}

// Wait and timeout times: seconds, 60 + 10 s steps above 60, 255 = forever.
static double pbc_wait_seconds(int v)
{
	if (v == 255) return -1;
	if (v <= 60) return v;
	return 60 + (v - 60) * 10.0;
}

typedef struct
{
	int active;
	int ofs;               // current list
	const uint8_t *list;
	int item;              // play list: index of the item playing
	int sel;               // selection list: current choice
	int loops;             // selection list: plays of its item still to do
	int holding;           // item finished, picture kept on screen
	double wait_until;     // > 0: when the wait ends
	int jumps;             // lists entered without playing anything
} pbc_t;

static pbc_t pbc;

static int pbc_is_menu(void)
{
	return pbc.active && pbc.list && (pbc.list[0] == 0x18 || pbc.list[0] == 0x1A);
}

static int pbc_play_item(int item)
{
	if (item >= 2 && item <= 99)
	{
		if (item > track_last || !tracks[item].data) return -1;
		return open_track(item);
	}
	if (item >= 100 && item < 600)
	{
		int e = item - 100;
		if (e >= num_entry_items || !entry_items[e].track) return -1;
		if (open_track(entry_items[e].track)) return -1;
		double t = lba_to_time(entry_items[e].lba);
		if (t >= 0.5) seek_to(t, TRUE);
		return 0;
	}
	if (item >= 1000 && item < 1000 + seg_count)
	{
		// A play item can span several segments: the following ones are
		// marked as continuations.
		int s = item - 1000, n = 1;
		while (s + n < seg_count && (seg_info[s + n] & 0x20)) n++;
		return open_stream(seg_first + s * SEGMENT_SECTORS, seg_first + (s + n) * SEGMENT_SECTORS, 0);
	}
	close_track(); // nothing to play: keep the last picture
	return -1;
}

static void pbc_hold(double wait)
{
	pbc.holding = 1;
	pbc.wait_until = wait >= 0 ? now_seconds() + wait : 0;
}

static void pbc_end(player_t *p);
static void pbc_item_done(player_t *p);

static void pbc_goto(player_t *p, int ofs)
{
	const uint8_t *d = psd_list(ofs);
	if (!d)
	{
		pbc_end(p);
		return;
	}
	if (++pbc.jumps > 64)
	{
		fprintf(stderr, "vcd_player: menus loop without playing anything\n");
		pbc_end(p);
		return;
	}

	pbc.ofs = ofs;
	pbc.list = d;
	pbc.holding = 0;
	pbc.wait_until = 0;
	p->state = ST_PLAY;
	p->dirty = 1;
	audio_flush();

	switch (d[0])
	{
	case 0x10:
		pbc.item = 0;
		fprintf(stderr, "vcd_player: play list (lid %d), %d item(s)\n", be16(d + 2) & 0x7FFF, d[1]);
		if (!d[1] || pbc_play_item(be16(d + 14))) pbc_item_done(p);
		break;

	case 0x18:
	case 0x1A:
		pbc.sel = d[3];
		pbc.loops = d[17] & 0x7F;
		fprintf(stderr, "vcd_player: menu (lid %d), choices %d-%d\n", be16(d + 4) & 0x7FFF, d[3], d[3] + d[2] - 1);
		if (pbc_play_item(be16(d + 18))) pbc_item_done(p);
		break;

	default:
		pbc_end(p);
		break;
	}
}

// The item that was playing has finished (or could not be played).
static void pbc_item_done(player_t *p)
{
	(void)p;
	const uint8_t *d = pbc.list;
	if (!d) return;

	if (d[0] == 0x10)
	{
		while (++pbc.item < d[1])
		{
			if (pbc.item * 2 + 14 + 2 > psd_size - (d - psd)) break;
			if (!pbc_play_item(be16(d + 14 + pbc.item * 2))) return;
		}
		// List played: keep the last picture for the wait time, then go on.
		pbc_hold(pbc_wait_seconds(d[12]));
		return;
	}

	// Menu: a moving menu picture is played again "loop" times (0 = always);
	// then it stays on screen until a choice or the timeout.
	if (plm && cur_duration >= 1.0 && pbc.loops != 1)
	{
		if (pbc.loops > 1) pbc.loops--;
		seek_to(0, FALSE);
		return;
	}
	pbc_hold(pbc_wait_seconds(d[16]));
}

static void pbc_wait_done(player_t *p)
{
	const uint8_t *d = pbc.list;
	pbc.wait_until = 0;
	if (!d) return;
	pbc.jumps = 0;
	if (d[0] == 0x10) pbc_goto(p, be16(d + 6));                    // next
	else if (be16(d + 14) != PSD_OFS_DISABLED) pbc_goto(p, be16(d + 14)); // timeout
}

static void pbc_start(player_t *p)
{
	memset(&pbc, 0, sizeof(pbc));
	pbc.active = 1;
	pbc_goto(p, pbc_first);
}

// Menu keys. Returns 1 when the key was used.
static int pbc_key(player_t *p, int code)
{
	if (!pbc.active || !pbc.list) return 0;
	const uint8_t *d = pbc.list;
	int ofs = PSD_OFS_DISABLED;
	pbc.jumps = 0;

	if (pbc_is_menu())
	{
		int nos = d[2], bsn = d[3];
		switch (code)
		{
		case KEY_UP:
			if (nos) pbc.sel = bsn + (pbc.sel - bsn + nos - 1) % nos;
			return 1;
		case KEY_DOWN:
			if (nos) pbc.sel = bsn + (pbc.sel - bsn + 1) % nos;
			return 1;
		case KEY_ENTER:
			if (pbc.sel - bsn < nos && 20 + 2 * (pbc.sel - bsn) + 2 <= psd_size - (d - psd)) ofs = be16(d + 20 + 2 * (pbc.sel - bsn));
			break;
		case KEY_PLAY:
			ofs = be16(d + 12); // default
			if (ofs == PSD_OFS_MULTI_DEF || ofs == PSD_OFS_MULTI_DEF_NO_NUM) ofs = be16(d + 20);
			break;
		case KEY_RIGHT: ofs = be16(d + 8); break;  // next
		case KEY_LEFT:  ofs = be16(d + 6); break;  // previous
		case KEY_SPACE: ofs = be16(d + 10); break; // return
		case KEY_PAGEUP:
		case KEY_PAGEDOWN:
			return 1; // no fast forward / rewind in menus
		default:
			return 0;
		}
	}
	else if (d[0] == 0x10)
	{
		switch (code)
		{
		case KEY_SPACE: ofs = be16(d + 8); break; // return (usually the menu)
		case KEY_PLAY:
			if (!pbc.holding) return 0;
			ofs = be16(d + 6); // waiting at the end of the list: go on
			break;
		case KEY_RIGHT:
			if (!pbc.holding) return 0; // chapters while playing
			ofs = be16(d + 6);
			break;
		case KEY_LEFT:
			if (!pbc.holding) return 0;
			ofs = be16(d + 4);
			break;
		default:
			return 0;
		}
	}
	else return 0;

	if (ofs != PSD_OFS_DISABLED && psd_list(ofs)) pbc_goto(p, ofs);
	return 1;
}

static void pbc_stop(void)
{
	pbc.active = 0;
	pbc.list = NULL;
	pbc.holding = 0;
}

static void pbc_end(player_t *p)
{
	pbc.active = 0;
	pbc.list = NULL;
	do_stop(p);
	printf("vcd_player: end of the Video CD menus\n");
}

static void handle_key(player_t *p, int code, double now)
{
	p->osd_until = now + OSD_TIMEOUT;
	p->dirty = 1;

	if (p->confirm_exit)
	{
		p->confirm_exit = 0;
		if (code == KEY_ENTER) quit_requested = 1;
		return;
	}

	if (pbc_key(p, code))
	{
		fprintf(stderr, "vcd_player: key %d, menu choice %d\n", code, pbc.sel);
		return;
	}

	switch (code)
	{
	case KEY_UP:
		audio_mode = (audio_mode + 2) % 3;
		break;

	case KEY_DOWN:
		audio_mode = (audio_mode + 1) % 3;
		break;

	case KEY_PLAY:
	case KEY_PLAYCD:
		do_play(p);
		break;

	case KEY_PAUSE:
	case KEY_PAUSECD:
	case KEY_PLAYPAUSE:
		if (p->state == ST_PAUSE) p->state = ST_PLAY;
		else if (p->state == ST_PLAY) p->state = ST_PAUSE;
		else if (p->state == ST_FF || p->state == ST_REW)
		{
			seek_to(p->ff_time, FALSE);
			p->state = ST_PAUSE;
		}
		break;

	case KEY_ESC:
	case KEY_STOP:
	case KEY_STOPCD:
		do_stop(p);
		break;

	case KEY_RIGHT:
	case KEY_NEXTSONG:
		do_chapter(p, 1);
		break;

	case KEY_LEFT:
	case KEY_PREVIOUSSONG:
		do_chapter(p, -1);
		break;

	case KEY_PAGEDOWN:
	case KEY_FASTFORWARD:
		do_scan(p, ST_FF);
		break;

	case KEY_PAGEUP:
	case KEY_REWIND:
		do_scan(p, ST_REW);
		break;

	case KEY_TAB:
		p->confirm_exit = 1;
		break;
	}

	static const char *const names[] = { "play", "pause", "stop", "fast forward", "rewind" };
	fprintf(stderr, "vcd_player: key %d, %s at %.1f s%s\n", code, names[p->state], play_time(p),
		p->confirm_exit ? ", exit?" : "");
}

// Fast forward / rewind: jump through the stream at ten times the normal
// speed and show the intra frame found at each step, without sound.
static void scan_step(player_t *p, double elapsed)
{
	p->ff_step += elapsed;
	if (p->ff_step < 0.2) return;
	double step = p->ff_step * 10.0;
	p->ff_step = 0;

	if (p->state == ST_FF)
	{
		p->ff_time += step;
		if (p->ff_time >= cur_duration - 1.0)
		{
			// With disc menus the scan stays inside the current item; the
			// menu decides what comes next.
			int t = pbc.active ? 0 : next_data_track(cur_track, 1);
			if (!t || open_track(t))
			{
				// End of the disc: play out the last second normally.
				p->ff_time = cur_duration - 1.0;
				seek_to(p->ff_time, FALSE);
				p->state = ST_PLAY;
				return;
			}
			p->ff_time = 0;
		}
	}
	else
	{
		p->ff_time -= step;
		if (p->ff_time <= 0)
		{
			int t = pbc.active ? 0 : next_data_track(cur_track, -1);
			if (t && !open_track(t)) p->ff_time = cur_duration - 1.0;
			else
			{
				p->ff_time = 0;
				seek_to(0, FALSE);
				p->state = ST_PLAY;
				return;
			}
		}
	}

	plm_frame_t *frame = plm_seek_frame(plm, p->ff_time, FALSE);
	if (frame) pending_frame = frame;
}

static void osd_fill(const player_t *p, osd_info_t *info)
{
	memset(info, 0, sizeof(*info));
	info->state = p->state;
	info->confirm_exit = p->confirm_exit;
	if (plm)
	{
		info->time = play_time(p);
		info->duration = cur_duration;
		// Half a second of margin: a chapter jump lands on the frame just
		// before the entry point.
		if (cur_track) info->chapter = chapter_at(time_to_lba(info->time) + 38) + 1;
	}
	info->chapters = cur_track ? num_entries : 0;
	info->audio_mode = audio_mode;
	info->has_menu = pbc.active;
	if (pbc_is_menu())
	{
		info->menu = 1;
		info->sel = pbc.sel;
		info->sel_min = pbc.list[3];
		info->sel_max = pbc.list[3] + pbc.list[2] - 1;
	}
}

static int play_disc(void)
{
	player_t p;
	memset(&p, 0, sizeof(p));

	if (pbc_ok)
	{
		pbc_start(&p);
		if (p.state == ST_STOP) pbc_ok = 0; // menus unusable: plain playback
	}
	if (!pbc_ok)
	{
		if (open_track(first_track())) return -1;
		p.state = ST_PLAY;
	}

	STAGE("decode");
	int first = 1;
	double last = now_seconds();
	double osd_built = 0;
	while (!quit_requested)
	{
		double t = now_seconds();
		double elapsed = t - last;
		last = t;
		if (elapsed > 0.5) elapsed = 0.5; // after a drive stall, resume rather than race

		pending_frame = NULL;
		for (int key; (key = input_key(t));) handle_key(&p, key, t);
		if (quit_requested) break;

		if (p.state == ST_PLAY && plm && !(pbc.active && pbc.holding))
		{
			plm_decode(plm, elapsed);
			if (plm_has_ended(plm))
			{
				if (pbc.active) pbc_item_done(&p);
				else
				{
					int next = next_data_track(cur_track, 1);
					if (!next || open_track(next)) break; // end of the disc
				}
			}
		}
		else if (p.state == ST_PLAY && pbc.active && !plm && !pbc.holding)
		{
			pbc_item_done(&p);
		}
		else if ((p.state == ST_FF || p.state == ST_REW) && plm)
		{
			scan_step(&p, elapsed);
		}

		// Controls: shown after any button, hidden 10 s after the last one
		// (an unanswered exit question is cancelled then). They stay up while
		// stopped.
		if (pbc.active && pbc.holding && pbc.wait_until > 0 && t >= pbc.wait_until) pbc_wait_done(&p);

		if (p.confirm_exit && t >= p.osd_until) p.confirm_exit = 0;
		int show = p.state == ST_STOP || t < p.osd_until || pbc_is_menu();
		if (show && (p.dirty || t - osd_built >= 0.25))
		{
			osd_info_t info;
			osd_fill(&p, &info);
			osd_build(&info);
			osd_built = t;
			p.dirty = 1;
		}
		if (show != ovl_shown)
		{
			ovl_shown = show;
			p.dirty = 1;
		}

		if (pending_frame)
		{
			if (first) STAGE("draw first frame");
			fb_draw(pending_frame);
			if (first) STAGE("playing");
			first = 0;
		}
		else if (p.dirty)
		{
			fb_present();
		}
		p.dirty = 0;

		usleep(p.state == ST_PLAY ? 2000 : 10000);
	}

	close_track();
	return 0;
}

int main(int argc, char *argv[])
{
	signal(SIGINT, on_signal);
	signal(SIGTERM, on_signal);
	signal(SIGHUP, on_signal);
	signal(SIGPIPE, SIG_IGN);
	struct sigaction sa;
	memset(&sa, 0, sizeof(sa));
	sa.sa_sigaction = on_crash;
	sa.sa_flags = SA_SIGINFO;
	sigaction(SIGSEGV, &sa, NULL);
	sigaction(SIGBUS, &sa, NULL);
	sigaction(SIGILL, &sa, NULL);
	sigaction(SIGFPE, &sa, NULL);
	setvbuf(stdout, NULL, _IOLBF, 0);
	console_take();
	STAGE("open drive");

	cd_fd = open_drive(argc > 1 ? argv[1] : NULL);
	if (cd_fd < 0)
	{
		fprintf(stderr, "vcd_player: no optical drive found\n");
		return 1;
	}

	STAGE("read TOC");
	if (read_toc())
	{
		fprintf(stderr, "vcd_player: could not read the disc table of contents\n");
		return 1;
	}

	STAGE("detect Video CD");
	const char *kind = detect_vcd_kind();
	if (!kind)
	{
		fprintf(stderr, "vcd_player: inserted disc is not a Video CD\n");
		return 1;
	}
	if (track_last < 2)
	{
		fprintf(stderr, "vcd_player: %s has no MPEG tracks\n", kind);
		return 1;
	}
	printf("vcd_player: %s, %d MPEG track(s)\n", kind, track_last - 1);
	read_entries();
	read_pbc();

	STAGE("open framebuffer");
	if (fb_open())
	{
		fprintf(stderr, "vcd_player: 32-bit /dev/fb0 not available\n");
		return 1;
	}
	osd_layout();
	input_open();

	// Track 1 holds the VCD file system; the MPEG program streams are on
	// tracks 2..N and are played back in order.
	int ok = play_disc() == 0;
	if (!ok) fprintf(stderr, "vcd_player: no playable MPEG-1 stream found\n");

	audio_close();
	if (fb_mem)
	{
		memset(fb_mem, 0, fb_len);
		munmap(fb_mem, fb_len);
	}
	if (input_fd >= 0) close(input_fd);
	close(cd_fd);
	return ok ? 0 : 1;
}
