/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Unit tests for the 0.3.1 embedded MIME pager.
 */
#include "view.h"

#include "config.h"
#include "maildir.h"

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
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

static char rootdir[] = "/tmp/tam-clif-view-XXXXXX";
static int rootfd = -1;
static int boxfd = -1;

static void put_msg(const char *subdir, const char *name, const char *text)
{
	char path[512];
	int fd;

	snprintf(path, sizeof path, "%s/%s", subdir, name);
	fd = openat(boxfd, path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
	CHECK(fd >= 0);
	if (fd >= 0) {
		CHECK(write(fd, text, strlen(text)) == (ssize_t)strlen(text));
		close(fd);
	}
}

static void setup(void)
{
	CHECK(mkdtemp(rootdir) != NULL);
	rootfd = open(rootdir, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	CHECK(rootfd >= 0);
	CHECK(mkdirat(rootfd, "cur", 0700) == 0);
	CHECK(mkdirat(rootfd, "new", 0700) == 0);
	CHECK(mkdirat(rootfd, "tmp", 0700) == 0);
	boxfd = openat(rootfd, ".", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	CHECK(boxfd >= 0);
}

static void teardown(void)
{
	if (boxfd >= 0)
		close(boxfd);
	if (rootfd >= 0)
		close(rootfd);
	/* Best-effort cleanup of the fixture tree. */
	char cmd[640];
	snprintf(cmd, sizeof cmd, "rm -rf '%s'", rootdir);
	if (system(cmd) != 0)
		fprintf(stderr, "could not run: %s\n", cmd);
}

static int line_has(const struct clif_view *v, const char *needle)
{
	for (size_t i = 0; i < v->line_count; i++) {
		if (strstr(v->lines[i], needle))
			return 1;
	}
	return 0;
}

static void test_plain_and_scroll(void)
{
	static const char msg[] =
		"From: Alice <a@example.org>\n"
		"To: you@example.org\n"
		"Subject: Hello pager\n"
		"Date: Sun, 30 Nov 2025 12:00:00 +0000\n"
		"\n"
		"Line one\n"
		"Line two\n"
		"Line three\n"
		"Line four\n"
		"Line five\n";
	struct clif_config cfg;
	struct clif_view v;

	CHECK(clif_config_init(&cfg) == 0);
	cfg.view.wrap = 40;
	put_msg("cur", "1.plain:2,S", msg);
	clif_view_init(&v);
	CHECK(clif_view_open(&v, boxfd, "1.plain:2,S", &cfg, 40) == 0);
	CHECK(v.open);
	CHECK(strcmp(v.title, "Hello pager") == 0);
	CHECK(line_has(&v, "From:"));
	CHECK(line_has(&v, "Alice"));
	CHECK(line_has(&v, "Subject: Hello pager"));
	CHECK(line_has(&v, "Line one"));
	CHECK(line_has(&v, "Line five"));
	CHECK(v.offset == 0);
	CHECK(clif_view_scroll(&v, 2, 3) == 1);
	CHECK(v.offset == 2);
	CHECK(clif_view_scroll(&v, LONG_MIN, 3) == 1);
	CHECK(v.offset == 0);
	CHECK(clif_view_scroll(&v, LONG_MAX, 3) == 1);
	CHECK(v.offset > 0);
	clif_view_close(&v);
	clif_config_free(&cfg);
}

static void test_alternative_prefers_plain(void)
{
	static const char msg[] =
		"MIME-Version: 1.0\n"
		"From: b@example.org\n"
		"Subject: Alt\n"
		"Content-Type: multipart/alternative; boundary=\"b1\"\n"
		"\n"
		"--b1\n"
		"Content-Type: text/plain\n"
		"\n"
		"plain choice\n"
		"--b1\n"
		"Content-Type: text/html\n"
		"\n"
		"<p>html choice</p>\n"
		"--b1--\n";
	struct clif_config cfg;
	struct clif_view v;
	const struct clif_mime_part *part;

	CHECK(clif_config_init(&cfg) == 0);
	put_msg("cur", "2.alt:2,", msg);
	clif_view_init(&v);
	CHECK(clif_view_open(&v, boxfd, "2.alt:2,", &cfg, 60) == 0);
	part = clif_view_current_part(&v);
	CHECK(part != NULL);
	CHECK(strcmp(part->type, "text") == 0);
	CHECK(strcmp(part->subtype, "plain") == 0);
	CHECK(line_has(&v, "plain choice"));
	CHECK(!line_has(&v, "html choice"));

	CHECK(clif_view_cycle_part(&v, 1, &cfg, 60) == 1);
	part = clif_view_current_part(&v);
	CHECK(part != NULL);
	CHECK(strcmp(part->subtype, "html") == 0);
	CHECK(line_has(&v, "text/html"));
	CHECK(!line_has(&v, "plain choice"));

	CHECK(clif_view_cycle_part(&v, -1, &cfg, 60) == 1);
	CHECK(line_has(&v, "plain choice"));
	clif_view_close(&v);
	clif_config_free(&cfg);
}

static void test_raw_headers_toggle(void)
{
	static const char msg[] =
		"From: c@example.org\n"
		"X-Custom: secret-marker\n"
		"Subject: Toggle\n"
		"\n"
		"body only\n";
	struct clif_config cfg;
	struct clif_view v;

	CHECK(clif_config_init(&cfg) == 0);
	put_msg("new", "3.toggle", msg);
	clif_view_init(&v);
	CHECK(clif_view_open(&v, boxfd, "3.toggle", &cfg, 60) == 0);
	CHECK(!line_has(&v, "X-Custom"));
	CHECK(line_has(&v, "Subject: Toggle"));
	CHECK(clif_view_toggle_headers(&v, &cfg, 60) == 1);
	CHECK(v.show_raw_headers);
	CHECK(line_has(&v, "X-Custom: secret-marker"));
	CHECK(line_has(&v, "body only"));
	CHECK(clif_view_toggle_headers(&v, &cfg, 60) == 1);
	CHECK(!v.show_raw_headers);
	CHECK(!line_has(&v, "X-Custom"));
	clif_view_close(&v);
	clif_config_free(&cfg);
}

static void test_wrap(void)
{
	static const char msg[] =
		"From: d@example.org\n"
		"Subject: Wrap\n"
		"\n"
		"ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789\n";
	struct clif_config cfg;
	struct clif_view v;
	size_t long_lines = 0;

	CHECK(clif_config_init(&cfg) == 0);
	cfg.view.wrap = 10;
	put_msg("cur", "4.wrap:2,S", msg);
	clif_view_init(&v);
	CHECK(clif_view_open(&v, boxfd, "4.wrap:2,S", &cfg, 10) == 0);
	for (size_t i = 0; i < v.line_count; i++) {
		size_t n = strlen(v.lines[i]);
		if (n > 10)
			long_lines++;
	}
	CHECK(long_lines == 0);
	CHECK(v.line_count > 4);
	clif_view_close(&v);
	clif_config_free(&cfg);
}

int main(void)
{
	setup();
	test_plain_and_scroll();
	test_alternative_prefers_plain();
	test_raw_headers_toggle();
	test_wrap();
	teardown();
	if (failures) {
		fprintf(stderr, "%d failure(s)\n", failures);
		return 1;
	}
	printf("ok\n");
	return 0;
}
