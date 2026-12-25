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
// "Sintonizza canali" (first row of a list) tries every channel and writes
// the ones that play well, once each, to "<list> (sintonizzati).m3u" in
// /media/fat/IPTV (see Tuning below).
// ---------------------------------------------------------------------------

#include <ctype.h>
#include <dirent.h>

#define IPTV_DIR "/media/fat/IPTV"
#define IPTV_MAX_LISTS 32
#define IPTV_MAX_CH 20000
#define IPTV_MAX_TEXT (16 << 20) // the largest list read
#define IPTV_UA "VLC/3.0.20 LibVLC/3.0.20"
#define IPTV_FAV_FILE "/media/fat/linux/mediacenter_iptv_preferiti.m3u"
#define IPTV_FAV_MAX 999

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
	if (!access(IPTV_FAV_FILE, F_OK)) return 1; // the favourites, also with no list left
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
	if (u[0] == '/' && u[1] == '/' && iptv_is_url(src)) // "//host/path": the list's scheme
	{
		snprintf(dst, len, "%.*s%s", (int)(strchr(src, ':') - src + 1), src, u);
		return;
	}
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
static int iptv_goto = -1; // or the channel chosen by its number (its position)

// Channel numbers: three digits within 5 s choose the channel at that place
// in the list on the screen (001 the first). Digits after the third, or
// after 5 s, are ignored until the 5 s are over. The digits come from a USB
// keyboard or an IR receiver seen as a keyboard (FLIRC...), read straight
// from its device: the MiSTer passes the player only the controller's keys.
#define IPTV_NUM_SECS 5.0
static int iptv_num_val, iptv_num_len, iptv_cur_n, iptv_cur_pos;
static double iptv_num_t0 = -100, iptv_num_msg;

#define KBD_MAX 8
static int kbd_fd[KBD_MAX], kbd_ev[KBD_MAX], kbd_n; // fd -1: free
static double kbd_retry;

static int kbd_digit(int code)
{
	if (code >= KEY_1 && code <= KEY_9) return code - KEY_1 + 1;
	if (code == KEY_0) return 0;
	switch (code)
	{
	case KEY_KP0: return 0;
	case KEY_KP1: return 1;
	case KEY_KP2: return 2;
	case KEY_KP3: return 3;
	case KEY_KP4: return 4;
	case KEY_KP5: return 5;
	case KEY_KP6: return 6;
	case KEY_KP7: return 7;
	case KEY_KP8: return 8;
	case KEY_KP9: return 9;
	}
	if (code >= KEY_NUMERIC_0 && code <= KEY_NUMERIC_9) return code - KEY_NUMERIC_0;
	return -1;
}

// the input devices with digit keys, other than the MiSTer's own, not open
// yet (looked for again every 2 s: a keyboard plugged in later)
static void kbd_open(void)
{
	for (int i = 0; i < 32; i++)
	{
		int slot = -1, open_already = 0;
		for (int k = 0; k < kbd_n; k++)
		{
			if (kbd_fd[k] >= 0 && kbd_ev[k] == i) open_already = 1;
			if (kbd_fd[k] < 0 && slot < 0) slot = k;
		}
		if (open_already) continue;
		if (slot < 0 && kbd_n < KBD_MAX) slot = kbd_n;
		if (slot < 0) break;
		char path[32], name[64] = { 0 };
		snprintf(path, sizeof(path), "/dev/input/event%d", i);
		int fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
		if (fd < 0) continue;
		unsigned long bits[KEY_CNT / (8 * sizeof(long)) + 1];
		memset(bits, 0, sizeof(bits));
#define KBD_BIT(k) ((bits[(k) / (8 * sizeof(long))] >> ((k) % (8 * sizeof(long)))) & 1)
		int ok = ioctl(fd, EVIOCGNAME(sizeof(name) - 1), name) >= 0 && strcmp(name, MISTER_UINPUT_NAME) &&
			ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(bits)), bits) >= 0 &&
			((KBD_BIT(KEY_1) && KBD_BIT(KEY_0)) || KBD_BIT(KEY_KP1) || KBD_BIT(KEY_NUMERIC_1));
#undef KBD_BIT
		if (!ok) { close(fd); continue; }
		printf("mediacenter: IPTV: cifre dei canali da %s (%s)\n", path, name);
		kbd_fd[slot] = fd;
		kbd_ev[slot] = i;
		if (slot == kbd_n) kbd_n++;
	}
}

// input_extra while a live channel plays: the next digit key, or 0
static int kbd_key(double now)
{
	if (now >= kbd_retry)
	{
		kbd_open();
		kbd_retry = now + 2.0;
	}
	for (int i = 0; i < kbd_n; i++)
	{
		struct input_event ev;
		while (kbd_fd[i] >= 0)
		{
			ssize_t r = read(kbd_fd[i], &ev, sizeof(ev));
			if (r != (ssize_t)sizeof(ev))
			{
				if (r < 0 && errno != EAGAIN && errno != EINTR) { close(kbd_fd[i]); kbd_fd[i] = -1; }
				break;
			}
			if (ev.type == EV_KEY && ev.value == 1 && kbd_digit(ev.code) >= 0)
			{
				printf("mediacenter: IPTV: cifra %d a %.1f s\n", kbd_digit(ev.code), now);
				return ev.code;
			}
		}
	}
	return 0;
}

// the keys pressed while no channel played are dropped
static void kbd_drain(void)
{
	struct input_event ev;
	for (int i = 0; i < kbd_n; i++)
		while (kbd_fd[i] >= 0 && read(kbd_fd[i], &ev, sizeof(ev)) == (ssize_t)sizeof(ev)) {}
}

static void iptv_num_reset(void)
{
	iptv_num_val = iptv_num_len = 0;
	iptv_num_t0 = -100;
	iptv_num_msg = 0;
}

// a digit of a channel number: 1 used, 2 used and the channel changes
static int iptv_num_key(int d)
{
	double now = now_seconds();
	if (now - iptv_num_t0 > IPTV_NUM_SECS)
	{
		iptv_num_t0 = now;
		iptv_num_val = iptv_num_len = 0;
		iptv_num_msg = 0;
	}
	if (iptv_num_len >= 3) return 1; // the number is done: ignored until the 5 s end
	iptv_num_val = iptv_num_val * 10 + d;
	if (++iptv_num_len < 3) return 1;
	int n = iptv_num_val;
	printf("mediacenter: IPTV: numero %03d su %d canali\n", n, iptv_cur_n);
	if (n < 1 || n > iptv_cur_n)
	{
		iptv_num_msg = now + 3.0;
		return 1;
	}
	if (n - 1 == iptv_cur_pos) return 1; // the channel on the screen
	iptv_goto = n - 1;
	iptv_zap = 0;
	return 2;
}

// Live: no seeking, no pause; left and right change channel, B goes back.
// A channel with a length (a film in the list) keeps the normal keys.
static int iptv_key(int code)
{
	if (mc.duration > 0) return 0;
	int d = kbd_digit(code);
	if (d >= 0) return iptv_num_key(d);
	switch (code)
	{
	case KEY_RIGHT:
	case KEY_NEXTSONG:
		iptv_zap = 1;
		iptv_num_reset();
		return 2;
	case KEY_LEFT:
	case KEY_PREVIOUSSONG:
		iptv_zap = -1;
		iptv_num_reset();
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
	double now = now_seconds();
	static char num[64];
	if (now < iptv_num_msg) info->state_label = "Canale non presente";
	else if (iptv_num_len > 0 && iptv_num_len < 3 && now - iptv_num_t0 <= IPTV_NUM_SECS)
	{
		char dg[4] = "---";
		for (int k = 0, v = iptv_num_val; k < iptv_num_len; k++, v /= 10) dg[iptv_num_len - 1 - k] = (char)('0' + v % 10);
		snprintf(num, sizeof(num), "%s %s", TR("Canale"), dg);
		info->state_label = num;
	}
	info->legend = legend_live;
	info->legend_n = sizeof(legend_live) / sizeof(legend_live[0]);
}

static int iptv_max_h(void)
{
	const char *e = getenv("MC_IPTV_MAX");
	if (!e || !*e) return 720;
	int h = atoi(e);
	// 0: any height. Still above 0, as media_max_h > 0 is what marks a
	// channel for the player (variants, read ahead, 50 fps at 25...)
	return h > 0 ? h : 100000;
}

// Plays channel ids[*pos]: ids are the positions in iptv_ch of the n
// channels on the screen, through which the arrows go on; *pos is left on
// the last channel played. Returns END_QUIT to quit the application.
static int iptv_play(const int *ids, int n, int *pos, const char *title)
{
	if (boot_wait()) return END_BACK;
	int tries = 0;
	iptv_num_reset(); // nothing left from a channel opened before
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
		if (live) nr_start(); // the network read ahead in its own thread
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
		iptv_goto = -1;
		iptv_cur_n = n;
		iptv_cur_pos = *pos;
		play_key_hook = iptv_key;
		play_osd_hook = iptv_osd;
		if (live) { kbd_drain(); input_extra = kbd_key; }
		double t0 = now_seconds();
		int r = media_play(0);
		input_extra = NULL;
		play_key_hook = NULL;
		play_osd_hook = NULL;
		aui_path = NULL;
		native_fb = 0;
		if (!(mc.audio_only && fb_menu)) fb_native(0, 0, 0);
		media_close();
		media_max_h = 0;
		if (r == END_QUIT || quit_requested) return END_QUIT;

		if (r == END_GOTO && iptv_goto >= 0 && iptv_goto < n)
		{
			*pos = iptv_goto;
			tries = 0;
			continue;
		}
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

// --- Tuning ----------------------------------------------------------------------
//
// "Sintonizza canali": every channel of the list is opened for a few seconds
// (a few at a time, nothing is played) and the ones this player shows well
// are written to a new list, "<list> (sintonizzati).m3u" in /media/fat/IPTV:
//   6  H.264 up to 30 fps, 1024..2048 x up to 720, progressive (accelerator)
//   5  the same above 720 lines (1080p25/30, accelerator)
//   4  up to 30 fps, up to 720 x 576 (light on the ARM)
//   3  H.264 720p above 30 fps, progressive (accelerator, every other picture)
//   2  up to 30 fps, other sizes up to 1280 x 720 (ARM, e.g. 960 x 540)
//   0  left out: not opened, no picture decoder (HEVC...), 1080 above 30
//      fps, 50 fps on the ARM, interlaced HD (on the ARM)
// Audio only channels (radio) get 1. Of the channels with the same name
// (without "(1080p)", "[Geo-blocked]", circled letters, "HD"...) only the one
// with the most points stays, the first in the list between equals.

#define IPTV_TUNE_THREADS 3  // at most, see iptv_tune_threads
#define IPTV_TUNE_SECS 12.0 // the longest a channel is tried

typedef struct
{
	int tried; // 0: not tried (B pressed first)
	int score;
	int w, h;
	double fps;
	char why[48];
} iptv_tune_t;

static iptv_tune_t *iptv_tres;
static int iptv_tnext, iptv_tdone, iptv_tgood;
static volatile int iptv_tstop;
static pthread_mutex_t iptv_tlock = PTHREAD_MUTEX_INITIALIZER;

typedef struct { double deadline; } iptv_cb_t;

static int iptv_tune_cb(void *o)
{
	return iptv_tstop || now_seconds() > ((iptv_cb_t *)o)->deadline;
}

// An attribute of #EXT-X-STREAM-INF (RESOLUTION=, BANDWIDTH=, CODECS="...").
static void iptv_hls_attr(const char *line, const char *attr, char *dst, size_t len)
{
	dst[0] = 0;
	size_t al = strlen(attr);
	for (const char *p = strchr(line, ':'); p && *p; p++)
	{
		if ((p[-1] == ':' || p[-1] == ',') && !strncasecmp(p, attr, al) && p[al] == '=')
		{
			p += al + 1;
			size_t n = *p == '"' ? strcspn(++p, "\"") : strcspn(p, ",");
			snprintf(dst, len, "%.*s", (int)n, p);
			return;
		}
		if (*p == '"') { p = strchr(p + 1, '"'); if (!p) return; }
	}
}

// When url is an HLS master list, the address of the version the player
// would choose (as pick_variant: the tallest up to maxh, the lowest when
// all are taller, none that this player cannot decode) into dst; otherwise
// dst = url. Only the start of the address is read.
static void iptv_tune_variant(const iptv_ch_t *c, int maxh, iptv_cb_t *cb, char *dst, size_t dlen)
{
	snprintf(dst, dlen, "%s", c->url);
	AVDictionary *o = NULL;
	iptv_set_opts(&o, c->ua, c->ref);
	av_dict_set(&o, "rw_timeout", "5000000", 0);
	AVIOInterruptCB icb = { iptv_tune_cb, cb };
	AVIOContext *pb = NULL;
	int r = avio_open2(&pb, c->url, AVIO_FLAG_READ, &icb, &o);
	av_dict_free(&o);
	if (r < 0) return;
	enum { MAX = 1 << 20 };
	char *buf = (char *)malloc(MAX);
	if (!buf) { avio_closep(&pb); return; }
	// the first 16 bytes alone: a stream (not a list) is left at once
	int len = avio_read(pb, (unsigned char *)buf, 16);
	if (len < 10 || strncmp(buf + ((unsigned char)buf[0] == 0xEF ? 3 : 0), "#EXTM3U", 7)) len = 0; // BOM
	while (len > 0 && len < MAX - 1)
	{
		int n = avio_read(pb, (unsigned char *)buf + len, MAX - 1 - len);
		if (n <= 0) break;
		len += n;
	}
	if (len < 0) len = 0;
	// the address after the redirections: the versions are relative to it
	uint8_t *loc = NULL;
	av_opt_get(pb, "location", AV_OPT_SEARCH_CHILDREN, &loc);
	char base[2048];
	snprintf(base, sizeof(base), "%s", loc && *loc ? (const char *)loc : c->url);
	av_free(loc);
	avio_closep(&pb);
	buf[len] = 0;
	if (!strstr(buf, "#EXT-X-STREAM-INF")) { free(buf); return; }

	int best_h = -1, low_h = -1;
	long long best_bw = -1;
	char best[2048] = "", low[2048] = "", inf[1024] = "";
	for (char *p = buf, *nl; *p; p = nl)
	{
		nl = p + strcspn(p, "\r\n");
		char save = *nl;
		*nl = 0;
		if (!strncmp(p, "#EXT-X-STREAM-INF", 17)) snprintf(inf, sizeof(inf), "%s", p);
		else if (inf[0] && *p && *p != '#')
		{
			char res[32], bw[32], codecs[128];
			iptv_hls_attr(inf, "RESOLUTION", res, sizeof(res));
			iptv_hls_attr(inf, "BANDWIDTH", bw, sizeof(bw));
			iptv_hls_attr(inf, "CODECS", codecs, sizeof(codecs));
			inf[0] = 0;
			int w = 0, h = 0;
			sscanf(res, "%dx%d", &w, &h);
			int other = strstr(codecs, "hvc1") || strstr(codecs, "hev1") || strstr(codecs, "av01") || strstr(codecs, "vp09");
			if (h > 0 && !other)
			{
				long long b = atoll(bw);
				char u[2048];
				iptv_join(u, sizeof(u), base, p);
				if (h <= maxh && (h > best_h || (h == best_h && b > best_bw))) { best_h = h; best_bw = b; snprintf(best, sizeof(best), "%s", u); }
				if (low_h < 0 || h < low_h) { low_h = h; snprintf(low, sizeof(low), "%s", u); }
			}
		}
		*nl = save;
		while (*nl == '\r' || *nl == '\n') nl++;
	}
	free(buf);
	// without RESOLUTION FFmpeg reads all the versions, as the player does
	if (best[0]) snprintf(dst, dlen, "%s", best);
	else if (low[0]) snprintf(dst, dlen, "%s", low);
}

static void iptv_tune_one(const iptv_ch_t *c, int maxh, iptv_tune_t *t)
{
	iptv_cb_t cb = { now_seconds() + IPTV_TUNE_SECS };
	char url[2048];
	iptv_tune_variant(c, maxh ? maxh : 100000, &cb, url, sizeof(url));
	if (iptv_tstop) { snprintf(t->why, sizeof(t->why), "fermato"); return; }

	AVFormatContext *fmt = avformat_alloc_context();
	if (!fmt) return;
	fmt->interrupt_callback.callback = iptv_tune_cb;
	fmt->interrupt_callback.opaque = &cb;
	AVDictionary *o = NULL;
	iptv_set_opts(&o, c->ua, c->ref);
	av_dict_set(&o, "rw_timeout", "5000000", 0);
	av_dict_set(&o, "analyzeduration", "3000000", 0);
	av_dict_set(&o, "probesize", "3000000", 0);
	int r = avformat_open_input(&fmt, url, NULL, &o);
	av_dict_free(&o);
	if (r < 0)
	{
		snprintf(t->why, sizeof(t->why), "non si apre");
		return; // fmt freed by avformat_open_input
	}
	if (avformat_find_stream_info(fmt, NULL) < 0)
	{
		snprintf(t->why, sizeof(t->why), "flusso non leggibile");
		avformat_close_input(&fmt);
		return;
	}
	// the picture the player would show (pick_variant)
	int v = -1, low = -1, audio = 0, undecodable = 0;
	for (unsigned i = 0; i < fmt->nb_streams; i++)
	{
		AVCodecParameters *p = fmt->streams[i]->codecpar;
		if (p->codec_type == AVMEDIA_TYPE_AUDIO && avcodec_find_decoder(p->codec_id)) audio = 1;
		if (p->codec_type != AVMEDIA_TYPE_VIDEO || (fmt->streams[i]->disposition & AV_DISPOSITION_ATTACHED_PIC)) continue;
		if (!avcodec_find_decoder(p->codec_id)) { undecodable = 1; continue; } // HEVC...: its size may be unknown
		if (p->height <= 0) continue;
		int h = p->height, mh = maxh ? maxh : 100000;
		if (h <= mh && (v < 0 || h > fmt->streams[v]->codecpar->height)) v = (int)i;
		if (low < 0 || h < fmt->streams[low]->codecpar->height) low = (int)i;
	}
	if (v < 0) v = low;
	if (v < 0)
	{
		if (audio && !undecodable) { t->score = 1; snprintf(t->why, sizeof(t->why), "solo audio"); }
		else snprintf(t->why, sizeof(t->why), undecodable ? "video non decodificabile" : "nessuna immagine");
		avformat_close_input(&fmt);
		return;
	}
	AVStream *st = fmt->streams[v];
	AVCodecParameters *p = st->codecpar;
	double fps = av_q2d(st->avg_frame_rate);
	if (fps <= 0 || fps > 200) fps = av_q2d(st->r_frame_rate);
	int inter = p->field_order != AV_FIELD_PROGRESSIVE && p->field_order != AV_FIELD_UNKNOWN;
	int accel = p->codec_id == AV_CODEC_ID_H264 && !inter && p->width >= 1024 && p->width <= 2048 &&
		p->height >= 400 && p->height <= 1088 && (p->format == AV_PIX_FMT_YUV420P || p->format < 0);
	t->w = p->width;
	t->h = p->height;
	t->fps = fps;
	if (fps <= 31)
	{
		if (accel) t->score = p->height <= 720 ? 6 : 5;
		else if (p->width * p->height <= 720 * 576) t->score = 4;
		else if (!inter && p->width * p->height <= 1280 * 720) t->score = 2;
		else snprintf(t->why, sizeof(t->why), inter ? "interlacciato HD" : "troppo grande");
	}
	else if (accel && p->height <= 720) t->score = 3;
	else snprintf(t->why, sizeof(t->why), "%.0f fps", fps);
	avformat_close_input(&fmt);
}

static void *iptv_tune_thread(void *arg)
{
	int maxh = *(int *)arg;
	for (;;)
	{
		pthread_mutex_lock(&iptv_tlock);
		int i = iptv_tstop ? iptv_count : iptv_tnext++;
		pthread_mutex_unlock(&iptv_tlock);
		if (i >= iptv_count) return NULL;
		iptv_tune_t t;
		memset(&t, 0, sizeof(t));
		iptv_tune_one(&iptv_ch[i], maxh, &t);
		t.tried = !iptv_tstop || t.score; // stopped meanwhile: as not tried
		pthread_mutex_lock(&iptv_tlock);
		iptv_tres[i] = t;
		iptv_tdone++;
		if (t.score) iptv_tgood++;
		pthread_mutex_unlock(&iptv_tlock);
	}
}

// A channel's name for finding the same channel twice: lower case, without
// what is between brackets, circled letters, "HD", "FHD", "SD", "UHD", "4K".
static void iptv_same_key(const char *name, char *dst, size_t len)
{
	size_t n = 0;
	int depth = 0;
	for (const unsigned char *p = (const unsigned char *)name; *p && n + 2 < len; p++)
	{
		if (p[0] == 0xE2 && (p[1] == 0x92 || p[1] == 0x93) && p[2]) { p += 2; continue; } // circled letters
		if (*p == '(' || *p == '[') { depth++; continue; }
		if ((*p == ')' || *p == ']') && depth) { depth--; continue; }
		if (depth) continue;
		int ch = *p < 0x80 ? tolower(*p) : *p;
		if (!isalnum(ch) && ch < 0x80) ch = ' ';
		if (ch == ' ' && (!n || dst[n - 1] == ' ')) continue;
		dst[n++] = (char)ch;
	}
	while (n && dst[n - 1] == ' ') n--;
	dst[n] = 0;
	if (!n) return; // nothing left: the caller makes it unique
	static const char *const tail[] = { " hd", " fhd", " sd", " uhd", " 4k" };
	for (unsigned k = 0; k < sizeof(tail) / sizeof(tail[0]); k++)
	{
		size_t tl = strlen(tail[k]);
		if (n > tl && !strcmp(dst + n - tl, tail[k])) { n -= tl; dst[n] = 0; break; }
	}
}

static char (*iptv_keys)[128];

static int iptv_cmp_keys(const void *a, const void *b)
{
	int i = *(const int *)a, j = *(const int *)b;
	int r = strcmp(iptv_keys[i], iptv_keys[j]);
	return r ? r : i - j;
}

// Writes s to f with no line break or quote in it.
static void iptv_put(FILE *f, const char *s)
{
	for (; *s; s++) fputc(*s == '\r' || *s == '\n' ? ' ' : *s == '"' ? '\'' : *s, f);
}

// How many channels are tried at a time: 3, or 1 when nearly all the
// channels are on one server (paid lists often allow one stream at a
// time); MC_IPTV_SCAN_THREADS=1..3 chooses.
static int iptv_tune_threads(void)
{
	const char *e = getenv("MC_IPTV_SCAN_THREADS");
	if (e && atoi(e) >= 1) return atoi(e) < IPTV_TUNE_THREADS ? atoi(e) : IPTV_TUNE_THREADS;
	// the most common server (majority vote, then counted)
	const char *cand = NULL;
	size_t cl = 0;
	int votes = 0, same = 0;
	for (int pass = 0; pass < 2; pass++)
		for (int i = 0; i < iptv_count; i++)
		{
			const char *h = strstr(iptv_ch[i].url, "://");
			h = h ? h + 3 : iptv_ch[i].url;
			size_t n = strcspn(h, "/?#");
			int eq = cand && n == cl && !strncmp(cand, h, n);
			if (pass) same += eq;
			else if (!votes) { cand = h; cl = n; votes = 1; }
			else votes += eq ? 1 : -1;
		}
	return iptv_count >= 4 && same * 10 >= iptv_count * 9 ? 1 : IPTV_TUNE_THREADS;
}

// Tunes the list loaded (iptv_ch), number li. Returns 1 to quit the application.
static int iptv_tune(int li)
{
	char title[256];
	snprintf(title, sizeof(title), "IPTV / %s", iptv_list_label[li]);
	if (!iptv_count) { jf_message(title, TR("Nessun canale in questa lista")); return 0; }
	iptv_tres = (iptv_tune_t *)calloc(iptv_count, sizeof(iptv_tune_t));
	if (!iptv_tres) return 0;
	jf_net_init();
	int maxh = iptv_max_h();
	iptv_tnext = iptv_tdone = iptv_tgood = 0;
	iptv_tstop = 0;
	printf("mediacenter: IPTV: sintonizzo %d canali di %s, %d alla volta\n", iptv_count, iptv_list_label[li], iptv_tune_threads());
	double t0 = now_seconds();
	pthread_t th[IPTV_TUNE_THREADS];
	int nth = 0;
	int want = iptv_tune_threads();
	for (int k = 0; k < want; k++)
		if (!pthread_create(&th[nth], NULL, iptv_tune_thread, &maxh)) nth++;
	int quit = 0;
	for (;;)
	{
		pthread_mutex_lock(&iptv_tlock);
		int done = iptv_tdone, good = iptv_tgood;
		pthread_mutex_unlock(&iptv_tlock);
		if (done >= iptv_count || !nth) break;
		char l1[128], l2[128];
		snprintf(l1, sizeof(l1), TR("Provati %d di %d"), done, iptv_count);
		snprintf(l2, sizeof(l2), TR("Compatibili: %d"), good);
		const char *lines[] = { TR("Sintonizzo i canali..."), "", l1, l2, "", TR("B Ferma e salva") };
		jf_screen(title, lines, 6);
		int code = wait_key_for(0.5);
		if (quit_requested) { quit = 1; iptv_tstop = 1; }
		if (code == KEY_ESC || code == KEY_BACKSPACE || code == KEY_STOP) iptv_tstop = 1;
		if (iptv_tstop)
		{
			const char *wait[] = { TR("Sintonizzo i canali..."), "", l1, l2 };
			jf_screen(title, wait, 4);
			break;
		}
	}
	for (int k = 0; k < nth; k++) pthread_join(th[k], NULL);
	int tried = 0;
	for (int i = 0; i < iptv_count; i++) tried += iptv_tres[i].tried;

	// the best of the channels with the same name, where the first of them
	// is in the list (sorted by name, then by place in the list)
	iptv_keys = (char (*)[128])malloc((size_t)iptv_count * 128);
	int *order = (int *)malloc(iptv_count * sizeof(int));
	int *rep = (int *)malloc(iptv_count * sizeof(int)); // the channel written at this place, -1 none
	int kept = 0, untried = 0;
	if (iptv_keys && order && rep)
	{
		for (int i = 0; i < iptv_count; i++)
		{
			iptv_same_key(iptv_ch[i].name, iptv_keys[i], 128);
			if (!iptv_keys[i][0]) snprintf(iptv_keys[i], 128, "\001%d", i); // no name left: never the same as another
			order[i] = i;
			rep[i] = -1;
			iptv_tune_t *t = &iptv_tres[i];
			if (t->score) printf("mediacenter: IPTV: sintonia \"%s\": %dx%d %.0f fps, punti %d\n", iptv_ch[i].label, t->w, t->h, t->fps, t->score);
			else if (t->tried) printf("mediacenter: IPTV: sintonia \"%s\": scartato (%s)\n", iptv_ch[i].label, t->why[0] ? t->why : "?");
		}
		qsort(order, iptv_count, sizeof(int), iptv_cmp_keys);
		for (int a = 0; a < iptv_count;)
		{
			int b = a, best = -1;
			while (b < iptv_count && !strcmp(iptv_keys[order[b]], iptv_keys[order[a]]))
			{
				int i = order[b++];
				if (iptv_tres[i].score && (best < 0 || iptv_tres[i].score > iptv_tres[best].score)) best = i;
			}
			if (best >= 0) { rep[order[a]] = best; kept++; }
			// stopped with B: the channels not tried stay as they are (all of
			// them, where no channel of that name was found working)
			else
				for (int k = a; k < b; k++)
					if (!iptv_tres[order[k]].tried) { rep[order[k]] = order[k]; untried++; }
			a = b;
		}
	}

	char base[200];
	snprintf(base, sizeof(base), "%s", iptv_list_label[li]);
	if (iptv_is_m3u(base)) *strrchr(base, '.') = 0;
	for (char *q = base; *q; q++) if (*q == '/' || *q == '\\') *q = '-';
	const char *suffix = " (sintonizzati)";
	size_t bl = strlen(base), sl = strlen(suffix);
	char path[512], tmp[520];
	snprintf(path, sizeof(path), "%s/%s%s.m3u", IPTV_DIR, base, bl > sl && !strcmp(base + bl - sl, suffix) ? "" : suffix);
	snprintf(tmp, sizeof(tmp), "%s.tmp", path);
	int saved = 0;
	if (kept)
	{
		mkdir(IPTV_DIR, 0755);
		FILE *f = fopen(tmp, "w");
		if (f)
		{
			fprintf(f, "#EXTM3U\n");
			for (int i = 0; i < iptv_count; i++)
			{
				if (rep[i] < 0) continue;
				iptv_ch_t *c = &iptv_ch[rep[i]];
				fprintf(f, "#EXTINF:-1");
				if (c->group[0]) { fprintf(f, " group-title=\""); iptv_put(f, c->group); fprintf(f, "\""); }
				fprintf(f, ",");
				iptv_put(f, c->name);
				fprintf(f, "\n");
				if (c->ua) { fprintf(f, "#EXTVLCOPT:http-user-agent="); iptv_put(f, c->ua); fprintf(f, "\n"); }
				if (c->ref) { fprintf(f, "#EXTVLCOPT:http-referrer="); iptv_put(f, c->ref); fprintf(f, "\n"); }
				iptv_put(f, c->url);
				fprintf(f, "\n");
			}
			saved = !fflush(f) && !fsync(fileno(f));
			saved = !fclose(f) && saved;
			if (saved) saved = !rename(tmp, path);
			if (!saved) unlink(tmp);
		}
		if (!saved) printf("mediacenter: IPTV: %s non scritto (%s)\n", path, strerror(errno));
	}
	printf("mediacenter: IPTV: sintonia finita in %.0f s: provati %d di %d, compatibili %d, tenuti %d (senza doppioni), non provati tenuti %d%s%s\n",
		now_seconds() - t0, tried, iptv_count, iptv_tgood, kept, untried, saved ? ", salvati in " : "", saved ? path : "");
	free(iptv_keys);
	iptv_keys = NULL;
	free(order);
	free(rep);
	free(iptv_tres);
	iptv_tres = NULL;
	if (quit) return 1;

	char l1[128], l2[128], name[300];
	snprintf(l1, sizeof(l1), TR("Canali compatibili: %d su %d"), kept, tried);
	snprintf(l2, sizeof(l2), TR("Non provati (tenuti): %d"), untried);
	jf_ascii(name, sizeof(name), strrchr(path, '/') + 1);
	const char *ok[] = { l1, untried ? l2 : "", "", TR("Salvata come:"), name };
	const char *none[] = { l1, "", TR("Nessun canale funziona") };
	const char *fail[] = { l1, "", TR("Lista non salvata") };
	if (saved) jf_screen(title, ok, 5);
	else if (!kept) jf_screen(title, none, 3);
	else jf_screen(title, fail, 3);
	wait_key_for(30.0);
	return quit_requested;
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

// The channels of a group (NULL: all, "": those without a group); with
// tune_li >= 0 (a list without groups) "Sintonizza canali" comes first.
// Returns 1 to quit the application.
// Favourites: channels of any list, kept in their own M3U file and shown
// as "Preferiti", the first entry of the lists. Y in a list of channels adds
// or takes away the channel on the cursor (the same address).
typedef struct
{
	char *name, *url, *ua, *ref;
	unsigned hash; // of url, to find it quickly
} iptv_fav_t;
static iptv_fav_t iptv_fav[IPTV_FAV_MAX];
static int iptv_nfav, iptv_fav_read;

static unsigned fav_hash(const char *s)
{
	unsigned h = 2166136261u;
	for (; *s; s++) h = (h ^ (unsigned char)*s) * 16777619u;
	return h;
}

static void fav_free(iptv_fav_t *v)
{
	free(v->name); free(v->url); free(v->ua); free(v->ref);
	memset(v, 0, sizeof(*v));
}

static int fav_find(const char *url);

static void fav_load(void)
{
	if (iptv_fav_read) return;
	iptv_fav_read = 1;
	FILE *f = fopen(IPTV_FAV_FILE, "r");
	if (!f) return;
	char buf[4096], *name = NULL, *ua = NULL, *ref = NULL;
	while (fgets(buf, sizeof(buf), f))
	{
		char *line = buf;
		if ((unsigned char)line[0] == 0xEF && (unsigned char)line[1] == 0xBB && (unsigned char)line[2] == 0xBF) line += 3; // BOM
		size_t l = strlen(line);
		while (l && (line[l - 1] == '\n' || line[l - 1] == '\r')) line[--l] = 0;
		// spaces at the end only off the # lines: an address is kept as
		// written (fav_save writes it as the list gave it)
		if (line[0] == '#') while (l && (line[l - 1] == ' ' || line[l - 1] == '\t')) line[--l] = 0;
		if (!strncasecmp(line, "#EXTINF:", 8))
		{
			free(name);
			name = strdup(iptv_extinf_name(line));
		}
		else if (!strncasecmp(line, "#EXTVLCOPT:http-user-agent=", 27)) { free(ua); ua = strdup(line + 27); }
		else if (!strncasecmp(line, "#EXTVLCOPT:http-referrer=", 25)) { free(ref); ref = strdup(line + 25); }
		else if (!strncasecmp(line, "#EXTVLCOPT:http-referer=", 24)) { free(ref); ref = strdup(line + 24); }
		else if (line[0] && line[0] != '#' && fav_find(line) >= 0)
		{
			// the same address twice (a file edited by hand): once
			free(name); free(ua); free(ref);
			name = ua = ref = NULL;
		}
		else if (line[0] && line[0] != '#' && iptv_nfav < IPTV_FAV_MAX)
		{
			iptv_fav_t *v = &iptv_fav[iptv_nfav];
			v->name = name && *name ? name : strdup(line);
			if (v->name != name) free(name);
			v->url = strdup(line);
			v->ua = ua;
			v->ref = ref;
			name = ua = ref = NULL;
			if (v->name && v->url)
			{
				v->hash = fav_hash(v->url);
				iptv_nfav++;
			}
			else fav_free(v);
		}
	}
	free(name);
	free(ua);
	free(ref);
	fclose(f);
	printf("mediacenter: IPTV: %d preferiti\n", iptv_nfav);
}

// Writes s to f with no line break in it (an address kept as it is).
static void fav_put(FILE *f, const char *s)
{
	for (; *s; s++) fputc(*s == '\r' || *s == '\n' ? ' ' : *s, f);
}

// Returns 0 if the file could not be written.
static int fav_save(void)
{
	// no favourites left: no file (the IPTV source then goes away with the
	// last list)
	if (!iptv_nfav)
	{
		if (!unlink(IPTV_FAV_FILE) || errno == ENOENT) return 1;
		printf("mediacenter: IPTV: preferiti non salvati (%s)\n", strerror(errno));
		return 0;
	}
	const char *tmp = IPTV_FAV_FILE ".tmp";
	FILE *f = fopen(tmp, "w");
	if (!f) { printf("mediacenter: IPTV: preferiti non salvati (%s)\n", strerror(errno)); return 0; }
	fprintf(f, "#EXTM3U\n");
	for (int i = 0; i < iptv_nfav; i++)
	{
		iptv_fav_t *v = &iptv_fav[i];
		fprintf(f, "#EXTINF:-1,");
		iptv_put(f, v->name);
		fprintf(f, "\n");
		if (v->ua) { fprintf(f, "#EXTVLCOPT:http-user-agent="); fav_put(f, v->ua); fprintf(f, "\n"); }
		if (v->ref) { fprintf(f, "#EXTVLCOPT:http-referrer="); fav_put(f, v->ref); fprintf(f, "\n"); }
		fav_put(f, v->url);
		fprintf(f, "\n");
	}
	int ok = !ferror(f) && !fflush(f) && !fsync(fileno(f));
	int err = errno;
	if (fclose(f)) { ok = 0; err = errno; }
	if (ok && !rename(tmp, IPTV_FAV_FILE)) return 1;
	if (ok) err = errno;
	printf("mediacenter: IPTV: preferiti non salvati (%s)\n", strerror(err));
	unlink(tmp);
	return 0;
}

static int fav_find(const char *url)
{
	if (!iptv_nfav) return -1;
	unsigned h = fav_hash(url);
	for (int i = 0; i < iptv_nfav; i++)
		if (iptv_fav[i].hash == h && !strcmp(iptv_fav[i].url, url)) return i;
	return -1;
}

// 1 added, 0 taken away, -1 the favourites are full, -2 not saved (the
// change stays until the application closes)
static int fav_toggle(const iptv_ch_t *c)
{
	int k = fav_find(c->url);
	if (k >= 0)
	{
		iptv_fav_t *v = &iptv_fav[k];
		fav_free(v);
		memmove(v, v + 1, (size_t)(iptv_nfav - k - 1) * sizeof(*v));
		iptv_nfav--;
		memset(&iptv_fav[iptv_nfav], 0, sizeof(*v));
		printf("mediacenter: IPTV: tolto dai preferiti \"%s\"\n", c->label);
		return fav_save() ? 0 : -2;
	}
	if (iptv_nfav >= IPTV_FAV_MAX) return -1;
	iptv_fav_t *v = &iptv_fav[iptv_nfav];
	v->name = strdup(c->name);
	v->url = strdup(c->url);
	v->ua = c->ua ? strdup(c->ua) : NULL;
	v->ref = c->ref ? strdup(c->ref) : NULL;
	if (!v->name || !v->url || (c->ua && !v->ua) || (c->ref && !v->ref)) { fav_free(v); return -2; }
	v->hash = fav_hash(v->url);
	iptv_nfav++;
	printf("mediacenter: IPTV: aggiunto ai preferiti \"%s\"\n", c->label);
	return fav_save() ? 1 : -2;
}

// The favourites as the channels of a list (iptv_ch), from memory: what Y
// changed shows even if the file could not be written.
static void fav_to_channels(void)
{
	iptv_free();
	if (!iptv_ch) iptv_ch = (iptv_ch_t *)calloc(IPTV_MAX_CH, sizeof(iptv_ch_t));
	if (!iptv_ch) return;
	for (int i = 0; i < iptv_nfav; i++)
	{
		iptv_fav_t *v = &iptv_fav[i];
		iptv_ch_t *c = &iptv_ch[iptv_count];
		char lab[512];
		iptv_ascii(lab, sizeof(lab), v->name);
		c->name = strdup(v->name);
		c->label = strdup(lab);
		c->url = strdup(v->url);
		c->group = strdup("");
		c->ua = iptv_dup(v->ua);
		c->ref = iptv_dup(v->ref);
		if (c->name && c->label && c->url && c->group) iptv_count++;
		else
		{
			free(c->name); free(c->label); free(c->url); free(c->group); free(c->ua); free(c->ref);
			memset(c, 0, sizeof(*c));
		}
	}
}

// The channels of a list (of one group, or all with group NULL). numbered:
// 001, 002... before the names, the numbers typed during a channel; favs:
// only the favourites (the "Preferiti" list). A favourite has "* " before
// its name. Returns 1 to quit the application.
#define IPTV_ROW_W 240
static int iptv_channels(const char *group, const char *title, int tune_li, int numbered, int favs)
{
	static int ids[IPTV_MAX_CH];
	static const char *labels[IPTV_MAX_CH + 1];
	char *text = (char *)malloc((size_t)(iptv_count ? iptv_count : 1) * IPTV_ROW_W);
	if (!text) return 0;
	fav_load();
	int off = tune_li >= 0, n = 0, sel = 0, built = 0, ret = 0;
	for (;;)
	{
		if (!built)
		{
			built = 1;
			n = 0;
			if (off) labels[0] = TR("Sintonizza canali");
			for (int i = 0; i < iptv_count; i++)
			{
				if (group && strcmp(iptv_ch[i].group, group)) continue;
				int fav = iptv_nfav && fav_find(iptv_ch[i].url) >= 0;
				if (favs && !fav) continue;
				char *t = text + (size_t)n * IPTV_ROW_W, nb[16] = "";
				if (numbered) snprintf(nb, sizeof(nb), "%03d ", n + 1);
				snprintf(t, IPTV_ROW_W, "%s%s%s", nb, fav && !favs ? "* " : "", iptv_ch[i].label);
				ids[n] = i;
				labels[off + n] = t;
				n++;
			}
		}
		int total = off + n;
		if (sel >= total) sel = total ? total - 1 : 0;
		// the Y key's help only on this screen (not on those of the
		// channel being opened or tuned, drawn by the same function)
		browser_help = "A Apri  B Indietro  Y Preferito  \x10\x11 Pagina  X Esci";
		browser_help_short = "A Apri  B Indietro  Y Preferito  X Esci";
		draw_browser(title, labels, NULL, total, sel, TR("Nessun canale in questa lista"));
		browser_help = browser_help_short = NULL;
		int top, row_h, page;
		browser_layout(&top, &row_h, &page);
		int code = wait_key();
		if (!code || quit_requested) { ret = 1; break; }
		code = menu_nav(code, &sel, total, page > 1 ? page : 1);
		if (!code) continue;
		if (code == KEY_TAB) { ret = 1; break; }
		if (code == KEY_ESC || code == KEY_BACKSPACE) break;
		if (code == KEY_SPACE)
		{
			// Y: the channel on the cursor in or out of the favourites
			if (!total || (off && sel == 0)) continue;
			int r = fav_toggle(&iptv_ch[ids[sel - off]]);
			if (r == -1) jf_message(title, TR("Preferiti pieni (999)"));
			else if (r == -2) jf_message(title, TR("Preferiti non salvati"));
			built = 0;
			continue;
		}
		if ((code != KEY_ENTER && code != KEY_PLAY) || !total) continue;
		if (off && sel == 0)
		{
			if (iptv_tune(tune_li)) { ret = 1; break; }
			continue;
		}
		int pos = sel - off;
		int r = iptv_play(ids, n, &pos, title);
		sel = pos + off;
		if (r == END_QUIT) { ret = 1; break; }
	}
	free(text);
	return ret;
}

// The "Preferiti" list. Returns 1 to quit the application.
static int iptv_favorites(void)
{
	char title[256];
	snprintf(title, sizeof(title), "IPTV / %s", TR("Preferiti"));
	fav_to_channels();
	return iptv_channels(NULL, title, -1, 1, 1);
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
	int tuned = strstr(iptv_list_label[li], "(sintonizzati)") != NULL; // numbered
	if (iptv_ngroups <= 1) return iptv_channels(NULL, title, li, tuned, 0);

	static const char *labels[IPTV_MAX_GROUPS + 3];
	static int dirs[IPTV_MAX_GROUPS + 3];
	int n = 0;
	labels[n] = TR("Sintonizza canali");
	dirs[n++] = 0;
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
		if (sel == 0)
		{
			// Y is "Preferito" in the channels: here it does not tune
			if (code == KEY_SPACE) continue;
			if (iptv_tune(li)) return 1;
			continue;
		}
		char sub[460];
		snprintf(sub, sizeof(sub), "%.200s / %.200s", title, labels[sel]);
		const char *g = sel == 1 ? NULL : sel - 1 <= iptv_ngroups ? iptv_groups[sel - 2] : "";
		if (iptv_channels(g, sub, -1, tuned, 0)) return 1;
	}
}

// The IPTV source: the lists, or the only one. Returns 1 to quit the
// application.
static int iptv_browse(void)
{
	iptv_find_lists();
	fav_load();
	if (!iptv_lists && !iptv_nfav)
	{
		jf_message("IPTV", TR("Nessun canale in questa lista"));
		return 0;
	}
	int sel = 0, f_old = -1;
	if (iptv_lists == 1 && !iptv_nfav)
	{
		int r = iptv_list(0);
		// the first favourite added there: the lists, with "Preferiti"
		if (r || !iptv_nfav)
		{
			iptv_free();
			return r;
		}
		f_old = 0;
	}
	static const char *labels[IPTV_MAX_LISTS + 1];
	static int dirs[IPTV_MAX_LISTS + 1];
	for (;;)
	{
		// read again each time: a list tuned meanwhile is there too, and
		// "Preferiti" (first) only while there are favourites
		iptv_find_lists();
		int f = iptv_nfav > 0, total = f + iptv_lists;
		// "Preferiti" come or gone: the cursor stays on the same list
		if (f_old >= 0 && f != f_old) sel += f - f_old;
		if (sel < 0) sel = 0;
		f_old = f;
		if (f) { labels[0] = TR("Preferiti"); dirs[0] = 1; }
		for (int i = 0; i < iptv_lists; i++)
		{
			labels[f + i] = iptv_list_label[i];
			dirs[f + i] = 1;
		}
		if (sel >= total) sel = total ? total - 1 : 0;
		draw_browser("IPTV", labels, dirs, total, sel, TR("Nessun canale in questa lista"));
		int code = wait_key();
		if (!code || quit_requested) { iptv_free(); return 1; }
		code = menu_nav(code, &sel, total, 1);
		if (!code) continue;
		if (code == KEY_TAB) { iptv_free(); return 1; }
		if (code == KEY_ESC || code == KEY_BACKSPACE) { iptv_free(); return 0; }
		if ((code != KEY_ENTER && code != KEY_PLAY && code != KEY_SPACE) || !total) continue;
		int r = f && sel == 0 ? iptv_favorites() : iptv_list(sel - f);
		if (r) { iptv_free(); return 1; }
	}
}
