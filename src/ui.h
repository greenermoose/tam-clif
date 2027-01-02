/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: shared libtam-tui rendering and event handling.
 */
#ifndef TAM_CLIF_UI_H
#define TAM_CLIF_UI_H

#include <stdbool.h>
#include <stddef.h>

#include <tam_tui.h>

#include "config.h"
#include "layout.h"
#include "search.h"
#include "sidebar.h"
#include "state.h"
#include "thread.h"
#include "view.h"

struct clif_session;

enum clif_prompt_kind {
	CLIF_PROMPT_NONE = 0,
	CLIF_PROMPT_FIND_FWD,
	CLIF_PROMPT_FIND_BWD,
	CLIF_PROMPT_FOLDERS,
	CLIF_PROMPT_COMMAND,
	CLIF_PROMPT_ATTACH
};

/* Active libtam-tui action view name for state and view. */
const char *clif_ui_view_name(const struct clif_state *state,
                              const struct clif_view *view);

/* Compute the side-by-side Folders and Messages pane rectangles inside body. */
void clif_ui_split_rects(tam_tui_rect_t body, const struct clif_config *cfg,
                         tam_tui_rect_t out[2]);

/* Render one frame onto tui using libtam-tui primitives. Returns 0 or -1. */
int clif_ui_render(tam_tui_t *tui, const tam_tui_actions_t *actions,
                   const struct clif_config *cfg,
                   const struct clif_state *state,
                   const struct clif_snapshot *snapshot,
                   const struct clif_view *view,
                   const struct clif_thread_tree *threads,
                   const struct clif_msg_filter *filter,
                   const struct clif_folder_filter *folder_filter,
                   const struct clif_sidebar *sidebar,
                   const struct clif_search *search,
                   const char *status,
                   tam_tui_list_t *folders_list,
                   tam_tui_list_t *messages_list,
                   tam_tui_view_t *tui_view);

/* Draw the current session frame to s->tui. Returns 0 or -1. */
int clif_ui_draw(struct clif_session *s);

/* Handle one event emitted by tam_tui_next / tam_tui_timeout. */
void clif_ui_event(struct clif_session *s, const tam_tui_event_t *ev);

/* Open the shared Guide overlay with context matching the current pane. */
void clif_ui_open_guide(tam_tui_t *tui, const struct clif_state *state,
                        const struct clif_view *view);

/* Visible message/view row count and column width for the current session. */
size_t clif_ui_shown_rows(const struct clif_session *s);
int clif_ui_view_cols(const struct clif_session *s);

#endif
