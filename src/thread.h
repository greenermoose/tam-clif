/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: client-side JWZ-style threading and visible-row projection.
 *
 * Groups messages by Message-ID, References, In-Reply-To, and optional
 * Subject fallback. Cycles and broken references are detected and handled
 * safely without recursion. Collapse state lives in clif_state keyed by
 * stable Maildir identity; this tree is ephemeral view state.
 */
#ifndef TAM_CLIF_THREAD_H
#define TAM_CLIF_THREAD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <tam_time.h>

#include "state.h"

/* Maximum visual indentation depth for tree connectors. */
#define CLIF_THREAD_DEPTH_MAX 16u

struct clif_thread_input {
	size_t msg_index;
	const char *message_id;
	const char *in_reply_to;
	const char *references; /* NUL-separated IDs, oldest first */
	size_t ref_count;
	const char *subject;
	bool has_date;
	tam_instant_t date;
};

struct clif_thread_node {
	size_t msg_index;        /* index into clif_mailbox.messages */
	size_t root_node;        /* index in nodes[] of this thread's root */
	size_t depth;            /* 0 for thread root, 1+ for replies */
	size_t descendant_count; /* number of descendants under this node */
	bool is_last_sibling;
	uint32_t branch_mask;    /* ancestor continuation bars (bit d-1 for depth d) */
};

struct clif_thread_tree {
	struct clif_thread_node *nodes;
	size_t node_count;
	size_t *visible;         /* indices into nodes[] after collapse filtering */
	size_t visible_count;
	size_t cycles_broken;
	size_t broken_refs;
	bool default_collapsed;
	bool active;
};

void clif_thread_free(struct clif_thread_tree *tree);

/* Build a JWZ thread tree from in-memory header metadata. On failure, out is
 * untouched and -1 is returned. */
int clif_thread_build(const struct clif_thread_input *inputs, size_t count,
                      bool subject_fallback, struct clif_thread_tree *out);

/* Build a JWZ thread tree by reading header-only raw records from an open
 * Maildir mailbox descriptor. Reuses one heap-allocated clif_header. */
int clif_thread_build_maildir(int mailboxfd, const struct clif_mailbox *box,
                              bool subject_fallback,
                              struct clif_thread_tree *out);

/* Project tree->visible[] from tree->nodes[] using collapse state in state
 * and default_collapsed. Updates tree->default_collapsed. */
int clif_thread_project(struct clif_thread_tree *tree,
                        const struct clif_mailbox *box,
                        const struct clif_state *state,
                        bool default_collapsed);

/* Find the node index for a mailbox message index, or tree->node_count. */
size_t clif_thread_find_msg(const struct clif_thread_tree *tree,
                            size_t msg_index);

/* Find the visible row index of state->cursor_key, or tree->visible_count. */
size_t clif_thread_visible_index(const struct clif_thread_tree *tree,
                                 const struct clif_mailbox *box,
                                 const struct clif_state *state);

/* Format the display prefix for a visible row (e.g. "[+3] " for a collapsed
 * root, or UTF-8/ASCII tree connectors for replies). Returns bytes written
 * (excluding NUL). */
size_t clif_thread_prefix(const struct clif_thread_tree *tree,
                          size_t visible_row, bool collapsed, bool ascii,
                          char *buf, size_t buflen);

/* Same as clif_thread_prefix but for a node index (e.g. a filtered row
 * resolved with clif_thread_find_msg) instead of a visible row. */
size_t clif_thread_prefix_node(const struct clif_thread_tree *tree,
                               size_t node_index, bool collapsed, bool ascii,
                               char *buf, size_t buflen);

#endif
