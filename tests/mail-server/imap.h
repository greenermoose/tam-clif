/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MAIL_SERVER_IMAP_H
#define MAIL_SERVER_IMAP_H

/* What the IMAP files share: one session, its replies and its commands. */

#include "server.h"

struct session {
	struct conn *c;
	char         tag[33];
	bool         authed, selected, read_only, done;
	struct box   box;                  /* what the client has been told */
};

/* ---- imap_session.c ---- */

void finish(struct session *s, const char *status, const char *text);
void bad(struct session *s);
void say_quoted(struct conn *c, const char *text);
void say_flags(struct conn *c, unsigned flags);
void say_capabilities(struct conn *c);
/* A mailbox or a set of numbers. False after answering BAD or NO. */
bool take_box(struct session *s, struct cursor *a, char name[256]);
bool take_set(struct session *s, struct cursor *a, tam_str_t *set);
bool in_set(const struct box *b, const char *set, size_t i, bool uid);
void forget(struct session *s, size_t i, bool tell);
void refresh(struct session *s);
void unselect(struct session *s);

/* ---- commands: `uid` is true after the UID prefix ---- */

void do_capability(struct session *s, struct cursor *a, bool uid);
void do_noop(struct session *s, struct cursor *a, bool uid);
void do_logout(struct session *s, struct cursor *a, bool uid);
void do_login(struct session *s, struct cursor *a, bool uid);
void do_authenticate(struct session *s, struct cursor *a, bool uid);
void do_namespace(struct session *s, struct cursor *a, bool uid);
void do_list(struct session *s, struct cursor *a, bool uid);
void do_lsub(struct session *s, struct cursor *a, bool uid);
void do_select(struct session *s, struct cursor *a, bool uid);
void do_examine(struct session *s, struct cursor *a, bool uid);
void do_status(struct session *s, struct cursor *a, bool uid);
void do_create(struct session *s, struct cursor *a, bool uid);
void do_delete(struct session *s, struct cursor *a, bool uid);
void do_refuse(struct session *s, struct cursor *a, bool uid);
void do_append(struct session *s, struct cursor *a, bool uid);
void do_close(struct session *s, struct cursor *a, bool uid);
void do_unselect(struct session *s, struct cursor *a, bool uid);
void do_expunge(struct session *s, struct cursor *a, bool uid);
void do_store(struct session *s, struct cursor *a, bool uid);
void do_copy(struct session *s, struct cursor *a, bool uid);
void do_move(struct session *s, struct cursor *a, bool uid);
void do_fetch(struct session *s, struct cursor *a, bool uid);
void do_search(struct session *s, struct cursor *a, bool uid);

#endif
