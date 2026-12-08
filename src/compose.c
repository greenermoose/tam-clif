/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: in-memory compose buffers and templates (0.5.0).
 *
 * Pure data module: no terminal, filesystem, or network calls. The raw
 * source message stays the authority; generated strings are bounded,
 * heap-allocated, and refuse CR, LF, and NUL in header values.
 */
#include "compose.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "header.h"
#include "mime.h"

#define COMPOSE_TRUNC_MARK "\n[... quoted body truncated ...]\n"

void clif_compose_init(struct clif_compose *c)
{
	if (c)
		memset(c, 0, sizeof *c);
}

void clif_compose_free(struct clif_compose *c)
{
	if (!c)
		return;
	free(c->from);
	free(c->to);
	free(c->cc);
	free(c->subject);
	free(c->in_reply_to);
	free(c->references);
	free(c->date);
	free(c->body);
	for (size_t i = 0; i < c->attach_count; i++)
		free(c->attachments[i]);
	memset(c, 0, sizeof *c);
}

int clif_compose_attach(struct clif_compose *c, const char *path)
{
	char reason[64];
	char *copy;

	if (!c || clif_attach_path_ok(path, reason, sizeof reason) < 0) {
		errno = EINVAL;
		return -1;
	}
	if (c->attach_count >= CLIF_ATTACH_MAX) {
		errno = E2BIG;
		return -1;
	}
	copy = strdup(path);
	if (!copy) {
		errno = ENOMEM;
		return -1;
	}
	c->attachments[c->attach_count++] = copy;
	c->dirty = true;
	return 0;
}

int clif_compose_detach(struct clif_compose *c, char *out, size_t outlen)
{
	char *path;
	const char *base;

	if (!c || c->attach_count == 0)
		return 0;
	path = c->attachments[--c->attach_count];
	if (out && outlen) {
		base = strrchr(path, '/');
		base = base ? base + 1 : path;
		snprintf(out, outlen, "%s", base);
	}
	free(path);
	c->attachments[c->attach_count] = NULL;
	c->dirty = true;
	return 1;
}

bool clif_compose_header_ok(const char *s)
{
	if (!s)
		return false;
	for (const unsigned char *p = (const unsigned char *)s; *p; p++)
		if (*p == '\r' || *p == '\n')
			return false;
	return true;
}

int clif_compose_date(time_t now, char out[32])
{
	static const char *days[] = {
		"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"
	};
	static const char *months[] = {
		"Jan", "Feb", "Mar", "Apr", "May", "Jun",
		"Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
	};
	struct tm tm;

	if (!out) {
		errno = EINVAL;
		return -1;
	}
	if (now == 0)
		now = time(NULL);
	if (now == (time_t)-1 || !gmtime_r(&now, &tm)) {
		errno = EINVAL;
		return -1;
	}
	if (tm.tm_wday < 0 || tm.tm_wday > 6 || tm.tm_mon < 0 ||
	    tm.tm_mon > 11) {
		errno = EINVAL;
		return -1;
	}
	long year = (long)tm.tm_year + 1900L;
	if (year < 0 || year > 9999) {
		errno = EINVAL;
		return -1;
	}
	snprintf(out, 32, "%s, %02d %s %04ld %02d:%02d:%02d +0000",
	         days[tm.tm_wday], tm.tm_mday, months[tm.tm_mon], year,
	         tm.tm_hour, tm.tm_min, tm.tm_sec);
	return 0;
}

/* ---- addresses ---- */

/* True when the address matches self (case-insensitive on the addr
 * part; self may be a bare address or a display-name form). */
static bool is_self(const char *self, const char *addr)
{
	char bare[CLIF_ADDR_MAX];
	size_t n;

	if (!self || !*self || !addr || !*addr)
		return false;
	const char *open = strchr(self, '<');
	if (open) {
		const char *close = strchr(open + 1, '>');
		if (!close || close == open + 1)
			return false;
		n = (size_t)(close - open - 1);
		if (n >= sizeof bare)
			return false;
		memcpy(bare, open + 1, n);
		bare[n] = '\0';
		self = bare;
	}
	for (; *self && *addr; self++, addr++)
		if (tolower((unsigned char)*self) !=
		    tolower((unsigned char)*addr))
			return false;
	return *self == '\0' && *addr == '\0';
}

/* Render one address into a heap string. */
static int format_addr(const struct clif_addr *a, char **out)
{
	bool bare = true;

	for (const char *p = a->name; *p; p++) {
		unsigned char c = (unsigned char)*p;
		if (isalnum(c) || c == ' ' || strchr("!#$%&'*+-/=?^_`{|}~",
		                                    c))
			continue;
		bare = false;
		break;
	}
	if (a->name[0] == ' ' ||
	    (a->name[0] != '\0' &&
	     a->name[strlen(a->name) - 1] == ' '))
		bare = false;
	if (a->name[0] == '\0')
		*out = strdup(a->addr);
	else if (bare) {
		size_t len = strlen(a->name) + strlen(a->addr) + 4;
		char *s = malloc(len);

		if (!s)
			return -1;
		snprintf(s, len, "%s <%s>", a->name, a->addr);
		*out = s;
	}
	else {
		size_t extra = 0;
		for (const char *p = a->name; *p; p++)
			if (*p == '"' || *p == '\\')
				extra++;
		size_t len = strlen(a->name) + extra + strlen(a->addr) + 6;
		char *s = malloc(len);
		if (!s)
			return -1;
		char *w = s;
		*w++ = '"';
		for (const char *p = a->name; *p; p++) {
			if (*p == '"' || *p == '\\')
				*w++ = '\\';
			*w++ = *p;
		}
		*w++ = '"';
		*w++ = ' ';
		*w++ = '<';
		memcpy(w, a->addr, strlen(a->addr));
		w += strlen(a->addr);
		*w++ = '>';
		*w = '\0';
		*out = s;
	}
	return *out ? 0 : -1;
}

/* Join a list as "a, b", skipping self and skip2 (a formatted
 * "Name <addr>" target is matched on its addr part). */
static int join_list(const struct clif_addr_list *list, const char *self,
                     const char *skip2, char **out)
{
	char *joined = strdup("");
	size_t len = 0;

	if (!joined)
		return -1;
	for (size_t i = 0; i < list->count; i++) {
		char *one = NULL;

		if (is_self(self, list->items[i].addr) ||
		    is_self(skip2, list->items[i].addr))
			continue;
		if (format_addr(&list->items[i], &one) < 0)
			goto fail;
		size_t olen = strlen(one);
		char *grown = realloc(joined, len + olen + (len ? 2 : 1));
		if (!grown) {
			free(one);
			goto fail;
		}
		joined = grown;
		if (len) {
			joined[len++] = ',';
			joined[len++] = ' ';
		}
		memcpy(joined + len, one, olen + 1);
		len += olen;
		free(one);
	}
	*out = joined;
	return 0;
fail:
	free(joined);
	return -1;
}

/* ---- subjects, threading, quoting ---- */

/* True when subject already carries the prefix ("re:" or "fw:"/"fwd:"). */
static bool has_prefix(const char *subject, const char *kind)
{
	size_t klen = strlen(kind);

	if (strncasecmp(subject, kind, klen) != 0)
		return false;
	char c = subject[klen];
	return c == ':' || c == '\0' || c == ' ' || c == '\t';
}

static int prefix_subject(const char *subject, const char *kind, char **out)
{
	if (has_prefix(subject, kind) ||
	    (strcmp(kind, "Fwd") == 0 && has_prefix(subject, "Fw")))
		return (*out = strdup(subject)) ? 0 : -1;
	size_t len = strlen(kind) + 2 + strlen(subject) + 1;
	char *s = malloc(len);
	if (!s)
		return -1;
	snprintf(s, len, "%s: %s", kind, subject);
	*out = s;
	return 0;
}

/* Build the reply References: source references plus the source
 * Message-ID, keeping the root and the newest that fit. */
static int build_references(const struct clif_header *h, char **out)
{
	const char **ids;
	size_t count = 0;
	const char *p = h->references;
	int rc = -1;

	if (h->ref_count == 0 && !h->message_id[0]) {
		*out = strdup("");
		return *out ? 0 : -1;
	}
	ids = malloc((h->ref_count + 1) * sizeof *ids);
	if (!ids) {
		errno = ENOMEM;
		return -1;
	}

	for (size_t i = 0; i < h->ref_count; i++) {
		ids[count++] = p;
		p += strlen(p) + 1;
	}
	if (h->message_id[0])
		ids[count++] = h->message_id;
	size_t total = 0;
	for (size_t i = 0; i < count; i++)
		total += strlen(ids[i]) + 1;
	if (total <= CLIF_REFS_MAX + 1) {
		char *s = malloc(total);
		char *w;

		if (!s)
			goto fail;
		w = s;
		for (size_t i = 0; i < count; i++) {
			size_t n = strlen(ids[i]);
			memcpy(w, ids[i], n);
			w += n;
			*w++ = i + 1 < count ? ' ' : '\0';
		}
		*out = s;
		rc = 0;
		goto done;
	}
	/* Over budget: the root plus as many of the newest as fit. */
	{
		char *s = malloc(CLIF_REFS_MAX + 1);
		size_t used = strlen(ids[0]);
		size_t start = count;
		char *w;
		size_t n0;

		if (!s)
			goto fail;
		for (size_t i = count; i-- > 1;) {
			size_t n = strlen(ids[i]) + 1; /* space plus id */
			if (used + n > CLIF_REFS_MAX)
				break;
			used += n;
			start = i;
		}
		w = s;
		n0 = strlen(ids[0]);
		memcpy(w, ids[0], n0);
		w += n0;
		for (size_t i = start; i < count; i++) {
			*w++ = ' ';
			size_t n = strlen(ids[i]);
			memcpy(w, ids[i], n);
			w += n;
		}
		*w = '\0';
		*out = s;
		rc = 0;
	}
done:
	free(ids);
	return rc;
fail:
	free(ids);
	errno = ENOMEM;
	return -1;
}

/* First quotable part: depth-first, text/plain, not an attachment.
 * Decoded bytes win; 7bit/8bit/binary parts quote from the raw span.
 * Anything else (encoded but undecodable) falls back to the raw body. */
static const struct clif_mime_part *quotable(
	const struct clif_mime_part *part)
{
	if (!part)
		return NULL;
	if (strcasecmp(part->type, "text") == 0 &&
	    strcasecmp(part->subtype, "plain") == 0 &&
	    !part->disp_attachment &&
	    ((part->decoded && part->decoded_len > 0) ||
	     part->encoding == CLIF_MIME_ENC_7BIT ||
	     part->encoding == CLIF_MIME_ENC_8BIT ||
	     part->encoding == CLIF_MIME_ENC_BINARY))
		return part;
	for (size_t i = 0; i < part->child_count; i++) {
		const struct clif_mime_part *found =
			quotable(&part->children[i]);
		if (found)
			return found;
	}
	return NULL;
}

/* Append bytes to a growing buffer under the quote cap. */
static int quote_append(char **buf, size_t *len, const char *chunk, size_t n,
                        bool *truncated)
{
	if (*truncated)
		return 0;
	if (*len + n > CLIF_COMPOSE_QUOTE_MAX) {
		size_t mark = strlen(COMPOSE_TRUNC_MARK);
		while (*len + mark > CLIF_COMPOSE_QUOTE_MAX && *len > 0) {
			char *nl = memchr(*buf, '\n', *len);
			size_t drop = nl ? (size_t)(nl - *buf) + 1 : *len;
			memmove(*buf, *buf + drop, *len - drop);
			*len -= drop;
		}
		char *grown = realloc(*buf, *len + mark + 1);
		if (!grown)
			return -1;
		*buf = grown;
		memcpy(*buf + *len, COMPOSE_TRUNC_MARK, mark + 1);
		*len += mark;
		*truncated = true;
		return 0;
	}
	char *grown = realloc(*buf, *len + n + 1);
	if (!grown)
		return -1;
	*buf = grown;
	memcpy(*buf + *len, chunk, n);
	*len += n;
	(*buf)[*len] = '\0';
	return 0;
}

/* Quote body bytes: sanitize controls (NUL and C0 except LF/TAB, plus
 * DEL become '?'; UTF-8 multibyte bytes pass through untouched) and
 * prepend the prefix to every line. */
static int quote_bytes(const unsigned char *bytes, size_t n,
                       const char *prefix, char **out)
{
	char *buf = strdup("");
	size_t len = 0;
	bool truncated = false;
	size_t plen = strlen(prefix);
	const unsigned char *line = bytes;
	size_t i = 0;

	if (!buf)
		return -1;
	if (n == 0) {
		*out = buf;
		return 0;
	}
	for (i = 0; i <= n; i++) {
		if (i < n && bytes[i] != '\n')
			continue;
		size_t llen = &bytes[i] - line;
		while (llen > 0 && line[llen - 1] == '\r')
			llen--;
		if (i == n && llen == 0)
			break;
		if (quote_append(&buf, &len, prefix, plen,
		                 &truncated) < 0)
			goto fail;
		for (size_t k = 0; k < llen; k++) {
			unsigned char c = line[k];
			char q = (char)c;
			if (c == '\0' || (c < 0x20 && c != '\t') ||
			    c == 0x7f)
				q = '?';
			if (quote_append(&buf, &len, &q, 1,
			                 &truncated) < 0)
				goto fail;
		}
		if (i < n && quote_append(&buf, &len, "\n", 1,
		                          &truncated) < 0)
			goto fail;
		line = &bytes[i + 1];
	}
	/* Every quoted line ends with a newline, so MIME part spans
	 * (which drop the framing newline) quote like raw bodies. */
	if (len > 0 && buf[len - 1] != '\n' &&
	    quote_append(&buf, &len, "\n", 1, &truncated) < 0)
		goto fail;
	*out = buf;
	return 0;
fail:
	free(buf);
	return -1;
}

static int quote_raw(const struct clif_raw *raw, const char *prefix,
                     char **out)
{
	struct clif_mime mime;
	const struct clif_mime_part *part;
	const unsigned char *bytes;
	size_t n;
	int rc;

	if (!raw || !raw->bytes || !prefix || !out) {
		errno = EINVAL;
		return -1;
	}
	for (const char *p = prefix; *p; p++)
		if (*p == '\r' || *p == '\n' || *p == '\0') {
			errno = EINVAL;
			return -1;
		}
	clif_mime_parse(raw, &mime);
	part = quotable(&mime.root);
	if (part && part->decoded && part->decoded_len > 0) {
		bytes = part->decoded;
		n = part->decoded_len;
	} else if (part) {
		bytes = (const unsigned char *)part->raw;
		n = part->raw_len;
	} else if (raw->body_offset > 0 && raw->total > raw->body_offset) {
		bytes = (const unsigned char *)raw->bytes +
			raw->body_offset;
		n = raw->total - raw->body_offset;
	} else {
		bytes = NULL;
		n = 0;
	}
	rc = quote_bytes(bytes ? bytes : (const unsigned char *)"",
	                 n, prefix, out);
	clif_mime_free(&mime);
	if (rc < 0)
		errno = ENOMEM;
	return rc;
}

/* ---- constructors ---- */

static int start_buffer(struct clif_compose *out,
                        enum clif_compose_kind kind, const char *from,
                        time_t now)
{
	char date[32];

	if (!out) {
		errno = EINVAL;
		return -1;
	}
	clif_compose_free(out);
	if (!from)
		from = "";
	if (!clif_compose_header_ok(from)) {
		errno = EINVAL;
		return -1;
	}
	if (clif_compose_date(now, date) < 0)
		return -1;
	out->kind = kind;
	out->from = strdup(from);
	out->to = strdup("");
	out->cc = strdup("");
	out->subject = strdup("");
	out->in_reply_to = strdup("");
	out->references = strdup("");
	out->date = strdup(date);
	out->body = strdup("");
	if (!out->from || !out->to || !out->cc || !out->subject ||
	    !out->in_reply_to || !out->references || !out->date ||
	    !out->body) {
		clif_compose_free(out);
		errno = ENOMEM;
		return -1;
	}
	out->dirty = true;
	return 0;
}

int clif_compose_new(struct clif_compose *out, const char *from, time_t now)
{
	return start_buffer(out, CLIF_COMPOSE_NEW, from, now);
}

/* Reply target: Reply-To when the source carries one, else From. */
static int reply_target(const struct clif_raw *raw,
                        const struct clif_header *h, char **out)
{
	char field[CLIF_UNFOLDED_MAX + 1];

	if (clif_raw_field(raw, "Reply-To", field, sizeof field) == 0) {
		struct clif_addr_list list = { 0 };
		unsigned problems = clif_addr_parse(field, strlen(field),
		                                    &list, 0);
		(void)problems;
		if (list.count > 0)
			return format_addr(&list.items[0], out);
	}
	return format_addr(&h->from, out);
}

int clif_compose_reply(struct clif_compose *out, const struct clif_raw *raw,
                       const char *from, bool reply_all, time_t now,
                       const char *quote_prefix)
{
	struct clif_header *h = NULL;
	char *target = NULL;
	char *quoted = NULL;
	char *subject = NULL;
	char *refs = NULL;
	const char *prefix;
	int rc = -1;

	if (!out || !raw || !raw->bytes) {
		errno = EINVAL;
		return -1;
	}
	prefix = quote_prefix ? quote_prefix : "> ";
	if (!from)
		from = "";
	h = malloc(sizeof *h);
	if (!h) {
		errno = ENOMEM;
		return -1;
	}
	clif_header_parse(raw, h);
	if (start_buffer(out,
	                 reply_all ? CLIF_COMPOSE_REPLY_ALL :
	                 CLIF_COMPOSE_REPLY,
	                 from, now) < 0)
		goto done;
	if (reply_target(raw, h, &target) < 0 || !target) {
		free(target);
		target = NULL;
		errno = ENOMEM;
		goto done;
	}
	if (reply_all) {
		char *rest = NULL;
		char *cc = NULL;
		char *both = NULL;
		size_t tlen, rlen;

		if (join_list(&h->to, from, target, &rest) < 0 ||
		    join_list(&h->cc, from, target, &cc) < 0) {
			free(rest);
			free(cc);
			errno = ENOMEM;
			goto done;
		}
		/* The reply target leads the To line. */
		tlen = strlen(target);
		rlen = strlen(rest);
		if (tlen && rlen) {
			both = malloc(tlen + rlen + 3);
			if (both)
				snprintf(both, tlen + rlen + 3, "%s, %s",
				         target, rest);
		} else if (tlen) {
			both = strdup(target);
		} else {
			both = rest;
			rest = NULL;
		}
		free(rest);
		if (!both) {
			free(cc);
			errno = ENOMEM;
			goto done;
		}
		free(target);
		target = both;
		free(out->cc);
		out->cc = cc;
	}
	free(out->to);
	out->to = target;
	target = NULL;
	if (prefix_subject(h->subject, "Re", &subject) < 0) {
		errno = ENOMEM;
		goto done;
	}
	free(out->subject);
	out->subject = subject;
	subject = NULL;
	free(out->in_reply_to);
	out->in_reply_to = strdup(h->message_id);
	if (!out->in_reply_to) {
		errno = ENOMEM;
		goto done;
	}
	if (build_references(h, &refs) < 0) {
		errno = ENOMEM;
		goto done;
	}
	free(out->references);
	out->references = refs;
	refs = NULL;
	if (quote_raw(raw, prefix, &quoted) < 0)
		goto done;
	free(out->body);
	out->body = quoted;
	quoted = NULL;
	if (!clif_compose_header_ok(out->to) ||
	    !clif_compose_header_ok(out->cc) ||
	    !clif_compose_header_ok(out->subject)) {
		errno = EINVAL;
		goto done;
	}
	rc = 0;
done:
	free(target);
	free(quoted);
	free(subject);
	free(refs);
	free(h);
	if (rc < 0)
		clif_compose_free(out);
	return rc;
}

int clif_compose_forward(struct clif_compose *out,
                         const struct clif_raw *raw, const char *from,
                         time_t now, const char *quote_prefix)
{
	struct clif_header *h = NULL;
	char *quoted = NULL;
	char *subject = NULL;
	const char *prefix;
	int rc = -1;

	if (!out || !raw || !raw->bytes) {
		errno = EINVAL;
		return -1;
	}
	prefix = quote_prefix ? quote_prefix : "> ";
	if (!from)
		from = "";
	h = malloc(sizeof *h);
	if (!h) {
		errno = ENOMEM;
		return -1;
	}
	clif_header_parse(raw, h);
	if (start_buffer(out, CLIF_COMPOSE_FORWARD, from, now) < 0)
		goto done;
	if (prefix_subject(h->subject, "Fwd", &subject) < 0) {
		errno = ENOMEM;
		goto done;
	}
	free(out->subject);
	out->subject = subject;
	subject = NULL;
	if (quote_raw(raw, prefix, &quoted) < 0)
		goto done;
	free(out->body);
	out->body = quoted;
	quoted = NULL;
	if (!clif_compose_header_ok(out->subject)) {
		errno = EINVAL;
		goto done;
	}
	rc = 0;
done:
	free(quoted);
	free(subject);
	free(h);
	if (rc < 0)
		clif_compose_free(out);
	return rc;
}

/* ---- templates ---- */

int clif_compose_expand(const char *tmpl, const char *from, const char *date,
                        const char *subject, const char *quoted_body,
                        char **out)
{
	const char *names[] = { "From", "Date", "Subject", "Body" };
	const char *values[4];
	char *buf;
	size_t len = 0;

	if (!tmpl || !out) {
		errno = EINVAL;
		return -1;
	}
	values[0] = from ? from : "";
	values[1] = date ? date : "";
	values[2] = subject ? subject : "";
	values[3] = quoted_body ? quoted_body : "";
	buf = strdup("");
	if (!buf) {
		errno = ENOMEM;
		return -1;
	}
	while (*tmpl) {
		const char *open = strstr(tmpl, "{{");
		const char *chunk = NULL;
		size_t chunk_len = 0;
		const char *value = NULL;

		if (!open) {
			chunk = tmpl;
			chunk_len = strlen(tmpl);
			tmpl += chunk_len;
		} else {
			const char *close = strstr(open + 2, "}}");
			if (!close) {
				chunk = tmpl;
				chunk_len = strlen(tmpl);
				tmpl += chunk_len;
			} else {
				size_t inner = (size_t)(close - open - 2);
				value = NULL;
				for (size_t i = 0; i < 4; i++) {
					if (inner == strlen(names[i]) &&
					    memcmp(open + 2, names[i],
					           inner) == 0) {
						value = values[i];
						break;
					}
				}
				if (value) {
					chunk_len = (size_t)(open - tmpl);
					if (chunk_len > 0) {
						size_t need = len +
							chunk_len + 1;
						char *grown;
						if (need >
						    CLIF_COMPOSE_EXPAND_MAX +
						    1) {
							free(buf);
							errno = E2BIG;
							return -1;
						}
						grown = realloc(buf, need);
						if (!grown) {
							free(buf);
							errno = ENOMEM;
							return -1;
						}
						buf = grown;
						memcpy(buf + len, tmpl,
						       chunk_len);
						len += chunk_len;
						buf[len] = '\0';
					}
					chunk = value;
					chunk_len = strlen(value);
					tmpl = close + 2;
				} else {
					chunk = tmpl;
					chunk_len = (size_t)(close + 2 -
					                     tmpl);
					tmpl = close + 2;
				}
			}
		}
		if (chunk_len > 0) {
			size_t need = len + chunk_len + 1;
			char *grown;
			if (need > CLIF_COMPOSE_EXPAND_MAX + 1) {
				free(buf);
				errno = E2BIG;
				return -1;
			}
			grown = realloc(buf, need);
			if (!grown) {
				free(buf);
				errno = ENOMEM;
				return -1;
			}
			buf = grown;
			memcpy(buf + len, chunk, chunk_len);
			len += chunk_len;
			buf[len] = '\0';
		}
	}
	*out = buf;
	return 0;
}
