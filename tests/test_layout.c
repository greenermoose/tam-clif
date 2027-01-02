/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Unit tests for the 0.1.3 four-pane compositor.
 */
#include "binds.h"
#include "layout.h"
#include "session.h"
#include "ui.h"

#include <stdbool.h>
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

struct capture {
	char buf[65536];
	size_t len;
};

static void capture_reset(struct capture *c)
{
	c->len = 0;
	c->buf[0] = '\0';
}

static int capture_sink(void *ctx, const char *buf, size_t len)
{
	struct capture *c = ctx;

	if (c->len + len >= sizeof c->buf)
		return -1;
	memcpy(c->buf + c->len, buf, len);
	c->len += len;
	c->buf[c->len] = '\0';
	return 0;
}

static int fail_sink(void *ctx, const char *buf, size_t len)
{
	(void)ctx;
	(void)buf;
	(void)len;
	return -1;
}

static bool rect_is(const struct clif_rect *r, int row, int col, int rows,
                    int cols)
{
	return r->row == row && r->col == col && r->rows == rows &&
	       r->cols == cols;
}

static void test_geometry(void)
{
	struct clif_config cfg;
	struct clif_layout l;

	CHECK(clif_config_init(&cfg) == 0);
	clif_layout_compute(&l, 24, 80, &cfg);
	CHECK(l.rows == 24 && l.cols == 80);
	CHECK(l.help_bar);
	CHECK(rect_is(&l.panes[CLIF_PANE_TABS], 1, 1, 1, 80));
	CHECK(rect_is(&l.panes[CLIF_PANE_FOLDERS], 2, 1, 21, 24));
	CHECK(rect_is(&l.panes[CLIF_PANE_MESSAGES], 2, 26, 21, 55));
	CHECK(rect_is(&l.panes[CLIF_PANE_PROMPT], 23, 1, 2, 80));

	cfg.ui.help_bar = false;
	clif_layout_compute(&l, 24, 80, &cfg);
	CHECK(rect_is(&l.panes[CLIF_PANE_PROMPT], 24, 1, 1, 80));
	CHECK(rect_is(&l.panes[CLIF_PANE_FOLDERS], 2, 1, 22, 24));

	clif_layout_compute(&l, 10, 20, &cfg);
	CHECK(l.panes[CLIF_PANE_FOLDERS].cols + 1 +
	      l.panes[CLIF_PANE_MESSAGES].cols == 20);
	CHECK(l.panes[CLIF_PANE_MESSAGES].cols >= 8);
	clif_config_free(&cfg);
}

static bool cell_has(tam_tui_t *tui, const char *needle)
{
	tam_tui_rect_t sc = tam_tui_screen(tui);
	char line[1024];

	for (int r = 0; r < sc.rows; r++) {
		size_t len = 0;
		tam_tui_cell_t c;

		line[0] = '\0';
		for (int col = 0; tam_tui_cell(tui, r, col, &c) && len + 1 < sizeof line; col++)
			len += (size_t)snprintf(line + len, sizeof line - len, "%s", c.text);
		if (strstr(line, needle) != NULL)
			return true;
	}
	return false;
}

static void render_to_tui(const struct clif_config *cfg,
                          const struct clif_display *d,
                          const struct clif_state *state,
                          const struct clif_snapshot *snapshot,
                          const struct clif_thread_tree *tree,
                          const char *status, tam_tui_t **out_tui)
{
	tam_tui_options_t topt = {
		.rows = 24,
		.cols = 80,
		.colors = d->color ? TAM_TUI_COLORS_256 : TAM_TUI_COLORS_NONE,
		.chars = d->ascii ? TAM_TUI_CHARS_ASCII : TAM_TUI_CHARS_UNICODE,
	};
	tam_tui_t *tui = tam_tui_open(&topt);
	char err[128] = "";
	tam_tui_actions_t *actions = clif_binds_new(false, err, sizeof err);
	tam_tui_list_t fl = { 0 }, ml = { 0 };
	tam_tui_view_t tv = { 0 };

	CHECK(tui != NULL && actions != NULL);
	tam_tui_use(tui, actions, clif_ui_view_name(state, NULL));
	if (state->guide)
		clif_ui_open_guide(tui, state, NULL);
	CHECK(clif_ui_render(tui, actions, cfg, state, snapshot, NULL, tree,
	                     NULL, NULL, NULL, NULL, status, &fl, &ml, &tv) == 0);
	tam_tui_actions_free(actions);
	*out_tui = tui;
}

static void test_render(void)
{
	struct clif_config cfg;
	struct clif_display d;
	struct clif_layout l;
	struct capture cap;
	tam_tui_t *tui = NULL;
	const char *status = "STATUS-LINE";
	const struct clif_message messages[] = {{ "a", "Example message" }};
	const struct clif_mailbox boxes[] = {{ "inbox", "INBOX", messages, 1 }};
	const struct clif_account accounts[] = {{ "personal", "personal", boxes, 1, NULL }};
	const struct clif_snapshot snapshot = { accounts, 1 };
	struct clif_state state = {0};

	CHECK(clif_state_reconcile(&state, &snapshot) == 0);
	CHECK(clif_state_set_mark(&state, &snapshot, "a", true) == 0);

	CHECK(clif_config_init(&cfg) == 0);
	clif_layout_compute(&l, 24, 80, &cfg);
	memset(&d, 0, sizeof d);
	d.ascii = true;
	d.color = false;

	capture_reset(&cap);
	CHECK(clif_layout_draw(&l, &d, &state, &snapshot, NULL, NULL, NULL, NULL, status, capture_sink, &cap) == 0);
	CHECK(cap.len > 0);
	CHECK(strstr(cap.buf, status) != NULL);
	CHECK(strstr(cap.buf, "Folders") != NULL);
	CHECK(strstr(cap.buf, "Messages") != NULL);
	CHECK(strstr(cap.buf, "> INBOX") != NULL);
	CHECK(strstr(cap.buf, "┌") == NULL);

	render_to_tui(&cfg, &d, &state, &snapshot, NULL, status, &tui);
	CHECK(cell_has(tui, ">*Example message"));
	tam_tui_close(tui);

	capture_reset(&cap);
	d.ascii = false;
	d.color = true;
	clif_state_focus(&state, 1);
	CHECK(clif_layout_draw(&l, &d, &state, &snapshot, NULL, NULL, NULL, NULL, status, capture_sink, &cap) == 0);
	CHECK(strstr(cap.buf, "*Folders") != NULL);
	CHECK(strstr(cap.buf, "│") != NULL);
	CHECK(strstr(cap.buf, status) != NULL);

	clif_state_focus(&state, 2);
	capture_reset(&cap);
	CHECK(clif_layout_draw(&l, &d, &state, &snapshot, NULL, NULL, NULL, NULL, status, capture_sink, &cap) == 0);
	CHECK(strstr(cap.buf, "*Messages") != NULL);

	clif_state_focus(&state, 1);
	capture_reset(&cap);
	CHECK(clif_layout_draw(&l, &d, &state, &snapshot, NULL, NULL, NULL, NULL, status, capture_sink, &cap) == 0);
	CHECK(strstr(cap.buf, "7m") != NULL);

	CHECK(clif_layout_draw(&l, &d, &state, &snapshot, NULL, NULL, NULL, NULL, status, fail_sink, NULL) == -1);

	clif_layout_compute(&l, 1, 1, &cfg);
	capture_reset(&cap);
	CHECK(clif_layout_draw(&l, &d, &state, &snapshot, NULL, NULL, NULL, NULL, status, capture_sink, &cap) == 0);
	clif_state_free(&state);
	clif_config_free(&cfg);
}

/* The message pane scrolls just enough to keep the cursor in view. */
static void test_scroll(void)
{
	static char names[40][16];
	static char labels[40][24];
	struct clif_message messages[40];
	for (int i = 0; i < 40; i++) {
		snprintf(names[i], sizeof names[i], "m%02d", i);
		snprintf(labels[i], sizeof labels[i], "Row %02d label", i);
		messages[i] = (struct clif_message){ names[i], labels[i] };
	}
	const struct clif_mailbox boxes[] = {{ "inbox", "INBOX", messages, 40 }};
	const struct clif_account accounts[] = {{ "personal", "personal", boxes, 1, NULL }};
	const struct clif_snapshot snapshot = { accounts, 1 };
	struct clif_state state = {0};
	struct clif_config cfg;
	struct clif_display d = { true, false, false };
	struct clif_layout l;
	struct capture cap;
	tam_tui_t *tui = NULL;

	CHECK(clif_config_init(&cfg) == 0);
	clif_layout_compute(&l, 24, 80, &cfg);
	CHECK(clif_state_reconcile(&state, &snapshot) == 0);
	state.focus = CLIF_PANE_MESSAGES;

	capture_reset(&cap);
	CHECK(clif_layout_draw(&l, &d, &state, &snapshot, NULL, NULL, NULL, NULL, "S", capture_sink, &cap) == 0);
	CHECK(strstr(cap.buf, "> Row 00 label") != NULL);
	CHECK(strstr(cap.buf, "Row 39 label") == NULL);

	CHECK(clif_state_set_cursor(&state, &snapshot, "m39") == 0);
	clif_state_ensure_viewport(&state, &boxes[0],
	                           (size_t)(l.panes[CLIF_PANE_MESSAGES].rows - 2));
	capture_reset(&cap);
	CHECK(clif_layout_draw(&l, &d, &state, &snapshot, NULL, NULL, NULL, NULL, "S", capture_sink, &cap) == 0);
	CHECK(strstr(cap.buf, "> Row 39 label") != NULL);
	CHECK(strstr(cap.buf, "Row 00 label") == NULL);
	CHECK(state.viewport_top > 0);

	state.focus = CLIF_PANE_FOLDERS;
	render_to_tui(&cfg, &d, &state, &snapshot, NULL, "S", &tui);
	CHECK(cell_has(tui, "g Guide"));
	CHECK(cell_has(tui, "tam-clif v" TAM_CLIF_VERSION));
	tam_tui_close(tui);

	state.guide = true;
	render_to_tui(&cfg, &d, &state, &snapshot, NULL, "S", &tui);
	CHECK(cell_has(tui, "Guide"));
	CHECK(cell_has(tui, "Mail folders"));
	tam_tui_close(tui);
	state.guide = false;
	clif_state_free(&state);
	clif_config_free(&cfg);
}

static void test_threaded_render(void)
{
	const struct clif_message messages[] = {
		{ "m1", "Root msg" },
		{ "m2", "Reply msg" },
	};
	const struct clif_mailbox boxes[] = {{ "inbox", "INBOX", messages, 2 }};
	const struct clif_account accounts[] = {{ "personal", "personal", boxes, 1, NULL }};
	const struct clif_snapshot snapshot = { accounts, 1 };
	struct clif_thread_input in[] = {
		{ 0, "m1@ex", "", NULL, 0, "Topic", true, { 1000, 0 } },
		{ 1, "m2@ex", "m1@ex", "m1@ex\0", 1, "Re: Topic", true, { 1100, 0 } },
	};
	struct clif_state state = { 0 };
	struct clif_thread_tree tree = { 0 };
	struct clif_config cfg;
	struct clif_display d = { false, false, false };
	struct clif_layout l;
	struct capture cap;
	tam_tui_t *tui = NULL;

	CHECK(clif_config_init(&cfg) == 0);
	clif_layout_compute(&l, 24, 80, &cfg);
	CHECK(clif_state_reconcile(&state, &snapshot) == 0);
	CHECK(clif_thread_build(in, 2, true, &tree) == 0);
	CHECK(clif_thread_project(&tree, &boxes[0], &state, false) == 0);

	/* UTF-8 expanded connector */
	render_to_tui(&cfg, &d, &state, &snapshot, &tree, "S", &tui);
	CHECK(cell_has(tui, "└─ Reply msg"));
	tam_tui_close(tui);

	/* ASCII expanded connector */
	d.ascii = true;
	capture_reset(&cap);
	CHECK(clif_layout_draw(&l, &d, &state, &snapshot, NULL, &tree, NULL, NULL, "S", capture_sink, &cap) == 0);
	CHECK(strstr(cap.buf, "`- Reply msg") != NULL);

	/* Collapsed root hides child and shows [+1] */
	CHECK(clif_state_toggle_collapsed(&state, &snapshot, "m1") == 0);
	CHECK(clif_thread_project(&tree, &boxes[0], &state, false) == 0);
	capture_reset(&cap);
	CHECK(clif_layout_draw(&l, &d, &state, &snapshot, NULL, &tree, NULL, NULL, "S", capture_sink, &cap) == 0);
	CHECK(strstr(cap.buf, "[+1] Root msg") != NULL);
	CHECK(strstr(cap.buf, "Reply msg") == NULL);

	clif_thread_free(&tree);
	clif_state_free(&state);
	clif_config_free(&cfg);
}

static void test_filtered_render(void)
{
	const struct clif_message messages[] = {
		{ "m1", "Root msg" },
		{ "m2", "Reply msg" },
		{ "m3", "Other msg" },
	};
	const struct clif_mailbox boxes[] = {{ "inbox", "INBOX", messages, 3 }};
	const struct clif_account accounts[] = {{ "personal", "personal", boxes, 1, NULL }};
	const struct clif_snapshot snapshot = { accounts, 1 };
	struct clif_state state = { 0 };
	struct clif_config cfg;
	struct clif_display d = { false, false, false };
	struct clif_layout l;
	struct capture cap;
	static const size_t rows[] = { 1, 2 };
	struct clif_msg_filter filter = { rows, 2 };

	CHECK(clif_config_init(&cfg) == 0);
	clif_layout_compute(&l, 24, 80, &cfg);
	CHECK(clif_state_reconcile(&state, &snapshot) == 0);
	state.focus = CLIF_PANE_MESSAGES;

	capture_reset(&cap);
	CHECK(clif_layout_draw(&l, &d, &state, &snapshot, NULL, NULL, &filter, NULL, "S", capture_sink, &cap) == 0);
	CHECK(strstr(cap.buf, "Reply msg") != NULL);
	CHECK(strstr(cap.buf, "Other msg") != NULL);
	CHECK(strstr(cap.buf, "Root msg") == NULL);

	clif_state_free(&state);
	clif_config_free(&cfg);
}

int main(void)
{
	test_geometry();
	test_render();
	test_scroll();
	test_threaded_render();
	test_filtered_render();
	if (failures != 0) {
		fprintf(stderr, "test_layout: %d failure(s)\n", failures);
		return 1;
	}
	printf("test_layout: geometry, focus, scrolling, ASCII/UTF-8 frames passed\n");
	return 0;
}
