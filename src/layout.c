/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: four-pane screen compositor.
 *
 * Every frame is built from bounded writes: no pane draws outside its
 * rectangle, and all text is fitted to cells with tam_uni_fit. The pane
 * focus is shown by a marker in the title and, when available, by colour.
 */
#include "layout.h"

#include "session.h"

#include <tam_tui.h>
#include <tam_uni.h>

#include <stdio.h>
#include <string.h>

struct glyphs {
	const char *tl, *tr, *bl, *br, *h, *v;
};

static void glyphs_get(bool ascii, struct glyphs *g)
{
	if (ascii) {
		g->tl = "+";
		g->tr = "+";
		g->bl = "+";
		g->br = "+";
		g->h = "-";
		g->v = "|";
	} else {
		g->tl = "┌";
		g->tr = "┐";
		g->bl = "└";
		g->br = "┘";
		g->h = "─";
		g->v = "│";
	}
}

struct painter {
	clif_sink_t sink;
	void *ctx;
	bool ascii;
	bool color;
	enum clif_pane focus;
	bool guide;
	int failed;
};

static void put(struct painter *p, const char *buf, size_t len)
{
	if (p->failed || p->sink(p->ctx, buf, len) < 0)
		p->failed = 1;
}

static void text(struct painter *p, const char *s)
{
	put(p, s, strlen(s));
}

static void cursor(struct painter *p, int row, int col)
{
	char buf[32];
	int n = snprintf(buf, sizeof buf, "\033[%d;%dH", row, col);

	if (n > 0 && (size_t)n < sizeof buf)
		put(p, buf, (size_t)n);
}

static void sgr(struct painter *p, const char *code)
{
	char buf[16];
	int n = snprintf(buf, sizeof buf, "\033[%sm", code);

	if (n > 0 && (size_t)n < sizeof buf)
		put(p, buf, (size_t)n);
}

static void repeat(struct painter *p, const char *glyph, int count)
{
	char chunk[96];
	size_t glen = strlen(glyph);
	size_t per;

	if (count <= 0 || glen == 0 || glen > sizeof chunk)
		return;
	per = sizeof chunk / glen;
	for (size_t i = 0; i < per * glen; i++)
		chunk[i] = glyph[i % glen];
	while (count > 0) {
		size_t cells = (size_t)count;

		if (cells > per)
			cells = per;
		put(p, chunk, cells * glen);
		count -= (int)cells;
	}
}

static void cell_text(struct painter *p, const char *s, int cells)
{
	char fitted[256];
	char spaces[64];
	int width;

	if (cells <= 0)
		return;
	memset(spaces, ' ', sizeof spaces);
	if (!s)
		s = "";
	size_t len = strlen(s);
	if (p->ascii) {
		width = 0;
		while (len && width < cells && (size_t)width < sizeof fitted - 1) {
			uint32_t cp;
			size_t n = tam_utf8_decode(s, len, &cp);
			fitted[width++] = cp < 0x80 ? (char)cp : '?';
			s += n;
			len -= n;
		}
		fitted[width] = '\0';
	} else {
		width = tam_uni_fit(s, len, cells, fitted, sizeof fitted);
	}
	if (width < 0)
		width = 0;
	text(p, fitted);
	while (width < cells) {
		int n = cells - width;

		if (n > (int)sizeof spaces)
			n = (int)sizeof spaces;
		put(p, spaces, (size_t)n);
		width += n;
	}
}

void clif_layout_compute(struct clif_layout *l, int rows, int cols,
                         const struct clif_config *cfg)
{
	int prompt_rows;
	int middle;
	int sidebar;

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

	sidebar = cfg ? cfg->ui.sidebar_width : 24;
	if (sidebar < 8)
		sidebar = 8;
	if (sidebar > cols - 12)
		sidebar = cols - 12;
	if (sidebar < 1)
		sidebar = 1;
	if (sidebar > cols)
		sidebar = cols;

	l->panes[CLIF_PANE_TABS].row = 1;
	l->panes[CLIF_PANE_TABS].col = 1;
	l->panes[CLIF_PANE_TABS].rows = rows >= 3 ? 1 : 0;
	l->panes[CLIF_PANE_TABS].cols = cols;

	l->panes[CLIF_PANE_FOLDERS].row = 2;
	l->panes[CLIF_PANE_FOLDERS].col = 1;
	l->panes[CLIF_PANE_FOLDERS].rows = middle;
	l->panes[CLIF_PANE_FOLDERS].cols = sidebar;

	l->panes[CLIF_PANE_MESSAGES].row = 2;
	l->panes[CLIF_PANE_MESSAGES].col = sidebar + 1;
	l->panes[CLIF_PANE_MESSAGES].rows = middle;
	l->panes[CLIF_PANE_MESSAGES].cols = cols - sidebar;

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

static void draw_tabs(struct painter *p, const struct clif_rect *r,
                      const struct clif_snapshot *snapshot,
                      const struct clif_account *active)
{
	bool focused = p->focus == CLIF_PANE_TABS;

	if (r->rows <= 0 || r->cols <= 0)
		return;
	if (focused && p->color)
		sgr(p, "7");
	cursor(p, r->row, r->col);
	text(p, focused ? "*" : " ");

	int remaining = r->cols - 1;
	for (size_t i = 0; i < snapshot->account_count && remaining > 2; i++) {
		const struct clif_account *account = &snapshot->accounts[i];
		int width = tam_uni_str_width(account->label, strlen(account->label));

		if (width < 0)
			width = 0;
		if (width > remaining - 2)
			width = remaining - 2;
		text(p, account == active ? ">" : " ");
		cell_text(p, account->label, width);
		text(p, " ");
		remaining -= width + 2;
	}
	repeat(p, " ", remaining);
	if (focused && p->color)
		sgr(p, "0");
}

static const struct clif_message *filtered_entry(
	const struct clif_mailbox *box, const struct clif_msg_filter *filter,
	size_t row)
{
	size_t mi;

	if (!box || !filter || row >= filter->count)
		return NULL;
	mi = filter->rows[row];
	return mi < box->message_count ? &box->messages[mi] : NULL;
}

static const struct clif_mailbox *folder_entry(
	const struct clif_account *account,
	const struct clif_folder_filter *folder_filter, size_t row)
{
	size_t ai;

	if (!account)
		return NULL;
	if (!folder_filter) {
		return row < account->mailbox_count ?
			&account->mailboxes[row] : NULL;
	}
	if (row >= folder_filter->count)
		return NULL;
	ai = folder_filter->rows[row];
	return ai < account->mailbox_count ?
		&account->mailboxes[ai] : NULL;
}

static void draw_box_row(struct painter *p, int cells, size_t row,
                         const struct clif_account *account,
                         const struct clif_mailbox *box,
                         const struct clif_mailbox *folder,
                         const struct clif_state *state,
                         const struct clif_thread_tree *threads,
                         const struct clif_msg_filter *filter,
                         const struct clif_folder_filter *folder_filter,
                         enum clif_pane pane)
{
	if (pane == CLIF_PANE_FOLDERS && account) {
		const struct clif_mailbox *entry =
			folder_entry(account, folder_filter, row);

		if (!entry) {
			cell_text(p, "", cells);
		} else {
			bool selected = folder &&
				strcmp(entry->id, folder->id) == 0;

			cell_text(p, selected ? "> " : "  ",
			          cells < 2 ? cells : 2);
			cell_text(p, entry->label, cells - 2);
		}
	} else if (pane == CLIF_PANE_MESSAGES && box) {
		const struct clif_message *entry = NULL;
		char tprefix[128] = "";

		if (filter) {
			entry = filtered_entry(box, filter, row);
			if (entry && threads && threads->active) {
				size_t mi = filter->rows[row];
				size_t ni = clif_thread_find_msg(threads, mi);
				if (ni < threads->node_count) {
					const struct clif_thread_node *node =
						&threads->nodes[ni];
					bool collapsed = node->depth == 0 &&
						node->descendant_count > 0 &&
						clif_state_is_collapsed(state,
						                        entry->filename,
						                        threads->default_collapsed);
					clif_thread_prefix_node(threads, ni,
					                        collapsed, p->ascii,
					                        tprefix,
					                        sizeof tprefix);
				}
			}
		} else if (threads && threads->active) {
			if (row < threads->visible_count) {
				const struct clif_thread_node *node =
					&threads->nodes[threads->visible[row]];
				if (node->msg_index < box->message_count) {
					entry = &box->messages[node->msg_index];
					bool collapsed = node->depth == 0 &&
						node->descendant_count > 0 &&
						clif_state_is_collapsed(state,
						                        entry->filename,
						                        threads->default_collapsed);
					clif_thread_prefix(threads, row, collapsed,
					                   p->ascii, tprefix,
					                   sizeof tprefix);
				}
			}
		} else if (row < box->message_count) {
			entry = &box->messages[row];
		}

		if (entry) {
			char prefix[] = {
				clif_state_at_cursor(state, entry->filename) ? '>' : ' ',
				clif_state_is_marked(state, entry->filename) ? '*' : ' ',
				' ', '\0'
			};
			int rem = cells;
			int pcells = rem < 3 ? rem : 3;

			cell_text(p, prefix, pcells);
			rem -= pcells;
			if (tprefix[0] && rem > 0) {
				int tw = tam_uni_str_width(tprefix, strlen(tprefix));
				if (tw < 0)
					tw = 0;
				if (tw > rem)
					tw = rem;
				cell_text(p, tprefix, tw);
				rem -= tw;
			}
			if (rem > 0)
				cell_text(p, entry->label, rem);
		} else {
			cell_text(p, "", cells);
		}
	} else {
		cell_text(p, "", cells);
	}
}

static void draw_box(struct painter *p, const struct clif_rect *r,
                     enum clif_pane pane, const struct clif_account *account,
                     const struct clif_mailbox *box,
                     const struct clif_mailbox *folder,
                     const struct clif_state *state,
                     const struct clif_view *view,
                     const struct clif_thread_tree *threads,
                     const struct clif_msg_filter *filter,
                     const struct clif_folder_filter *folder_filter)
{
	struct glyphs g;
	bool focused = p->focus == pane;
	bool viewing = pane == CLIF_PANE_MESSAGES && view && view->open;
	int inner;
	char head[160];
	int head_cells = 0;

	if (r->rows <= 0 || r->cols <= 0)
		return;
	glyphs_get(p->ascii, &g);
	inner = r->cols - 2;

	if (focused && p->color)
		sgr(p, "1;36");
	cursor(p, r->row, r->col);
	if (r->cols == 1) {
		text(p, g.v);
		if (focused && p->color)
			sgr(p, "0");
		return;
	}
	if (inner > 0) {
		int n;
		if (viewing)
			n = snprintf(head, sizeof head, " %sView %s ",
			             focused ? "*" : " ",
			             view->title[0] ? view->title : "");
		else
			n = snprintf(head, sizeof head, " %s%s ",
			             focused ? "*" : " ", clif_pane_title(pane));

		if (n > 0 && (size_t)n < sizeof head) {
			head_cells = tam_uni_str_width(head, (size_t)n);
			if (head_cells < 0)
				head_cells = 0;
			if (head_cells > inner)
				head_cells = inner;
		}
	}
	text(p, g.tl);
	if (head_cells > 0)
		cell_text(p, head, head_cells);
	repeat(p, g.h, inner - head_cells);
	text(p, g.tr);

	/* Messages use the stored viewport or the pager scroll offset.
	 * Folders start at the first row. */
	size_t top = viewing ? view->offset
		: (pane == CLIF_PANE_MESSAGES ? state->viewport_top : 0);
	for (int i = 1; i < r->rows - 1; i++) {
		cursor(p, r->row + i, r->col);
		text(p, g.v);
		if (viewing) {
			size_t idx = top + (size_t)(i - 1);
			const char *line = idx < view->line_count
				? view->lines[idx] : "";
			cell_text(p, line, inner);
		} else {
			draw_box_row(p, inner, top + (size_t)(i - 1), account,
			             box, folder, state, threads,
			             pane == CLIF_PANE_MESSAGES ? filter : NULL,
			             pane == CLIF_PANE_FOLDERS ?
			                 folder_filter : NULL,
			             pane);
		}
		text(p, g.v);
	}
	if (r->rows > 1) {
		cursor(p, r->row + r->rows - 1, r->col);
		text(p, g.bl);
		repeat(p, g.h, inner);
		text(p, g.br);
	}
	if (focused && p->color)
		sgr(p, "0");
}

/* The bottom row, in the layout all terminal programs share. */
static void draw_help(struct painter *p, const char *hints, int cols)
{
	const tam_tui_status_t status = {
		.hints = hints, .name = "tam-clif", .version = TAM_CLIF_VERSION,
	};
	char line[4096];
	size_t len = tam_tui_status_format(line, sizeof line, cols, &status,
		p->ascii ? TAM_TUI_CHARS_ASCII : TAM_TUI_CHARS_UNICODE);
	if (len > 0)
		put(p, line, len);
	else
		cell_text(p, hints, cols);
}

/* The guide covers everything between the account tabs and the bottom rows. */
static void draw_guide(struct painter *p, const struct clif_layout *l)
{
	static const char *const lines[] = {
		" tam-clif guide",
		"",
		" g, Ctrl+G       this guide; g, Escape or q closes it",
		" Up/Down, k/j    move or scroll",
		" PageUp/PageDown, b/Space   page",
		" Home, End or G  first, last",
		" Tab, Shift+Tab  next, previous pane    Alt+P/Alt+N  account",
		" Enter           open",
		" / \\ n N         find, find back, next, previous",
		" :filter TEXT    show matching messages",
		" v u * t V       mark, read, flag, thread, view",
		" a, d            archive, trash; with a draft: attach, detach",
		" Ctrl+Z, Ctrl+Y  undo, redo             Ctrl+U  download mail",
		" c r R f         new, reply, reply all, forward",
		" e, p            edit draft, save draft",
		" J K [ ] H S     in a message: next, previous, parts, headers, save",
		" Ctrl+D          close",
		" Ctrl+L, Ctrl+P  redraw, pause          q, Ctrl+Q  leave, quit",
	};
	int cols = l->panes[CLIF_PANE_PROMPT].cols;

	for (int row = 2; row < l->panes[CLIF_PANE_PROMPT].row; row++) {
		size_t i = (size_t)(row - 2);

		cursor(p, row, 1);
		cell_text(p, i < sizeof lines / sizeof lines[0] ? lines[i] : "",
		          cols);
	}
}

static void draw_prompt(struct painter *p, const struct clif_layout *l,
                        const struct clif_view *view, const char *status)
{
	const struct clif_rect *r = &l->panes[CLIF_PANE_PROMPT];
	bool focused = p->focus == CLIF_PANE_PROMPT;
	bool viewing = view && view->open;

	if (r->rows <= 0 || r->cols <= 0)
		return;
	if (focused && p->color)
		sgr(p, "7");
	cursor(p, r->row, r->col);
	cell_text(p, status, r->cols);
	if (focused && p->color)
		sgr(p, "0");
	if (r->rows >= 2) {
		cursor(p, r->row + 1, r->col);
		if (focused) {
			cell_text(p, strstr(status, " attach:")
				? "  path to attach  Enter attach  Esc cancel"
				: ": ", r->cols);
			return;
		}
		draw_help(p, p->guide
			? "g close guide  Ctrl+Q Quit"
			: viewing && p->focus == CLIF_PANE_MESSAGES
			? "g Guide  q close  j/k scroll  J/K next  [/] part  "
			  "H headers"
			: p->focus == CLIF_PANE_MESSAGES
			? "g Guide  q Quit  Up/Down move  Enter open  t thread  "
			  "Tab focus  Ctrl+L redraw"
			: p->focus == CLIF_PANE_FOLDERS
			? "g Guide  q Quit  Up/Down folder  Enter open  Tab focus"
			: "g Guide  Ctrl+Q Quit  Tab focus  Ctrl+L redraw  "
			  "Ctrl+P pause",
			r->cols);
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
	struct painter p;

	if (!l || !d || !state || !snapshot || !sink)
		return -1;
	p.sink = sink;
	p.ctx = ctx;
	p.ascii = d->ascii;
	p.color = d->color;
	p.focus = state->focus;
	p.guide = state->guide;
	p.failed = 0;

	const struct clif_account *account = clif_state_account(state, snapshot);
	const struct clif_mailbox *box = clif_state_mailbox(state, account);
	const struct clif_mailbox *folder = clif_state_folder(state, account);
	draw_tabs(&p, &l->panes[CLIF_PANE_TABS], snapshot, account);
	draw_box(&p, &l->panes[CLIF_PANE_FOLDERS], CLIF_PANE_FOLDERS,
	         account, box, folder, state, NULL, NULL, NULL,
	         folder_filter);
	draw_box(&p, &l->panes[CLIF_PANE_MESSAGES], CLIF_PANE_MESSAGES,
	         account, box, folder, state, view, threads, filter, NULL);
	if (state->guide)
		draw_guide(&p, l);
	draw_prompt(&p, l, view, status);
	return p.failed ? -1 : 0;
}
