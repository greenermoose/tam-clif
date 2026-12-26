/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "imap.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

/* ---- FETCH and SEARCH ---- */

static size_t header_size(const char *text, size_t len)
{
	for (size_t i = 0; i + 1 < len; i++) {
		if (i == 0 && memcmp(text, "\r\n", 2) == 0)
			return 2;
		if (i + 3 < len && memcmp(text + i, "\r\n\r\n", 4) == 0)
			return i + 4;
	}
	return len;
}

/* The header fields named in `names` ("A B"), each with its folded lines. */
static tam_str_t header_fields(const char *text, size_t len, const char *names)
{
	tam_str_t out = str_ok(tam_str_new(""));
	bool keep = false;
	for (size_t i = 0; i < len;) {
		const char *nl = memchr(text + i, '\n', len - i);
		size_t n = nl ? (size_t)(nl - (text + i)) + 1 : len - i;
		if (text[i] != ' ' && text[i] != '\t') {
			const char *colon = memchr(text + i, ':', n);
			size_t have = colon ? (size_t)(colon - (text + i)) : 0;
			keep = false;
			for (const char *p = names; have > 0 && *p != '\0';) {
				size_t w = strcspn(p, " ");
				if (w == have &&
				    strncasecmp(p, text + i, w) == 0)
					keep = true;
				p += w + (p[w] == ' ');
			}
		}
		if (keep)
			out = str_add(out, text + i, n);
		i += n;
	}
	return str_add(out, "\r\n", 2);
}

/* "[...]" and an optional "<from.count>" after BODY or BODY.PEEK. With no
 * message it only checks the grammar. */
static bool fetch_section(struct conn *c, struct cursor *a, const char *text,
                          size_t len)
{
	const char *label = a->p;
	char word[32] = "";
	tam_str_t names = NULL, made = NULL;
	if (!take(a, '['))
		return false;
	if (a->p < a->end && *a->p != ']' &&
	    !take_word(a, word, sizeof word))
		return false;
	bool fields = strcmp(word, "HEADER.FIELDS") == 0;
	if (fields && (!take(a, ' ') || !take(a, '(') ||
	               !take_until(a, ")", &names) || !take(a, ')'))) {
		tam_str_free(names);
		return false;
	}
	if (!take(a, ']') || (word[0] != '\0' && !fields &&
	    strcmp(word, "HEADER") != 0 && strcmp(word, "TEXT") != 0)) {
		tam_str_free(names);
		return false;
	}
	size_t label_len = (size_t)(a->p - label);
	uint64_t from = 0, count = UINT64_MAX;
	bool partial = take(a, '<');
	if (partial) {
		size_t n = 0, m = 0;
		while (a->p + n < a->end && a->p[n] >= '0' && a->p[n] <= '9')
			n++;
		if (a->p + n < a->end && a->p[n] == '.')
			while (a->p + n + 1 + m < a->end &&
			       a->p[n + 1 + m] >= '0' && a->p[n + 1 + m] <= '9')
				m++;
		if (tam_parse_u64(a->p, n, 10, 0, &from) != 0 || m == 0 ||
		    tam_parse_u64(a->p + n + 1, m, 10, 0, &count) != 0) {
			tam_str_free(names);
			return false;
		}
		a->p += n + 1 + m;
		if (!take(a, '>')) {
			tam_str_free(names);
			return false;
		}
	}
	if (text != NULL) {
		size_t head = header_size(text, len);
		if (fields) {
			made = header_fields(text, head, names);
			text = made;
			len = tam_str_len(made);
		} else if (strcmp(word, "HEADER") == 0) {
			len = head;
		} else if (strcmp(word, "TEXT") == 0) {
			text += head;
			len -= head;
		}
		if (from > len)
			from = len;
		if (count > len - from)
			count = len - from;
		conn_say(c, "BODY");
		conn_say_bytes(c, label, label_len);
		if (partial)
			conn_say(c, "<%zu>", (size_t)from);
		conn_say(c, " {%zu}\r\n", (size_t)count);
		conn_say_bytes(c, text + from, (size_t)count);
	}
	tam_str_free(names);
	tam_str_free(made);
	return true;
}

/* Answer one message's items, or with no message check their grammar. */
static bool fetch_items(struct session *s, struct cursor a, size_t i,
                        bool check)
{
	struct conn *c = s->c;
	struct msg *m = check ? NULL : &s->box.msgs[i];
	tam_str_t text = NULL;
	time_t date = 0;
	bool list_form = take(&a, '('), ok = true, seen = false;
	if (m != NULL) {
		text = msg_read(c->store, s->box.name, m->uid, &date);
		if (text == NULL)
			return true;       /* gone; the next NOOP says so */
		conn_say(c, "* %zu FETCH (UID %u", i + 1, m->uid);
	}
	do {
		char word[32], when[64];
		struct tm tm;
		if (!take_word(&a, word, sizeof word)) {
			ok = false;
			break;
		}
		if (strcmp(word, "UID") == 0)
			continue;
		if (m != NULL)
			conn_say_bytes(c, " ", 1);
		if (strcmp(word, "FLAGS") == 0) {
			if (m != NULL)
				say_flags(c, m->flags);
		} else if (strcmp(word, "INTERNALDATE") == 0) {
			strftime(when, sizeof when, "%d-%b-%Y %H:%M:%S +0000",
			         gmtime_r(&date, &tm));
			if (m != NULL)
				conn_say(c, "INTERNALDATE \"%s\"", when);
		} else if (strcmp(word, "RFC822.SIZE") == 0) {
			if (m != NULL)
				conn_say(c, "RFC822.SIZE %zu",
				         tam_str_len(text));
		} else if (strcmp(word, "BODY") == 0 ||
		           strcmp(word, "BODY.PEEK") == 0) {
			seen = seen || word[4] == '\0';
			ok = fetch_section(c, &a, text, tam_str_len(text));
		} else {
			ok = false;
		}
	} while (ok && list_form && take(&a, ' '));
	ok = ok && (!list_form || take(&a, ')')) && a.p == a.end;
	if (m != NULL) {
		if (seen && !s->read_only && !(m->flags & MSG_SEEN)) {
			m->flags |= MSG_SEEN;
			msg_flags(c->store, s->box.name, m->uid, m->flags);
			conn_say_bytes(c, " ", 1);
			say_flags(c, m->flags);
		}
		conn_say(c, ")\r\n");
	}
	tam_str_free(text);
	return ok;
}

void do_fetch(struct session *s, struct cursor *a, bool uid)
{
	tam_str_t set;
	if (!take_set(s, a, &set))
		return;
	if (!take(a, ' ') || !fetch_items(s, *a, 0, true)) {
		bad(s);
	} else {
		for (size_t i = 0; i < s->box.count; i++)
			if (in_set(&s->box, set, i, uid))
				fetch_items(s, *a, i, false);
		finish(s, "OK", "done");
	}
	tam_str_free(set);
}

static bool header_has(struct session *s, uint32_t uid, const char *name,
                       const char *value)
{
	time_t date;
	tam_str_t text = msg_read(s->c->store, s->box.name, uid, &date);
	if (text == NULL)
		return false;
	tam_str_t found = header_fields(text, header_size(text,
	                                tam_str_len(text)), name);
	bool has = false;
	size_t n = strlen(value);
	for (const char *p = found; !has && strlen(p) > 2; p++)
		has = strncasecmp(p, value, n) == 0;
	tam_str_free(text);
	tam_str_free(found);
	return has;
}

/* Every key must hold. With no message it only checks the grammar. */
static bool search_match(struct session *s, struct cursor a, size_t i,
                         bool check, bool *match)
{
	static const struct { const char *word; unsigned flag; bool set; }
	keys[] = {
		{ "ALL", 0, false },
		{ "SEEN", MSG_SEEN, true }, { "UNSEEN", MSG_SEEN, false },
		{ "ANSWERED", MSG_ANSWERED, true },
		{ "UNANSWERED", MSG_ANSWERED, false },
		{ "FLAGGED", MSG_FLAGGED, true },
		{ "UNFLAGGED", MSG_FLAGGED, false },
		{ "DELETED", MSG_DELETED, true },
		{ "UNDELETED", MSG_DELETED, false },
	};
	const struct msg *m = check ? NULL : &s->box.msgs[i];
	*match = true;
	do {
		tam_str_t word = NULL, value = NULL;
		bool ok = take_until(&a, " ", &word), hit = false;
		if (ok && strcasecmp(word, "HEADER") == 0) {
			tam_str_t name = take(&a, ' ') ? take_string(&a) : NULL;
			value = name && take(&a, ' ') ? take_string(&a) : NULL;
			ok = value != NULL;
			hit = ok && m && header_has(s, m->uid, name, value);
			tam_str_free(name);
		} else if (ok && strcasecmp(word, "UID") == 0) {
			ok = take(&a, ' ') && take_until(&a, " ", &value) &&
			     set_valid(value);
			hit = ok && m && in_set(&s->box, value, i, true);
		} else if (ok && set_valid(word)) {
			hit = m && in_set(&s->box, word, i, false);
		} else if (ok) {
			size_t k = 0, n = sizeof keys / sizeof *keys;
			while (k < n && strcasecmp(word, keys[k].word) != 0)
				k++;
			ok = k < n;
			hit = ok && m && (keys[k].flag == 0 ||
			      !!(m->flags & keys[k].flag) == keys[k].set);
		}
		tam_str_free(word);
		tam_str_free(value);
		if (!ok)
			return false;
		*match = *match && hit;
	} while (take(&a, ' '));
	return a.p == a.end;
}

void do_search(struct session *s, struct cursor *a, bool uid)
{
	bool match;
	if (!search_match(s, *a, 0, true, &match)) {
		bad(s);
		return;
	}
	conn_say(s->c, "* SEARCH");
	for (size_t i = 0; i < s->box.count; i++) {
		search_match(s, *a, i, false, &match);
		if (match)
			conn_say(s->c, " %u", uid ? s->box.msgs[i].uid
			                          : (uint32_t)(i + 1));
	}
	conn_say(s->c, "\r\n");
	finish(s, "OK", "done");
}
