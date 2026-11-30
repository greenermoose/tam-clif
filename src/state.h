/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef TAM_CLIF_STATE_H
#define TAM_CLIF_STATE_H

#include <stdbool.h>
#include <stddef.h>

enum clif_pane {
	CLIF_PANE_TABS = 0,
	CLIF_PANE_FOLDERS,
	CLIF_PANE_MESSAGES,
	CLIF_PANE_PROMPT,
	CLIF_PANE_COUNT
};

/* Snapshots supply borrowed, immutable records in display order. IDs are
 * nonempty and unique among siblings. Message names are Maildir basenames
 * with or without the :2, flags suffix. Labels are display-ready text. */
struct clif_message {
	const char *filename;
	const char *label;
};

struct clif_mailbox {
	const char *id;
	const char *label;
	const struct clif_message *messages;
	size_t message_count;
};

struct clif_account {
	const char *id;
	const char *label;
	const struct clif_mailbox *mailboxes;
	size_t mailbox_count;
	/* Configured Maildir++ root (owned with the account), or NULL. */
	const char *maildir;
};

struct clif_snapshot {
	const struct clif_account *accounts;
	size_t account_count;
};

/* Zero-initialize before use. Only this state owns its keys and marks. */
struct clif_state {
	enum clif_pane focus;
	char *account_id;
	char *mailbox_id;
	char *cursor_key;
	char **marks;
	size_t mark_count;
};

void clif_state_free(struct clif_state *state);
void clif_state_focus(struct clif_state *state, int step);

/* Reconcile a complete snapshot. On allocation failure, leave state intact. */
int clif_state_reconcile(struct clif_state *state,
                         const struct clif_snapshot *snapshot);
const struct clif_account *clif_state_account(const struct clif_state *state,
                                             const struct clif_snapshot *snapshot);
const struct clif_mailbox *clif_state_mailbox(const struct clif_state *state,
                                             const struct clif_account *account);

/* Set the cursor or a mark for a message in the active mailbox. Return -1
 * if it is missing or allocation fails. */
int clif_state_set_cursor(struct clif_state *state,
                          const struct clif_snapshot *snapshot, const char *filename);
int clif_state_set_mark(struct clif_state *state,
                        const struct clif_snapshot *snapshot, const char *filename,
                        bool marked);
/* Move the cursor `step` messages in the active mailbox (negative: up),
 * stopping at either end; LONG_MIN or LONG_MAX jump to an end. 1 when it
 * moved, 0 when it could not, -1 on allocation failure (cursor kept). */
int clif_state_move_cursor(struct clif_state *state,
                           const struct clif_snapshot *snapshot, long step);
/* The cursor's row in box, or box->message_count when it has none. */
size_t clif_state_cursor_index(const struct clif_state *state,
                               const struct clif_mailbox *box);
bool clif_state_at_cursor(const struct clif_state *state, const char *filename);
bool clif_state_is_marked(const struct clif_state *state, const char *filename);

#endif
