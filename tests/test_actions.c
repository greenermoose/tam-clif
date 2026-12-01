/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Unit and key-driven tests for the 0.4.3 multi-select and undoable
 * Maildir actions: v/Ctrl+A marks, bulk flag toggles, archive/trash
 * moves, and the Ctrl+Z/Ctrl+Y undo stack.
 */
#include "accounts.h"
#include "actions.h"
#include "session.h"

#include "maildir.h"

#include <dirent.h>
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

static enum clif_key_action press_bytes(struct clif_session *s,
                                        tam_key_parser_t *p,
                                        const char *bytes, size_t n)
{
	enum clif_key_action last = CLIF_KEY_NONE;
	tam_key_event_t ev;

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

static void write_file(const char *path, const char *content)
{
	FILE *f = fopen(path, "w");

	CHECK(f != NULL);
	if (f) {
		size_t len = strlen(content);

		CHECK(fwrite(content, 1, len, f) == len);
		fclose(f);
	}
}

static void mksubdirs(const char *boxdir)
{
	char p[512];

	snprintf(p, sizeof p, "%s/cur", boxdir);
	CHECK(mkdir(p, 0700) == 0);
	snprintf(p, sizeof p, "%s/new", boxdir);
	CHECK(mkdir(p, 0700) == 0);
	snprintf(p, sizeof p, "%s/tmp", boxdir);
	CHECK(mkdir(p, 0700) == 0);
}

/* One synthetic message. box is "" for INBOX or ".Archive"/".Trash".
 * id selects the Message-ID value; refs appends reference headers. */
static void write_msg_id(const char *dir, const char *box, const char *name,
                         const char *subject, const char *id,
                         const char *refs)
{
	char p[512];
	char body[1024];

	snprintf(p, sizeof p, "%s%s%s/cur/%s", dir, box[0] ? "/" : "",
	         box, name);
	snprintf(body, sizeof body,
	         "From: Tester <tester@example.org>\n"
	         "To: you@example.org\n"
	         "Subject: %s\n"
	         "Date: Tue, 14 Nov 2023 22:15:00 +0000\n"
	         "Message-ID: <%s>\n"
	         "%s"
	         "\n"
	         "body of %s\n",
	         subject, id ? id : name, refs ? refs : "", name);
	write_file(p, body);
}

static void write_msg(const char *dir, const char *box, const char *name,
                      const char *subject, const char *extra)
{
	(void)extra;
	write_msg_id(dir, box, name, subject, NULL, NULL);
}

static void unlink_all(const char *subdir)
{
	DIR *d = opendir(subdir);
	struct dirent *e;

	if (!d)
		return;
	while ((e = readdir(d)) != NULL) {
		char p[1024];

		if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0)
			continue;
		snprintf(p, sizeof p, "%s/%s", subdir, e->d_name);
		unlink(p);
	}
	closedir(d);
}

static void cleanup_tree(const char *dir)
{
	static const char *const boxes[] = { "", ".Archive", ".Trash" };
	char p[512];
	char ini[512];

	for (size_t i = 0; i < sizeof boxes / sizeof boxes[0]; i++) {
		snprintf(p, sizeof p, "%s%s%s/cur", dir,
		         boxes[i][0] ? "/" : "", boxes[i]);
		unlink_all(p);
		snprintf(p, sizeof p, "%s%s%s/new", dir,
		         boxes[i][0] ? "/" : "", boxes[i]);
		unlink_all(p);
		snprintf(p, sizeof p, "%s%s%s/tmp", dir,
		         boxes[i][0] ? "/" : "", boxes[i]);
		unlink_all(p);
		snprintf(p, sizeof p, "%s%s%s/cur", dir,
		         boxes[i][0] ? "/" : "", boxes[i]);
		rmdir(p);
		snprintf(p, sizeof p, "%s%s%s/new", dir,
		         boxes[i][0] ? "/" : "", boxes[i]);
		rmdir(p);
		snprintf(p, sizeof p, "%s%s%s/tmp", dir,
		         boxes[i][0] ? "/" : "", boxes[i]);
		rmdir(p);
		if (boxes[i][0]) {
			snprintf(p, sizeof p, "%s/%s", dir, boxes[i]);
			rmdir(p);
		}
	}
	snprintf(ini, sizeof ini, "%s/accounts.ini", dir);
	unlink(ini);
	rmdir(dir);
}

static int box_count(const char *dir, const char *box)
{
	char sub[512];
	int rootfd, boxfd = -1;
	struct clif_maildir_list list = { 0 };
	int count = -1;

	snprintf(sub, sizeof sub, "%s%s%s", dir, box[0] ? "/" : "", box);
	rootfd = open(box[0] ? dir : sub, CLIF_DIR_FLAGS);
	if (rootfd < 0)
		return -1;
	if (box[0])
		boxfd = clif_maildir_open(rootfd, box);
	else
		boxfd = open(sub, CLIF_DIR_FLAGS);
	if (boxfd < 0) {
		close(rootfd);
		return -1;
	}
	if (clif_maildir_scan(boxfd, 0, &list) == 0)
		count = (int)list.count;
	clif_maildir_list_free(&list);
	close(boxfd);
	close(rootfd);
	return count;
}

static bool box_has(const char *dir, const char *box, const char *name)
{
	char sub[512];
	char p[1024];

	snprintf(sub, sizeof sub, "%s%s%s", dir, box[0] ? "/" : "", box);
	snprintf(p, sizeof p, "%s/cur/%s", sub, name);
	if (access(p, F_OK) == 0)
		return true;
	snprintf(p, sizeof p, "%s/new/%s", sub, name);
	return access(p, F_OK) == 0;
}

/* Load a three-folder store; the caller frees snap and cleans the tree. */
static void load_store(const char *dir, struct clif_snapshot *snap)
{
	char ini[512];
	char err[256] = "";

	snprintf(ini, sizeof ini, "%s/accounts.ini", dir);
	write_file(ini, "");
	{
		FILE *f = fopen(ini, "w");

		CHECK(f != NULL);
		if (f) {
			fprintf(f, "[account.test]\nmaildir = %s\n", dir);
			fclose(f);
		}
	}
	CHECK(clif_accounts_load(ini, snap, err, sizeof err) == 0);
	CHECK(clif_accounts_refresh_mailbox(snap, "test", ".Archive") == 0);
	CHECK(clif_accounts_refresh_mailbox(snap, "test", ".Trash") == 0);
}

static void make_store(char *dir)
{
	char p[512];

	CHECK(mkdtemp(dir) != NULL);
	mksubdirs(dir);
	snprintf(p, sizeof p, "%s/.Archive", dir);
	CHECK(mkdir(p, 0700) == 0);
	snprintf(p, sizeof p, "%s/.Archive", dir);
	mksubdirs(p);
	snprintf(p, sizeof p, "%s/.Trash", dir);
	CHECK(mkdir(p, 0700) == 0);
	snprintf(p, sizeof p, "%s/.Trash", dir);
	mksubdirs(p);
	write_msg(dir, "", "100.a.host:2,", "first note", NULL);
	write_msg(dir, "", "200.b.host:2,", "second note", NULL);
	write_msg(dir, "", "300.c.host:2,S", "third note", NULL);
}

static void test_mark_toggle(void)
{
	char dir[] = "/tmp/tam-clif-actions-XXXXXX";
	struct clif_snapshot snap = { 0 };
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t pkeys;

	make_store(dir);
	load_store(dir, &snap);
	setup(&s, &cfg, &snap);
	tam_key_init(&pkeys);

	CHECK(s.state.mark_count == 0);
	CHECK(press(&s, &pkeys, "v") == CLIF_KEY_MARK);
	CHECK(s.state.mark_count == 1);
	CHECK(clif_state_is_marked(&s.state, "100.a.host:2,"));
	CHECK(press(&s, &pkeys, "v") == CLIF_KEY_MARK);
	CHECK(s.state.mark_count == 0);

	teardown(&s, &cfg);
	clif_accounts_free(&snap);
	cleanup_tree(dir);
}

static void test_select_all_and_bulk_flag(void)
{
	char dir[] = "/tmp/tam-clif-actions-XXXXXX";
	struct clif_snapshot snap = { 0 };
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t pkeys;

	make_store(dir);
	load_store(dir, &snap);
	setup(&s, &cfg, &snap);
	tam_key_init(&pkeys);

	CHECK(press_bytes(&s, &pkeys, "\x01", 1) == CLIF_KEY_MARK);
	CHECK(s.state.mark_count == 3);

	/* Bulk flag: every message gains Flagged. */
	CHECK(press(&s, &pkeys, "*") == CLIF_KEY_ACTION);
	CHECK(s.actions.undo_count == 1);
	CHECK(s.actions.redo_count == 0);
	CHECK(box_has(dir, "", "100.a.host:2,F"));
	CHECK(box_has(dir, "", "200.b.host:2,F"));
	CHECK(box_has(dir, "", "300.c.host:2,FS"));
	CHECK(clif_state_is_marked(&s.state, "100.a.host:2,F"));

	/* Undo restores every name; redo reapplies the flags. */
	CHECK(press_bytes(&s, &pkeys, "\x1a", 1) == CLIF_KEY_ACTION);
	CHECK(s.actions.undo_count == 0 && s.actions.redo_count == 1);
	CHECK(box_has(dir, "", "100.a.host:2,"));
	CHECK(box_has(dir, "", "300.c.host:2,S"));
	CHECK(press_bytes(&s, &pkeys, "\x19", 1) == CLIF_KEY_ACTION);
	CHECK(s.actions.undo_count == 1 && s.actions.redo_count == 0);
	CHECK(box_has(dir, "", "200.b.host:2,F"));

	/* A new action clears the redo future. */
	CHECK(press_bytes(&s, &pkeys, "\x1a", 1) == CLIF_KEY_ACTION);
	CHECK(s.actions.redo_count == 1);
	CHECK(press(&s, &pkeys, "u") == CLIF_KEY_ACTION);
	CHECK(s.actions.redo_count == 0);
	CHECK(box_has(dir, "", "100.a.host:2,S"));

	teardown(&s, &cfg);
	clif_accounts_free(&snap);
	cleanup_tree(dir);
}

static void test_archive_and_undo(void)
{
	char dir[] = "/tmp/tam-clif-actions-XXXXXX";
	struct clif_snapshot snap = { 0 };
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t pkeys;

	make_store(dir);
	load_store(dir, &snap);
	setup(&s, &cfg, &snap);
	tam_key_init(&pkeys);

	/* Mark the first two, archive them, undo, redo. */
	CHECK(press(&s, &pkeys, "v") == CLIF_KEY_MARK);
	CHECK(press(&s, &pkeys, "j") == CLIF_KEY_MOVE);
	CHECK(press(&s, &pkeys, "v") == CLIF_KEY_MARK);
	CHECK(s.state.mark_count == 2);
	CHECK(press(&s, &pkeys, "a") == CLIF_KEY_ACTION);
	CHECK(box_count(dir, "") == 1);
	CHECK(box_count(dir, ".Archive") == 2);
	CHECK(box_has(dir, ".Archive", "100.a.host:2,"));
	CHECK(box_has(dir, ".Archive", "200.b.host:2,"));
	CHECK(s.state.cursor_key != NULL);

	CHECK(press_bytes(&s, &pkeys, "\x1a", 1) == CLIF_KEY_ACTION);
	CHECK(box_count(dir, "") == 3);
	CHECK(box_count(dir, ".Archive") == 0);
	CHECK(box_has(dir, "", "100.a.host:2,"));
	CHECK(press_bytes(&s, &pkeys, "\x19", 1) == CLIF_KEY_ACTION);
	CHECK(box_count(dir, "") == 1);
	CHECK(box_count(dir, ".Archive") == 2);

	teardown(&s, &cfg);
	clif_accounts_free(&snap);
	cleanup_tree(dir);
}

static void test_delete_cursor_fallback(void)
{
	char dir[] = "/tmp/tam-clif-actions-XXXXXX";
	struct clif_snapshot snap = { 0 };
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t pkeys;

	make_store(dir);
	load_store(dir, &snap);
	setup(&s, &cfg, &snap);
	tam_key_init(&pkeys);

	/* No marks: delete moves the cursor message to Trash. */
	CHECK(press(&s, &pkeys, "d") == CLIF_KEY_ACTION);
	CHECK(box_count(dir, "") == 2);
	CHECK(box_count(dir, ".Trash") == 1);
	CHECK(box_has(dir, ".Trash", "100.a.host:2,"));
	CHECK(s.state.cursor_key != NULL);
	CHECK(!clif_state_is_marked(&s.state, "100.a.host:2,"));

	CHECK(press_bytes(&s, &pkeys, "\x1a", 1) == CLIF_KEY_ACTION);
	CHECK(box_count(dir, "") == 3);
	CHECK(box_count(dir, ".Trash") == 0);

	teardown(&s, &cfg);
	clif_accounts_free(&snap);
	cleanup_tree(dir);
}

static void test_missing_folders(void)
{
	char dir[] = "/tmp/tam-clif-actions-XXXXXX";
	struct clif_snapshot snap = { 0 };
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t pkeys;
	char ini[512];
	char err[256] = "";

	CHECK(mkdtemp(dir) != NULL);
	mksubdirs(dir);
	write_msg(dir, "", "100.a.host:2,", "lone note", NULL);
	snprintf(ini, sizeof ini, "%s/accounts.ini", dir);
	{
		FILE *f = fopen(ini, "w");

		CHECK(f != NULL);
		if (f) {
			fprintf(f, "[account.test]\nmaildir = %s\n", dir);
			fclose(f);
		}
	}
	CHECK(clif_accounts_load(ini, &snap, err, sizeof err) == 0);
	setup(&s, &cfg, &snap);
	tam_key_init(&pkeys);

	/* No Archive/Trash folders: moves refuse with a status note. */
	CHECK(press(&s, &pkeys, "a") == CLIF_KEY_NONE);
	CHECK(strstr(s.search.note, "no Archive folder") != NULL);
	CHECK(press(&s, &pkeys, "d") == CLIF_KEY_NONE);
	CHECK(strstr(s.search.note, "no Trash folder") != NULL);
	CHECK(box_count(dir, "") == 1);

	/* Empty undo/redo stacks report themselves. */
	CHECK(press_bytes(&s, &pkeys, "\x1a", 1) == CLIF_KEY_NONE);
	CHECK(strstr(s.search.note, "nothing to undo") != NULL);
	CHECK(press_bytes(&s, &pkeys, "\x19", 1) == CLIF_KEY_NONE);
	CHECK(strstr(s.search.note, "nothing to redo") != NULL);

	teardown(&s, &cfg);
	clif_accounts_free(&snap);
	cleanup_tree(dir);
}

static void test_collision_rolls_back(void)
{
	char dir[] = "/tmp/tam-clif-actions-XXXXXX";
	struct clif_snapshot snap = { 0 };
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t pkeys;

	make_store(dir);
	/* A squatter with the same basename already sits in Trash. */
	write_msg(dir, ".Trash", "100.a.host:2,", "squatter", NULL);
	load_store(dir, &snap);
	setup(&s, &cfg, &snap);
	tam_key_init(&pkeys);

	CHECK(press_bytes(&s, &pkeys, "\x01", 1) == CLIF_KEY_MARK);
	CHECK(press(&s, &pkeys, "d") == CLIF_KEY_ACTION);
	CHECK(strstr(s.search.note, "rolled back") != NULL);
	CHECK(s.actions.undo_count == 0);
	CHECK(box_count(dir, "") == 3);
	CHECK(box_has(dir, "", "100.a.host:2,"));
	CHECK(box_count(dir, ".Trash") == 1);

	teardown(&s, &cfg);
	clif_accounts_free(&snap);
	cleanup_tree(dir);
}

static void test_marks_survive_rescan(void)
{
	char dir[] = "/tmp/tam-clif-actions-XXXXXX";
	struct clif_snapshot snap = { 0 };
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t pkeys;

	make_store(dir);
	load_store(dir, &snap);
	setup(&s, &cfg, &snap);
	tam_key_init(&pkeys);

	CHECK(press(&s, &pkeys, "v") == CLIF_KEY_MARK);
	/* A rescan (an mbsync delivery) keeps marks and the cursor key. */
	write_msg(dir, "", "400.d.host:2,", "fresh arrival", NULL);
	CHECK(clif_accounts_refresh_mailbox(&snap, "test", ".") == 0);
	CHECK(clif_state_reconcile(&s.state, &snap) == 0);
	CHECK(clif_state_is_marked(&s.state, "100.a.host:2,"));
	CHECK(strcmp(s.state.cursor_key, "100.a.host") == 0);

	teardown(&s, &cfg);
	clif_accounts_free(&snap);
	cleanup_tree(dir);
}

static void test_filter_scopes_select_all(void)
{
	char dir[] = "/tmp/tam-clif-actions-XXXXXX";
	struct clif_snapshot snap = { 0 };
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t pkeys;

	CHECK(mkdtemp(dir) != NULL);
	mksubdirs(dir);
	{
		char p[512];

		snprintf(p, sizeof p, "%s/.Archive", dir);
		CHECK(mkdir(p, 0700) == 0);
		mksubdirs(p);
		snprintf(p, sizeof p, "%s/.Trash", dir);
		CHECK(mkdir(p, 0700) == 0);
		mksubdirs(p);
	}
	write_msg(dir, "", "100.a.host:2,", "keepme one", NULL);
	write_msg(dir, "", "200.b.host:2,", "other", NULL);
	write_msg(dir, "", "300.c.host:2,", "keepme two", NULL);
	load_store(dir, &snap);
	setup(&s, &cfg, &snap);
	tam_key_init(&pkeys);

	CHECK(press(&s, &pkeys, ":") == CLIF_KEY_TEXT);
	type_text(&s, &pkeys, "filter keepme");
	CHECK(press_name(&s, "Enter") == CLIF_KEY_SEARCH);
	CHECK(s.search.filter_active && s.search.row_count == 2);

	/* Select-all marks only the filtered rows. */
	CHECK(press_bytes(&s, &pkeys, "\x01", 1) == CLIF_KEY_MARK);
	CHECK(s.state.mark_count == 2);
	CHECK(clif_state_is_marked(&s.state, "100.a.host:2,"));
	CHECK(!clif_state_is_marked(&s.state, "200.b.host:2,"));

	/* Bulk flag touches only the marked pair. */
	CHECK(press(&s, &pkeys, "*") == CLIF_KEY_ACTION);
	CHECK(box_has(dir, "", "100.a.host:2,F"));
	CHECK(box_has(dir, "", "300.c.host:2,F"));
	CHECK(box_has(dir, "", "200.b.host:2,"));

	CHECK(press_name(&s, "Escape") == CLIF_KEY_SEARCH);
	CHECK(!s.search.filter_active && s.state.mark_count == 2);

	teardown(&s, &cfg);
	clif_accounts_free(&snap);
	cleanup_tree(dir);
}

static void test_thread_collapse_survives_flag(void)
{
	char dir[] = "/tmp/tam-clif-actions-XXXXXX";
	struct clif_snapshot snap = { 0 };
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t pkeys;

	CHECK(mkdtemp(dir) != NULL);
	mksubdirs(dir);
	{
		char p[512];

		snprintf(p, sizeof p, "%s/.Archive", dir);
		CHECK(mkdir(p, 0700) == 0);
		mksubdirs(p);
		snprintf(p, sizeof p, "%s/.Trash", dir);
		CHECK(mkdir(p, 0700) == 0);
		mksubdirs(p);
	}
	write_msg_id(dir, "", "100.a.host:2,", "thread root", "t1@ex",
	             NULL);
	write_msg_id(dir, "", "200.b.host:2,", "thread reply", "t2@ex",
	             "References: <t1@ex>\nIn-Reply-To: <t1@ex>\n");
	load_store(dir, &snap);
	setup(&s, &cfg, &snap);
	CHECK(clif_session_refresh_threads(&s) == 0);
	CHECK(s.threads.active && s.threads.visible_count == 2);
	tam_key_init(&pkeys);

	CHECK(press(&s, &pkeys, "t") == CLIF_KEY_THREAD);
	CHECK(s.threads.visible_count == 1);
	CHECK(press(&s, &pkeys, "v") == CLIF_KEY_MARK);
	CHECK(press(&s, &pkeys, "*") == CLIF_KEY_ACTION);
	CHECK(s.threads.visible_count == 1);
	CHECK(clif_state_is_collapsed(&s.state, "100.a.host:2,F", false));
	CHECK(box_has(dir, "", "100.a.host:2,F"));
	CHECK(press_bytes(&s, &pkeys, "\x1a", 1) == CLIF_KEY_ACTION);
	CHECK(clif_state_is_collapsed(&s.state, "100.a.host:2,", false));
	CHECK(box_has(dir, "", "100.a.host:2,"));

	teardown(&s, &cfg);
	clif_accounts_free(&snap);
	cleanup_tree(dir);
}

static void test_move_as_validation(void)
{
	char dir[] = "/tmp/tam-clif-actions-XXXXXX";
	char p[512];
	int rootfd, boxfd = -1;
	char out[CLIF_MAILDIR_NAME_MAX];

	CHECK(mkdtemp(dir) != NULL);
	mksubdirs(dir);
	snprintf(p, sizeof p, "%s/cur/100.a.host:2,", dir);
	write_file(p, "x\n");
	rootfd = open(dir, CLIF_DIR_FLAGS);
	CHECK(rootfd >= 0);
	boxfd = rootfd;

	/* Unsafe names never reach the filesystem. */
	CHECK(clif_action_move_as(boxfd, boxfd, "../evil", "ok",
	                          out, sizeof out) < 0 && errno == EINVAL);
	CHECK(clif_action_move_as(boxfd, boxfd, "ok", "/abs",
	                          out, sizeof out) < 0 && errno == EINVAL);
	CHECK(clif_action_move_as(boxfd, boxfd, ".hidden", "ok",
	                          out, sizeof out) < 0 && errno == EINVAL);
	CHECK(clif_action_move_as(boxfd, boxfd, "a/b", "ok",
	                          out, sizeof out) < 0 && errno == EINVAL);
	CHECK(clif_action_move_as(boxfd, boxfd, "", "ok",
	                          out, sizeof out) < 0 && errno == EINVAL);
	/* Missing source and tiny out buffers fail cleanly. */
	CHECK(clif_action_move_as(boxfd, boxfd, "gone", "gone2",
	                          out, sizeof out) < 0 && errno == ENOENT);
	CHECK(clif_action_move_as(boxfd, boxfd, "100.a.host:2,",
	                          "100.a.host:2,", out, 4) < 0 &&
	      errno == ENAMETOOLONG);
	/* Same-name same-box is a no-op success. */
	CHECK(clif_action_move_as(boxfd, boxfd, "100.a.host:2,",
	                          "100.a.host:2,", out, sizeof out) == 0);
	CHECK(strcmp(out, "100.a.host:2,") == 0);

	close(rootfd);
	unlink_all(p);
	{
		char sub[512];

		snprintf(sub, sizeof sub, "%s/cur", dir);
		rmdir(sub);
		snprintf(sub, sizeof sub, "%s/new", dir);
		rmdir(sub);
		snprintf(sub, sizeof sub, "%s/tmp", dir);
		rmdir(sub);
	}
	rmdir(dir);
}

static void test_stack_limits(void)
{
	struct clif_actions a;
	struct clif_action staged = { 0 };

	clif_actions_init(&a);
	CHECK(clif_actions_pop_undo(&a, &staged) < 0);
	CHECK(clif_actions_pop_redo(&a, &staged) < 0);

	/* Fill past the depth cap: the oldest batch drops off. */
	for (int i = 0; i < (int)CLIF_ACTION_DEPTH_MAX + 3; i++) {
		struct clif_action act = { 0 };
		char before[32];
		char after[32];

		snprintf(before, sizeof before, "m%d:2,", i);
		snprintf(after, sizeof after, "m%d:2,S", i);
		act.msgs = malloc(sizeof *act.msgs);
		CHECK(act.msgs != NULL);
		act.msgs[0].from_box = strdup(".");
		act.msgs[0].to_box = strdup(".");
		act.msgs[0].before = strdup(before);
		act.msgs[0].after = strdup(after);
		act.count = 1;
		CHECK(clif_actions_push(&a, &act) == 0);
	}
	CHECK(a.undo_count == CLIF_ACTION_DEPTH_MAX);
	CHECK(strcmp(a.undo[0].msgs[0].before, "m3:2,") == 0);
	CHECK(a.redo_count == 0);

	/* Undo stages to redo; a fresh push clears the redo future. */
	CHECK(clif_actions_pop_undo(&a, &staged) == 0);
	CHECK(clif_actions_stage_redo(&a, &staged) == 0);
	CHECK(a.redo_count == 1);
	{
		struct clif_action act = { 0 };

		act.msgs = malloc(sizeof *act.msgs);
		CHECK(act.msgs != NULL);
		act.msgs[0].from_box = strdup(".");
		act.msgs[0].to_box = strdup(".");
		act.msgs[0].before = strdup("n:2,");
		act.msgs[0].after = strdup("n:2,S");
		act.count = 1;
		CHECK(clif_actions_push(&a, &act) == 0);
	}
	CHECK(a.redo_count == 0);

	clif_actions_clear(&a);
	CHECK(a.undo_count == 0 && a.redo_count == 0);
	clif_actions_free(&a);
}

int main(void)
{
	test_mark_toggle();
	test_select_all_and_bulk_flag();
	test_archive_and_undo();
	test_delete_cursor_fallback();
	test_missing_folders();
	test_collision_rolls_back();
	test_marks_survive_rescan();
	test_filter_scopes_select_all();
	test_thread_collapse_survives_flag();
	test_move_as_validation();
	test_stack_limits();
	if (failures)
		fprintf(stderr, "test_actions: %d failure(s)\n", failures);
	return failures != 0;
}
