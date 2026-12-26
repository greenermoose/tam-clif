/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "imap.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

/* ---- commands on mailboxes ---- */

void do_namespace(struct session *s, struct cursor *a, bool uid)
{
	(void)a; (void)uid;
	conn_say(s->c, "* NAMESPACE ((\"\" \"/\")) NIL NIL\r\n");
	finish(s, "OK", "done");
}

static void list(struct session *s, struct cursor *a, const char *word)
{
	tam_str_t ref = take_string(a);
	tam_str_t pattern = ref && take(a, ' ') ? take_string(a) : NULL;
	if (pattern == NULL || a->p != a->end) {
		bad(s);
	} else if (tam_str_len(pattern) == 0) {
		conn_say(s->c, "* %s (\\Noselect) \"/\" \"\"\r\n", word);
		finish(s, "OK", "done");
	} else {
		ref = str_add(ref, pattern, tam_str_len(pattern));
		tam_vec_t names = store_boxes(s->c->store);
		for (size_t i = 0; i < names.len; i++) {
			const char *name = TAM_VEC_DATA(&names, tam_str_t)[i];
			if (!list_match(ref, name))
				continue;
			conn_say(s->c, "* %s (%s) \"/\" ", word,
			         box_exists(s->c->store, name) ?
			         "" : "\\Noselect");
			say_quoted(s->c, name);
			conn_say(s->c, "\r\n");
		}
		store_boxes_free(&names);
		finish(s, "OK", "done");
	}
	tam_str_free(ref);
	tam_str_free(pattern);
}

void do_list(struct session *s, struct cursor *a, bool uid)
{
	(void)uid;
	list(s, a, "LIST");
}

void do_lsub(struct session *s, struct cursor *a, bool uid)
{
	(void)uid;
	list(s, a, "LSUB");
}

static void open_box(struct session *s, struct cursor *a, bool read_only)
{
	char name[256];
	struct box box;
	if (!take_box(s, a, name))
		return;
	unselect(s);
	if (box_load(s->c->store, name, &box) != 0) {
		finish(s, "NO", "[NONEXISTENT] no such mailbox");
		return;
	}
	s->box = box;
	s->selected = true;
	s->read_only = read_only;
	conn_say(s->c, "* %zu EXISTS\r\n* 0 RECENT\r\n", box.count);
	conn_say(s->c, "* FLAGS (\\Seen \\Answered \\Flagged \\Deleted "
	         "\\Draft)\r\n* OK [PERMANENTFLAGS (%s)] kept\r\n",
	         read_only ? "" :
	         "\\Seen \\Answered \\Flagged \\Deleted \\Draft");
	conn_say(s->c, "* OK [UIDVALIDITY %u] same mailbox\r\n"
	         "* OK [UIDNEXT %u] next\r\n", box.validity, box.next);
	finish(s, "OK", read_only ? "[READ-ONLY] open" : "[READ-WRITE] open");
}

void do_select(struct session *s, struct cursor *a, bool uid)
{
	(void)uid;
	open_box(s, a, false);
}

void do_examine(struct session *s, struct cursor *a, bool uid)
{
	(void)uid;
	open_box(s, a, true);
}

void do_status(struct session *s, struct cursor *a, bool uid)
{
	(void)uid;
	char name[256], item[32];
	struct box b;
	if (!take_box(s, a, name))
		return;
	if (!take(a, ' ') || !take(a, '(')) {
		bad(s);
		return;
	}
	if (box_load(s->c->store, name, &b) != 0) {
		finish(s, "NO", "[NONEXISTENT] no such mailbox");
		return;
	}
	size_t unseen = 0;
	for (size_t i = 0; i < b.count; i++)
		unseen += !(b.msgs[i].flags & MSG_SEEN);
	tam_str_t out = str_ok(tam_str_new(""));
	bool ok = true;
	do {
		uint32_t n = 0;
		if (!take_word(a, item, sizeof item))
			ok = false;
		else if (strcmp(item, "MESSAGES") == 0)
			n = (uint32_t)b.count;
		else if (strcmp(item, "UIDNEXT") == 0)
			n = b.next;
		else if (strcmp(item, "UIDVALIDITY") == 0)
			n = b.validity;
		else if (strcmp(item, "UNSEEN") == 0)
			n = (uint32_t)unseen;
		else if (strcmp(item, "RECENT") != 0)
			ok = false;
		if (ok)
			out = str_ok(tam_str_cat_printf(out, "%s%s %u",
			             tam_str_len(out) ? " " : "", item, n));
	} while (ok && take(a, ' '));
	if (ok && take(a, ')') && a->p == a->end) {
		conn_say(s->c, "* STATUS ");
		say_quoted(s->c, name);
		conn_say(s->c, " (");
		conn_say_bytes(s->c, out, tam_str_len(out));
		conn_say(s->c, ")\r\n");
		finish(s, "OK", "done");
	} else {
		bad(s);
	}
	tam_str_free(out);
	box_free(&b);
}

void do_create(struct session *s, struct cursor *a, bool uid)
{
	(void)uid;
	char name[256];
	if (!take_box(s, a, name))
		return;
	if (box_create(s->c->store, name) == 0)
		finish(s, "OK", "made");
	else
		finish(s, "NO", "[ALREADYEXISTS] cannot make it");
}

void do_delete(struct session *s, struct cursor *a, bool uid)
{
	(void)uid;
	char name[256];
	if (!take_box(s, a, name))
		return;
	if (s->selected && strcmp(s->box.name, name) == 0)
		unselect(s);
	if (box_delete(s->c->store, name) == 0)
		finish(s, "OK", "deleted");
	else
		finish(s, "NO", "[NONEXISTENT] cannot delete it");
}

/* RENAME, SUBSCRIBE and UNSUBSCRIBE: logged as changes, never done. */
void do_refuse(struct session *s, struct cursor *a, bool uid)
{
	(void)a; (void)uid;
	finish(s, "NO", "[CANNOT] this server does not do that");
}

void do_append(struct session *s, struct cursor *a, bool uid)
{
	(void)uid;
	char name[256];
	unsigned flags = 0;
	time_t date = time(NULL);
	const char *data;
	size_t len;
	if (!take_box(s, a, name))
		return;
	bool ok = take(a, ' ');
	if (ok && take(a, '(')) {
		tam_str_t text = NULL;
		if (take_until(a, ")", &text))
			flags = flags_parse(text, tam_str_len(text));
		tam_str_free(text);
		ok = take(a, ')') && take(a, ' ');
	}
	if (ok && a->p < a->end && *a->p == '"') {
		tam_str_t text = take_string(a);
		ok = text != NULL && parse_date(text, &date) && take(a, ' ');
		tam_str_free(text);
	}
	if (!ok || !take_literal(a, &data, &len) || a->p != a->end) {
		bad(s);
		return;
	}
	uint32_t new_uid, validity;
	if (!box_exists(s->c->store, name)) {
		finish(s, "NO", "[TRYCREATE] no such mailbox");
	} else if (msg_add(s->c->store, name, data, len, flags, date,
	                   &new_uid, &validity) != 0) {
		finish(s, "NO", "cannot keep it");
	} else {
		char text[80] = "kept";
		if (!conn_hides(s->c, "UIDPLUS"))
			snprintf(text, sizeof text, "[APPENDUID %u %u] kept",
			         validity, new_uid);
		if (s->selected && strcmp(s->box.name, name) == 0)
			refresh(s);
		finish(s, "OK", text);
	}
}
