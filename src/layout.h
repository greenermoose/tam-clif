/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: four-pane screen layout and rendering.
 *
 * The compositor computes geometry and reads session state. It writes
 * through a sink so tests can capture a frame without a terminal. Nothing
 * here reads mail or touches terminal modes.
 */
#ifndef TAM_CLIF_LAYOUT_H
#define TAM_CLIF_LAYOUT_H

#include <stdbool.h>
#include <stddef.h>

#include "config.h"
#include "state.h"
#include "thread.h"
#include "view.h"

struct clif_display; /* defined in session.h */
struct clif_sidebar;
struct clif_search;

struct clif_rect {
	int row; /* 1-based */
	int col; /* 1-based */
	int rows;
	int cols;
};

struct clif_layout {
	int rows;
	int cols;
	struct clif_rect panes[CLIF_PANE_COUNT];
	bool help_bar;
};

/* Fill the four pane rectangles for a screen of rows by cols. Values below
 * one are treated as one. A pane may get zero rows on a tiny terminal; the
 * renderer skips those panes. */
void clif_layout_compute(struct clif_layout *l, int rows, int cols,
                         const struct clif_config *cfg);

/* Pane title used in the border and by tests. */
const char *clif_pane_title(enum clif_pane pane);

/* Optional Messages-pane row projection for the :filter virtual view
 * (or a virtual mailbox view): row i shows box->messages[rows[i]].
 * NULL selects the natural order (thread-visible rows, or mailbox
 * order when threading is off). */
struct clif_msg_filter {
	const size_t *rows;
	size_t count;
};

/* Optional Folders-pane row projection for sidebar search-by-name:
 * row i shows account->mailboxes[rows[i]]. NULL shows every folder. */
struct clif_folder_filter {
	const size_t *rows;
	size_t count;
};

/* Write one whole frame. status is a caller-built single-line string.
 * When view is open, the Messages pane shows the pager instead of the
 * list. A failing sink makes the frame fail. 0 on success, -1 otherwise. */
typedef int (*clif_sink_t)(void *ctx, const char *buf, size_t len);
int clif_layout_draw(const struct clif_layout *l,
                     const struct clif_display *d,
                     const struct clif_state *state,
                     const struct clif_snapshot *snapshot,
                     const struct clif_view *view,
                     const struct clif_thread_tree *threads,
                     const struct clif_msg_filter *filter,
                     const struct clif_folder_filter *folder_filter,
                     const char *status, clif_sink_t sink, void *ctx);

#endif
