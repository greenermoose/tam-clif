/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: in-memory compose buffers and templates (0.5.0).
 *
 * A compose buffer is generated headers plus a quoted body, held only in
 * memory. Nothing here touches the terminal, the filesystem, or the
 * network: $EDITOR handoff and Drafts persistence arrive in 0.5.1 and
 * submission in 0.5.3. Buffers live on clif_session (ephemeral, like
 * sidebar and search state), never in clif_state.
 *
 * From defaults to the current account id; strict address validation
 * waits for submission (0.5.2/0.5.3). Dates render in +0000 through
 * gmtime so generated headers are deterministic under TZ=UTC tests.
 */
#ifndef TAM_CLIF_COMPOSE_H
#define TAM_CLIF_COMPOSE_H

#include <stdbool.h>
#include <stddef.h>
#include <time.h>

#include "attach.h"
#include "raw.h"

enum clif_compose_kind {
	CLIF_COMPOSE_NEW = 0,
	CLIF_COMPOSE_REPLY,
	CLIF_COMPOSE_REPLY_ALL,
	CLIF_COMPOSE_FORWARD
};

/* Quoted-body cap, including prefixes and the truncation marker. */
#define CLIF_COMPOSE_QUOTE_MAX (64u * 1024u)

/* Template-expansion output cap. */
#define CLIF_COMPOSE_EXPAND_MAX (256u * 1024u)

/* Every generated header value refuses CR, LF, and NUL; draft rendering
 * strips them as a safety net. Attachments are canonical absolute paths
 * in attach order; the list is persisted as repeated draft headers. */
struct clif_compose {
	enum clif_compose_kind kind;
	char *from;
	char *to;
	char *cc;
	char *subject;
	char *in_reply_to;	/* "" when the source has no Message-ID */
	char *references;	/* "" when there is nothing to thread on */
	char *date;		/* RFC 5322, +0000 */
	char *body;		/* quoted source body, "" for a new message */
	char *attachments[CLIF_ATTACH_MAX];
	size_t attach_count;
	bool dirty;		/* set on open: unsent content would be lost */
};

void clif_compose_init(struct clif_compose *c);
void clif_compose_free(struct clif_compose *c);

/* Append one attachment path, copying it. The path must be an absolute,
 * bounded path whose basename passes clif_attach_outbound_name; no
 * filesystem access happens here. 0, or -1 with errno (EINVAL for a bad
 * path, E2BIG past CLIF_ATTACH_MAX, ENOMEM). */
int clif_compose_attach(struct clif_compose *c, const char *path);

/* Remove the most recently attached path. Returns 1 and copies its
 * basename into out (truncated, NUL-terminated) when out is not NULL;
 * 0 when the list is empty. */
int clif_compose_detach(struct clif_compose *c, char *out, size_t outlen);

/* A blank buffer addressed from `from` (NULL selects ""). now == 0
 * selects the current time. 0, or -1 with errno. */
int clif_compose_new(struct clif_compose *out, const char *from, time_t now);

/* Reply (reply_all selects reply-all) or forward quoted from `raw`,
 * which must hold headers and body. quote_prefix is prepended to every
 * quoted line (NULL selects "> "). A source with no quotable body
 * still succeeds with an empty quote. 0, or -1 with errno. */
int clif_compose_reply(struct clif_compose *out, const struct clif_raw *raw,
                       const char *from, bool reply_all, time_t now,
                       const char *quote_prefix);
int clif_compose_forward(struct clif_compose *out,
                         const struct clif_raw *raw, const char *from,
                         time_t now, const char *quote_prefix);

/* Expand {{From}}, {{Date}}, {{Subject}}, and {{Body}} in tmpl. Unknown
 * {{...}} placeholders and an unclosed {{ stay literal. Refuses
 * outputs over CLIF_COMPOSE_EXPAND_MAX. 0, or -1 with errno (E2BIG
 * on overflow, ENOMEM, EINVAL on misuse). */
int clif_compose_expand(const char *tmpl, const char *from, const char *date,
                        const char *subject, const char *quoted_body,
                        char **out);

/* Render now (0 selects the current time) as "Day, DD Mon YYYY
 * HH:MM:SS +0000". 0, or -1 with errno. */
int clif_compose_date(time_t now, char out[32]);

/* True when s is safe for a generated header value: no CR, LF, or NUL. */
bool clif_compose_header_ok(const char *s);

#endif
