/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Unit tests for the 0.1.3 four-pane compositor.
 */
#include "layout.h"
#include "session.h"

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
	CHECK(l.focus == CLIF_PANE_TABS && l.help_bar);
	CHECK(rect_is(&l.panes[CLIF_PANE_TABS], 1, 1, 1, 80));
	CHECK(rect_is(&l.panes[CLIF_PANE_FOLDERS], 2, 1, 21, 24));
	CHECK(rect_is(&l.panes[CLIF_PANE_MESSAGES], 2, 25, 21, 56));
	CHECK(rect_is(&l.panes[CLIF_PANE_PROMPT], 23, 1, 2, 80));

	cfg.ui.help_bar = false;
	clif_layout_compute(&l, 24, 80, &cfg);
	CHECK(rect_is(&l.panes[CLIF_PANE_PROMPT], 24, 1, 1, 80));
	CHECK(rect_is(&l.panes[CLIF_PANE_FOLDERS], 2, 1, 22, 24));

	clif_layout_compute(&l, 10, 20, &cfg);
	CHECK(l.panes[CLIF_PANE_FOLDERS].cols +
	      l.panes[CLIF_PANE_MESSAGES].cols == 20);
	CHECK(l.panes[CLIF_PANE_MESSAGES].cols >= 8);
	clif_config_free(&cfg);
}

static void test_focus(void)
{
	struct clif_config cfg;
	struct clif_layout l;

	CHECK(clif_config_init(&cfg) == 0);
	clif_layout_compute(&l, 24, 80, &cfg);
	for (int i = 1; i < CLIF_PANE_COUNT; i++) {
		clif_layout_focus(&l, 1);
		CHECK(l.focus == (enum clif_pane)i);
	}
	clif_layout_focus(&l, 1);
	CHECK(l.focus == CLIF_PANE_TABS);
	clif_layout_focus(&l, -1);
	CHECK(l.focus == CLIF_PANE_PROMPT);
	clif_layout_focus(&l, -4);
	CHECK(l.focus == CLIF_PANE_MESSAGES);
	clif_config_free(&cfg);
}

static void test_render(void)
{
	struct clif_config cfg;
	struct clif_display d;
	struct clif_layout l;
	struct capture cap;
	const char *status = "STATUS-LINE";

	CHECK(clif_config_init(&cfg) == 0);
	clif_layout_compute(&l, 24, 80, &cfg);
	memset(&d, 0, sizeof d);
	d.ascii = true;
	d.color = false;

	capture_reset(&cap);
	CHECK(clif_layout_draw(&l, &d, status, capture_sink, &cap) == 0);
	CHECK(cap.len > 0);
	CHECK(strstr(cap.buf, status) != NULL);
	CHECK(strstr(cap.buf, "Folders") != NULL);
	CHECK(strstr(cap.buf, "Messages") != NULL);
	CHECK(strstr(cap.buf, "INBOX") != NULL);
	CHECK(strstr(cap.buf, "┌") == NULL);
	CHECK(strstr(cap.buf, "\033[1;36m") == NULL);

	capture_reset(&cap);
	d.ascii = false;
	d.color = true;
	clif_layout_focus(&l, 1);
	CHECK(clif_layout_draw(&l, &d, status, capture_sink, &cap) == 0);
	CHECK(strstr(cap.buf, "*Folders") != NULL);
	CHECK(strstr(cap.buf, "┌") != NULL);
	CHECK(strstr(cap.buf, "│") != NULL);
	CHECK(strstr(cap.buf, "\033[1;36m") != NULL);
	CHECK(strstr(cap.buf, status) != NULL);

	clif_layout_focus(&l, 2);
	capture_reset(&cap);
	CHECK(clif_layout_draw(&l, &d, status, capture_sink, &cap) == 0);
	CHECK(strstr(cap.buf, "*Messages") != NULL);

	clif_layout_focus(&l, 1);
	capture_reset(&cap);
	CHECK(clif_layout_draw(&l, &d, status, capture_sink, &cap) == 0);
	CHECK(strstr(cap.buf, "\033[7m") != NULL);

	CHECK(clif_layout_draw(&l, &d, status, fail_sink, NULL) == -1);

	clif_layout_compute(&l, 1, 1, &cfg);
	capture_reset(&cap);
	CHECK(clif_layout_draw(&l, &d, status, capture_sink, &cap) == 0);
	clif_config_free(&cfg);
}

int main(void)
{
	test_geometry();
	test_focus();
	test_render();
	if (failures != 0) {
		fprintf(stderr, "test_layout: %d failure(s)\n", failures);
		return 1;
	}
	printf("test_layout: geometry, focus, ASCII/UTF-8 frames passed\n");
	return 0;
}
