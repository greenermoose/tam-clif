/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: folder sidebar search and virtual views (0.4.4).
 *
 * The sidebar filter projects the account's folder list by
 * case-insensitive substring over folder ids and labels. Virtual views
 * (Unread, Flagged) project the open mailbox's natural row order through
 * a Maildir flag predicate, with no indexer and no I/O: flags parse
 * straight from the basename. All state here is ephemeral view state on
 * clif_session; folder highlight, cursor, marks and collapse state stay
 * in clif_state keyed by stable identity.
 */
#ifndef TAM_CLIF_SIDEBAR_H
#define TAM_CLIF_SIDEBAR_H

#include <stdbool.h>
#include <stddef.h>

#include "search.h"

enum clif_view_mode {
	CLIF_VIEW_ALL = 0,
	CLIF_VIEW_UNREAD,
	CLIF_VIEW_FLAGGED,
	CLIF_VIEW_COUNT
};

struct clif_sidebar {
	/* Folder search-by-name: query plus the matching mailbox indices
	 * in account order. Inactive means every folder shows. */
	bool filter_active;
	char query[CLIF_SEARCH_QUERY_MAX + 1];
	size_t query_len;
	size_t *folders;
	size_t folder_count;
	/* Virtual view over the open mailbox: the matching message indices
	 * in natural (thread-visible, or mailbox) order. ALL keeps no rows. */
	enum clif_view_mode view;
	size_t *vrows;
	size_t vrow_count;
};

struct clif_account;
struct clif_mailbox;
struct clif_thread_tree;

void clif_sidebar_init(struct clif_sidebar *sb);
void clif_sidebar_free(struct clif_sidebar *sb);

/* Forget the folder filter, the virtual view, or both (mailbox switch
 * clears the view and keeps the folder filter). */
void clif_sidebar_clear_filter(struct clif_sidebar *sb);
void clif_sidebar_clear_view(struct clif_sidebar *sb);
void clif_sidebar_clear(struct clif_sidebar *sb);

/* Cycle ALL -> Unread -> Flagged -> ALL. */
enum clif_view_mode clif_sidebar_cycle(struct clif_sidebar *sb);
const char *clif_sidebar_view_name(enum clif_view_mode view);
bool clif_sidebar_view_active(const struct clif_sidebar *sb);

/* True when a message with Maildir info flags belongs in the view. */
bool clif_sidebar_match_view(unsigned flags, enum clif_view_mode view);

/* Rebuild the folder projection from the query over folder ids and
 * labels. An empty query deactivates the filter. */
void clif_sidebar_recompute_folders(struct clif_sidebar *sb,
                                    const struct clif_account *account);

/* Rebuild the virtual-view rows from the natural row order. ALL frees
 * the rows. */
void clif_sidebar_recompute_view(struct clif_sidebar *sb,
                                 const struct clif_mailbox *box,
                                 const struct clif_thread_tree *threads);

/* Folder projection for the Folders pane: account mailbox indices in
 * display order, or every folder when the filter is inactive. */
size_t clif_sidebar_folder_count(const struct clif_sidebar *sb,
                                 const struct clif_account *account);
size_t clif_sidebar_folder_index(const struct clif_sidebar *sb,
                                 const struct clif_account *account,
                                 size_t row);

/* Virtual message projection for the Messages pane: mailbox message
 * indices in display order, or the natural row when the view is ALL. */
size_t clif_sidebar_view_count(const struct clif_sidebar *sb,
                               const struct clif_mailbox *box,
                               const struct clif_thread_tree *threads);
size_t clif_sidebar_view_index(const struct clif_sidebar *sb,
                               const struct clif_mailbox *box,
                               const struct clif_thread_tree *threads,
                               size_t row);

#endif
