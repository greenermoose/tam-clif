/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: layout geometry and off-screen test bridge over libtam-tui.
 */
#include "layout.h"

#include "binds.h"
#include "session.h"
#include "ui.h"

#include <tam_tui.h>

#include <string.h>

void clif_layout_compute(struct clif_layout *l, int rows, int cols,
                         const struct clif_config *cfg)
{
	tam_tui_rect_t body;
	tam_tui_rect_t area[2];
	int prompt_rows;
	int middle;

	memset(l, 0, sizeof *l);
	if (rows < 1)
		rows = 1;
	if (cols < 1)
		cols = 1;
	l->rows = rows;
	l->cols = cols;
	l->help_bar = cfg ? cfg->ui.help_bar : true;

	prompt_rows = l->help_bar && rows >= 7 ? 2 : 1;
	if (prompt_rows > rows)
		prompt_rows = rows;
	middle = rows - 1 - prompt_rows;
	if (middle < 0)
		middle = 0;

	body.row = 1;
	body.col = 0;
	body.rows = rows > 2 ? rows - 2 : 0;
	body.cols = cols;
	clif_ui_split_rects(body, cfg, area);

	l->panes[CLIF_PANE_TABS].row = 1;
	l->panes[CLIF_PANE_TABS].col = 1;
	l->panes[CLIF_PANE_TABS].rows = rows >= 3 ? 1 : 0;
	l->panes[CLIF_PANE_TABS].cols = cols;

	l->panes[CLIF_PANE_FOLDERS].row = 2;
	l->panes[CLIF_PANE_FOLDERS].col = 1;
	l->panes[CLIF_PANE_FOLDERS].rows = middle;
	l->panes[CLIF_PANE_FOLDERS].cols = area[0].cols;

	l->panes[CLIF_PANE_MESSAGES].row = 2;
	l->panes[CLIF_PANE_MESSAGES].col = area[1].col + 1;
	l->panes[CLIF_PANE_MESSAGES].rows = middle;
	l->panes[CLIF_PANE_MESSAGES].cols = area[1].cols;

	l->panes[CLIF_PANE_PROMPT].row = rows - prompt_rows + 1;
	l->panes[CLIF_PANE_PROMPT].col = 1;
	l->panes[CLIF_PANE_PROMPT].rows = prompt_rows;
	l->panes[CLIF_PANE_PROMPT].cols = cols;
}

const char *clif_pane_title(enum clif_pane pane)
{
	switch (pane) {
	case CLIF_PANE_TABS:
		return "Accounts";
	case CLIF_PANE_FOLDERS:
		return "Folders";
	case CLIF_PANE_MESSAGES:
		return "Messages";
	case CLIF_PANE_PROMPT:
		return "Status";
	default:
		return "";
	}
}

int clif_layout_draw(const struct clif_layout *l,
                     const struct clif_display *d,
                     const struct clif_state *state,
                     const struct clif_snapshot *snapshot,
                     const struct clif_view *view,
                     const struct clif_thread_tree *threads,
                     const struct clif_msg_filter *filter,
                     const struct clif_folder_filter *folder_filter,
                     const char *status, clif_sink_t sink, void *ctx)
{
	tam_tui_options_t topt = { 0 };
	tam_tui_t *tui;
	tam_tui_actions_t *actions;
	tam_tui_list_t folders_list = { 0 };
	tam_tui_list_t messages_list = { 0 };
	tam_tui_view_t tui_view = { 0 };
	struct clif_config cfg;
	char err[128] = "";
	int rc;

	if (!l || !d || !state || !snapshot || !sink)
		return -1;
	if (clif_config_init(&cfg) < 0)
		return -1;
	cfg.ui.ascii = d->ascii ? CLIF_ASCII_YES : CLIF_ASCII_NO;
	if (l->panes[CLIF_PANE_FOLDERS].cols >= 8)
		cfg.ui.sidebar_width = l->panes[CLIF_PANE_FOLDERS].cols;

	topt.rows = l->rows;
	topt.cols = l->cols;
	topt.colors = d->color ? TAM_TUI_COLORS_256 : TAM_TUI_COLORS_NONE;
	topt.chars = d->ascii ? TAM_TUI_CHARS_ASCII : TAM_TUI_CHARS_UNICODE;
	topt.write = sink;
	topt.ctx = ctx;

	tui = tam_tui_open(&topt);
	if (!tui) {
		clif_config_free(&cfg);
		return -1;
	}
	actions = clif_binds_new(false, err, sizeof err);
	if (actions)
		tam_tui_use(tui, actions, clif_ui_view_name(state, view));
	if (state->guide)
		clif_ui_open_guide(tui, state, view);

	rc = clif_ui_render(tui, actions, &cfg, state, snapshot, view, threads,
	                    filter, folder_filter, NULL, NULL, status,
	                    &folders_list, &messages_list, &tui_view);
	tam_tui_close(tui);
	tam_tui_actions_free(actions);
	clif_config_free(&cfg);
	return rc;
}
