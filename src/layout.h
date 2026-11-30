/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: four-pane screen layout and rendering.
 *
 * The compositor owns geometry, focus and placeholder content. It writes
 * through a sink so tests can capture a frame without a terminal. Nothing
 * here reads mail or touches terminal modes.
 */
#ifndef TAM_CLIF_LAYOUT_H
#define TAM_CLIF_LAYOUT_H

#include <stdbool.h>
#include <stddef.h>

#include "config.h"

struct clif_display; /* defined in session.h */

enum clif_pane {
	CLIF_PANE_TABS = 0,
	CLIF_PANE_FOLDERS,
	CLIF_PANE_MESSAGES,
	CLIF_PANE_PROMPT,
	CLIF_PANE_COUNT
};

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
	enum clif_pane focus;
	bool help_bar;
};

/* Fill the four pane rectangles for a screen of rows by cols. Values below
 * one are treated as one. A pane may get zero rows on a tiny terminal; the
 * renderer skips those panes. */
void clif_layout_compute(struct clif_layout *l, int rows, int cols,
                         const struct clif_config *cfg);

/* Move focus by one pane in either direction, wrapping around. */
void clif_layout_focus(struct clif_layout *l, int step);

/* Pane title used in the border and by tests. */
const char *clif_pane_title(enum clif_pane pane);

/* Write one whole frame. status is a caller-built single-line string. A
 * failing sink makes the frame fail. 0 on success, -1 otherwise. */
typedef int (*clif_sink_t)(void *ctx, const char *buf, size_t len);
int clif_layout_draw(const struct clif_layout *l,
                     const struct clif_display *d,
                     const char *status, clif_sink_t sink, void *ctx);

#endif
