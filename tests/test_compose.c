/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Unit and key-driven tests for 0.5.0 compose buffers and templates:
 * new/reply/reply-all/forward generation, subject threading prefixes,
 * References chaining, template substitution, [compose] config keys,
 * and the session open/discard/quit-refusal flow.
 */
#define _GNU_SOURCE
#include "compose.h"
#include "config.h"
#include "header.h"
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

/* Fixed timestamp: Fri, 01 Jan 2027 00:00:00 +0000. */
#define WHEN ((time_t)1798761600)

/* Drive key bytes through the session like test_sidebar.c does. */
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

static void test_date(void)
{
	char out[32];

	CHECK(clif_compose_date(WHEN, out) == 0);
	CHECK(strcmp(out, "Fri, 01 Jan 2027 00:00:00 +0000") == 0);
	CHECK(clif_compose_date(WHEN, NULL) < 0);
}

static void test_header_ok(void)
{
	CHECK(clif_compose_header_ok("Re: hello"));
	CHECK(clif_compose_header_ok(""));
	CHECK(!clif_compose_header_ok("a\rb"));
	CHECK(!clif_compose_header_ok("a\nb"));
	CHECK(!clif_compose_header_ok(NULL));
}

static void test_new(void)
{
	struct clif_compose c = { 0 };

	CHECK(clif_compose_new(&c, "me@example.org", WHEN) == 0);
	CHECK(c.kind == CLIF_COMPOSE_NEW);
	CHECK(strcmp(c.from, "me@example.org") == 0);
	CHECK(strcmp(c.to, "") == 0);
	CHECK(strcmp(c.cc, "") == 0);
	CHECK(strcmp(c.subject, "") == 0);
	CHECK(strcmp(c.in_reply_to, "") == 0);
	CHECK(strcmp(c.references, "") == 0);
	CHECK(strcmp(c.body, "") == 0);
	CHECK(strcmp(c.date, "Fri, 01 Jan 2027 00:00:00 +0000") == 0);
	CHECK(c.dirty);
	clif_compose_free(&c);
	CHECK(c.from == NULL && c.body == NULL && !c.dirty);
	/* NULL from selects "". */
	CHECK(clif_compose_new(&c, NULL, WHEN) == 0);
	CHECK(strcmp(c.from, "") == 0);
	clif_compose_free(&c);
	/* Controls in From are refused. */
	CHECK(clif_compose_new(&c, "a\nb@example.org", WHEN) < 0);
	CHECK(clif_compose_new(NULL, "me@example.org", WHEN) < 0);
}

static void test_attachments(void)
{
	struct clif_compose c;
	char name[CLIF_ATTACH_NAME_MAX + 1];
	char path[64];

	clif_compose_init(&c);
	CHECK(clif_compose_attach(&c, "/tmp/one.txt") == 0);
	CHECK(clif_compose_attach(&c, "/tmp/two.pdf") == 0);
	CHECK(c.attach_count == 2);
	CHECK(strcmp(c.attachments[0], "/tmp/one.txt") == 0);
	CHECK(strcmp(c.attachments[1], "/tmp/two.pdf") == 0);
	CHECK(c.dirty);
	CHECK(clif_compose_detach(&c, name, sizeof name) == 1);
	CHECK(strcmp(name, "two.pdf") == 0);
	CHECK(c.attach_count == 1 && c.attachments[1] == NULL);
	CHECK(clif_compose_detach(&c, name, sizeof name) == 1);
	CHECK(strcmp(name, "one.txt") == 0);
	CHECK(c.attach_count == 0);
	CHECK(clif_compose_detach(&c, name, sizeof name) == 0);
	CHECK(clif_compose_attach(&c, "relative.txt") < 0);
	CHECK(errno == EINVAL);
	for (unsigned i = 0; i < CLIF_ATTACH_MAX; i++) {
		snprintf(path, sizeof path, "/tmp/file-%u.txt", i);
		CHECK(clif_compose_attach(&c, path) == 0);
	}
	CHECK(c.attach_count == CLIF_ATTACH_MAX);
	CHECK(clif_compose_attach(&c, "/tmp/one-too-many.txt") < 0);
	CHECK(errno == E2BIG);
	clif_compose_free(&c);
	CHECK(c.attach_count == 0 && c.attachments[0] == NULL);
	CHECK(clif_compose_attach(NULL, "/tmp/one.txt") < 0);
}

/* Write len bytes of a message fixture and load it back full. */
static void load_fixture(const char *dir, int dirfd, const char *name,
                         const char *data, size_t len, struct clif_raw *raw)
{
	int fd = openat(dirfd, name, O_WRONLY | O_CREAT | O_TRUNC |
	                O_CLOEXEC, 0600);
	CHECK(fd >= 0);
	CHECK(fd < 0 || write(fd, data, len) == (ssize_t)len);
	if (fd >= 0)
		close(fd);
	(void)dir;
	memset(raw, 0, sizeof *raw);
	CHECK(clif_raw_load_full(dirfd, name, 0, raw) == 0);
}

static void test_reply(void)
{
	char dir[] = "/tmp/tam-clif-compose-XXXXXX";
	static const char msg[] =
		"From: \"Doe, Jane\" <jane@example.org>\n"
		"To: you@example.org\n"
		"Cc: carol@example.org\n"
		"Subject: Hello\n"
		"Date: Fri, 01 Jan 2027 00:00:00 +0000\n"
		"Message-ID: <m0@example.org>\n"
		"References: <root@example.org> <parent@example.org>\n"
		"\n"
		"Hi there.\n"
		"Second line.\n";
	struct clif_compose c = { 0 };
	struct clif_raw raw = { 0 };
	int dirfd;

	CHECK(mkdtemp(dir) != NULL);
	dirfd = open(dir, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	CHECK(dirfd >= 0);
	load_fixture(dir, dirfd, "m0", msg, sizeof msg - 1, &raw);

	CHECK(clif_compose_reply(&c, &raw, "me@example.org", false,
	                         WHEN, "> ") == 0);
	CHECK(c.kind == CLIF_COMPOSE_REPLY);
	CHECK(strcmp(c.from, "me@example.org") == 0);
	CHECK(strcmp(c.to, "\"Doe, Jane\" <jane@example.org>") == 0);
	CHECK(strcmp(c.cc, "") == 0);
	CHECK(strcmp(c.subject, "Re: Hello") == 0);
	CHECK(strcmp(c.in_reply_to, "m0@example.org") == 0);
	CHECK(strcmp(c.references,
	             "root@example.org parent@example.org "
	             "m0@example.org") == 0);
	CHECK(strcmp(c.body, "> Hi there.\n> Second line.\n") == 0);
	clif_compose_free(&c);

	/* NULL quote prefix selects "> ". */
	clif_raw_free(&raw);
	load_fixture(dir, dirfd, "m0", msg, sizeof msg - 1, &raw);
	CHECK(clif_compose_reply(&c, &raw, "me@example.org", false,
	                         WHEN, NULL) == 0);
	CHECK(strcmp(c.body, "> Hi there.\n> Second line.\n") == 0);
	clif_compose_free(&c);

	/* A bad prefix (line break) is refused. */
	clif_raw_free(&raw);
	load_fixture(dir, dirfd, "m0", msg, sizeof msg - 1, &raw);
	CHECK(clif_compose_reply(&c, &raw, "me@example.org", false,
	                         WHEN, ">\n") < 0);
	clif_raw_free(&raw);
	close(dirfd);
}

static void test_reply_all_self(void)
{
	char dir[] = "/tmp/tam-clif-compose-XXXXXX";
	static const char msg[] =
		"From: jane@example.org\n"
		"To: me@example.org, Bob <bob@example.org>\n"
		"Cc: carol@example.org, me@example.org\n"
		"Subject: Hello\n"
		"Message-ID: <m0@example.org>\n"
		"\n"
		"Body.\n";
	struct clif_compose c = { 0 };
	struct clif_raw raw = { 0 };
	int dirfd;

	CHECK(mkdtemp(dir) != NULL);
	dirfd = open(dir, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	CHECK(dirfd >= 0);
	load_fixture(dir, dirfd, "m0", msg, sizeof msg - 1, &raw);

	CHECK(clif_compose_reply(&c, &raw, "me@example.org", true,
	                         WHEN, "> ") == 0);
	CHECK(c.kind == CLIF_COMPOSE_REPLY_ALL);
	CHECK(strcmp(c.to,
	             "jane@example.org, Bob <bob@example.org>") == 0);
	CHECK(strcmp(c.cc, "carol@example.org") == 0);
	clif_compose_free(&c);

	clif_raw_free(&raw);
	close(dirfd);
}

static void test_reply_to_header(void)
{
	char dir[] = "/tmp/tam-clif-compose-XXXXXX";
	static const char msg[] =
		"From: jane@example.org\n"
		"Reply-To: replies@example.org\n"
		"To: me@example.org\n"
		"Subject: Hello\n"
		"Message-ID: <m0@example.org>\n"
		"\n"
		"Body.\n";
	struct clif_compose c = { 0 };
	struct clif_raw raw = { 0 };
	int dirfd;

	CHECK(mkdtemp(dir) != NULL);
	dirfd = open(dir, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	CHECK(dirfd >= 0);
	load_fixture(dir, dirfd, "m0", msg, sizeof msg - 1, &raw);

	CHECK(clif_compose_reply(&c, &raw, "me@example.org", false,
	                         WHEN, "> ") == 0);
	CHECK(strcmp(c.to, "replies@example.org") == 0);
	clif_compose_free(&c);

	clif_raw_free(&raw);
	close(dirfd);
}

static void test_subject_prefixes(void)
{
	char dir[] = "/tmp/tam-clif-compose-XXXXXX";
	int dirfd;
	struct clif_compose c = { 0 };
	struct clif_raw raw = { 0 };

	CHECK(mkdtemp(dir) != NULL);
	dirfd = open(dir, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	CHECK(dirfd >= 0);

	static const char re[] =
		"From: a@example.org\nSubject: Re: kept\n"
		"Message-ID: <a@example.org>\n\nB.\n";
	load_fixture(dir, dirfd, "a", re, sizeof re - 1, &raw);
	CHECK(clif_compose_reply(&c, &raw, "me@example.org", false,
	                         WHEN, "> ") == 0);
	CHECK(strcmp(c.subject, "Re: kept") == 0);
	clif_compose_free(&c);
	clif_raw_free(&raw);

	static const char relower[] =
		"From: a@example.org\nSubject: re: kept\n"
		"Message-ID: <a@example.org>\n\nB.\n";
	load_fixture(dir, dirfd, "a", relower, sizeof relower - 1,
	             &raw);
	CHECK(clif_compose_reply(&c, &raw, "me@example.org", false,
	                         WHEN, "> ") == 0);
	CHECK(strcmp(c.subject, "re: kept") == 0);
	clif_compose_free(&c);
	clif_raw_free(&raw);

	static const char fwd[] =
		"From: a@example.org\nSubject: Fwd: kept\n\nB.\n";
	load_fixture(dir, dirfd, "a", fwd, sizeof fwd - 1, &raw);
	CHECK(clif_compose_forward(&c, &raw, "me@example.org",
	                           WHEN, "> ") == 0);
	CHECK(strcmp(c.subject, "Fwd: kept") == 0);
	CHECK(c.kind == CLIF_COMPOSE_FORWARD);
	/* Forwards carry no threading headers. */
	CHECK(strcmp(c.in_reply_to, "") == 0);
	CHECK(strcmp(c.references, "") == 0);
	CHECK(strcmp(c.to, "") == 0);
	clif_compose_free(&c);
	clif_raw_free(&raw);

	static const char fw[] =
		"From: a@example.org\nSubject: Fw: short form kept\n\nB.\n";
	load_fixture(dir, dirfd, "a", fw, sizeof fw - 1, &raw);
	CHECK(clif_compose_forward(&c, &raw, "me@example.org",
	                           WHEN, "> ") == 0);
	CHECK(strcmp(c.subject, "Fw: short form kept") == 0);
	clif_compose_free(&c);
	clif_raw_free(&raw);
	close(dirfd);
}

static void test_forward_plain(void)
{
	char dir[] = "/tmp/tam-clif-compose-XXXXXX";
	static const char msg[] =
		"From: a@example.org\n"
		"To: me@example.org\n"
		"Subject: News\n"
		"Message-ID: <n@example.org>\n"
		"\n"
		"Read this.\n";
	struct clif_compose c = { 0 };
	struct clif_raw raw = { 0 };
	int dirfd;

	CHECK(mkdtemp(dir) != NULL);
	dirfd = open(dir, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	CHECK(dirfd >= 0);
	load_fixture(dir, dirfd, "m0", msg, sizeof msg - 1, &raw);

	CHECK(clif_compose_forward(&c, &raw, "me@example.org",
	                           WHEN, "| ") == 0);
	CHECK(strcmp(c.subject, "Fwd: News") == 0);
	CHECK(strcmp(c.body, "| Read this.\n") == 0);
	clif_compose_free(&c);

	clif_raw_free(&raw);
	close(dirfd);
}

static void test_quote_multipart(void)
{
	char dir[] = "/tmp/tam-clif-compose-XXXXXX";
	static const char msg[] =
		"From: a@example.org\n"
		"To: me@example.org\n"
		"Subject: Alt\n"
		"Message-ID: <alt@example.org>\n"
		"MIME-Version: 1.0\n"
		"Content-Type: multipart/alternative; boundary=\"bnd\"\n"
		"\n"
		"--bnd\n"
		"Content-Type: text/plain; charset=utf-8\n"
		"\n"
		"Plain wins.\n"
		"--bnd\n"
		"Content-Type: text/html; charset=utf-8\n"
		"\n"
		"<p>HTML loses.</p>\n"
		"--bnd--\n";
	struct clif_compose c = { 0 };
	struct clif_raw raw = { 0 };
	int dirfd;

	CHECK(mkdtemp(dir) != NULL);
	dirfd = open(dir, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	CHECK(dirfd >= 0);
	load_fixture(dir, dirfd, "m0", msg, sizeof msg - 1, &raw);

	CHECK(clif_compose_reply(&c, &raw, "me@example.org", false,
	                         WHEN, "> ") == 0);
	CHECK(strcmp(c.body, "> Plain wins.\n") == 0);
	clif_compose_free(&c);

	clif_raw_free(&raw);
	close(dirfd);
}

static void test_quote_controls(void)
{
	char dir[] = "/tmp/tam-clif-compose-XXXXXX";
	static const char msg[] =
		"From: a@example.org\n"
		"To: me@example.org\n"
		"Subject: Controls\n"
		"Message-ID: <c@example.org>\n"
		"\n"
		"tab\there\n"
		"nul: XEND\n"
		"cr-end\r\n"
		"del: X\n";
	struct clif_compose c = { 0 };
	struct clif_raw raw = { 0 };
	char *copy;
	int dirfd;

	CHECK(mkdtemp(dir) != NULL);
	dirfd = open(dir, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	CHECK(dirfd >= 0);
	/* Plant a NUL and a DEL in the body before writing it out. */
	size_t nul_at = strlen("From: a@example.org\n"
	                       "To: me@example.org\n"
	                       "Subject: Controls\n"
	                       "Message-ID: <c@example.org>\n"
	                       "\n"
	                       "tab\there\n"
	                       "nul: ");
	copy = malloc(sizeof msg);
	CHECK(copy != NULL);
	memcpy(copy, msg, sizeof msg);
	copy[nul_at] = '\0';
	copy[sizeof msg - 3] = 0x7f;
	load_fixture(dir, dirfd, "m0", copy, sizeof msg - 1, &raw);
	free(copy);

	CHECK(clif_compose_reply(&c, &raw, "me@example.org", false,
	                         WHEN, "> ") == 0);
	CHECK(strcmp(c.body,
	             "> tab\there\n"
	             "> nul: ?END\n"
	             "> cr-end\n"
	             "> del: ?\n") == 0);
	clif_compose_free(&c);

	clif_raw_free(&raw);
	close(dirfd);
}

static void test_quote_truncates(void)
{
	char dir[] = "/tmp/tam-clif-compose-XXXXXX";
	struct clif_compose c = { 0 };
	struct clif_raw raw = { 0 };
	char *big;
	size_t hlen, total;
	int dirfd;
	static const char head[] =
		"From: a@example.org\n"
		"To: me@example.org\n"
		"Subject: Big\n"
		"Message-ID: <big@example.org>\n"
		"\n";

	CHECK(mkdtemp(dir) != NULL);
	dirfd = open(dir, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	CHECK(dirfd >= 0);
	/* A body far past the quote cap. */
	total = CLIF_COMPOSE_QUOTE_MAX + 4096;
	big = malloc(sizeof head - 1 + total + 1);
	CHECK(big != NULL);
	memcpy(big, head, sizeof head - 1);
	memset(big + sizeof head - 1, 'x', total);
	big[sizeof head - 1 + total] = '\n';
	hlen = sizeof head - 1 + total + 1;
	load_fixture(dir, dirfd, "m0", big, hlen, &raw);
	free(big);

	CHECK(clif_compose_reply(&c, &raw, "me@example.org", false,
	                         WHEN, "> ") == 0);
	CHECK(strlen(c.body) <= CLIF_COMPOSE_QUOTE_MAX + 1);
	CHECK(strstr(c.body, "[... quoted body truncated ...]") != NULL);
	clif_compose_free(&c);

	clif_raw_free(&raw);
	close(dirfd);
}

static void test_references_overflow(void)
{
	char dir[] = "/tmp/tam-clif-compose-XXXXXX";
	struct clif_compose c = { 0 };
	struct clif_raw raw = { 0 };
	char *msg;
	size_t len = 0, cap = 8192;
	int dirfd;

	msg = malloc(cap);
	CHECK(msg != NULL);
	len += (size_t)snprintf(msg + len, cap - len,
	                        "From: a@example.org\n"
	                        "To: me@example.org\n"
	                        "Subject: Long thread\n"
	                        "Message-ID: <tip@example.org>\n"
	                        "References:");
	for (int i = 0; i < 300; i++)
		len += (size_t)snprintf(msg + len, cap - len,
		                        " <id%03d@example.org>", i);
	len += (size_t)snprintf(msg + len, cap - len, "\n\nB.\n");

	CHECK(mkdtemp(dir) != NULL);
	dirfd = open(dir, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	CHECK(dirfd >= 0);
	load_fixture(dir, dirfd, "m0", msg, len, &raw);
	free(msg);

	CHECK(clif_compose_reply(&c, &raw, "me@example.org", false,
	                         WHEN, "> ") == 0);
	CHECK(strlen(c.references) <= CLIF_REFS_MAX + 1);
	/* The root survives, and the chain ends at the tip. */
	CHECK(strncmp(c.references, "id000@example.org", 17) == 0);
	CHECK(strstr(c.references, "tip@example.org") != NULL);
	clif_compose_free(&c);

	clif_raw_free(&raw);
	close(dirfd);
}

static void test_expand(void)
{
	char *out = NULL;

	CHECK(clif_compose_expand("From {{From}} on {{Date}}: {{Subject}}\n"
	                          "{{Body}}",
	                          "me@example.org",
	                          "Fri, 01 Jan 2027 00:00:00 +0000",
	                          "Hi", "> quoted\n", &out) == 0);
	CHECK(strcmp(out,
	             "From me@example.org on "
	             "Fri, 01 Jan 2027 00:00:00 +0000: Hi\n"
	             "> quoted\n") == 0);
	free(out);
	out = NULL;

	/* Unknown placeholders and an unclosed {{ stay literal. */
	CHECK(clif_compose_expand("{{From}} {{Bogus}} {{unclosed",
	                          "f", "d", "s", "b", &out) == 0);
	CHECK(strcmp(out, "f {{Bogus}} {{unclosed") == 0);
	free(out);
	out = NULL;

	/* Empty template and NULL values. */
	CHECK(clif_compose_expand("", NULL, NULL, NULL, NULL, &out) ==
	      0);
	CHECK(strcmp(out, "") == 0);
	free(out);
	out = NULL;

	/* Over the cap is refused. */
	size_t n = CLIF_COMPOSE_EXPAND_MAX + 16;
	char *big = malloc(n + 1);
	CHECK(big != NULL);
	memset(big, 'y', n);
	big[n] = '\0';
	CHECK(clif_compose_expand(big, "", "", "", "", &out) < 0 &&
	      errno == E2BIG);
	free(big);

	CHECK(clif_compose_expand(NULL, "", "", "", "", &out) < 0);
}

static void parse_ok(struct clif_config *cfg, const char *text)
{
	char err[256];

	CHECK(clif_config_init(cfg) == 0);
	CHECK(clif_config_parse(text, cfg, err, sizeof err) == 0);
}

static void parse_fails(const char *text)
{
	struct clif_config cfg;
	char err[256];

	CHECK(clif_config_init(&cfg) == 0);
	CHECK(clif_config_parse(text, &cfg, err, sizeof err) < 0);
	clif_config_free(&cfg);
}

static void test_config_defaults(void)
{
	struct clif_config cfg;

	CHECK(clif_config_init(&cfg) == 0);
	CHECK(strcmp(cfg.compose.quote_prefix, "> ") == 0);
	CHECK(cfg.compose.editor == NULL);
	CHECK(cfg.compose.signature_file == NULL);
	CHECK(cfg.compose.templates_dir == NULL);
	clif_config_free(&cfg);
}

static void test_config_keys(void)
{
	struct clif_config cfg;

	parse_ok(&cfg,
	         "[compose]\n"
	         "editor = vim\n"
	         "quote_prefix = >>\n"
	         "signature_file = ~/.signature\n"
	         "templates_dir = ~/templates\n");
	CHECK(strcmp(cfg.compose.editor, "vim") == 0);
	CHECK(strcmp(cfg.compose.quote_prefix, ">>") == 0);
	CHECK(strcmp(cfg.compose.signature_file, "~/.signature") == 0);
	CHECK(strcmp(cfg.compose.templates_dir, "~/templates") == 0);
	clif_config_free(&cfg);
}

static void test_config_errors(void)
{
	/* Unknown keys and sections stay errors. */
	parse_fails("[compose]\nsmoke = yes\n");
	parse_fails("[compose]\neditor = vim\neditor = nano\n");
	parse_fails("[compose]\neditor = \n");
	parse_fails("[compose]\neditor = vi\x01m\n");
	parse_fails("[unknown]\neditor = vim\n");
	/* The INI layer trims surrounding whitespace. */
	{
		struct clif_config trimmed;

		parse_ok(&trimmed, "[compose]\nquote_prefix = | \n");
		CHECK(strcmp(trimmed.compose.quote_prefix, "|") == 0);
		clif_config_free(&trimmed);
	}
	/* Over-long values are refused. */
	{
		char text[1024];
		char *at = text;

		at += snprintf(at, (size_t)(text + sizeof text - at),
		               "[compose]\neditor = ");
		memset(at, 'v', 300);
		at[300] = '\0';
		parse_fails(text);
	}
	{
		char text[1024];
		char *at = text;

		at += snprintf(at, (size_t)(text + sizeof text - at),
		               "[compose]\nquote_prefix = ");
		memset(at, '>', 100);
		at[100] = '\0';
		parse_fails(text);
	}
}

/* Maildir-backed session: two messages, cursor on the first. */
static void maildir_session(char dir[64], struct clif_message messages[2],
                            struct clif_mailbox boxes[1],
                            struct clif_account accounts[1],
                            struct clif_snapshot *snap,
                            struct clif_config *cfg, struct clif_session *s)
{
	static const char msg0[] =
		"From: \"Doe, Jane\" <jane@example.org>\n"
		"To: me@example.org, Bob <bob@example.org>\n"
		"Subject: Hello\n"
		"Date: Fri, 01 Jan 2027 00:00:00 +0000\n"
		"Message-ID: <m0@example.org>\n"
		"References: <root@example.org> <parent@example.org>\n"
		"\n"
		"Hi there.\n"
		"Second line.\n";
	static const char msg1[] =
		"From: b@example.org\n"
		"Subject: Second\n"
		"\n"
		"body-b\n";
	char path[512];
	/* Filenames are literals: they must outlive this helper, which
	 * a stack buffer would not. */
	static const char name0[] = "1000.M1P1.host:2,S";
	static const char name1[] = "1001.M2P1.host:2,";
	int fd;

	CHECK(mkdtemp(dir) != NULL);
	snprintf(path, sizeof path, "%s/cur", dir);
	CHECK(mkdir(path, 0700) == 0);
	snprintf(path, sizeof path, "%s/new", dir);
	CHECK(mkdir(path, 0700) == 0);
	snprintf(path, sizeof path, "%s/tmp", dir);
	CHECK(mkdir(path, 0700) == 0);
	snprintf(path, sizeof path, "%s/cur/%s", dir, name0);
	fd = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC,
	          0600);
	CHECK(fd >= 0);
	CHECK(fd < 0 || write(fd, msg0, sizeof msg0 - 1) ==
	      (ssize_t)(sizeof msg0 - 1));
	if (fd >= 0)
		close(fd);
	snprintf(path, sizeof path, "%s/cur/%s", dir, name1);
	fd = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC,
	          0600);
	CHECK(fd >= 0);
	CHECK(fd < 0 || write(fd, msg1, sizeof msg1 - 1) ==
	      (ssize_t)(sizeof msg1 - 1));
	if (fd >= 0)
		close(fd);

	messages[0] = (struct clif_message){ name0, "First" };
	messages[1] = (struct clif_message){ name1, "Second" };
	boxes[0] = (struct clif_mailbox){ ".", "INBOX", messages, 2 };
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

static void test_session_compose(void)
{
	char dir[64] = "/tmp/tam-clif-compose-sess-XXXXXX";
	struct clif_message messages[2];
	struct clif_mailbox boxes[1];
	struct clif_account accounts[1];
	struct clif_snapshot snap = { 0 };
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t p;

	maildir_session(dir, messages, boxes, accounts, &snap, &cfg,
	                &s);
	tam_key_init(&p);

	/* c starts a blank draft addressed from the account. */
	CHECK(press(&s, &p, "c") == CLIF_KEY_COMPOSE);
	CHECK(s.compose_open);
	CHECK(s.compose.kind == CLIF_COMPOSE_NEW);
	CHECK(strcmp(s.compose.from, "me@example.org") == 0);
	CHECK(strcmp(s.compose.to, "") == 0);

	/* Quitting with an open draft is refused; q refuses too. */
	CHECK(press_name(&s, "Ctrl+Q") == CLIF_KEY_NONE);
	CHECK(s.running);
	CHECK(press(&s, &p, "q") == CLIF_KEY_NONE);
	CHECK(s.running && s.compose_open);

	/* Ctrl+D discards the draft, and quitting works again. */
	CHECK(press_name(&s, "Ctrl+D") == CLIF_KEY_CLOSE);
	CHECK(!s.compose_open);
	CHECK(press_name(&s, "Ctrl+Q") == CLIF_KEY_QUIT);
	CHECK(!s.running);

	/* r answers the cursor message from the Maildir source. */
	s.running = true;
	CHECK(press(&s, &p, "r") == CLIF_KEY_COMPOSE);
	CHECK(s.compose.kind == CLIF_COMPOSE_REPLY);
	CHECK(strcmp(s.compose.to,
	             "\"Doe, Jane\" <jane@example.org>") == 0);
	CHECK(strcmp(s.compose.subject, "Re: Hello") == 0);
	CHECK(strcmp(s.compose.in_reply_to, "m0@example.org") == 0);
	CHECK(strcmp(s.compose.body,
	             "> Hi there.\n> Second line.\n") == 0);
	CHECK(press_name(&s, "Ctrl+D") == CLIF_KEY_CLOSE);

	/* R keeps every recipient except self; f forwards. */
	CHECK(press(&s, &p, "R") == CLIF_KEY_COMPOSE);
	CHECK(s.compose.kind == CLIF_COMPOSE_REPLY_ALL);
	CHECK(strcmp(s.compose.to,
	             "\"Doe, Jane\" <jane@example.org>, "
	             "Bob <bob@example.org>") == 0);
	CHECK(press_name(&s, "Ctrl+D") == CLIF_KEY_CLOSE);
	CHECK(press(&s, &p, "f") == CLIF_KEY_COMPOSE);
	CHECK(s.compose.kind == CLIF_COMPOSE_FORWARD);
	CHECK(strcmp(s.compose.subject, "Re: Hello") != 0);
	CHECK(strcmp(s.compose.subject, "Fwd: Hello") == 0);
	CHECK(press_name(&s, "Ctrl+D") == CLIF_KEY_CLOSE);

	clif_session_free(&s);
	clif_config_free(&cfg);
}

static void test_session_view_reply(void)
{
	char dir[64] = "/tmp/tam-clif-compose-view-XXXXXX";
	struct clif_message messages[2];
	struct clif_mailbox boxes[1];
	struct clif_account accounts[1];
	struct clif_snapshot snap = { 0 };
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t p;

	maildir_session(dir, messages, boxes, accounts, &snap, &cfg,
	                &s);
	tam_key_init(&p);

	/* Enter opens the pager; r answers the open message. */
	CHECK(press(&s, &p, "\r") == CLIF_KEY_OPEN);
	CHECK(s.view.open);
	CHECK(press(&s, &p, "r") == CLIF_KEY_COMPOSE);
	CHECK(s.compose_open);
	CHECK(strcmp(s.compose.in_reply_to, "m0@example.org") == 0);
	CHECK(press_name(&s, "Ctrl+D") == CLIF_KEY_CLOSE);

	/* c with the viewer open is refused with the viewer kept. */
	CHECK(press(&s, &p, "c") == CLIF_KEY_NONE);
	CHECK(s.view.open && !s.compose_open);

	clif_session_free(&s);
	clif_config_free(&cfg);
}

static void test_session_attachments(void)
{
	char dir[64] = "/tmp/tam-clif-compose-attach-XXXXXX";
	char file[512];
	char canonical[CLIF_ATTACH_PATH_MAX + 1];
	char *real = NULL;
	struct clif_message messages[2];
	struct clif_mailbox boxes[1];
	struct clif_account accounts[1];
	struct clif_snapshot snap = { 0 };
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t p;
	int fd;

	maildir_session(dir, messages, boxes, accounts, &snap, &cfg,
	                &s);
	snprintf(file, sizeof file, "%s/notes.txt", dir);
	fd = open(file, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
	CHECK(fd >= 0);
	if (fd >= 0) {
		CHECK(write(fd, "hello", 5) == 5);
		close(fd);
	}
	real = realpath(file, NULL);
	CHECK(real != NULL);
	if (real)
		snprintf(canonical, sizeof canonical, "%s", real);
	tam_key_init(&p);

	/* With no draft, a and d keep their archive/delete meanings. */
	CHECK(press(&s, &p, "a") == CLIF_KEY_NONE);
	CHECK(!s.search.typing);
	CHECK(press(&s, &p, "d") == CLIF_KEY_NONE);
	CHECK(!s.search.typing);

	/* With a draft open, a prompts for a path; Enter attaches it. */
	CHECK(press(&s, &p, "c") == CLIF_KEY_COMPOSE);
	CHECK(press(&s, &p, "a") == CLIF_KEY_TEXT);
	CHECK(s.search.typing && s.search.attach);
	CHECK(press(&s, &p, file) == CLIF_KEY_TEXT);
	CHECK(press(&s, &p, "\r") == CLIF_KEY_TEXT);
	CHECK(!s.search.typing && !s.search.attach);
	CHECK(s.compose.attach_count == 1);
	CHECK(real && strcmp(s.compose.attachments[0], canonical) == 0);
	free(real);

	/* d removes the newest attachment and names it. */
	CHECK(press(&s, &p, "d") == CLIF_KEY_COMPOSE);
	CHECK(s.compose.attach_count == 0);
	CHECK(strstr(s.search.note, "detached notes.txt") != NULL);

	/* The pager exposes the same bindings while the draft is open. */
	CHECK(press(&s, &p, "a") == CLIF_KEY_TEXT);
	CHECK(press(&s, &p, file) == CLIF_KEY_TEXT);
	CHECK(press(&s, &p, "\r") == CLIF_KEY_TEXT);
	CHECK(s.compose.attach_count == 1);
	CHECK(press(&s, &p, "\r") == CLIF_KEY_OPEN);
	CHECK(s.view.open);
	CHECK(press(&s, &p, "a") == CLIF_KEY_TEXT);
	CHECK(press(&s, &p, file) == CLIF_KEY_TEXT);
	CHECK(press(&s, &p, "\r") == CLIF_KEY_TEXT);
	CHECK(s.compose.attach_count == 2);
	CHECK(press(&s, &p, "d") == CLIF_KEY_COMPOSE);
	CHECK(s.compose.attach_count == 1);

	CHECK(press_name(&s, "Ctrl+D") == CLIF_KEY_CLOSE);
	CHECK(!s.compose_open);
	clif_session_free(&s);
	clif_config_free(&cfg);
}

static void test_session_no_source(void)
{
	struct clif_message messages[1] = {
		{ "m0", "M0" }
	};
	struct clif_mailbox boxes[1] = {
		{ ".", "INBOX", messages, 1 }
	};
	struct clif_account accounts[1] = {
		{ "a", "A", boxes, 1, NULL }
	};
	struct clif_snapshot snap = { accounts, 1 };
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t p;

	CHECK(clif_config_init(&cfg) == 0);
	clif_session_init(&s, &cfg, "xterm", NULL);
	s.snapshot = &snap;
	CHECK(clif_state_reconcile(&s.state, &snap) == 0);
	s.state.focus = CLIF_PANE_MESSAGES;
	tam_key_init(&p);

	/* Without a maildir there is no source to answer. */
	CHECK(press(&s, &p, "r") == CLIF_KEY_NONE);
	CHECK(!s.compose_open);
	/* A blank draft still opens: it needs no source. */
	CHECK(press(&s, &p, "c") == CLIF_KEY_COMPOSE);
	CHECK(s.compose_open);
	CHECK(strcmp(s.compose.from, "a") == 0);

	clif_session_free(&s);
	clif_config_free(&cfg);
}

int main(void)
{
	test_date();
	test_header_ok();
	test_new();
	test_attachments();
	test_reply();
	test_reply_all_self();
	test_reply_to_header();
	test_subject_prefixes();
	test_forward_plain();
	test_quote_multipart();
	test_quote_controls();
	test_quote_truncates();
	test_references_overflow();
	test_expand();
	test_config_defaults();
	test_config_keys();
	test_config_errors();
	test_session_compose();
	test_session_view_reply();
	test_session_attachments();
	test_session_no_source();
	if (failures)
		fprintf(stderr, "test_compose: %d failures\n", failures);
	return failures != 0;
}
