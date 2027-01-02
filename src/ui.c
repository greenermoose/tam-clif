/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: shared libtam-tui screen, lists, pager, prompts and modals.
 */
#include "ui.h"

#include "maildir.h"
#include "session.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef TAM_CLIF_VERSION
#define TAM_CLIF_VERSION "unknown"
#endif

#define CLIF_UI_TABS_MAX 32

const char *clif_ui_view_name(const struct clif_state *state,
                              const struct clif_view *view)
{
	if (!state)
		return "default";
	if (state->focus == CLIF_PANE_MESSAGES)
		return (view && view->open) ? "view" : "messages";
	if (state->focus == CLIF_PANE_FOLDERS)
		return "messages";
	return "default";
}

void clif_ui_split_rects(tam_tui_rect_t body, const struct clif_config *cfg,
                         tam_tui_rect_t out[2])
{
	int sidebar = cfg ? cfg->ui.sidebar_width : 24;

	if (sidebar < 8)
		sidebar = 8;
	if (body.cols > 13 && sidebar > body.cols - 13)
		sidebar = body.cols - 13;
	if (sidebar < 1)
		sidebar = 1;
	tam_tui_pane_t panes[2] = {
		{ .min = sidebar, .weight = 0, .keep = 1 },
		{ .min = 12, .weight = 1, .keep = 2 },
	};
	(void)tam_tui_split_layout(body, TAM_TUI_SIDE_BY_SIDE, panes, 2, out);
}

/* ---- List and view model callbacks ---------------------------------- */

struct folders_ctx {
	const struct clif_account *account;
	const struct clif_folder_filter *filter;
	const struct clif_state *state;
};

static size_t folders_count(void *ctx)
{
	const struct folders_ctx *c = ctx;

	if (!c->account)
		return 0;
	if (c->filter)
		return c->filter->count;
	return c->account->mailbox_count;
}

static const struct clif_mailbox *folder_at(const struct folders_ctx *c,
                                            size_t row)
{
	if (!c->account)
		return NULL;
	if (!c->filter)
		return row < c->account->mailbox_count ?
			&c->account->mailboxes[row] : NULL;
	if (row >= c->filter->count)
		return NULL;
	size_t idx = c->filter->rows[row];

	return idx < c->account->mailbox_count ?
		&c->account->mailboxes[idx] : NULL;
}

static void folders_row(void *ctx, size_t index, tam_tui_row_t *out)
{
	const struct folders_ctx *c = ctx;
	const struct clif_mailbox *box = folder_at(c, index);

	if (!box)
		return;
	out->cells[0] = box->label;
	if (c->state && c->state->mailbox_id &&
	    strcmp(box->id, c->state->mailbox_id) == 0)
		out->role = TAM_TUI_ROLE_ACCENT;
}

struct messages_ctx {
	const struct clif_mailbox *box;
	const struct clif_state *state;
	const struct clif_thread_tree *threads;
	const struct clif_msg_filter *filter;
	bool ascii;
	char buf[1024];
};

static size_t msg_row_count(const struct clif_mailbox *box,
                            const struct clif_thread_tree *threads,
                            const struct clif_msg_filter *filter)
{
	if (!box)
		return 0;
	if (filter)
		return filter->count;
	if (threads && threads->active)
		return threads->visible_count;
	return box->message_count;
}

static const struct clif_message *msg_at(const struct clif_mailbox *box,
                                         const struct clif_thread_tree *threads,
                                         const struct clif_msg_filter *filter,
                                         size_t row, char *tprefix,
                                         size_t tcap, bool ascii,
                                         const struct clif_state *state)
{
	if (tprefix && tcap > 0)
		tprefix[0] = '\0';
	if (!box)
		return NULL;
	if (filter) {
		if (row >= filter->count)
			return NULL;
		size_t mi = filter->rows[row];

		if (mi >= box->message_count)
			return NULL;
		const struct clif_message *m = &box->messages[mi];

		if (tprefix && threads && threads->active) {
			size_t ni = clif_thread_find_msg(threads, mi);

			if (ni < threads->node_count) {
				const struct clif_thread_node *node =
					&threads->nodes[ni];
				bool collapsed = node->depth == 0 &&
					node->descendant_count > 0 &&
					clif_state_is_collapsed(
						state, m->filename,
						threads->default_collapsed);
				clif_thread_prefix_node(threads, ni, collapsed,
				                        ascii, tprefix, tcap);
			}
		}
		return m;
	}
	if (threads && threads->active) {
		if (row >= threads->visible_count)
			return NULL;
		const struct clif_thread_node *node =
			&threads->nodes[threads->visible[row]];

		if (node->msg_index >= box->message_count)
			return NULL;
		const struct clif_message *m = &box->messages[node->msg_index];

		if (tprefix) {
			bool collapsed = node->depth == 0 &&
				node->descendant_count > 0 &&
				clif_state_is_collapsed(
					state, m->filename,
					threads->default_collapsed);
			clif_thread_prefix(threads, row, collapsed, ascii,
			                   tprefix, tcap);
		}
		return m;
	}
	return row < box->message_count ? &box->messages[row] : NULL;
}

static size_t messages_count(void *ctx)
{
	const struct messages_ctx *c = ctx;

	return msg_row_count(c->box, c->threads, c->filter);
}

static void messages_row(void *ctx, size_t index, tam_tui_row_t *out)
{
	struct messages_ctx *c = ctx;
	char tprefix[128] = "";
	const struct clif_message *entry = msg_at(
		c->box, c->threads, c->filter, index, tprefix, sizeof tprefix,
		c->ascii, c->state);
	unsigned flags;

	if (!entry)
		return;
	snprintf(c->buf, sizeof c->buf, "%s%s", tprefix,
	         entry->label ? entry->label : "");
	out->cells[0] = c->buf;
	out->marked = c->state && clif_state_is_marked(c->state, entry->filename);
	flags = clif_maildir_flags(entry->filename);
	if (flags & CLIF_FLAG_FLAGGED)
		out->role = TAM_TUI_ROLE_ACCENT;
	else if (!(flags & CLIF_FLAG_SEEN))
		out->role = TAM_TUI_ROLE_TITLE;
	else
		out->role = TAM_TUI_ROLE_TEXT;
}

static size_t view_count(void *ctx)
{
	const struct clif_view *v = ctx;

	return v ? v->line_count : 0;
}

static void view_line(void *ctx, size_t index, tam_tui_line_t *out)
{
	const struct clif_view *v = ctx;

	if (!v || index >= v->line_count)
		return;
	out->text = v->lines[index];
	out->len = TAM_TUI_NUL;
	if (out->text[0] == '>')
		out->role = TAM_TUI_ROLE_DIM;
	else if (strncmp(out->text, "From:", 5) == 0 ||
	         strncmp(out->text, "Subject:", 8) == 0 ||
	         strncmp(out->text, "Date:", 5) == 0 ||
	         strncmp(out->text, "To:", 3) == 0)
		out->role = TAM_TUI_ROLE_TITLE;
	else
		out->role = TAM_TUI_ROLE_TEXT;
}

/* ---- Helpers -------------------------------------------------------- */

static size_t find_folder_row(const struct folders_ctx *c)
{
	size_t total = folders_count((void *)c);

	if (!c->state || !c->state->folder_id)
		return 0;
	for (size_t i = 0; i < total; i++) {
		const struct clif_mailbox *box = folder_at(c, i);

		if (box && strcmp(box->id, c->state->folder_id) == 0)
			return i;
	}
	return 0;
}

static size_t find_message_row(const struct clif_mailbox *box,
                               const struct clif_thread_tree *threads,
                               const struct clif_msg_filter *filter,
                               const struct clif_state *state)
{
	size_t total = msg_row_count(box, threads, filter);

	if (!state || !state->cursor_key)
		return 0;
	for (size_t i = 0; i < total; i++) {
		const struct clif_message *m = msg_at(
			box, threads, filter, i, NULL, 0, true, state);

		if (m && clif_state_at_cursor(state, m->filename))
			return i;
	}
	return 0;
}

static int find_ci_offset(const char *line, const char *query, size_t qlen,
                          size_t *out_start)
{
	size_t llen;

	if (!line || !query || qlen == 0)
		return -1;
	llen = strlen(line);
	for (size_t i = 0; i + qlen <= llen; i++) {
		if (clif_search_match(line + i, qlen, query, qlen)) {
			*out_start = i;
			return 0;
		}
	}
	return -1;
}

static void draw_pane_header(tam_tui_t *tui, tam_tui_rect_t area,
                             const char *title, bool focused)
{
	tam_tui_rect_t hdr = { area.row, area.col, 1, area.cols };
	int role = focused ? TAM_TUI_ROLE_CURRENT : TAM_TUI_ROLE_TITLE;
	char buf[256];

	tam_tui_fill(tui, hdr, role);
	snprintf(buf, sizeof buf, " %s%s", focused ? "*" : " ", title);
	(void)tam_tui_put(tui, hdr, 0, 0, buf, TAM_TUI_NUL, role);
}

static void draw_view_buttons(tam_tui_t *tui, tam_tui_rect_t bar,
                              const struct clif_view *view)
{
	bool multi = view && view->leaf_count > 1;
	bool compact = bar.cols < (multi ? 74 : 56);
	tam_tui_button_t btns[7];
	size_t n = 0;

	tam_tui_fill(tui, bar, TAM_TUI_ROLE_STATUS);
	btns[n++] = (tam_tui_button_t){
		compact ? "<M" : "< Msg", "prev-message"
	};
	btns[n++] = (tam_tui_button_t){
		compact ? "M>" : "Msg >", "next-message"
	};
	if (multi) {
		btns[n++] = (tam_tui_button_t){
			compact ? "<P" : "< Part", "prev-part"
		};
		btns[n++] = (tam_tui_button_t){
			compact ? "P>" : "Part >", "next-part"
		};
	}
	btns[n++] = (tam_tui_button_t){
		compact ? "Hdr" : "Headers", "toggle-headers"
	};
	btns[n++] = (tam_tui_button_t){ "Save", "save-part" };
	btns[n++] = (tam_tui_button_t){ "Close", "close" };
	(void)tam_tui_buttons(tui, bar, 0, btns, n, SIZE_MAX);
}

void clif_ui_open_guide(tam_tui_t *tui, const struct clif_state *state,
                        const struct clif_view *view)
{
	if (!tui)
		return;
	tam_tui_guide_set(tui, "tam-clif");
	if (view && view->open && state && state->focus == CLIF_PANE_MESSAGES) {
		tam_tui_guide_context(
			tui, "Viewing a message",
			"Scroll with Up/Down or j/k, J/K for next/previous message, "
			"[ / ] for MIME parts, H for raw headers, S to save part, "
			"/ to search, and q or Ctrl+D to close.");
	} else if (state && state->focus == CLIF_PANE_FOLDERS) {
		tam_tui_guide_context(
			tui, "Mail folders",
			"Move with Up/Down or j/k, Enter to open a folder, "
			"/ to filter folders, and Tab to switch to messages.");
	} else {
		tam_tui_guide_context(
			tui, "Reading mail",
			"Move with Up/Down or j/k, Enter to open a message, "
			"t for threads, u/*/a/d for flags and folders, Ctrl+Z to undo, "
			"Ctrl+U to download, / to search, and c to compose.");
	}
	(void)tam_tui_help(tui);
}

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
                   tam_tui_view_t *tui_view)
{
	const struct clif_account *account;
	const struct clif_mailbox *box;
	bool viewing;

	if (!tui || !state || !snapshot || !folders_list || !messages_list ||
	    !tui_view)
		return -1;

	account = clif_state_account(state, snapshot);
	box = clif_state_mailbox(state, account);
	viewing = view && view->open;

	if (actions)
		tam_tui_use(tui, actions, clif_ui_view_name(state, view));
	tam_tui_frame_begin(tui);

	if (!tam_tui_too_small(tui)) {
		tam_tui_rect_t tab_area = tam_tui_title(tui, "tam-clif", NULL);
		const char *acc_names[CLIF_UI_TABS_MAX];
		size_t acc_count = snapshot->account_count;
		size_t active_acc = 0;

		if (acc_count > CLIF_UI_TABS_MAX)
			acc_count = CLIF_UI_TABS_MAX;
		for (size_t i = 0; i < acc_count; i++) {
			acc_names[i] = snapshot->accounts[i].label
				? snapshot->accounts[i].label : "";
			if (&snapshot->accounts[i] == account)
				active_acc = i;
		}
		if (acc_count > 0)
			tam_tui_tabs(tui, tab_area, acc_names, acc_count,
			             active_acc);

		tam_tui_rect_t body = tam_tui_body(tui);
		int sidebar_w = cfg ? cfg->ui.sidebar_width : 24;

		if (sidebar_w < 8)
			sidebar_w = 8;
		if (body.cols > 13 && sidebar_w > body.cols - 13)
			sidebar_w = body.cols - 13;
		if (sidebar_w < 1)
			sidebar_w = 1;
		tam_tui_pane_t panes[2] = {
			{ .min = sidebar_w, .weight = 0, .keep = 1 },
			{ .min = 12, .weight = 1, .keep = 2 },
		};
		tam_tui_rect_t area[2];

		if (body.rows > 0 && body.cols > 0 &&
		    tam_tui_split(tui, body, TAM_TUI_SIDE_BY_SIDE, panes, 2,
		                  area) >= 1) {
			/* Folders pane */
			if (area[0].cols > 0 && area[0].rows > 0) {
				struct folders_ctx fctx = {
					.account = account,
					.filter = folder_filter,
					.state = state,
				};
				bool f_focused = state->focus == CLIF_PANE_FOLDERS;

				draw_pane_header(tui, area[0], "Folders",
				                 f_focused);
				if (area[0].rows > 1) {
					tam_tui_rect_t list_area = {
						area[0].row + 1, area[0].col,
						area[0].rows - 1, area[0].cols
					};
					const tam_tui_list_model_t fmodel = {
						folders_count, folders_row,
						&fctx, NULL, 0
					};

					folders_list->current =
						find_folder_row(&fctx);
					tam_tui_list_draw(tui, list_area,
					                  folders_list,
					                  &fmodel, f_focused);
				}
			}

			/* Messages or View pane */
			if (area[1].cols > 0 && area[1].rows > 0) {
				bool m_focused = state->focus == CLIF_PANE_MESSAGES;

				if (viewing) {
					char title[1040];

					snprintf(title, sizeof title, "View %s",
					         view->title[0] ? view->title : "");
					draw_pane_header(tui, area[1], title,
					                 m_focused);
					int top_rows = 1;

					if (area[1].rows >= 3) {
						tam_tui_rect_t bar = {
							area[1].row + 1,
							area[1].col, 1,
							area[1].cols
						};
						draw_view_buttons(tui, bar, view);
						top_rows = 2;
					}
					if (area[1].rows > top_rows) {
						tam_tui_rect_t varea = {
							area[1].row + top_rows,
							area[1].col,
							area[1].rows - top_rows,
							area[1].cols
						};
						const tam_tui_view_model_t vmodel = {
							view_count, view_line,
							(void *)view
						};

						tui_view->top = view->offset;
						if (search && search->view_active &&
						    search->view_hit_count > 0 &&
						    search->query_len > 0) {
							size_t ln = search->view_hits[search->view_pos];
							size_t start = 0;

							if (ln < view->line_count &&
							    find_ci_offset(view->lines[ln],
							                   search->query,
							                   search->query_len,
							                   &start) == 0)
								tam_tui_view_match(
									tui_view,
									view->line_count,
									ln, start,
									search->query_len);
							else
								tam_tui_view_match(
									tui_view,
									view->line_count,
									0, 0, 0);
						} else {
							tam_tui_view_match(
								tui_view,
								view->line_count,
								0, 0, 0);
						}
						tam_tui_view_draw(tui, varea,
						                  tui_view,
						                  &vmodel);
					}
				} else {
					char mtitle[128];

					if (sidebar && clif_sidebar_view_active(sidebar))
						snprintf(mtitle, sizeof mtitle,
						         "Messages [%s]",
						         clif_sidebar_view_name(sidebar->view));
					else
						snprintf(mtitle, sizeof mtitle,
						         "Messages");
					draw_pane_header(tui, area[1], mtitle,
					                 m_focused);
					if (area[1].rows > 1) {
						tam_tui_rect_t list_area = {
							area[1].row + 1,
							area[1].col,
							area[1].rows - 1,
							area[1].cols
						};
						struct messages_ctx mctx = {
							.box = box,
							.state = state,
							.threads = threads,
							.filter = filter,
							.ascii = cfg && cfg->ui.ascii == CLIF_ASCII_YES,
						};
						const tam_tui_list_model_t mmodel = {
							messages_count,
							messages_row,
							&mctx, NULL, 0
						};

						messages_list->current =
							find_message_row(
								box, threads,
								filter, state);
						messages_list->top =
							state->viewport_top;
						tam_tui_list_draw(tui, list_area,
						                  messages_list,
						                  &mmodel,
						                  m_focused);
					}
				}
			}
		}

		const char *hints = actions ? tam_tui_hints(tui) : "";
		const tam_tui_status_t st = {
			.left = status ? status : "",
			.left_role = TAM_TUI_ROLE_STATUS,
			.hints = hints,
			.name = "tam-clif",
			.version = TAM_CLIF_VERSION,
		};

		tam_tui_status(tui, &st);
	}

	return tam_tui_frame_end(tui);
}

/* ---- Session integration -------------------------------------------- */

static void set_prompt_note(struct clif_session *s)
{
	char note[64] = "";

	if (!s->tui || !s->prompt_open)
		return;
	if (s->prompt_kind == CLIF_PROMPT_FIND_FWD ||
	    s->prompt_kind == CLIF_PROMPT_FIND_BWD) {
		if (s->search.input_len == 0)
			note[0] = '\0';
		else if (s->view.open)
			snprintf(note, sizeof note, "%zu hit%s",
			         s->search.view_hit_count,
			         s->search.view_hit_count == 1 ? "" : "s");
		else
			snprintf(note, sizeof note, "%zu match%s%s",
			         s->search.match_count,
			         s->search.match_count == 1 ? "" : "es",
			         s->search.overflow ? "+" : "");
	}
	tam_tui_prompt_note(s->tui, note);
}

static void open_prompt(struct clif_session *s, enum clif_prompt_kind kind)
{
	tam_tui_prompt_options_t po = { 0 };

	if (!s->tui)
		return;
	s->search.typing = true;
	s->search.command = (kind == CLIF_PROMPT_COMMAND);
	s->search.backward = (kind == CLIF_PROMPT_FIND_BWD);
	s->search.sidebar = (kind == CLIF_PROMPT_FOLDERS);
	s->search.attach = (kind == CLIF_PROMPT_ATTACH);
	s->search.input_len = 0;
	s->search.input[0] = '\0';
	s->search.input_cursor = 0;
	s->search.note[0] = '\0';

	switch (kind) {
	case CLIF_PROMPT_FIND_FWD:
		po.label = "Find";
		po.submit = "Go";
		break;
	case CLIF_PROMPT_FIND_BWD:
		po.label = "Find back";
		po.submit = "Go";
		break;
	case CLIF_PROMPT_FOLDERS:
		po.label = "Folders";
		po.submit = "Filter";
		break;
	case CLIF_PROMPT_COMMAND:
		po.label = ":";
		po.submit = "Run";
		break;
	case CLIF_PROMPT_ATTACH:
		po.label = "Attach";
		po.submit = "Attach";
		po.max_bytes = CLIF_ATTACH_PATH_MAX;
		break;
	default:
		return;
	}
	if (tam_tui_prompt(s->tui, &po) == 0) {
		s->prompt_open = true;
		s->prompt_kind = kind;
		s->state.focus = CLIF_PANE_PROMPT;
		s->need_draw = true;
	} else {
		s->search.typing = false;
	}
}

static void sync_folder_from_list(struct clif_session *s, size_t row)
{
	const struct clif_account *account;
	size_t idx;

	if (!s->snapshot)
		return;
	account = clif_state_account(&s->state, s->snapshot);
	if (!account)
		return;
	idx = clif_sidebar_folder_index(&s->sidebar, account, row);
	if (idx < account->mailbox_count)
		(void)clif_state_set_folder(&s->state, s->snapshot,
		                            account->mailboxes[idx].id);
}

static void sync_message_from_list(struct clif_session *s, size_t row)
{
	const struct clif_account *account;
	const struct clif_mailbox *box;
	const struct clif_message *m;
	struct clif_msg_filter view_filter = { s->search.rows,
	                                       s->search.row_count };
	struct clif_msg_filter virtual_filter = { s->sidebar.vrows,
	                                          s->sidebar.vrow_count };
	const struct clif_msg_filter *filter =
		s->search.filter_active ? &view_filter :
		clif_sidebar_view_active(&s->sidebar) ? &virtual_filter : NULL;

	if (!s->snapshot)
		return;
	account = clif_state_account(&s->state, s->snapshot);
	box = clif_state_mailbox(&s->state, account);
	m = msg_at(box, &s->threads, filter, row, NULL, 0, true, &s->state);
	if (m)
		(void)clif_state_set_cursor(&s->state, s->snapshot, m->filename);
	s->state.viewport_top = s->messages_list.top;
	clif_session_describe_visible(s);
}

static void copy_prompt_input(struct clif_session *s, const char *text)
{
	size_t max = s->search.attach ? CLIF_ATTACH_PATH_MAX :
	                                CLIF_SEARCH_QUERY_MAX;
	size_t len = text ? strlen(text) : 0;

	if (len > max)
		len = max;
	if (len > 0)
		memcpy(s->search.input, text, len);
	s->search.input[len] = '\0';
	s->search.input_len = len;
	s->search.input_cursor = len;
}

static void handle_action_event(struct clif_session *s,
                                const tam_tui_event_t *ev)
{
	const char *id = ev->action;
	enum clif_intent intent;

	if (!id)
		return;
	if (strcmp(id, "guidance") == 0) {
		clif_ui_open_guide(s->tui, &s->state, &s->view);
		s->need_draw = true;
		return;
	}
	if (strcmp(id, "execute") == 0) {
		tam_tui_menu_title(s->tui, "tam-clif commands");
		(void)tam_tui_menu(s->tui, true);
		s->need_draw = true;
		return;
	}
	if (strcmp(id, "reload-keys") == 0) {
		char err[160] = "";

		if (s->tui_actions &&
		    tam_tui_actions_reload(s->tui_actions, err,
		                           sizeof err) < 0) {
			snprintf(s->search.note, sizeof s->search.note,
			         "%.120s",
			         err[0] ? err : "key reload failed");
		} else {
			snprintf(s->search.note, sizeof s->search.note,
			         "reloaded keys");
		}
		s->need_draw = true;
		return;
	}
	if (strcmp(id, "clear-screen") == 0) {
		if (s->tui)
			tam_tui_invalidate(s->tui);
		s->need_draw = true;
		return;
	}
	if (strcmp(id, "pause") == 0) {
		if (s->tui) {
			(void)tam_tui_suspend(s->tui);
			(void)tam_tty_job_stop(&s->tty);
			(void)tam_tui_resume(s->tui);
		}
		s->need_draw = true;
		return;
	}

	intent = clif_intent_by_name(id);
	if (intent == CLIF_INTENT_NONE)
		return;

	/* Clicking a viewer bar button works regardless of prior pane focus. */
	if (ev->clicked && s->view.open &&
	    (intent == CLIF_INTENT_NEXT_MESSAGE ||
	     intent == CLIF_INTENT_PREV_MESSAGE ||
	     intent == CLIF_INTENT_NEXT_PART ||
	     intent == CLIF_INTENT_PREV_PART ||
	     intent == CLIF_INTENT_TOGGLE_HEADERS ||
	     intent == CLIF_INTENT_SAVE_PART ||
	     intent == CLIF_INTENT_CLOSE)) {
		s->state.focus = CLIF_PANE_MESSAGES;
		if (s->tui && s->tui_actions)
			tam_tui_use(s->tui, s->tui_actions,
			            clif_ui_view_name(&s->state, &s->view));
	}

	if (intent == CLIF_INTENT_FIND) {
		if (s->state.focus == CLIF_PANE_FOLDERS)
			open_prompt(s, CLIF_PROMPT_FOLDERS);
		else
			open_prompt(s, CLIF_PROMPT_FIND_FWD);
		return;
	}
	if (intent == CLIF_INTENT_FIND_BACK) {
		open_prompt(s, s->state.focus == CLIF_PANE_FOLDERS ?
		            CLIF_PROMPT_FOLDERS : CLIF_PROMPT_FIND_BWD);
		return;
	}
	if (intent == CLIF_INTENT_COMMAND_PROMPT) {
		open_prompt(s, CLIF_PROMPT_COMMAND);
		return;
	}
	if (intent == CLIF_INTENT_ATTACH_FILE ||
	    (s->compose_open && intent == CLIF_INTENT_ARCHIVE_MESSAGE &&
	     s->state.focus == CLIF_PANE_MESSAGES && !s->view.open)) {
		if (s->compose_open && s->state.focus == CLIF_PANE_MESSAGES)
			open_prompt(s, CLIF_PROMPT_ATTACH);
		else if (intent == CLIF_INTENT_ATTACH_FILE)
			(void)clif_session_dispatch_intent(s, intent, &ev->key);
		return;
	}

	switch (clif_session_dispatch_intent(s, intent, &ev->key)) {
	case CLIF_KEY_SYNC:
		clif_session_start_sync(s);
		break;
	case CLIF_KEY_BREAK:
		clif_session_cancel_work(s);
		break;
	default:
		break;
	}
}

void clif_ui_event(struct clif_session *s, const tam_tui_event_t *ev)
{
	if (!s || !ev)
		return;

	s->search.note[0] = '\0';
	if (!clif_sync_running(&s->sync))
		s->job_note[0] = '\0';

	switch (ev->type) {
	case TAM_TUI_EVENT_ACTION:
		handle_action_event(s, ev);
		break;
	case TAM_TUI_EVENT_TAB:
		(void)clif_session_switch_account(s, ev->index);
		s->state.focus = CLIF_PANE_TABS;
		s->need_draw = true;
		break;
	case TAM_TUI_EVENT_FOCUS:
		if (ev->target == &s->folders_list) {
			s->state.focus = CLIF_PANE_FOLDERS;
			if (ev->index != SIZE_MAX)
				sync_folder_from_list(s, ev->index);
			s->need_draw = true;
		} else if (ev->target == &s->messages_list) {
			s->state.focus = CLIF_PANE_MESSAGES;
			if (ev->index != SIZE_MAX)
				sync_message_from_list(s, ev->index);
			s->need_draw = true;
		} else if (ev->target == &s->tui_view) {
			s->state.focus = CLIF_PANE_MESSAGES;
			s->need_draw = true;
		}
		break;
	case TAM_TUI_EVENT_SCROLL:
		if (ev->target == &s->folders_list) {
			sync_folder_from_list(s, s->folders_list.current);
			s->need_draw = true;
		} else if (ev->target == &s->messages_list) {
			sync_message_from_list(s, s->messages_list.current);
			s->need_draw = true;
		} else if (ev->target == &s->tui_view) {
			s->view.offset = s->tui_view.top;
			s->need_draw = true;
		}
		break;
	case TAM_TUI_EVENT_CHANGE:
		if (s->prompt_open) {
			copy_prompt_input(s, ev->text);
			clif_session_prompt_changed(s);
			set_prompt_note(s);
			s->need_draw = true;
		}
		break;
	case TAM_TUI_EVENT_SUBMIT:
		if (s->prompt_open) {
			enum clif_pane prev =
				s->prompt_kind == CLIF_PROMPT_FOLDERS
				? CLIF_PANE_FOLDERS : CLIF_PANE_MESSAGES;

			copy_prompt_input(s, ev->text);
			s->prompt_open = false;
			s->prompt_kind = CLIF_PROMPT_NONE;
			clif_session_prompt_submit(s, prev);
			s->need_draw = true;
		}
		break;
	case TAM_TUI_EVENT_CANCEL:
		if (s->prompt_open) {
			enum clif_pane prev =
				s->prompt_kind == CLIF_PROMPT_FOLDERS
				? CLIF_PANE_FOLDERS : CLIF_PANE_MESSAGES;

			s->prompt_open = false;
			s->prompt_kind = CLIF_PROMPT_NONE;
			clif_session_prompt_cancel(s, prev);
		}
		s->need_draw = true;
		break;
	case TAM_TUI_EVENT_REDRAW:
		s->need_draw = true;
		break;
	default:
		break;
	}

	if (s->running && s->tui && s->tui_actions)
		tam_tui_use(s->tui, s->tui_actions,
		            clif_ui_view_name(&s->state, &s->view));
}

size_t clif_ui_shown_rows(const struct clif_session *s)
{
	if (!s)
		return 1;
	if (s->tui) {
		if (s->view.open && s->tui_view.page > 0)
			return (size_t)s->tui_view.page;
		if (!s->view.open && s->messages_list.page > 0)
			return (size_t)s->messages_list.page;
		tam_tui_rect_t body = tam_tui_body(s->tui);
		tam_tui_rect_t area[2];

		clif_ui_split_rects(body, s->cfg, area);
		int rows = area[1].rows - (s->view.open ? 2 : 1);

		return rows > 1 ? (size_t)rows : 1;
	}
	int rows = s->layout.panes[CLIF_PANE_MESSAGES].rows - 2;

	return rows > 1 ? (size_t)rows : 1;
}

int clif_ui_view_cols(const struct clif_session *s)
{
	if (!s)
		return 1;
	if (s->tui) {
		tam_tui_rect_t body = tam_tui_body(s->tui);
		tam_tui_rect_t area[2];

		clif_ui_split_rects(body, s->cfg, area);
		return area[1].cols > 1 ? area[1].cols : 1;
	}
	int cols = s->layout.panes[CLIF_PANE_MESSAGES].cols - 2;

	return cols > 1 ? cols : 1;
}

int clif_ui_draw(struct clif_session *s)
{
	const struct clif_account *account;
	const struct clif_mailbox *box;
	struct clif_msg_filter view_filter = { s->search.rows,
	                                       s->search.row_count };
	struct clif_msg_filter virtual_filter = { s->sidebar.vrows,
	                                          s->sidebar.vrow_count };
	const struct clif_msg_filter *filter =
		s->search.filter_active ? &view_filter :
		clif_sidebar_view_active(&s->sidebar) ? &virtual_filter :
		NULL;
	struct clif_folder_filter folder_view = { s->sidebar.folders,
	                                          s->sidebar.folder_count };
	const struct clif_folder_filter *folder_filter =
		s->sidebar.filter_active ? &folder_view : NULL;
	char status[512];
	int rc;

	if (!s || !s->tui || !s->snapshot)
		return -1;

	account = clif_state_account(&s->state, s->snapshot);
	box = clif_state_mailbox(&s->state, account);

	if (s->view.open && s->view.filter_status[0])
		snprintf(status, sizeof status, "%s  %s",
		         account && account->label ? account->label : "",
		         s->view.filter_status);
	else
		snprintf(status, sizeof status, "%s/%s  %zu msg%s",
		         account && account->label ? account->label : "",
		         box && box->label ? box->label : "",
		         box ? box->message_count : 0,
		         (box && box->message_count == 1) ? "" : "s");

	clif_session_append_status(s, status, sizeof status);
	if (s->job_note[0]) {
		size_t used = strlen(status);

		snprintf(status + used, sizeof status - used, " -- %s",
		         s->job_note);
	}

	clif_session_ensure_viewport(s, box);
	clif_session_describe_visible(s);

	rc = clif_ui_render(s->tui, s->tui_actions, s->cfg, &s->state,
	                    s->snapshot, &s->view, &s->threads, filter,
	                    folder_filter, &s->sidebar, &s->search, status,
	                    &s->folders_list, &s->messages_list, &s->tui_view);
	if (rc == 0)
		s->state.viewport_top = s->messages_list.top;
	return rc;
}
