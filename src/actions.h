/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: undoable bulk Maildir actions (0.4.3).
 *
 * One user action (bulk flag toggle, archive, trash) records every
 * message it renamed as a before/after location pair. Undo walks the
 * batch backward, redo walks it forward. Flag changes are same-box
 * renames; archive and trash are cross-box renames; both use the one
 * confined move_as helper below so no path ever escapes the account
 * tree. Raw bytes stay authoritative: only renames are recorded.
 */
#ifndef TAM_CLIF_ACTIONS_H
#define TAM_CLIF_ACTIONS_H

#include <stddef.h>

/* Cap one bulk action and the undo/redo depth so a runaway mark-all
 * cannot grow memory without bound. Overflow drops the oldest batch. */
#define CLIF_ACTION_MSGS_MAX 1024
#define CLIF_ACTION_DEPTH_MAX 32

struct clif_action_msg {
	char *from_box;
	char *to_box;
	char *before;
	char *after;
};

struct clif_action {
	struct clif_action_msg *msgs;
	size_t count;
};

struct clif_actions {
	struct clif_action *undo;
	size_t undo_count;
	struct clif_action *redo;
	size_t redo_count;
};

void clif_actions_init(struct clif_actions *a);
void clif_actions_free(struct clif_actions *a);
/* Drop both stacks (mailbox switch). */
void clif_actions_clear(struct clif_actions *a);
/* Push takes ownership of act on success and clears the redo stack.
 * 0 on success, -1 on allocation failure (act freed). */
int clif_actions_push(struct clif_actions *a, struct clif_action *act);
/* Pop into out (caller owns); -1 when the stack is empty. */
int clif_actions_pop_undo(struct clif_actions *a, struct clif_action *out);
int clif_actions_pop_redo(struct clif_actions *a, struct clif_action *out);
void clif_action_free(struct clif_action *act);
/* Stage a fully applied batch on the redo stack (undo hands off). */
int clif_actions_stage_redo(struct clif_actions *a, struct clif_action *act);
/* Stage a fully applied batch back on the undo stack (redo hands back). */
int clif_actions_stage_undo(struct clif_actions *a, struct clif_action *act);

/* Rename from_name to to_name between two open mailboxes, preserving
 * the destination Maildir subdir convention (names with ":2," land in
 * cur/, the rest in new/). fromfd and tofd may be the same box.
 * Writes the final basename into out when out is not NULL.
 * Collision in the destination fails with EEXIST; nothing moves then.
 * Unsafe names fail with EINVAL before any directory is touched. */
int clif_action_move_as(int fromfd, int tofd, const char *from_name,
                        const char *to_name, char *out, size_t outlen);

#endif
