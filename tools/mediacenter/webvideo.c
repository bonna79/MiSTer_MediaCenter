// ---------------------------------------------------------------------------
// Video da internet (included by mediacenter.c, after iptv.c)
//
// Plays a video from its internet address (http or https), sent from a phone
// or a computer of the home network: while this source is open the player
// answers at http://<this MiSTer>:8090 with a small page (web_page.html, in
// the seven languages of the menus) where the link is pasted. There is
// nothing to install on the phone, and the port is open only here.
//
// The link may be the video itself (.mp4, .mkv, .mp3, .m3u8...) or a web page
// that names its video: <video>, <source>, og:video, or an address ending in
// .m3u8, .mp4... anywhere in its text, also inside an <iframe>. Of several
// qualities the best one up to MC_IPTV_MAX lines (720) is taken. Pages that
// find their video only by running JavaScript, YouTube and protected videos
// do not work.
//
// The last videos opened stay in WEB_FILE, listed on the TV and on the phone.
// MC_WEB=0 in mediacenter.ini hides the source.
//
// Threads: web_thread only talks to the phones; it leaves what they ask in
// web.cmd and the main thread does it. web.lock guards what both use.
// ---------------------------------------------------------------------------

#include <poll.h>
#include <netinet/tcp.h>

#include "web_page.h"

#define WEB_PORT 8090          // or the first free one of the next nine
#define WEB_FILE "/media/fat/linux/mediacenter_internet.m3u"
#define WEB_MAX 30             // the videos remembered
#define WEB_URL 4000           // the longest address
#define WEB_PAGE_MAX (3 << 20) // the largest web page read
#define WEB_TRIES 5            // addresses of a page tried
#define WEB_UA "Mozilla/5.0 (X11; Linux armv7l) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/130.0.0.0 Safari/537.36"
// the key web_input gives the player when a phone asks something: no key of
// the controller has this code
#define WEB_KEY KEY_PROG4

// what went wrong (the page has the same numbers, in its own languages)
enum { WE_NONE, WE_NOT_LINK, WE_YOUTUBE, WE_UNREACHABLE, WE_REFUSED, WE_NO_VIDEO, WE_FORMAT, WE_TOO_LARGE, WE_CUT, WE_CANCEL };
static const char *const web_err_it[] = {
	"", "Questo non e' un link", "YouTube e Twitch non si aprono", "Link non raggiungibile",
	"Il sito rifiuta la richiesta", "Nessun video in questa pagina", "Formato non supportato o protetto",
	"Video troppo grande (oltre 1080)", "Connessione interrotta", "",
};

enum { WS_IDLE, WS_OPENING, WS_PLAYING };
enum { WC_NONE, WC_PLAY, WC_STOP, WC_PAUSE };

typedef struct { char *title, *url; } web_item_t;

static struct
{
	pthread_mutex_t lock;
	pthread_t thread;
	int on, listen_fd, wake[2], port;
	int state, err, live;
	char title[200];           // of the video opening or playing (UTF-8)
	int cmd;
	char cmd_url[WEB_URL + 1];
	web_item_t item[WEB_MAX];  // the last videos, the newest first
	int n;
} web = { .lock = PTHREAD_MUTEX_INITIALIZER, .listen_fd = -1 };
static int web_loaded;

static int web_enabled(void)
{
	const char *e = getenv("MC_WEB");
	if (e && !strcmp(e, "0")) return 0;
	return jf_has_network();
}

// What the phones are shown; not when one of them has just asked for another
// video, which has its own state already (web_ask).
static void web_set(int state, int err, const char *title, int live)
{
	pthread_mutex_lock(&web.lock);
	if (web.cmd != WC_PLAY)
	{
		web.state = state;
		web.err = err;
		web.live = live;
		if (title) snprintf(web.title, sizeof(web.title), "%s", title);
	}
	pthread_mutex_unlock(&web.lock);
}

static int web_cmd(void)
{
	pthread_mutex_lock(&web.lock);
	int c = web.cmd;
	pthread_mutex_unlock(&web.lock);
	return c;
}

// --- Text --------------------------------------------------------------------

static size_t web_utf8(char *dst, unsigned u)
{
	if (u < 0x80) { dst[0] = (char)u; return 1; }
	if (u < 0x800) { dst[0] = (char)(0xC0 | u >> 6); dst[1] = (char)(0x80 | (u & 0x3F)); return 2; }
	if (u < 0x10000)
	{
		dst[0] = (char)(0xE0 | u >> 12);
		dst[1] = (char)(0x80 | (u >> 6 & 0x3F));
		dst[2] = (char)(0x80 | (u & 0x3F));
		return 3;
	}
	dst[0] = (char)(0xF0 | u >> 18);
	dst[1] = (char)(0x80 | (u >> 12 & 0x3F));
	dst[2] = (char)(0x80 | (u >> 6 & 0x3F));
	dst[3] = (char)(0x80 | (u & 0x3F));
	return 4;
}

// &amp; &#39; &egrave;... decoded in place (never longer than written).
static void web_entities(char *s)
{
	static const struct { const char *name; unsigned u; } ent[] = {
		{ "amp;", '&' }, { "quot;", '"' }, { "apos;", '\'' }, { "lt;", '<' }, { "gt;", '>' }, { "nbsp;", ' ' },
		{ "agrave;", 0xE0 }, { "egrave;", 0xE8 }, { "eacute;", 0xE9 }, { "igrave;", 0xEC }, { "ograve;", 0xF2 },
		{ "ugrave;", 0xF9 }, { "ntilde;", 0xF1 }, { "uuml;", 0xFC }, { "ouml;", 0xF6 }, { "auml;", 0xE4 },
		{ "ndash;", '-' }, { "mdash;", '-' }, { "laquo;", '"' }, { "raquo;", '"' }, { "rsquo;", '\'' }, { "lsquo;", '\'' },
		{ "ldquo;", '"' }, { "rdquo;", '"' }, { "hellip;", 0x2026 },
	};
	char *w = s;
	for (char *r = s; *r;)
	{
		if (*r == '&' && r[1] == '#')
		{
			int hex = r[2] == 'x' || r[2] == 'X';
			char *end = r;
			unsigned long u = isxdigit((unsigned char)r[hex ? 3 : 2]) ? strtoul(r + (hex ? 3 : 2), &end, hex ? 16 : 10) : 0;
			// the shortest way to write it, "&#8230;", is longer than its UTF-8
			if (u >= 0x20 && u < 0x110000 && !(u >= 0xD800 && u < 0xE000) && *end == ';')
			{
				w += web_utf8(w, (unsigned)u);
				r = end + 1;
				continue;
			}
		}
		else if (*r == '&')
		{
			unsigned i, k = sizeof(ent) / sizeof(ent[0]);
			for (i = 0; i < k; i++) if (!strncmp(r + 1, ent[i].name, strlen(ent[i].name))) break;
			if (i < k)
			{
				w += web_utf8(w, ent[i].u);
				r += 1 + strlen(ent[i].name);
				continue;
			}
		}
		*w++ = *r++;
	}
	*w = 0;
}

// A title: entities decoded, spaces and line breaks tidied, old Latin-1
// pages turned to UTF-8, cut to len between two characters.
static void web_clean(char *dst, size_t len, const char *src, size_t n)
{
	char tmp[1024];
	size_t o = 0;
	for (size_t i = 0; i < n && src[i] && o + 1 < sizeof(tmp); i++)
	{
		unsigned char c = (unsigned char)src[i];
		if (c <= ' ' || c == 0x7F) { if (o && tmp[o - 1] != ' ') tmp[o++] = ' '; }
		else tmp[o++] = (char)c;
	}
	// a character cut by the end of tmp
	if (o + 1 >= sizeof(tmp)) while (o && (unsigned char)tmp[o - 1] >= 0x80) o--;
	while (o && tmp[o - 1] == ' ') o--;
	tmp[o] = 0;
	int latin = latin1_text(tmp);
	if (!latin) web_entities(tmp);
	size_t w = 0;
	for (const unsigned char *p = (const unsigned char *)tmp; *p;)
	{
		char u[4];
		size_t k = 1;
		if (latin) { k = web_utf8(u, *p); p++; }
		else
		{
			k = *p < 0x80 ? 1 : *p < 0xE0 ? 2 : *p < 0xF0 ? 3 : 4;
			for (size_t i = 0; i < k; i++) u[i] = (char)*p++;
		}
		if (w + k + 1 > len) break;
		memcpy(dst + w, u, k);
		w += k;
	}
	dst[w] = 0;
	if (latin) web_entities(dst);
}

// The host of an address, without user and password.
static void web_host(char *dst, size_t len, const char *url)
{
	const char *h = strstr(url, "://");
	h = h ? h + 3 : url;
	size_t n = strcspn(h, "/?#");
	for (size_t i = 0; i < n; i++) if (h[i] == '@') { h += i + 1; n -= i + 1; i = (size_t)-1; }
	snprintf(dst, len, "%.*s", (int)n, h);
}

// The name of a file from its address: the last part, %20 decoded.
static void web_name(char *dst, size_t len, const char *url)
{
	const char *h = strstr(url, "://");
	h = h ? h + 3 : url;
	size_t n = strcspn(h, "?#"), b = n;
	while (b && h[b - 1] != '/') b--;
	char tmp[600];
	if (b && b < n) snprintf(tmp, sizeof(tmp), "%.*s", (int)(n - b), h + b);
	else web_host(tmp, sizeof(tmp), url);
	iptv_unescape(tmp);
	web_clean(dst, len, tmp, strlen(tmp));
	if (!dst[0]) web_host(dst, len, url);
}

// The link in what was pasted: phones often share "Title https://...", and a
// link typed by hand has no "https://". 0 when there is none.
static int web_find_link(char *dst, size_t len, const char *text)
{
	const char *p = text, *best = NULL;
	for (; *p; p++)
		if (iptv_is_url(p)) { best = p; break; }
	if (best)
	{
		size_t n = 0;
		while ((unsigned char)best[n] > ' ' && best[n] != '"' && best[n] != '<' && best[n] != '>' && best[n] != 0x7F) n++;
		// punctuation around a shared link: "(http://...)", "http://...。"
		static const char *const mark[] = { "\u3001", "\u3002", "\u300D", "\uFF09", "\u201D", "\u00BB" };
		for (unsigned i = 0; i < sizeof(mark) / sizeof(mark[0]); i++)
		{
			const char *m = strstr(best, mark[i]);
			if (m && (size_t)(m - best) < n) n = (size_t)(m - best);
		}
		while (n && (strchr(".,;:!'", best[n - 1]) || (best[n - 1] == ')' && !memchr(best, '(', n)))) n--;
		if (n >= len || n < 10) return 0;
		const char *h = strstr(best, "://") + 3;
		if (!isalnum((unsigned char)*h) && *h != '[' && (unsigned char)*h < 0x80) return 0;
		snprintf(dst, len, "%.*s", (int)n, best);
		for (char *q = dst; *q != ':'; q++) *q = (char)tolower((unsigned char)*q); // "Https://"
		return 1;
	}
	while (*text && (unsigned char)*text <= ' ') text++;
	size_t n = 0;
	while ((unsigned char)text[n] > ' ') n++;
	for (const char *q = text + n; *q; q++) if ((unsigned char)*q > ' ') return 0; // several words
	if (!n || n + 9 >= len || memchr(text, '"', n) || memchr(text, '<', n)) return 0;
	size_t host = strcspn(text, "/?#");
	if (host > n) host = n;
	const char *dot = memchr(text, '.', host);
	if (!dot || dot == text || dot + 1 >= text + host || strstr(text, "://")) return 0;
	for (size_t i = 0; i < host; i++)
		if (!isalnum((unsigned char)text[i]) && !strchr(".-:", text[i])) return 0;
	// a home address (numbers) has no https
	int numbers = strspn(text, "0123456789.:") >= host;
	snprintf(dst, len, "%s%.*s", numbers ? "http://" : "https://", (int)n, text);
	return 1;
}

// --- The last videos -----------------------------------------------------------

static void web_load(void)
{
	if (web_loaded) return;
	web_loaded = 1;
	FILE *f = fopen(WEB_FILE, "r");
	if (!f) return;
	char *buf = (char *)malloc(8192), *title = NULL;
	while (buf && fgets(buf, 8192, f))
	{
		size_t l = strlen(buf);
		while (l && (buf[l - 1] == '\n' || buf[l - 1] == '\r')) buf[--l] = 0;
		if (!strncasecmp(buf, "#EXTINF:", 8))
		{
			free(title);
			title = strdup(iptv_extinf_name(buf));
		}
		else if (iptv_is_url(buf) && l <= WEB_URL && web.n < WEB_MAX)
		{
			web_item_t *v = &web.item[web.n];
			char t[200] = "";
			if (title) web_clean(t, sizeof(t), title, strlen(title));
			if (!t[0]) web_name(t, sizeof(t), buf);
			free(title);
			title = NULL;
			v->title = strdup(t);
			v->url = strdup(buf);
			if (v->title && v->url) web.n++;
			else { free(v->title); free(v->url); memset(v, 0, sizeof(*v)); }
		}
	}
	free(title);
	free(buf);
	fclose(f);
}

static void web_save(void)
{
	const char *tmp = WEB_FILE ".tmp";
	if (!web.n) { unlink(WEB_FILE); return; }
	FILE *f = fopen(tmp, "w");
	int ok = f != NULL;
	if (f)
	{
		fprintf(f, "#EXTM3U\n");
		for (int i = 0; i < web.n; i++)
		{
			fprintf(f, "#EXTINF:-1,");
			iptv_put(f, web.item[i].title);
			fprintf(f, "\n");
			fav_put(f, web.item[i].url);
			fprintf(f, "\n");
		}
		ok = !ferror(f) && !fflush(f) && !fsync(fileno(f));
		if (fclose(f)) ok = 0;
	}
	if (ok && !rename(tmp, WEB_FILE)) return;
	printf("mediacenter: internet: elenco non salvato (%s)\n", strerror(errno));
	unlink(tmp);
}

// The video goes first in the list. Only the main thread changes the list,
// under the lock: the other one reads it.
static void web_remember(const char *title, const char *url)
{
	char *t = strdup(title), *u = strdup(url);
	if (!t || !u) { free(t); free(u); return; }
	pthread_mutex_lock(&web.lock);
	int k = 0;
	while (k < web.n && strcmp(web.item[k].url, url)) k++;
	if (k == WEB_MAX) k--; // full: the oldest goes
	if (k < web.n) { free(web.item[k].title); free(web.item[k].url); }
	else web.n++;
	memmove(&web.item[1], &web.item[0], (size_t)k * sizeof(web.item[0]));
	web.item[0].title = t;
	web.item[0].url = u;
	pthread_mutex_unlock(&web.lock);
	web_save();
}

static void web_forget(int i)
{
	pthread_mutex_lock(&web.lock);
	free(web.item[i].title);
	free(web.item[i].url);
	web.n--;
	memmove(&web.item[i], &web.item[i + 1], (size_t)(web.n - i) * sizeof(web.item[0]));
	memset(&web.item[web.n], 0, sizeof(web.item[0]));
	pthread_mutex_unlock(&web.lock);
	web_save();
}

// --- The page for the phone -----------------------------------------------------

#define WEB_CLIENTS 12
#define WEB_REQ 12288

typedef struct
{
	int fd;
	double until;     // closed when not done by then
	char in[WEB_REQ + 1];
	int inlen;
	char *out;        // the answer (to free), NULL while the request arrives
	size_t outlen, outpos;
} web_client_t;

static void web_answer(web_client_t *c, const char *status, const char *type, const char *body, size_t len)
{
	size_t cap = len + 700;
	c->out = (char *)malloc(cap);
	if (!c->out) return;
	int n = snprintf(c->out, cap,
		"HTTP/1.1 %s\r\nContent-Type: %s\r\nContent-Length: %u\r\nConnection: close\r\nCache-Control: no-store\r\n"
		"X-Content-Type-Options: nosniff\r\nX-Frame-Options: DENY\r\nReferrer-Policy: no-referrer\r\n"
		"Content-Security-Policy: default-src 'none'; style-src 'unsafe-inline'; script-src 'unsafe-inline'; "
		"connect-src 'self'; img-src data:; base-uri 'none'; form-action 'none'\r\n\r\n",
		status, type, (unsigned)len);
	memcpy(c->out + n, body, len);
	c->outlen = (size_t)n + len;
	c->outpos = 0;
}

// The state and the last videos. Of an address only the host is shown (the
// rest may hold a key); the page asks for a video again by its number.
static void web_answer_state(web_client_t *c)
{
	size_t cap = 1024 + WEB_MAX * 1400, n;
	char *b = (char *)malloc(cap), q[1300], host[120];
	if (!b) return;
	pthread_mutex_lock(&web.lock);
	jv_quote(q, sizeof(q), web.title);
	n = (size_t)snprintf(b, cap, "{\"s\":%d,\"e\":%d,\"live\":%d,\"t\":%s,\"l\":[", web.state, web.err, web.live, q);
	for (int i = 0; i < web.n; i++)
	{
		web_host(host, sizeof(host), web.item[i].url);
		jv_quote(q, sizeof(q), web.item[i].title);
		n += (size_t)snprintf(b + n, cap - n, "%s{\"i\":%u,\"t\":%s,", i ? "," : "", fav_hash(web.item[i].url), q);
		jv_quote(q, sizeof(q), host);
		n += (size_t)snprintf(b + n, cap - n, "\"h\":%s}", q);
	}
	pthread_mutex_unlock(&web.lock);
	n += (size_t)snprintf(b + n, cap - n, "]}");
	web_answer(c, "200 OK", "application/json; charset=utf-8", b, n);
	free(b);
}

static void web_answer_err(web_client_t *c, int err)
{
	char b[32];
	int n = snprintf(b, sizeof(b), "{\"e\":%d}", err);
	web_answer(c, "200 OK", "application/json; charset=utf-8", b, (size_t)n);
}

// The value of a request header, "" when absent.
static void web_header(const char *req, const char *name, char *dst, size_t len)
{
	dst[0] = 0;
	size_t l = strlen(name);
	for (const char *p = strstr(req, "\r\n"); p && p[2] != '\r'; p = strstr(p + 2, "\r\n"))
	{
		if (strncasecmp(p + 2, name, l) || p[2 + l] != ':') continue;
		const char *v = p + 3 + l;
		while (*v == ' ' || *v == '\t') v++;
		snprintf(dst, len, "%.*s", (int)strcspn(v, "\r\n"), v);
		return;
	}
}

// The address typed in the browser must be this MiSTer's: numbers, a name
// without dots, or name.local. A web site made to look like it (DNS
// rebinding) comes with its own name.
static int web_host_ok(const char *host)
{
	size_t n = strcspn(host, ":");
	if (!n || host[0] == '[') return host[0] == '[';
	if (strspn(host, "0123456789.") >= n) return 1;
	if (!memchr(host, '.', n)) return 1;
	return n > 6 && !strncasecmp(host + n - 6, ".local", 6);
}

// Asks the main thread for something.
static void web_ask(int cmd, const char *url)
{
	pthread_mutex_lock(&web.lock);
	web.cmd = cmd;
	if (url)
	{
		snprintf(web.cmd_url, sizeof(web.cmd_url), "%s", url);
		web.err = WE_NONE;
		web.state = WS_OPENING; // the phone sees at once that it was taken
		web.live = 0;
		web_name(web.title, sizeof(web.title), url);
	}
	pthread_mutex_unlock(&web.lock);
}

// A whole request has arrived; body is its text.
static void web_request(web_client_t *c, const char *body)
{
	char host[200], mark[16];
	web_header(c->in, "Host", host, sizeof(host));
	if (!web_host_ok(host)) { web_answer(c, "403 Forbidden", "text/plain", "", 0); return; }
	int get = !strncmp(c->in, "GET ", 4), post = !strncmp(c->in, "POST ", 5);
	const char *path = strchr(c->in, ' ') + 1;
	size_t pl = strcspn(path, " ?\r\n");
#define PATH(s) (pl == sizeof(s) - 1 && !memcmp(path, s, pl))
	if (get && PATH("/")) { web_answer(c, "200 OK", "text/html; charset=utf-8", web_page, sizeof(web_page) - 1); return; }
	if (get && PATH("/state")) { web_answer_state(c); return; }
	if (!post) { web_answer(c, "404 Not Found", "text/plain", "", 0); return; }
	// only our own page sends this header: a browser does not let another
	// site add it without asking first (and that question gets a 404)
	web_header(c->in, "X-MMC", mark, sizeof(mark));
	if (strcmp(mark, "1")) { web_answer(c, "403 Forbidden", "text/plain", "", 0); return; }
	if (PATH("/play"))
	{
		static char url[WEB_URL + 1]; // only this thread
		if (!web_find_link(url, sizeof(url), body)) { web_answer_err(c, WE_NOT_LINK); return; }
		if (iptv_web_page(url)) { web_answer_err(c, WE_YOUTUBE); return; }
		web_ask(WC_PLAY, url);
		web_answer_state(c);
		return;
	}
	if (PATH("/again"))
	{
		static char url[WEB_URL + 1];
		unsigned id = (unsigned)strtoul(body, NULL, 10);
		url[0] = 0;
		pthread_mutex_lock(&web.lock);
		for (int i = 0; i < web.n && !url[0]; i++)
			if (fav_hash(web.item[i].url) == id) snprintf(url, sizeof(url), "%s", web.item[i].url);
		pthread_mutex_unlock(&web.lock);
		if (url[0]) web_ask(WC_PLAY, url);
		web_answer_state(c);
		return;
	}
	if (PATH("/stop") || PATH("/pause"))
	{
		pthread_mutex_lock(&web.lock);
		// nothing to stop when idle, nothing to pause before it plays; and a
		// video or a stop just asked for is not forgotten for a pause
		if (web.state == WS_PLAYING ? web.cmd == WC_NONE || PATH("/stop") : web.state == WS_OPENING && PATH("/stop"))
			web.cmd = PATH("/stop") ? WC_STOP : WC_PAUSE;
		pthread_mutex_unlock(&web.lock);
		web_answer_state(c);
		return;
	}
#undef PATH
	web_answer(c, "404 Not Found", "text/plain", "", 0);
}

// More of the request has arrived: 1 when the client can be answered.
static int web_received(web_client_t *c)
{
	c->in[c->inlen] = 0;
	// not HTTP: a browser that tries https first is told at once
	if (c->in[0] != 'G' && c->in[0] != 'P') { web_answer(c, "404 Not Found", "text/plain", "", 0); return 1; }
	char *end = strstr(c->in, "\r\n\r\n");
	if (!end)
	{
		if (c->inlen < WEB_REQ) return 0;
		web_answer(c, "431 Request Header Fields Too Large", "text/plain", "", 0);
		return 1;
	}
	if (strncmp(c->in, "GET ", 4) && strncmp(c->in, "POST ", 5))
	{
		web_answer(c, "404 Not Found", "text/plain", "", 0);
		return 1;
	}
	char v[24];
	web_header(c->in, "Content-Length", v, sizeof(v));
	long want = v[0] ? strtol(v, NULL, 10) : 0;
	char *body = end + 4;
	long room = WEB_REQ - (body - c->in);
	if (want < 0 || want > room)
	{
		web_answer_err(c, WE_NOT_LINK); // far too long to be one
		return 1;
	}
	if (c->inlen - (body - c->in) < want) return 0;
	body[want] = 0;
	web_request(c, body);
	return 1;
}

static void web_close(web_client_t *c)
{
	close(c->fd);
	free(c->out);
	c->out = NULL;
	c->fd = -1;
}

static void *web_thread(void *arg)
{
	web_client_t *cl = (web_client_t *)arg;
	struct pollfd pf[WEB_CLIENTS + 2];
	for (;;)
	{
		pf[0] = (struct pollfd){ .fd = web.wake[0], .events = POLLIN };
		int used = 0;
		for (int i = 0; i < WEB_CLIENTS; i++)
		{
			used += cl[i].fd >= 0;
			pf[i + 2] = (struct pollfd){ .fd = cl[i].fd, .events = cl[i].out ? POLLOUT : POLLIN };
		}
		pf[1] = (struct pollfd){ .fd = web.listen_fd, .events = POLLIN };
		int r = poll(pf, WEB_CLIENTS + 2, used ? 500 : -1);
		if (r < 0 && errno != EINTR) break;
		if (r > 0 && pf[0].revents) break; // web_stop
		double now = now_seconds();
		for (int i = 0; i < WEB_CLIENTS; i++)
		{
			web_client_t *c = &cl[i];
			if (c->fd < 0) continue;
			if (r > 0 && pf[i + 2].revents)
			{
				if (!c->out)
				{
					ssize_t k = recv(c->fd, c->in + c->inlen, (size_t)(WEB_REQ - c->inlen), 0);
					if (k > 0) { c->inlen += (int)k; if (web_received(c) && !c->out) k = 0; }
					if (k == 0 || (k < 0 && errno != EAGAIN && errno != EINTR)) { web_close(c); continue; }
				}
				if (c->out)
				{
					ssize_t k = send(c->fd, c->out + c->outpos, c->outlen - c->outpos, MSG_NOSIGNAL);
					if (k > 0) c->outpos += (size_t)k;
					else if (k < 0 && errno != EAGAIN && errno != EINTR) { web_close(c); continue; }
					if (c->outpos >= c->outlen) { shutdown(c->fd, SHUT_WR); web_close(c); continue; }
				}
			}
			if (now > c->until) web_close(c);
		}
		if (r > 0 && (pf[1].revents & POLLIN))
		{
			int fd = accept4(web.listen_fd, NULL, NULL, SOCK_CLOEXEC | SOCK_NONBLOCK);
			if (fd < 0) { if (errno == EMFILE || errno == ENFILE) usleep(100000); continue; }
			// a free place, or that of the connection open for longest:
			// browsers open some they do not use
			int at = 0;
			for (int i = 0; i < WEB_CLIENTS; i++)
			{
				if (cl[i].fd < 0) { at = i; break; }
				if (cl[i].until < cl[at].until) at = i;
			}
			if (cl[at].fd >= 0) web_close(&cl[at]);
			int on = 1;
			setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &on, sizeof(on));
			cl[at].fd = fd;
			cl[at].inlen = 0;
			cl[at].until = now + 10;
		}
	}
	for (int i = 0; i < WEB_CLIENTS; i++) if (cl[i].fd >= 0) web_close(&cl[i]);
	free(cl);
	return NULL;
}

static int web_start(void)
{
	if (web.on) return 0;
	int fd = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
	if (fd < 0) return -1;
	int on = 1, r = -1;
	setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));
	struct sockaddr_in a;
	memset(&a, 0, sizeof(a));
	a.sin_family = AF_INET;
	a.sin_addr.s_addr = htonl(INADDR_ANY);
	for (web.port = WEB_PORT; web.port < WEB_PORT + 10; web.port++)
	{
		a.sin_port = htons((uint16_t)web.port);
		r = bind(fd, (struct sockaddr *)&a, sizeof(a));
		if (!r) r = listen(fd, 16);
		if (!r || errno != EADDRINUSE) break;
	}
	web_client_t *cl = r ? NULL : (web_client_t *)calloc(WEB_CLIENTS, sizeof(web_client_t));
	if (!cl || pipe2(web.wake, O_CLOEXEC))
	{
		printf("mediacenter: internet: pagina per il telefono non aperta (%s)\n", strerror(errno));
		free(cl);
		close(fd);
		return -1;
	}
	for (int i = 0; i < WEB_CLIENTS; i++) cl[i].fd = -1;
	web.listen_fd = fd;
	web.cmd = WC_NONE;
	web.state = WS_IDLE;
	web.err = WE_NONE;
	web.title[0] = 0;
	if (pthread_create(&web.thread, NULL, web_thread, cl))
	{
		free(cl);
		close(fd);
		close(web.wake[0]);
		close(web.wake[1]);
		return -1;
	}
	web.on = 1;
	return 0;
}

static void web_stop(void)
{
	if (!web.on) return;
	if (write(web.wake[1], "x", 1) != 1) {}
	pthread_join(web.thread, NULL);
	close(web.listen_fd);
	close(web.wake[0]);
	close(web.wake[1]);
	web.listen_fd = -1;
	web.on = 0;
}

// This MiSTer's address on the home network: that of the card used to go out
// (nothing is sent), or the first one there is. 0 when there is none.
static int web_address(char *dst, size_t len)
{
	struct sockaddr_in a;
	dst[0] = 0;
	int s = socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, 0);
	if (s >= 0)
	{
		memset(&a, 0, sizeof(a));
		a.sin_family = AF_INET;
		a.sin_port = htons(53);
		a.sin_addr.s_addr = htonl(0x08080808);
		socklen_t l = sizeof(a);
		if (!connect(s, (struct sockaddr *)&a, sizeof(a)) && !getsockname(s, (struct sockaddr *)&a, &l) &&
			a.sin_addr.s_addr && a.sin_addr.s_addr != htonl(INADDR_LOOPBACK))
			inet_ntop(AF_INET, &a.sin_addr, dst, (socklen_t)len);
		close(s);
	}
	if (dst[0]) return 1;
	struct ifaddrs *ifa = NULL;
	if (getifaddrs(&ifa)) return 0;
	for (struct ifaddrs *i = ifa; i; i = i->ifa_next)
		if (i->ifa_addr && i->ifa_addr->sa_family == AF_INET && !(i->ifa_flags & IFF_LOOPBACK) && (i->ifa_flags & IFF_UP))
		{
			inet_ntop(AF_INET, &((struct sockaddr_in *)i->ifa_addr)->sin_addr, dst, (socklen_t)len);
			break;
		}
	freeifaddrs(ifa);
	return dst[0] != 0;
}

// --- QR code ----------------------------------------------------------------------
//
// Version 2 (25 x 25), correction level L, byte mode, one mask: up to 32
// characters, enough for "http://255.255.255.255:8090".

#define QR_N 25

static uint8_t qr_mul(uint8_t a, uint8_t b)
{
	unsigned r = 0;
	for (int i = 7; i >= 0; i--) r = (r << 1) ^ ((r >> 7) * 0x11D) ^ ((b >> i & 1) * a);
	return (uint8_t)r;
}

static int qr_make(uint8_t m[QR_N][QR_N], const char *text)
{
	uint8_t d[44], used[QR_N][QR_N];
	size_t l = strlen(text);
	if (l > 32) return 0;
	memset(m, 0, QR_N * QR_N);
	memset(used, 0, sizeof(used));
	// 34 bytes: mode 4, length, text, end, filling
	memset(d, 0, sizeof(d));
	d[0] = (uint8_t)(0x40 | l >> 4);
	d[1] = (uint8_t)(l << 4);
	for (size_t i = 0; i < l; i++)
	{
		d[i + 1] |= (uint8_t)((uint8_t)text[i] >> 4);
		d[i + 2] = (uint8_t)((uint8_t)text[i] << 4);
	}
	for (size_t i = l + 2, k = 0; i < 34; i++, k++) d[i] = k & 1 ? 0x11 : 0xEC;
	// 10 bytes of correction (Reed-Solomon)
	uint8_t gen[10] = { 0 }, rem[10] = { 0 }, root = 1;
	gen[9] = 1;
	for (int i = 0; i < 10; i++)
	{
		for (int j = 0; j < 10; j++)
		{
			gen[j] = qr_mul(gen[j], root);
			if (j < 9) gen[j] ^= gen[j + 1];
		}
		root = qr_mul(root, 2);
	}
	for (int i = 0; i < 34; i++)
	{
		uint8_t f = d[i] ^ rem[0];
		memmove(rem, rem + 1, 9);
		rem[9] = 0;
		for (int j = 0; j < 10; j++) rem[j] ^= qr_mul(gen[j], f);
	}
	memcpy(d + 34, rem, 10);
#define QR_SET(y, x, v) (m[y][x] = (uint8_t)((v) != 0), used[y][x] = 1)
	// the timing lines, the three corners and the small square
	for (int i = 0; i < QR_N; i++) { QR_SET(6, i, !(i & 1)); QR_SET(i, 6, !(i & 1)); }
	static const int corner[3][2] = { { 3, 3 }, { 3, QR_N - 4 }, { QR_N - 4, 3 } };
	for (int c = 0; c < 3; c++)
		for (int y = -4; y <= 4; y++)
			for (int x = -4; x <= 4; x++)
			{
				int yy = corner[c][0] + y, xx = corner[c][1] + x, a = abs(y) > abs(x) ? abs(y) : abs(x);
				if (yy >= 0 && yy < QR_N && xx >= 0 && xx < QR_N) QR_SET(yy, xx, a != 2 && a != 4);
			}
	for (int y = -2; y <= 2; y++)
		for (int x = -2; x <= 2; x++)
			QR_SET(18 + y, 18 + x, (abs(y) > abs(x) ? abs(y) : abs(x)) != 1);
	// level L and mask 0, twice
	int data = 1 << 3 | 0, r = data;
	for (int i = 0; i < 10; i++) r = r << 1 ^ (r >> 9) * 0x537;
	int f = (data << 10 | r) ^ 0x5412;
	for (int i = 0; i < 15; i++)
	{
		int b = f >> i & 1;
		if (i < 6) QR_SET(i, 8, b);
		else if (i < 8) QR_SET(i + 1, 8, b);
		else if (i == 8) QR_SET(8, 7, b);
		else QR_SET(8, 14 - i, b);
		if (i < 8) QR_SET(8, QR_N - 1 - i, b);
		else QR_SET(QR_N - 15 + i, 8, b);
	}
	QR_SET(QR_N - 8, 8, 1);
#undef QR_SET
	// the bytes, in pairs of columns from the right, up and down
	int bit = 0;
	for (int right = QR_N - 1; right >= 1; right -= 2)
	{
		if (right == 6) right = 5;
		for (int v = 0; v < QR_N; v++)
			for (int j = 0; j < 2; j++)
			{
				int x = right - j, y = ((right + 1) & 2) == 0 ? QR_N - 1 - v : v;
				if (used[y][x]) continue;
				int b = bit < 44 * 8 ? d[bit >> 3] >> (7 - (bit & 7)) & 1 : 0;
				bit++;
				m[y][x] = (uint8_t)(b ^ ((x + y) % 2 == 0));
			}
	}
	return 1;
}

// --- Finding the video of a link ---------------------------------------------------

static int web_cancelled; // B on the controller while a video opens

// 1 to give up what is being opened: B, or something else asked by a phone.
// Called by FFmpeg every 0.1 s while it waits for the network.
static int web_give_up(void)
{
	static double last;
	double now = now_seconds();
	if (quit_requested || web_cancelled) return 1;
	if (now - last < 0.04) return 0;
	last = now;
	int k = input_key(now);
	if (k == KEY_ESC || k == KEY_BACKSPACE || k == KEY_TAB || k == KEY_STOP || k == KEY_STOPCD) web_cancelled = 1;
	int c = web_cmd();
	if (c == WC_PLAY || c == WC_STOP) web_cancelled = 1;
	return web_cancelled;
}

static int web_give_up_cb(void *o)
{
	(void)o;
	return web_give_up();
}

static int web_err_of(int r)
{
	if (web_cancelled || quit_requested) return WE_CANCEL;
	if (r == AVERROR_HTTP_FORBIDDEN || r == AVERROR_HTTP_UNAUTHORIZED || r == AVERROR_HTTP_OTHER_4XX) return WE_REFUSED;
	return WE_UNREACHABLE;
}

// What another address is told of the page it was found in, as browsers do:
// never a user and password, and only the host when it is another one (the
// rest may hold a key). "" when there is nothing to tell.
static const char *web_referer(char *dst, size_t len, const char *ref, const char *url)
{
	dst[0] = 0;
	if (!ref || !iptv_is_url(ref)) return dst;
	for (const char *p = ref; *p; p++) if ((unsigned char)*p <= ' ' || *p == 0x7F) return dst; // no header of its own
	char a[300], b[300];
	web_host(a, sizeof(a), ref);
	web_host(b, sizeof(b), url);
	const char *path = strstr(ref, "://") + 3;
	int scheme = (int)(path - ref);
	path += strcspn(path, "/?#");
	int same = !strcasecmp(a, b) && !strncasecmp(ref, url, (size_t)scheme);
	snprintf(dst, len, "%.*s%s%s%.*s", scheme, ref, a, same && *path == '/' ? "" : "/", same ? (int)strcspn(path, "#") : 0, path);
	return dst;
}

// The address u found in the page base, as a whole one: spaces as a browser
// sends them, no control characters. 0 when it is not http or https.
static int web_join(char *dst, size_t len, const char *base, const char *u)
{
	char tmp[WEB_URL + 1];
	size_t w = 0;
	while (*u && (unsigned char)*u <= ' ') u++;
	if (!*u || strlen(u) >= sizeof(tmp) - 300) return 0;
	for (; *u; u++)
	{
		if ((unsigned char)*u == ' ' && w + 4 < sizeof(tmp)) { memcpy(tmp + w, "%20", 3); w += 3; }
		else if ((unsigned char)*u > ' ' && *u != 0x7F && w + 1 < sizeof(tmp)) tmp[w++] = *u;
	}
	while (w >= 3 && !memcmp(tmp + w - 3, "%20", 3)) w -= 3;
	tmp[w] = 0;
	// iptv_join takes any "://" for a whole address, also one in the query
	const char *s = strstr(tmp, "://");
	if (s && strcspn(tmp, "/?#") < (size_t)(s - tmp))
	{
		size_t cut = strcspn(tmp, "?#");
		if (cut >= (size_t)(s - tmp)) return 0; // "a/b://": not seen in real pages
		char rest[WEB_URL + 1];
		snprintf(rest, sizeof(rest), "%s", tmp + cut);
		tmp[cut] = 0;
		if (!cut) snprintf(dst, len, "%.*s", (int)strcspn(base, "?#"), base);
		else iptv_join(dst, len, base, tmp);
		size_t l = strlen(dst);
		if (l + strlen(rest) >= len) return 0;
		snprintf(dst + l, len - l, "%s", rest);
	}
	else iptv_join(dst, len, base, tmp);
	return iptv_is_url(dst);
}

// Reads the start of an address: a web page is read whole into *page (to
// free) and its final address, after redirections, goes in at; for anything
// else *page is NULL. Returns a WE_ error.
static int web_read_page(const char *url, const char *ref, char **page, char *at, size_t alen)
{
	*page = NULL;
	jf_net_init();
	AVDictionary *o = NULL;
	char from[WEB_URL + 1];
	iptv_set_opts(&o, WEB_UA, web_referer(from, sizeof(from), ref, url));
	av_dict_set(&o, "headers", "Accept: text/html,video/*,audio/*,*/*;q=0.8\r\nAccept-Language: it,en;q=0.8\r\n", 0);
	AVIOContext *pb = NULL;
	AVIOInterruptCB cb = { web_give_up_cb, NULL };
	int r = avio_open2(&pb, url, AVIO_FLAG_READ, &cb, &o);
	av_dict_free(&o);
	if (r < 0)
	{
		printf("mediacenter: internet: non aperto (%s)\n", av_err2str(r));
		return web_err_of(r);
	}
	uint8_t *loc = NULL, *mime = NULL;
	if (av_opt_get(pb, "location", AV_OPT_SEARCH_CHILDREN, &loc) >= 0 && loc && iptv_is_url((char *)loc)) snprintf(at, alen, "%s", (char *)loc);
	else snprintf(at, alen, "%s", url);
	// "http://host" and "http://host?x": the path is "/"
	size_t hl = (size_t)(strstr(at, "://") + 3 - at);
	hl += strcspn(at + hl, "/?#");
	if (at[hl] != '/' && strlen(at) + 2 <= alen)
	{
		memmove(at + hl + 1, at + hl, strlen(at + hl) + 1);
		at[hl] = '/';
	}
	av_opt_get(pb, "mime_type", AV_OPT_SEARCH_CHILDREN, &mime);
	int html = mime && (!strncasecmp((char *)mime, "text/html", 9) || !strncasecmp((char *)mime, "application/xhtml", 17));
	av_free(loc);
	av_free(mime);
	size_t cap = 65536, len = 0;
	char *b = (char *)malloc(cap + 1);
	while (b)
	{
		int n = avio_read_partial(pb, (unsigned char *)b + len, (int)(cap - len));
		if (n <= 0) break;
		int first = !len;
		len += (size_t)n;
		b[len] = 0;
		if (first)
		{
			// a playlist or a video whatever the server calls it; a page
			// also when it is called something else
			size_t s = 0;
			if (len > 3 && !memcmp(b, "\xEF\xBB\xBF", 3)) s = 3;
			while (s < len && (unsigned char)b[s] <= ' ' && b[s]) s++;
			if (!strncmp(b + s, "#EXTM3U", 7)) html = 0;
			else if (!strncasecmp(b + s, "<!doctype html", 14) || !strncasecmp(b + s, "<html", 5)) html = 1;
			else if (b[s] != '<') html = html && !memchr(b, 0, len);
			if (!html) break;
		}
		if (len >= WEB_PAGE_MAX) break;
		if (len == cap)
		{
			cap *= 2;
			char *nb = (char *)realloc(b, cap + 1);
			if (!nb) break;
			b = nb;
		}
	}
	avio_closep(&pb);
	if (web_cancelled || quit_requested) { free(b); return WE_CANCEL; }
	if (!html || !b || !len) { free(b); return WE_NONE; }
	// zeros would end the text early
	for (size_t i = 0; i < len; i++) if (!b[i]) b[i] = ' ';
	*page = b;
	return WE_NONE;
}

typedef struct { char *url, *ref; int key; } web_cand_t;
#define WEB_CANDS 48
typedef struct { web_cand_t c[WEB_CANDS]; int n; int youtube; char title[200]; } web_found_t;

// An address at the end of a quality: "720p", "/1080.mp4", "1280x720", "720"
// alone; 0 when s says none.
static int web_quality(const char *s)
{
	static const int std[] = { 144, 180, 216, 240, 270, 288, 360, 396, 404, 432, 480, 540, 576, 720, 1080, 1440, 2160, 4320 };
	int found = 0;
	for (const char *p = s; *p;)
	{
		if (!isdigit((unsigned char)*p)) { p++; continue; }
		const char *b = p;
		int v = 0;
		while (isdigit((unsigned char)*p)) { if (v < 100000) v = v * 10 + (*p - '0'); p++; }
		int known = 0;
		for (unsigned i = 0; i < sizeof(std) / sizeof(std[0]); i++) known |= std[i] == v;
		if (!known) continue;
		int before = b == s || !isalnum((unsigned char)b[-1]) || ((b[-1] == 'x' || b[-1] == 'X') && b - s > 1 && isdigit((unsigned char)b[-2]));
		int after = !isalnum((unsigned char)*p) || ((*p == 'p' || *p == 'P') && !isalpha((unsigned char)p[1]));
		if (before && after) found = v;
	}
	return found;
}

// The kind of file an address names: 1 HLS, 2 video, 3 sound, 4 video this
// player mostly cannot decode, 0 none. The extension ends the path.
static int web_kind(const char *u)
{
	static const struct { const char *ext; int kind; } k[] = {
		{ ".m3u8", 1 }, { ".mp4", 2 }, { ".m4v", 2 }, { ".mov", 2 }, { ".mkv", 2 }, { ".avi", 2 }, { ".mpg", 2 }, { ".mpeg", 2 },
		{ ".flv", 4 }, { ".webm", 4 }, { ".ogv", 4 }, { ".mp3", 3 }, { ".m4a", 3 }, { ".aac", 3 }, { ".flac", 3 }, { ".ogg", 3 }, { ".opus", 3 }, { ".wav", 3 },
	};
	const char *h = strstr(u, "://");
	h = h ? h + 3 : u;
	size_t n = strcspn(h, "?#");
	for (unsigned i = 0; i < sizeof(k) / sizeof(k[0]); i++)
	{
		size_t l = strlen(k[i].ext);
		if (n > l && !strncasecmp(h + n - l, k[i].ext, l)) return k[i].kind;
	}
	return 0;
}

// An address found in a page (rank: how sure it is; q: its quality when the
// page tells it) into the list, in the order to try them.
static void web_add(web_found_t *f, const char *base, const char *u, const char *ref, int rank, int kind, int q)
{
	char full[WEB_URL + 1];
	while (*u && (unsigned char)*u <= ' ') u++;
	if (!strncasecmp(u, "blob:", 5) || !strncasecmp(u, "data:", 5)) return;
	if (!web_join(full, sizeof(full), base, u)) return;
	if (iptv_web_page(full)) { f->youtube = 1; return; }
	if (!kind) kind = web_kind(full);
	if (!q) q = web_quality(full);
	int max = iptv_max_h(), key = rank * 100000;
	if (kind == 3) key += 1000000;      // only sound: after the videos
	else if (kind == 4) key += 2000000; // mostly VP9: last
	if (q > max) key += 10000 + q;
	else if (q) key += max < 10000 ? max - q : 10000 - q;
	else key += kind == 1 ? 0 : 200;
	for (int i = 0; i < f->n; i++)
		if (!strcmp(f->c[i].url, full))
		{
			if (f->c[i].key <= key) return;
			// found again in a surer place: only the better one stays
			free(f->c[i].url);
			free(f->c[i].ref);
			f->n--;
			memmove(&f->c[i], &f->c[i + 1], (size_t)(f->n - i) * sizeof(f->c[0]));
			break;
		}
	int at = f->n;
	while (at && f->c[at - 1].key > key) at--;
	if (at >= WEB_CANDS) return;
	char *a = strdup(full), *b = strdup(ref);
	if (!a || !b) { free(a); free(b); return; }
	if (f->n == WEB_CANDS) { f->n--; free(f->c[f->n].url); free(f->c[f->n].ref); }
	memmove(&f->c[at + 1], &f->c[at], (size_t)(f->n - at) * sizeof(f->c[0]));
	f->c[at] = (web_cand_t){ a, b, key };
	f->n++;
}

static void web_found_free(web_found_t *f)
{
	for (int i = 0; i < f->n; i++) { free(f->c[i].url); free(f->c[i].ref); }
	f->n = 0;
}

// The end of the tag that starts at p ("<..."): its ">", outside quotes.
static const char *web_tag_end(const char *p)
{
	char q = 0;
	const char *b = p, *first = NULL;
	for (; *p && p - b < 20000; p++)
	{
		if (*p == '>' && !first) first = p;
		if (q) { if (*p == q) q = 0; }
		else if ((*p == '"' || *p == '\'') && p[-1] == '=') q = *p;
		else if (*p == '>') return p;
	}
	return first ? first : p; // a quote never closed
}

// The value of an attribute of the tag tag..end, "" when absent.
static void web_attr(const char *tag, const char *end, const char *name, char *dst, size_t len)
{
	size_t nl = strlen(name);
	dst[0] = 0;
	const char *p = tag;
	while (p < end && !isspace((unsigned char)*p)) p++; // the tag's name
	while (p < end)
	{
		while (p < end && (isspace((unsigned char)*p) || *p == '/')) p++;
		const char *a = p;
		while (p < end && !isspace((unsigned char)*p) && *p != '=' && *p != '/') p++;
		size_t al = (size_t)(p - a);
		if (!al && p < end && *p != '=') { p++; continue; }
		while (p < end && isspace((unsigned char)*p)) p++;
		if (p >= end || *p != '=') continue;
		p++;
		while (p < end && isspace((unsigned char)*p)) p++;
		const char *v = p;
		size_t vl;
		if (p < end && (*p == '"' || *p == '\''))
		{
			v = ++p;
			while (p < end && *p != v[-1]) p++;
			vl = (size_t)(p - v);
			if (p < end) p++;
		}
		else
		{
			while (p < end && !isspace((unsigned char)*p)) p++;
			vl = (size_t)(p - v);
		}
		if (al == nl && !strncasecmp(a, name, nl))
		{
			if (vl >= len) return; // cut, an address would be wrong
			memcpy(dst, v, vl);
			dst[vl] = 0;
			web_entities(dst);
			return;
		}
	}
}

static int web_tag_is(const char *p, const char *name)
{
	size_t l = strlen(name);
	return !strncasecmp(p + 1, name, l) && !isalnum((unsigned char)p[1 + l]) && p[1 + l] != '-';
}

static int web_type_kind(const char *t)
{
	if (strcasestr(t, "mpegurl")) return 1;
	if (strcasestr(t, "webm") || strcasestr(t, "ogg")) return 4;
	if (!strncasecmp(t, "video/", 6)) return 2;
	if (!strncasecmp(t, "audio/", 6)) return 3;
	return 0;
}

// The videos of a page: base is its address. The addresses of its iframes
// go in frames (nf of them) when frames is not NULL.
static void web_scan(web_found_t *f, char *page, const char *base, char (*frames)[WEB_URL + 1], int *nf)
{
	char v[WEB_URL + 1], t[200], q[64];
	int in_audio = 0, no_end = 0, steps = 0;
	// (each part of the page is looked at once: a page made to be slow must
	// not hold the player)
	for (const char *p = page; (p = strchr(p, '<')); p++)
	{
		if (!(++steps & 1023) && web_give_up()) return;
		if (!strncmp(p, "<!--", 4))
		{
			const char *e = no_end ? NULL : strstr(p, "-->");
			if (e) p = e + 2;
			else no_end = 1;
			continue;
		}
		if (web_tag_is(p, "title") && !f->title[0])
		{
			const char *b = web_tag_end(p);
			if (*b == '>') web_clean(f->title, sizeof(f->title), b + 1, strnlen(b + 1, 4000) < 4000 ? strcspn(b + 1, "<") : 4000);
			p = *b ? b : b - 1;
			continue;
		}
		if (!strncasecmp(p, "</audio", 7)) in_audio = 0;
		int video = web_tag_is(p, "video"), audio = web_tag_is(p, "audio"), source = web_tag_is(p, "source");
		int meta = web_tag_is(p, "meta"), iframe = web_tag_is(p, "iframe");
		if (audio) in_audio = 1;
		if (video) in_audio = 0;
		if (!video && !audio && !source && !meta && !iframe) continue;
		const char *tag = p, *e = web_tag_end(p);
		p = e - 1; // goes on after this tag
		if (meta)
		{
			web_attr(tag, e, "property", t, sizeof(t));
			if (!t[0]) web_attr(tag, e, "name", t, sizeof(t));
			if (!strcasecmp(t, "og:title"))
			{
				web_attr(tag, e, "content", v, sizeof(v));
				if (v[0]) web_clean(f->title, sizeof(f->title), v, strlen(v));
			}
			// og:video is often the page of a player, not a video
			if (!strncasecmp(t, "og:video", 8) || !strcasecmp(t, "twitter:player:stream"))
			{
				web_attr(tag, e, "content", v, sizeof(v));
				if (web_kind(v)) web_add(f, base, v, base, 1, 0, 0);
			}
		}
		else if (iframe)
		{
			web_attr(tag, e, "src", v, sizeof(v));
			if (!v[0]) web_attr(tag, e, "data-src", v, sizeof(v));
			if (!v[0]) continue;
			char full[WEB_URL + 1];
			if (!web_join(full, sizeof(full), base, v)) continue;
			if (iptv_web_page(full)) f->youtube = 1;
			else if (frames && *nf < 3) snprintf(frames[(*nf)++], WEB_URL + 1, "%s", full);
		}
		else
		{
			web_attr(tag, e, "type", t, sizeof(t));
			web_attr(tag, e, "src", v, sizeof(v));
			if (!v[0]) web_attr(tag, e, "data-src", v, sizeof(v));
			if (!v[0] || !strncasecmp(t, "image/", 6)) continue;
			int h = 0;
			static const char *const say[] = { "res", "label", "size", "data-res", "data-quality", "title", "height" };
			for (unsigned i = 0; source && !h && i < sizeof(say) / sizeof(say[0]); i++)
			{
				web_attr(tag, e, say[i], q, sizeof(q));
				h = web_quality(q);
			}
			int kind = web_kind(v);
			if (!kind) kind = web_type_kind(t);
			if (!kind) kind = in_audio || audio ? 3 : 2;
			web_add(f, base, v, base, 0, kind, h);
		}
	}

	// then every address that ends like a video, also in the scripts, where
	// "/" may be written "\/" and "&" "\u0026"
	char *w = page;
	for (const char *r = page; *r;)
	{
		if (*r == '\\' && r[1] == '/') { *w++ = '/'; r += 2; }
		else if (*r == '\\' && r[1] == 'u' && !strncasecmp(r + 2, "002f", 4)) { *w++ = '/'; r += 6; }
		else if (*r == '\\' && r[1] == 'u' && !strncmp(r + 2, "0026", 4)) { *w++ = '&'; r += 6; }
		else if (*r == '\\' && r[1] == 'u' && !strncasecmp(r + 2, "003d", 4)) { *w++ = '='; r += 6; }
		else if (*r == '&' && !strncmp(r, "&amp;", 5)) { *w++ = '&'; r += 5; }
		else if (*r == '&' && !strncmp(r, "&quot;", 6)) { *w++ = '"'; r += 6; }
		else *w++ = *r++;
	}
	*w = 0;
	static const char stop[] = "\"'<>()[]{}\\`,;|";
	int found = 0;
	for (char *p = page; (p = strchr(p, '.')) && found < 2000; p++)
	{
		if (!(++steps & 1023) && web_give_up()) return;
		static const char *const ext[] = { ".m3u8", ".mp4", ".m4v", ".mov", ".mkv", ".webm", ".mp3", ".m4a" };
		size_t l = 0;
		for (unsigned i = 0; i < sizeof(ext) / sizeof(ext[0]) && !l; i++)
			if (!strncasecmp(p, ext[i], strlen(ext[i]))) l = strlen(ext[i]);
		if (!l) continue;
		unsigned char after = (unsigned char)p[l];
		if (after > ' ' && !strchr("?#&", after) && !strchr(stop, after)) continue;
		char *b = p, *e = p + l;
		while (b > page && (unsigned char)b[-1] > ' ' && !strchr(stop, b[-1]) && p - b < 2000) b--;
		while ((unsigned char)*e > ' ' && !strchr(stop, *e) && e - p < 2000) e++;
		found++;
		// "src=https://..." or "src=film.mp4" without quotes
		if (!iptv_is_url(b))
		{
			char *u = b;
			while (u < p && !iptv_is_url(u)) u++;
			if (u < p) b = u;
			else for (u = b; u < p && *u != '?'; u++) if (*u == '=') b = u + 1;
		}
		if (b == p || (b[0] == '.' && strncmp(b, "../", 3) && strncmp(b, "./", 2))) { p = e - 1; continue; }
		snprintf(v, sizeof(v), "%.*s", (int)(e - b), b);
		if (web_kind(v) || strchr(v, '?')) web_add(f, base, v, base, 2, 0, 0);
		p = e - 1;
	}
}

// Opens an address in the player: 0, or a WE_ error.
static int web_open(const char *url, const char *ref)
{
	char from[WEB_URL + 1];
	iptv_set_opts(&media_opts, WEB_UA, web_referer(from, sizeof(from), ref, url));
	av_dict_set(&media_opts, "reconnect", "1", 0);
	av_dict_set(&media_opts, "reconnect_streamed", "1", 0);
	av_dict_set(&media_opts, "reconnect_on_network_error", "1", 0);
	av_dict_set(&media_opts, "reconnect_delay_max", "5", 0);
	jf_net_init();
	media_max_h = iptv_max_h();
	media_open_cancel = web_give_up;
	int err = media_open(url) ? WE_FORMAT : WE_NONE;
	media_open_cancel = NULL;
	av_dict_free(&media_opts);
	if (web_cancelled || quit_requested) err = WE_CANCEL;
	if (!err)
	{
		// only the sound of a video whose pictures cannot be decoded
		int pictures = 0;
		for (unsigned i = 0; i < mc.fmt->nb_streams; i++)
			pictures |= mc.fmt->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO && !(mc.fmt->streams[i]->disposition & AV_DISPOSITION_ATTACHED_PIC);
		if (pictures && mc.vstream < 0) err = WE_FORMAT;
		else if (mc.vstream >= 0 && (mc.vdec->width > 2048 || mc.vdec->height > 1200)) err = WE_TOO_LARGE;
	}
	if (err)
	{
		media_close();
		media_max_h = 0;
	}
	return err;
}

// Finds and opens the video of a link. title: what the page calls it.
static int web_resolve(const char *url, char *title, size_t tlen)
{
	title[0] = 0;
	if (iptv_web_page(url)) return WE_YOUTUBE;
	char *page = NULL, *at = (char *)malloc(WEB_URL + 1);
	web_found_t *f = (web_found_t *)calloc(1, sizeof(*f));
	char (*frames)[WEB_URL + 1] = calloc(3, sizeof(*frames));
	int err = at && f && frames ? web_read_page(url, NULL, &page, at, WEB_URL + 1) : WE_UNREACHABLE, nf = 0;
	if (!err && !page) err = web_open(url, NULL); // the link is the video
	else if (!err)
	{
		web_scan(f, page, at, frames, &nf);
		free(page);
		page = NULL;
		snprintf(title, tlen, "%s", f->title);
		// nothing in the page: its frames, where many sites keep the player
		for (int i = 0; i < nf && !f->n && !web_cancelled; i++)
		{
			char *fat = (char *)malloc(WEB_URL + 1);
			if (fat && !web_read_page(frames[i], at, &page, fat, WEB_URL + 1) && page) web_scan(f, page, fat, NULL, NULL);
			free(page);
			page = NULL;
			free(fat);
		}
		printf("mediacenter: internet: pagina con %d indirizzi di video\n", f->n);
		err = web_cancelled ? WE_CANCEL : f->youtube && !f->n ? WE_YOUTUBE : WE_NO_VIDEO;
		for (int i = 0; i < f->n && i < WEB_TRIES && err != WE_CANCEL; i++)
		{
			int e = web_open(f->c[i].url, f->c[i].ref);
			err = e;
			if (!e) break;
		}
	}
	if (f) web_found_free(f);
	free(f);
	free(frames);
	free(at);
	return err;
}

// --- Playback ----------------------------------------------------------------------

// input_extra while a video plays: what a phone asks, as a key. Given again
// until web_key has it, as another key may be needed first (the exit
// question, the format box).
static int web_input(double now)
{
	static double last;
	if (now - last < 0.1 && now >= last) return 0;
	int c = web_cmd();
	if (!c) return 0;
	last = now;
	if (c != WC_PAUSE) return WEB_KEY;
	pthread_mutex_lock(&web.lock);
	if (web.cmd == WC_PAUSE) web.cmd = WC_NONE;
	pthread_mutex_unlock(&web.lock);
	return KEY_PLAYPAUSE;
}

static int web_key(int code)
{
	if (code == WEB_KEY) return 2;
	int live = mc.duration <= 0;
	if (!live && !nr_no_seek()) return 0;
	// live: nothing to seek or pause; or a server that cannot seek
	switch (code)
	{
	case KEY_ESC:
	case KEY_STOP:
	case KEY_STOPCD:
		return live ? 2 : 0;
	case KEY_PLAY:
	case KEY_PLAYCD:
	case KEY_PAUSE:
	case KEY_PAUSECD:
	case KEY_PLAYPAUSE:
		return live;
	case KEY_PAGEDOWN:
	case KEY_FASTFORWARD:
	case KEY_PAGEUP:
	case KEY_REWIND:
	case KEY_RIGHT:
	case KEY_NEXTSONG:
	case KEY_LEFT:
	case KEY_PREVIOUSSONG:
		return 1;
	}
	return 0;
}

static legend_t legend_web_live[] =
{
	{ "B", "Indietro" },
	{ "\x12 \x13", "Audio" },
	{ "X", "Esci" },
};

static void web_osd(osd_info_t *info)
{
	if (mc.duration <= 0)
	{
		info->live = 1;
		info->state_label = "IN DIRETTA";
		info->legend = legend_web_live;
		info->legend_n = sizeof(legend_web_live) / sizeof(legend_web_live[0]);
	}
	if (nr_waiting == 2 && info->state == ST_PLAY) info->state_label = "ATTENDO LA RETE";
}

// Opens and plays a link. Returns END_QUIT to quit the application.
static int web_play(const char *link)
{
	if (boot_wait()) { web_set(WS_IDLE, WE_NONE, NULL, 0); return END_BACK; }
	char url[WEB_URL + 1], title[200], name[200], shown[200], host[120];
	snprintf(url, sizeof(url), "%s", link); // link may be an item of the list
	web_name(name, sizeof(name), url);
	web_host(host, sizeof(host), url);
	web_set(WS_OPENING, WE_NONE, name, 0);
	iptv_ascii(shown, sizeof(shown), name);
	const char *wait[] = { TR("Apro il video..."), shown, "", TR("B per annullare") };
	jf_screen(TR("Video da internet"), wait, 4);
	printf("mediacenter: internet: apro un link di %s\n", host);
	web_cancelled = 0;
	int err = web_resolve(url, title, sizeof(title));
	if (err)
	{
		printf("mediacenter: internet: %s\n", err == WE_CANCEL ? "annullato" : web_err_it[err]);
		web_set(WS_IDLE, err == WE_CANCEL ? WE_NONE : err, NULL, 0);
		if (quit_requested) return END_QUIT;
		if (err == WE_CANCEL) return END_BACK;
		const char *lines[] = { TR(web_err_it[err]), shown };
		jf_screen(TR("Video da internet"), lines, 2);
		for (double end = now_seconds() + 5.0; now_seconds() < end && !quit_requested && !web_cmd();)
			if (wait_key_for(0.1)) break;
		return END_DONE;
	}

	// its name: what the page says, or the file's own title, or the address
	AVDictionaryEntry *tag = av_dict_get(mc.fmt->metadata, "title", NULL, 0);
	if (!title[0] && tag) web_clean(title, sizeof(title), tag->value, strlen(tag->value));
	if (!title[0]) snprintf(title, sizeof(title), "%s", name);
	int live = mc.duration <= 0;
	web_remember(title, url);
	web_set(WS_PLAYING, WE_NONE, title, live);
	iptv_ascii(shown, sizeof(shown), title);
	if (mc.vstream >= 0 || !tag) snprintf(mc.title, sizeof(mc.title), "%s", shown);
	for (char *q = shown; *q; q++) if (*q == '/') *q = '-';
	char apath[300];
	snprintf(apath, sizeof(apath), "Internet/%s", shown);

	nr_vod = !live;
	nr_waiting = 0;
	nr_start(); // the network read ahead in its own thread
	native_retry();
	native_fb = !mc.audio_only && !getenv("MC_ARMSCALE");
	aui_path = apath;
	play_key_hook = web_key;
	play_osd_hook = web_osd;
	input_extra = web_input;
	int r = media_play(0);
	input_extra = NULL;
	play_key_hook = NULL;
	play_osd_hook = NULL;
	aui_path = NULL;
	native_fb = 0;
	// ended by itself long before the end: the network
	int cut = r == END_DONE && !live && mc.vstream >= 0 && mc.clock < mc.duration - 20;
	if (!(mc.audio_only && fb_menu)) fb_native(0, 0, 0);
	media_close();
	media_max_h = 0;
	nr_vod = nr_waiting = 0;
	if (cut) printf("mediacenter: internet: %s\n", web_err_it[WE_CUT]);
	web_set(WS_IDLE, cut ? WE_CUT : WE_NONE, NULL, 0);
	if (r == END_QUIT || quit_requested) return END_QUIT;
	if (cut)
	{
		const char *lines[] = { TR(web_err_it[WE_CUT]), shown };
		jf_screen(TR("Video da internet"), lines, 2);
		for (double end = now_seconds() + 5.0; now_seconds() < end && !quit_requested && !web_cmd();)
			if (wait_key_for(0.1)) break;
	}
	return r;
}

// --- The screen --------------------------------------------------------------------

// Top left the steps, top right the QR code, below the last videos.
static void web_draw(const char *addr, int sel)
{
	menu_begin();
	if (!fb_mem) return;
	int sx = menu_sx(), sy = menu_sy(), gw = GLYPH_W * sx, ox = menu_ox(), mw = menu_w(), mx = 12 * sx;
	uint32_t white = fb_rgb(255, 255, 255), grey = fb_rgb(160, 160, 160), accent = fb_rgb(40, 90, 190), yellow = fb_rgb(255, 200, 80);
	const char *name = "MiSTer MediaCenter";
	text_centre(6 * sy, text_w(name, 2 * sx) <= mw - 2 * mx ? 2 * sx : sx, 3 * sy, 1, name, white);
	char line[256];
	fit_text(line, sizeof(line), TR("Video da internet"), (mw - 2 * mx) / gw);
	fb_text_xy(ox + mx, 34 * sy, sx, sy, 0, line, grey);
	int row_h = (cjk_lang() ? 14 : 12) * sy, y;
	uint8_t qr[QR_N][QR_N];
	if (addr[0])
	{
		fb_text_xy(ox + mx, 47 * sy, sx, 2 * sy, 1, addr, yellow);
		if (qr_make(qr, addr))
		{
			// squares on the TV: the lists' frame buffer is 4:3 whatever its size
			int w = fb_w == 720 ? 6 : 3 * sy, h = 3 * sy;
			int x0 = ox + mw - mx - (QR_N + 8) * w, y0 = 66 * sy;
			fb_fill_rect(x0, y0, (QR_N + 8) * w, (QR_N + 8) * h, white);
			for (int j = 0; j < QR_N; j++)
				for (int i = 0; i < QR_N; i++)
					if (qr[j][i]) fb_fill_rect(x0 + (i + 4) * w, y0 + (j + 4) * h, w, h, fb_rgb(0, 0, 0));
		}
		static const char *const steps[] = {
			"1 Inquadra il codice", "  o scrivi l'indirizzo", "2 Incolla un link", "3 Premi Riproduci",
		};
		y = 70 * sy;
		for (unsigned i = 0; i < sizeof(steps) / sizeof(steps[0]); i++, y += row_h)
			fb_text_xy(ox + mx, y, sx, sy, 1, TR(steps[i]), white);
		fb_text_xy(ox + mx, y + 4 * sy, sx, sy, 0, TR("Stessa rete del MiSTer"), grey);
	}
	else fb_text_xy(ox + mx, 70 * sy, sx, sy, 1, TR("Nessuna rete"), yellow);

	int top = 168 * sy, rows = (fb_h - 17 * sy - top) / row_h;
	fb_text_xy(ox + mx, top - 13 * sy, sx, sy, 0, TR("Ultimi video"), grey);
	if (!web.n) fb_text_xy(ox + mx, top + 2 * sy, sx, sy, 1, TR("Nessun video ancora"), grey);
	int first = sel - rows / 2;
	if (first > web.n - rows) first = web.n - rows;
	if (first < 0) first = 0;
	for (int i = first; i < web.n && i < first + rows; i++)
	{
		int ry = top + (i - first) * row_h;
		if (i == sel) fb_fill_rect(ox + mx / 2, ry, mw - mx, row_h, accent);
		char t[200];
		iptv_ascii(t, sizeof(t), web.item[i].title);
		fit_text(line, sizeof(line), t, (mw - 2 * mx) / gw);
		fb_text_xy(ox + mx, ry + (row_h - 8 * sy) / 2, sx, sy, 1, line, white);
	}
	text_centre(fb_h - 14 * sy, sx, sy, 1, web.n ? TR("A Apri  B Indietro  Y Elimina  X Esci") : TR("B Indietro  X Esci"), fb_rgb(230, 230, 230));
	menu_end();
}

// The source. Returns 1 to quit the application.
static int web_browse(void)
{
	web_load();
	if (web_start())
	{
		jf_message(TR("Video da internet"), TR("Nessuna rete"));
		return 0;
	}
	int sel = 0, ret = 0, draw = 1;
	char ip[48] = "", old[48] = "", addr[80] = "";
	double look = 0;
	while (!quit_requested)
	{
		double now = now_seconds();
		if (now >= look)
		{
			// the network may come (or change address) while this is open
			look = now + 3.0;
			web_address(ip, sizeof(ip));
			if (strcmp(ip, old))
			{
				snprintf(old, sizeof(old), "%s", ip);
				addr[0] = 0;
				if (ip[0]) snprintf(addr, sizeof(addr), "http://%s:%d", ip, web.port);
				printf("mediacenter: internet: pagina per il telefono %s\n", ip[0] ? addr : "senza rete");
				draw = 1;
			}
		}
		if (draw) web_draw(addr, sel);
		draw = 0;

		static char url[WEB_URL + 1];
		url[0] = 0;
		pthread_mutex_lock(&web.lock);
		if (web.cmd == WC_PLAY) snprintf(url, sizeof(url), "%s", web.cmd_url);
		web.cmd = WC_NONE;
		pthread_mutex_unlock(&web.lock);
		if (!url[0])
		{
			int code = input_key(now);
			if (!code) { usleep(20000); continue; }
			if (code == KEY_TAB) { ret = 1; break; }
			if (code == KEY_ESC || code == KEY_BACKSPACE) break;
			if (!web.n) continue;
			draw = 1;
			code = menu_nav(code, &sel, web.n, 4);
			if (!code) continue;
			if (code == KEY_SPACE)
			{
				web_forget(sel);
				if (sel >= web.n) sel = web.n ? web.n - 1 : 0;
				continue;
			}
			if (code != KEY_ENTER && code != KEY_PLAY) continue;
			snprintf(url, sizeof(url), "%s", web.item[sel].url);
		}
		if (web_play(url) == END_QUIT) { ret = 1; break; }
		if (web.n && !strcmp(web.item[0].url, url)) sel = 0; // the video just seen is the first one
		draw = 1;
	}
	web_stop();
	return ret || quit_requested;
}
