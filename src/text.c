/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "text.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <tam_b64.h>
#include <tam_uni.h>

/* Longest charset name and encoded text read as one encoded word. RFC 2047
 * allows 75 characters in all; real mail is sometimes longer. */
#define CHARSET_MAX 40u
#define WORD_TEXT_MAX 1024u

enum charset {
	CS_UTF8,	/* also US-ASCII */
	CS_1252		/* also ISO-8859-1, as WHATWG decodes it */
};

/* Windows-1252 0x80-0x9F; 0 marks the five unassigned bytes. */
static const uint16_t cp1252_high[32] = {
	0x20AC, 0, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021,
	0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0, 0x017D, 0,
	0, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014,
	0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0, 0x017E, 0x0178,
};

struct writer {
	char *out;
	size_t cap;	/* bytes available before the terminator */
	size_t n;
	bool full;
	unsigned flags;
};

static bool unsafe(uint32_t cp)
{
	return cp < 0x20 || cp == 0x7f || (cp >= 0x80 && cp <= 0x9f) ||
	       (cp >= 0x202a && cp <= 0x202e) || (cp >= 0x2066 && cp <= 0x2069);
}

static void put_cp(struct writer *w, uint32_t cp)
{
	if (w->full)
		return;
	if (cp == '\t') {
		cp = ' ';
	} else if (unsafe(cp)) {
		cp = 0xFFFD;
		w->flags |= CLIF_TEXT_REPLACED;
	}
	char buf[4];
	size_t len = tam_utf8_encode(cp, buf);
	if (len > w->cap - w->n) {
		w->full = true;
		w->flags |= CLIF_TEXT_TRUNCATED;
		return;
	}
	memcpy(w->out + w->n, buf, len);
	w->n += len;
}

static void put_bytes(struct writer *w, enum charset cs, const char *s,
                      size_t len)
{
	for (size_t i = 0; i < len && !w->full;) {
		unsigned char c = (unsigned char)s[i];
		uint32_t cp;
		if (c < 0x80) {
			cp = c;
			i++;
		} else if (cs == CS_1252) {
			cp = c >= 0xa0 ? c : cp1252_high[c - 0x80];
			if (cp == 0) {
				cp = 0xFFFD;
				w->flags |= CLIF_TEXT_REPLACED;
			}
			i++;
		} else {
			size_t used = tam_utf8_decode(s + i, len - i, &cp);
			/* A real U+FFFD takes three bytes; one byte means invalid. */
			if (cp == 0xFFFD && used == 1)
				w->flags |= CLIF_TEXT_REPLACED;
			i += used;
		}
		put_cp(w, cp);
	}
}

static bool name_is(const char *s, size_t len, const char *name)
{
	if (strlen(name) != len)
		return false;
	for (size_t i = 0; i < len; i++) {
		char c = s[i];
		if (c >= 'A' && c <= 'Z')
			c = (char)(c - 'A' + 'a');
		if (c != name[i])
			return false;
	}
	return true;
}

static int charset_of(const char *s, size_t len)
{
	const char *star = memchr(s, '*', len);	/* RFC 2231 language */
	if (star)
		len = (size_t)(star - s);
	static const char *const utf8[] = { "utf-8", "utf8", "us-ascii", "ascii" };
	static const char *const w1252[] = { "iso-8859-1", "iso_8859-1",
	                                     "latin1", "latin-1",
	                                     "windows-1252", "cp1252" };
	for (size_t i = 0; i < sizeof utf8 / sizeof utf8[0]; i++)
		if (name_is(s, len, utf8[i]))
			return CS_UTF8;
	for (size_t i = 0; i < sizeof w1252 / sizeof w1252[0]; i++)
		if (name_is(s, len, w1252[i]))
			return CS_1252;
	return -1;
}

static int hex(char c)
{
	if (c >= '0' && c <= '9')
		return c - '0';
	if (c >= 'A' && c <= 'F')
		return c - 'A' + 10;
	if (c >= 'a' && c <= 'f')
		return c - 'a' + 10;
	return -1;
}

/* An encoded word decoded into its charset's bytes. */
struct word {
	size_t end;		/* offset just past "?=" */
	enum charset cs;
	unsigned char bytes[WORD_TEXT_MAX];
	size_t len;
};

static bool charset_char(char c)
{
	return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
	       (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' ||
	       c == ':' || c == '*';
}

/* Is there an encoded word at in[i]? 1 and *wd filled when it decodes;
 * 0 when there is none; -1 when it looks like one but cannot be decoded. */
static int read_word(const char *in, size_t len, size_t i, struct word *wd)
{
	if (len - i < 2 || in[i] != '=' || in[i + 1] != '?')
		return 0;
	size_t p = i + 2, cs_start = p;
	while (p < len && p - cs_start <= CHARSET_MAX && charset_char(in[p]))
		p++;
	size_t cs_len = p - cs_start;
	if (cs_len == 0 || cs_len > CHARSET_MAX || len - p < 3 || in[p] != '?' ||
	    in[p + 2] != '?')
		return 0;
	char enc = in[p + 1];
	if (enc != 'B' && enc != 'b' && enc != 'Q' && enc != 'q')
		return 0;
	size_t text = p + 3, q = text;
	while (q + 1 < len && !(in[q] == '?' && in[q + 1] == '=')) {
		if (in[q] <= ' ' || in[q] > '~' || in[q] == '?' ||
		    q - text >= WORD_TEXT_MAX)
			return -1;
		q++;
	}
	if (q + 1 >= len)
		return -1;	/* no "?=" */
	int cs = charset_of(in + cs_start, cs_len);
	if (cs < 0)
		return -1;

	size_t tlen = q - text;
	wd->end = q + 2;
	wd->cs = (enum charset)cs;
	if (enc == 'B' || enc == 'b') {
		size_t n = 0;
		unsigned char *raw = tam_b64_decode(in + text, tlen, &n);
		if (!raw)
			return -1;
		if (n > sizeof wd->bytes)
			n = sizeof wd->bytes;	/* cannot happen: n < tlen */
		memcpy(wd->bytes, raw, n);
		free(raw);
		wd->len = n;
		return 1;
	}
	size_t n = 0;
	for (size_t k = text; k < q; k++) {
		char c = in[k];
		if (c == '_') {
			wd->bytes[n++] = ' ';
		} else if (c == '=') {
			int hi = k + 2 < q ? hex(in[k + 1]) : -1;
			int lo = hi >= 0 ? hex(in[k + 2]) : -1;
			if (lo < 0)
				return -1;
			wd->bytes[n++] = (unsigned char)(hi * 16 + lo);
			k += 2;
		} else {
			wd->bytes[n++] = (unsigned char)c;
		}
	}
	wd->len = n;
	return 1;
}

/* Bytes of adjacent encoded words in one charset are joined before they are
 * read, since some mailers split a character between two words. */
struct pending {
	enum charset cs;
	char bytes[2 * WORD_TEXT_MAX];
	size_t len;
};

static void flush(struct writer *w, struct pending *p)
{
	put_bytes(w, p->cs, p->bytes, p->len);
	p->len = 0;
}

static void add_word(struct writer *w, struct pending *p, const struct word *wd)
{
	if (p->len > 0 && (p->cs != wd->cs || p->len + wd->len > sizeof p->bytes))
		flush(w, p);
	p->cs = wd->cs;
	memcpy(p->bytes + p->len, wd->bytes, wd->len);
	p->len += wd->len;
}

static bool is_wsp(char c)
{
	return c == ' ' || c == '\t';
}

static bool has_word_start(const char *in, size_t len)
{
	for (size_t i = 0; i + 1 < len; i++)
		if (in[i] == '=' && in[i + 1] == '?')
			return true;
	return false;
}

static size_t decode(const char *in, size_t len, char *out, size_t outlen,
                     unsigned *flags, bool words)
{
	if (outlen == 0)
		return 0;
	struct writer w = { .out = out, .cap = outlen - 1 };
	struct pending *p = NULL;
	struct word *wd = NULL;

	if (words && has_word_start(in, len)) {
		p = malloc(sizeof *p);
		wd = malloc(sizeof *wd);
		if (!p || !wd) {
			free(p);
			free(wd);
			p = NULL;
			wd = NULL;
			w.flags |= CLIF_TEXT_UNDECODED;	/* show it raw instead */
		} else {
			p->len = 0;
		}
	}

	size_t i = 0, plain = 0;
	while (i < len && !w.full) {
		int rc = wd ? read_word(in, len, i, wd) : 0;
		if (rc == 0) {
			i++;
			continue;
		}
		if (rc < 0) {
			w.flags |= CLIF_TEXT_UNDECODED;
			i += 2;
			continue;
		}
		/* White space alone between two decoded words is dropped. */
		size_t gap = plain;
		while (gap < i && is_wsp(in[gap]))
			gap++;
		if (plain < i && !(gap == i && p->len > 0)) {
			flush(&w, p);
			put_bytes(&w, CS_UTF8, in + plain, i - plain);
		}
		add_word(&w, p, wd);
		i = plain = wd->end;
	}
	if (p)
		flush(&w, p);
	if (plain < len)
		put_bytes(&w, CS_UTF8, in + plain, len - plain);
	free(p);
	free(wd);
	out[w.n] = '\0';
	if (flags)
		*flags |= w.flags;
	return w.n;
}

size_t clif_text_decode(const char *in, size_t len, char *out, size_t outlen,
                        unsigned *flags)
{
	return decode(in, len, out, outlen, flags, true);
}

size_t clif_text_plain(const char *in, size_t len, char *out, size_t outlen,
                       unsigned *flags)
{
	return decode(in, len, out, outlen, flags, false);
}
