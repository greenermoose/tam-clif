/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: folder sidebar search and virtual views (0.4.4).
 */
#include "sidebar.h"

#include "maildir.h"
#include "state.h"
#include "thread.h"

#include <stdlib.h>
#include <string.h>

void clif_sidebar_init(struct clif_sidebar *sb)
{
	if (!sb)
		return;
	memset(sb, 0, sizeof *sb);
}

void clif_sidebar_free(struct clif_sidebar *sb)
{
	if (!sb)
		return;
	free(sb->folders);
	free(sb->vrows);
	clif_sidebar_init(sb);
}

void clif_sidebar_clear_filter(struct clif_sidebar *sb)
{
	if (!sb)
		return;
	free(sb->folders);
	sb->folders = NULL;
	sb->filter_active = false;
	sb->query[0] = '\0';
	sb->query_len = 0;
	sb->folder_count = 0;
}

void clif_sidebar_clear_view(struct clif_sidebar *sb)
{
	if (!sb)
		return;
	free(sb->vrows);
	sb->vrows = NULL;
	sb->view = CLIF_VIEW_ALL;
	sb->vrow_count = 0;
}

void clif_sidebar_clear(struct clif_sidebar *sb)
{
	if (!sb)
		return;
	clif_sidebar_clear_filter(sb);
	clif_sidebar_clear_view(sb);
}

enum clif_view_mode clif_sidebar_cycle(struct clif_sidebar *sb)
{
	if (!sb)
		return CLIF_VIEW_ALL;
	sb->view = (enum clif_view_mode)((sb->view + 1) % CLIF_VIEW_COUNT);
	return sb->view;
}

const char *clif_sidebar_view_name(enum clif_view_mode view)
{
	switch (view) {
	case CLIF_VIEW_UNREAD:
		return "unread";
	case CLIF_VIEW_FLAGGED:
		return "flagged";
	case CLIF_VIEW_ALL:
	default:
		return "all";
	}
}

bool clif_sidebar_view_active(const struct clif_sidebar *sb)
{
	return sb && sb->view != CLIF_VIEW_ALL;
}

bool clif_sidebar_match_view(unsigned flags, enum clif_view_mode view)
{
	switch (view) {
	case CLIF_VIEW_UNREAD:
		return (flags & CLIF_FLAG_SEEN) == 0;
	case CLIF_VIEW_FLAGGED:
		return (flags & CLIF_FLAG_FLAGGED) != 0;
	case CLIF_VIEW_ALL:
	default:
		return true;
	}
}

void clif_sidebar_recompute_folders(struct clif_sidebar *sb,
                                    const struct clif_account *account)
{
	size_t i;

	free(sb->folders);
	sb->folders = NULL;
	sb->folder_count = 0;
	if (!sb->filter_active || sb->query_len == 0 || !account)
		return;
	for (i = 0; i < account->mailbox_count; i++) {
		const struct clif_mailbox *folder = &account->mailboxes[i];
		bool hit = clif_search_match(folder->id, strlen(folder->id),
		                             sb->query, sb->query_len) ||
		           clif_search_match(folder->label,
		                             strlen(folder->label),
		                             sb->query, sb->query_len);

		if (!hit)
			continue;
		if (clif_search_push(&sb->folders, &sb->folder_count, i) != 0)
			break;
	}
}

static size_t natural_count(const struct clif_mailbox *box,
                            const struct clif_thread_tree *threads)
{
	if (threads && threads->active)
		return threads->visible_count;
	return box ? box->message_count : 0;
}

static size_t natural_msg_index(const struct clif_mailbox *box,
                                const struct clif_thread_tree *threads,
                                size_t row)
{
	size_t mi;

	if (threads && threads->active) {
		if (row >= threads->visible_count)
			return box ? box->message_count : 0;
		mi = threads->nodes[threads->visible[row]].msg_index;
		return box && mi < box->message_count ? mi : box->message_count;
	}
	return row;
}

void clif_sidebar_recompute_view(struct clif_sidebar *sb,
                                 const struct clif_mailbox *box,
                                 const struct clif_thread_tree *threads)
{
	size_t total, i;

	free(sb->vrows);
	sb->vrows = NULL;
	sb->vrow_count = 0;
	if (!sb || sb->view == CLIF_VIEW_ALL || !box)
		return;
	total = natural_count(box, threads);
	for (i = 0; i < total; i++) {
		size_t mi = natural_msg_index(box, threads, i);

		if (mi >= box->message_count)
			continue;
		if (!clif_sidebar_match_view(
			    clif_maildir_flags(box->messages[mi].filename),
			    sb->view))
			continue;
		if (sb->vrow_count >= CLIF_SEARCH_HITS_MAX)
			break;
		if (clif_search_push(&sb->vrows, &sb->vrow_count, mi) != 0)
			break;
	}
}

size_t clif_sidebar_folder_count(const struct clif_sidebar *sb,
                                 const struct clif_account *account)
{
	if (!sb || !sb->filter_active)
		return account ? account->mailbox_count : 0;
	return sb->folder_count;
}

size_t clif_sidebar_folder_index(const struct clif_sidebar *sb,
                                 const struct clif_account *account,
                                 size_t row)
{
	size_t ai;

	if (!sb || !sb->filter_active)
		return row;
	if (row >= sb->folder_count || !account)
		return account ? account->mailbox_count : 0;
	ai = sb->folders[row];
	return ai < account->mailbox_count ? ai : account->mailbox_count;
}

size_t clif_sidebar_view_count(const struct clif_sidebar *sb,
                               const struct clif_mailbox *box,
                               const struct clif_thread_tree *threads)
{
	if (!sb || sb->view == CLIF_VIEW_ALL)
		return natural_count(box, threads);
	return sb->vrow_count;
}

size_t clif_sidebar_view_index(const struct clif_sidebar *sb,
                               const struct clif_mailbox *box,
                               const struct clif_thread_tree *threads,
                               size_t row)
{
	size_t mi;

	if (!sb || sb->view == CLIF_VIEW_ALL)
		return natural_msg_index(box, threads, row);
	if (row >= sb->vrow_count)
		return box ? box->message_count : 0;
	mi = sb->vrows[row];
	return box && mi < box->message_count ? mi : box->message_count;
}
