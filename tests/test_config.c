/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Unit tests for tam-clif.ini parsing and defaults.
 */
#include "config.h"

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

static void test_defaults(void)
{
	struct clif_config cfg;
	CHECK(clif_config_init(&cfg) == 0);
	CHECK(cfg.ui.help_bar == true);
	CHECK(cfg.ui.sidebar_width == 24);
	CHECK(cfg.ui.date_format != NULL);
	CHECK(strcmp(cfg.ui.date_format, "%Y-%m-%d %H:%M") == 0);
	CHECK(cfg.ui.ascii == CLIF_ASCII_AUTO);
	CHECK(cfg.messages.threads == true);
	CHECK(cfg.messages.threads_collapsed == false);
	CHECK(cfg.view.headers != NULL);
	CHECK(strcmp(cfg.view.headers, "From To Cc Date Subject") == 0);
	CHECK(cfg.view.wrap == 80);
	CHECK(cfg.filters.count == 0);
	CHECK(cfg.filters.timeout_ms == 5000);
	CHECK(cfg.filters.max_output == 4u * 1024u * 1024u);
	CHECK(cfg.compose.editor == NULL);
	CHECK(cfg.compose.quote_prefix != NULL);
	CHECK(strcmp(cfg.compose.quote_prefix, "> ") == 0);
	CHECK(cfg.compose.signature_file == NULL);
	CHECK(cfg.compose.templates_dir == NULL);
	clif_config_free(&cfg);
}

static void test_no_file(void)
{
	struct clif_config cfg;
	char err[256] = "";
	bool found = true;
	CHECK(clif_config_init(&cfg) == 0);
	CHECK(clif_config_load("/no/such/tam-clif.ini", &cfg, &found, err,
	                       sizeof err) == 0);
	CHECK(found == false);
	CHECK(err[0] == '\0');
	CHECK(cfg.ui.help_bar == true);
	CHECK(cfg.ui.sidebar_width == 24);
	CHECK(strcmp(cfg.ui.date_format, "%Y-%m-%d %H:%M") == 0);
	CHECK(cfg.ui.ascii == CLIF_ASCII_AUTO);
	clif_config_free(&cfg);
}

static void test_good(void)
{
	const char *text =
		"# comment\n"
		"[ui]\n"
		"help_bar = no\n"
		"sidebar_width = 32\n"
		"date_format = %H:%M\n"
		"ascii = yes\n"
		"[messages]\n"
		"threads = no\n"
		"threads_collapsed = yes\n"
		"[view]\n"
		"headers = From Subject\n"
		"wrap = 72\n"
		"[filters]\n"
		"timeout = 200ms\n"
		"max_output = 64K\n"
		"text/html = cat\n"
		"text/x-diff = colordiff\n"
		"[compose]\n"
		"editor = vim\n"
		"quote_prefix = >>\n"
		"signature_file = ~/.signature\n"
		"templates_dir = ~/templates\n";
	struct clif_config cfg;
	char err[256] = "";
	CHECK(clif_config_init(&cfg) == 0);
	CHECK(clif_config_parse(text, &cfg, err, sizeof err) == 0);
	CHECK(err[0] == '\0');
	CHECK(cfg.ui.help_bar == false);
	CHECK(cfg.ui.sidebar_width == 32);
	CHECK(strcmp(cfg.ui.date_format, "%H:%M") == 0);
	CHECK(cfg.ui.ascii == CLIF_ASCII_YES);
	CHECK(cfg.messages.threads == false);
	CHECK(cfg.messages.threads_collapsed == true);
	CHECK(strcmp(cfg.view.headers, "From Subject") == 0);
	CHECK(cfg.view.wrap == 72);
	CHECK(cfg.filters.timeout_ms == 200);
	CHECK(cfg.filters.max_output == 64u * 1024u);
	CHECK(cfg.filters.count == 2);
	CHECK(strcmp(cfg.filters.entries[0].mime, "text/html") == 0);
	CHECK(strcmp(cfg.filters.entries[0].command, "cat") == 0);
	CHECK(strcmp(cfg.filters.entries[1].mime, "text/x-diff") == 0);
	CHECK(strcmp(cfg.filters.entries[1].command, "colordiff") == 0);
	CHECK(strcmp(cfg.compose.editor, "vim") == 0);
	CHECK(strcmp(cfg.compose.quote_prefix, ">>") == 0);
	CHECK(strcmp(cfg.compose.signature_file, "~/.signature") == 0);
	CHECK(strcmp(cfg.compose.templates_dir, "~/templates") == 0);
	clif_config_free(&cfg);
}

static void test_partial_keeps_defaults(void)
{
	const char *text = "[ui]\nsidebar_width = 40\n";
	struct clif_config cfg;
	char err[256] = "";
	CHECK(clif_config_init(&cfg) == 0);
	CHECK(clif_config_parse(text, &cfg, err, sizeof err) == 0);
	CHECK(cfg.ui.help_bar == true);
	CHECK(cfg.ui.sidebar_width == 40);
	CHECK(strcmp(cfg.ui.date_format, "%Y-%m-%d %H:%M") == 0);
	CHECK(cfg.ui.ascii == CLIF_ASCII_AUTO);
	CHECK(strcmp(cfg.view.headers, "From To Cc Date Subject") == 0);
	CHECK(cfg.view.wrap == 80);
	clif_config_free(&cfg);
}

static void test_empty_file(void)
{
	struct clif_config cfg;
	char err[256] = "";
	CHECK(clif_config_init(&cfg) == 0);
	CHECK(clif_config_parse("", &cfg, err, sizeof err) == 0);
	CHECK(cfg.ui.help_bar == true);
	CHECK(cfg.ui.sidebar_width == 24);
	clif_config_free(&cfg);
}

static void refused(const char *text, const char *want)
{
	struct clif_config cfg;
	char err[256] = "";
	CHECK(clif_config_init(&cfg) == 0);
	int rc = clif_config_parse(text, &cfg, err, sizeof err);
	if (rc == 0 || !strstr(err, want)) {
		fprintf(stderr, "refused(\"%s\"): rc=%d err=\"%s\" want \"%s\"\n",
		        text, rc, err, want);
		failures++;
	}
	if (strstr(err, "LEAKME")) {
		fprintf(stderr, "error leaked value: %s\n", err);
		failures++;
	}
	clif_config_free(&cfg);
}

static void test_refusals(void)
{
	refused("key = 1\n", "outside any [section]");
	refused("[nope]\nkey = 1\n", "unknown section [nope]");
	refused("[ui]\ncolour = blue\n", "unknown key 'colour'");
	refused("[ui]\nhelp_bar = yes\nhelp_bar = no\n", "given twice");
	refused("[ui]\nsidebar_width = 24\nsidebar_width = 25\n", "given twice");
	refused("[ui]\ndate_format = %H:%M\ndate_format = %H:%M:%S\n", "given twice");
	refused("[ui]\nascii = auto\nascii = no\n", "given twice");
	refused("[ui]\nhelp_bar = maybe\n", "must be yes or no");
	refused("[ui]\nsidebar_width = 0\n", "must be a number");
	refused("[ui]\nsidebar_width = -1\n", "must be a number");
	refused("[ui]\nsidebar_width = wide\n", "must be a number");
	refused("[ui]\nsidebar_width = 513\n", "must be a number");
	refused("[ui]\nascii = sometimes\n", "must be auto, yes or no");
	refused("[ui]\ndate_format =\n", "has no value");
	refused("[ui]\nthis line has no equals\n", "line 2: not a");
	refused("[ui]\nhelp_bar = LEAKME\x01\n", "control character");
	refused("[view]\nunknown = 1\n", "unknown key 'unknown'");
	refused("[view]\nheaders = From\nheaders = To\n", "given twice");
	refused("[view]\nwrap = 80\nwrap = 72\n", "given twice");
	refused("[view]\nwrap = 0\n", "must be a number");
	refused("[view]\nwrap = 513\n", "must be a number");
	refused("[view]\nheaders =\n", "has no value");
	refused("[view]\nheaders = LEAKME\x01\n", "control character");
	refused("[filters]\ntext/html = w3m | less\n", "shell metacharacter");
	refused("[filters]\ntext/html = w3m $(id)\n", "shell metacharacter");
	refused("[filters]\ntext/html = cat\ntext/html = w3m\n", "given twice");
	refused("[filters]\ntimeout = 5s\ntimeout = 1s\n", "given twice");
	refused("[filters]\nmax_output = 1K\nmax_output = 2K\n", "given twice");
	refused("[filters]\ntimeout = soon\n", "must be a duration");
	refused("[filters]\nmax_output = 0\n", "must be a positive size");
	refused("[filters]\nnot-a-mime = cat\n", "MIME type/subtype");
	refused("[filters]\ntext/html =\n", "has no value");
	refused("[messages]\nsort = date\n", "unknown key 'sort'");
	refused("[messages]\nthreads = yes\nthreads = no\n", "given twice");
	refused("[messages]\nthreads_collapsed = no\nthreads_collapsed = yes\n",
	        "given twice");
	refused("[messages]\nthreads = maybe\n", "must be yes or no");
	refused("[messages]\nthreads_collapsed = 2\n", "must be yes or no");
	refused("[compose]\nsmoke = yes\n", "unknown key 'smoke'");
	refused("[compose]\neditor = vim\neditor = nano\n", "given twice");
	refused("[compose]\nquote_prefix = >\nquote_prefix = |\n",
	        "given twice");
	refused("[compose]\nsignature_file = a\nsignature_file = b\n",
	        "given twice");
	refused("[compose]\ntemplates_dir = a\ntemplates_dir = b\n",
	        "given twice");
	refused("[compose]\neditor =\n", "has no value");
	refused("[compose]\neditor = LEAKME\x01\n", "control character");
}

static void test_load_reports_file_and_line(void)
{
	char dir[] = "/tmp/tam-clif-test-XXXXXX";
	CHECK(mkdtemp(dir) != NULL);
	char path[256];
	snprintf(path, sizeof path, "%s/tam-clif.ini", dir);
	FILE *f = fopen(path, "w");
	CHECK(f != NULL);
	fputs("[ui]\nunknown_key = yes\n", f);
	fclose(f);

	struct clif_config cfg;
	char err[300] = "";
	bool found = false;
	CHECK(clif_config_init(&cfg) == 0);
	CHECK(clif_config_load(path, &cfg, &found, err, sizeof err) < 0);
	CHECK(found == false);
	CHECK(strstr(err, path) != NULL);
	CHECK(strstr(err, "line 2") != NULL);
	CHECK(strstr(err, "unknown key 'unknown_key'") != NULL);
	clif_config_free(&cfg);
	unlink(path);
	rmdir(dir);
}

static void test_load_good_file(void)
{
	char dir[] = "/tmp/tam-clif-test-XXXXXX";
	CHECK(mkdtemp(dir) != NULL);
	char path[256];
	snprintf(path, sizeof path, "%s/tam-clif.ini", dir);
	FILE *f = fopen(path, "w");
	CHECK(f != NULL);
	fputs("[ui]\nhelp_bar = no\nsidebar_width = 30\n", f);
	fclose(f);

	struct clif_config cfg;
	char err[300] = "";
	bool found = false;
	CHECK(clif_config_init(&cfg) == 0);
	CHECK(clif_config_load(path, &cfg, &found, err, sizeof err) == 0);
	CHECK(found == true);
	CHECK(cfg.ui.help_bar == false);
	CHECK(cfg.ui.sidebar_width == 30);
	CHECK(strcmp(cfg.ui.date_format, "%Y-%m-%d %H:%M") == 0);
	clif_config_free(&cfg);
	unlink(path);
	rmdir(dir);
}

static void test_load_default_uses_xdg(void)
{
	char dir[] = "/tmp/tam-clif-xdg-XXXXXX";
	CHECK(mkdtemp(dir) != NULL);
	char cfgdir[300];
	snprintf(cfgdir, sizeof cfgdir, "%s/tamlinux/tam-clif", dir);
	CHECK(mkdir(cfgdir, 0700) == 0 || 1); /* may need parents */
	/* create parents */
	char p1[300], p2[300];
	snprintf(p1, sizeof p1, "%s/tamlinux", dir);
	snprintf(p2, sizeof p2, "%s/tamlinux/tam-clif", dir);
	mkdir(p1, 0700);
	mkdir(p2, 0700);
	char path[400];
	snprintf(path, sizeof path, "%s/tam-clif.ini", p2);
	FILE *f = fopen(path, "w");
	CHECK(f != NULL);
	fputs("[ui]\nascii = no\n", f);
	fclose(f);

	const char *old = getenv("XDG_CONFIG_HOME");
	setenv("XDG_CONFIG_HOME", dir, 1);

	struct clif_config cfg;
	char err[300] = "";
	bool found = false;
	char *path_out = NULL;
	CHECK(clif_config_init(&cfg) == 0);
	CHECK(clif_config_load_default(&cfg, &found, &path_out, err, sizeof err) == 0);
	CHECK(found == true);
	CHECK(path_out != NULL);
	CHECK(strstr(path_out, "tamlinux/tam-clif/tam-clif.ini") != NULL);
	CHECK(cfg.ui.ascii == CLIF_ASCII_NO);
	free(path_out);
	clif_config_free(&cfg);

	if (old)
		setenv("XDG_CONFIG_HOME", old, 1);
	else
		unsetenv("XDG_CONFIG_HOME");

	unlink(path);
	rmdir(p2);
	rmdir(p1);
	rmdir(dir);
}

static void test_load_default_missing(void)
{
	char dir[] = "/tmp/tam-clif-xdg-XXXXXX";
	CHECK(mkdtemp(dir) != NULL);
	const char *old = getenv("XDG_CONFIG_HOME");
	setenv("XDG_CONFIG_HOME", dir, 1);

	struct clif_config cfg;
	char err[300] = "";
	bool found = true;
	char *path_out = NULL;
	CHECK(clif_config_init(&cfg) == 0);
	CHECK(clif_config_load_default(&cfg, &found, &path_out, err, sizeof err) == 0);
	CHECK(found == false);
	CHECK(path_out != NULL);
	CHECK(cfg.ui.help_bar == true);
	free(path_out);
	clif_config_free(&cfg);

	if (old)
		setenv("XDG_CONFIG_HOME", old, 1);
	else
		unsetenv("XDG_CONFIG_HOME");
	rmdir(dir);
}

static void test_ascii_name(void)
{
	CHECK(strcmp(clif_ascii_name(CLIF_ASCII_AUTO), "auto") == 0);
	CHECK(strcmp(clif_ascii_name(CLIF_ASCII_YES), "yes") == 0);
	CHECK(strcmp(clif_ascii_name(CLIF_ASCII_NO), "no") == 0);
}

int main(void)
{
	test_defaults();
	test_no_file();
	test_good();
	test_partial_keeps_defaults();
	test_empty_file();
	test_refusals();
	test_load_reports_file_and_line();
	test_load_good_file();
	test_load_default_uses_xdg();
	test_load_default_missing();
	test_ascii_name();
	if (failures) {
		fprintf(stderr, "%d failure(s)\n", failures);
		return 1;
	}
	printf("ok\n");
	return 0;
}
