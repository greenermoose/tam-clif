/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "state.h"

#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static size_t key_length(const char *filename)
{
	const char *flags = strstr(filename, ":2,");

	return flags ? (size_t)(flags - filename) : strlen(filename);
}

static bool message_matches(const char *key, const char *filename)
{
	size_t length = key_length(filename);

	return key && strlen(key) == length && memcmp(key, filename, length) == 0;
}

static const struct clif_message *find_message(const struct clif_mailbox *box,
                                               const char *name)
{
	if (!box || !name)
		return NULL;

	size_t length = key_length(name);
	for (size_t i = 0; i < box->message_count; i++) {
		const struct clif_message *message = &box->messages[i];

		if (key_length(message->filename) == length &&
		    memcmp(name, message->filename, length) == 0)
			return message;
	}
	return NULL;
}

static const struct clif_mailbox *find_mailbox(const struct clif_account *account,
                                               const char *id)
{
	for (size_t i = 0; account && id && i < account->mailbox_count; i++) {
		if (strcmp(account->mailboxes[i].id, id) == 0)
			return &account->mailboxes[i];
	}
	return NULL;
}

const struct clif_account *clif_state_account(const struct clif_state *state,
                                             const struct clif_snapshot *snapshot)
{
	for (size_t i = 0; state->account_id && i < snapshot->account_count; i++) {
		const struct clif_account *account = &snapshot->accounts[i];

		if (strcmp(state->account_id, account->id) == 0)
			return account;
	}
	return NULL;
}

const struct clif_mailbox *clif_state_mailbox(const struct clif_state *state,
                                             const struct clif_account *account)
{
	return find_mailbox(account, state->mailbox_id);
}

const struct clif_mailbox *clif_state_folder(const struct clif_state *state,
                                            const struct clif_account *account)
{
	return find_mailbox(account, state->folder_id);
}

static void clear_marks(struct clif_state *state)
{
	for (size_t i = 0; i < state->mark_count; i++)
		free(state->marks[i]);
	free(state->marks);
	state->marks = NULL;
	state->mark_count = 0;
}

static void clear_thread_toggles(struct clif_state *state)
{
	for (size_t i = 0; i < state->thread_toggle_count; i++)
		free(state->thread_toggles[i]);
	free(state->thread_toggles);
	state->thread_toggles = NULL;
	state->thread_toggle_count = 0;
}

void clif_state_free(struct clif_state *state)
{
	clear_marks(state);
	clear_thread_toggles(state);
	free(state->account_id);
	free(state->mailbox_id);
	free(state->folder_id);
	free(state->cursor_key);
	*state = (struct clif_state){0};
}

void clif_state_focus(struct clif_state *state, int step)
{
	int delta = step < 0 ? -1 : 1;

	state->focus = (enum clif_pane)
		(((int)state->focus + delta + CLIF_PANE_COUNT) % CLIF_PANE_COUNT);
}

int clif_state_reconcile(struct clif_state *state,
                         const struct clif_snapshot *snapshot)
{
	const struct clif_account *account = clif_state_account(state, snapshot);
	const struct clif_mailbox *box = clif_state_mailbox(state, account);
	const struct clif_mailbox *folder = clif_state_folder(state, account);
	bool keep_account = account != NULL;
	bool keep_box = box != NULL;
	bool keep_folder = folder != NULL;

	if (!account && snapshot->account_count)
		account = &snapshot->accounts[0];
	if (!box && account && account->mailbox_count)
		box = &account->mailboxes[0];
	if (!folder && box)
		folder = box;
	else if (!folder && account && account->mailbox_count)
		folder = &account->mailboxes[0];

	const struct clif_message *cursor =
		keep_box ? find_message(box, state->cursor_key) : NULL;
	bool keep_cursor = cursor != NULL;
	if (!cursor && box && box->message_count)
		cursor = &box->messages[0];

	char *account_id = !keep_account && account ? strdup(account->id) : NULL;
	char *mailbox_id = !keep_box && box ? strdup(box->id) : NULL;
	char *folder_id = !keep_folder && folder ? strdup(folder->id) : NULL;
	char *cursor_key = !keep_cursor && cursor
		? strndup(cursor->filename, key_length(cursor->filename)) : NULL;

	if ((!keep_account && account && !account_id) ||
	    (!keep_box && box && !mailbox_id) ||
	    (!keep_folder && folder && !folder_id) ||
	    (!keep_cursor && cursor && !cursor_key)) {
		free(account_id);
		free(mailbox_id);
		free(folder_id);
		free(cursor_key);
		return -1;
	}

	if (!keep_account) {
		free(state->account_id);
		state->account_id = account_id;
	}
	if (!keep_box) {
		free(state->mailbox_id);
		state->mailbox_id = mailbox_id;
		clear_marks(state);
		clear_thread_toggles(state);
		state->viewport_top = 0;
	}
	if (!keep_folder) {
		free(state->folder_id);
		state->folder_id = folder_id;
	}
	if (!keep_cursor) {
		free(state->cursor_key);
		state->cursor_key = cursor_key;
	}

	size_t kept = 0;
	for (size_t i = 0; i < state->mark_count; i++) {
		char *mark = state->marks[i];

		if (find_message(box, mark))
			state->marks[kept++] = mark;
		else
			free(mark);
	}
	state->mark_count = kept;

	size_t kept_toggles = 0;
	for (size_t i = 0; i < state->thread_toggle_count; i++) {
		char *key = state->thread_toggles[i];

		if (find_message(box, key))
			state->thread_toggles[kept_toggles++] = key;
		else
			free(key);
	}
	state->thread_toggle_count = kept_toggles;
	return 0;
}

int clif_state_set_cursor(struct clif_state *state,
                          const struct clif_snapshot *snapshot, const char *filename)
{
	const struct clif_mailbox *box =
		clif_state_mailbox(state, clif_state_account(state, snapshot));

	if (!find_message(box, filename))
		return -1;
	char *key = strndup(filename, key_length(filename));
	if (!key)
		return -1;
	free(state->cursor_key);
	state->cursor_key = key;
	return 0;
}

static size_t mark_index(const struct clif_state *state, const char *filename)
{
	for (size_t i = 0; i < state->mark_count; i++) {
		if (message_matches(state->marks[i], filename))
			return i;
	}
	return state->mark_count;
}

int clif_state_set_mark(struct clif_state *state,
                        const struct clif_snapshot *snapshot, const char *filename,
                        bool marked)
{
	const struct clif_mailbox *box =
		clif_state_mailbox(state, clif_state_account(state, snapshot));

	if (!find_message(box, filename))
		return -1;

	size_t index = mark_index(state, filename);
	if (index < state->mark_count) {
		if (!marked) {
			free(state->marks[index]);
			state->marks[index] = state->marks[--state->mark_count];
		}
		return 0;
	}
	if (!marked)
		return 0;

	if (state->mark_count == SIZE_MAX / sizeof *state->marks)
		return -1;
	char *key = strndup(filename, key_length(filename));
	if (!key)
		return -1;
	char **marks = realloc(state->marks, (state->mark_count + 1) * sizeof *marks);
	if (!marks) {
		free(key);
		return -1;
	}
	state->marks = marks;
	state->marks[state->mark_count++] = key;
	return 0;
}

size_t clif_state_cursor_index(const struct clif_state *state,
                               const struct clif_mailbox *box)
{
	for (size_t i = 0; box && i < box->message_count; i++) {
		if (message_matches(state->cursor_key, box->messages[i].filename))
			return i;
	}
	return box ? box->message_count : 0;
}

int clif_state_move_cursor(struct clif_state *state,
                           const struct clif_snapshot *snapshot, long step)
{
	const struct clif_mailbox *box =
		clif_state_mailbox(state, clif_state_account(state, snapshot));

	if (!box || box->message_count == 0)
		return 0;
	size_t last = box->message_count - 1;
	size_t at = clif_state_cursor_index(state, box);
	size_t to;
	if (at > last) {
		to = step == LONG_MAX ? last : 0;	/* no cursor yet */
	} else if (step < 0) {
		size_t up = step == LONG_MIN ? at : (size_t)-step;
		to = up >= at ? 0 : at - up;
	} else {
		size_t down = (size_t)step;
		to = down >= last - at ? last : at + down;
	}
	if (to == at)
		return 0;
	return clif_state_set_cursor(state, snapshot,
	                             box->messages[to].filename) == 0 ? 1 : -1;
}

size_t clif_state_folder_index(const struct clif_state *state,
                               const struct clif_account *account)
{
	for (size_t i = 0; account && state->folder_id &&
	     i < account->mailbox_count; i++) {
		if (strcmp(state->folder_id, account->mailboxes[i].id) == 0)
			return i;
	}
	return account ? account->mailbox_count : 0;
}

int clif_state_set_folder(struct clif_state *state,
                          const struct clif_snapshot *snapshot, const char *folder_id)
{
	const struct clif_account *account = clif_state_account(state, snapshot);

	if (!find_mailbox(account, folder_id))
		return -1;
	char *id = strdup(folder_id);
	if (!id)
		return -1;
	free(state->folder_id);
	state->folder_id = id;
	return 0;
}

int clif_state_move_folder(struct clif_state *state,
                           const struct clif_snapshot *snapshot, long step)
{
	const struct clif_account *account = clif_state_account(state, snapshot);

	if (!account || account->mailbox_count == 0)
		return 0;
	size_t last = account->mailbox_count - 1;
	size_t at = clif_state_folder_index(state, account);
	size_t to;
	if (at > last) {
		to = step == LONG_MAX ? last : 0;
	} else if (step < 0) {
		size_t up = step == LONG_MIN ? at : (size_t)-step;
		to = up >= at ? 0 : at - up;
	} else {
		size_t down = (size_t)step;
		to = down >= last - at ? last : at + down;
	}
	if (to == at)
		return 0;
	return clif_state_set_folder(state, snapshot,
	                             account->mailboxes[to].id) == 0 ? 1 : -1;
}

int clif_state_open_folder(struct clif_state *state,
                           const struct clif_snapshot *snapshot)
{
	const struct clif_account *account = clif_state_account(state, snapshot);
	const struct clif_mailbox *folder = clif_state_folder(state, account);

	if (!folder)
		return -1;
	if (state->mailbox_id && strcmp(state->mailbox_id, folder->id) == 0)
		return 0;
	char *id = strdup(folder->id);
	if (!id)
		return -1;
	free(state->mailbox_id);
	state->mailbox_id = id;
	clear_marks(state);
	clear_thread_toggles(state);
	state->viewport_top = 0;
	free(state->cursor_key);
	state->cursor_key = NULL;
	return 1;
}

void clif_state_ensure_viewport(struct clif_state *state,
                                const struct clif_mailbox *box, size_t shown)
{
	if (!state || !box || shown == 0)
		return;
	size_t at = clif_state_cursor_index(state, box);
	if (at >= box->message_count) {
		state->viewport_top = 0;
		return;
	}
	if (state->viewport_top > at)
		state->viewport_top = at;
	else if (at >= state->viewport_top + shown)
		state->viewport_top = at - shown + 1;
	if (box->message_count <= shown)
		state->viewport_top = 0;
	else if (state->viewport_top > box->message_count - shown)
		state->viewport_top = box->message_count - shown;
}

bool clif_state_at_cursor(const struct clif_state *state, const char *filename)
{
	return message_matches(state->cursor_key, filename);
}

bool clif_state_is_marked(const struct clif_state *state, const char *filename)
{
	return mark_index(state, filename) < state->mark_count;
}

static size_t thread_toggle_index(const struct clif_state *state,
                                  const char *filename)
{
	if (!state || !filename)
		return state ? state->thread_toggle_count : 0;
	for (size_t i = 0; i < state->thread_toggle_count; i++) {
		if (message_matches(state->thread_toggles[i], filename))
			return i;
	}
	return state->thread_toggle_count;
}

bool clif_state_is_collapsed(const struct clif_state *state,
                             const char *filename, bool default_collapsed)
{
	bool toggled = state &&
		thread_toggle_index(state, filename) < state->thread_toggle_count;

	return toggled ? !default_collapsed : default_collapsed;
}

int clif_state_set_collapsed(struct clif_state *state,
                             const struct clif_snapshot *snapshot,
                             const char *filename, bool collapsed,
                             bool default_collapsed)
{
	const struct clif_mailbox *box =
		clif_state_mailbox(state, clif_state_account(state, snapshot));
	bool want_toggled = collapsed != default_collapsed;

	if (!find_message(box, filename))
		return -1;

	size_t index = thread_toggle_index(state, filename);
	if (index < state->thread_toggle_count) {
		if (!want_toggled) {
			free(state->thread_toggles[index]);
			state->thread_toggles[index] =
				state->thread_toggles[--state->thread_toggle_count];
		}
		return 0;
	}
	if (!want_toggled)
		return 0;

	if (state->thread_toggle_count == SIZE_MAX / sizeof *state->thread_toggles)
		return -1;
	char *key = strndup(filename, key_length(filename));
	if (!key)
		return -1;
	char **toggles = realloc(state->thread_toggles,
	                         (state->thread_toggle_count + 1) * sizeof *toggles);
	if (!toggles) {
		free(key);
		return -1;
	}
	state->thread_toggles = toggles;
	state->thread_toggles[state->thread_toggle_count++] = key;
	return 0;
}

int clif_state_toggle_collapsed(struct clif_state *state,
                                const struct clif_snapshot *snapshot,
                                const char *filename)
{
	bool currently = clif_state_is_collapsed(state, filename, false);

	return clif_state_set_collapsed(state, snapshot, filename,
	                                !currently, false);
}
