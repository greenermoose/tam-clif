/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Unit tests for the 0.3.3 attachment listing and safe extraction.
 */
#include "attach.h"
#include "config.h"
#include "view.h"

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

static void make_part(struct clif_mime_part *p, const char *type,
                      const char *subtype, const char *filename,
                      int attachment, void *data, size_t len, int encoded)
{
	memset(p, 0, sizeof *p);
	snprintf(p->type, sizeof p->type, "%s", type);
	snprintf(p->subtype, sizeof p->subtype, "%s", subtype);
	if (filename)
		snprintf(p->filename, sizeof p->filename, "%s", filename);
	p->disp_attachment = attachment ? true : false;
	if (encoded) {
		p->encoding = CLIF_MIME_ENC_BASE64;
		p->decoded = data;
		p->decoded_len = len;
	} else {
		p->encoding = CLIF_MIME_ENC_7BIT;
		p->raw = data;
		p->raw_len = len;
	}
}

static void test_sanitize_accept(void)
{
	char out[CLIF_ATTACH_SAFE_MAX];
	char reason[64];

	CHECK(clif_attach_sanitize("invoice.pdf", out, sizeof out,
	                           reason, sizeof reason) == 0);
	CHECK(strcmp(out, "invoice.pdf") == 0);
	CHECK(clif_attach_sanitize("my report final.pdf", out, sizeof out,
	                           reason, sizeof reason) == 0);
	CHECK(strcmp(out, "my report final.pdf") == 0);
	CHECK(clif_attach_sanitize("caf\xc3\xa9.txt", out, sizeof out,
	                           reason, sizeof reason) == 0);
	CHECK(strcmp(out, "caf\xc3\xa9.txt") == 0);
}

static void test_sanitize_refuse(void)
{
	static const char *bad[] = {
		"", "../evil", "/abs", "a/b", "..", ".", ".hidden",
		"a;b", "a|b", "a&b", "$x", "a`b`", "a'b", "a\"b",
		"a(b)", "a)b", "a{b}", "a<b>", "a!b", "a*b", "a?b",
		"~a", "#a", "a\\b", "a\nb", "a\tb", "a\rb",
	};
	char out[CLIF_ATTACH_SAFE_MAX];
	char reason[64];
	size_t i;

	for (i = 0; i < sizeof bad / sizeof bad[0]; i++) {
		CHECK(clif_attach_sanitize(bad[i], out, sizeof out,
		                           reason, sizeof reason) == -1);
		CHECK(reason[0] != '\0');
	}
}

static void test_sanitize_truncate(void)
{
	char longname[220];
	char out[CLIF_ATTACH_SAFE_MAX];
	char reason[64];

	memset(longname, 'a', sizeof longname - 5);
	memcpy(longname + sizeof longname - 5, ".pdf", 5);
	CHECK(clif_attach_sanitize(longname, out, sizeof out,
	                           reason, sizeof reason) == 0);
	CHECK(strlen(out) == CLIF_ATTACH_SAFE_MAX - 1);
}

static void test_is_listable(void)
{
	struct clif_mime_part p;

	make_part(&p, "application", "pdf", NULL, 1, NULL, 0, 0);
	CHECK(clif_attach_is_listable(&p) == 1);
	make_part(&p, "image", "png", "photo.png", 0, NULL, 0, 0);
	CHECK(clif_attach_is_listable(&p) == 1);
	make_part(&p, "application", "pdf", NULL, 0, NULL, 0, 0);
	CHECK(clif_attach_is_listable(&p) == 1);
	make_part(&p, "text", "plain", NULL, 0, NULL, 0, 0);
	CHECK(clif_attach_is_listable(&p) == 0);
	make_part(&p, "text", "html", NULL, 0, NULL, 0, 0);
	CHECK(clif_attach_is_listable(&p) == 0);
	make_part(&p, "text", "plain", "note.txt", 1, NULL, 0, 0);
	CHECK(clif_attach_is_listable(&p) == 1);
	make_part(&p, "multipart", "mixed", NULL, 0, NULL, 0, 0);
	p.child_count = 2;
	CHECK(clif_attach_is_listable(&p) == 0);
	CHECK(clif_attach_is_listable(NULL) == 0);
}

static char workdir[64];

static void setup_dir(void)
{
	snprintf(workdir, sizeof workdir, "/tmp/tam-clif-attach-XXXXXX");
	CHECK(mkdtemp(workdir) != NULL);
}

static void teardown_dir(void)
{
	char cmd[256];

	snprintf(cmd, sizeof cmd, "rm -rf '%s'", workdir);
	if (system(cmd) != 0)
		fprintf(stderr, "could not run: %s\n", cmd);
}

static int read_file(const char *path, char *buf, size_t cap)
{
	int fd = open(path, O_RDONLY | O_CLOEXEC);
	ssize_t n;

	if (fd < 0)
		return -1;
	n = read(fd, buf, cap);
	close(fd);
	return (int)n;
}

static void test_outbound_helpers(void)
{
	char reason[96];
	char out[CLIF_ATTACH_PATH_MAX + 1];
	char path[512];
	char second[512];
	char big[512];
	char longname[CLIF_ATTACH_NAME_MAX + 2];
	size_t size = 0;
	int fd;

	CHECK(clif_attach_outbound_name("report final.pdf", reason,
	                                sizeof reason) == 0);
	CHECK(clif_attach_outbound_name("pay;load$(x).txt", reason,
	                                sizeof reason) == 0);
	CHECK(clif_attach_outbound_name("", reason, sizeof reason) < 0);
	CHECK(clif_attach_outbound_name(".", reason, sizeof reason) < 0);
	CHECK(clif_attach_outbound_name("..", reason, sizeof reason) < 0);
	CHECK(clif_attach_outbound_name("a/b", reason, sizeof reason) < 0);
	CHECK(clif_attach_outbound_name("a\nb", reason, sizeof reason) < 0);
	memset(longname, 'a', sizeof longname - 1);
	longname[sizeof longname - 1] = '\0';
	CHECK(clif_attach_outbound_name(longname, reason, sizeof reason) < 0);

	CHECK(clif_attach_path_ok("/tmp/report final.pdf", reason,
	                          sizeof reason) == 0);
	CHECK(clif_attach_path_ok("report.pdf", reason, sizeof reason) < 0);
	CHECK(clif_attach_path_ok("/tmp/", reason, sizeof reason) < 0);
	CHECK(clif_attach_path_ok("/tmp/a\nb", reason, sizeof reason) < 0);

	setup_dir();
	snprintf(path, sizeof path, "%s/report;final.txt", workdir);
	fd = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
	CHECK(fd >= 0);
	if (fd >= 0) {
		CHECK(write(fd, "hello", 5) == 5);
		close(fd);
	}
	snprintf(second, sizeof second, "%s/second.txt", workdir);
	fd = open(second, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
	CHECK(fd >= 0);
	if (fd >= 0) {
		CHECK(write(fd, "second", 6) == 6);
		close(fd);
	}
	CHECK(clif_attach_resolve(path, out, sizeof out, &size, reason,
	                          sizeof reason) == 0);
	CHECK(size == 5);
	CHECK(strstr(out, "report;final.txt") != NULL);
	CHECK(clif_attach_resolve(workdir, out, sizeof out, &size, reason,
	                          sizeof reason) < 0);
	CHECK(clif_attach_resolve("/tmp/tam-clif-no-such-file", out,
	                          sizeof out, &size, reason,
	                          sizeof reason) < 0);
	snprintf(big, sizeof big, "%s/big.bin", workdir);
	fd = open(big, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
	CHECK(fd >= 0);
	if (fd >= 0) {
		CHECK(ftruncate(fd, CLIF_ATTACH_FILE_MAX + 1) == 0);
		close(fd);
	}
	CHECK(clif_attach_resolve(big, out, sizeof out, &size, reason,
	                          sizeof reason) < 0);
	{
		const char *const paths[] = { path, second, "/tmp/missing",
		                              workdir };

		CHECK(clif_attach_total(paths, 4) == 11);
	}
	teardown_dir();
}

static void test_save_roundtrip(void)
{
	struct clif_mime_part p;
	static unsigned char body[] = "hello attachment";
	char saved[4096];
	char reason[128];
	char back[64];
	struct stat st;
	int n;

	setup_dir();
	make_part(&p, "application", "pdf", "notes.pdf", 1, body,
	          sizeof body - 1, 1);
	CHECK(clif_attach_save(&p, 0, workdir, saved, sizeof saved,
	                       reason, sizeof reason) == 0);
	n = read_file(saved, back, sizeof back - 1);
	CHECK(n == (int)(sizeof body - 1));
	if (n > 0) {
		back[n] = '\0';
		CHECK(strcmp(back, "hello attachment") == 0);
	}
	CHECK(stat(saved, &st) == 0 && (st.st_mode & 0777) == 0600);
	teardown_dir();
}

static void test_save_collision(void)
{
	struct clif_mime_part p;
	static unsigned char first[] = "first";
	static unsigned char second[] = "second";
	char saved[4096];
	char reason[128];
	char back[64];
	char pre[4096];
	int fd, n;

	setup_dir();
	snprintf(pre, sizeof pre, "%s/notes.pdf", workdir);
	fd = open(pre, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
	CHECK(fd >= 0);
	if (fd >= 0) {
		CHECK(write(fd, first, sizeof first - 1) == 5);
		close(fd);
	}
	make_part(&p, "application", "pdf", "notes.pdf", 1, second,
	          sizeof second - 1, 1);
	CHECK(clif_attach_save(&p, 0, workdir, saved, sizeof saved,
	                       reason, sizeof reason) == 0);
	CHECK(strstr(saved, "notes-1.pdf") != NULL);
	n = read_file(saved, back, sizeof back - 1);
	CHECK(n == 6);
	n = read_file(pre, back, sizeof back - 1);
	CHECK(n == 5 && memcmp(back, "first", 5) == 0);
	teardown_dir();
}

static void test_save_symlink(void)
{
	struct clif_mime_part p;
	static unsigned char body[] = "payload";
	char saved[4096];
	char reason[128];
	char link[4096], target[4096], back[64];
	int n;

	setup_dir();
	snprintf(target, sizeof target, "%s/real.txt", workdir);
	snprintf(link, sizeof link, "%s/link.pdf", workdir);
	CHECK(symlink(target, link) == 0);
	make_part(&p, "application", "pdf", "link.pdf", 1, body,
	          sizeof body - 1, 1);
	CHECK(clif_attach_save(&p, 0, workdir, saved, sizeof saved,
	                       reason, sizeof reason) == 0);
	CHECK(strstr(saved, "link-1.pdf") != NULL);
	/* The planted symlink still points outside; nothing followed it. */
	n = read_file(link, back, sizeof back - 1);
	CHECK(n == -1);
	teardown_dir();
}

static void test_save_traversal(void)
{
	struct clif_mime_part p;
	static unsigned char body[] = "escape";
	char saved[4096];
	char reason[128];
	char outside[4096];
	struct stat st;

	setup_dir();
	make_part(&p, "application", "x-sh", "../../evil.sh", 1, body,
	          sizeof body - 1, 1);
	CHECK(clif_attach_save(&p, 0, workdir, saved, sizeof saved,
	                       reason, sizeof reason) == -1);
	CHECK(saved[0] == '\0');
	CHECK(reason[0] != '\0');
	snprintf(outside, sizeof outside, "%s/evil.sh", workdir);
	CHECK(lstat(outside, &st) < 0);
	teardown_dir();
}

static void test_save_fallback(void)
{
	struct clif_mime_part p;
	static unsigned char body[] = "pixels";
	char saved[4096];
	char reason[128];

	setup_dir();
	make_part(&p, "image", "png", NULL, 0, body, sizeof body - 1, 0);
	CHECK(clif_attach_save(&p, 2, workdir, saved, sizeof saved,
	                       reason, sizeof reason) == 0);
	CHECK(strstr(saved, "part-2.png") != NULL);
	make_part(&p, "application", "x!!", NULL, 0, body,
	          sizeof body - 1, 0);
	CHECK(clif_attach_save(&p, 3, workdir, saved, sizeof saved,
	                       reason, sizeof reason) == 0);
	CHECK(strstr(saved, "part-3.x") != NULL);
	teardown_dir();
}

static void test_save_undecodable(void)
{
	struct clif_mime_part p;
	char saved[4096];
	char reason[128];

	setup_dir();
	memset(&p, 0, sizeof p);
	snprintf(p.type, sizeof p.type, "application");
	snprintf(p.subtype, sizeof p.subtype, "octet-stream");
	snprintf(p.filename, sizeof p.filename, "a.bin");
	p.encoding = CLIF_MIME_ENC_OTHER;
	CHECK(clif_attach_save(&p, 0, workdir, saved, sizeof saved,
	                       reason, sizeof reason) == -1);
	CHECK(saved[0] == '\0');
	teardown_dir();
}

static void test_save_bad_dir(void)
{
	struct clif_mime_part p;
	static unsigned char body[] = "x";
	char saved[4096];
	char reason[128];

	make_part(&p, "text", "plain", "a.txt", 1, body, sizeof body - 1,
	          0);
	CHECK(clif_attach_save(&p, 0, "/nonexistent-tam-clif-dir",
	                       saved, sizeof saved, reason,
	                       sizeof reason) == -1);
	CHECK(clif_attach_save(&p, 0, "/dev/null", saved, sizeof saved,
	                       reason, sizeof reason) == -1);
}

static int line_has(const struct clif_view *v, const char *needle)
{
	size_t i;

	for (i = 0; i < v->line_count; i++) {
		if (strstr(v->lines[i], needle))
			return 1;
	}
	return 0;
}

static void test_view_lists_and_saves(void)
{
	static const char msg[] =
		"From: Mime Demo <mime@example.org>\n"
		"To: you@example.org\n"
		"Subject: Mixed with attachment\n"
		"MIME-Version: 1.0\n"
		"Content-Type: multipart/mixed; boundary=\"bnd\"\n"
		"\n"
		"--bnd\n"
		"Content-Type: text/plain; charset=utf-8\n"
		"\n"
		"See the attachment below.\n"
		"--bnd\n"
		"Content-Type: application/octet-stream\n"
		"Content-Transfer-Encoding: base64\n"
		"Content-Disposition: attachment; filename=\"hello.txt\"\n"
		"\n"
		"aGVsbG8gZmlsZQ==\n"
		"--bnd--\n";
	char box[256], dest[256], path[512], back[64];
	struct clif_config cfg;
	struct clif_view v;
	int boxfd = -1, fd, n;

	setup_dir();
	snprintf(box, sizeof box, "%s/box", workdir);
	CHECK(mkdir(box, 0700) == 0);
	snprintf(path, sizeof path, "%s/cur", box);
	CHECK(mkdir(path, 0700) == 0);
	snprintf(path, sizeof path, "%s/new", box);
	CHECK(mkdir(path, 0700) == 0);
	snprintf(path, sizeof path, "%s/tmp", box);
	CHECK(mkdir(path, 0700) == 0);
	snprintf(path, sizeof path, "%s/cur/1.a:2,S", box);
	fd = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
	CHECK(fd >= 0);
	if (fd >= 0) {
		CHECK(write(fd, msg, strlen(msg)) == (ssize_t)strlen(msg));
		close(fd);
	}
	boxfd = open(box, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	CHECK(boxfd >= 0);
	CHECK(clif_config_init(&cfg) == 0);
	clif_view_init(&v);
	CHECK(clif_view_open(&v, boxfd, "1.a:2,S", &cfg, 60) == 0);
	CHECK(line_has(&v, "Attachments (1):"));
	CHECK(line_has(&v, "hello.txt"));
	snprintf(dest, sizeof dest, "%s/out", workdir);
	CHECK(mkdir(dest, 0700) == 0);
	CHECK(clif_view_save_part(&v, 1, dest) == 1);
	CHECK(strstr(v.filter_status, "saved ") != NULL);
	snprintf(path, sizeof path, "%s/hello.txt", dest);
	n = read_file(path, back, sizeof back - 1);
	CHECK(n == 10 && memcmp(back, "hello file", 10) == 0);
	clif_view_close(&v);
	clif_config_free(&cfg);
	if (boxfd >= 0)
		close(boxfd);
	teardown_dir();
}

int main(void)
{
	test_sanitize_accept();
	test_sanitize_refuse();
	test_sanitize_truncate();
	test_is_listable();
	test_outbound_helpers();
	test_save_roundtrip();
	test_save_collision();
	test_save_symlink();
	test_save_traversal();
	test_save_fallback();
	test_save_undecodable();
	test_save_bad_dir();
	test_view_lists_and_saves();
	if (failures == 0)
		printf("test_attach: all tests passed\n");
	return failures ? 1 : 0;
}
