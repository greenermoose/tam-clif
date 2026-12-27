/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Unit and key-driven tests for 0.4.4 sidebar search-by-name and
 * virtual mailbox views (Unread, Flagged, All) from Maildir state
 * alone: no indexer, stable identity across recompute, and scoped
 * select-all plus :filter composition.
 */
#define _GNU_SOURCE
#include "layout.h"
#include "maildir.h"
#include "session.h"
#include "sidebar.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

#define CHECK(cond) do { \
	if (!(cond)) { \
		fprintf(stderr, "%s:%d: CHECK failed: %s\n", \
		        __FILE__, __LINE__, #cond); \
		failures++; \
	} \
} while (0)

/* Drive key bytes through the session like test_search.c does. */
static enum clif_key_action press_bytes(struct clif_session *s,
                                        tam_key_parser_t *p, const char *bytes,
                                        size_t n)
{
	tam_key_event_t ev;
	enum clif_key_action last = CLIF_KEY_NONE;

	CHECK(tam_key_feed(p, bytes, n) == (int)n);
	while (tam_key_next(p, &ev) == 1)
		last = clif_session_key(s, &ev);
	return last;
}

static enum clif_key_action press(struct clif_session *s,
                                  tam_key_parser_t *p, const char *str)
{
	return press_bytes(s, p, str, strlen(str));
}

static enum clif_key_action press_name(struct clif_session *s,
                                       const char *name)
{
	tam_key_event_t ev;

	if (!tam_key_name_parse(name, &ev)) {
		CHECK(!"bad key name");
		return CLIF_KEY_NONE;
	}
	return clif_session_key(s, &ev);
}

static void type_text(struct clif_session *s, tam_key_parser_t *p,
                      const char *str)
{
	for (size_t i = 0; i < strlen(str); i++)
		CHECK(press_bytes(s, p, str + i, 1) == CLIF_KEY_TEXT);
}

static void setup(struct clif_session *s, struct clif_config *cfg,
                  struct clif_snapshot *snap, enum clif_pane focus)
{
	CHECK(clif_config_init(cfg) == 0);
	clif_session_init(s, cfg, "xterm", NULL);
	s->snapshot = snap;
	CHECK(clif_state_reconcile(&s->state, snap) == 0);
	s->state.focus = focus;
}

static void teardown(struct clif_session *s, struct clif_config *cfg)
{
	clif_session_free(s);
	clif_config_free(cfg);
}

static void test_view_predicate(void)
{
	CHECK(clif_sidebar_match_view(0, CLIF_VIEW_ALL));
	CHECK(clif_sidebar_match_view(CLIF_FLAG_SEEN, CLIF_VIEW_ALL));
	CHECK(clif_sidebar_match_view(0, CLIF_VIEW_UNREAD));
	CHECK(!clif_sidebar_match_view(CLIF_FLAG_SEEN, CLIF_VIEW_UNREAD));
	CHECK(!clif_sidebar_match_view(CLIF_FLAG_SEEN |
	                               CLIF_FLAG_REPLIED,
	                               CLIF_VIEW_UNREAD));
	CHECK(clif_sidebar_match_view(CLIF_FLAG_FLAGGED,
	                              CLIF_VIEW_FLAGGED));
	CHECK(!clif_sidebar_match_view(CLIF_FLAG_SEEN, CLIF_VIEW_FLAGGED));
	CHECK(!clif_sidebar_match_view(0, CLIF_VIEW_FLAGGED));
	CHECK(strcmp(clif_sidebar_view_name(CLIF_VIEW_ALL), "all") == 0);
	CHECK(strcmp(clif_sidebar_view_name(CLIF_VIEW_UNREAD),
	             "unread") == 0);
	CHECK(strcmp(clif_sidebar_view_name(CLIF_VIEW_FLAGGED),
	             "flagged") == 0);
}

static void test_view_cycle(void)
{
	struct clif_sidebar sb;

	clif_sidebar_init(&sb);
	CHECK(!clif_sidebar_view_active(&sb));
	CHECK(clif_sidebar_cycle(&sb) == CLIF_VIEW_UNREAD);
	CHECK(clif_sidebar_view_active(&sb));
	CHECK(clif_sidebar_cycle(&sb) == CLIF_VIEW_FLAGGED);
	CHECK(clif_sidebar_cycle(&sb) == CLIF_VIEW_ALL);
	CHECK(!clif_sidebar_view_active(&sb));
	clif_sidebar_free(&sb);
}

/* Four folders: INBOX ".", plus Lists, Archive and Trash. */
static void folder_snapshot(struct clif_message inbox_msgs[1],
                            struct clif_mailbox boxes[4],
                            struct clif_account accounts[1],
                            struct clif_snapshot *snap)
{
	inbox_msgs[0] = (struct clif_message){ "m0", "M0" };
	boxes[0] = (struct clif_mailbox){ ".", "INBOX", inbox_msgs, 1 };
	boxes[1] = (struct clif_mailbox){ ".Lists", "Lists", NULL, 0 };
	boxes[2] = (struct clif_mailbox){ ".Archive", "Archive", NULL, 0 };
	boxes[3] = (struct clif_mailbox){ ".Trash", "Trash", NULL, 0 };
	accounts[0] = (struct clif_account){ "a", "A", boxes, 4, NULL };
	snap->accounts = accounts;
	snap->account_count = 1;
}

static void test_folder_search_keys(void)
{
	struct clif_message inbox_msgs[1];
	struct clif_mailbox boxes[4];
	struct clif_account accounts[1];
	struct clif_snapshot snap = { 0 };
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t p;

	folder_snapshot(inbox_msgs, boxes, accounts, &snap);
	setup(&s, &cfg, &snap, CLIF_PANE_FOLDERS);
	tam_key_init(&p);

	/* '/' in the Folders pane starts a sidebar search, not a list one. */
	CHECK(press(&s, &p, "/") == CLIF_KEY_TEXT);
	CHECK(s.search.typing && s.search.sidebar && !s.search.command);
	CHECK(s.state.focus == CLIF_PANE_PROMPT);
	type_text(&s, &p, "s");
	CHECK(press_name(&s, "Enter") == CLIF_KEY_SEARCH);
	CHECK(!s.search.typing && !s.search.sidebar);
	CHECK(s.sidebar.filter_active);
	CHECK(s.sidebar.folder_count == 2);
	CHECK(s.sidebar.folders[0] == 1 && s.sidebar.folders[1] == 3);
	CHECK(s.state.focus == CLIF_PANE_FOLDERS);

	/* Movement stays inside the filtered projection. */
	CHECK(press(&s, &p, "j") == CLIF_KEY_MOVE);
	CHECK(strcmp(s.state.folder_id, ".Lists") == 0);
	CHECK(press(&s, &p, "j") == CLIF_KEY_MOVE);
	CHECK(strcmp(s.state.folder_id, ".Trash") == 0);
	CHECK(press(&s, &p, "j") == CLIF_KEY_MOVE);
	CHECK(strcmp(s.state.folder_id, ".Trash") == 0);
	CHECK(press(&s, &p, "k") == CLIF_KEY_MOVE);
	CHECK(strcmp(s.state.folder_id, ".Lists") == 0);

	/* Escape clears the folder filter first of all. */
	CHECK(press_name(&s, "Escape") == CLIF_KEY_SEARCH);
	CHECK(!s.sidebar.filter_active);
	CHECK(strcmp(s.search.note, "folders filter cleared") == 0);

	/* Typing then cancelling discards the query and keeps the old view. */
	CHECK(press(&s, &p, "/") == CLIF_KEY_TEXT);
	type_text(&s, &p, "arch");
	CHECK(press_name(&s, "Escape") == CLIF_KEY_SEARCH);
	CHECK(!s.search.typing && !s.sidebar.filter_active);
	CHECK(s.state.focus == CLIF_PANE_FOLDERS);

	/* An empty query clears, and a miss reports zero folders. */
	CHECK(press(&s, &p, "/") == CLIF_KEY_TEXT);
	CHECK(press_name(&s, "Enter") == CLIF_KEY_SEARCH);
	CHECK(!s.sidebar.filter_active);
	CHECK(press(&s, &p, "/") == CLIF_KEY_TEXT);
	type_text(&s, &p, "zzz");
	CHECK(press_name(&s, "Enter") == CLIF_KEY_SEARCH);
	CHECK(s.sidebar.filter_active && s.sidebar.folder_count == 0);
	CHECK(press_name(&s, "Escape") == CLIF_KEY_SEARCH);
	CHECK(!s.sidebar.filter_active);

	teardown(&s, &cfg);
}

/* Messages with Maildir flags: m0 seen, m1 flagged, m2 both, m3 and
 * m4 plain. Unread is m1/m3/m4; flagged is m1/m2. */
static void view_snapshot(struct clif_message messages[5],
                          struct clif_mailbox boxes[2],
                          struct clif_account accounts[1],
                          struct clif_snapshot *snap)
{
	messages[0] = (struct clif_message){ "m0:2,S", "zero seen" };
	messages[1] = (struct clif_message){ "m1:2,F", "one alpha flagged" };
	messages[2] = (struct clif_message){ "m2:2,FS", "two seen flagged" };
	messages[3] = (struct clif_message){ "m3", "three plain" };
	messages[4] = (struct clif_message){ "m4", "four plain" };
	boxes[0] = (struct clif_mailbox){ ".", "INBOX", messages, 5 };
	boxes[1] = (struct clif_mailbox){ ".Archive", "Archive", NULL, 0 };
	accounts[0] = (struct clif_account){ "a", "A", boxes, 2, NULL };
	snap->accounts = accounts;
	snap->account_count = 1;
}

static void test_virtual_views(void)
{
	struct clif_message messages[5];
	struct clif_mailbox boxes[2];
	struct clif_account accounts[1];
	struct clif_snapshot snap = { 0 };
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t p;

	view_snapshot(messages, boxes, accounts, &snap);
	setup(&s, &cfg, &snap, CLIF_PANE_MESSAGES);
	tam_key_init(&p);
	CHECK(strcmp(s.state.cursor_key, "m0") == 0);

	/* 'V' cycles to unread: m1, m3, m4. The cursor snaps off m0. */
	CHECK(press(&s, &p, "V") == CLIF_KEY_SEARCH);
	CHECK(s.sidebar.view == CLIF_VIEW_UNREAD);
	CHECK(s.sidebar.vrow_count == 3);
	CHECK(s.sidebar.vrows[0] == 1 && s.sidebar.vrows[2] == 4);
	CHECK(strcmp(s.state.cursor_key, "m1") == 0);

	/* Movement stays inside the view: m1 -> m3 -> m4. */
	CHECK(press(&s, &p, "j") == CLIF_KEY_MOVE);
	CHECK(strcmp(s.state.cursor_key, "m3") == 0);
	CHECK(press(&s, &p, "j") == CLIF_KEY_MOVE);
	CHECK(strcmp(s.state.cursor_key, "m4") == 0);
	CHECK(press(&s, &p, "j") == CLIF_KEY_MOVE);
	CHECK(strcmp(s.state.cursor_key, "m4") == 0);

	/* Select-all marks only the unread view, not the whole mailbox. */
	CHECK(press_name(&s, "Ctrl+A") == CLIF_KEY_MARK);
	CHECK(s.state.mark_count == 3);
	CHECK(clif_state_is_marked(&s.state, "m1:2,F"));
	CHECK(clif_state_is_marked(&s.state, "m3"));
	CHECK(!clif_state_is_marked(&s.state, "m0:2,S"));

	/* 'V' again cycles to flagged: m1, m2. Marks survive the switch. */
	CHECK(press(&s, &p, "V") == CLIF_KEY_SEARCH);
	CHECK(s.sidebar.view == CLIF_VIEW_FLAGGED);
	CHECK(s.sidebar.vrow_count == 2);
	CHECK(s.state.mark_count == 3);
	CHECK(strcmp(s.state.cursor_key, "m1") == 0);

	/* 'V' once more returns to the full mailbox. */
	CHECK(press(&s, &p, "V") == CLIF_KEY_SEARCH);
	CHECK(s.sidebar.view == CLIF_VIEW_ALL);
	CHECK(!clif_sidebar_view_active(&s.sidebar));
	CHECK(press(&s, &p, "G") == CLIF_KEY_MOVE);
	/* g opens the guide, which keeps the keys until it is closed. */
	CHECK(press(&s, &p, "g") == CLIF_KEY_GUIDE && s.state.guide);
	CHECK(press(&s, &p, "k") == CLIF_KEY_NONE);
	CHECK(press(&s, &p, "q") == CLIF_KEY_GUIDE && !s.state.guide && s.running);
	CHECK(press(&s, &p, "g") == CLIF_KEY_GUIDE);
	CHECK(press(&s, &p, "g") == CLIF_KEY_GUIDE && !s.state.guide);
	/* In the find prompt it is a letter. */
	CHECK(press(&s, &p, "/") == CLIF_KEY_TEXT);
	CHECK(press(&s, &p, "g") == CLIF_KEY_TEXT && !s.state.guide);
	CHECK(strcmp(s.state.cursor_key, "m4") == 0);

	teardown(&s, &cfg);
}

static void test_view_filter_compose(void)
{
	struct clif_message messages[5];
	struct clif_mailbox boxes[2];
	struct clif_account accounts[1];
	struct clif_snapshot snap = { 0 };
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t p;

	view_snapshot(messages, boxes, accounts, &snap);
	setup(&s, &cfg, &snap, CLIF_PANE_MESSAGES);
	tam_key_init(&p);

	/* :filter inside the unread view narrows to the matching row. */
	CHECK(press(&s, &p, "V") == CLIF_KEY_SEARCH);
	CHECK(press(&s, &p, ":") == CLIF_KEY_TEXT);
	type_text(&s, &p, "filter alpha");
	CHECK(press_name(&s, "Enter") == CLIF_KEY_SEARCH);
	CHECK(s.search.filter_active && s.search.row_count == 1);
	CHECK(s.search.rows[0] == 1);
	CHECK(strcmp(s.state.cursor_key, "m1") == 0);

	/* Escape clears the filter but keeps the virtual view. */
	CHECK(press_name(&s, "Escape") == CLIF_KEY_SEARCH);
	CHECK(!s.search.filter_active);
	CHECK(s.sidebar.view == CLIF_VIEW_UNREAD);
	CHECK(press_name(&s, "Escape") == CLIF_KEY_NONE);

	teardown(&s, &cfg);
}

static void test_view_rescan_stability(void)
{
	struct clif_message messages[5];
	struct clif_mailbox boxes[2];
	struct clif_account accounts[1];
	struct clif_snapshot snap = { 0 };
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t p;
	/* A rescan delivers one more unread message at the end. */
	struct clif_message grown[6];
	struct clif_mailbox grown_boxes[2];

	view_snapshot(messages, boxes, accounts, &snap);
	setup(&s, &cfg, &snap, CLIF_PANE_MESSAGES);
	tam_key_init(&p);
	CHECK(press(&s, &p, "V") == CLIF_KEY_SEARCH);
	CHECK(press(&s, &p, "v") == CLIF_KEY_MARK);
	CHECK(s.state.mark_count == 1);

	memcpy(grown, messages, sizeof messages);
	grown[5] = (struct clif_message){ "m5", "five arrives" };
	grown_boxes[0] = (struct clif_mailbox){ ".", "INBOX", grown, 6 };
	grown_boxes[1] = boxes[1];
	clif_sidebar_recompute_view(&s.sidebar, &grown_boxes[0],
	                            &s.threads);
	CHECK(s.sidebar.vrow_count == 4);
	CHECK(s.sidebar.vrows[3] == 5);
	/* Cursor and marks still resolve by stable key after the rescan. */
	CHECK(clif_state_at_cursor(&s.state, "m1:2,F"));
	CHECK(clif_state_is_marked(&s.state, "m1:2,F"));

	teardown(&s, &cfg);
}

static void test_view_clears_on_folder_switch(void)
{
	struct clif_message messages[5];
	struct clif_mailbox boxes[2];
	struct clif_account accounts[1];
	struct clif_snapshot snap = { 0 };
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t p;

	view_snapshot(messages, boxes, accounts, &snap);
	setup(&s, &cfg, &snap, CLIF_PANE_MESSAGES);
	tam_key_init(&p);
	CHECK(press(&s, &p, "V") == CLIF_KEY_SEARCH);
	CHECK(s.sidebar.view == CLIF_VIEW_UNREAD);

	/* Opening another folder resets the view but keeps the Folders pane. */
	s.state.focus = CLIF_PANE_FOLDERS;
	CHECK(press(&s, &p, "j") == CLIF_KEY_MOVE);
	CHECK(strcmp(s.state.folder_id, ".Archive") == 0);
	CHECK(press_name(&s, "Enter") == CLIF_KEY_SWITCH);
	CHECK(strcmp(s.state.mailbox_id, ".Archive") == 0);
	CHECK(s.sidebar.view == CLIF_VIEW_ALL);

	teardown(&s, &cfg);
}

static void test_view_refused_with_pager(void)
{
	struct clif_message messages[5];
	struct clif_mailbox boxes[2];
	struct clif_account accounts[1];
	struct clif_snapshot snap = { 0 };
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t p;

	view_snapshot(messages, boxes, accounts, &snap);
	setup(&s, &cfg, &snap, CLIF_PANE_MESSAGES);
	tam_key_init(&p);

	/* Faking an open pager refuses the cycle with no state change. */
	s.view.open = true;
	CHECK(press(&s, &p, "V") == CLIF_KEY_NONE);
	CHECK(s.sidebar.view == CLIF_VIEW_ALL);
	s.view.open = false;

	teardown(&s, &cfg);
}

struct capture {
	char buf[8192];
	size_t len;
};

static int capture_sink(void *ctx, const char *buf, size_t len)
{
	struct capture *cap = ctx;

	if (cap->len + len >= sizeof cap->buf)
		return -1;
	memcpy(cap->buf + cap->len, buf, len);
	cap->len += len;
	cap->buf[cap->len] = '\0';
	return 0;
}

static void test_folder_filter_render(void)
{
	struct clif_message inbox_msgs[1];
	struct clif_mailbox boxes[4];
	struct clif_account accounts[1];
	struct clif_snapshot snap = { 0 };
	struct clif_config cfg;
	struct clif_display d = { true, false, false };
	struct clif_layout l;
	struct clif_state state = { 0 };
	struct capture cap = { { 0 }, 0 };
	struct clif_sidebar sb;
	struct clif_folder_filter ff;

	folder_snapshot(inbox_msgs, boxes, accounts, &snap);
	CHECK(clif_config_init(&cfg) == 0);
	clif_layout_compute(&l, 24, 80, &cfg);
	CHECK(clif_state_reconcile(&state, &snap) == 0);
	clif_sidebar_init(&sb);
	snprintf(sb.query, sizeof sb.query, "arch");
	sb.query_len = strlen(sb.query);
	sb.filter_active = true;
	clif_sidebar_recompute_folders(&sb, &accounts[0]);
	CHECK(sb.folder_count == 1);
	ff.rows = sb.folders;
	ff.count = sb.folder_count;
	CHECK(clif_layout_draw(&l, &d, &state, &snap, NULL, NULL, NULL,
	                       &ff, "S", capture_sink, &cap) == 0);
	CHECK(strstr(cap.buf, "Archive") != NULL);
	CHECK(strstr(cap.buf, "Lists") == NULL);
	clif_sidebar_free(&sb);
	clif_state_free(&state);
	clif_config_free(&cfg);
}

int main(void)
{
	test_view_predicate();
	test_view_cycle();
	test_folder_search_keys();
	test_virtual_views();
	test_view_filter_compose();
	test_view_rescan_stability();
	test_view_clears_on_folder_switch();
	test_view_refused_with_pager();
	test_folder_filter_render();

	if (failures != 0) {
		fprintf(stderr, "test_sidebar: %d failure(s)\n", failures);
		return 1;
	}
	printf("test_sidebar: sidebar search and virtual views passed\n");
	return 0;
}
