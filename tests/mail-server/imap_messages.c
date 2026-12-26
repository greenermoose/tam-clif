/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "imap.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

/* ---- commands on messages ---- */

static void expunge(struct session *s, const char *set, bool tell)
{
	/* From the end, so the numbers told stay right. */
	for (size_t i = s->box.count; i-- > 0;) {
		if (!(s->box.msgs[i].flags & MSG_DELETED) ||
		    (set != NULL && !in_set(&s->box, set, i, true)))
			continue;
		msg_remove(s->c->store, s->box.name, s->box.msgs[i].uid);
		forget(s, i, tell);
	}
}

static bool writable(struct session *s)
{
	if (s->read_only)
		finish(s, "NO", "[CANNOT] the mailbox is open read-only");
	return !s->read_only;
}

void do_close(struct session *s, struct cursor *a, bool uid)
{
	(void)a; (void)uid;
	if (!s->read_only)
		expunge(s, NULL, false);
	unselect(s);
	finish(s, "OK", "closed");
}

void do_unselect(struct session *s, struct cursor *a, bool uid)
{
	(void)a; (void)uid;
	unselect(s);
	finish(s, "OK", "closed");
}

void do_expunge(struct session *s, struct cursor *a, bool uid)
{
	tam_str_t set = NULL;
	if (uid && conn_hides(s->c, "UIDPLUS")) {
		bad(s);
		return;
	}
	if (uid && !take_set(s, a, &set))
		return;
	if (a->p != a->end) {
		bad(s);
	} else if (writable(s)) {
		expunge(s, set, true);
		finish(s, "OK", "done");
	}
	tam_str_free(set);
}

void do_store(struct session *s, struct cursor *a, bool uid)
{
	tam_str_t set;
	char word[32];
	if (!take_set(s, a, &set))
		return;
	bool ok = take(a, ' ');
	int how = take(a, '+') ? 1 : 0;
	if (how == 0 && a->p < a->end && *a->p == '-') {
		a->p++;
		how = -1;
	}
	ok = ok && take_word(a, word, sizeof word) && take(a, ' ');
	bool silent = ok && strcmp(word, "FLAGS.SILENT") == 0;
	if (!ok || (!silent && strcmp(word, "FLAGS") != 0)) {
		bad(s);
	} else if (writable(s)) {
		unsigned flags = flags_parse(a->p, (size_t)(a->end - a->p));
		for (size_t i = 0; i < s->box.count; i++) {
			struct msg *m = &s->box.msgs[i];
			if (!in_set(&s->box, set, i, uid))
				continue;
			m->flags = how > 0 ? m->flags | flags :
			           how < 0 ? m->flags & ~flags : flags;
			msg_flags(s->c->store, s->box.name, m->uid, m->flags);
			if (silent)
				continue;
			conn_say(s->c, "* %zu FETCH (", i + 1);
			if (uid)
				conn_say(s->c, "UID %u ", m->uid);
			say_flags(s->c, m->flags);
			conn_say(s->c, ")\r\n");
		}
		finish(s, "OK", "done");
	}
	tam_str_free(set);
}

static void copy(struct session *s, struct cursor *a, bool uid, bool move)
{
	tam_str_t set, from = NULL, to = NULL;
	char name[256];
	if (!take_set(s, a, &set))
		return;
	if (!take(a, ' ')) {
		bad(s);
		goto out;
	}
	if (!take_box(s, a, name) || (move && !writable(s)))
		goto out;
	if (!box_exists(s->c->store, name)) {
		finish(s, "NO", "[TRYCREATE] no such mailbox");
		goto out;
	}
	from = str_ok(tam_str_new(""));
	to = str_ok(tam_str_new(""));
	uint32_t validity = 0;
	for (size_t i = 0; i < s->box.count; i++) {
		const struct msg *m = &s->box.msgs[i];
		time_t date;
		uint32_t new_uid;
		if (!in_set(&s->box, set, i, uid))
			continue;
		tam_str_t data = msg_read(s->c->store, s->box.name, m->uid,
		                          &date);
		if (data == NULL)
			continue;
		if (msg_add(s->c->store, name, data, tam_str_len(data),
		            m->flags, date, &new_uid, &validity) != 0)
			die("cannot copy a message");
		tam_str_free(data);
		const char *comma = tam_str_len(from) ? "," : "";
		from = str_ok(tam_str_cat_printf(from, "%s%u", comma, m->uid));
		to = str_ok(tam_str_cat_printf(to, "%s%u", comma, new_uid));
	}
	bool tell = tam_str_len(from) > 0 && !conn_hides(s->c, "UIDPLUS");
	conn_say_bytes(s->c, move ? "* " : s->tag, move ? 2 : strlen(s->tag));
	conn_say(s->c, "%sOK ", move ? "" : " ");
	if (tell) {
		conn_say(s->c, "[COPYUID %u ", validity);
		conn_say_bytes(s->c, from, tam_str_len(from));
		conn_say_bytes(s->c, " ", 1);
		conn_say_bytes(s->c, to, tam_str_len(to));
		conn_say(s->c, "] ");
	}
	conn_say(s->c, "copied\r\n");
	if (move) {
		for (size_t i = s->box.count; i-- > 0;) {
			uint32_t old = s->box.msgs[i].uid;
			if (tam_str_len(from) == 0 || !set_has(from, old, 0))
				continue;
			msg_remove(s->c->store, s->box.name, old);
			forget(s, i, true);
		}
		finish(s, "OK", "moved");
	} else {
		conn_log(s->c, "reply", "OK", 2);
	}
out:
	tam_str_free(set);
	tam_str_free(from);
	tam_str_free(to);
}

void do_copy(struct session *s, struct cursor *a, bool uid)
{
	copy(s, a, uid, false);
}

void do_move(struct session *s, struct cursor *a, bool uid)
{
	copy(s, a, uid, true);
}
