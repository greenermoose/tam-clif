/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Unit and key-driven tests for 0.5.1 Drafts persistence and the
 * $EDITOR handoff: render/parse round trips, atomic Drafts writes,
 * editor resolution and round trips with fake editors, and the e/p
 * session flow (edit, save, resume from Drafts).
 */
#define _GNU_SOURCE
#include "draft.h"

#include "accounts.h"
#include "compose.h"
#include "config.h"
#include "maildir.h"
#include "session.h"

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

/* Fixed timestamp: Fri, 01 Jan 2027 00:00:00 +0000. */
#define WHEN ((time_t)1798761600)

/* Drive key bytes through the session like test_compose.c does. */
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

static void write_all(const char *path, const void *data, size_t len)
{
	int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC,
	              0600);

	CHECK(fd >= 0);
	CHECK(fd < 0 || write(fd, data, len) == (ssize_t)len);
	if (fd >= 0)
		close(fd);
}

static void test_editor_resolve(void)
{
	const char *old = getenv("EDITOR");
	char *saved = old ? strdup(old) : NULL;

	CHECK(setenv("EDITOR", "my-editor -w", 1) == 0);
	CHECK(strcmp(clif_draft_editor(NULL), "my-editor -w") == 0);
	CHECK(strcmp(clif_draft_editor("cfg-editor"), "my-editor -w") == 0);
	CHECK(setenv("EDITOR", "", 1) == 0);
	CHECK(strcmp(clif_draft_editor("cfg-editor"), "cfg-editor") == 0);
	CHECK(strcmp(clif_draft_editor(NULL), "tam-edit") == 0);
	CHECK(unsetenv("EDITOR") == 0);
	CHECK(strcmp(clif_draft_editor("cfg-editor"), "cfg-editor") == 0);
	CHECK(strcmp(clif_draft_editor(""), "tam-edit") == 0);
	if (saved) {
		CHECK(setenv("EDITOR", saved, 1) == 0);
		free(saved);
	} else {
		CHECK(unsetenv("EDITOR") == 0);
	}
}

/* A reply-shaped buffer: generated headers plus threading linkage. */
static void make_reply(struct clif_compose *c)
{
	clif_compose_init(c);
	c->kind = CLIF_COMPOSE_REPLY;
	c->from = strdup("me@example.org");
	c->to = strdup("\"Doe, Jane\" <jane@example.org>");
	c->cc = strdup("");
	c->subject = strdup("Re: Hello");
	c->in_reply_to = strdup("m0@example.org");
	c->references = strdup("root@example.org m0@example.org");
	c->date = strdup("Fri, 01 Jan 2027 00:00:00 +0000");
	c->body = strdup("> Hi there.\n");
	CHECK(c->from && c->to && c->cc && c->subject &&
	      c->in_reply_to && c->references && c->date && c->body);
}

static void test_render_parse(void)
{
	struct clif_compose c, back;
	char *rendered = NULL;
	size_t len = 0;

	make_reply(&c);
	CHECK(clif_compose_attach(&c, "/tmp/one file.pdf") == 0);
	CHECK(clif_compose_attach(&c, "/tmp/missing.txt") == 0);
	CHECK(clif_draft_render(&c, &rendered, &len) == 0);
	CHECK(rendered && len == strlen(rendered));
	CHECK(strstr(rendered, "X-Tam-Clif-Kind: reply\n") != NULL);
	CHECK(strstr(rendered,
	             "X-Tam-Clif-Attachment: /tmp/one file.pdf\n") != NULL);
	CHECK(strstr(rendered,
	             "X-Tam-Clif-Attachment: /tmp/missing.txt\n") != NULL);
	CHECK(strstr(rendered, "\n\n> Hi there.\n") != NULL);
	clif_compose_init(&back);
	CHECK(clif_draft_parse(rendered, len, &back) == 0);
	CHECK(back.kind == CLIF_COMPOSE_REPLY);
	CHECK(strcmp(back.from, "me@example.org") == 0);
	CHECK(strcmp(back.to, "\"Doe, Jane\" <jane@example.org>") == 0);
	CHECK(strcmp(back.cc, "") == 0);
	CHECK(strcmp(back.subject, "Re: Hello") == 0);
	CHECK(strcmp(back.in_reply_to, "m0@example.org") == 0);
	CHECK(strcmp(back.references, "root@example.org m0@example.org") == 0);
	CHECK(strcmp(back.date, "Fri, 01 Jan 2027 00:00:00 +0000") == 0);
	CHECK(back.attach_count == 2);
	CHECK(strcmp(back.attachments[0], "/tmp/one file.pdf") == 0);
	CHECK(strcmp(back.attachments[1], "/tmp/missing.txt") == 0);
	CHECK(strcmp(back.body, "> Hi there.\n") == 0);
	CHECK(!back.dirty);
	clif_compose_free(&back);
	free(rendered);
	clif_compose_free(&c);

	/* A blank buffer renders and parses too. */
	CHECK(clif_compose_new(&c, "me@example.org", WHEN) == 0);
	CHECK(clif_draft_render(&c, &rendered, NULL) == 0);
	clif_compose_init(&back);
	CHECK(clif_draft_parse(rendered, strlen(rendered), &back) == 0);
	CHECK(back.kind == CLIF_COMPOSE_NEW);
	CHECK(strcmp(back.from, "me@example.org") == 0);
	CHECK(strcmp(back.body, "") == 0);
	clif_compose_free(&back);
	free(rendered);
	clif_compose_free(&c);
}

static void test_render_sanitizes(void)
{
	struct clif_compose c, back;
	char *rendered = NULL;
	char *folded = NULL;
	char long_subject[1204];

	make_reply(&c);
	free(c.subject);
	c.subject = strdup("Hi\r\nBcc: evil@example.org");
	CHECK(c.subject != NULL);
	CHECK(clif_draft_render(&c, &rendered, NULL) == 0);
	CHECK(strstr(rendered, "Subject: HiBcc: evil@example.org\n") != NULL);
	CHECK(strstr(rendered, "\nBcc:") == NULL);
	clif_compose_init(&back);
	CHECK(clif_draft_parse(rendered, strlen(rendered), &back) == 0);
	CHECK(strcmp(back.subject, "HiBcc: evil@example.org") == 0);
	clif_compose_free(&back);
	free(rendered);
	clif_compose_free(&c);

	/* A long value folds at spaces and parses back unchanged. */
	make_reply(&c);
	for (size_t i = 0; i < sizeof long_subject - 1; i++)
		long_subject[i] = i % 12 == 11 ? ' ' : 'a';
	long_subject[sizeof long_subject - 1] = '\0';
	free(c.subject);
	c.subject = strdup(long_subject);
	CHECK(c.subject != NULL);
	CHECK(clif_draft_render(&c, &folded, NULL) == 0);
	{
		size_t line = 0;

		for (const char *p = folded; *p; p++) {
			line = *p == '\n' ? 0 : line + 1;
			CHECK(line <= 998);
		}
	}
	clif_compose_init(&back);
	CHECK(clif_draft_parse(folded, strlen(folded), &back) == 0);
	CHECK(strcmp(back.subject, long_subject) == 0);
	clif_compose_free(&back);
	free(folded);
	clif_compose_free(&c);

	/* An unbreakable token past one field is refused. */
	make_reply(&c);
	free(c.subject);
	c.subject = malloc(2001);
	CHECK(c.subject != NULL);
	if (c.subject) {
		memset(c.subject, 'x', 2000);
		c.subject[2000] = '\0';
		rendered = NULL;
		CHECK(clif_draft_render(&c, &rendered, NULL) < 0);
		CHECK(errno == E2BIG && rendered == NULL);
	}
	clif_compose_free(&c);
}

static void test_parse_refuses(void)
{
	struct clif_compose c, back;
	char *rendered = NULL;
	size_t len = 0;

	make_reply(&c);
	CHECK(clif_draft_render(&c, &rendered, &len) == 0);

	/* A NUL anywhere poisons the file. */
	clif_compose_init(&back);
	{
		char tenth = rendered[10];

		rendered[10] = '\0';
		CHECK(clif_draft_parse(rendered, len, &back) < 0);
		CHECK(errno == EINVAL);
		rendered[10] = tenth;
	}
	clif_compose_free(&back);

	/* No blank line: headers without a body separator. */
	clif_compose_init(&back);
	{
		char *nosep = malloc(len + 1);

		CHECK(nosep != NULL);
		memcpy(nosep, rendered, len);
		nosep[len] = '\0';
		for (size_t i = 0; i + 1 < len; i++) {
			if (nosep[i] == '\n' && nosep[i + 1] == '\n') {
				nosep[i] = ' ';
				break;
			}
		}
		CHECK(clif_draft_parse(nosep, len, &back) < 0);
		free(nosep);
	}
	clif_compose_free(&back);

	/* Unknown kind marker. */
	clif_compose_init(&back);
	{
		char *evil = strdup(rendered);

		CHECK(evil != NULL);
		CHECK(strstr(evil, "reply\n") != NULL);
		memcpy(strstr(evil, "reply\n"), "messa", 5);
		CHECK(clif_draft_parse(evil, len, &back) < 0);
		free(evil);
	}
	clif_compose_free(&back);

	/* CR in a header value. */
	clif_compose_init(&back);
	{
		char *evil = strdup(rendered);

		CHECK(evil != NULL);
		CHECK(strstr(evil, "Subject:") != NULL);
		strstr(evil, "Subject:")[8] = '\r';
		CHECK(clif_draft_parse(evil, len, &back) < 0);
		free(evil);
	}
	clif_compose_free(&back);
	free(rendered);
	clif_compose_free(&c);
}

/* Fresh synthetic account root with cur/, new/ and tmp/. */
static void make_root(char dir[64])
{
	char path[512];
	int rc;

	CHECK(mkdtemp(dir) != NULL);
	rc = snprintf(path, sizeof path, "%s/cur", dir);
	CHECK(rc > 0 && (size_t)rc < sizeof path);
	CHECK(mkdir(path, 0700) == 0);
	rc = snprintf(path, sizeof path, "%s/new", dir);
	CHECK(rc > 0 && (size_t)rc < sizeof path);
	CHECK(mkdir(path, 0700) == 0);
	rc = snprintf(path, sizeof path, "%s/tmp", dir);
	CHECK(rc > 0 && (size_t)rc < sizeof path);
	CHECK(mkdir(path, 0700) == 0);
}

/* First entry name under subdir (skipping dot files). -1 when empty. */
static int first_entry(const char *dir, const char *sub, char *out,
                       size_t outlen)
{
	char path[1024];
	DIR *d;
	struct dirent *e;
	int rc;

	CHECK(snprintf(path, sizeof path, "%s/%s", dir, sub) > 0);
	d = opendir(path);
	CHECK(d != NULL);
	if (!d)
		return -1;
	rc = -1;
	while ((e = readdir(d)) != NULL) {
		if (e->d_name[0] == '.')
			continue;
		CHECK(strlen(e->d_name) + 1 <= outlen);
		if (strlen(e->d_name) + 1 > outlen)
			break;
		memcpy(out, e->d_name, strlen(e->d_name) + 1);
		rc = 0;
		break;
	}
	closedir(d);
	return rc;
}

static void test_save_load(void)
{
	char dir[64] = "/tmp/tam-clif-draft-XXXXXX";
	struct clif_compose c, back;
	char key0[128], key1[128];
	char name[256];

	make_root(dir);
	make_reply(&c);
	CHECK(clif_draft_save(dir, &c, key0, sizeof key0) == 0);
	CHECK(clif_draft_save(dir, &c, key1, sizeof key1) == 0);
	CHECK(strcmp(key0, key1) != 0);

	/* The Drafts tree exists; files land in new/. */
	{
		struct stat st;
		char path[1024];

		CHECK(snprintf(path, sizeof path, "%s/.Drafts/new/%s", dir,
		               key0) > 0);
		CHECK(stat(path, &st) == 0);
		CHECK((st.st_mode & 0777) == 0600);
	}

	/* Both drafts load back identical. */
	clif_compose_init(&back);
	CHECK(clif_draft_load(dir, key0, &back) == 0);
	CHECK(back.kind == CLIF_COMPOSE_REPLY);
	CHECK(strcmp(back.to, c.to) == 0);
	CHECK(strcmp(back.body, c.body) == 0);
	CHECK(strcmp(back.references, c.references) == 0);
	clif_compose_free(&back);
	clif_compose_init(&back);
	CHECK(clif_draft_load(dir, key1, &back) == 0);
	CHECK(strcmp(back.subject, "Re: Hello") == 0);
	clif_compose_free(&back);

	/* A synced-to-cur name (with :2, flags) loads too. */
	{
		char from[1024], to[1024];

		CHECK(snprintf(from, sizeof from, "%s/.Drafts/new/%s", dir,
		               key0) > 0);
		CHECK(snprintf(to, sizeof to, "%s/.Drafts/cur/%s:2,",
		               dir, key0) > 0);
		CHECK(rename(from, to) == 0);
		CHECK(snprintf(name, sizeof name, "%s:2,", key0) > 0);
	}
	clif_compose_init(&back);
	CHECK(clif_draft_load(dir, name, &back) == 0);
	CHECK(strcmp(back.body, "> Hi there.\n") == 0);
	clif_compose_free(&back);
	clif_compose_free(&c);

	/* Missing maildir, missing file, and escaping names fail. */
	CHECK(clif_draft_save(NULL, &c, NULL, 0) < 0);
	CHECK(clif_draft_load(dir, "no-such-draft", &back) < 0);
	CHECK(clif_draft_load(dir, "../escape", &back) < 0);
	CHECK(clif_draft_load(dir, "", &back) < 0);
	clif_compose_free(&back);
}

static void test_edit(void)
{
	char dir[64] = "/tmp/tam-clif-edit-XXXXXX";
	struct clif_compose c;
	char script[1024], nulsrc[1024], editor[2048];

	make_root(dir);
	make_reply(&c);

	/* "true" leaves the body alone. */
	CHECK(setenv("EDITOR", "true", 1) == 0);
	free(c.body);
	c.body = strdup("stay\n");
	CHECK(c.body != NULL);
	CHECK(clif_draft_edit(clif_draft_editor(NULL), &c.body) == 0);
	CHECK(strcmp(c.body, "stay\n") == 0);

	/* "false" fails and keeps the body. */
	CHECK(setenv("EDITOR", "false", 1) == 0);
	CHECK(clif_draft_edit(clif_draft_editor(NULL), &c.body) < 0);
	CHECK(strcmp(c.body, "stay\n") == 0);

	/* A script editor appends through the appended path. */
	CHECK(snprintf(script, sizeof script, "%s/append.sh",
	               dir) > 0);
	write_all(script,
	          "#!/bin/sh\nprintf 'edited\\n' >> \"$1\"\n",
	          strlen("#!/bin/sh\nprintf 'edited\\n' >> \"$1\"\n"));
	CHECK(snprintf(editor, sizeof editor, "sh %s", script) > 0);
	CHECK(setenv("EDITOR", editor, 1) == 0);
	CHECK(clif_draft_edit(clif_draft_editor(NULL), &c.body) == 1);
	CHECK(strcmp(c.body, "stay\nedited\n") == 0);

	/* A bare %1 token names the same temp file. */
	free(c.body);
	c.body = strdup("stay\n");
	CHECK(c.body != NULL);
	CHECK(snprintf(editor, sizeof editor, "sh %s %%1", script) > 0);
	CHECK(setenv("EDITOR", editor, 1) == 0);
	CHECK(clif_draft_edit(clif_draft_editor(NULL), &c.body) == 1);
	CHECK(strcmp(c.body, "stay\nedited\n") == 0);

	/* A NUL from the editor is refused and the body is kept. */
	CHECK(snprintf(nulsrc, sizeof nulsrc, "%s/nul", dir) > 0);
	{
		char poison[] = { 'A', '\0', 'B' };

		write_all(nulsrc, poison, sizeof poison);
	}
	free(c.body);
	c.body = strdup("stay\n");
	CHECK(c.body != NULL);
	CHECK(snprintf(editor, sizeof editor, "cp %s", nulsrc) > 0);
	CHECK(setenv("EDITOR", editor, 1) == 0);
	CHECK(clif_draft_edit(clif_draft_editor(NULL), &c.body) < 0);
	CHECK(strcmp(c.body, "stay\n") == 0);

	/* A missing editor fails and keeps the body. */
	CHECK(setenv("EDITOR", "tam-clif-no-such-editor-xyz", 1) == 0);
	CHECK(clif_draft_edit(clif_draft_editor(NULL), &c.body) < 0);
	CHECK(strcmp(c.body, "stay\n") == 0);

	CHECK(unsetenv("EDITOR") == 0);
	clif_compose_free(&c);
}

/* Session on a synthetic root: one INBOX message, cursor on it. */
static void maildir_session(char dir[64], struct clif_message messages[1],
                            struct clif_mailbox boxes[1],
                            struct clif_account accounts[1],
                            struct clif_snapshot *snap,
                            struct clif_config *cfg, struct clif_session *s)
{
	static const char msg0[] =
		"From: \"Doe, Jane\" <jane@example.org>\n"
		"To: me@example.org\n"
		"Subject: Hello\n"
		"Date: Fri, 01 Jan 2027 00:00:00 +0000\n"
		"Message-ID: <m0@example.org>\n"
		"\n"
		"Hi there.\n";
	char path[512];
	static const char name0[] = "1000.M1P1.host:2,S";
	int fd;

	make_root(dir);
	CHECK(snprintf(path, sizeof path, "%s/cur/%s", dir, name0) > 0);
	fd = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC,
	          0600);
	CHECK(fd >= 0);
	CHECK(fd < 0 || write(fd, msg0, sizeof msg0 - 1) ==
	      (ssize_t)(sizeof msg0 - 1));
	if (fd >= 0)
		close(fd);

	messages[0] = (struct clif_message){ name0, "First" };
	boxes[0] = (struct clif_mailbox){ ".", "INBOX", messages, 1 };
	accounts[0] = (struct clif_account){ "me@example.org",
	                                     "me@example.org", boxes, 1,
	                                     dir };
	snap->accounts = accounts;
	snap->account_count = 1;

	CHECK(clif_config_init(cfg) == 0);
	clif_session_init(s, cfg, "xterm", NULL);
	s->snapshot = snap;
	CHECK(clif_state_reconcile(&s->state, snap) == 0);
	s->state.focus = CLIF_PANE_MESSAGES;
}

/* e with no draft outside Drafts refuses; p with no draft refuses. */
static void test_session_no_draft(void)
{
	char dir[64] = "/tmp/tam-clif-draft-keys-XXXXXX";
	struct clif_message messages[1];
	struct clif_mailbox boxes[1];
	struct clif_account accounts[1];
	struct clif_snapshot snap = { 0 };
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t p;
	const char *old = getenv("EDITOR");
	char *saved = old ? strdup(old) : NULL;

	maildir_session(dir, messages, boxes, accounts, &snap, &cfg, &s);
	tam_key_init(&p);
	CHECK(setenv("EDITOR", "true", 1) == 0);

	CHECK(press(&s, &p, "e") == CLIF_KEY_NONE);
	CHECK(!s.compose_open);
	CHECK(press(&s, &p, "p") == CLIF_KEY_NONE);
	CHECK(!s.compose_open);
	/* Ctrl+S stays a view-only chord in the list. */
	CHECK(press(&s, &p, "c") == CLIF_KEY_COMPOSE);
	CHECK(press_name(&s, "Ctrl+S") == CLIF_KEY_NONE);
	CHECK(s.compose_open);
	CHECK(press_name(&s, "Ctrl+D") == CLIF_KEY_CLOSE);

	if (saved) {
		CHECK(setenv("EDITOR", saved, 1) == 0);
		free(saved);
	} else {
		CHECK(unsetenv("EDITOR") == 0);
	}
	clif_session_free(&s);
	clif_config_free(&cfg);
}

/* c, e with a failing/passing fake editor, then p saves to Drafts.
 * The snapshot comes from the accounts loader (like test_actions.c),
 * because saving refreshes the mailbox and refresh frees and
 * replaces the loader-owned message arrays. */
static void test_session_edit_save(void)
{
	char dir[64] = "/tmp/tam-clif-draft-save-XXXXXX";
	struct clif_snapshot snap = { 0 };
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t p;
	const char *old = getenv("EDITOR");
	char *saved = old ? strdup(old) : NULL;
	char key[256];
	char ini[512];
	char msgpath[512];
	char err[256] = "";
	static const char msg0[] =
		"From: \"Doe, Jane\" <jane@example.org>\n"
		"To: test@example.org\n"
		"Subject: Hello\n"
		"Date: Fri, 01 Jan 2027 00:00:00 +0000\n"
		"Message-ID: <m0@example.org>\n"
		"\n"
		"Hi there.\n";
	int fd;

	make_root(dir);
	CHECK(snprintf(msgpath, sizeof msgpath, "%s/cur/1000.M1P1.host:2,",
	               dir) > 0);
	fd = open(msgpath, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC,
	          0600);
	CHECK(fd >= 0);
	CHECK(fd < 0 || write(fd, msg0, sizeof msg0 - 1) ==
	      (ssize_t)(sizeof msg0 - 1));
	if (fd >= 0)
		close(fd);
	CHECK(snprintf(ini, sizeof ini, "%s/accounts.ini", dir) > 0);
	write_all(ini, "", 0);
	{
		FILE *f = fopen(ini, "w");

		CHECK(f != NULL);
		if (f) {
			fprintf(f, "[account.test]\nmaildir = %s\n", dir);
			fclose(f);
		}
	}
	CHECK(clif_accounts_load(ini, &snap, err, sizeof err) == 0);
	CHECK(clif_config_init(&cfg) == 0);
	clif_session_init(&s, &cfg, "xterm", NULL);
	s.snapshot = &snap;
	CHECK(clif_state_reconcile(&s.state, &snap) == 0);
	s.state.focus = CLIF_PANE_MESSAGES;
	tam_key_init(&p);

	CHECK(press(&s, &p, "r") == CLIF_KEY_COMPOSE);
	CHECK(s.compose.dirty);

	/* A failing editor keeps the draft and its body. */
	CHECK(setenv("EDITOR", "false", 1) == 0);
	CHECK(press(&s, &p, "e") == CLIF_KEY_COMPOSE);
	CHECK(s.compose_open && s.compose.dirty);
	CHECK(strcmp(s.compose.body, "> Hi there.\n") == 0);

	/* A passing no-op editor leaves the body alone. */
	CHECK(setenv("EDITOR", "true", 1) == 0);
	CHECK(press(&s, &p, "e") == CLIF_KEY_COMPOSE);
	CHECK(strcmp(s.compose.body, "> Hi there.\n") == 0);

	/* p saves to Drafts, clears dirty, and the file parses back. */
	CHECK(press(&s, &p, "p") == CLIF_KEY_SAVE);
	CHECK(s.compose_open && !s.compose.dirty);
	CHECK(first_entry(dir, ".Drafts/new", key, sizeof key) == 0);
	{
		struct clif_compose back;

		clif_compose_init(&back);
		CHECK(clif_draft_load(dir, key, &back) == 0);
		CHECK(back.kind == CLIF_COMPOSE_REPLY);
		CHECK(strcmp(back.to, s.compose.to) == 0);
		CHECK(strcmp(back.body, s.compose.body) == 0);
		clif_compose_free(&back);
	}

	/* Quitting with the saved (clean) draft still refuses per 0.5.0. */
	CHECK(press_name(&s, "Ctrl+Q") == CLIF_KEY_NONE);
	CHECK(s.running && s.compose_open);
	CHECK(press_name(&s, "Ctrl+D") == CLIF_KEY_CLOSE);

	if (saved) {
		CHECK(setenv("EDITOR", saved, 1) == 0);
		free(saved);
	} else {
		CHECK(unsetenv("EDITOR") == 0);
	}
	clif_session_free(&s);
	clif_config_free(&cfg);
	clif_accounts_free(&snap);
}

/* A saved draft resumes from the Drafts folder, from the list and
 * from the pager. */
static void test_session_resume(void)
{
	char dir[64] = "/tmp/tam-clif-draft-resume-XXXXXX";
	struct clif_compose c;
	struct clif_message messages[1];
	struct clif_mailbox boxes[1];
	struct clif_account accounts[1];
	struct clif_snapshot snap = { 0 };
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t p;
	char key[256];
	char draftfile[256];

	make_root(dir);
	make_reply(&c);
	CHECK(clif_draft_save(dir, &c, key, sizeof key) == 0);
	clif_compose_free(&c);
	CHECK(snprintf(draftfile, sizeof draftfile, "%s", key) > 0);

	/* The Drafts box carries the saved file by its stable key. */
	messages[0] = (struct clif_message){ draftfile, "Draft" };
	boxes[0] = (struct clif_mailbox){ ".Drafts", "Drafts", messages,
	                                  1 };
	accounts[0] = (struct clif_account){ "me@example.org",
	                                     "me@example.org", boxes, 1,
	                                     dir };
	snap.accounts = accounts;
	snap.account_count = 1;

	CHECK(clif_config_init(&cfg) == 0);
	clif_session_init(&s, &cfg, "xterm", NULL);
	s.snapshot = &snap;
	CHECK(clif_state_reconcile(&s.state, &snap) == 0);
	s.state.focus = CLIF_PANE_MESSAGES;
	tam_key_init(&p);

	/* e on a Drafts row resumes the buffer. */
	CHECK(press(&s, &p, "e") == CLIF_KEY_COMPOSE);
	CHECK(s.compose_open);
	CHECK(s.compose.kind == CLIF_COMPOSE_REPLY);
	CHECK(strcmp(s.compose.to, "\"Doe, Jane\" <jane@example.org>") == 0);
	CHECK(strcmp(s.compose.body, "> Hi there.\n") == 0);
	CHECK(!s.compose.dirty);
	CHECK(press_name(&s, "Ctrl+D") == CLIF_KEY_CLOSE);

	/* From the pager, e resumes from the open message. */
	CHECK(press(&s, &p, "\r") == CLIF_KEY_OPEN);
	CHECK(s.view.open);
	CHECK(press(&s, &p, "e") == CLIF_KEY_COMPOSE);
	CHECK(s.compose_open);
	CHECK(strcmp(s.compose.subject, "Re: Hello") == 0);

	clif_session_free(&s);
	clif_config_free(&cfg);
}

int main(void)
{
	test_editor_resolve();
	test_render_parse();
	test_render_sanitizes();
	test_parse_refuses();
	test_save_load();
	test_edit();
	test_session_no_draft();
	test_session_edit_save();
	test_session_resume();
	return failures ? 1 : 0;
}
