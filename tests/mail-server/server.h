/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef MAIL_SERVER_H
#define MAIL_SERVER_H

/* A made-up IMAP and SMTP server for tests. Never installed. It serves only
 * the folder it is given and never opens a connection itself.
 * README-mail-server describes the store, the log and the faults. */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>

#include <tam.h>

#define MAX_LINE    (64u * 1024u)          /* one command, without messages */
#define MAX_MESSAGE (32u * 1024u * 1024u)
#define MAX_RCPTS   100u

/* ---- text.c: strings that stop the program when memory runs out ---- */

_Noreturn void die(const char *what);
tam_str_t str_ok(tam_str_t s);
tam_str_t str_add(tam_str_t s, const char *data, size_t len);
bool      word_is(const char *s, size_t len, const char *word);  /* any case */
bool      has_control(const char *s, size_t len);

/* ---- store.c: mail kept as plain files ---- */

enum msg_flag {
	MSG_SEEN = 1, MSG_ANSWERED = 2, MSG_FLAGGED = 4, MSG_DELETED = 8,
	MSG_DRAFT = 16
};

struct msg {
	uint32_t uid;
	unsigned flags;
};

struct box {
	char       name[256];
	uint32_t   validity, next;
	struct msg *msgs;                  /* sorted by uid */
	size_t     count;
};

struct store {
	char root[2048];
};

bool     store_open(struct store *st, const char *root);
bool     store_login(const struct store *st, const char *user,
                     const char *secret);
bool     box_name(const char *raw, size_t len, char out[256]);
bool     box_exists(const struct store *st, const char *name);
int      box_load(const struct store *st, const char *name, struct box *box);
void     box_free(struct box *box);
int      box_create(const struct store *st, const char *name);
int      box_delete(const struct store *st, const char *name);
tam_vec_t store_boxes(const struct store *st);     /* sorted tam_str_t */
void     store_boxes_free(tam_vec_t *names);
int      msg_add(const struct store *st, const char *name, const char *data,
                 size_t len, unsigned flags, time_t date, uint32_t *uid,
                 uint32_t *validity);
tam_str_t msg_read(const struct store *st, const char *name, uint32_t uid,
                   time_t *date);          /* CRLF line ends; NULL if gone */
int      msg_flags(const struct store *st, const char *name, uint32_t uid,
                   unsigned flags);
int      msg_remove(const struct store *st, const char *name, uint32_t uid);
int      sent_add(const struct store *st, const char *envelope,
                  const char *data, size_t len);
tam_str_t flags_text(unsigned flags);
unsigned flags_parse(const char *s, size_t len);

/* ---- conn.c: one connection, its log and its faults ---- */

enum fault_kind { FAULT_NONE, FAULT_REFUSE, FAULT_DROP, FAULT_DROP_AFTER,
                  FAULT_HOLD };

struct fault {
	enum fault_kind kind;
	char     verb[16];
	unsigned nth;                      /* 0: every time */
	unsigned seen;
};

struct options {
	struct fault faults[16];
	size_t       fault_count;
	uint64_t     drop_in, drop_out;    /* 0: never */
	const char  *hide[8];              /* capabilities left out */
	size_t       hide_count;
};

struct conn {
	const char    *proto;              /* "imap" or "smtp" */
	int            in, out, log;
	struct store  *store;
	struct options opt;
	char           buf[16384];
	size_t         at, end;
	uint64_t       total_in, total_out;
	tam_str_t      pending;            /* output not yet sent */
	size_t         mark;               /* pending at the command's start */
};

void conn_init(struct conn *c, const char *proto, int in, int out, int log,
               struct store *st, const struct options *opt);
void conn_free(struct conn *c);
void conn_log(struct conn *c, const char *kind, const char *text, size_t len);
TAM_PRINTF(2, 3) void conn_say(struct conn *c, const char *fmt, ...);
void conn_say_bytes(struct conn *c, const char *data, size_t len);
void conn_flush(struct conn *c);

/* Append one line with its line end. 1, 0 at end of input, or -1 when the
 * line passes `max`. */
int  conn_line(struct conn *c, tam_str_t *line, size_t max);
bool conn_bytes(struct conn *c, tam_str_t *to, size_t len);

/* Act on a fault set for `verb`. Drops the connection or holds it here;
 * returns FAULT_REFUSE or FAULT_DROP_AFTER for the caller to act on. */
enum fault_kind conn_fault(struct conn *c, const char *verb);
/* Forget this command's reply and close, as a lost reply. */
_Noreturn void conn_lose_reply(struct conn *c);
bool conn_hides(const struct conn *c, const char *capability);

/* ---- auth.c: the sign-in methods both protocols share ---- */

bool auth_plain(struct conn *c, const char *b64, size_t len);
bool auth_xoauth2(struct conn *c, const char *b64, size_t len);
bool auth_login(struct conn *c, const char *user64, const char *secret64);

/* ---- imap.c and smtp.c ---- */

void imap_serve(struct conn *c);
void smtp_serve(struct conn *c);

/* ---- imap_parse.c ---- */

struct cursor {
	const char *p, *end;
};

bool take(struct cursor *c, char ch);
bool take_word(struct cursor *c, char *out, size_t size);   /* upper case */
bool take_until(struct cursor *c, const char *stop, tam_str_t *out);
/* An atom, a quoted string or a literal. NULL when there is none. */
tam_str_t take_string(struct cursor *c);
bool take_literal(struct cursor *c, const char **data, size_t *len);
bool set_valid(const char *set);
bool set_has(const char *set, uint32_t n, uint32_t max);
bool list_match(const char *pattern, const char *name);
bool parse_date(const char *s, time_t *out);
/* The length of a literal announced at the end of a line. */
bool line_literal(const char *line, size_t len, uint64_t *size, bool *sync);

#endif
