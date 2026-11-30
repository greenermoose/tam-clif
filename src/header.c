/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "header.h"

#include <errno.h>
#include <stdint.h>
#include <string.h>

#include "text.h"

/* Deeper comments are still skipped, but mark the field malformed. */
#define COMMENT_DEPTH_MAX 8u

/* A display name is read into this much space before it is decoded, so
 * encoded words longer than the decoded name still fit. */
#define PHRASE_MAX (4u * CLIF_NAME_MAX)

static bool is_wsp(char c)
{
	return c == ' ' || c == '\t';
}

static bool is_alpha(char c)
{
	return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

static bool is_digit(char c)
{
	return c >= '0' && c <= '9';
}

static char lower(char c)
{
	return c >= 'A' && c <= 'Z' ? (char)(c - 'A' + 'a') : c;
}

static unsigned text_problems(unsigned flags)
{
	unsigned p = 0;
	if (flags & CLIF_TEXT_TRUNCATED)
		p |= CLIF_HDR_CUT;
	if (flags & CLIF_TEXT_UNDECODED)
		p |= CLIF_HDR_UNDECODED;
	if (flags & CLIF_TEXT_REPLACED)
		p |= CLIF_HDR_REPLACED;
	return p;
}

/* Offset just past the quoted string that opens at s[i]. */
static size_t skip_quoted(const char *s, size_t len, size_t i, bool *bad)
{
	for (i++; i < len; i++) {
		if (s[i] == '\\') {
			i++;
			continue;
		}
		if (s[i] == '"')
			return i + 1;
	}
	*bad = true;
	return len;
}

/* Offset just past the comment, nested or not, that opens at s[i]. */
static size_t skip_comment(const char *s, size_t len, size_t i, bool *bad)
{
	size_t depth = 0;

	for (; i < len; i++) {
		if (s[i] == '\\') {
			i++;
			continue;
		}
		if (s[i] == '(') {
			if (++depth > COMMENT_DEPTH_MAX)
				*bad = true;
		} else if (s[i] == ')' && --depth == 0) {
			return i + 1;
		}
	}
	*bad = true;
	return len;
}

struct buf {
	char *s;
	size_t cap;	/* including the terminator */
	size_t n;
	bool cut;
};

static void buf_put(struct buf *b, char c)
{
	if (b->n + 1 < b->cap)
		b->s[b->n++] = c;
	else
		b->cut = true;
}

/* ---- Addresses ---------------------------------------------------- */

/* The next list element at *pos: [*start, *end). A top-level ':' ends a
 * group's name, which is dropped; ',' and ';' end the element. */
static bool next_element(const char *s, size_t len, size_t *pos, size_t *start,
                         size_t *end, bool *bad)
{
	size_t i = *pos;
	bool angle = false;

	if (i >= len)
		return false;
	*start = i;
	while (i < len) {
		char c = s[i];
		if (c == '"') {
			i = skip_quoted(s, len, i, bad);
			continue;
		}
		if (c == '(') {
			i = skip_comment(s, len, i, bad);
			continue;
		}
		if (c == '<') {
			angle = true;
		} else if (c == '>') {
			angle = false;
		} else if (!angle && c == ':') {
			*start = i + 1;
		} else if (!angle && (c == ',' || c == ';')) {
			*end = i;
			*pos = i + 1;
			return true;
		}
		i++;
	}
	*end = len;
	*pos = len;
	return true;
}

/* Words, quoted strings and encoded words of [a, b), with comments dropped
 * and white space runs made single spaces. */
static void collect_phrase(const char *s, size_t a, size_t b, struct buf *out,
                           bool *bad)
{
	bool space = false;

	for (size_t i = a; i < b;) {
		char c = s[i];
		if (c == '(') {
			i = skip_comment(s, b, i, bad);
			space = true;
			continue;
		}
		if (is_wsp(c)) {
			space = true;
			i++;
			continue;
		}
		if (space && out->n > 0)
			buf_put(out, ' ');
		space = false;
		if (c == '"') {
			for (i++; i < b && s[i] != '"'; i++) {
				if (s[i] == '\\' && i + 1 < b)
					i++;
				buf_put(out, s[i]);
			}
			if (i < b)
				i++;
			else
				*bad = true;
			continue;
		}
		buf_put(out, c);
		i++;
	}
}

/* The text of a comment, [a, b) inside its outer parentheses, kept as
 * written apart from quoting backslashes and white space runs. */
static void collect_comment(const char *s, size_t a, size_t b, struct buf *out)
{
	bool space = false;

	for (size_t i = a; i < b; i++) {
		if (is_wsp(s[i])) {
			space = true;
			continue;
		}
		if (space && out->n > 0)
			buf_put(out, ' ');
		space = false;
		if (s[i] == '\\' && i + 1 < b)
			i++;
		buf_put(out, s[i]);
	}
}

/* The address in [a, b), with comments and white space dropped and quoted
 * local parts kept as written. An obsolete route (@a,@b:) is dropped. */
static void collect_addr(const char *s, size_t a, size_t b, struct buf *out,
                         bool *bad)
{
	for (size_t i = a; i < b;) {
		char c = s[i];
		if (c == '(') {
			i = skip_comment(s, b, i, bad);
		} else if (c == '"') {
			size_t e = skip_quoted(s, b, i, bad);
			for (; i < e; i++)
				buf_put(out, s[i]);
		} else if (c == ':') {
			out->n = 0;	/* route before the address */
			i++;
		} else {
			if (!is_wsp(c))
				buf_put(out, c);
			i++;
		}
	}
}

/* Offset of the first top-level `want` in [a, b), or b. */
static size_t find_top(const char *s, size_t a, size_t b, char want, bool *bad)
{
	for (size_t i = a; i < b;) {
		if (s[i] == want)
			return i;
		if (s[i] == '"')
			i = skip_quoted(s, b, i, bad);
		else if (s[i] == '(')
			i = skip_comment(s, b, i, bad);
		else
			i++;
	}
	return b;
}

/* The text inside the last top-level comment of [a, b): the old
 * "addr (Name)" form. */
static bool last_comment(const char *s, size_t a, size_t b, size_t *ca,
                         size_t *cb, bool *bad)
{
	bool found = false;

	for (size_t i = a; i < b;) {
		if (s[i] == '"') {
			i = skip_quoted(s, b, i, bad);
		} else if (s[i] == '(') {
			size_t e = skip_comment(s, b, i, bad);
			*ca = i + 1;
			*cb = e > i + 1 && s[e - 1] == ')' ? e - 1 : e;
			found = true;
			i = e;
		} else {
			i++;
		}
	}
	return found;
}

/* One mailbox from [a, b). false when the element is empty. */
static bool parse_mailbox(const char *s, size_t a, size_t b,
                          struct clif_addr *out, bool *bad, unsigned *tflags)
{
	char phrase[PHRASE_MAX];
	char addr[CLIF_ADDR_MAX * 2];
	struct buf pb = { phrase, sizeof phrase, 0, false };
	struct buf ab = { addr, sizeof addr, 0, false };

	size_t lt = find_top(s, a, b, '<', bad);
	if (lt < b) {
		collect_phrase(s, a, lt, &pb, bad);
		size_t gt = find_top(s, lt + 1, b, '>', bad);
		if (gt == b)
			*bad = true;
		collect_addr(s, lt + 1, gt, &ab, bad);
	} else if (find_top(s, a, b, '@', bad) < b) {
		collect_addr(s, a, b, &ab, bad);
		size_t ca, cb;
		if (last_comment(s, a, b, &ca, &cb, bad))
			collect_comment(s, ca, cb, &pb);
	} else {
		/* A bare phrase: keep it as the name. */
		collect_phrase(s, a, b, &pb, bad);
		if (pb.n > 0)
			*bad = true;
	}
	if (pb.cut || ab.cut || ab.n >= CLIF_ADDR_MAX)
		*tflags |= CLIF_TEXT_TRUNCATED;
	if (pb.n == 0 && ab.n == 0)
		return false;
	clif_text_decode(phrase, pb.n, out->name, sizeof out->name, tflags);
	clif_text_plain(addr, ab.n, out->addr, sizeof out->addr, tflags);
	return true;
}

static unsigned parse_list(const char *s, size_t len, struct clif_addr *items,
                           size_t max, size_t *count, size_t *dropped,
                           unsigned bad_bit)
{
	size_t pos = 0, start, end;
	bool bad = false;
	unsigned tflags = 0;
	struct clif_addr spare;

	*count = 0;
	*dropped = 0;
	while (next_element(s, len, &pos, &start, &end, &bad)) {
		struct clif_addr *slot = *count < max ? &items[*count] : &spare;
		if (!parse_mailbox(s, start, end, slot, &bad, &tflags))
			continue;
		if (slot == &spare)
			(*dropped)++;
		else
			(*count)++;
	}
	return (bad ? bad_bit : 0) | text_problems(tflags);
}

unsigned clif_addr_parse(const char *s, size_t len, struct clif_addr_list *list,
                         unsigned bad)
{
	unsigned p = parse_list(s, len, list->items, CLIF_ADDR_LIST_MAX,
	                        &list->count, &list->dropped, bad);
	return list->dropped > 0 ? p | CLIF_HDR_CUT : p;
}

/* ---- Message IDs -------------------------------------------------- */

/* The msg-id that opens at s[*pos] == '<', without its brackets. 1, or -1
 * for a malformed one; *pos moves past what was read either way. */
static int read_id(const char *s, size_t len, size_t *pos, char *out,
                   size_t outlen)
{
	size_t start = *pos + 1, i = start;

	for (; i < len && s[i] != '>'; i++) {
		unsigned char c = (unsigned char)s[i];
		if (c <= ' ' || c >= 0x7f || c == '<') {
			*pos = c == '<' ? i : i + 1;
			return -1;
		}
	}
	if (i >= len) {
		*pos = len;
		return -1;
	}
	*pos = i + 1;
	size_t n = i - start;
	if (n == 0 || n >= outlen)
		return -1;
	memcpy(out, s + start, n);
	out[n] = '\0';
	return 1;
}

/* The next msg-id from *pos, passing over comments, quoted strings and the
 * phrases obsolete syntax allows. 1 found, 0 at the end, -1 malformed. */
static int next_id(const char *s, size_t len, size_t *pos, char *out,
                   size_t outlen)
{
	bool bad = false;

	for (size_t i = *pos; i < len;) {
		if (s[i] == '(') {
			i = skip_comment(s, len, i, &bad);
		} else if (s[i] == '"') {
			i = skip_quoted(s, len, i, &bad);
		} else if (s[i] == '<') {
			*pos = i;
			return read_id(s, len, pos, out, outlen);
		} else {
			i++;
		}
	}
	*pos = len;
	return bad ? -1 : 0;
}

/* Message-ID: exactly one msg-id, with only CFWS around it. */
static bool parse_message_id(const char *s, size_t len, char *out)
{
	bool bad = false;
	size_t i = 0;

	while (i < len && (is_wsp(s[i]) || s[i] == '('))
		i = s[i] == '(' ? skip_comment(s, len, i, &bad) : i + 1;
	if (bad || i >= len || s[i] != '<' ||
	    read_id(s, len, &i, out, CLIF_ID_MAX) < 0) {
		out[0] = '\0';
		return false;
	}
	while (i < len && (is_wsp(s[i]) || s[i] == '('))
		i = s[i] == '(' ? skip_comment(s, len, i, &bad) : i + 1;
	if (bad || i < len) {
		out[0] = '\0';
		return false;
	}
	return true;
}

/* References: keep every ID when they fit, otherwise the first and as many
 * of the newest as fit. Returns the problem bits. */
static unsigned parse_references(const char *s, size_t len,
                                 struct clif_header *h)
{
	char id[CLIF_ID_MAX];
	size_t pos = 0, total = 0, first = 0, n = 0;
	unsigned p = 0;
	int rc;

	while ((rc = next_id(s, len, &pos, id, sizeof id)) != 0) {
		if (rc < 0) {
			p |= CLIF_HDR_BAD_REFERENCES;
			continue;
		}
		size_t need = strlen(id) + 1;
		if (n++ == 0)
			first = need;
		total += need;
	}

	size_t used = 0, before = 0, k = 0;
	pos = 0;
	while ((rc = next_id(s, len, &pos, id, sizeof id)) != 0) {
		if (rc < 0)
			continue;
		size_t need = strlen(id) + 1;
		/* Keep the first, then every ID whose suffix fits what is left. */
		bool keep = k == 0 || total <= sizeof h->references ||
		            total - before <= sizeof h->references - first;
		before += need;
		k++;
		if (!keep) {
			p |= CLIF_HDR_CUT;
			continue;
		}
		memcpy(h->references + used, id, need);
		used += need;
		h->ref_count++;
	}
	return p;
}

/* ---- Dates -------------------------------------------------------- */

struct tok {
	const char *s;
	size_t len;
};

static bool num(struct tok t, size_t minlen, size_t maxlen, int *out)
{
	if (t.len < minlen || t.len > maxlen)
		return false;
	int v = 0;
	for (size_t i = 0; i < t.len; i++) {
		if (!is_digit(t.s[i]))
			return false;
		v = v * 10 + (t.s[i] - '0');
	}
	*out = v;
	return true;
}

static bool all_alpha(struct tok t)
{
	for (size_t i = 0; i < t.len; i++)
		if (!is_alpha(t.s[i]))
			return false;
	return t.len > 0;
}

/* Index of t among the three-letter names, matching a full name too. */
static int name_index(struct tok t, const char *const *names, int count)
{
	if (t.len < 3 || !all_alpha(t))
		return -1;
	for (int i = 0; i < count; i++)
		if (lower(t.s[0]) == names[i][0] && lower(t.s[1]) == names[i][1] &&
		    lower(t.s[2]) == names[i][2])
			return i;
	return -1;
}

static bool zone_offset(struct tok t, int *offset)
{
	static const struct {
		const char *name;
		int hours;
	} named[] = {
		{ "ut", 0 }, { "gmt", 0 }, { "z", 0 },
		{ "est", -5 }, { "edt", -4 }, { "cst", -6 }, { "cdt", -5 },
		{ "mst", -7 }, { "mdt", -6 }, { "pst", -8 }, { "pdt", -7 },
	};
	int hhmm;

	if (t.len == 5 && (t.s[0] == '+' || t.s[0] == '-') &&
	    num((struct tok){ t.s + 1, 4 }, 4, 4, &hhmm)) {
		if (hhmm / 100 > 23 || hhmm % 100 > 59)
			return false;
		int sec = (hhmm / 100) * 3600 + (hhmm % 100) * 60;
		*offset = t.s[0] == '-' ? -sec : sec;
		return true;
	}
	if (!all_alpha(t) || t.len > 5)
		return false;
	for (size_t i = 0; i < sizeof named / sizeof named[0]; i++) {
		if (strlen(named[i].name) != t.len)
			continue;
		size_t k = 0;
		while (k < t.len && lower(t.s[k]) == named[i].name[k])
			k++;
		if (k == t.len) {
			*offset = named[i].hours * 3600;
			return true;
		}
	}
	/* RFC 5322 4.3: military and other alphabetic zones mean -0000. */
	*offset = 0;
	return true;
}

int clif_date_parse(const char *s, size_t len, tam_instant_t *out, int *offset)
{
	static const char *const days[] = { "mon", "tue", "wed", "thu", "fri",
	                                    "sat", "sun" };
	static const char *const months[] = { "jan", "feb", "mar", "apr", "may",
	                                      "jun", "jul", "aug", "sep", "oct",
	                                      "nov", "dec" };
	struct tok t[8];
	size_t nt = 0;
	bool bad = false;

	for (size_t i = 0; i < len && nt < sizeof t / sizeof t[0];) {
		if (s[i] == '(') {
			i = skip_comment(s, len, i, &bad);
			continue;
		}
		if (is_wsp(s[i]) || s[i] == ',') {
			i++;
			continue;
		}
		size_t a = i;
		while (i < len && !is_wsp(s[i]) && s[i] != ',' && s[i] != '(')
			i++;
		t[nt++] = (struct tok){ s + a, i - a };
	}

	size_t k = 0;
	if (k < nt && all_alpha(t[k]) && name_index(t[k], days, 7) >= 0)
		k++;
	int day, month, year, hour, minute, second = 0, zone = 0;
	if (bad || nt < k + 4 || !num(t[k], 1, 2, &day))
		goto invalid;
	month = name_index(t[k + 1], months, 12);
	if (month < 0 || !num(t[k + 2], 2, 4, &year))
		goto invalid;
	if (t[k + 2].len == 2)
		year += year < 50 ? 2000 : 1900;
	else if (t[k + 2].len == 3)
		year += 1900;

	/* hh:mm or hh:mm:ss, one or two digits each. */
	struct tok tm = t[k + 3];
	const char *c1 = memchr(tm.s, ':', tm.len);
	if (!c1)
		goto invalid;
	size_t rest = tm.len - (size_t)(c1 + 1 - tm.s);
	const char *c2 = memchr(c1 + 1, ':', rest);
	struct tok th = { tm.s, (size_t)(c1 - tm.s) };
	struct tok tmin = { c1 + 1, c2 ? (size_t)(c2 - c1 - 1) : rest };
	if (!num(th, 1, 2, &hour) || !num(tmin, 1, 2, &minute))
		goto invalid;
	if (c2 && !num((struct tok){ c2 + 1, tm.len - (size_t)(c2 + 1 - tm.s) },
	               1, 2, &second))
		goto invalid;
	if (second == 60)
		second = 59;	/* a leap second; POSIX time has none */
	if (k + 4 < nt && !zone_offset(t[k + 4], &zone))
		goto invalid;

	tam_datetime_t dt = {
		.year = year, .month = month + 1, .day = day, .hour = hour,
		.minute = minute, .second = second, .nsec = 0, .offset_sec = zone,
	};
	tam_instant_t inst;
	if (!tam_datetime_valid(dt) || tam_datetime_to_instant(dt, &inst) < 0)
		goto invalid;
	*out = inst;
	*offset = zone;
	return 0;

invalid:
	errno = EINVAL;
	return -1;
}

/* ---- The whole header --------------------------------------------- */

/* Unfold field `name` into h->work. Its length, or -1 when absent or
 * refused (the refusal is noted under `bad`). */
static long field(const struct clif_raw *raw, const char *name,
                  struct clif_header *h, unsigned bad)
{
	if (clif_raw_field(raw, name, h->work, sizeof h->work) < 0) {
		if (errno != ENOENT)
			h->problems |= bad;
		return -1;
	}
	return (long)strlen(h->work);
}

void clif_header_parse(const struct clif_raw *raw, struct clif_header *h)
{
	unsigned tflags = 0;
	size_t dropped;
	long len;

	h->subject[0] = '\0';
	h->has_from = false;
	h->from = (struct clif_addr){ { 0 }, { 0 } };
	h->to.count = h->to.dropped = 0;
	h->cc.count = h->cc.dropped = 0;
	h->has_date = false;
	h->date = (tam_instant_t){ 0, 0 };
	h->date_offset = 0;
	h->message_id[0] = '\0';
	h->in_reply_to[0] = '\0';
	h->references[0] = '\0';
	h->ref_count = 0;
	h->problems = 0;

	if ((len = field(raw, "Subject", h, CLIF_HDR_BAD_SUBJECT)) >= 0) {
		clif_text_decode(h->work, (size_t)len, h->subject,
		                 sizeof h->subject, &tflags);
		h->problems |= text_problems(tflags);
	}
	if ((len = field(raw, "From", h, CLIF_HDR_BAD_FROM)) >= 0) {
		size_t count;
		h->problems |= parse_list(h->work, (size_t)len, &h->from, 1,
		                          &count, &dropped, CLIF_HDR_BAD_FROM);
		h->has_from = count > 0;
	}
	if ((len = field(raw, "To", h, CLIF_HDR_BAD_TO)) >= 0)
		h->problems |= clif_addr_parse(h->work, (size_t)len, &h->to,
		                               CLIF_HDR_BAD_TO);
	if ((len = field(raw, "Cc", h, CLIF_HDR_BAD_CC)) >= 0)
		h->problems |= clif_addr_parse(h->work, (size_t)len, &h->cc,
		                               CLIF_HDR_BAD_CC);
	if ((len = field(raw, "Date", h, CLIF_HDR_BAD_DATE)) >= 0) {
		if (clif_date_parse(h->work, (size_t)len, &h->date,
		                    &h->date_offset) == 0)
			h->has_date = true;
		else
			h->problems |= CLIF_HDR_BAD_DATE;
	}
	if ((len = field(raw, "Message-ID", h, CLIF_HDR_BAD_MESSAGE_ID)) >= 0 &&
	    !parse_message_id(h->work, (size_t)len, h->message_id))
		h->problems |= CLIF_HDR_BAD_MESSAGE_ID;
	if ((len = field(raw, "In-Reply-To", h, CLIF_HDR_BAD_IN_REPLY_TO)) >= 0) {
		size_t pos = 0;
		int rc;
		while ((rc = next_id(h->work, (size_t)len, &pos, h->in_reply_to,
		                     sizeof h->in_reply_to)) < 0)
			h->problems |= CLIF_HDR_BAD_IN_REPLY_TO;
		if (rc == 0) {
			h->in_reply_to[0] = '\0';
			h->problems |= CLIF_HDR_BAD_IN_REPLY_TO;
		}
	}
	if ((len = field(raw, "References", h, CLIF_HDR_BAD_REFERENCES)) >= 0)
		h->problems |= parse_references(h->work, (size_t)len, h);
}
