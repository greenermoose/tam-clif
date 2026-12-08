/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: bounded incremental search and filter state (0.4.2).
 *
 * The matcher is a plain ASCII case-insensitive substring: no regex, no
 * index, no background work. Queries are bounded in length, per-message
 * file reads are capped, and match lists stop at a fixed size and report
 * the overflow instead of growing. All state here is ephemeral view
 * state on clif_session; cursor, marks and collapse state stay in
 * clif_state keyed by stable Maildir identity.
 */
#ifndef TAM_CLIF_SEARCH_H
#define TAM_CLIF_SEARCH_H

#include <stdbool.h>
#include <stddef.h>

#include "attach.h"

/* Longest query or :filter predicate, in bytes without the terminator. */
#define CLIF_SEARCH_QUERY_MAX 256u

/* Prompt buffer: a query, or an attachment path when attach is set. */
#define CLIF_SEARCH_INPUT_MAX CLIF_ATTACH_PATH_MAX

/* Most bytes of one message file scanned while matching (headers and
 * body together). */
#define CLIF_SEARCH_FILE_MAX (64u * 1024u)

/* Most matches kept for one search or filter; the rest is reported as
 * an overflow instead of stored. */
#define CLIF_SEARCH_HITS_MAX 4096u

struct clif_search {
	/* Prompt input mode: '/' or '\' types a search query, ':' types
	 * a command. Backslash direction is kept while typing. The
	 * sidebar flag types a folder search-by-name query instead of a
	 * message search; the applied folder filter lives on clif_sidebar. */
	bool typing;
	bool command;
	bool backward;
	bool sidebar;
	bool attach;		/* typing an outbound attachment path */
	char input[CLIF_SEARCH_INPUT_MAX + 1];
	size_t input_len;
	size_t input_cursor;
	/* Applied list search: matches hold mailbox message indices in
	 * display order; match_pos is the cursor's index into matches. */
	bool active;
	bool active_backward;
	char query[CLIF_SEARCH_QUERY_MAX + 1];
	size_t query_len;
	size_t *matches;
	size_t match_count;
	size_t match_pos;
	bool overflow;
	/* :filter virtual view: rows hold mailbox message indices in
	 * display order. */
	bool filter_active;
	char predicate[CLIF_SEARCH_QUERY_MAX + 1];
	size_t predicate_len;
	size_t *rows;
	size_t row_count;
	/* Pager search over the open message's rendered lines. */
	bool view_active;
	size_t *view_hits;
	size_t view_hit_count;
	size_t view_pos;
	/* One-shot status note (refusals, counts); shown in the status
	 * line until the next key. */
	char note[128];
};

void clif_search_init(struct clif_search *s);
void clif_search_free(struct clif_search *s);

/* Forget typing, matches and the filter together (mailbox switch). */
void clif_search_clear(struct clif_search *s);

/* Forget the applied search and the pager search, keeping the filter. */
void clif_search_clear_search(struct clif_search *s);

/* Forget the :filter virtual view, keeping the search. */
void clif_search_clear_filter(struct clif_search *s);

/* ASCII case-insensitive substring. An empty or NULL needle never
 * matches; NUL bytes compare literally. */
bool clif_search_match(const char *hay, size_t haylen, const char *needle,
                       size_t needlelen);

/* Validate a query or predicate: 0 when usable (empty is usable and
 * means no search), -1 with errno EINVAL when it is too long or holds
 * a NUL byte. */
int clif_search_validate(const char *q, size_t len);

/* Grow matches or rows by one slot. 0 on success, -1 with errno ENOMEM
 * on allocation failure. Callers enforce CLIF_SEARCH_HITS_MAX. */
int clif_search_push(size_t **list, size_t *count, size_t value);

#endif
