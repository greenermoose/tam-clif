/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "imap.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

/* ---- replies ---- */

void finish(struct session *s, const char *status, const char *text)
{
	conn_say(s->c, "%s %s %s\r\n", s->tag, status, text);
	conn_log(s->c, "reply", status, strlen(status));
}

void bad(struct session *s)
{
	finish(s, "BAD", "cannot read that command");
}

void say_quoted(struct conn *c, const char *text)
{
	conn_say_bytes(c, "\"", 1);
	for (; *text != '\0'; text++) {
		if (*text == '"' || *text == '\\')
			conn_say_bytes(c, "\\", 1);
		conn_say_bytes(c, text, 1);
	}
	conn_say_bytes(c, "\"", 1);
}

void say_flags(struct conn *c, unsigned flags)
{
	tam_str_t text = flags_text(flags);
	conn_say(c, "FLAGS (%s)", text);
	tam_str_free(text);
}

void say_capabilities(struct conn *c)
{
	static const char *const all[] = {
		"IMAP4rev1", "AUTH=PLAIN", "AUTH=XOAUTH2", "SASL-IR",
		"LITERAL+", "UIDPLUS", "MOVE", "NAMESPACE", "UNSELECT"
	};
	conn_say(c, "CAPABILITY");
	for (size_t i = 0; i < sizeof all / sizeof *all; i++)
		if (!conn_hides(c, all[i]))
			conn_say(c, " %s", all[i]);
}

/* A mailbox argument. False after answering BAD or NO. */
bool take_box(struct session *s, struct cursor *a, char name[256])
{
	tam_str_t raw = take_string(a);
	if (raw == NULL) {
		bad(s);
		return false;
	}
	size_t len = tam_str_len(raw);
	if (len > 1 && raw[len - 1] == '/')
		len--;
	bool ok = box_name(raw, len, name);
	tam_str_free(raw);
	if (!ok)
		finish(s, "NO", "[CANNOT] bad mailbox name");
	return ok;
}

/* ---- the selected mailbox ---- */

static uint32_t top_uid(const struct box *b)
{
	return b->count ? b->msgs[b->count - 1].uid : 0;
}

bool in_set(const struct box *b, const char *set, size_t i, bool uid)
{
	return uid ? set_has(set, b->msgs[i].uid, top_uid(b))
	           : set_has(set, (uint32_t)(i + 1), (uint32_t)b->count);
}

void forget(struct session *s, size_t i, bool tell)
{
	struct box *b = &s->box;
	if (tell)
		conn_say(s->c, "* %zu EXPUNGE\r\n", i + 1);
	memmove(b->msgs + i, b->msgs + i + 1,
	        (b->count - i - 1) * sizeof *b->msgs);
	b->count--;
}

/* Tell the client what changed on disk since it last heard. */
void refresh(struct session *s)
{
	struct box now, *old = &s->box;
	if (!s->selected || box_load(s->c->store, old->name, &now) != 0)
		return;
	for (size_t i = old->count, j = now.count; i-- > 0;) {
		while (j > 0 && now.msgs[j - 1].uid > old->msgs[i].uid)
			j--;
		if (j == 0 || now.msgs[j - 1].uid != old->msgs[i].uid)
			forget(s, i, true);
	}
	if (now.count > old->count)
		conn_say(s->c, "* %zu EXISTS\r\n", now.count);
	for (size_t i = 0; i < old->count && i < now.count; i++) {
		if (old->msgs[i].flags == now.msgs[i].flags)
			continue;
		conn_say(s->c, "* %zu FETCH (UID %u ", i + 1,
		         now.msgs[i].uid);
		say_flags(s->c, now.msgs[i].flags);
		conn_say(s->c, ")\r\n");
	}
	box_free(old);
	*old = now;
}

void unselect(struct session *s)
{
	if (s->selected)
		box_free(&s->box);
	s->selected = false;
}

bool take_set(struct session *s, struct cursor *a, tam_str_t *set)
{
	*set = NULL;
	if (take_until(a, " ", set) && set_valid(*set))
		return true;
	tam_str_free(*set);
	*set = NULL;
	bad(s);
	return false;
}

/* ---- commands for any state ---- */

void do_capability(struct session *s, struct cursor *a, bool uid)
{
	(void)a; (void)uid;
	conn_say(s->c, "* ");
	say_capabilities(s->c);
	conn_say(s->c, "\r\n");
	finish(s, "OK", "done");
}

void do_noop(struct session *s, struct cursor *a, bool uid)
{
	(void)a; (void)uid;
	refresh(s);
	finish(s, "OK", "done");
}

void do_logout(struct session *s, struct cursor *a, bool uid)
{
	(void)a; (void)uid;
	conn_say(s->c, "* BYE signing out\r\n");
	finish(s, "OK", "done");
	s->done = true;
}

static void signed_in(struct session *s, bool ok)
{
	if (!ok) {
		finish(s, "NO", "[AUTHENTICATIONFAILED] wrong name or secret");
		return;
	}
	s->authed = true;
	conn_say(s->c, "%s OK [", s->tag);
	say_capabilities(s->c);
	conn_say(s->c, "] signed in\r\n");
	conn_log(s->c, "reply", "OK", 2);
}

void do_login(struct session *s, struct cursor *a, bool uid)
{
	(void)uid;
	tam_str_t user = take_string(a);
	tam_str_t secret = user && take(a, ' ') ? take_string(a) : NULL;
	if (secret == NULL || a->p != a->end)
		bad(s);
	else
		signed_in(s, strlen(user) == tam_str_len(user) &&
		             strlen(secret) == tam_str_len(secret) &&
		             store_login(s->c->store, user, secret));
	tam_str_free(user);
	tam_str_free(secret);
}

/* One answer to "+": a line without its end, or NULL. */
static tam_str_t ask(struct session *s, const char *prompt)
{
	tam_str_t line = str_ok(tam_str_new(""));
	conn_say(s->c, "+ %s\r\n", prompt);
	if (conn_line(s->c, &line, MAX_LINE) != 1) {
		tam_str_free(line);
		s->done = true;
		return NULL;
	}
	return tam_str_trim(line, "\r\n");
}

void do_authenticate(struct session *s, struct cursor *a, bool uid)
{
	(void)uid;
	char mech[32], cap[40];
	tam_str_t answer = NULL;
	if (!take_word(a, mech, sizeof mech)) {
		bad(s);
		return;
	}
	snprintf(cap, sizeof cap, "AUTH=%s", mech);
	bool plain = strcmp(mech, "PLAIN") == 0;
	if ((!plain && strcmp(mech, "XOAUTH2") != 0) ||
	    conn_hides(s->c, cap)) {
		finish(s, "NO", "no such sign-in method");
		return;
	}
	if (take(a, ' ')) {
		if (!take_until(a, " ", &answer) || a->p != a->end) {
			tam_str_free(answer);
			bad(s);
			return;
		}
	} else if ((answer = ask(s, "")) == NULL) {
		return;
	}
	bool ok = plain ? auth_plain(s->c, answer, tam_str_len(answer))
	                : auth_xoauth2(s->c, answer, tam_str_len(answer));
	bool cancelled = strcmp(answer, "*") == 0;
	tam_str_free(answer);
	if (cancelled) {
		bad(s);
		return;
	}
	/* Gmail explains a refused token first and waits for an empty line. */
	if (!ok && !plain) {
		tam_str_t line = ask(s, "eyJzdGF0dXMiOiI0MDAifQ==");
		if (line == NULL)
			return;
		tam_str_free(line);
	}
	signed_in(s, ok);
}
