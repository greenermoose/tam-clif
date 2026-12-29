/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Unit tests for the 0.3.2 safe [filters] pipeline.
 */
#include "filter.h"
#include "view.h"

#include "config.h"
#include "maildir.h"

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>

static int failures;

#define CHECK(cond) do { \
	if (!(cond)) { \
		fprintf(stderr, "%s:%d: CHECK failed: %s\n", \
		        __FILE__, __LINE__, #cond); \
		failures++; \
	} \
} while (0)

static long long now_ms(void)
{
	struct timeval tv;

	gettimeofday(&tv, NULL);
	return (long long)tv.tv_sec * 1000ll + tv.tv_usec / 1000ll;
}

static void test_expand_percent1(void)
{
	char *argv[CLIF_FILTER_ARGV_MAX];
	char err[64] = "";
	char path_with_meta[] = "/tmp/has spaces and ; meta$(id)";
	int n;

	n = clif_filter_expand("w3m -T text/html -dump %1", path_with_meta,
	                       argv, CLIF_FILTER_ARGV_MAX, err, sizeof err);
	CHECK(n == 5);
	CHECK(strcmp(argv[0], "w3m") == 0);
	CHECK(strcmp(argv[1], "-T") == 0);
	CHECK(strcmp(argv[2], "text/html") == 0);
	CHECK(strcmp(argv[3], "-dump") == 0);
	CHECK(strcmp(argv[4], path_with_meta) == 0);
	for (int i = 0; i < n; i++)
		free(argv[i]);

	n = clif_filter_expand("cat", NULL, argv, CLIF_FILTER_ARGV_MAX,
	                       err, sizeof err);
	CHECK(n == 1);
	CHECK(strcmp(argv[0], "cat") == 0);
	free(argv[0]);

	n = clif_filter_expand("echo %1", NULL, argv, CLIF_FILTER_ARGV_MAX,
	                       err, sizeof err);
	CHECK(n < 0);
	CHECK(strstr(err, "%1") != NULL);
}

static void test_stdin_cat(void)
{
	struct clif_config cfg;
	struct clif_filter_entry entry;
	struct clif_filter_result res;
	const char *body = "<p>hello filter</p>\n";

	CHECK(clif_config_init(&cfg) == 0);
	entry.mime = (char *)"text/html";
	entry.command = (char *)"cat";
	CHECK(clif_filter_run(&cfg, &entry, body, strlen(body), &res) == 0);
	CHECK(res.outcome == CLIF_FILTER_OK);
	CHECK(res.stdout_buf != NULL);
	CHECK(strcmp(res.stdout_buf, body) == 0);
	clif_filter_result_free(&res);
	clif_config_free(&cfg);
}

static void test_percent1_cat(void)
{
	struct clif_config cfg;
	struct clif_filter_entry entry;
	struct clif_filter_result res;
	const char *body = "part bytes with spaces\n";

	CHECK(clif_config_init(&cfg) == 0);
	entry.mime = (char *)"text/html";
	entry.command = (char *)"cat %1";
	CHECK(clif_filter_run(&cfg, &entry, body, strlen(body), &res) == 0);
	CHECK(res.outcome == CLIF_FILTER_OK);
	CHECK(res.stdout_buf != NULL);
	CHECK(strcmp(res.stdout_buf, body) == 0);
	clif_filter_result_free(&res);
	clif_config_free(&cfg);
}

static void test_hang_killed(void)
{
	struct clif_config cfg;
	struct clif_filter_entry entry;
	struct clif_filter_result res;
	long long t0, t1;

	CHECK(clif_config_init(&cfg) == 0);
	cfg.filters.timeout_ms = 200;
	entry.mime = (char *)"text/html";
	entry.command = (char *)"sleep 30";
	t0 = now_ms();
	CHECK(clif_filter_run(&cfg, &entry, "x", 1, &res) == 0);
	t1 = now_ms();
	CHECK(res.outcome == CLIF_FILTER_TIMEOUT);
	CHECK(t1 - t0 < 5000);
	clif_filter_result_free(&res);
	clif_config_free(&cfg);
}

static void test_output_capped(void)
{
	struct clif_config cfg;
	struct clif_filter_entry entry;
	struct clif_filter_result res;

	CHECK(clif_config_init(&cfg) == 0);
	cfg.filters.timeout_ms = 2000;
	cfg.filters.max_output = 64;
	entry.mime = (char *)"text/html";
	entry.command = (char *)"yes";
	CHECK(clif_filter_run(&cfg, &entry, "", 0, &res) == 0);
	CHECK(res.outcome == CLIF_FILTER_TRUNCATED ||
	      res.outcome == CLIF_FILTER_TIMEOUT);
	if (res.outcome == CLIF_FILTER_TRUNCATED) {
		CHECK(res.stdout_len <= 64);
	}
	clif_filter_result_free(&res);
	clif_config_free(&cfg);
}

static void test_lookup(void)
{
	struct clif_config cfg;
	char err[256] = "";
	const struct clif_filter_entry *e;

	CHECK(clif_config_init(&cfg) == 0);
	CHECK(clif_config_parse("[filters]\ntext/html = cat\n", &cfg, err,
	                        sizeof err) == 0);
	e = clif_filter_lookup(&cfg, "text", "html");
	CHECK(e != NULL);
	CHECK(strcmp(e->command, "cat") == 0);
	CHECK(clif_filter_lookup(&cfg, "text", "plain") == NULL);
	clif_config_free(&cfg);
}

static char rootdir[] = "/tmp/tam-clif-filter-view-XXXXXX";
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

static int line_has(const struct clif_view *v, const char *needle)
{
	for (size_t i = 0; i < v->line_count; i++) {
		if (strstr(v->lines[i], needle))
			return 1;
	}
	return 0;
}

static void test_view_filtered_html(void)
{
	static const char msg[] =
		"MIME-Version: 1.0\n"
		"From: f@example.org\n"
		"Subject: Filtered\n"
		"Content-Type: text/html\n"
		"\n"
		"<b>filtered-body-marker</b>\n";
	struct clif_config cfg;
	struct clif_view v;
	char err[256] = "";

	CHECK(mkdtemp(rootdir) != NULL);
	rootfd = open(rootdir, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	CHECK(rootfd >= 0);
	CHECK(mkdirat(rootfd, "cur", 0700) == 0);
	CHECK(mkdirat(rootfd, "new", 0700) == 0);
	CHECK(mkdirat(rootfd, "tmp", 0700) == 0);
	boxfd = openat(rootfd, ".", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	CHECK(boxfd >= 0);

	CHECK(clif_config_init(&cfg) == 0);
	CHECK(clif_config_parse("[filters]\ntext/html = cat\n", &cfg, err,
	                        sizeof err) == 0);
	put_msg("cur", "1.html:2,S", msg);
	clif_view_init(&v);
	CHECK(clif_view_open(&v, boxfd, "1.html:2,S", &cfg, 60) == 0);
	CHECK(line_has(&v, "filtered-body-marker"));
	CHECK(!line_has(&v, "text/html"));
	CHECK(strstr(v.filter_status, "filtered") != NULL);
	clif_view_close(&v);
	clif_config_free(&cfg);

	close(boxfd);
	close(rootfd);
	{
		char cmd[640];
		snprintf(cmd, sizeof cmd, "rm -rf '%s'", rootdir);
		if (system(cmd) != 0)
			fprintf(stderr, "could not run: %s\n", cmd);
	}
}

int main(void)
{
	test_expand_percent1();
	test_stdin_cat();
	test_percent1_cat();
	test_hang_killed();
	test_output_capped();
	test_lookup();
	test_view_filtered_html();
	if (failures) {
		fprintf(stderr, "%d failure(s)\n", failures);
		return 1;
	}
	printf("ok\n");
	return 0;
}
