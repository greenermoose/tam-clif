/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "state.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

static int failures;

#define CHECK(cond) do { \
	if (!(cond)) { \
		fprintf(stderr, "%s:%d: CHECK failed: %s\n", \
		        __FILE__, __LINE__, #cond); \
		failures++; \
	} \
} while (0)

static void test_focus(void)
{
	struct clif_state state = {0};

	CHECK(state.focus == CLIF_PANE_TABS);
	for (int i = 1; i < CLIF_PANE_COUNT; i++) {
		clif_state_focus(&state, 1);
		CHECK(state.focus == (enum clif_pane)i);
	}
	clif_state_focus(&state, 1);
	CHECK(state.focus == CLIF_PANE_TABS);
	clif_state_focus(&state, -1);
	CHECK(state.focus == CLIF_PANE_PROMPT);
}

static void test_rescan(void)
{
	const struct clif_message shared[] = {{ "marked", "Other copy" }};
	const struct clif_mailbox work[] = {{ "inbox", "Inbox", shared, 1 }};
	const struct clif_account other = { "work", "Work", work, 1, NULL };
	char account_id[] = "personal";
	char box_id[] = "inbox";
	char cursor_name[] = "cursor";
	char mark_name[] = "marked";
	const struct clif_message original[] = {
		{ "first", "First" }, { cursor_name, "Cursor" },
		{ mark_name, "Keep this mark" }, { "gone", "Remove this mark" },
	};
	const struct clif_mailbox orig_boxes[] = {{ box_id, "Inbox", original, 4 }};
	const struct clif_account orig_accounts[] = {
		{ account_id, "Personal", orig_boxes, 1, NULL }, other
	};
	const struct clif_snapshot initial = { orig_accounts, 2 };
	struct clif_state state = {0};

	CHECK(clif_state_reconcile(&state, &initial) == 0);
	CHECK(clif_state_at_cursor(&state, "first"));
	CHECK(clif_state_set_cursor(&state, &initial, cursor_name) == 0);
	CHECK(clif_state_set_mark(&state, &initial, mark_name, true) == 0);
	CHECK(clif_state_set_mark(&state, &initial, "marked:2,S", true) == 0);
	CHECK(state.mark_count == 1);
	CHECK(clif_state_set_mark(&state, &initial, "gone", true) == 0);
	CHECK(clif_state_set_mark(&state, &initial, "absent", true) == -1);
	CHECK(clif_state_set_cursor(&state, &initial, "absent") == -1);
	clif_state_focus(&state, 1);
	clif_state_focus(&state, 1);

	/* The old storage can change before the replacement is reconciled. */
	account_id[0] = box_id[0] = cursor_name[0] = mark_name[0] = '\0';

	const struct clif_message rebuilt[] = {
		{ "marked:2,F", "Still marked" }, { "inserted", "New message" },
		{ "cursor:2,S", "Keep the cursor here" }, { "first", "First moved" },
	};
	const struct clif_mailbox boxes[] = {
		{ "archive", "Archive", shared, 1 }, { "inbox", "Inbox", rebuilt, 4 },
	};
	const struct clif_account accounts[] = {
		other, { "personal", "Personal", boxes, 2, NULL },
	};
	const struct clif_snapshot reordered = { accounts, 2 };

	CHECK(clif_state_reconcile(&state, &reordered) == 0);
	CHECK(clif_state_account(&state, &reordered) == &accounts[1]);
	CHECK(clif_state_mailbox(&state, &accounts[1]) == &boxes[1]);
	CHECK(clif_state_at_cursor(&state, "cursor:2,S"));
	CHECK(clif_state_is_marked(&state, "marked:2,F"));
	CHECK(!clif_state_is_marked(&state, "gone"));
	CHECK(state.mark_count == 1 && state.focus == CLIF_PANE_MESSAGES);

	const struct clif_mailbox remaining[] = {
		{ "inbox", "Inbox", shared, 1 }, { "archive", "Archive", shared, 1 },
	};
	const struct clif_account reduced[] = {
		{ "personal", "Personal", remaining, 2, NULL },
	};
	const struct clif_snapshot missing_cursor = { reduced, 1 };
	CHECK(clif_state_reconcile(&state, &missing_cursor) == 0);
	CHECK(clif_state_at_cursor(&state, "marked"));
	CHECK(clif_state_is_marked(&state, "marked"));
	CHECK(clif_state_set_mark(&state, &missing_cursor, "marked", false) == 0);
	CHECK(!clif_state_is_marked(&state, "marked"));
	CHECK(clif_state_set_mark(&state, &missing_cursor, "marked", true) == 0);

	const struct clif_account no_inbox[] = {
		{ "personal", "Personal", &remaining[1], 1, NULL },
	};
	const struct clif_snapshot missing_box = { no_inbox, 1 };
	CHECK(clif_state_reconcile(&state, &missing_box) == 0);
	CHECK(clif_state_mailbox(&state, &no_inbox[0]) == &remaining[1]);
	CHECK(clif_state_at_cursor(&state, "marked"));
	CHECK(!clif_state_is_marked(&state, "marked"));

	CHECK(clif_state_reconcile(&state, &missing_cursor) == 0);
	CHECK(clif_state_mailbox(&state, &reduced[0]) == &remaining[1]);

	/* Check an account change even when the new account has matching IDs. */
	CHECK(clif_state_reconcile(&state, &reordered) == 0);
	CHECK(clif_state_reconcile(&state, &missing_box) == 0);
	CHECK(clif_state_reconcile(&state, &missing_cursor) == 0);
	const struct clif_account inbox_only = { "personal", "Personal", remaining, 1, NULL };
	const struct clif_snapshot only_inbox = { &inbox_only, 1 };
	CHECK(clif_state_reconcile(&state, &only_inbox) == 0);
	CHECK(clif_state_set_mark(&state, &only_inbox, "marked", true) == 0);
	const struct clif_snapshot missing_account = { &other, 1 };
	CHECK(clif_state_reconcile(&state, &missing_account) == 0);
	CHECK(clif_state_account(&state, &missing_account) == &other);
	CHECK(clif_state_at_cursor(&state, "marked"));
	CHECK(!clif_state_is_marked(&state, "marked"));

	const struct clif_snapshot empty = {0};
	CHECK(clif_state_reconcile(&state, &empty) == 0);
	CHECK(!state.account_id && !state.mailbox_id && !state.cursor_key);
	CHECK(state.mark_count == 0 && state.focus == CLIF_PANE_MESSAGES);
	clif_state_free(&state);
}

static void test_move(void)
{
	static const char *const names[] = { "m0", "m1:2,S", "m2", "m3", "m4" };
	struct clif_message messages[5];
	for (size_t i = 0; i < 5; i++)
		messages[i] = (struct clif_message){ names[i], names[i] };
	const struct clif_mailbox boxes[] = {{ "inbox", "Inbox", messages, 5 }};
	const struct clif_mailbox empty_box[] = {{ "inbox", "Inbox", NULL, 0 }};
	const struct clif_account accounts[] = {{ "a", "A", boxes, 1, NULL }};
	const struct clif_account empty_acct[] = {{ "a", "A", empty_box, 1, NULL }};
	const struct clif_snapshot snapshot = { accounts, 1 };
	const struct clif_snapshot empty = { empty_acct, 1 };
	struct clif_state state = {0};

	CHECK(clif_state_reconcile(&state, &snapshot) == 0);
	CHECK(clif_state_cursor_index(&state, &boxes[0]) == 0);
	CHECK(clif_state_move_cursor(&state, &snapshot, -1) == 0);
	CHECK(clif_state_move_cursor(&state, &snapshot, 1) == 1);
	CHECK(clif_state_at_cursor(&state, "m1:2,RS"));
	CHECK(clif_state_move_cursor(&state, &snapshot, 2) == 1);
	CHECK(clif_state_cursor_index(&state, &boxes[0]) == 3);
	CHECK(clif_state_move_cursor(&state, &snapshot, 10) == 1);
	CHECK(clif_state_at_cursor(&state, "m4"));
	CHECK(clif_state_move_cursor(&state, &snapshot, 1) == 0);
	CHECK(clif_state_move_cursor(&state, &snapshot, LONG_MIN) == 1);
	CHECK(clif_state_at_cursor(&state, "m0"));
	CHECK(clif_state_move_cursor(&state, &snapshot, LONG_MAX) == 1);
	CHECK(clif_state_at_cursor(&state, "m4"));
	CHECK(clif_state_move_cursor(&state, &snapshot, -3) == 1);
	CHECK(clif_state_at_cursor(&state, "m1"));
	CHECK(clif_state_move_cursor(&state, &snapshot, -3) == 1);
	CHECK(clif_state_at_cursor(&state, "m0"));
	clif_state_free(&state);

	CHECK(clif_state_reconcile(&state, &empty) == 0);
	CHECK(clif_state_move_cursor(&state, &empty, 1) == 0);
	CHECK(clif_state_cursor_index(&state, &empty_box[0]) == 0);
	clif_state_free(&state);
}

static void test_folder_and_viewport(void)
{
	static const char *const names[] = { "m0", "m1", "m2", "m3", "m4" };
	struct clif_message messages[5];
	for (size_t i = 0; i < 5; i++)
		messages[i] = (struct clif_message){ names[i], names[i] };
	const struct clif_mailbox boxes[] = {
		{ ".", "INBOX", messages, 5 },
		{ ".Lists", "Lists", NULL, 0 },
		{ ".Trash", "Trash", NULL, 0 },
	};
	const struct clif_account accounts[] = {{ "a", "A", boxes, 3, NULL }};
	const struct clif_snapshot snapshot = { accounts, 1 };
	struct clif_state state = {0};

	CHECK(clif_state_reconcile(&state, &snapshot) == 0);
	CHECK(state.folder_id && strcmp(state.folder_id, ".") == 0);
	CHECK(state.mailbox_id && strcmp(state.mailbox_id, ".") == 0);
	CHECK(state.viewport_top == 0);

	CHECK(clif_state_move_folder(&state, &snapshot, 1) == 1);
	CHECK(strcmp(state.folder_id, ".Lists") == 0);
	CHECK(strcmp(state.mailbox_id, ".") == 0);
	CHECK(clif_state_folder_index(&state, &accounts[0]) == 1);
	CHECK(clif_state_move_folder(&state, &snapshot, LONG_MAX) == 1);
	CHECK(strcmp(state.folder_id, ".Trash") == 0);
	CHECK(clif_state_move_folder(&state, &snapshot, LONG_MIN) == 1);
	CHECK(strcmp(state.folder_id, ".") == 0);

	CHECK(clif_state_set_folder(&state, &snapshot, ".Lists") == 0);
	CHECK(clif_state_open_folder(&state, &snapshot) == 1);
	CHECK(strcmp(state.mailbox_id, ".Lists") == 0);
	CHECK(state.cursor_key == NULL && state.viewport_top == 0);
	CHECK(clif_state_open_folder(&state, &snapshot) == 0);

	CHECK(clif_state_set_folder(&state, &snapshot, ".") == 0);
	CHECK(clif_state_open_folder(&state, &snapshot) == 1);
	CHECK(clif_state_reconcile(&state, &snapshot) == 0);
	CHECK(clif_state_set_cursor(&state, &snapshot, "m4") == 0);
	clif_state_ensure_viewport(&state, &boxes[0], 3);
	CHECK(state.viewport_top == 2);
	clif_state_ensure_viewport(&state, &boxes[0], 10);
	CHECK(state.viewport_top == 0);
	clif_state_free(&state);
}

static void test_collapse_state(void)
{
	const struct clif_message m1[] = {
		{ "100.a:2,S", "A" },
		{ "200.b:2,S", "B" },
	};
	const struct clif_message m2[] = {
		{ "100.a:2,FS", "A" },
	};
	const struct clif_mailbox boxes1[] = {
		{ ".", "INBOX", m1, 2 },
		{ ".Other", "Other", NULL, 0 },
	};
	const struct clif_mailbox boxes2[] = {
		{ ".", "INBOX", m2, 1 },
		{ ".Other", "Other", NULL, 0 },
	};
	const struct clif_account acc1[] = {{ "a", "A", boxes1, 2, NULL }};
	const struct clif_account acc2[] = {{ "a", "A", boxes2, 2, NULL }};
	const struct clif_snapshot snap1 = { acc1, 1 };
	const struct clif_snapshot snap2 = { acc2, 1 };
	struct clif_state state = { 0 };

	CHECK(clif_state_reconcile(&state, &snap1) == 0);
	CHECK(!clif_state_is_collapsed(&state, "100.a:2,S", false));
	CHECK(clif_state_is_collapsed(&state, "100.a:2,S", true));
	CHECK(clif_state_toggle_collapsed(&state, &snap1, "100.a:2,S") == 0);
	CHECK(clif_state_toggle_collapsed(&state, &snap1, "200.b:2,S") == 0);
	CHECK(clif_state_is_collapsed(&state, "100.a:2,S", false));
	CHECK(clif_state_set_collapsed(&state, &snap1, "missing", true, false) < 0);

	/* Rescan: 100.a renamed flags (kept), 200.b deleted (pruned). */
	CHECK(clif_state_reconcile(&state, &snap2) == 0);
	CHECK(clif_state_is_collapsed(&state, "100.a:2,FS", false));
	CHECK(!clif_state_is_collapsed(&state, "200.b:2,S", false));
	CHECK(state.thread_toggle_count == 1);

	/* Switching folders clears collapse toggles. */
	CHECK(clif_state_set_folder(&state, &snap2, ".Other") == 0);
	CHECK(clif_state_open_folder(&state, &snap2) == 1);
	CHECK(state.thread_toggle_count == 0);
	clif_state_free(&state);
}

int main(void)
{
	test_focus();
	test_rescan();
	test_move();
	test_folder_and_viewport();
	test_collapse_state();
	if (failures)
		return 1;
	puts("test_state: focus, cursor/folder moves, viewport and stable "
	     "selections across rescans passed");
	return 0;
}
