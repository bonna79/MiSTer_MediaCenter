// ---------------------------------------------------------------------------
// IPTV (included by mediacenter.c, after jellyfin.c)
//
// Television channels from M3U lists, the format of IPTV lists:
//   #EXTM3U
//   #EXTINF:-1 tvg-logo="..." group-title="News",Channel name
//   https://server/channel/index.m3u8
// The lists: the .m3u and .m3u8 files in /media/fat/IPTV, and the files or
// addresses (http:// or https://) in MC_IPTV of mediacenter.ini, separated
// by ";". MC_IPTV=0 hides the source.
//
// A channel is mostly HLS (H.264 + AAC in MPEG-TS pieces) or a plain MPEG-TS
// stream, which FFmpeg reads; https comes from Mbed TLS (build_mbedtls.sh).
// A channel offering several qualities plays the best one up to MC_IPTV_MAX
// lines (default 720; 480 or 576 for lighter ones, 0 any), see pick_variant.
// Live, the arrows left and right go to the previous and next channel of the
// list, B (Stop) goes back to the list; there is nothing to seek or pause.
// The certificates of https servers are not checked (no list of authorities
// on the MiSTer), as for most IPTV players.
// ---------------------------------------------------------------------------

#include <dirent.h>

#define IPTV_DIR "/media/fat/IPTV"
#define IPTV_MAX_LISTS 32
#define IPTV_MAX_CH 20000
#define IPTV_MAX_TEXT (16 << 20) // the largest list read
#define IPTV_UA "VLC/3.0.20 LibVLC/3.0.20"

typedef struct
{
	char *name;   // as the list writes it (UTF-8)
	char *label;  // for the list on the screen
	char *url;
	char *group;  // "" when none
	char *ua;     // #EXTVLCOPT:http-user-agent, or NULL
	char *ref;    // #EXTVLCOPT:http-referrer, or NULL
} iptv_ch_t;

static iptv_ch_t *iptv_ch;
static int iptv_count;
static char iptv_list_src[IPTV_MAX_LISTS][512]; // a path or an address
static char iptv_list_label[IPTV_MAX_LISTS][200];
static int iptv_lists;

static int iptv_is_m3u(const char *name)
{
	const char *dot = strrchr(name, '.');
	return dot && (!strcasecmp(dot, ".m3u") || !strcasecmp(dot, ".m3u8"));
}

static int iptv_is_url(const char *s)
{
	return !strncasecmp(s, "http://", 7) || !strncasecmp(s, "https://", 8);
}

static int iptv_cmp_names(const void *a, const void *b)
{
	return strcasecmp((const char *)a, (const char *)b);
}

// The lists: MC_IPTV first, then the folder's files in name order.
static void iptv_find_lists(void)
{
	iptv_lists = 0;
	const char *e = getenv("MC_IPTV");
	if (e && strcmp(e, "0"))
	{
		char tmp[2048];
		snprintf(tmp, sizeof(tmp), "%s", e);
		char *save = NULL;
		for (char *t = strtok_r(tmp, ";", &save); t && iptv_lists < IPTV_MAX_LISTS; t = strtok_r(NULL, ";", &save))
		{
			while (*t == ' ' || *t == '\t') t++;
			size_t n = strlen(t);
			while (n && (t[n - 1] == ' ' || t[n - 1] == '\t' || t[n - 1] == '\r')) t[--n] = 0;
			if (!n) continue;
			snprintf(iptv_list_src[iptv_lists], sizeof(iptv_list_src[0]), "%s", t);
			// an address is shown without its query (it may hold a password)
			char lab[512];
			snprintf(lab, sizeof(lab), "%s", t);
			char *q = strchr(lab, '?');
			if (q) *q = 0;
			const char *slash = strrchr(lab, '/');
			jf_ascii(iptv_list_label[iptv_lists], sizeof(iptv_list_label[0]), slash && slash[1] ? slash + 1 : lab);
			iptv_lists++;
		}
	}
	DIR *d = opendir(IPTV_DIR);
	if (!d) return;
	char names[IPTV_MAX_LISTS][256];
	int n = 0;
	for (struct dirent *de; (de = readdir(d)) && n < IPTV_MAX_LISTS;)
	{
		if (de->d_name[0] == '.' || !iptv_is_m3u(de->d_name)) continue;
		snprintf(names[n++], sizeof(names[0]), "%s", de->d_name);
	}
	closedir(d);
	qsort(names, n, sizeof(names[0]), iptv_cmp_names);
	for (int i = 0; i < n && iptv_lists < IPTV_MAX_LISTS; i++)
	{
		snprintf(iptv_list_src[iptv_lists], sizeof(iptv_list_src[0]), "%s/%.255s", IPTV_DIR, names[i]);
		char lab[256];
		snprintf(lab, sizeof(lab), "%.255s", names[i]);
		char *dot = strrchr(lab, '.');
		if (dot) *dot = 0;
		jf_ascii(iptv_list_label[iptv_lists], sizeof(iptv_list_label[0]), lab);
		iptv_lists++;
	}
}

static int iptv_enabled(void)
{
	const char *e = getenv("MC_IPTV");
	if (e && !strcmp(e, "0")) return 0;
	if (e && *e) return 1;
	DIR *d = opendir(IPTV_DIR);
	if (!d) return 0;
	int found = 0;
	for (struct dirent *de; !found && (de = readdir(d));) found = de->d_name[0] != '.' && iptv_is_m3u(de->d_name);
	closedir(d);
	return found;
}

// Options for FFmpeg's http, for the lists and the channels.
static void iptv_set_opts(AVDictionary **o, const char *ua, const char *ref)
{
	av_dict_set(o, "user_agent", ua && *ua ? ua : IPTV_UA, 0);
	if (ref && *ref) av_dict_set(o, "referer", ref, 0);
	av_dict_set(o, "icy", "0", 0);
	av_dict_set(o, "rw_timeout", "10000000", 0);
	av_dict_set(o, "tls_verify", "0", 0);
}

// The text of a list (to free), from a file or an address; NULL on an error.
static char *iptv_read(const char *src)
{
	char *buf = NULL;
	size_t len = 0, cap = 0;
	if (iptv_is_url(src))
	{
		jf_net_init();
		AVDictionary *o = NULL;
		iptv_set_opts(&o, NULL, NULL);
		AVIOContext *pb = NULL;
		int r = avio_open2(&pb, src, AVIO_FLAG_READ, NULL, &o);
		av_dict_free(&o);
		if (r < 0)
		{
			char e[128];
			av_strerror(r, e, sizeof(e));
			printf("mediacenter: IPTV: lista non scaricata (%s)\n", e);
			return NULL;
		}
		for (;;)
		{
			if (cap - len < 65536)
			{
				if (cap >= IPTV_MAX_TEXT) break;
				char *nb = (char *)realloc(buf, cap ? cap * 2 : 262144);
				if (!nb) break;
				buf = nb;
				cap = cap ? cap * 2 : 262144;
			}
			int n = avio_read(pb, (unsigned char *)buf + len, (int)(cap - len - 1));
			if (n <= 0) break;
			len += n;
		}
		avio_closep(&pb);
	}
	else
	{
		FILE *f = fopen(src, "rb");
		if (!f)
		{
			printf("mediacenter: IPTV: %s non leggibile (%s)\n", src, strerror(errno));
			return NULL;
		}
		cap = 262144;
		buf = (char *)malloc(cap);
		while (buf)
		{
			if (cap - len < 65536)
			{
				if (cap >= IPTV_MAX_TEXT) break;
				char *nb = (char *)realloc(buf, cap * 2);
				if (!nb) break;
				buf = nb;
				cap *= 2;
			}
			size_t n = fread(buf + len, 1, cap - len - 1, f);
			if (!n) break;
			len += n;
		}
		fclose(f);
	}
	if (buf) buf[len] = 0;
	return buf;
}

static void iptv_free(void)
{
	for (int i = 0; i < iptv_count; i++)
	{
		free(iptv_ch[i].name);
		free(iptv_ch[i].label);
		free(iptv_ch[i].url);
		free(iptv_ch[i].group);
		free(iptv_ch[i].ua);
		free(iptv_ch[i].ref);
		memset(&iptv_ch[i], 0, sizeof(iptv_ch[i]));
	}
	iptv_count = 0;
}

// The value of attr="..." in an #EXTINF line, into dst ("" when absent).
static void iptv_attr(const char *line, const char *attr, char *dst, size_t len)
{
	dst[0] = 0;
	size_t al = strlen(attr);
	for (const char *p = line; (p = strstr(p, attr)); p += al)
	{
		if (p > line && p[-1] != ' ' && p[-1] != '\t') continue;
		if (p[al] != '=' || p[al + 1] != '"') continue;
		const char *v = p + al + 2, *end = strchr(v, '"');
		if (!end) return;
		size_t n = (size_t)(end - v);
		if (n >= len) n = len - 1;
		memcpy(dst, v, n);
		dst[n] = 0;
		return;
	}
}

// The name of an #EXTINF line: after the first comma outside quotes.
static const char *iptv_extinf_name(const char *line)
{
	int q = 0;
	for (const char *p = line; *p; p++)
	{
		if (*p == '"') q = !q;
		else if (*p == ',' && !q) return p + 1;
	}
	return "";
}

static char *iptv_dup(const char *s)
{
	return s && *s ? strdup(s) : NULL;
}

// A channel's address: as written, or beside the list for a relative path
// ("/path" of a list loaded from a server: on that server).
static void iptv_join(char *dst, size_t len, const char *src, const char *u)
{
	if (strstr(u, "://")) { snprintf(dst, len, "%s", u); return; }
	if (u[0] == '/')
	{
		const char *host = iptv_is_url(src) ? strstr(src, "://") + 3 : NULL;
		if (host) snprintf(dst, len, "%.*s%s", (int)(strcspn(host, "/?#") + (host - src)), src, u);
		else snprintf(dst, len, "%s", u);
		return;
	}
	// the list's folder: up to its last slash before the query
	size_t end = strcspn(src, "?#");
	const char *slash = NULL;
	for (size_t i = 0; i < end; i++) if (src[i] == '/') slash = src + i;
	if (!slash || (iptv_is_url(src) && slash < strstr(src, "://") + 3)) { snprintf(dst, len, "%s", u); return; }
	snprintf(dst, len, "%.*s/%s", (int)(slash - src), src, u);
}

// %XX of a header value written after "|" (Kodi lists), decoded in place.
static void iptv_unescape(char *s)
{
	char *w = s;
	for (char *r = s; *r; r++)
	{
		unsigned hi, lo;
		if (*r == '%' && r[1] && r[2] && sscanf((char[]){ r[1], r[2], 0 }, "%1x%1x", &hi, &lo) == 2)
		{
			*w++ = (char)(hi * 16 + lo);
			r += 2;
		}
		else *w++ = *r;
	}
	*w = 0;
}

// "address|User-Agent=...&Referer=..." (Kodi and Simple IPTV lists): the
// address is cut at "|", the two headers taken into ua and ref.
static void iptv_pipe_headers(char *line, char *ua, size_t ulen, char *ref, size_t rlen)
{
	char *bar = strchr(line, '|');
	if (!bar) return;
	*bar++ = 0;
	char *save = NULL;
	for (char *t = strtok_r(bar, "&", &save); t; t = strtok_r(NULL, "&", &save))
	{
		char *eq = strchr(t, '=');
		if (!eq) continue;
		*eq++ = 0;
		iptv_unescape(eq);
		if (!strcasecmp(t, "User-Agent")) snprintf(ua, ulen, "%s", eq);
		else if (!strcasecmp(t, "Referer") || !strcasecmp(t, "Referrer")) snprintf(ref, rlen, "%s", eq);
	}
}

// Channel names: the circled letters some lists put in them (Free-TV: G in a
// circle only from Italy, S not HD, Y YouTube) are not in the menu font; they
// are written as "(G)", "(S)", "(Y)"... before jf_ascii.
static void iptv_ascii(char *dst, size_t len, const char *s)
{
	char tmp[1024];
	size_t n = 0;
	const unsigned char *p = (const unsigned char *)s;
	while (*p && n + 4 < sizeof(tmp))
	{
		// U+24B6..U+24CF (A..Z) and U+24D0..U+24E9 (a..z): E2 92 B6 .. E2 93 A9
		if (p[0] == 0xE2 && (p[1] == 0x92 || p[1] == 0x93) && (p[2] & 0xC0) == 0x80)
		{
			int u = 0x2000 | (p[1] & 0x3F) << 6 | (p[2] & 0x3F);
			if (u >= 0x24B6 && u <= 0x24E9)
			{
				tmp[n++] = '(';
				tmp[n++] = 'A' + (u - 0x24B6) % 26;
				tmp[n++] = ')';
				p += 3;
				continue;
			}
		}
		tmp[n++] = (char)*p++;
	}
	tmp[n] = 0;
	jf_ascii(dst, len, tmp);
}

// YouTube and Twitch addresses are web pages, not streams: not playable here
static int iptv_web_page(const char *url)
{
	const char *h = strstr(url, "://");
	if (!h) return 0;
	h += 3;
	size_t l = strcspn(h, "/:?#");
	static const char *const hosts[] = { "youtube.com", "youtu.be", "twitch.tv" };
	for (unsigned i = 0; i < sizeof(hosts) / sizeof(hosts[0]); i++)
	{
		size_t k = strlen(hosts[i]);
		if (l >= k && !strncasecmp(h + l - k, hosts[i], k) && (l == k || h[l - k - 1] == '.')) return 1;
	}
	return 0;
}

// Reads a list into iptv_ch; returns the number of channels, -1 if the list
// could not be read.
static int iptv_load(const char *src)
{
	iptv_free();
	if (!iptv_ch) iptv_ch = (iptv_ch_t *)calloc(IPTV_MAX_CH, sizeof(iptv_ch_t));
	if (!iptv_ch) return -1;
	char *text = iptv_read(src);
	if (!text) return -1;

	// a channel's own playlist given as the list (an HLS playlist, not a
	// list of channels): it is the only channel
	if (strstr(text, "#EXT-X-TARGETDURATION") || strstr(text, "#EXT-X-STREAM-INF"))
	{
		const char *slash = strrchr(src, '/');
		char lab[256];
		snprintf(lab, sizeof(lab), "%s", slash ? slash + 1 : src);
		char *q = strchr(lab, '?');
		if (q) *q = 0;
		iptv_ch[0].name = strdup(lab);
		iptv_ch[0].label = strdup(lab);
		iptv_ch[0].url = strdup(src);
		iptv_ch[0].group = strdup("");
		iptv_count = iptv_ch[0].name && iptv_ch[0].label && iptv_ch[0].url && iptv_ch[0].group ? 1 : 0;
		free(text);
		printf("mediacenter: IPTV: %s e' il flusso di un canale\n", src);
		return iptv_count;
	}

	char name[512] = "", group[256] = "", extgrp[256] = "", ua[256] = "", ref[512] = "";
	int have_inf = 0, skipped = 0, web = 0;
	char *p = text;
	if ((unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB && (unsigned char)p[2] == 0xBF) p += 3; // BOM
	while (*p)
	{
		char *line = p;
		char *nl = strpbrk(p, "\r\n");
		if (nl)
		{
			p = nl;
			while (*p == '\r' || *p == '\n') *p++ = 0;
		}
		else p += strlen(p);
		while (*line == ' ' || *line == '\t') line++;
		size_t n = strlen(line);
		while (n && (line[n - 1] == ' ' || line[n - 1] == '\t')) line[--n] = 0;
		if (!n) continue;

		if (!strncasecmp(line, "#EXTINF:", 8))
		{
			have_inf = 1;
			snprintf(name, sizeof(name), "%s", iptv_extinf_name(line));
			iptv_attr(line, "group-title", group, sizeof(group));
			if (!name[0]) iptv_attr(line, "tvg-name", name, sizeof(name));
			continue;
		}
		if (!strncasecmp(line, "#EXTGRP:", 8)) { snprintf(extgrp, sizeof(extgrp), "%s", line + 8); continue; }
		if (!strncasecmp(line, "#EXTVLCOPT:http-user-agent=", 27)) { snprintf(ua, sizeof(ua), "%s", line + 27); continue; }
		if (!strncasecmp(line, "#EXTVLCOPT:http-referrer=", 25)) { snprintf(ref, sizeof(ref), "%s", line + 25); continue; }
		if (!strncasecmp(line, "#EXTVLCOPT:http-referer=", 24)) { snprintf(ref, sizeof(ref), "%s", line + 24); continue; }
		if (line[0] == '#') continue;

		// an address: the channel described by the lines above it
		iptv_pipe_headers(line, ua, sizeof(ua), ref, sizeof(ref));
		char url[2048];
		iptv_join(url, sizeof(url), src, line);
		if (strncasecmp(url, "http://", 7) && strncasecmp(url, "https://", 8) && url[0] != '/')
		{
			// rtmp://, udp://, rtsp://...: not read by this player
			skipped++;
		}
		else if (iptv_web_page(url)) web++;
		else if (iptv_count < IPTV_MAX_CH)
		{
			iptv_ch_t *c = &iptv_ch[iptv_count];
			if (!have_inf || !name[0])
			{
				// no name: the address without its query
				char tmp[512];
				snprintf(tmp, sizeof(tmp), "%.511s", url);
				char *q = strchr(tmp, '?');
				if (q) *q = 0;
				const char *slash = strrchr(tmp, '/');
				snprintf(name, sizeof(name), "%s", slash && slash[1] ? slash + 1 : tmp);
			}
			char lab[512];
			iptv_ascii(lab, sizeof(lab), name);
			c->name = strdup(name);
			c->label = strdup(lab);
			c->url = strdup(url);
			c->group = strdup(group[0] ? group : extgrp);
			c->ua = iptv_dup(ua);
			c->ref = iptv_dup(ref);
			if (c->name && c->label && c->url && c->group) iptv_count++;
			else
			{
				free(c->name); free(c->label); free(c->url); free(c->group); free(c->ua); free(c->ref);
				memset(c, 0, sizeof(*c));
			}
		}
		have_inf = 0;
		name[0] = group[0] = extgrp[0] = ua[0] = ref[0] = 0;
	}
	free(text);
	printf("mediacenter: IPTV: %d canali%s", iptv_count, iptv_count >= IPTV_MAX_CH ? " (lista tagliata)" : "");
	if (skipped) printf(", %d non http/https saltati", skipped);
	if (web) printf(", %d YouTube/Twitch saltati", web);
	printf("\n");
	return iptv_count;
}

// --- Playing ---------------------------------------------------------------------

static int iptv_zap; // the key that ended a live channel: +1 next, -1 previous, 0 back

// Live: no seeking, no pause; left and right change channel, B goes back.
// A channel with a length (a film in the list) keeps the normal keys.
static int iptv_key(int code)
{
	if (mc.duration > 0) return 0;
	switch (code)
	{
	case KEY_RIGHT:
	case KEY_NEXTSONG:
		iptv_zap = 1;
		return 2;
	case KEY_LEFT:
	case KEY_PREVIOUSSONG:
		iptv_zap = -1;
		return 2;
	case KEY_ESC:
	case KEY_STOP:
	case KEY_STOPCD:
		iptv_zap = 0;
		return 2;
	case KEY_PLAY:
	case KEY_PLAYCD:
	case KEY_PAUSE:
	case KEY_PAUSECD:
	case KEY_PLAYPAUSE:
	case KEY_PAGEDOWN:
	case KEY_FASTFORWARD:
	case KEY_PAGEUP:
	case KEY_REWIND:
		return 1;
	}
	return 0;
}

// The controls of a live channel: its state, the time watched, its keys.
static legend_t legend_live[] =
{
	{ "\x10 \x11", "Canale" },
	{ "B", "Indietro" },
	{ "\x12 \x13", "Audio" },
	{ "X", "Esci" },
};

static void iptv_osd(osd_info_t *info)
{
	if (mc.duration > 0) return;
	info->live = 1;
	info->state_label = "IN DIRETTA";
	info->legend = legend_live;
	info->legend_n = sizeof(legend_live) / sizeof(legend_live[0]);
}

static int iptv_max_h(void)
{
	const char *e = getenv("MC_IPTV_MAX");
	if (!e || !*e) return 720;
	int h = atoi(e);
	return h > 0 ? h : 0;
}

// Plays channel ids[*pos]: ids are the positions in iptv_ch of the n
// channels on the screen, through which the arrows go on; *pos is left on
// the last channel played. Returns END_QUIT to quit the application.
static int iptv_play(const int *ids, int n, int *pos, const char *title)
{
	if (boot_wait()) return END_BACK;
	int tries = 0;
	for (;;)
	{
		iptv_ch_t *c = &iptv_ch[ids[*pos]];
		char disp[300], lab[200];
		snprintf(disp, sizeof(disp), "%s", c->label);
		const char *wait[] = { TR("Apro il canale..."), disp };
		jf_screen(title, wait, 2);
		printf("mediacenter: IPTV: canale %d/%d \"%s\" %s\n", *pos + 1, n, c->label, c->url);

		iptv_set_opts(&media_opts, c->ua, c->ref);
		av_dict_set(&media_opts, "reconnect", "1", 0);
		av_dict_set(&media_opts, "reconnect_streamed", "1", 0);
		av_dict_set(&media_opts, "reconnect_on_network_error", "1", 0);
		av_dict_set(&media_opts, "reconnect_delay_max", "5", 0);
		jf_net_init();
		media_max_h = iptv_max_h();
		int err = media_open(c->url);
		av_dict_free(&media_opts);
		if (err)
		{
			media_max_h = 0;
			const char *lines[] = { TR("Canale non disponibile"), disp };
			jf_screen(title, lines, 2);
			wait_key_for(3.0);
			return END_DONE;
		}
		int live = mc.duration <= 0;
		iptv_ascii(mc.title, sizeof(mc.title), c->name);
		snprintf(lab, sizeof(lab), "%s", c->label);
		for (char *q = lab; *q; q++) if (*q == '/') *q = '-';
		char apath[300];
		snprintf(apath, sizeof(apath), "IPTV/%s", lab);
		if (live) printf("mediacenter: IPTV: in diretta\n");

		native_retry();
		native_fb = !mc.audio_only && !getenv("MC_ARMSCALE");
		aui_path = apath;
		iptv_zap = 0;
		play_key_hook = iptv_key;
		play_osd_hook = iptv_osd;
		double t0 = now_seconds();
		int r = media_play(0);
		play_key_hook = NULL;
		play_osd_hook = NULL;
		aui_path = NULL;
		native_fb = 0;
		if (!(mc.audio_only && fb_menu)) fb_native(0, 0, 0);
		media_close();
		media_max_h = 0;
		if (r == END_QUIT || quit_requested) return END_QUIT;

		if (r == END_GOTO && iptv_zap && n > 1)
		{
			*pos = (*pos + iptv_zap + n) % n;
			tries = 0;
			continue;
		}
		// a live channel that stopped by itself (the server or the network):
		// opened again, three times in a row at most
		if (now_seconds() - t0 > 60) tries = 0; // it played: the count starts again
		if (r == END_DONE && live && tries < 3)
		{
			tries++;
			printf("mediacenter: IPTV: il flusso si e' fermato dopo %.0f s, riprovo (%d/3)\n", now_seconds() - t0, tries);
			const char *lines[] = { TR("Riconnessione..."), disp };
			jf_screen(title, lines, 2);
			sleep(1);
			continue;
		}
		return END_DONE;
	}
}

// --- Lists -------------------------------------------------------------------------

// The groups of the list loaded, in the order they first appear.
#define IPTV_MAX_GROUPS 512
static const char *iptv_groups[IPTV_MAX_GROUPS];
static char iptv_group_label[IPTV_MAX_GROUPS][200];
static int iptv_ngroups, iptv_no_group;

static void iptv_make_groups(void)
{
	iptv_ngroups = 0;
	iptv_no_group = 0;
	for (int i = 0; i < iptv_count; i++)
	{
		const char *g = iptv_ch[i].group;
		if (!g[0]) { iptv_no_group = 1; continue; }
		int k = 0;
		while (k < iptv_ngroups && strcmp(iptv_groups[k], g)) k++;
		if (k == iptv_ngroups && iptv_ngroups < IPTV_MAX_GROUPS)
		{
			iptv_groups[iptv_ngroups] = g;
			jf_ascii(iptv_group_label[iptv_ngroups], sizeof(iptv_group_label[0]), g);
			iptv_ngroups++;
		}
	}
}

// The channels of a group (NULL: all, "": those without a group). Returns 1
// to quit the application.
static int iptv_channels(const char *group, const char *title)
{
	static int ids[IPTV_MAX_CH];
	static const char *labels[IPTV_MAX_CH];
	int n = 0;
	for (int i = 0; i < iptv_count; i++)
		if (!group || !strcmp(iptv_ch[i].group, group))
		{
			ids[n] = i;
			labels[n] = iptv_ch[i].label;
			n++;
		}
	int sel = 0;
	for (;;)
	{
		if (sel >= n) sel = n ? n - 1 : 0;
		draw_browser(title, labels, NULL, n, sel, TR("Nessun canale in questa lista"));
		int top, row_h, page;
		browser_layout(&top, &row_h, &page);
		int code = wait_key();
		if (!code || quit_requested) return 1;
		code = menu_nav(code, &sel, n, page > 1 ? page : 1);
		if (!code) continue;
		if (code == KEY_TAB) return 1;
		if (code == KEY_ESC || code == KEY_BACKSPACE) return 0;
		if ((code != KEY_ENTER && code != KEY_PLAY && code != KEY_SPACE) || !n) continue;
		if (iptv_play(ids, n, &sel, title) == END_QUIT) return 1;
	}
}

// One list: its groups, or its channels when it has no groups. Returns 1 to
// quit the application.
static int iptv_list(int li)
{
	const char *wait[] = { TR("Carico l'elenco...") };
	char title[256];
	snprintf(title, sizeof(title), "IPTV / %s", iptv_list_label[li]);
	jf_screen(title, wait, 1);
	if (iptv_load(iptv_list_src[li]) < 0)
	{
		jf_message(title, TR("Lista non disponibile"));
		return 0;
	}
	iptv_make_groups();
	if (iptv_ngroups <= 1) return iptv_channels(NULL, title);

	static const char *labels[IPTV_MAX_GROUPS + 2];
	static int dirs[IPTV_MAX_GROUPS + 2];
	int n = 0;
	labels[n] = TR("Tutti i canali");
	dirs[n++] = 1;
	for (int k = 0; k < iptv_ngroups; k++)
	{
		labels[n] = iptv_group_label[k];
		dirs[n++] = 1;
	}
	if (iptv_no_group)
	{
		labels[n] = TR("Altri canali");
		dirs[n++] = 1;
	}
	int sel = 0;
	for (;;)
	{
		draw_browser(title, labels, dirs, n, sel, NULL);
		int top, row_h, page;
		browser_layout(&top, &row_h, &page);
		int code = wait_key();
		if (!code || quit_requested) return 1;
		code = menu_nav(code, &sel, n, page > 1 ? page : 1);
		if (!code) continue;
		if (code == KEY_TAB) return 1;
		if (code == KEY_ESC || code == KEY_BACKSPACE) return 0;
		if (code != KEY_ENTER && code != KEY_PLAY && code != KEY_SPACE) continue;
		char sub[460];
		snprintf(sub, sizeof(sub), "%.200s / %.200s", title, labels[sel]);
		const char *g = sel == 0 ? NULL : sel <= iptv_ngroups ? iptv_groups[sel - 1] : "";
		if (iptv_channels(g, sub)) return 1;
	}
}

// The IPTV source: the lists, or the only one. Returns 1 to quit the
// application.
static int iptv_browse(void)
{
	iptv_find_lists();
	if (!iptv_lists)
	{
		jf_message("IPTV", TR("Nessun canale in questa lista"));
		return 0;
	}
	if (iptv_lists == 1)
	{
		int r = iptv_list(0);
		iptv_free();
		return r;
	}
	static const char *labels[IPTV_MAX_LISTS];
	static int dirs[IPTV_MAX_LISTS];
	for (int i = 0; i < iptv_lists; i++)
	{
		labels[i] = iptv_list_label[i];
		dirs[i] = 1;
	}
	int sel = 0;
	for (;;)
	{
		draw_browser("IPTV", labels, dirs, iptv_lists, sel, NULL);
		int code = wait_key();
		if (!code || quit_requested) { iptv_free(); return 1; }
		code = menu_nav(code, &sel, iptv_lists, 1);
		if (!code) continue;
		if (code == KEY_TAB) { iptv_free(); return 1; }
		if (code == KEY_ESC || code == KEY_BACKSPACE) { iptv_free(); return 0; }
		if (code != KEY_ENTER && code != KEY_PLAY && code != KEY_SPACE) continue;
		if (iptv_list(sel)) { iptv_free(); return 1; }
	}
}
