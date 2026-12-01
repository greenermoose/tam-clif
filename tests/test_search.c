/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Unit and synthetic Maildir tests for 0.4.2 incremental search and
 * :filter (/, \, n, N, prompt input, virtual filtered view, pager search).
 */
#define _GNU_SOURCE
#include "search.h"

#include "accounts.h"
#include "intent.h"
#include "maildir.h"
#include "session.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int failures;

#define CHECK(cond) do { \
	if (!(cond)) { \
		fprintf(stderr, "%s:%d: CHECK failed: %s\n", \
		        __FILE__, __LINE__, #cond); \
		failures++; \
	} \
} while (0)

static void test_match(void)
{
	CHECK(clif_search_match("Hello World", 11, "world", 5));
	CHECK(clif_search_match("Hello World", 11, "HELLO", 5));
	CHECK(clif_search_match("abc", 3, "abc", 3));
	CHECK(clif_search_match("aab", 3, "ab", 2));
	CHECK(!clif_search_match("abc", 3, "", 0));
	CHECK(!clif_search_match("abc", 3, "abcd", 4));
	CHECK(!clif_search_match("abc", 3, "d", 1));
	CHECK(!clif_search_match(NULL, 0, "a", 1));
	CHECK(!clif_search_match("abc", 3, NULL, 1));
	/* NUL bytes compare literally; the query validator rejects them. */
	CHECK(clif_search_match("a\0b", 3, "a\0b", 3));
	CHECK(!clif_search_match("a\0b", 3, "ac", 2));
}

static void test_validate(void)
{
	CHECK(clif_search_validate("", 0) == 0);
	CHECK(clif_search_validate("query", 5) == 0);
	CHECK(clif_search_validate(NULL, 0) == 0);
	CHECK(clif_search_validate(NULL, 1) == -1 && errno == EINVAL);
	CHECK(clif_search_validate("a\0b", 3) == -1 && errno == EINVAL);
	{
		static char big[CLIF_SEARCH_QUERY_MAX + 1];
		memset(big, 'x', sizeof big);
		CHECK(clif_search_validate(big, sizeof big) == -1 &&
		      errno == EINVAL);
		CHECK(clif_search_validate(big, CLIF_SEARCH_QUERY_MAX) == 0);
	}
}

static void test_lifecycle(void)
{
	struct clif_search s;

	clif_search_init(&s);
	CHECK(!s.typing && !s.active && !s.filter_active);
	CHECK(s.matches == NULL && s.rows == NULL && s.view_hits == NULL);

	CHECK(clif_search_push(&s.matches, &s.match_count, 7) == 0);
	CHECK(clif_search_push(&s.matches, &s.match_count, 9) == 0);
	CHECK(s.match_count == 2 && s.matches[0] == 7 && s.matches[1] == 9);
	CHECK(clif_search_push(NULL, &s.match_count, 0) == -1);

	s.active = true;
	s.filter_active = true;
	clif_search_clear_search(&s);
	CHECK(!s.active && s.match_count == 0 && s.matches == NULL);
	CHECK(s.filter_active);
	clif_search_clear_filter(&s);
	CHECK(!s.filter_active && s.row_count == 0 && s.rows == NULL);

	s.typing = true;
	s.active = true;
	clif_search_clear(&s);
	CHECK(!s.typing && !s.active && s.note[0] == '\0');
	clif_search_free(&s);
}

/* Drive one key event by printable bytes. */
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

/* Drive one key event by physical key name (Enter, Escape, ...). */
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
                  struct clif_snapshot *snap)
{
	CHECK(clif_config_init(cfg) == 0);
	clif_session_init(s, cfg, "xterm", NULL);
	s->snapshot = snap;
	CHECK(clif_state_reconcile(&s->state, snap) == 0);
	s->state.focus = CLIF_PANE_MESSAGES;
}

static void teardown(struct clif_session *s, struct clif_config *cfg)
{
	clif_session_free(s);
	clif_config_free(cfg);
}

static void test_list_search_step(void)
{
	struct clif_message messages[] = {
		{ "m0", "alice report" },
		{ "m1", "bob note" },
		{ "m2", "carol report" },
		{ "m3", "dave memo" },
		{ "m4", "erin report" },
	};
	struct clif_mailbox boxes[] = {
		{ ".", "INBOX", messages, 5 },
	};
	struct clif_account accounts[] = {
		{ "a", "A", boxes, 1, NULL },
	};
	struct clif_snapshot snap = { accounts, 1 };
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t p;

	setup(&s, &cfg, &snap);
	tam_key_init(&p);

	CHECK(press(&s, &p, "/") == CLIF_KEY_TEXT);
	CHECK(s.search.typing && !s.search.command && !s.search.backward);
	CHECK(s.state.focus == CLIF_PANE_PROMPT);
	CHECK(clif_session_context(&s) == CLIF_CTX_PROMPT);
	type_text(&s, &p, "report");
	CHECK(s.search.match_count == 3);
	CHECK(s.search.matches[0] == 0 && s.search.matches[2] == 4);

	CHECK(press_name(&s, "Enter") == CLIF_KEY_SEARCH);
	CHECK(!s.search.typing && s.search.active);
	CHECK(s.state.focus == CLIF_PANE_MESSAGES);
	CHECK(strcmp(s.state.cursor_key, "m0") == 0);

	CHECK(press(&s, &p, "n") == CLIF_KEY_SEARCH);
	CHECK(strcmp(s.state.cursor_key, "m2") == 0);
	CHECK(press(&s, &p, "n") == CLIF_KEY_SEARCH);
	CHECK(strcmp(s.state.cursor_key, "m4") == 0);
	CHECK(press(&s, &p, "n") == CLIF_KEY_SEARCH);
	CHECK(strcmp(s.state.cursor_key, "m0") == 0);
	CHECK(press(&s, &p, "N") == CLIF_KEY_SEARCH);
	CHECK(strcmp(s.state.cursor_key, "m4") == 0);

	/* Escape clears the search highlight, then no-ops. */
	CHECK(press_name(&s, "Escape") == CLIF_KEY_SEARCH);
	CHECK(!s.search.active && s.search.match_count == 0);
	CHECK(press_name(&s, "Escape") == CLIF_KEY_NONE);

	teardown(&s, &cfg);
}

static void test_backward_search(void)
{
	struct clif_message messages[] = {
		{ "m0", "alice report" },
		{ "m1", "bob note" },
		{ "m2", "carol report" },
		{ "m3", "dave memo" },
		{ "m4", "erin report" },
	};
	struct clif_mailbox boxes[] = {
		{ ".", "INBOX", messages, 5 },
	};
	struct clif_account accounts[] = {
		{ "a", "A", boxes, 1, NULL },
	};
	struct clif_snapshot snap = { accounts, 1 };
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t p;

	setup(&s, &cfg, &snap);
	tam_key_init(&p);

	CHECK(press(&s, &p, "\\") == CLIF_KEY_TEXT);
	CHECK(s.search.typing && s.search.backward);
	type_text(&s, &p, "report");
	CHECK(s.search.match_count == 3);
	CHECK(press_name(&s, "Enter") == CLIF_KEY_SEARCH);
	CHECK(s.search.active && s.search.active_backward);
	CHECK(strcmp(s.state.cursor_key, "m0") == 0);

	/* n steps backward from the first hit and wraps to the last. */
	CHECK(press(&s, &p, "n") == CLIF_KEY_SEARCH);
	CHECK(strcmp(s.state.cursor_key, "m4") == 0);
	CHECK(press(&s, &p, "N") == CLIF_KEY_SEARCH);
	CHECK(strcmp(s.state.cursor_key, "m0") == 0);

	teardown(&s, &cfg);
}

static void test_empty_and_cancel(void)
{
	struct clif_message messages[] = {
		{ "m0", "alice report" },
		{ "m1", "bob note" },
	};
	struct clif_mailbox boxes[] = {
		{ ".", "INBOX", messages, 2 },
	};
	struct clif_account accounts[] = {
		{ "a", "A", boxes, 1, NULL },
	};
	struct clif_snapshot snap = { accounts, 1 };
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t p;

	setup(&s, &cfg, &snap);
	tam_key_init(&p);

	/* Empty query on Enter clears without activating. */
	CHECK(press(&s, &p, "/") == CLIF_KEY_TEXT);
	CHECK(press_name(&s, "Enter") == CLIF_KEY_SEARCH);
	CHECK(!s.search.active);

	/* Typing then Ctrl+\ cancels and clears. */
	CHECK(press(&s, &p, "/") == CLIF_KEY_TEXT);
	type_text(&s, &p, "zzz");
	CHECK(s.search.match_count == 0);
	CHECK(press_name(&s, "Ctrl+\\") == CLIF_KEY_SEARCH);
	CHECK(!s.search.typing && !s.search.active);
	CHECK(s.state.focus == CLIF_PANE_MESSAGES);

	teardown(&s, &cfg);
}

static void test_prompt_editing(void)
{
	struct clif_message messages[] = {
		{ "m0", "alice report" },
		{ "m1", "bob note" },
	};
	struct clif_mailbox boxes[] = {
		{ ".", "INBOX", messages, 2 },
	};
	struct clif_account accounts[] = {
		{ "a", "A", boxes, 1, NULL },
	};
	struct clif_snapshot snap = { accounts, 1 };
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t p;

	setup(&s, &cfg, &snap);
	tam_key_init(&p);

	CHECK(press(&s, &p, "/") == CLIF_KEY_TEXT);
	type_text(&s, &p, "ab");
	CHECK(press_name(&s, "Backspace") == CLIF_KEY_TEXT);
	CHECK(s.search.input_len == 1 && s.search.input[0] == 'a');
	CHECK(press_name(&s, "Left") == CLIF_KEY_TEXT);
	type_text(&s, &p, "x");
	CHECK(s.search.input_len == 2 && memcmp(s.search.input, "xa", 2) == 0);
	CHECK(press_name(&s, "Delete") == CLIF_KEY_TEXT);
	CHECK(s.search.input_len == 1 && s.search.input[0] == 'x');
	CHECK(press_name(&s, "Ctrl+K") == CLIF_KEY_TEXT);
	CHECK(s.search.input_len == 0);
	CHECK(press_name(&s, "Escape") == CLIF_KEY_SEARCH);
	CHECK(!s.search.typing);

	teardown(&s, &cfg);
}

static void test_filter_command(void)
{
	struct clif_message messages[] = {
		{ "m0", "alice report" },
		{ "m1", "bob note" },
		{ "m2", "carol report" },
		{ "m3", "dave memo" },
		{ "m4", "erin report" },
	};
	struct clif_mailbox boxes[] = {
		{ ".", "INBOX", messages, 5 },
	};
	struct clif_account accounts[] = {
		{ "a", "A", boxes, 1, NULL },
	};
	struct clif_snapshot snap = { accounts, 1 };
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t p;

	setup(&s, &cfg, &snap);
	tam_key_init(&p);

	CHECK(press(&s, &p, ":") == CLIF_KEY_TEXT);
	CHECK(s.search.typing && s.search.command);
	type_text(&s, &p, "filter report");
	CHECK(press_name(&s, "Enter") == CLIF_KEY_SEARCH);
	CHECK(!s.search.typing && s.search.filter_active);
	CHECK(s.search.row_count == 3);
	CHECK(s.search.rows[0] == 0 && s.search.rows[2] == 4);

	/* Cursor movement stays inside the filtered view. */
	CHECK(press(&s, &p, "j") == CLIF_KEY_MOVE);
	CHECK(strcmp(s.state.cursor_key, "m2") == 0);
	CHECK(press(&s, &p, "j") == CLIF_KEY_MOVE);
	CHECK(strcmp(s.state.cursor_key, "m4") == 0);
	CHECK(press(&s, &p, "j") == CLIF_KEY_MOVE);
	CHECK(strcmp(s.state.cursor_key, "m4") == 0);

	/* Escape clears the filter back to the full list. */
	CHECK(press_name(&s, "Escape") == CLIF_KEY_SEARCH);
	CHECK(!s.search.filter_active);
	CHECK(press(&s, &p, "j") == CLIF_KEY_MOVE);

	/* Unknown commands are refused with a note. */
	CHECK(press(&s, &p, ":") == CLIF_KEY_TEXT);
	type_text(&s, &p, "bogus");
	CHECK(press_name(&s, "Enter") == CLIF_KEY_SEARCH);
	CHECK(!s.search.filter_active);
	CHECK(strcmp(s.search.note, "only :filter is supported") == 0);

	/* :filter alone clears an active filter. */
	CHECK(press(&s, &p, ":") == CLIF_KEY_TEXT);
	type_text(&s, &p, "filter report");
	CHECK(press_name(&s, "Enter") == CLIF_KEY_SEARCH);
	CHECK(s.search.filter_active);
	CHECK(press(&s, &p, ":") == CLIF_KEY_TEXT);
	type_text(&s, &p, "filter");
	CHECK(press_name(&s, "Enter") == CLIF_KEY_SEARCH);
	CHECK(!s.search.filter_active);

	teardown(&s, &cfg);
}

static void write_file(const char *path, const char *content)
{
	FILE *f = fopen(path, "wb");
	size_t len = strlen(content);

	CHECK(f != NULL);
	if (f) {
		CHECK(fwrite(content, 1, len, f) == len);
		fclose(f);
	}
}

static void write_bin(const char *path, const void *content, size_t len)
{
	FILE *f = fopen(path, "wb");

	CHECK(f != NULL);
	if (f) {
		CHECK(fwrite(content, 1, len, f) == len);
		fclose(f);
	}
}

static void mkmaildir(char *dir)
{
	char p[512];

	CHECK(mkdtemp(dir) != NULL);
	snprintf(p, sizeof p, "%s/cur", dir);
	CHECK(mkdir(p, 0700) == 0);
	snprintf(p, sizeof p, "%s/new", dir);
	CHECK(mkdir(p, 0700) == 0);
	snprintf(p, sizeof p, "%s/tmp", dir);
	CHECK(mkdir(p, 0700) == 0);
}

/* Opaque basenames: labels never carry the search terms, so header and
 * body matches prove the file-backed paths. */
static void test_header_and_body_match(void)
{
	char dir[] = "/tmp/tam-clif-search-XXXXXX";
	char p[512];
	int rootfd;
	struct clif_maildir_list list = { 0 };
	struct clif_mailbox boxes[1];
	struct clif_account accounts[1];
	struct clif_snapshot snap;
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t pkeys;

	mkmaildir(dir);
	snprintf(p, sizeof p, "%s/cur/100.a.host:2,", dir);
	write_file(p,
	           "From: Zed <zed@example.org>\n"
	           "To: needle-trio@example.org\n"
	           "Subject: plain headers\n"
	           "Date: Tue, 14 Nov 2023 22:15:00 +0000\n"
	           "Message-ID: <one@example.org>\n"
	           "\n"
	           "nothing special here\n");
	snprintf(p, sizeof p, "%s/cur/200.b.host:2,", dir);
	write_file(p,
	           "From: Amy <amy@example.org>\n"
	           "Subject: ordinary note\n"
	           "Date: Tue, 14 Nov 2023 22:16:00 +0000\n"
	           "Message-ID: <two@example.org>\n"
	           "\n"
	           "the bodyneedle hides in the body\n");
	snprintf(p, sizeof p, "%s/cur/300.c.host:2,", dir);
	{
		static const char bin[] = "From: Bin <bin@example.org>\n"
		                          "Subject: binary\n"
		                          "Date: Tue, 14 Nov 2023 22:17:00 +0000\n"
		                          "Message-ID: <three@example.org>\n"
		                          "\n"
		                          "xx \0 yy needlebin\n";
		write_bin(p, bin, sizeof bin - 1);
	}

	rootfd = open(dir, CLIF_DIR_FLAGS);
	CHECK(rootfd >= 0);
	CHECK(clif_maildir_scan(rootfd, 0, &list) == 0);
	CHECK(list.count == 3);
	close(rootfd);

	boxes[0] = (struct clif_mailbox){ ".", "INBOX", list.messages,
		                          list.count };
	accounts[0] = (struct clif_account){ "a", "A", boxes, 1, dir };
	snap = (struct clif_snapshot){ accounts, 1 };

	setup(&s, &cfg, &snap);
	CHECK(clif_session_refresh_threads(&s) == 0);
	tam_key_init(&pkeys);

	/* To: header match, invisible to labels. */
	CHECK(press(&s, &pkeys, "/") == CLIF_KEY_TEXT);
	type_text(&s, &pkeys, "needle-trio");
	CHECK(s.search.match_count == 1 && s.search.matches[0] == 0);
	CHECK(press_name(&s, "Enter") == CLIF_KEY_SEARCH);
	CHECK(strcmp(s.state.cursor_key, "100.a.host") == 0);
	CHECK(press_name(&s, "Escape") == CLIF_KEY_SEARCH);

	/* Body match, invisible to labels. */
	CHECK(press(&s, &pkeys, "/") == CLIF_KEY_TEXT);
	type_text(&s, &pkeys, "bodyneedle");
	CHECK(press_name(&s, "Enter") == CLIF_KEY_SEARCH);
	CHECK(strcmp(s.state.cursor_key, "200.b.host") == 0);
	CHECK(press_name(&s, "Escape") == CLIF_KEY_SEARCH);

	/* NUL bytes in the body never break matching. */
	CHECK(press(&s, &pkeys, "/") == CLIF_KEY_TEXT);
	type_text(&s, &pkeys, "needlebin");
	CHECK(press_name(&s, "Enter") == CLIF_KEY_SEARCH);
	CHECK(strcmp(s.state.cursor_key, "300.c.host") == 0);
	CHECK(press_name(&s, "Escape") == CLIF_KEY_SEARCH);

	teardown(&s, &cfg);
	clif_maildir_list_free(&list);
	snprintf(p, sizeof p, "%s/cur/100.a.host:2,", dir);
	unlink(p);
	snprintf(p, sizeof p, "%s/cur/200.b.host:2,", dir);
	unlink(p);
	snprintf(p, sizeof p, "%s/cur/300.c.host:2,", dir);
	unlink(p);
	snprintf(p, sizeof p, "%s/cur", dir);
	rmdir(p);
	snprintf(p, sizeof p, "%s/new", dir);
	rmdir(p);
	snprintf(p, sizeof p, "%s/tmp", dir);
	rmdir(p);
	rmdir(dir);
}

static void test_view_search(void)
{
	char dir[] = "/tmp/tam-clif-viewsearch-XXXXXX";
	char p[512];
	int rootfd;
	struct clif_maildir_list list = { 0 };
	struct clif_mailbox boxes[1];
	struct clif_account accounts[1];
	struct clif_snapshot snap;
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t pkeys;

	mkmaildir(dir);
	snprintf(p, sizeof p, "%s/cur/100.a.host:2,", dir);
	write_file(p,
	           "From: Amy <amy@example.org>\n"
	           "Subject: hello pager\n"
	           "Date: Tue, 14 Nov 2023 22:15:00 +0000\n"
	           "Message-ID: <v1@example.org>\n"
	           "\n"
	           "alpha bravo\n"
	           "charlie delta\n");

	rootfd = open(dir, CLIF_DIR_FLAGS);
	CHECK(rootfd >= 0);
	CHECK(clif_maildir_scan(rootfd, 0, &list) == 0);
	CHECK(list.count == 1);
	close(rootfd);

	boxes[0] = (struct clif_mailbox){ ".", "INBOX", list.messages,
		                          list.count };
	accounts[0] = (struct clif_account){ "a", "A", boxes, 1, dir };
	snap = (struct clif_snapshot){ accounts, 1 };

	setup(&s, &cfg, &snap);
	CHECK(clif_session_refresh_threads(&s) == 0);
	tam_key_init(&pkeys);

	CHECK(press_name(&s, "Enter") == CLIF_KEY_OPEN);
	CHECK(s.view.open);
	CHECK(press(&s, &pkeys, "/") == CLIF_KEY_TEXT);
	type_text(&s, &pkeys, "bravo");
	CHECK(s.search.view_hit_count == 1);
	CHECK(press_name(&s, "Enter") == CLIF_KEY_SEARCH);
	CHECK(s.search.view_active && s.search.active);
	CHECK(s.view.offset == 0);

	/* One hit: n wraps back to the same line. */
	CHECK(press(&s, &pkeys, "n") == CLIF_KEY_SEARCH);
	CHECK(s.view.offset == 0);

	/* Closing the pager clears the view search; the list search stays. */
	CHECK(press(&s, &pkeys, "q") == CLIF_KEY_CLOSE);
	CHECK(!s.view.open && !s.search.view_active && s.search.active);
	CHECK(press(&s, &pkeys, "n") == CLIF_KEY_SEARCH);
	CHECK(strcmp(s.state.cursor_key, "100.a.host") == 0);

	teardown(&s, &cfg);
	clif_maildir_list_free(&list);
	snprintf(p, sizeof p, "%s/cur/100.a.host:2,", dir);
	unlink(p);
	snprintf(p, sizeof p, "%s/cur", dir);
	rmdir(p);
	snprintf(p, sizeof p, "%s/new", dir);
	rmdir(p);
	snprintf(p, sizeof p, "%s/tmp", dir);
	rmdir(p);
	rmdir(dir);
}

static void test_filter_rescan_stability(void)
{
	char dir[] = "/tmp/tam-clif-filter-XXXXXX";
	char p[512];
	char q[512];
	int rootfd;
	struct clif_maildir_list list = { 0 };
	struct clif_mailbox boxes[1];
	struct clif_account accounts[1];
	struct clif_snapshot snap;
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t pkeys;

	mkmaildir(dir);
	snprintf(p, sizeof p, "%s/cur/100.a.host:2,", dir);
	write_file(p,
	           "From: Amy <amy@example.org>\n"
	           "Subject: keepme one\n"
	           "Date: Tue, 14 Nov 2023 22:15:00 +0000\n"
	           "Message-ID: <k1@example.org>\n"
	           "\n"
	           "first\n");
	snprintf(p, sizeof p, "%s/cur/200.b.host:2,", dir);
	write_file(p,
	           "From: Bob <bob@example.org>\n"
	           "Subject: other\n"
	           "Date: Tue, 14 Nov 2023 22:16:00 +0000\n"
	           "Message-ID: <k2@example.org>\n"
	           "\n"
	           "second\n");

	rootfd = open(dir, CLIF_DIR_FLAGS);
	CHECK(rootfd >= 0);
	CHECK(clif_maildir_scan(rootfd, 0, &list) == 0);
	CHECK(list.count == 2);
	close(rootfd);

	boxes[0] = (struct clif_mailbox){ ".", "INBOX", list.messages,
		                          list.count };
	accounts[0] = (struct clif_account){ "a", "A", boxes, 1, dir };
	snap = (struct clif_snapshot){ accounts, 1 };

	setup(&s, &cfg, &snap);
	CHECK(clif_session_refresh_threads(&s) == 0);
	tam_key_init(&pkeys);

	CHECK(press(&s, &pkeys, ":") == CLIF_KEY_TEXT);
	type_text(&s, &pkeys, "filter keepme");
	CHECK(press_name(&s, "Enter") == CLIF_KEY_SEARCH);
	CHECK(s.search.filter_active && s.search.row_count == 1);

	/* A rescan renames the cursor file and adds a match: the filter
	 * follows stable identity instead of shifting. */
	snprintf(p, sizeof p, "%s/cur/100.a.host:2,", dir);
	snprintf(q, sizeof q, "%s/cur/100.a.host:2,S", dir);
	CHECK(rename(p, q) == 0);
	snprintf(p, sizeof p, "%s/cur/300.c.host:2,", dir);
	write_file(p,
	           "From: Cara <cara@example.org>\n"
	           "Subject: keepme two\n"
	           "Date: Tue, 14 Nov 2023 22:17:00 +0000\n"
	           "Message-ID: <k3@example.org>\n"
	           "\n"
	           "third\n");
	CHECK(clif_accounts_refresh_mailbox(&snap, "a", ".") == 0);
	CHECK(clif_state_reconcile(&s.state, &snap) == 0);
	CHECK(clif_session_refresh_threads(&s) == 0);
	CHECK(s.search.filter_active && s.search.row_count == 2);
	CHECK(strcmp(s.state.cursor_key, "100.a.host") == 0);

	teardown(&s, &cfg);
	/* refresh_mailbox freed the scanned list and installed its own. */
	clif_maildir_free_messages(boxes[0].messages, boxes[0].message_count);
	snprintf(p, sizeof p, "%s/cur/100.a.host:2,S", dir);
	unlink(p);
	snprintf(p, sizeof p, "%s/cur/200.b.host:2,", dir);
	unlink(p);
	snprintf(p, sizeof p, "%s/cur/300.c.host:2,", dir);
	unlink(p);
	snprintf(p, sizeof p, "%s/cur", dir);
	rmdir(p);
	snprintf(p, sizeof p, "%s/new", dir);
	rmdir(p);
	snprintf(p, sizeof p, "%s/tmp", dir);
	rmdir(p);
	rmdir(dir);
}

static void test_collapse_and_filter(void)
{
	char dir[] = "/tmp/tam-clif-threadfilter-XXXXXX";
	char p[512];
	int rootfd;
	struct clif_maildir_list list = { 0 };
	struct clif_mailbox boxes[1];
	struct clif_account accounts[1];
	struct clif_snapshot snap;
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t pkeys;

	mkmaildir(dir);
	snprintf(p, sizeof p, "%s/cur/100.r.host:2,", dir);
	write_file(p,
	           "From: Root <root@example.org>\n"
	           "Subject: roottopic alpha\n"
	           "Date: Tue, 14 Nov 2023 22:15:00 +0000\n"
	           "Message-ID: <r@ex>\n"
	           "\n"
	           "root\n");
	snprintf(p, sizeof p, "%s/cur/101.c.host:2,", dir);
	write_file(p,
	           "From: Kid <kid@example.org>\n"
	           "Subject: Re: roottopic xyzzy\n"
	           "Date: Tue, 14 Nov 2023 22:16:00 +0000\n"
	           "Message-ID: <c@ex>\n"
	           "In-Reply-To: <r@ex>\n"
	           "\n"
	           "child\n");
	snprintf(p, sizeof p, "%s/cur/102.s.host:2,", dir);
	write_file(p,
	           "From: Solo <solo@example.org>\n"
	           "Subject: unrelated\n"
	           "Date: Tue, 14 Nov 2023 22:17:00 +0000\n"
	           "Message-ID: <s@ex>\n"
	           "\n"
	           "solo\n");

	rootfd = open(dir, CLIF_DIR_FLAGS);
	CHECK(rootfd >= 0);
	CHECK(clif_maildir_scan(rootfd, 0, &list) == 0);
	CHECK(list.count == 3);
	close(rootfd);

	boxes[0] = (struct clif_mailbox){ ".", "INBOX", list.messages,
		                          list.count };
	accounts[0] = (struct clif_account){ "a", "A", boxes, 1, dir };
	snap = (struct clif_snapshot){ accounts, 1 };

	setup(&s, &cfg, &snap);
	CHECK(clif_session_refresh_threads(&s) == 0);
	CHECK(s.threads.visible_count == 3);
	tam_key_init(&pkeys);

	/* Collapse the root thread, hiding the only xyzzy match. */
	CHECK(press(&s, &pkeys, "t") == CLIF_KEY_THREAD);
	CHECK(s.threads.visible_count == 2);
	CHECK(press(&s, &pkeys, ":") == CLIF_KEY_TEXT);
	type_text(&s, &pkeys, "filter xyzzy");
	CHECK(press_name(&s, "Enter") == CLIF_KEY_SEARCH);
	CHECK(s.search.filter_active && s.search.row_count == 0);
	CHECK(strcmp(s.search.note, "filter: no matches") == 0);
	CHECK(press_name(&s, "Escape") == CLIF_KEY_SEARCH);

	/* Expanding re-runs the filter over the restored rows. */
	CHECK(press(&s, &pkeys, "t") == CLIF_KEY_THREAD);
	CHECK(s.threads.visible_count == 3);
	CHECK(press(&s, &pkeys, ":") == CLIF_KEY_TEXT);
	type_text(&s, &pkeys, "filter xyzzy");
	CHECK(press_name(&s, "Enter") == CLIF_KEY_SEARCH);
	CHECK(s.search.row_count == 1);

	teardown(&s, &cfg);
	clif_maildir_list_free(&list);
	snprintf(p, sizeof p, "%s/cur/100.r.host:2,", dir);
	unlink(p);
	snprintf(p, sizeof p, "%s/cur/101.c.host:2,", dir);
	unlink(p);
	snprintf(p, sizeof p, "%s/cur/102.s.host:2,", dir);
	unlink(p);
	snprintf(p, sizeof p, "%s/cur", dir);
	rmdir(p);
	snprintf(p, sizeof p, "%s/new", dir);
	rmdir(p);
	snprintf(p, sizeof p, "%s/tmp", dir);
	rmdir(p);
	rmdir(dir);
}

static void test_match_cap(void)
{
	enum { N = CLIF_SEARCH_HITS_MAX + 4 };
	struct clif_message *messages = calloc(N, sizeof *messages);
	char(*names)[16] = calloc(N, sizeof *names);
	struct clif_mailbox boxes[1];
	struct clif_account accounts[1];
	struct clif_snapshot snap;
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t pkeys;
	size_t i;

	CHECK(messages != NULL && names != NULL);
	for (i = 0; i < N; i++) {
		snprintf(names[i], sizeof names[i], "cap%05zu", i);
		messages[i].filename = names[i];
		messages[i].label = "capmatch item";
	}
	boxes[0] = (struct clif_mailbox){ ".", "INBOX", messages, N };
	accounts[0] = (struct clif_account){ "a", "A", boxes, 1, NULL };
	snap = (struct clif_snapshot){ accounts, 1 };

	setup(&s, &cfg, &snap);
	tam_key_init(&pkeys);

	CHECK(press(&s, &pkeys, "/") == CLIF_KEY_TEXT);
	type_text(&s, &pkeys, "capmatch");
	CHECK(press_name(&s, "Enter") == CLIF_KEY_SEARCH);
	CHECK(s.search.match_count == CLIF_SEARCH_HITS_MAX);
	CHECK(s.search.overflow);

	teardown(&s, &cfg);
	free(messages);
	free(names);
}

int main(void)
{
	test_match();
	test_validate();
	test_lifecycle();
	test_list_search_step();
	test_backward_search();
	test_empty_and_cancel();
	test_prompt_editing();
	test_filter_command();
	test_header_and_body_match();
	test_view_search();
	test_filter_rescan_stability();
	test_collapse_and_filter();
	test_match_cap();
	if (failures != 0) {
		fprintf(stderr, "test_search: %d failure(s)\n", failures);
		return 1;
	}
	puts("test_search: matcher, prompt, stepping, filter and pager search passed");
	return 0;
}
