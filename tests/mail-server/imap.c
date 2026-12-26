/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "imap.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

enum { ANY, AUTHED, SELECTED };

struct command {
	const char *name;
	int         state;
	bool        changes;               /* may change mail on the server */
	void      (*run)(struct session *s, struct cursor *a, bool uid);
	const char *capability;            /* refused when this is hidden */
};

/* ---- reading, logging and running a command ---- */

static const struct command COMMANDS[] = {
	{ "CAPABILITY", ANY, false, do_capability, NULL },
	{ "NOOP", ANY, false, do_noop, NULL },
	{ "LOGOUT", ANY, false, do_logout, NULL },
	{ "LOGIN", ANY, false, do_login, NULL },
	{ "AUTHENTICATE", ANY, false, do_authenticate, NULL },
	{ "NAMESPACE", AUTHED, false, do_namespace, "NAMESPACE" },
	{ "LIST", AUTHED, false, do_list, NULL },
	{ "LSUB", AUTHED, false, do_lsub, NULL },
	{ "SELECT", AUTHED, false, do_select, NULL },
	{ "EXAMINE", AUTHED, false, do_examine, NULL },
	{ "STATUS", AUTHED, false, do_status, NULL },
	{ "CREATE", AUTHED, true, do_create, NULL },
	{ "DELETE", AUTHED, true, do_delete, NULL },
	{ "RENAME", AUTHED, true, do_refuse, NULL },
	{ "SUBSCRIBE", AUTHED, true, do_refuse, NULL },
	{ "UNSUBSCRIBE", AUTHED, true, do_refuse, NULL },
	{ "APPEND", AUTHED, true, do_append, NULL },
	{ "CHECK", SELECTED, false, do_noop, NULL },
	{ "CLOSE", SELECTED, true, do_close, NULL },
	{ "UNSELECT", SELECTED, false, do_unselect, "UNSELECT" },
	{ "EXPUNGE", SELECTED, true, do_expunge, NULL },
	{ "SEARCH", SELECTED, false, do_search, NULL },
	{ "FETCH", SELECTED, false, do_fetch, NULL },
	{ "STORE", SELECTED, true, do_store, NULL },
	{ "COPY", SELECTED, true, do_copy, NULL },
	{ "MOVE", SELECTED, true, do_move, "MOVE" },
};

/* CLOSE removes mail marked \Deleted; with none it changes nothing. */
static bool close_removes(const struct session *s)
{
	for (size_t i = 0; s->selected && i < s->box.count; i++)
		if (s->box.msgs[i].flags & MSG_DELETED)
			return !s->read_only;
	return false;
}

/* Fetching BODY[...] without PEEK marks the message read. */
static bool fetch_marks_read(const struct cursor *a)
{
	for (const char *p = a->p; p + 5 <= a->end; p++)
		if (strncasecmp(p, "BODY[", 5) == 0)
			return true;
	return false;
}

/* The command as the client sent it, but with "{n}" for each literal and
 * "***" for each secret. */
static void log_command(struct session *s, const struct command *cmd,
                        bool uid, struct cursor a)
{
	tam_str_t t = str_ok(tam_str_new(uid ? "UID " : ""));
	const char *kind = "read";
	bool changes = cmd->run == do_close ? close_removes(s) :
	               cmd->changes || (cmd->run == do_fetch && s->selected &&
	                                !s->read_only && fetch_marks_read(&a));
	t = str_ok(tam_str_cat(t, cmd->name));
	if (cmd->run == do_login) {
		kind = "auth";
		tam_str_t user = take_string(&a);
		if (user != NULL && take(&a, ' '))
			t = str_ok(tam_str_cat_printf(t, " %s", user));
		t = str_ok(tam_str_cat(t, " ***"));
		tam_str_free(user);
	} else if (cmd->run == do_authenticate) {
		char mech[32];
		kind = "auth";
		if (take_word(&a, mech, sizeof mech))
			t = str_ok(tam_str_cat_printf(t, " %s", mech));
		if (a.p < a.end)
			t = str_ok(tam_str_cat(t, " ***"));
	} else {
		if (a.p < a.end)
			t = str_add(t, " ", 1);
		while (a.p < a.end) {
			const char *nl = memchr(a.p, '\n',
			                        (size_t)(a.end - a.p));
			const char *stop = nl ? nl + 1 : a.end;
			uint64_t size = 0;
			bool sync;
			if (nl != NULL)
				line_literal(a.p, (size_t)(stop - a.p), &size,
				             &sync);
			const char *text_end = stop;
			while (text_end > a.p && (text_end[-1] == '\n' ||
			                          text_end[-1] == '\r'))
				text_end--;
			t = str_add(t, a.p, (size_t)(text_end - a.p));
			if (size > (uint64_t)(a.end - stop))
				size = (uint64_t)(a.end - stop);
			a.p = stop + size;
		}
		if (changes)
			kind = "change";
	}
	conn_log(s->c, kind, t, tam_str_len(t));
	tam_str_free(t);
}

static void run(struct session *s, const char *text, size_t len)
{
	struct cursor a = { text, text + len };
	tam_str_t tag = NULL;
	char verb[32] = "";
	bool uid = false;
	const struct command *cmd = NULL;

	strcpy(s->tag, "*");
	if (take_until(&a, " (){%*\"\\\r\n", &tag) && tam_str_len(tag) <= 32 &&
	    !has_control(tag, tam_str_len(tag)) && take(&a, ' ')) {
		strcpy(s->tag, tag);
		if (take_word(&a, verb, sizeof verb) &&
		    strcmp(verb, "UID") == 0) {
			uid = true;
			if (!take(&a, ' ') || !take_word(&a, verb, sizeof verb))
				verb[0] = '\0';
		}
	}
	tam_str_free(tag);
	for (size_t i = 0; i < sizeof COMMANDS / sizeof *COMMANDS; i++)
		if (strcmp(COMMANDS[i].name, verb) == 0)
			cmd = &COMMANDS[i];
	if (cmd != NULL && ((a.p < a.end && !take(&a, ' ')) ||
	    (uid && (cmd->state != SELECTED || cmd->run == do_noop ||
	             cmd->run == do_close || cmd->run == do_unselect)) ||
	    (cmd->capability && conn_hides(s->c, cmd->capability))))
		cmd = NULL;
	if (cmd == NULL) {
		/* It may be a secret sent at the wrong time: log only its size. */
		char note[64];
		snprintf(note, sizeof note, "%zu bytes", len);
		conn_log(s->c, "unknown", note, strlen(note));
		bad(s);
		return;
	}
	log_command(s, cmd, uid, a);
	if ((cmd->state >= AUTHED && !s->authed) ||
	    (cmd->state == SELECTED && !s->selected) ||
	    (s->authed && (cmd->run == do_login ||
	                   cmd->run == do_authenticate))) {
		finish(s, "BAD", "not now");
		return;
	}
	enum fault_kind f = conn_fault(s->c, cmd->run == do_authenticate ?
	                               "LOGIN" : cmd->name);
	if (f == FAULT_REFUSE) {
		finish(s, "NO", "refused by the test");
		return;
	}
	cmd->run(s, &a, uid);
	if (f == FAULT_DROP_AFTER)
		conn_lose_reply(s->c);
}

/* One command with its literals. False when the connection should end. */
static bool read_command(struct session *s, tam_str_t *text, bool *skip)
{
	*skip = false;
	for (;;) {
		size_t from = tam_str_len(*text);
		int rc = conn_line(s->c, text, MAX_LINE);
		if (rc == 0)
			return false;
		uint64_t size;
		bool sync;
		if (rc > 0 && !line_literal(*text + from,
		                            tam_str_len(*text) - from,
		                            &size, &sync))
			return true;
		size_t limit = s->authed ? MAX_MESSAGE : MAX_LINE;
		size_t have = tam_str_len(*text);
		bool too_long = rc > 0 && (have > limit || size > limit - have);
		if (rc < 0 || (too_long && !sync)) {
			conn_say(s->c, "* BYE command too long\r\n");
			return false;
		}
		if (too_long) {
			/* The client waits for "+", so refusing is enough. */
			size_t n = strcspn(*text, " \r\n");
			if (n > 32 || has_control(*text, n))
				return false;
			conn_say(s->c, "%.*s NO [TOOBIG] too long\r\n",
			         (int)n, *text);
			conn_log(s->c, "reply", "NO", 2);
			*skip = true;
			return true;
		}
		if (sync)
			conn_say(s->c, "+ go on\r\n");
		if (!conn_bytes(s->c, text, (size_t)size))
			return false;
	}
}

void imap_serve(struct conn *c)
{
	struct session s = { .c = c };
	bool skip;
	conn_log(c, "open", "", 0);
	if (conn_fault(c, "CONNECT") != FAULT_NONE) {
		conn_say(c, "* BYE not now\r\n");
		s.done = true;
	} else {
		conn_say(c, "* OK [");
		say_capabilities(c);
		conn_say(c, "] made-up mail server\r\n");
	}
	while (!s.done) {
		tam_str_t text = str_ok(tam_str_new(""));
		bool more = read_command(&s, &text, &skip);
		if (more && !skip) {
			size_t len = tam_str_len(text) - 1;
			if (len > 0 && text[len - 1] == '\r')
				len--;
			c->mark = tam_str_len(c->pending);
			run(&s, text, len);
		}
		tam_str_free(text);
		if (!more)
			break;
	}
	conn_flush(c);
	unselect(&s);
	conn_log(c, "close", "", 0);
}
