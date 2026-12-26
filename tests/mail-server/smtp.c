/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "server.h"

#include <stdio.h>
#include <string.h>
#include <strings.h>

struct session {
	struct conn *c;
	bool         authed, has_from;
	unsigned     rcpts;
	tam_str_t    envelope;             /* "from A\nto B\nto C\n" */
};

static void answer(struct session *s, int code, const char *text)
{
	char note[8];
	conn_say(s->c, "%d %s\r\n", code, text);
	snprintf(note, sizeof note, "%d", code);
	conn_log(s->c, "reply", note, strlen(note));
}

static void reset(struct session *s)
{
	tam_str_clear(s->envelope);
	s->has_from = false;
	s->rcpts = 0;
}

/* A line without its end. False at the end of the connection. */
static bool read_line(struct session *s, tam_str_t *line)
{
	*line = str_ok(tam_str_new(""));
	int rc = conn_line(s->c, line, MAX_LINE);
	if (rc < 0)
		conn_say(s->c, "500 line too long\r\n");
	*line = str_ok(tam_str_trim(*line, "\r\n"));
	return rc > 0;
}

/* After "FROM:" or "TO:": "<address>", then parameters that are ignored. */
static bool take_address(const char *rest, const char *word, tam_str_t *out)
{
	size_t n = strlen(word);
	if (strncasecmp(rest, word, n) != 0)
		return false;
	rest += n + strspn(rest + n, " ");
	const char *end = strchr(rest, '>');
	if (rest[0] != '<' || end == NULL || end - rest > 320 ||
	    has_control(rest, (size_t)(end - rest)))
		return false;
	*out = str_ok(tam_str_new_len(rest + 1, (size_t)(end - rest - 1)));
	return true;
}

static void do_auth(struct session *s, const char *rest, bool *more)
{
	size_t n = strcspn(rest, " ");
	const char *first = rest[n] == ' ' ? rest + n + 1 : NULL;
	tam_str_t one = NULL, two = NULL;
	bool ok = false;
	if (s->authed) {
		answer(s, 503, "already signed in");
		return;
	}
	if (word_is(rest, n, "LOGIN")) {
		if (first == NULL) {
			conn_say(s->c, "334 VXNlcm5hbWU6\r\n");
			*more = read_line(s, &one);
			first = one;
		}
		if (*more) {
			conn_say(s->c, "334 UGFzc3dvcmQ6\r\n");
			*more = read_line(s, &two);
			ok = *more && auth_login(s->c, first, two);
		}
	} else if (word_is(rest, n, "PLAIN") || word_is(rest, n, "XOAUTH2")) {
		bool plain = word_is(rest, n, "PLAIN");
		if (first == NULL) {
			conn_say(s->c, "334 \r\n");
			*more = read_line(s, &one);
			first = one;
		}
		if (*more)
			ok = plain ? auth_plain(s->c, first, strlen(first))
			           : auth_xoauth2(s->c, first, strlen(first));
		if (*more && !ok && !plain) {
			/* As Gmail does, explain and wait for an empty line. */
			conn_say(s->c, "334 eyJzdGF0dXMiOiI0MDAifQ==\r\n");
			*more = read_line(s, &two);
		}
	} else {
		answer(s, 504, "no such sign-in method");
		return;
	}
	tam_str_free(one);
	tam_str_free(two);
	if (!*more)
		return;
	s->authed = ok;
	if (ok)
		answer(s, 235, "signed in");
	else
		answer(s, 535, "wrong name or secret");
}

/* Read up to CRLF "." CRLF. A bare LF is part of the message and never ends
 * it. False when the connection ended first, so nothing is kept. */
static bool read_message(struct session *s, tam_str_t *msg, bool *too_long)
{
	bool after_crlf = true;
	for (;;) {
		tam_str_t line = str_ok(tam_str_new(""));
		if (conn_line(s->c, &line, MAX_MESSAGE) != 1) {
			tam_str_free(line);
			return false;
		}
		size_t len = tam_str_len(line), skip = 0;
		bool crlf = len >= 2 && line[len - 2] == '\r';
		if (after_crlf && line[0] == '.') {
			if (len == 3 && crlf) {
				tam_str_free(line);
				return true;
			}
			skip = 1;
		}
		after_crlf = crlf;
		if (tam_str_len(*msg) + len > MAX_MESSAGE)
			*too_long = true;
		else
			*msg = str_add(*msg, line + skip, len - skip);
		tam_str_free(line);
	}
}

static bool do_data(struct session *s)
{
	bool too_long = false;
	char note[80];
	if (s->rcpts == 0) {
		answer(s, 503, "no recipients");
		return true;
	}
	conn_say(s->c, "354 end with a dot\r\n");
	tam_str_t msg = str_ok(tam_str_new(""));
	bool more = read_message(s, &msg, &too_long);
	if (more) {
		s->c->mark = tam_str_len(s->c->pending);
		int len = snprintf(note, sizeof note, "MESSAGE %zu bytes to %u",
		                   tam_str_len(msg), s->rcpts);
		conn_log(s->c, "change", note, (size_t)len);
		enum fault_kind f = conn_fault(s->c, "MESSAGE");
		if (f == FAULT_REFUSE)
			answer(s, 554, "refused by the test");
		else if (too_long)
			answer(s, 552, "too long");
		else if (sent_add(s->c->store, s->envelope, msg,
		                  tam_str_len(msg)) != 0)
			answer(s, 451, "cannot keep it");
		else
			answer(s, 250, "kept");
		if (f == FAULT_DROP_AFTER)
			conn_lose_reply(s->c);
		reset(s);
	}
	tam_str_free(msg);
	return more;
}

static void do_mail(struct session *s, const char *rest)
{
	tam_str_t from = NULL;
	if (s->has_from) {
		answer(s, 503, "one message at a time");
	} else if (!take_address(rest, "FROM:", &from)) {
		answer(s, 501, "cannot read that address");
	} else {
		s->envelope = str_ok(tam_str_cat_printf(s->envelope,
		                     "from %s\n", from));
		s->has_from = true;
		answer(s, 250, "ok");
	}
	tam_str_free(from);
}

static void do_rcpt(struct session *s, const char *rest)
{
	tam_str_t to = NULL;
	if (!s->has_from) {
		answer(s, 503, "MAIL first");
	} else if (s->rcpts >= MAX_RCPTS) {
		answer(s, 452, "too many recipients");
	} else if (!take_address(rest, "TO:", &to) || tam_str_len(to) == 0) {
		answer(s, 501, "cannot read that address");
	} else {
		s->envelope = str_ok(tam_str_cat_printf(s->envelope,
		                     "to %s\n", to));
		s->rcpts++;
		answer(s, 250, "ok");
	}
	tam_str_free(to);
}

static void hello(struct session *s, bool extended)
{
	if (!extended) {
		answer(s, 250, "made-up mail server");
		return;
	}
	conn_say(s->c, "250-made-up mail server\r\n"
	         "250-AUTH PLAIN LOGIN XOAUTH2\r\n250-PIPELINING\r\n"
	         "250-8BITMIME\r\n");
	char size[32];
	snprintf(size, sizeof size, "SIZE %u", MAX_MESSAGE);
	answer(s, 250, size);
}

/* False when the connection should end. */
static bool run(struct session *s, const char *line, size_t len)
{
	static const char *const verbs[] = {
		"EHLO", "HELO", "AUTH", "MAIL", "RCPT", "DATA", "RSET", "NOOP",
		"QUIT"
	};
	enum { EHLO, HELO, AUTH, MAIL, RCPT, DATA, RSET, NOOP, QUIT, NONE };
	size_t v = 0, n = strcspn(line, " ");
	bool more = true;
	while (v < NONE && !word_is(line, n, verbs[v]))
		v++;
	const char *rest = line[n] == ' ' ? line + n + 1 : "";
	if (v == NONE || strlen(line) != len) {
		/* It may be a secret sent at the wrong time: log only its size. */
		char note[64];
		snprintf(note, sizeof note, "%zu bytes", len);
		conn_log(s->c, "unknown", note, strlen(note));
		answer(s, 500, "no such command");
		return true;
	}
	if (v == AUTH) {
		tam_str_t t = str_ok(tam_str_new("AUTH "));
		size_t m = strcspn(rest, " ");
		t = str_add(t, rest, m);
		if (rest[m] == ' ')
			t = str_ok(tam_str_cat(t, " ***"));
		conn_log(s->c, "auth", t, tam_str_len(t));
		tam_str_free(t);
	} else {
		conn_log(s->c, "read", line, len);
	}
	enum fault_kind f = conn_fault(s->c, v == AUTH ? "LOGIN" : verbs[v]);
	if (f == FAULT_REFUSE) {
		answer(s, v == AUTH ? 535 : 550, "refused by the test");
		return true;
	}
	if ((v == MAIL || v == RCPT || v == DATA) && !s->authed) {
		answer(s, 530, "sign in first");
		return true;
	}
	switch (v) {
	case EHLO:
	case HELO:
		reset(s);
		hello(s, v == EHLO);
		break;
	case AUTH:
		do_auth(s, rest, &more);
		break;
	case MAIL:
		do_mail(s, rest);
		break;
	case RCPT:
		do_rcpt(s, rest);
		break;
	case DATA:
		more = do_data(s);
		break;
	case RSET:
		reset(s);
		answer(s, 250, "ok");
		break;
	case NOOP:
		answer(s, 250, "ok");
		break;
	default:
		answer(s, 221, "goodbye");
		more = false;
	}
	if (more && f == FAULT_DROP_AFTER)
		conn_lose_reply(s->c);
	return more;
}

void smtp_serve(struct conn *c)
{
	struct session s = { .c = c, .envelope = str_ok(tam_str_new("")) };
	bool more = true;
	conn_log(c, "open", "", 0);
	if (conn_fault(c, "CONNECT") != FAULT_NONE) {
		conn_say(c, "554 not now\r\n");
		more = false;
	} else {
		conn_say(c, "220 made-up mail server\r\n");
	}
	while (more) {
		tam_str_t line;
		more = read_line(&s, &line);
		c->mark = tam_str_len(c->pending);
		if (more)
			more = run(&s, line, tam_str_len(line));
		tam_str_free(line);
	}
	conn_flush(c);
	tam_str_free(s.envelope);
	conn_log(c, "close", "", 0);
}
