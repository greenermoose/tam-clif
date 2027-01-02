/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: terminal session and input.
 *
 * The loop follows libtam's terminal pattern: wait with tam_tty_read, feed
 * bytes to tam_key, release timed-out escapes with tam_key_timeout, and
 * let tam_tty close every mode it enabled. Input routes through the intent
 * dispatch table and context guards in intent.c; binds.ini arrives in P6.
 */
#include "session.h"

#include "accounts.h"
#include "binds.h"
#include "draft.h"
#include "header.h"
#include "maildir.h"

#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <tam_uni.h>
#include <unistd.h>

#ifndef TAM_CLIF_VERSION
#define TAM_CLIF_VERSION "unknown"
#endif

/* Defined further below; declared here for the session paths that run
 * before the 0.4.2 search block. */
static size_t shown_rows(const struct clif_session *s);
static void ensure_viewport(struct clif_session *s,
                            const struct clif_mailbox *box);
static void describe_visible(struct clif_session *s);
static size_t list_count(const struct clif_session *s,
                         const struct clif_mailbox *box);
static size_t list_msg_index(const struct clif_session *s,
                             const struct clif_mailbox *box, size_t row);
static size_t cursor_row(const struct clif_session *s,
                         const struct clif_mailbox *box);
static void search_note(struct clif_session *s, const char *msg);
static void recompute_view_search(struct clif_session *s);
static void research_after_refresh(struct clif_session *s);

static const struct clif_message demo_messages[] = {
	{ "welcome", "2026-11-29  Welcome to tam-clif" },
	{ "scanning", "2026-11-28  Maildir scanning comes next" },
	{ "panes", "2026-11-27  Four panes, no mail read" },
	{ "placeholder", "2026-11-26  Placeholder data only" },
};

static const struct clif_mailbox demo_mailboxes[] = {
	{ "inbox", "INBOX", demo_messages, sizeof demo_messages / sizeof demo_messages[0] },
	{ "drafts", "Drafts", NULL, 0 },
	{ "sent", "Sent", NULL, 0 },
	{ "archive", "Archive", NULL, 0 },
	{ "trash", "Trash", NULL, 0 },
};

static const struct clif_account demo_accounts[] = {
	{ "personal", "personal", demo_mailboxes,
	  sizeof demo_mailboxes / sizeof demo_mailboxes[0], NULL },
	{ "work", "work", NULL, 0, NULL },
};

static const struct clif_snapshot demo_snapshot = {
	demo_accounts, sizeof demo_accounts / sizeof demo_accounts[0]
};

static void set_err(char *err, size_t errlen, const char *fmt, ...)
	TAM_PRINTF(3, 4);

static void set_err(char *err, size_t errlen, const char *fmt, ...)
{
	if (!err || errlen == 0)
		return;
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(err, errlen, fmt, ap);
	va_end(ap);
}

struct clif_display clif_display_detect(const struct clif_config *cfg,
                                        const char *term,
                                        const char *no_color, int colors,
                                        bool sync_output)
{
	struct clif_display d = { false, false, false };
	bool plain_term = term != NULL &&
		(strcasecmp(term, "linux") == 0 || strcasecmp(term, "dumb") == 0);
	bool no_color_set = no_color != NULL && no_color[0] != '\0';

	if (!cfg)
		return d;

	switch (cfg->ui.ascii) {
	case CLIF_ASCII_YES:
		d.ascii = true;
		break;
	case CLIF_ASCII_NO:
		d.ascii = false;
		break;
	default:
		d.ascii = plain_term || no_color_set;
		break;
	}
	d.color = !no_color_set && colors > 0;
	d.sync_output = sync_output;
	return d;
}

void clif_session_init(struct clif_session *s, const struct clif_config *cfg,
                       const char *term, const char *no_color)
{
	memset(s, 0, sizeof *s);
	s->cfg = cfg;
	tam_key_init(&s->keys);
	s->display = clif_display_detect(cfg, term, no_color, 0, false);
	clif_layout_compute(&s->layout, 24, 80, cfg);
	clif_view_init(&s->view);
	clif_search_init(&s->search);
	clif_sidebar_init(&s->sidebar);
	clif_actions_init(&s->actions);
	clif_keymap_init(&s->keymap);
	clif_compose_init(&s->compose);
	s->compose_open = false;
	s->running = true;
	s->need_draw = true;
	s->clear_screen = true;
	clif_sync_init(&s->sync);
}

void clif_session_free(struct clif_session *s)
{
	if (!s)
		return;
	clif_filter_cancel(s->filter);
	s->filter = NULL;
	clif_sync_stop(&s->sync);
	tam_loop_free(s->loop);
	s->loop = NULL;
	if (s->tui) {
		tam_tui_close(s->tui);
		s->tui = NULL;
	}
	if (s->tui_actions) {
		tam_tui_actions_free(s->tui_actions);
		s->tui_actions = NULL;
	}
	clif_thread_free(&s->threads);
	clif_view_close(&s->view);
	clif_search_free(&s->search);
	clif_sidebar_free(&s->sidebar);
	clif_actions_free(&s->actions);
	clif_keymap_free(&s->keymap);
	clif_compose_free(&s->compose);
	s->compose_open = false;
	clif_state_free(&s->state);
}

static int view_cols(const struct clif_session *s)
{
	return clif_ui_view_cols(s);
}

/* Open the cursor message in the embedded pager. */
static int open_message(struct clif_session *s)
{
	const struct clif_account *account;
	const struct clif_mailbox *box;
	const struct clif_message *msg = NULL;
	int rootfd = -1, boxfd = -1;
	int rc = -1;

	if (!s->snapshot || !s->state.cursor_key || !s->cfg)
		return -1;
	account = clif_state_account(&s->state, s->snapshot);
	box = clif_state_mailbox(&s->state, account);
	if (!account || !account->maildir || !box)
		return -1;
	for (size_t i = 0; i < box->message_count; i++) {
		if (clif_state_at_cursor(&s->state, box->messages[i].filename)) {
			msg = &box->messages[i];
			break;
		}
	}
	if (!msg)
		return -1;
	rootfd = clif_maildir_open_root(account->maildir);
	if (rootfd < 0)
		return -1;
	boxfd = clif_maildir_open(rootfd, box->id);
	if (boxfd < 0)
		goto done;
	rc = clif_view_open(&s->view, boxfd, msg->filename, s->cfg,
	                    view_cols(s));
	if (rc == 0 && s->search.active)
		recompute_view_search(s);
done:
	{
		int saved = errno;
		if (boxfd >= 0)
			close(boxfd);
		if (rootfd >= 0)
			close(rootfd);
		errno = saved;
	}
	return rc;
}

static void close_view(struct clif_session *s)
{
	struct clif_search *se = &s->search;

	clif_view_close(&s->view);
	free(se->view_hits);
	se->view_hits = NULL;
	se->view_hit_count = 0;
	se->view_pos = 0;
	se->view_active = false;
}

/* Rows the message pane shows, for a page step and visible describe. */
static size_t shown_rows(const struct clif_session *s)
{
	return clif_ui_shown_rows(s);
}

static long page_rows(const struct clif_session *s)
{
	return (long)shown_rows(s);
}

static void ensure_viewport(struct clif_session *s,
                            const struct clif_mailbox *box)
{
	size_t shown = shown_rows(s);

	if (!box || shown == 0)
		return;
	if (!s->threads.active && !s->search.filter_active &&
	    !clif_sidebar_view_active(&s->sidebar)) {
		clif_state_ensure_viewport(&s->state, box, shown);
		return;
	}
	size_t total = list_count(s, box);
	size_t at = cursor_row(s, box);
	if (at >= total) {
		s->state.viewport_top = 0;
		return;
	}
	if (s->state.viewport_top > at)
		s->state.viewport_top = at;
	else if (at >= s->state.viewport_top + shown)
		s->state.viewport_top = at - shown + 1;
	if (total <= shown)
		s->state.viewport_top = 0;
	else if (s->state.viewport_top > total - shown)
		s->state.viewport_top = total - shown;
}

static int move_message_cursor(struct clif_session *s, long step)
{
	if (!s->threads.active && !s->search.filter_active &&
	    !clif_sidebar_view_active(&s->sidebar))
		return clif_state_move_cursor(&s->state, s->snapshot, step);

	const struct clif_account *account =
		clif_state_account(&s->state, s->snapshot);
	const struct clif_mailbox *box = clif_state_mailbox(&s->state, account);
	size_t total, last, at, to, mi;

	if (!box || (total = list_count(s, box)) == 0)
		return 0;
	last = total - 1;
	at = cursor_row(s, box);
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
	mi = list_msg_index(s, box, to);
	if (mi >= box->message_count)
		return 0;
	return clif_state_set_cursor(&s->state, s->snapshot,
	                             box->messages[mi].filename) == 0 ? 1 : -1;
}

/* Describe labels for the visible message window under the open mailbox. */
static void describe_visible(struct clif_session *s)
{
	const struct clif_account *account;
	const struct clif_mailbox *box;
	struct clif_message *messages;
	int rootfd = -1, boxfd = -1;

	if (!s->snapshot)
		return;
	account = clif_state_account(&s->state, s->snapshot);
	box = clif_state_mailbox(&s->state, account);
	if (!account || !account->maildir || !box || box->message_count == 0)
		return;
	ensure_viewport(s, box);
	messages = (struct clif_message *)box->messages;
	rootfd = clif_maildir_open_root(account->maildir);
	if (rootfd < 0)
		return;
	boxfd = clif_maildir_open(rootfd, box->id);
	if (boxfd >= 0) {
		if (s->threads.active || s->search.filter_active ||
		    clif_sidebar_view_active(&s->sidebar)) {
			size_t shown = shown_rows(s);
			size_t start = s->state.viewport_top;
			size_t total = list_count(s, box);
			if (start < total) {
				size_t avail = total - start;
				if (shown > avail)
					shown = avail;
				size_t *indices = tam_reallocarray(NULL, shown,
				                                   sizeof *indices);
				if (indices) {
					for (size_t i = 0; i < shown; i++)
						indices[i] = list_msg_index(
							s, box, start + i);
					(void)clif_maildir_describe_indices(
						boxfd, messages, box->message_count,
						indices, shown);
					free(indices);
				}
			}
		} else {
			(void)clif_maildir_describe(boxfd, messages,
			                            box->message_count,
			                            s->state.viewport_top,
			                            shown_rows(s));
		}
		close(boxfd);
	}
	close(rootfd);
}

int clif_session_refresh_threads(struct clif_session *s)
{
	const struct clif_account *account;
	const struct clif_mailbox *box;
	int rootfd = -1, boxfd = -1;
	int rc = 0;

	if (!s || !s->snapshot || !s->cfg || !s->cfg->messages.threads) {
		if (s)
			clif_thread_free(&s->threads);
		return 0;
	}
	account = clif_state_account(&s->state, s->snapshot);
	box = clif_state_mailbox(&s->state, account);
	if (!account || !account->maildir || !box) {
		clif_thread_free(&s->threads);
		return 0;
	}

	rootfd = clif_maildir_open_root(account->maildir);
	if (rootfd < 0) {
		clif_thread_free(&s->threads);
		return -1;
	}
	boxfd = clif_maildir_open(rootfd, box->id);
	if (boxfd < 0) {
		clif_thread_free(&s->threads);
		rc = -1;
		goto done;
	}
	rc = clif_thread_build_maildir(boxfd, box, true, &s->threads);
	if (rc == 0) {
		(void)clif_thread_project(&s->threads, box, &s->state,
		                          s->cfg->messages.threads_collapsed);
		/* If default_collapsed hid the cursor, snap it to its root. */
		if (s->threads.visible_count > 0 &&
		    clif_thread_visible_index(&s->threads, box, &s->state) >=
		        s->threads.visible_count) {
			size_t mi = clif_state_cursor_index(&s->state, box);
			size_t ni = clif_thread_find_msg(&s->threads, mi);
			size_t target_mi;
			if (ni < s->threads.node_count)
				target_mi = s->threads.nodes[s->threads.nodes[ni].root_node]
					.msg_index;
			else
				target_mi = s->threads.nodes[s->threads.visible[0]].msg_index;
			if (target_mi < box->message_count)
				(void)clif_state_set_cursor(&s->state, s->snapshot,
				                            box->messages[target_mi].filename);
		}
		research_after_refresh(s);
	}

done:
	{
		int saved = errno;
		if (boxfd >= 0)
			close(boxfd);
		if (rootfd >= 0)
			close(rootfd);
		errno = saved;
	}
	return rc;
}

static int toggle_thread(struct clif_session *s)
{
	const struct clif_account *account;
	const struct clif_mailbox *box;
	size_t mi, ni, root_ni;
	const struct clif_thread_node *root;
	const char *root_file;

	if (!s->snapshot || !s->cfg || !s->threads.active)
		return 0;
	account = clif_state_account(&s->state, s->snapshot);
	box = clif_state_mailbox(&s->state, account);
	if (!box || box->message_count == 0)
		return 0;
	mi = clif_state_cursor_index(&s->state, box);
	ni = clif_thread_find_msg(&s->threads, mi);
	if (ni >= s->threads.node_count)
		return 0;
	root_ni = s->threads.nodes[ni].root_node;
	root = &s->threads.nodes[root_ni];
	if (root->descendant_count == 0 || root->msg_index >= box->message_count)
		return 0;

	root_file = box->messages[root->msg_index].filename;
	if (clif_state_toggle_collapsed(&s->state, s->snapshot, root_file) < 0)
		return -1;
	(void)clif_thread_project(&s->threads, box, &s->state,
	                          s->cfg->messages.threads_collapsed);
	if (clif_thread_visible_index(&s->threads, box, &s->state) >=
	    s->threads.visible_count)
		(void)clif_state_set_cursor(&s->state, s->snapshot, root_file);
	research_after_refresh(s);
	ensure_viewport(s, box);
	describe_visible(s);
	return 1;
}

/* ---- 0.4.3 multi-select and undoable Maildir actions ---- */

static void free_names(char **names, size_t count)
{
	if (!names)
		return;
	for (size_t i = 0; i < count; i++)
		free(names[i]);
	free(names);
}

/* Copy the bulk-action targets in view order: every marked message, or
 * the cursor message when nothing is marked. Returns the count, or -1
 * on allocation failure. The caller frees each entry and the vector. */
static int resolve_targets(struct clif_session *s,
                           const struct clif_mailbox *box, char ***out)
{
	size_t total, marked = 0, kept = 0, mi;
	char **names = NULL;

	*out = NULL;
	if (!box || box->message_count == 0)
		return 0;
	total = list_count(s, box);
	for (size_t i = 0; i < total; i++) {
		mi = list_msg_index(s, box, i);
		if (mi < box->message_count &&
		    clif_state_is_marked(&s->state, box->messages[mi].filename))
			marked++;
	}
	if (marked == 0) {
		mi = clif_state_cursor_index(&s->state, box);
		if (mi >= box->message_count)
			return 0;
		marked = 1;
	}
	if (marked > CLIF_ACTION_MSGS_MAX) {
		marked = CLIF_ACTION_MSGS_MAX;
		search_note(s, "first 1024 marked messages used");
	}
	names = malloc(marked * sizeof *names);
	if (!names)
		return -1;
	if (marked == 1) {
		/* Cursor fallback: exactly one target. */
		mi = clif_state_cursor_index(&s->state, box);
		if (mi >= box->message_count) {
			free(names);
			return 0;
		}
		names[0] = strdup(box->messages[mi].filename);
		if (!names[0]) {
			free(names);
			return -1;
		}
		*out = names;
		return 1;
	}
	for (size_t i = 0; i < total && kept < marked; i++) {
		mi = list_msg_index(s, box, i);
		if (mi >= box->message_count ||
		    !clif_state_is_marked(&s->state, box->messages[mi].filename))
			continue;
		names[kept] = strdup(box->messages[mi].filename);
		if (!names[kept]) {
			free_names(names, kept);
			return -1;
		}
		kept++;
	}
	*out = names;
	return (int)kept;
}

/* Refresh the active mailbox plus one other box, then re-anchor cursor,
 * marks, collapse state, threads, search and the visible labels. */
static void refresh_after_action(struct clif_session *s, const char *other_box)
{
	const struct clif_account *account =
		clif_state_account(&s->state, s->snapshot);
	const struct clif_mailbox *mbox;

	if (!account)
		return;
	if (s->state.mailbox_id)
		(void)clif_accounts_refresh_mailbox(s->snapshot, account->id,
		                                    s->state.mailbox_id);
	if (other_box && (!s->state.mailbox_id ||
	                  strcmp(other_box, s->state.mailbox_id) != 0))
		(void)clif_accounts_refresh_mailbox(s->snapshot, account->id,
		                                    other_box);
	(void)clif_state_reconcile(&s->state, s->snapshot);
	(void)clif_session_refresh_threads(s);
	research_after_refresh(s);
	mbox = clif_state_mailbox(&s->state, account);
	ensure_viewport(s, mbox);
	describe_visible(s);
}

/* Refresh every box named in a batch (undo/redo), then re-anchor. */
static void refresh_after_batch(struct clif_session *s,
                                const struct clif_action *act)
{
	const struct clif_account *account =
		clif_state_account(&s->state, s->snapshot);
	const char *seen[16];
	size_t nseen = 0;

	if (!account)
		return;
	if (s->state.mailbox_id)
		(void)clif_accounts_refresh_mailbox(s->snapshot, account->id,
		                                    s->state.mailbox_id);
	for (size_t i = 0; i < act->count; i++) {
		const char *ids[2] = { act->msgs[i].from_box,
			               act->msgs[i].to_box };

		for (size_t k = 0; k < 2; k++) {
			size_t j;

			if (!ids[k] || (s->state.mailbox_id &&
			                strcmp(ids[k], s->state.mailbox_id) == 0))
				continue;
			for (j = 0; j < nseen; j++) {
				if (strcmp(seen[j], ids[k]) == 0)
					break;
			}
			if (j < nseen)
				continue;
			(void)clif_accounts_refresh_mailbox(s->snapshot,
			                                    account->id, ids[k]);
			if (nseen < sizeof seen / sizeof seen[0])
				seen[nseen++] = ids[k];
		}
	}
	(void)clif_state_reconcile(&s->state, s->snapshot);
	(void)clif_session_refresh_threads(s);
	research_after_refresh(s);
	{
		const struct clif_mailbox *mbox =
			clif_state_mailbox(&s->state, account);

		ensure_viewport(s, mbox);
	}
	describe_visible(s);
}

static void free_action_msgs(struct clif_action *act, size_t keep)
{
	for (size_t i = keep; i < act->count; i++) {
		free(act->msgs[i].from_box);
		free(act->msgs[i].to_box);
		free(act->msgs[i].before);
		free(act->msgs[i].after);
	}
}

static int append_action_msg(struct clif_action *act, const char *from_box,
                             const char *to_box, const char *before,
                             const char *after)
{
	struct clif_action_msg *msgs =
		realloc(act->msgs, (act->count + 1) * sizeof *msgs);

	if (!msgs)
		return -1;
	act->msgs = msgs;
	msgs[act->count].from_box = strdup(from_box);
	msgs[act->count].to_box = strdup(to_box);
	msgs[act->count].before = strdup(before);
	msgs[act->count].after = strdup(after);
	if (!msgs[act->count].from_box || !msgs[act->count].to_box ||
	    !msgs[act->count].before || !msgs[act->count].after) {
		free(msgs[act->count].from_box);
		free(msgs[act->count].to_box);
		free(msgs[act->count].before);
		free(msgs[act->count].after);
		return -1;
	}
	act->count++;
	return 0;
}

/* Roll one applied flag batch back (after -> before, same box). */
static void rollback_flags(int boxfd, struct clif_action *act, size_t applied)
{
	for (size_t i = 0; i < applied; i++)
		(void)clif_action_move_as(boxfd, boxfd, act->msgs[i].after,
		                          act->msgs[i].before, NULL, 0);
	free_action_msgs(act, 0);
	free(act->msgs);
	act->msgs = NULL;
	act->count = 0;
}

/* Toggle Seen or Flagged on every target; record one undoable batch. */
static enum clif_key_action bulk_toggle_flag(struct clif_session *s,
                                             unsigned flag, const char *verb)
{
	const struct clif_account *account;
	const struct clif_mailbox *box;
	char **names = NULL;
	int count, rootfd = -1, boxfd = -1;
	struct clif_action act = { 0 };
	size_t applied = 0;

	if (!s->snapshot)
		return CLIF_KEY_NONE;
	account = clif_state_account(&s->state, s->snapshot);
	box = clif_state_mailbox(&s->state, account);
	if (!account || !account->maildir || !box)
		return CLIF_KEY_NONE;
	count = resolve_targets(s, box, &names);
	if (count < 0) {
		search_note(s, "out of memory");
		return CLIF_KEY_NONE;
	}
	if (count == 0) {
		search_note(s, "nothing to change");
		return CLIF_KEY_NONE;
	}
	rootfd = clif_maildir_open_root(account->maildir);
	if (rootfd < 0) {
		search_note(s, "cannot open the mail store");
		free_names(names, (size_t)count);
		return CLIF_KEY_NONE;
	}
	boxfd = clif_maildir_open(rootfd, box->id);
	if (boxfd < 0) {
		search_note(s, "cannot open the mailbox");
		close(rootfd);
		free_names(names, (size_t)count);
		return CLIF_KEY_NONE;
	}
	for (int i = 0; i < count; i++) {
		char newname[CLIF_MAILDIR_NAME_MAX];
		unsigned have = clif_maildir_flags(names[i]);
		int rc = have & flag ?
			clif_maildir_set_flags(boxfd, names[i], 0, flag,
			                       newname, sizeof newname) :
			clif_maildir_set_flags(boxfd, names[i], flag, 0,
			                       newname, sizeof newname);

		if (rc < 0)
			goto fail;
		if (strcmp(names[i], newname) == 0)
			continue;
		if (append_action_msg(&act, box->id, box->id, names[i],
		                      newname) < 0)
			goto fail;
		applied++;
	}
	close(boxfd);
	close(rootfd);
	free_names(names, (size_t)count);
	if (act.count == 0) {
		search_note(s, "nothing to change");
		return CLIF_KEY_NONE;
	}
	{
		size_t changed = act.count;

		if (clif_actions_push(&s->actions, &act) < 0) {
			clif_action_free(&act);
			search_note(s, "out of memory");
			return CLIF_KEY_NONE;
		}
		refresh_after_action(s, NULL);
		{
			char note[64];

			snprintf(note, sizeof note, "%s %zu (Ctrl+Z undoes)",
			         verb, changed);
			search_note(s, note);
		}
	}
	s->need_draw = true;
	return CLIF_KEY_ACTION;

fail:
	{
		int saved = errno;

		rollback_flags(boxfd, &act, applied);
		close(boxfd);
		close(rootfd);
		free_names(names, (size_t)count);
		refresh_after_action(s, NULL);
		errno = saved;
		search_note(s, "flag change failed halfway; rolled back");
		s->need_draw = true;
		return CLIF_KEY_ACTION;
	}
}

/* Find the Archive or Trash folder: the demo/test ids, the Maildir++
 * ids, then a matching label. NULL when the folder does not exist. */
static const char *dest_box_id(const struct clif_account *account, bool archive)
{
	const char *want_id = archive ? "archive" : "trash";
	const char *want_dot = archive ? ".Archive" : ".Trash";
	const char *want_label = archive ? "Archive" : "Trash";
	size_t i;

	if (!account)
		return NULL;
	for (i = 0; i < account->mailbox_count; i++) {
		if (strcmp(account->mailboxes[i].id, want_id) == 0)
			return account->mailboxes[i].id;
	}
	for (i = 0; i < account->mailbox_count; i++) {
		if (strcmp(account->mailboxes[i].id, want_dot) == 0)
			return account->mailboxes[i].id;
	}
	for (i = 0; i < account->mailbox_count; i++) {
		if (strcmp(account->mailboxes[i].label, want_label) == 0)
			return account->mailboxes[i].id;
	}
	return NULL;
}

/* Move every target into the Archive or Trash folder; one undo batch. */
static enum clif_key_action move_to_folder(struct clif_session *s, bool archive)
{
	const struct clif_account *account;
	const struct clif_mailbox *box;
	const char *dest;
	char **names = NULL;
	int count, rootfd = -1, fromfd = -1, tofd = -1;
	struct clif_action act = { 0 };
	size_t applied = 0;
	const char *kind = archive ? "archive" : "trash";

	if (!s->snapshot)
		return CLIF_KEY_NONE;
	account = clif_state_account(&s->state, s->snapshot);
	box = clif_state_mailbox(&s->state, account);
	if (!account || !account->maildir || !box)
		return CLIF_KEY_NONE;
	dest = dest_box_id(account, archive);
	if (!dest) {
		search_note(s, archive ? "no Archive folder" : "no Trash folder");
		return CLIF_KEY_NONE;
	}
	if (strcmp(dest, box->id) == 0) {
		search_note(s, archive ? "already in Archive" : "already in Trash");
		return CLIF_KEY_NONE;
	}
	count = resolve_targets(s, box, &names);
	if (count < 0) {
		search_note(s, "out of memory");
		return CLIF_KEY_NONE;
	}
	if (count == 0) {
		search_note(s, "nothing to move");
		return CLIF_KEY_NONE;
	}
	rootfd = clif_maildir_open_root(account->maildir);
	if (rootfd < 0) {
		search_note(s, "cannot open the mail store");
		free_names(names, (size_t)count);
		return CLIF_KEY_NONE;
	}
	fromfd = clif_maildir_open(rootfd, box->id);
	tofd = fromfd >= 0 ? clif_maildir_open(rootfd, dest) : -1;
	if (fromfd < 0 || tofd < 0) {
		search_note(s, "cannot open the mailbox");
		goto fail_open;
	}
	for (int i = 0; i < count; i++) {
		char newname[CLIF_MAILDIR_NAME_MAX];

		if (clif_action_move_as(fromfd, tofd, names[i], names[i],
		                        newname, sizeof newname) < 0)
			goto fail_move;
		if (append_action_msg(&act, box->id, dest, names[i],
		                      newname) < 0)
			goto fail_move;
		applied++;
	}
	close(fromfd);
	close(tofd);
	close(rootfd);
	free_names(names, (size_t)count);
	if (clif_actions_push(&s->actions, &act) < 0) {
		clif_action_free(&act);
		search_note(s, "out of memory");
		return CLIF_KEY_NONE;
	}
	refresh_after_action(s, dest);
	{
		char note[64];

		snprintf(note, sizeof note, "%s %d (Ctrl+Z undoes)", kind, count);
		search_note(s, note);
	}
	s->need_draw = true;
	return CLIF_KEY_ACTION;

fail_move:
	for (size_t i = 0; i < applied; i++)
		(void)clif_action_move_as(tofd, fromfd, act.msgs[i].after,
		                          act.msgs[i].before, NULL, 0);
	free_action_msgs(&act, 0);
	free(act.msgs);
	refresh_after_action(s, dest);
	search_note(s, "move failed halfway; rolled back");
	close(fromfd);
	close(tofd);
	close(rootfd);
	free_names(names, (size_t)count);
	s->need_draw = true;
	return CLIF_KEY_ACTION;

fail_open:
	if (fromfd >= 0)
		close(fromfd);
	if (tofd >= 0)
		close(tofd);
	if (rootfd >= 0)
		close(rootfd);
	free_names(names, (size_t)count);
	return CLIF_KEY_NONE;
}

/* Apply one batch forward (redo) or backward (undo) through rename_as. */
static size_t apply_batch(int rootfd, const struct clif_action *act,
                          bool reverse)
{
	size_t done = 0;

	for (size_t n = 0; n < act->count; n++) {
		size_t i = reverse ? act->count - 1 - n : n;
		const char *srcbox = reverse ? act->msgs[i].to_box :
		                               act->msgs[i].from_box;
		const char *dstbox = reverse ? act->msgs[i].from_box :
		                               act->msgs[i].to_box;
		const char *srcname = reverse ? act->msgs[i].after :
		                                act->msgs[i].before;
		const char *dstname = reverse ? act->msgs[i].before :
		                                act->msgs[i].after;
		int fromfd = clif_maildir_open(rootfd, srcbox);
		int tofd = fromfd >= 0 ? clif_maildir_open(rootfd, dstbox) : -1;
		int rc = -1;

		if (fromfd >= 0 && tofd >= 0)
			rc = clif_action_move_as(fromfd, tofd, srcname,
			                         dstname, NULL, 0);
		if (fromfd >= 0)
			close(fromfd);
		if (tofd >= 0)
			close(tofd);
		if (rc < 0)
			break;
		done++;
	}
	return done;
}

static enum clif_key_action undo_last(struct clif_session *s)
{
	const struct clif_account *account;
	struct clif_action act = { 0 };
	int rootfd = -1;
	size_t done;

	if (!s->snapshot)
		return CLIF_KEY_NONE;
	account = clif_state_account(&s->state, s->snapshot);
	if (!account || !account->maildir)
		return CLIF_KEY_NONE;
	if (clif_actions_pop_undo(&s->actions, &act) < 0) {
		search_note(s, "nothing to undo");
		return CLIF_KEY_NONE;
	}
	rootfd = clif_maildir_open_root(account->maildir);
	if (rootfd < 0) {
		search_note(s, "cannot open the mail store");
		clif_action_free(&act);
		return CLIF_KEY_NONE;
	}
	done = apply_batch(rootfd, &act, true);
	close(rootfd);
	if (done < act.count) {
		refresh_after_batch(s, &act);
		clif_action_free(&act);
		search_note(s, "undo incomplete; redo dropped");
		s->need_draw = true;
		return CLIF_KEY_ACTION;
	}
	if (clif_actions_stage_redo(&s->actions, &act) < 0) {
		clif_action_free(&act);
		search_note(s, "out of memory");
		return CLIF_KEY_NONE;
	}
	refresh_after_batch(s, &s->actions.redo[s->actions.redo_count - 1]);
	{
		char note[64];

		snprintf(note, sizeof note, "undid %zu (Ctrl+Y redoes)", done);
		search_note(s, note);
	}
	s->need_draw = true;
	return CLIF_KEY_ACTION;
}

static enum clif_key_action redo_last(struct clif_session *s)
{
	const struct clif_account *account;
	struct clif_action act = { 0 };
	int rootfd = -1;
	size_t done;

	if (!s->snapshot)
		return CLIF_KEY_NONE;
	account = clif_state_account(&s->state, s->snapshot);
	if (!account || !account->maildir)
		return CLIF_KEY_NONE;
	if (clif_actions_pop_redo(&s->actions, &act) < 0) {
		search_note(s, "nothing to redo");
		return CLIF_KEY_NONE;
	}
	rootfd = clif_maildir_open_root(account->maildir);
	if (rootfd < 0) {
		search_note(s, "cannot open the mail store");
		clif_action_free(&act);
		return CLIF_KEY_NONE;
	}
	done = apply_batch(rootfd, &act, false);
	close(rootfd);
	if (done < act.count) {
		refresh_after_batch(s, &act);
		clif_action_free(&act);
		search_note(s, "redo incomplete");
		s->need_draw = true;
		return CLIF_KEY_ACTION;
	}
	if (clif_actions_stage_undo(&s->actions, &act) < 0) {
		clif_action_free(&act);
		search_note(s, "out of memory");
		return CLIF_KEY_NONE;
	}
	refresh_after_batch(s, &s->actions.undo[s->actions.undo_count - 1]);
	{
		char note[64];

		snprintf(note, sizeof note, "redid %zu", done);
		search_note(s, note);
	}
	s->need_draw = true;
	return CLIF_KEY_ACTION;
}

/* Open the highlighted folder: refresh its messages and focus Messages. */
static int switch_folder(struct clif_session *s)
{
	const struct clif_account *account;
	int changed;

	if (!s->snapshot)
		return -1;
	account = clif_state_account(&s->state, s->snapshot);
	if (!account)
		return -1;
	changed = clif_state_open_folder(&s->state, s->snapshot);
	if (changed < 0)
		return -1;
	if (changed > 0 && account->maildir) {
		if (clif_accounts_refresh_mailbox(s->snapshot, account->id,
		                                  s->state.mailbox_id) < 0)
			return -1;
	}
	if (changed > 0 && clif_state_reconcile(&s->state, s->snapshot) < 0)
		return -1;
	s->state.focus = CLIF_PANE_MESSAGES;
	if (changed > 0) {
		clif_search_clear(&s->search);
		clif_sidebar_clear_view(&s->sidebar);
		clif_actions_clear(&s->actions);
		(void)clif_session_refresh_threads(s);
	}
	describe_visible(s);
	return 0;
}

enum clif_context clif_session_context(const struct clif_session *s)
{
	if (!s)
		return CLIF_CTX_DEFAULT;
	if (s->state.focus == CLIF_PANE_PROMPT && s->search.typing)
		return CLIF_CTX_PROMPT;
	if (s->state.focus == CLIF_PANE_MESSAGES)
		return s->view.open ? CLIF_CTX_VIEW : CLIF_CTX_MESSAGES;
	if (s->state.focus == CLIF_PANE_FOLDERS)
		return CLIF_CTX_MESSAGES;
	return CLIF_CTX_DEFAULT;
}

/* ---- 0.4.2 incremental search and :filter ---- */

static void search_note(struct clif_session *s, const char *msg)
{
	if (!s || !msg)
		return;
	snprintf(s->search.note, sizeof s->search.note, "%s", msg);
}

/* Display-order row count and mapping. With a :filter the rows are the
 * filtered message indices; otherwise the virtual mailbox view over the
 * thread-visible rows (or mailbox order when threading is off). */
static size_t list_count(const struct clif_session *s,
                         const struct clif_mailbox *box)
{
	if (s->search.filter_active)
		return s->search.row_count;
	return clif_sidebar_view_count(&s->sidebar, box, &s->threads);
}

static size_t list_msg_index(const struct clif_session *s,
                             const struct clif_mailbox *box, size_t row)
{
	size_t mi;

	if (s->search.filter_active) {
		if (row >= s->search.row_count)
			return box ? box->message_count : 0;
		mi = s->search.rows[row];
		return box && mi < box->message_count ? mi : box->message_count;
	}
	return clif_sidebar_view_index(&s->sidebar, box, &s->threads,
	                               row);
}

/* Display row of the cursor in the current view; list_count when absent. */
static size_t cursor_row(const struct clif_session *s,
                         const struct clif_mailbox *box)
{
	size_t total = list_count(s, box);
	size_t i;

	if (!box)
		return total;
	for (i = 0; i < total; i++) {
		size_t mi = list_msg_index(s, box, i);
		if (mi < box->message_count &&
		    clif_state_at_cursor(&s->state, box->messages[mi].filename))
			return i;
	}
	return total;
}

static bool addr_matches(const struct clif_addr *a, const char *q, size_t qlen)
{
	return a != NULL &&
	       (clif_search_match(a->name, strlen(a->name), q, qlen) ||
	        clif_search_match(a->addr, strlen(a->addr), q, qlen));
}

static bool addr_list_matches(const struct clif_addr_list *l, const char *q,
                              size_t qlen)
{
	size_t i;

	if (!l)
		return false;
	for (i = 0; i < l->count; i++) {
		if (addr_matches(&l->items[i], q, qlen))
			return true;
	}
	return false;
}

/* True when message mi matches (q, qlen). The label matches first with
 * no I/O; otherwise one bounded read serves the decoded header fields
 * and the body. Missing or moved files simply do not match. */
static bool message_matches(int boxfd,
                            const struct clif_mailbox *box, size_t mi,
                            const char *q, size_t qlen,
                            struct clif_header *hdr)
{
	struct clif_raw raw;
	const char *label;
	const char *body;
	size_t bodylen;
	bool hit;

	if (!box || mi >= box->message_count || !q || qlen == 0)
		return false;
	label = box->messages[mi].label;
	if (label && clif_search_match(label, strlen(label), q, qlen))
		return true;
	if (boxfd < 0 || !hdr)
		return false;
	memset(&raw, 0, sizeof raw);
	if (clif_maildir_raw_full(boxfd, box->messages[mi].filename,
	                          CLIF_SEARCH_FILE_MAX, &raw) != 0)
		return false;
	clif_header_parse(&raw, hdr);
	hit = clif_search_match(hdr->subject, strlen(hdr->subject), q, qlen) ||
	      clif_search_match(hdr->message_id, strlen(hdr->message_id), q,
	                        qlen) ||
	      addr_matches(&hdr->from, q, qlen) ||
	      addr_list_matches(&hdr->to, q, qlen) ||
	      addr_list_matches(&hdr->cc, q, qlen);
	body = NULL;
	bodylen = 0;
	if (!hit && raw.total > raw.len && raw.body_offset > 0 &&
	    raw.body_offset < raw.total) {
		body = raw.bytes + raw.body_offset;
		bodylen = raw.total - raw.body_offset;
		hit = clif_search_match(body, bodylen, q, qlen);
	}
	clif_raw_free(&raw);
	return hit;
}

/* Open the active mailbox for matching. -1 when there is no maildir
 * (label-only matching) or the open fails; closers stay with the caller. */
static int search_box_open(const struct clif_session *s, int *rootfd)
{
	const struct clif_account *account;
	const struct clif_mailbox *box;
	int boxfd = -1;

	*rootfd = -1;
	if (!s || !s->snapshot)
		return -1;
	account = clif_state_account(&s->state, s->snapshot);
	box = clif_state_mailbox(&s->state, account);
	if (!account || !account->maildir || !box)
		return -1;
	*rootfd = clif_maildir_open_root(account->maildir);
	if (*rootfd < 0)
		return -1;
	boxfd = clif_maildir_open(*rootfd, box->id);
	if (boxfd < 0) {
		close(*rootfd);
		*rootfd = -1;
	}
	return boxfd;
}

/* Recompute the applied or in-progress list search over the current view.
 * The cursor never moves here; stepping moves it by stable filename. */
static void recompute_list_search(struct clif_session *s)
{
	struct clif_search *se = &s->search;
	const struct clif_mailbox *box;
	const struct clif_account *account;
	const char *q;
	size_t qlen;
	bool bwd;
	int rootfd = -1, boxfd = -1;
	struct clif_header *hdr = NULL;
	size_t total, at, i;
	size_t fwd = 0, bwd_pos = 0;
	bool have_fwd = false, have_bwd = false;

	free(se->matches);
	se->matches = NULL;
	se->match_count = 0;
	se->match_pos = 0;
	se->overflow = false;
	if (se->typing && !se->command) {
		q = se->input;
		qlen = se->input_len;
		bwd = se->backward;
	} else if (se->active) {
		q = se->query;
		qlen = se->query_len;
		bwd = se->active_backward;
	} else {
		return;
	}
	if (qlen == 0 || !s->snapshot)
		return;
	account = clif_state_account(&s->state, s->snapshot);
	box = clif_state_mailbox(&s->state, account);
	if (!account || !box || box->message_count == 0)
		return;
	boxfd = search_box_open(s, &rootfd);
	if (boxfd >= 0) {
		hdr = malloc(sizeof *hdr);
		if (!hdr) {
			close(boxfd);
			boxfd = -1;
		}
	}
	total = list_count(s, box);
	at = cursor_row(s, box);
	for (i = 0; i < total; i++) {
		size_t mi = list_msg_index(s, box, i);
		size_t slot;

		if (mi >= box->message_count)
			continue;
		if (!message_matches(boxfd, box, mi, q, qlen, hdr))
			continue;
		if (se->match_count >= CLIF_SEARCH_HITS_MAX) {
			se->overflow = true;
			break;
		}
		slot = se->match_count;
		if (clif_search_push(&se->matches, &se->match_count, mi) != 0)
			break;
		if (!have_fwd && i >= at) {
			fwd = slot;
			have_fwd = true;
		}
		if (i <= at) {
			bwd_pos = slot;
			have_bwd = true;
		}
	}
	if (se->match_count > 0)
		se->match_pos = bwd ? (have_bwd ? bwd_pos : se->match_count - 1)
		                    : (have_fwd ? fwd : 0);
	free(hdr);
	if (boxfd >= 0)
		close(boxfd);
	if (rootfd >= 0)
		close(rootfd);
}

/* Recompute the pager search over the open message's rendered lines. */
static void recompute_view_search(struct clif_session *s)
{
	struct clif_search *se = &s->search;
	const char *q;
	size_t qlen, i;
	bool bwd;

	free(se->view_hits);
	se->view_hits = NULL;
	se->view_hit_count = 0;
	se->view_pos = 0;
	se->view_active = false;
	if (!s->view.open)
		return;
	if (se->typing && !se->command) {
		q = se->input;
		qlen = se->input_len;
		bwd = se->backward;
	} else if (se->active) {
		q = se->query;
		qlen = se->query_len;
		bwd = se->active_backward;
	} else {
		return;
	}
	if (qlen == 0)
		return;
	for (i = 0; i < s->view.line_count; i++) {
		if (!clif_search_match(s->view.lines[i],
		                       strlen(s->view.lines[i]), q, qlen))
			continue;
		if (se->view_hit_count >= CLIF_SEARCH_HITS_MAX)
			break;
		if (clif_search_push(&se->view_hits, &se->view_hit_count,
		                     i) != 0)
			break;
	}
	if (se->view_hit_count == 0)
		return;
	se->view_active = true;
	if (!bwd) {
		se->view_pos = 0;
		for (i = 0; i < se->view_hit_count; i++) {
			if (se->view_hits[i] >= s->view.offset) {
				se->view_pos = i;
				break;
			}
			se->view_pos = i;
		}
	} else {
		se->view_pos = se->view_hit_count - 1;
		for (i = se->view_hit_count; i-- > 0;) {
			if (se->view_hits[i] <= s->view.offset) {
				se->view_pos = i;
				break;
			}
			if (i == 0)
				se->view_pos = 0;
		}
	}
}

/* Rebuild the :filter virtual view from the predicate over the virtual
 * row order (thread-visible rows narrowed by the virtual mailbox view,
 * or mailbox order when both are off). The cursor snaps to the first
 * row only when it falls outside the view; otherwise it stays by
 * stable filename. */
static void recompute_filter_rows(struct clif_session *s)
{
	struct clif_search *se = &s->search;
	const struct clif_mailbox *box;
	const struct clif_account *account;
	int rootfd = -1, boxfd = -1;
	struct clif_header *hdr = NULL;
	size_t total, i;

	free(se->rows);
	se->rows = NULL;
	se->row_count = 0;
	if (!se->filter_active || se->predicate_len == 0 || !s->snapshot)
		return;
	account = clif_state_account(&s->state, s->snapshot);
	box = clif_state_mailbox(&s->state, account);
	if (!account || !box || box->message_count == 0)
		return;
	boxfd = search_box_open(s, &rootfd);
	if (boxfd >= 0) {
		hdr = malloc(sizeof *hdr);
		if (!hdr) {
			close(boxfd);
			boxfd = -1;
		}
	}
	total = clif_sidebar_view_count(&s->sidebar, box, &s->threads);
	for (i = 0; i < total; i++) {
		size_t mi = clif_sidebar_view_index(&s->sidebar, box,
		                                     &s->threads, i);

		if (mi >= box->message_count)
			continue;
		if (!message_matches(boxfd, box, mi, se->predicate,
		                     se->predicate_len, hdr))
			continue;
		if (se->row_count >= CLIF_SEARCH_HITS_MAX)
			break;
		if (clif_search_push(&se->rows, &se->row_count, mi) != 0)
			break;
	}
	free(hdr);
	if (boxfd >= 0)
		close(boxfd);
	if (rootfd >= 0)
		close(rootfd);
	if (se->row_count > 0 && cursor_row(s, box) >= se->row_count)
		(void)clif_state_set_cursor(&s->state, s->snapshot,
		                            box->messages[se->rows[0]].filename);
}

/* Refresh matches after a rescan, flag rename, collapse toggle, folder
 * switch or virtual-view change. Never moves the cursor except to keep
 * it inside the filter. */
static void research_after_refresh(struct clif_session *s)
{
	const struct clif_account *account = NULL;
	const struct clif_mailbox *box = NULL;

	if (s->snapshot) {
		account = clif_state_account(&s->state, s->snapshot);
		box = clif_state_mailbox(&s->state, account);
	}
	clif_sidebar_recompute_view(&s->sidebar, box, &s->threads);
	if (s->search.filter_active)
		recompute_filter_rows(s);
	recompute_list_search(s);
	recompute_view_search(s);
}

static void start_typing(struct clif_session *s, bool command, bool backward,
                         bool sidebar)
{
	struct clif_search *se = &s->search;

	se->typing = true;
	se->command = command;
	se->backward = backward;
	se->sidebar = sidebar && !command;
	se->attach = false;
	se->input_len = 0;
	se->input[0] = '\0';
	se->input_cursor = 0;
	se->note[0] = '\0';
	s->state.focus = CLIF_PANE_PROMPT;
	s->need_draw = true;
	if (!command && !se->sidebar) {
		recompute_list_search(s);
		recompute_view_search(s);
	}
}

static void start_attach(struct clif_session *s)
{
	struct clif_search *se = &s->search;

	se->typing = true;
	se->command = false;
	se->backward = false;
	se->sidebar = false;
	se->attach = true;
	se->input_len = 0;
	se->input[0] = '\0';
	se->input_cursor = 0;
	se->note[0] = '\0';
	s->state.focus = CLIF_PANE_PROMPT;
	s->need_draw = true;
}

static void stop_typing(struct clif_session *s)
{
	s->search.typing = false;
	s->search.attach = false;
	s->state.focus = CLIF_PANE_MESSAGES;
	s->need_draw = true;
}

/* Resolve and append the path typed in attach mode, checking the total
 * bound here so compose stays filesystem-free. */
static void apply_attach_prompt(struct clif_session *s)
{
	struct clif_search *se = &s->search;
	char path[CLIF_ATTACH_PATH_MAX + 1];
	char reason[96];
	char note[128];
	size_t size = 0;
	size_t total;
	const char *base;

	if (se->input_len == 0) {
		search_note(s, "attach cancelled");
		goto done;
	}
	if (s->compose.attach_count >= CLIF_ATTACH_MAX) {
		snprintf(note, sizeof note,
		         "attach: too many files (max %u)", CLIF_ATTACH_MAX);
		search_note(s, note);
		goto done;
	}
	if (clif_attach_resolve(se->input, path, sizeof path, &size,
	                        reason, sizeof reason) < 0) {
		snprintf(note, sizeof note, "attach: %.100s", reason);
		search_note(s, note);
		goto done;
	}
	total = clif_attach_total(
		(const char *const *)s->compose.attachments,
		s->compose.attach_count);
	if (total > CLIF_ATTACH_TOTAL_MAX ||
	    size > CLIF_ATTACH_TOTAL_MAX - total) {
		search_note(s, "attach: total over 5 MiB");
		goto done;
	}
	if (clif_compose_attach(&s->compose, path) < 0) {
		search_note(s, "attach: cannot add that file");
		goto done;
	}
	base = strrchr(path, '/');
	base = base ? base + 1 : path;
	snprintf(note, sizeof note, "attached %.100s (%zu)",
	         base, s->compose.attach_count);
	search_note(s, note);
done:
	stop_typing(s);
}

/* Apply the prompt line: folder search-by-name, :filter commands,
 * or landing a search. */
static void apply_prompt(struct clif_session *s)
{
	struct clif_search *se = &s->search;
	const struct clif_account *account;
	const char *pred;

	if (se->attach) {
		apply_attach_prompt(s);
		return;
	}
	if (se->sidebar) {
		se->sidebar = false;
		if (se->input_len == 0) {
			clif_sidebar_clear_filter(&s->sidebar);
			search_note(s, "folders filter cleared");
		} else if (clif_search_validate(se->input, se->input_len) !=
		           0) {
			search_note(s, "query too long");
		} else {
			snprintf(s->sidebar.query, sizeof s->sidebar.query,
			         "%.*s", (int)CLIF_SEARCH_QUERY_MAX, se->input);
			s->sidebar.query_len = strlen(s->sidebar.query);
			s->sidebar.filter_active = true;
			account = clif_state_account(&s->state, s->snapshot);
			clif_sidebar_recompute_folders(&s->sidebar, account);
			if (s->sidebar.folder_count == 0) {
				search_note(s, "folders: no matches");
			} else {
				char note[64];

				if (s->tui != NULL && account &&
				    s->sidebar.folders[0] < account->mailbox_count) {
					bool keep = false;

					for (size_t i = 0; i < s->sidebar.folder_count; i++) {
						size_t idx = s->sidebar.folders[i];
						if (idx < account->mailbox_count &&
						    s->state.folder_id &&
						    strcmp(account->mailboxes[idx].id,
						           s->state.folder_id) == 0) {
							keep = true;
							break;
						}
					}
					if (!keep)
						(void)clif_state_set_folder(
							&s->state, s->snapshot,
							account->mailboxes[s->sidebar.folders[0]].id);
				}
				snprintf(note, sizeof note, "folders: %zu",
				         s->sidebar.folder_count);
				search_note(s, note);
			}
		}
		stop_typing(s);
		s->state.focus = CLIF_PANE_FOLDERS;
		return;
	}
	if (se->command) {
		if (strcmp(se->input, "filter") == 0) {
			clif_search_clear_filter(se);
			search_note(s, "filter cleared");
		} else if (strncmp(se->input, "filter ", 7) == 0) {
			pred = se->input + 7;
			while (*pred == ' ')
				pred++;
			if (*pred == '\0' ||
			    clif_search_validate(pred, strlen(pred)) != 0) {
				search_note(s, "usage: :filter <text>");
			} else {
				snprintf(se->predicate, sizeof se->predicate,
				         "%.*s", (int)CLIF_SEARCH_QUERY_MAX, pred);
				se->predicate_len = strlen(se->predicate);
				se->filter_active = true;
				recompute_filter_rows(s);
				ensure_viewport(
					s,
					clif_state_mailbox(
						&s->state,
						clif_state_account(&s->state,
						                   s->snapshot)));
				describe_visible(s);
				if (se->row_count == 0)
					search_note(s, "filter: no matches");
			}
		} else if (se->input_len == 0) {
			se->note[0] = '\0';
		} else {
			search_note(s, "only :filter is supported");
		}
		stop_typing(s);
		return;
	}
	if (se->input_len == 0) {
		clif_search_clear_search(se);
		stop_typing(s);
		return;
	}
	snprintf(se->query, sizeof se->query, "%.*s",
	         (int)CLIF_SEARCH_QUERY_MAX, se->input);
	se->query_len = strlen(se->query);
	se->active = true;
	se->active_backward = se->backward;
	recompute_list_search(s);
	recompute_view_search(s);
	if (s->view.open) {
		if (se->view_hit_count == 0) {
			search_note(s, "no matches");
		} else if (se->view_hits[se->view_pos] < s->view.line_count) {
			size_t line = se->view_hits[se->view_pos];
			size_t shown = shown_rows(s);
			if (line < s->view.offset)
				s->view.offset = line;
			else if (shown > 0 && line >= s->view.offset + shown)
				s->view.offset = line - shown + 1;
		}
	} else {
		if (se->match_count == 0) {
			search_note(s, "no matches");
		} else {
			const struct clif_mailbox *box = clif_state_mailbox(
				&s->state,
				clif_state_account(&s->state, s->snapshot));
			size_t mi = se->matches[se->match_pos];
			if (box && mi < box->message_count) {
				(void)clif_state_set_cursor(
					&s->state, s->snapshot,
					box->messages[mi].filename);
				ensure_viewport(s, box);
				describe_visible(s);
			}
		}
	}
	stop_typing(s);
}

/* Step to the next or previous match, wrapping at the ends.
 * n steps in the search direction, N against it; dir selects the
 * absolute step (+1 or -1). */
static enum clif_key_action step_match(struct clif_session *s, int dir)
{
	struct clif_search *se = &s->search;

	if (s->view.open) {
		size_t shown, line;

		if (!se->view_active || se->view_hit_count == 0)
			return CLIF_KEY_NONE;
		if (dir >= 0)
			se->view_pos = (se->view_pos + 1) % se->view_hit_count;
		else
			se->view_pos = (se->view_pos + se->view_hit_count - 1) %
			               se->view_hit_count;
		line = se->view_hits[se->view_pos];
		shown = shown_rows(s);
		if (line < s->view.offset)
			s->view.offset = line;
		else if (shown > 0 && line >= s->view.offset + shown)
			s->view.offset = line - shown + 1;
		se->note[0] = '\0';
		s->need_draw = true;
		return CLIF_KEY_SEARCH;
	}
	if (!se->active || se->match_count == 0)
		return CLIF_KEY_NONE;
	{
		const struct clif_mailbox *box = clif_state_mailbox(
			&s->state, clif_state_account(&s->state, s->snapshot));
		size_t mi;

		if (dir >= 0)
			se->match_pos = (se->match_pos + 1) % se->match_count;
		else
			se->match_pos = (se->match_pos + se->match_count - 1) %
			                se->match_count;
		mi = se->matches[se->match_pos];
		if (!box || mi >= box->message_count)
			return CLIF_KEY_NONE;
		if (clif_state_set_cursor(&s->state, s->snapshot,
		                          box->messages[mi].filename) != 0)
			return CLIF_KEY_NONE;
		se->note[0] = '\0';
		ensure_viewport(s, box);
		describe_visible(s);
		s->need_draw = true;
		return CLIF_KEY_SEARCH;
	}
}

static bool prompt_insert(struct clif_session *s, uint32_t cp)
{
	struct clif_search *se = &s->search;
	char encoded[4];
	size_t n;

	n = tam_utf8_encode(cp, encoded);
	if (n == 0 || n > sizeof encoded)
		return false;
	if (se->input_len + n >
	    (se->attach ? CLIF_ATTACH_PATH_MAX : CLIF_SEARCH_QUERY_MAX)) {
		search_note(s, se->attach ? "path too long" : "query too long");
		return true;
	}
	if (se->input_cursor > se->input_len)
		se->input_cursor = se->input_len;
	memmove(se->input + se->input_cursor + n,
	        se->input + se->input_cursor,
	        se->input_len - se->input_cursor + 1);
	memcpy(se->input + se->input_cursor, encoded, n);
	se->input_cursor += n;
	se->input_len += n;
	return true;
}

static void prompt_delete_left(struct clif_session *s)
{
	struct clif_search *se = &s->search;
	size_t start;

	if (se->input_cursor == 0 || se->input_len == 0)
		return;
	if (se->input_cursor > se->input_len)
		se->input_cursor = se->input_len;
	start = se->input_cursor - 1;
	while (start > 0 && ((unsigned char)se->input[start] & 0xC0) == 0x80)
		start--;
	memmove(se->input + start, se->input + se->input_cursor,
	        se->input_len - se->input_cursor + 1);
	se->input_len -= se->input_cursor - start;
	se->input_cursor = start;
}

static void prompt_delete_right(struct clif_session *s)
{
	struct clif_search *se = &s->search;
	size_t end, n;

	if (se->input_cursor >= se->input_len)
		return;
	n = tam_utf8_decode(se->input + se->input_cursor,
	                    se->input_len - se->input_cursor, NULL);
	if (n == 0)
		n = 1;
	end = se->input_cursor + n;
	if (end > se->input_len)
		end = se->input_len;
	memmove(se->input + se->input_cursor, se->input + end,
	        se->input_len - end + 1);
	se->input_len -= end - se->input_cursor;
}

static void prompt_move_cursor(struct clif_session *s, long dir)
{
	struct clif_search *se = &s->search;
	size_t n;

	if (dir < 0) {
		if (se->input_cursor > se->input_len)
			se->input_cursor = se->input_len;
		while (se->input_cursor > 0) {
			se->input_cursor--;
			if (((unsigned char)se->input[se->input_cursor] &
			     0xC0) != 0x80)
				break;
		}
	} else if (dir > 0) {
		if (se->input_cursor >= se->input_len)
			return;
		n = tam_utf8_decode(se->input + se->input_cursor,
		                    se->input_len - se->input_cursor, NULL);
		se->input_cursor += n > 0 ? n : 1;
		if (se->input_cursor > se->input_len)
			se->input_cursor = se->input_len;
	}
}

static void prompt_delete_word(struct clif_session *s, long dir)
{
	struct clif_search *se = &s->search;
	size_t edge;

	if (dir < 0) {
		edge = se->input_cursor;
		while (edge > 0 &&
		       (se->input[edge - 1] == ' ' || se->input[edge - 1] == '\t'))
			edge--;
		while (edge > 0 && se->input[edge - 1] != ' ' &&
		       se->input[edge - 1] != '\t')
			edge--;
		memmove(se->input + edge, se->input + se->input_cursor,
		        se->input_len - se->input_cursor + 1);
		se->input_len -= se->input_cursor - edge;
		se->input_cursor = edge;
	} else {
		edge = se->input_cursor;
		while (edge < se->input_len &&
		       (se->input[edge] == ' ' || se->input[edge] == '\t'))
			edge++;
		while (edge < se->input_len && se->input[edge] != ' ' &&
		       se->input[edge] != '\t')
			edge++;
		memmove(se->input + se->input_cursor, se->input + edge,
		        se->input_len - edge + 1);
		se->input_len -= edge - se->input_cursor;
	}
}

/* One live search refresh after a prompt buffer edit. Both views stay
 * current so closing the pager leaves stepping consistent. */
static void prompt_refreshed(struct clif_session *s)
{
	struct clif_search *se = &s->search;

	if (se->command || se->sidebar || se->attach)
		return;
	recompute_list_search(s);
	recompute_view_search(s);
}

static enum clif_key_action prompt_key(struct clif_session *s,
                                       const tam_key_event_t *ev,
                                       enum clif_intent intent)
{
	struct clif_search *se = &s->search;

	switch (intent) {
	case CLIF_INTENT_ACCEPT_LINE: {
		bool attach = se->attach;

		apply_prompt(s);
		return attach ? CLIF_KEY_TEXT : CLIF_KEY_SEARCH;
	}
	case CLIF_INTENT_CANCEL_MODE:
	case CLIF_INTENT_BREAK:
		if (se->attach) {
			search_note(s, "attach cancelled");
			stop_typing(s);
			return CLIF_KEY_TEXT;
		}
		if (se->sidebar) {
			se->sidebar = false;
			stop_typing(s);
			s->state.focus = CLIF_PANE_FOLDERS;
			return CLIF_KEY_SEARCH;
		}
		if (!se->command)
			clif_search_clear_search(se);
		stop_typing(s);
		return CLIF_KEY_SEARCH;
	case CLIF_INTENT_CHAR_LEFT:
		prompt_move_cursor(s, -1);
		s->need_draw = true;
		return CLIF_KEY_TEXT;
	case CLIF_INTENT_CHAR_RIGHT:
		prompt_move_cursor(s, 1);
		s->need_draw = true;
		return CLIF_KEY_TEXT;
	case CLIF_INTENT_WORD_LEFT:
		prompt_delete_word(s, -1);
		se->note[0] = '\0';
		prompt_refreshed(s);
		s->need_draw = true;
		return CLIF_KEY_TEXT;
	case CLIF_INTENT_WORD_RIGHT:
		prompt_delete_word(s, 1);
		se->note[0] = '\0';
		prompt_refreshed(s);
		s->need_draw = true;
		return CLIF_KEY_TEXT;
	case CLIF_INTENT_LINE_START:
	case CLIF_INTENT_BUFFER_START:
		se->input_cursor = 0;
		s->need_draw = true;
		return CLIF_KEY_TEXT;
	case CLIF_INTENT_LINE_END:
	case CLIF_INTENT_BUFFER_END:
		se->input_cursor = se->input_len;
		s->need_draw = true;
		return CLIF_KEY_TEXT;
	case CLIF_INTENT_DELETE_CHAR_LEFT:
		prompt_delete_left(s);
		se->note[0] = '\0';
		prompt_refreshed(s);
		s->need_draw = true;
		return CLIF_KEY_TEXT;
	case CLIF_INTENT_DELETE_CHAR_RIGHT:
		prompt_delete_right(s);
		se->note[0] = '\0';
		prompt_refreshed(s);
		s->need_draw = true;
		return CLIF_KEY_TEXT;
	case CLIF_INTENT_DELETE_WORD_LEFT:
		prompt_delete_word(s, -1);
		se->note[0] = '\0';
		prompt_refreshed(s);
		s->need_draw = true;
		return CLIF_KEY_TEXT;
	case CLIF_INTENT_DELETE_WORD_RIGHT:
		prompt_delete_word(s, 1);
		se->note[0] = '\0';
		prompt_refreshed(s);
		s->need_draw = true;
		return CLIF_KEY_TEXT;
	case CLIF_INTENT_KILL_LINE:
		se->input_len = 0;
		se->input_cursor = 0;
		se->input[0] = '\0';
		se->note[0] = '\0';
		prompt_refreshed(s);
		s->need_draw = true;
		return CLIF_KEY_TEXT;
	case CLIF_INTENT_NONE:
		if (ev->type == TAM_KEY_CHAR && ev->mods == 0 &&
		    ev->codepoint >= 0x20 && ev->codepoint != 0x7F) {
			se->note[0] = '\0';
			if (!prompt_insert(s, ev->codepoint))
				return CLIF_KEY_NONE;
			prompt_refreshed(s);
			s->need_draw = true;
			return CLIF_KEY_TEXT;
		}
		return CLIF_KEY_NONE;
	default:
		return CLIF_KEY_NONE;
	}
}

static long move_step(const struct clif_session *s, enum clif_intent intent)
{
	switch (intent) {
	case CLIF_INTENT_LINE_UP:
		return -1;
	case CLIF_INTENT_LINE_DOWN:
		return 1;
	case CLIF_INTENT_PAGE_UP:
		return -page_rows(s);
	case CLIF_INTENT_PAGE_DOWN:
		return page_rows(s);
	case CLIF_INTENT_BUFFER_START:
		return LONG_MIN;
	case CLIF_INTENT_BUFFER_END:
		return LONG_MAX;
	default:
		return 0;
	}
}

/* ---- 0.5.0 compose buffers ---- */

static const char *compose_from(struct clif_session *s)
{
	const struct clif_account *account =
		clif_state_account(&s->state, s->snapshot);
	return (account && account->id) ? account->id : "";
}

static enum clif_key_action open_compose_new(struct clif_session *s)
{
	clif_compose_free(&s->compose);
	if (clif_compose_new(&s->compose, compose_from(s), 0) < 0) {
		search_note(s, "cannot start a message");
		s->need_draw = true;
		return CLIF_KEY_NONE;
	}
	s->compose_open = true;
	search_note(s, "composing a new message");
	s->need_draw = true;
	return CLIF_KEY_COMPOSE;
}

/* Load the full raw source for the cursor message. 0, or -1. */
static int cursor_source(struct clif_session *s, struct clif_raw *raw)
{
	const struct clif_account *account;
	const struct clif_mailbox *box;
	const char *file = NULL;
	int rootfd = -1, boxfd = -1;
	int rc = -1;

	if (!s->snapshot || !s->state.cursor_key || !s->cfg)
		return -1;
	account = clif_state_account(&s->state, s->snapshot);
	box = clif_state_mailbox(&s->state, account);
	if (!account || !account->maildir || !box)
		return -1;
	for (size_t i = 0; i < box->message_count; i++) {
		if (clif_state_at_cursor(&s->state,
		                         box->messages[i].filename)) {
			file = box->messages[i].filename;
			break;
		}
	}
	if (!file)
		return -1;
	rootfd = clif_maildir_open_root(account->maildir);
	if (rootfd < 0)
		return -1;
	boxfd = clif_maildir_open(rootfd, box->id);
	if (boxfd < 0)
		goto done;
	rc = clif_maildir_raw_full(boxfd, file, 0, raw);
done:
	{
		int saved = errno;
		if (boxfd >= 0)
			close(boxfd);
		if (rootfd >= 0)
			close(rootfd);
		errno = saved;
	}
	return rc;
}

static enum clif_key_action open_compose_kind(struct clif_session *s,
                                              enum clif_compose_kind kind)
{
	bool reply_all = kind == CLIF_COMPOSE_REPLY_ALL;
	bool forward = kind == CLIF_COMPOSE_FORWARD;
	struct clif_raw raw = { 0 };
	const struct clif_raw *src;
	bool owned = false;
	int rc;

	if (s->view.open) {
		src = &s->view.raw;
	} else {
		if (cursor_source(s, &raw) < 0) {
			search_note(s, "no message to answer");
			s->need_draw = true;
			return CLIF_KEY_NONE;
		}
		src = &raw;
		owned = true;
	}
	clif_compose_free(&s->compose);
	if (forward)
		rc = clif_compose_forward(&s->compose, src,
		                          compose_from(s), 0,
		                          s->cfg->compose.quote_prefix);
	else
		rc = clif_compose_reply(&s->compose, src, compose_from(s),
		                        reply_all, 0,
		                        s->cfg->compose.quote_prefix);
	if (owned)
		clif_raw_free(&raw);
	if (rc < 0) {
		search_note(s, "cannot answer that message");
		s->need_draw = true;
		return CLIF_KEY_NONE;
	}
	s->compose_open = true;
	search_note(s, forward ? "forwarding the message" :
	            reply_all ? "replying to all" : "replying to the sender");
	s->need_draw = true;
	return CLIF_KEY_COMPOSE;
}

/* ---- 0.5.1 $EDITOR handoff and Drafts ---- */

/* Run the resolved editor on the open draft body. The tty is only
 * suspended while raw mode is on, so key-driven tests (no terminal)
 * still exercise the editor round trip with a fake $EDITOR. */
static enum clif_key_action run_editor(struct clif_session *s)
{
	const char *editor = clif_draft_editor(s->cfg->compose.editor);
	bool tui_active = s->tui != NULL;
	bool raw = !tui_active && s->tty.raw;
	int rc;

	if (tui_active)
		(void)tam_tui_suspend(s->tui);
	else if (raw)
		(void)tam_tty_suspend(&s->tty);
	rc = clif_draft_edit(editor, &s->compose.body);
	if (tui_active) {
		(void)tam_tui_resume(s->tui);
		s->need_draw = true;
	} else if (raw) {
		(void)tam_tty_resume(&s->tty);
		s->need_draw = true;
		s->clear_screen = true;
	}
	if (rc < 0) {
		search_note(s, "editor failed (draft kept)");
		s->need_draw = true;
		return CLIF_KEY_COMPOSE;
	}
	if (rc > 0) {
		s->compose.dirty = true;
		search_note(s, "draft updated");
	} else {
		search_note(s, "draft unchanged");
	}
	s->need_draw = true;
	return CLIF_KEY_COMPOSE;
}

/* Load the cursor (or open pager) message from Drafts back into the
 * compose buffer. Only Drafts messages resume; anywhere else refuses
 * with a note naming the folder. */
static enum clif_key_action resume_draft(struct clif_session *s)
{
	const struct clif_account *account;
	const struct clif_mailbox *box;
	const struct clif_raw *src = NULL;
	struct clif_raw raw = { 0 };
	bool owned = false;
	int rc;

	if (!s->snapshot)
		return CLIF_KEY_NONE;
	account = clif_state_account(&s->state, s->snapshot);
	box = clif_state_mailbox(&s->state, account);
	if (!account || !account->maildir || !box ||
	    strcmp(box->id, CLIF_DRAFTS_ID) != 0) {
		search_note(s, "open Drafts to resume a draft");
		s->need_draw = true;
		return CLIF_KEY_NONE;
	}
	if (s->view.open) {
		src = &s->view.raw;
	} else {
		if (cursor_source(s, &raw) < 0) {
			search_note(s, "no draft to resume");
			s->need_draw = true;
			return CLIF_KEY_NONE;
		}
		src = &raw;
		owned = true;
	}
	clif_compose_free(&s->compose);
	rc = clif_draft_parse(src->bytes, src->total, &s->compose);
	if (owned)
		clif_raw_free(&raw);
	if (rc < 0) {
		search_note(s, "cannot resume that draft");
		s->need_draw = true;
		return CLIF_KEY_NONE;
	}
	s->compose_open = true;
	search_note(s, "resumed the draft (e edits it, p saves it)");
	s->need_draw = true;
	return CLIF_KEY_COMPOSE;
}

static enum clif_key_action save_draft(struct clif_session *s)
{
	const struct clif_account *account;

	if (!s->compose_open) {
		search_note(s, "no open draft (c starts one)");
		s->need_draw = true;
		return CLIF_KEY_NONE;
	}
	if (!s->snapshot)
		return CLIF_KEY_NONE;
	account = clif_state_account(&s->state, s->snapshot);
	if (!account || !account->maildir) {
		search_note(s, "no mail store for this account");
		s->need_draw = true;
		return CLIF_KEY_NONE;
	}
	if (clif_draft_save(account->maildir, &s->compose, NULL, 0) < 0) {
		search_note(s, "cannot save the draft");
		s->need_draw = true;
		return CLIF_KEY_NONE;
	}
	s->compose.dirty = false;
	refresh_after_action(s, CLIF_DRAFTS_ID);
	search_note(s, "saved to Drafts");
	s->need_draw = true;
	return CLIF_KEY_SAVE;
}

static enum clif_key_action detach_attachment(struct clif_session *s)
{
	char name[CLIF_ATTACH_NAME_MAX + 1];
	char note[128];

	if (clif_compose_detach(&s->compose, name, sizeof name) > 0) {
		snprintf(note, sizeof note, "detached %.100s (%zu left)",
		         name, s->compose.attach_count);
		search_note(s, note);
	} else {
		search_note(s, "no attachments to detach");
	}
	s->need_draw = true;
	return CLIF_KEY_COMPOSE;
}

int clif_session_switch_account(struct clif_session *s, size_t index)
{
	const struct clif_account *cur;

	if (!s || !s->snapshot || index >= s->snapshot->account_count)
		return -1;
	cur = clif_state_account(&s->state, s->snapshot);
	if (cur == &s->snapshot->accounts[index])
		return 0;
	free(s->state.account_id);
	s->state.account_id = strdup(s->snapshot->accounts[index].id);
	if (!s->state.account_id)
		return -1;
	free(s->state.mailbox_id);
	s->state.mailbox_id = NULL;
	free(s->state.folder_id);
	s->state.folder_id = NULL;
	free(s->state.cursor_key);
	s->state.cursor_key = NULL;
	for (size_t i = 0; i < s->state.mark_count; i++)
		free(s->state.marks[i]);
	free(s->state.marks);
	s->state.marks = NULL;
	s->state.mark_count = 0;
	for (size_t i = 0; i < s->state.thread_toggle_count; i++)
		free(s->state.thread_toggles[i]);
	free(s->state.thread_toggles);
	s->state.thread_toggles = NULL;
	s->state.thread_toggle_count = 0;
	s->state.viewport_top = 0;
	s->folders_list = (tam_tui_list_t){ 0 };
	s->messages_list = (tam_tui_list_t){ 0 };
	s->tui_view = (tam_tui_view_t){ 0 };
	close_view(s);
	clif_search_clear(&s->search);
	clif_sidebar_clear(&s->sidebar);
	clif_actions_clear(&s->actions);
	if (clif_state_reconcile(&s->state, s->snapshot) < 0)
		return -1;
	{
		const struct clif_account *acc =
			clif_state_account(&s->state, s->snapshot);
		if (acc && acc->maildir && s->state.mailbox_id) {
			(void)clif_accounts_refresh_mailbox(
				s->snapshot, acc->id, s->state.mailbox_id);
			(void)clif_state_reconcile(&s->state, s->snapshot);
		}
	}
	(void)clif_session_refresh_threads(s);
	describe_visible(s);
	s->need_draw = true;
	return 1;
}

static size_t active_account_index(const struct clif_session *s)
{
	const struct clif_account *cur;

	if (!s || !s->snapshot)
		return 0;
	cur = clif_state_account(&s->state, s->snapshot);
	for (size_t i = 0; i < s->snapshot->account_count; i++) {
		if (&s->snapshot->accounts[i] == cur)
			return i;
	}
	return 0;
}

enum clif_key_action clif_session_key(struct clif_session *s,
                                      const tam_key_event_t *ev)
{
	enum clif_context ctx;
	enum clif_intent intent;

	if (!s || !ev)
		return CLIF_KEY_NONE;

	ctx = clif_session_context(s);
	intent = clif_keymap_resolve(&s->keymap, ctx, ev);

	/* One-shot notes live until the next key. */
	s->search.note[0] = '\0';
	if (!clif_sync_running(&s->sync))
		s->job_note[0] = '\0';

	/* The open guide has the keys, but for leaving, redrawing and pause. */
	if (s->state.guide) {
		bool close = intent == CLIF_INTENT_GUIDANCE ||
			(ev->type == TAM_KEY_CHAR && ev->mods == 0 &&
			 ev->codepoint == 'q') || ev->type == TAM_KEY_ESC;

		if (close) {
			s->state.guide = false;
			s->need_draw = true;
			return CLIF_KEY_GUIDE;
		}
		if (intent != CLIF_INTENT_QUIT &&
		    intent != CLIF_INTENT_PAUSE &&
		    intent != CLIF_INTENT_CLEAR_SCREEN)
			return CLIF_KEY_NONE;
	} else if (intent == CLIF_INTENT_GUIDANCE) {
		s->state.guide = true;
		s->need_draw = true;
		return CLIF_KEY_GUIDE;
	}

	/* Active prompt input mode eats every key first. */
	if (s->search.typing)
		return prompt_key(s, ev, intent);

	return clif_session_dispatch_intent(s, intent, ev);
}

enum clif_key_action clif_session_dispatch_intent(struct clif_session *s,
                                                  enum clif_intent intent,
                                                  const tam_key_event_t *ev)
{
	enum clif_context ctx;

	(void)ev;
	if (!s)
		return CLIF_KEY_NONE;
	ctx = clif_session_context(s);

	/* With a draft open, plain a/d in the list mean attach/detach. An
	 * empty-draft check keeps archive/delete unchanged otherwise. */
	if (s->compose_open && ctx == CLIF_CTX_MESSAGES &&
	    s->state.focus == CLIF_PANE_MESSAGES) {
		if (intent == CLIF_INTENT_ARCHIVE_MESSAGE)
			intent = CLIF_INTENT_ATTACH_FILE;
		else if (intent == CLIF_INTENT_DELETE_MESSAGE)
			intent = CLIF_INTENT_DETACH_FILE;
	}

	switch (intent) {
	case CLIF_INTENT_FIND:
		if (ctx == CLIF_CTX_MESSAGES || ctx == CLIF_CTX_VIEW) {
			bool folders = s->state.focus == CLIF_PANE_FOLDERS;

			start_typing(s, false, false, folders);
			return CLIF_KEY_TEXT;
		}
		return CLIF_KEY_NONE;
	case CLIF_INTENT_FIND_BACK:
		if (ctx == CLIF_CTX_MESSAGES || ctx == CLIF_CTX_VIEW) {
			bool folders = s->state.focus == CLIF_PANE_FOLDERS;

			start_typing(s, false, true, folders);
			return CLIF_KEY_TEXT;
		}
		return CLIF_KEY_NONE;
	case CLIF_INTENT_FIND_NEXT:
		if (ctx == CLIF_CTX_MESSAGES || ctx == CLIF_CTX_VIEW)
			return step_match(s, s->search.active_backward ? -1 : 1);
		return CLIF_KEY_NONE;
	case CLIF_INTENT_FIND_PREV:
		if (ctx == CLIF_CTX_MESSAGES || ctx == CLIF_CTX_VIEW)
			return step_match(s, s->search.active_backward ? 1 : -1);
		return CLIF_KEY_NONE;
	case CLIF_INTENT_COMMAND_PROMPT:
		start_typing(s, true, false, false);
		return CLIF_KEY_TEXT;
	case CLIF_INTENT_CANCEL_MODE:
		if (ctx == CLIF_CTX_MESSAGES || ctx == CLIF_CTX_VIEW) {
			if (s->state.focus == CLIF_PANE_FOLDERS &&
			    s->sidebar.filter_active) {
				clif_sidebar_clear_filter(&s->sidebar);
				search_note(s, "folders filter cleared");
				s->need_draw = true;
				return CLIF_KEY_SEARCH;
			}
			if (s->search.filter_active) {
				const struct clif_mailbox *box;
				clif_search_clear_filter(&s->search);
				box = clif_state_mailbox(
					&s->state,
					clif_state_account(&s->state,
					                   s->snapshot));
				ensure_viewport(s, box);
				describe_visible(s);
				s->need_draw = true;
				return CLIF_KEY_SEARCH;
			}
			if (s->search.active) {
				clif_search_clear_search(&s->search);
				s->need_draw = true;
				return CLIF_KEY_SEARCH;
			}
		}
		return CLIF_KEY_NONE;
	case CLIF_INTENT_UPDATE:
		s->need_draw = true;
		return CLIF_KEY_SYNC;

	case CLIF_INTENT_BREAK:
		s->need_draw = true;
		return CLIF_KEY_BREAK;

	case CLIF_INTENT_CLEAR_SCREEN:
		s->need_draw = true;
		s->clear_screen = true;
		return CLIF_KEY_REDRAW;

	case CLIF_INTENT_PAUSE:
		return CLIF_KEY_PAUSE;

	case CLIF_INTENT_QUIT:
		if (s->compose_open) {
			search_note(s,
			            "unsent message (Ctrl+D discards it)");
			s->need_draw = true;
			return CLIF_KEY_NONE;
		}
		s->running = false;
		return CLIF_KEY_QUIT;

	case CLIF_INTENT_FOCUS_NEXT:
		clif_state_focus(&s->state, 1);
		s->need_draw = true;
		return CLIF_KEY_FOCUS_NEXT;

	case CLIF_INTENT_FOCUS_PREV:
		clif_state_focus(&s->state, -1);
		s->need_draw = true;
		return CLIF_KEY_FOCUS_PREV;

	case CLIF_INTENT_TAB_1:
	case CLIF_INTENT_TAB_2:
	case CLIF_INTENT_TAB_3:
	case CLIF_INTENT_TAB_4:
	case CLIF_INTENT_TAB_5:
	case CLIF_INTENT_TAB_6:
	case CLIF_INTENT_TAB_7:
	case CLIF_INTENT_TAB_8:
	case CLIF_INTENT_TAB_9:
	case CLIF_INTENT_TAB_0:
		if (s->snapshot) {
			size_t idx = intent == CLIF_INTENT_TAB_0
				? 9 : (size_t)(intent - CLIF_INTENT_TAB_1);
			(void)clif_session_switch_account(s, idx);
		}
		return CLIF_KEY_SWITCH;

	case CLIF_INTENT_TAB_PREV:
	case CLIF_INTENT_TAB_NEXT:
		if (s->snapshot && s->snapshot->account_count > 1) {
			size_t cur = active_account_index(s);
			size_t n = s->snapshot->account_count;
			size_t next = intent == CLIF_INTENT_TAB_NEXT
				? (cur + 1) % n
				: (cur + n - 1) % n;
			(void)clif_session_switch_account(s, next);
		}
		return CLIF_KEY_SWITCH;

	case CLIF_INTENT_CLOSE:
		/* The draft opened last, so it closes first. */
		if (s->compose_open) {
			clif_compose_free(&s->compose);
			s->compose_open = false;
			search_note(s, "compose discarded");
			s->need_draw = true;
			return CLIF_KEY_CLOSE;
		}
		if (s->view.open) {
			close_view(s);
			s->need_draw = true;
			return CLIF_KEY_CLOSE;
		}
		return CLIF_KEY_NONE;

	case CLIF_INTENT_SAVE:
	case CLIF_INTENT_SAVE_PART:
		if (s->view.open) {
			clif_view_save_part(&s->view, s->view.part_index, ".");
			s->need_draw = true;
			return CLIF_KEY_SAVE;
		}
		return CLIF_KEY_NONE;

	case CLIF_INTENT_OPEN_MESSAGE:
		if (s->state.focus == CLIF_PANE_FOLDERS && s->snapshot) {
			if (switch_folder(s) == 0)
				s->need_draw = true;
			return CLIF_KEY_SWITCH;
		}
		/* fall through */
	case CLIF_INTENT_OPEN:
		if (s->state.focus == CLIF_PANE_FOLDERS && s->snapshot) {
			if (switch_folder(s) == 0)
				s->need_draw = true;
			return CLIF_KEY_SWITCH;
		}
		if (s->state.focus == CLIF_PANE_MESSAGES && s->snapshot &&
		    !s->view.open) {
			if (open_message(s) == 0)
				s->need_draw = true;
			return CLIF_KEY_OPEN;
		}
		return CLIF_KEY_NONE;

	case CLIF_INTENT_COMPOSE:
		if (s->snapshot && !s->view.open &&
		    (ctx == CLIF_CTX_MESSAGES ||
		     ctx == CLIF_CTX_DEFAULT))
			return open_compose_new(s);
		if (s->view.open) {
			search_note(s, "close the viewer first (q)");
			s->need_draw = true;
		}
		return CLIF_KEY_NONE;

	case CLIF_INTENT_REPLY:
	case CLIF_INTENT_REPLY_ALL:
	case CLIF_INTENT_FORWARD:
		if (!s->snapshot ||
		    s->state.focus != CLIF_PANE_MESSAGES)
			return CLIF_KEY_NONE;
		if (ctx == CLIF_CTX_VIEW && !s->view.open)
			return CLIF_KEY_NONE;
		if (ctx == CLIF_CTX_MESSAGES && s->view.open)
			return CLIF_KEY_NONE;
		if (ctx != CLIF_CTX_MESSAGES && ctx != CLIF_CTX_VIEW)
			return CLIF_KEY_NONE;
		return open_compose_kind(s,
		                         intent == CLIF_INTENT_FORWARD ?
		                         CLIF_COMPOSE_FORWARD :
		                         intent == CLIF_INTENT_REPLY_ALL ?
		                         CLIF_COMPOSE_REPLY_ALL :
		                         CLIF_COMPOSE_REPLY);

	case CLIF_INTENT_OPEN_IN_EDITOR:
		if ((ctx != CLIF_CTX_MESSAGES && ctx != CLIF_CTX_VIEW &&
		     ctx != CLIF_CTX_COMPOSE) ||
		    s->state.focus != CLIF_PANE_MESSAGES)
			return CLIF_KEY_NONE;
		if (s->compose_open)
			return run_editor(s);
		return resume_draft(s);

	case CLIF_INTENT_SAVE_DRAFT:
		if ((ctx != CLIF_CTX_MESSAGES && ctx != CLIF_CTX_VIEW &&
		     ctx != CLIF_CTX_COMPOSE) ||
		    s->state.focus != CLIF_PANE_MESSAGES)
			return CLIF_KEY_NONE;
		return save_draft(s);

	case CLIF_INTENT_ATTACH_FILE:
		if (!s->compose_open ||
		    (ctx != CLIF_CTX_MESSAGES && ctx != CLIF_CTX_VIEW &&
		     ctx != CLIF_CTX_COMPOSE) ||
		    s->state.focus != CLIF_PANE_MESSAGES)
			return CLIF_KEY_NONE;
		start_attach(s);
		return CLIF_KEY_TEXT;

	case CLIF_INTENT_DETACH_FILE:
		if (!s->compose_open ||
		    (ctx != CLIF_CTX_MESSAGES && ctx != CLIF_CTX_VIEW &&
		     ctx != CLIF_CTX_COMPOSE) ||
		    s->state.focus != CLIF_PANE_MESSAGES)
			return CLIF_KEY_NONE;
		return detach_attachment(s);

	case CLIF_INTENT_LINE_UP:
	case CLIF_INTENT_LINE_DOWN:
	case CLIF_INTENT_PAGE_UP:
	case CLIF_INTENT_PAGE_DOWN:
	case CLIF_INTENT_BUFFER_START:
	case CLIF_INTENT_BUFFER_END: {
		long step = move_step(s, intent);

		if (s->view.open && s->state.focus == CLIF_PANE_MESSAGES) {
			if (clif_view_scroll(&s->view, step, shown_rows(s)) > 0)
				s->need_draw = true;
			return CLIF_KEY_MOVE;
		}
		if (s->state.focus == CLIF_PANE_FOLDERS && s->snapshot) {
			const struct clif_account *faccount;
			size_t ftotal, fat, fto, fai;

			if (intent != CLIF_INTENT_LINE_UP &&
			    intent != CLIF_INTENT_LINE_DOWN)
				return CLIF_KEY_NONE;
			faccount = clif_state_account(&s->state,
			                                s->snapshot);
			if (!faccount || faccount->mailbox_count == 0)
				return CLIF_KEY_NONE;
			ftotal = clif_sidebar_folder_count(&s->sidebar,
			                                     faccount);
			if (ftotal == 0)
				return CLIF_KEY_MOVE;
			fat = ftotal;
			for (size_t i = 0; i < ftotal; i++) {
				fai = clif_sidebar_folder_index(
					&s->sidebar, faccount, i);
				if (fai < faccount->mailbox_count &&
				    s->state.folder_id &&
				    strcmp(s->state.folder_id,
				           faccount->mailboxes[fai].id) == 0) {
					fat = i;
					break;
				}
			}
			if (fat > ftotal - 1) {
				fto = step == LONG_MAX ? ftotal - 1 : 0;
			} else if (step < 0) {
				size_t up = step == LONG_MIN ?
					fat : (size_t)-step;

				fto = up >= fat ? 0 : fat - up;
			} else {
				size_t down = (size_t)step;

				fto = down >= ftotal - 1 - fat ?
					ftotal - 1 : fat + down;
			}
			if (fto != fat) {
				fai = clif_sidebar_folder_index(
					&s->sidebar, faccount, fto);
				if (fai < faccount->mailbox_count &&
				    clif_state_set_folder(
					    &s->state, s->snapshot,
					    faccount->mailboxes[fai].id) == 0)
					s->need_draw = true;
			}
			return CLIF_KEY_MOVE;
		}
		if (s->state.focus == CLIF_PANE_MESSAGES && s->snapshot) {
			if (move_message_cursor(s, step) > 0) {
				describe_visible(s);
				s->need_draw = true;
			}
			return CLIF_KEY_MOVE;
		}
		return CLIF_KEY_NONE;
	}

	case CLIF_INTENT_TOGGLE_THREAD:
		if (s->state.focus == CLIF_PANE_MESSAGES && s->snapshot &&
		    !s->view.open) {
			if (toggle_thread(s) > 0)
				s->need_draw = true;
			return CLIF_KEY_THREAD;
		}
		return CLIF_KEY_NONE;

	case CLIF_INTENT_CYCLE_VIEW: {
		const struct clif_account *vaccount;
		const struct clif_mailbox *vbox;
		enum clif_view_mode vmode;
		char vnote[64];

		if (s->state.focus != CLIF_PANE_MESSAGES || !s->snapshot ||
		    s->view.open)
			return CLIF_KEY_NONE;
		vaccount = clif_state_account(&s->state, s->snapshot);
		vbox = clif_state_mailbox(&s->state, vaccount);
		if (!vbox)
			return CLIF_KEY_NONE;
		vmode = clif_sidebar_cycle(&s->sidebar);
		research_after_refresh(s);
		if (vmode != CLIF_VIEW_ALL &&
		    cursor_row(s, vbox) >= list_count(s, vbox) &&
		    s->sidebar.vrow_count > 0) {
			size_t mi = s->sidebar.vrows[0];

			if (mi < vbox->message_count)
				(void)clif_state_set_cursor(
					&s->state, s->snapshot,
					vbox->messages[mi].filename);
		}
		ensure_viewport(s, vbox);
		describe_visible(s);
		snprintf(vnote, sizeof vnote, "view: %s (%zu)",
		         clif_sidebar_view_name(vmode), list_count(s, vbox));
		search_note(s, vnote);
		s->need_draw = true;
		return CLIF_KEY_SEARCH;
	}

	case CLIF_INTENT_TOGGLE_MARK: {
		const struct clif_account *account;
		const struct clif_mailbox *box;
		const char *file = NULL;

		if (s->state.focus != CLIF_PANE_MESSAGES || !s->snapshot ||
		    s->view.open)
			return CLIF_KEY_NONE;
		account = clif_state_account(&s->state, s->snapshot);
		box = clif_state_mailbox(&s->state, account);
		if (!box || box->message_count == 0)
			return CLIF_KEY_NONE;
		{
			size_t mi = cursor_row(s, box) < list_count(s, box) ?
				list_msg_index(s, box, cursor_row(s, box)) :
				box->message_count;

			if (mi < box->message_count)
				file = box->messages[mi].filename;
		}
		if (!file)
			return CLIF_KEY_NONE;
		if (clif_state_set_mark(&s->state, s->snapshot, file,
		                        !clif_state_is_marked(&s->state,
		                                              file)) < 0)
			return CLIF_KEY_NONE;
		s->need_draw = true;
		return CLIF_KEY_MARK;
	}

	case CLIF_INTENT_SELECT_ALL: {
		const struct clif_account *account;
		const struct clif_mailbox *box;
		size_t total, marked = 0;

		if (s->state.focus != CLIF_PANE_MESSAGES || !s->snapshot ||
		    s->view.open)
			return CLIF_KEY_NONE;
		account = clif_state_account(&s->state, s->snapshot);
		box = clif_state_mailbox(&s->state, account);
		if (!box)
			return CLIF_KEY_NONE;
		total = list_count(s, box);
		for (size_t i = 0; i < total; i++) {
			size_t mi = list_msg_index(s, box, i);

			if (mi >= box->message_count)
				continue;
			if (clif_state_set_mark(&s->state, s->snapshot,
			                        box->messages[mi].filename,
			                        true) == 0)
				marked++;
		}
		if (marked == 0)
			return CLIF_KEY_NONE;
		s->need_draw = true;
		return CLIF_KEY_MARK;
	}

	case CLIF_INTENT_TOGGLE_READ:
	case CLIF_INTENT_TOGGLE_FLAG:
		if (s->state.focus == CLIF_PANE_MESSAGES && s->snapshot &&
		    !s->view.open) {
			unsigned flag = intent == CLIF_INTENT_TOGGLE_READ
				? CLIF_FLAG_SEEN : CLIF_FLAG_FLAGGED;

			return bulk_toggle_flag(s, flag, intent ==
			                        CLIF_INTENT_TOGGLE_READ ?
			                        "read" : "flagged");
		}
		return CLIF_KEY_NONE;

	case CLIF_INTENT_ARCHIVE_MESSAGE:
		if (s->state.focus == CLIF_PANE_MESSAGES && s->snapshot &&
		    !s->view.open)
			return move_to_folder(s, true);
		return CLIF_KEY_NONE;

	case CLIF_INTENT_DELETE_MESSAGE:
		if (s->state.focus == CLIF_PANE_MESSAGES && s->snapshot &&
		    !s->view.open)
			return move_to_folder(s, false);
		return CLIF_KEY_NONE;

	case CLIF_INTENT_UNDO:
		if (ctx == CLIF_CTX_MESSAGES && s->snapshot && !s->view.open)
			return undo_last(s);
		return CLIF_KEY_NONE;

	case CLIF_INTENT_REDO:
		if (ctx == CLIF_CTX_MESSAGES && s->snapshot && !s->view.open)
			return redo_last(s);
		return CLIF_KEY_NONE;

	case CLIF_INTENT_NEXT_PART:
	case CLIF_INTENT_PREV_PART:
		if (s->view.open && s->state.focus == CLIF_PANE_MESSAGES) {
			int dir = intent == CLIF_INTENT_NEXT_PART ? 1 : -1;
			if (clif_view_cycle_part(&s->view, dir, s->cfg,
			                         view_cols(s)) > 0)
				s->need_draw = true;
			return CLIF_KEY_PART;
		}
		return CLIF_KEY_NONE;

	case CLIF_INTENT_TOGGLE_HEADERS:
		if (s->view.open && s->state.focus == CLIF_PANE_MESSAGES) {
			if (clif_view_toggle_headers(&s->view, s->cfg,
			                             view_cols(s)) > 0)
				s->need_draw = true;
			return CLIF_KEY_HEADERS;
		}
		return CLIF_KEY_NONE;

	case CLIF_INTENT_NEXT_MESSAGE:
	case CLIF_INTENT_PREV_MESSAGE:
		if (s->view.open && s->state.focus == CLIF_PANE_MESSAGES &&
		    s->snapshot) {
			long move = intent == CLIF_INTENT_NEXT_MESSAGE ? 1 : -1;
			if (move_message_cursor(s, move) > 0) {
				close_view(s);
				(void)open_message(s);
				s->need_draw = true;
			}
			return CLIF_KEY_OPEN;
		}
		return CLIF_KEY_NONE;

	default:
		return CLIF_KEY_NONE;
	}
}

static void job_note(struct clif_session *s, const char *text)
{
	snprintf(s->job_note, sizeof s->job_note, "%s", text);
	s->need_draw = true;
}

/* Read the accounts again, so that new folders appear too, and keep the
 * cursor, marks and searches where they were. 0 on success. */
static int reload_mail(struct clif_session *s)
{
	struct clif_snapshot fresh = { 0 };
	const struct clif_account *account;
	char err[300];
	size_t i;

	if (clif_accounts_load_default(&fresh, err, sizeof err) < 0)
		return -1;
	for (i = 0; i < fresh.account_count; i++) {
		if (s->state.account_id &&
		    strcmp(fresh.accounts[i].id, s->state.account_id) == 0)
			break;
	}
	if (i == fresh.account_count) {
		clif_accounts_free(&fresh);
		return -1;
	}
	clif_accounts_free(s->snapshot);
	*s->snapshot = fresh;
	if (s->state.mailbox_id)
		(void)clif_accounts_refresh_mailbox(s->snapshot,
		                                    s->state.account_id,
		                                    s->state.mailbox_id);
	if (clif_state_reconcile(&s->state, s->snapshot) < 0)
		return -1;
	/* It names folders by position, which may have changed. */
	clif_sidebar_clear_filter(&s->sidebar);
	(void)clif_session_refresh_threads(s);
	research_after_refresh(s);
	account = clif_state_account(&s->state, s->snapshot);
	ensure_viewport(s, clif_state_mailbox(&s->state, account));
	describe_visible(s);
	return 0;
}

/* Some mail may have arrived however the download ended. */
static void on_synced(void *user, const char *note)
{
	struct clif_session *s = user;

	job_note(s, note);
	if (reload_mail(s) < 0)
		job_note(s, "cannot read the mail again; restart tam-clif");
}

static void start_sync(struct clif_session *s)
{
	const struct clif_account *account =
		s->snapshot ? clif_state_account(&s->state, s->snapshot) : NULL;

	if (!s->loop || !account || !account->maildir)
		job_note(s, "no account to download");
	else if (clif_sync_running(&s->sync))
		job_note(s, "downloading mail (Ctrl+\\ cancels)");
	else if (clif_sync_start(&s->sync, s->loop, account->id, on_synced,
	                         s) < 0)
		job_note(s, "cannot start the download");
	else
		job_note(s, "downloading mail (Ctrl+\\ cancels)");
}

/* Show a filter result if the view still wants it. */
static void show_filtered(struct clif_session *s,
                          struct clif_filter_result *out)
{
	if (s->view.open && s->view.serial == s->filter_serial &&
	    s->view.part_index == s->filter_part) {
		clif_view_filtered(&s->view, s->filter_part, out);
		(void)clif_view_rebuild(&s->view, s->cfg, view_cols(s));
		if (s->search.active)
			recompute_view_search(s);
		s->need_draw = true;
	}
	clif_filter_result_free(out);
}

static void on_filter_done(void *user, struct clif_filter_result *out)
{
	struct clif_session *s = user;

	s->filter = NULL;
	show_filtered(s, out);
}

/* Keep the one filter job matched to what the view shows. */
static void service_filter(struct clif_session *s)
{
	const struct clif_filter_entry *entry;
	const void *data;
	size_t len;

	if (s->filter && (!s->view.open || !s->view.filter_wanted ||
	                  s->view.serial != s->filter_serial ||
	                  s->view.part_index != s->filter_part)) {
		clif_filter_cancel(s->filter);
		s->filter = NULL;
	}
	if (s->filter || !s->view.open)
		return;
	entry = clif_view_filter_request(&s->view, s->cfg, &data, &len);
	if (!entry)
		return;
	s->filter_serial = s->view.serial;
	s->filter_part = s->view.part_index;
	s->filter = clif_filter_start(s->loop, s->cfg, entry, data, len,
	                              on_filter_done, s);
	if (!s->filter) {
		struct clif_filter_result failed = {
			.outcome = CLIF_FILTER_FAILED
		};

		show_filtered(s, &failed);
	}
}

static void cancel_work(struct clif_session *s)
{
	if (s->filter) {
		struct clif_filter_result failed = {
			.outcome = CLIF_FILTER_FAILED
		};

		clif_filter_cancel(s->filter);
		s->filter = NULL;
		show_filtered(s, &failed);
		job_note(s, "filter cancelled");
	}
	clif_sync_cancel(&s->sync);
}

static void on_tty(int fd, unsigned events, void *data)
{
	struct clif_session *s = data;

	(void)fd;
	(void)events;
	s->tty_ready = true;
}

void clif_session_ensure_viewport(struct clif_session *s,
                                  const struct clif_mailbox *box)
{
	ensure_viewport(s, box);
}

void clif_session_describe_visible(struct clif_session *s)
{
	describe_visible(s);
}

void clif_session_prompt_changed(struct clif_session *s)
{
	prompt_refreshed(s);
}

void clif_session_prompt_submit(struct clif_session *s,
                                enum clif_pane cancel_focus)
{
	apply_prompt(s);
	if (s->search.typing)
		stop_typing(s);
	if (s->state.focus == CLIF_PANE_PROMPT)
		s->state.focus = cancel_focus;
}

void clif_session_prompt_cancel(struct clif_session *s,
                                enum clif_pane cancel_focus)
{
	struct clif_search *se = &s->search;

	if (se->attach) {
		search_note(s, "attach cancelled");
	} else if (se->sidebar) {
		se->sidebar = false;
	} else if (!se->command) {
		clif_search_clear_search(se);
	}
	stop_typing(s);
	s->state.focus = cancel_focus;
}

void clif_session_start_sync(struct clif_session *s)
{
	start_sync(s);
}

void clif_session_cancel_work(struct clif_session *s)
{
	cancel_work(s);
}

/* Append the search, filter and note segments to the status line. */
void clif_session_append_status(const struct clif_session *s, char *status,
                                size_t size)
{
	const struct clif_search *se = &s->search;
	size_t used = strlen(status);
	char dir;

	if (used >= size)
		return;
	if (se->typing) {
		if (se->attach) {
			snprintf(status + used, size - used, " attach:%.*s",
			         (int)CLIF_SEARCH_QUERY_MAX, se->input);
			return;
		}
		if (se->sidebar) {
			snprintf(status + used, size - used, " folders:/%.*s",
			         (int)CLIF_SEARCH_QUERY_MAX, se->input);
			return;
		}
		dir = se->command ? ':' : (se->backward ? '\\' : '/');
		snprintf(status + used, size - used, " %c%.*s", dir,
		         (int)CLIF_SEARCH_QUERY_MAX, se->input);
		return;
	}
	if (s->sidebar.filter_active) {
		snprintf(status + used, size - used, " | folders:%.100s %zu",
		         s->sidebar.query, s->sidebar.folder_count);
		used = strlen(status);
		if (used >= size)
			return;
	}
	if (clif_sidebar_view_active(&s->sidebar)) {
		const struct clif_account *vaccount =
			clif_state_account(&s->state, s->snapshot);
		const struct clif_mailbox *vbox =
			clif_state_mailbox(&s->state, vaccount);

		snprintf(status + used, size - used, " | view:%s %zu",
		         clif_sidebar_view_name(s->sidebar.view),
		         clif_sidebar_view_count(&s->sidebar, vbox,
		                                 &s->threads));
		used = strlen(status);
		if (used >= size)
			return;
	}
	if (se->filter_active) {
		snprintf(status + used, size - used, " | filter:%.100s %zu",
		         se->predicate, se->row_count);
		used = strlen(status);
		if (used >= size)
			return;
	}
	if (se->active && se->query_len > 0) {
		dir = se->active_backward ? '\\' : '/';
		snprintf(status + used, size - used, " | %c%.100s %zu/%zu%s",
		         dir, se->query,
		         se->match_count > 0 ? se->match_pos + 1 : 0,
		         se->match_count, se->overflow ? "+" : "");
		used = strlen(status);
		if (used >= size)
			return;
	}
	if (se->note[0] != '\0')
		snprintf(status + used, size - used, " -- %.100s", se->note);
}

static tam_tui_colors_t tui_colors_for(const char *term, const char *no_color,
                                       int tty_colors)
{
	bool no_color_set = no_color != NULL && no_color[0] != '\0';
	bool dumb = term != NULL && strcasecmp(term, "dumb") == 0;
	bool console = term != NULL && strcasecmp(term, "linux") == 0;

	if (no_color_set || dumb || tty_colors == 0)
		return TAM_TUI_COLORS_NONE;
	if (console)
		return TAM_TUI_COLORS_8;
	return TAM_TUI_COLORS_AUTO;
}

static tam_tui_chars_t tui_chars_for(const struct clif_config *cfg,
                                     const char *term, const char *no_color)
{
	bool no_color_set = no_color != NULL && no_color[0] != '\0';
	bool plain_term = term != NULL &&
		(strcasecmp(term, "linux") == 0 || strcasecmp(term, "dumb") == 0);

	if (cfg) {
		if (cfg->ui.ascii == CLIF_ASCII_YES)
			return TAM_TUI_CHARS_ASCII;
		if (cfg->ui.ascii == CLIF_ASCII_NO)
			return TAM_TUI_CHARS_UNICODE;
	}
	return (plain_term || no_color_set) ?
		TAM_TUI_CHARS_ASCII : TAM_TUI_CHARS_AUTO;
}

static void dispatch_tui_events(struct clif_session *s, const tam_tui_event_t *ev)
{
	clif_ui_event(s, ev);
}

int clif_session_run(const struct clif_config *cfg,
                     struct clif_snapshot *snapshot, char *err, size_t errlen)
{
	struct clif_session s;
	unsigned char buf[512];
	uint64_t fed = 0;
	int status = 0, resize_fd, keys_fd = -1;
	const char *term = getenv("TERM");
	const char *no_color = getenv("NO_COLOR");
	/* Demo is const; flag toggles no-op without a maildir path. */
	static struct clif_snapshot demo = { 0 };

	clif_session_init(&s, cfg, term, no_color);
	s.tui_actions = clif_binds_new(true, err, errlen);
	if (!s.tui_actions) {
		clif_session_free(&s);
		return -1;
	}
	if (tam_tty_open(&s.tty, STDIN_FILENO, STDOUT_FILENO) < 0) {
		clif_session_free(&s);
		set_err(err, errlen, "cannot open the terminal");
		return -1;
	}
	if (!s.tty.interactive) {
		tam_tty_close(&s.tty);
		clif_session_free(&s);
		return 0;
	}

	if (!snapshot || snapshot->account_count == 0) {
		demo = demo_snapshot;
		snapshot = &demo;
	}
	s.snapshot = snapshot;
	if (clif_state_reconcile(&s.state, snapshot) < 0) {
		set_err(err, errlen, "cannot initialize mailbox state: out of memory");
		tam_tty_close(&s.tty);
		clif_session_free(&s);
		return -1;
	}
	(void)clif_session_refresh_threads(&s);

	s.display = clif_display_detect(cfg, term, no_color,
	                                s.tty.colors, s.tty.sync_output);
	resize_fd = tam_tty_watch_resize(&s.tty);
	const tam_tui_options_t topt = {
		.tty = &s.tty,
		.colors = tui_colors_for(term, no_color, s.tty.colors),
		.chars = tui_chars_for(cfg, term, no_color),
	};
	s.tui = tam_tui_open(&topt);
	if (!s.tui) {
		set_err(err, errlen, "cannot set up the terminal: %s",
		        strerror(errno));
		tam_tty_close(&s.tty);
		clif_session_free(&s);
		return -1;
	}
	tam_tui_guide_set(s.tui, "tam-clif");
	tam_tui_use(s.tui, s.tui_actions, clif_ui_view_name(&s.state, &s.view));

	keys_fd = tam_tui_keys_watch(s.tui_actions);
	if (keys_fd >= 0)
		tam_tty_watch_fd(&s.tty, keys_fd);

	s.loop = tam_loop_new();
	s.view.defer_filters = true;
	if (!s.loop || resize_fd < 0 ||
	    tam_loop_watch(s.loop, STDIN_FILENO, TAM_FD_READ, on_tty, &s) < 0 ||
	    tam_loop_watch(s.loop, resize_fd, TAM_FD_READ, on_tty, &s) < 0 ||
	    (keys_fd >= 0 &&
	     tam_loop_watch(s.loop, keys_fd, TAM_FD_READ, on_tty, &s) < 0) ||
	    (s.tty.guide_fd >= 0 &&
	     tam_loop_watch(s.loop, s.tty.guide_fd, TAM_FD_READ, on_tty, &s) < 0)) {
		set_err(err, errlen, "cannot set up the event loop: %s",
		        strerror(errno));
		status = -1;
		goto done;
	}

	while (s.running) {
		tam_tui_event_t ev;
		int n;

		service_filter(&s);
		if (s.need_draw) {
			if (clif_ui_draw(&s) < 0) {
				set_err(err, errlen, "cannot draw the screen");
				status = -1;
				break;
			}
			s.need_draw = false;
		}

		/* A lone Escape is complete after 50 ms of silence. */
		int wait = -1;

		if (tam_tui_waiting(s.tui)) {
			uint64_t quiet = tam_loop_now_ms(NULL) - fed;

			wait = quiet < 50 ? (int)(50 - quiet) : 0;
		}
		s.tty_ready = false;
		if (tam_loop_iterate(s.loop, wait) < 0) {
			set_err(err, errlen, "cannot wait for input: %s",
			        strerror(errno));
			status = -1;
			break;
		}
		n = s.tty_ready ? tam_tty_read(&s.tty, buf, sizeof buf, 0) : 0;
		if (n == 0) {
			if (tam_tui_waiting(s.tui) &&
			    tam_loop_now_ms(NULL) - fed >= 50) {
				while (tam_tui_timeout(s.tui, &ev) == 1) {
					dispatch_tui_events(&s, &ev);
					if (!s.running)
						break;
				}
			}
			continue;
		}
		if (n == TAM_TTY_EOF)
			break;
		if (n == TAM_TTY_RESIZED) {
			(void)tam_tui_resize(s.tui, s.tty.rows, s.tty.cols);
			if (s.view.open)
				(void)clif_view_rebuild(&s.view, cfg,
				                        view_cols(&s));
			else
				describe_visible(&s);
			s.need_draw = true;
			continue;
		}
		if (n == TAM_TTY_WOKEN) {
			if (keys_fd >= 0 &&
			    tam_tui_keys_signaled(s.tui_actions, keys_fd)) {
				char kerr[160] = "";

				if (tam_tui_actions_reload(s.tui_actions, kerr,
				                           sizeof kerr) < 0) {
					snprintf(s.search.note,
					         sizeof s.search.note,
					         "%.120s",
					         kerr[0] ? kerr :
					         "key reload failed");
				} else {
					snprintf(s.search.note,
					         sizeof s.search.note,
					         "reloaded keys");
				}
				s.need_draw = true;
			}
			continue;
		}
		if (n < 0) {
			if (errno == EINTR)
				continue;
			set_err(err, errlen, "cannot read the terminal: %s",
			        strerror(errno));
			status = -1;
			break;
		}

		size_t off = 0;
		fed = tam_loop_now_ms(NULL);
		while (off < (size_t)n && s.running) {
			int took = tam_tui_feed(s.tui, buf + off, (size_t)n - off);
			if (took <= 0)
				break;
			off += (size_t)took;
			while (tam_tui_next(s.tui, &ev) == 1) {
				dispatch_tui_events(&s, &ev);
				if (!s.running)
					break;
			}
		}
	}

done:
	if (keys_fd >= 0) {
		tam_tty_watch_fd(&s.tty, -1);
		if (s.loop)
			tam_loop_unwatch(s.loop, keys_fd);
		close(keys_fd);
	}
	clif_session_free(&s);
	return status;
}
