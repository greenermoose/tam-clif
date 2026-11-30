/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "mime.h"
#include "raw.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <tam.h>
#include <unistd.h>

static int failures;

#define CHECK(cond) do { \
	if (!(cond)) { \
		fprintf(stderr, "%s:%d: CHECK failed: %s\n", \
		        __FILE__, __LINE__, #cond); \
		failures++; \
	} \
} while (0)

static int dir;

static void put(const char *name, const char *data, size_t len)
{
	int fd = openat(dir, name, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
	CHECK(fd >= 0);
	CHECK(fd < 0 || write(fd, data, len) == (ssize_t)len);
	if (fd >= 0)
		close(fd);
}

static void puts_file(const char *name, const char *text)
{
	put(name, text, strlen(text));
}

static void load_parse(const char *name, struct clif_raw *raw, struct clif_mime *mime)
{
	CHECK(clif_raw_load_full(dir, name, 0, raw) == 0);
	clif_mime_parse(raw, mime);
}

static void test_plain_7bit(void)
{
	static const char msg[] =
		"From: a@example.org\n"
		"Content-Type: text/plain; charset=utf-8\n"
		"\n"
		"Hello plain\n";
	struct clif_raw raw;
	struct clif_mime mime;

	puts_file("plain", msg);
	load_parse("plain", &raw, &mime);
	CHECK(strcmp(mime.root.type, "text") == 0);
	CHECK(strcmp(mime.root.subtype, "plain") == 0);
	CHECK(mime.root.encoding == CLIF_MIME_ENC_7BIT);
	CHECK(mime.root.decoded == NULL);
	CHECK(mime.root.raw_len == strlen("Hello plain\n"));
	CHECK(memcmp(mime.root.raw, "Hello plain\n", mime.root.raw_len) == 0);
	CHECK(memcmp(raw.bytes, msg, raw.total) == 0);
	clif_mime_free(&mime);
	clif_raw_free(&raw);
}

static void test_qp_and_base64(void)
{
	static const char qp[] =
		"Content-Type: text/plain\n"
		"Content-Transfer-Encoding: quoted-printable\n"
		"\n"
		"Hi=20there=\n"
		"!\n";
	static const char b64[] =
		"Content-Type: text/html; charset=UTF-8\n"
		"Content-Transfer-Encoding: base64\n"
		"\n"
		"PGg+SGk8L2g+\r\n";
	struct clif_raw raw;
	struct clif_mime mime;

	puts_file("qp", qp);
	load_parse("qp", &raw, &mime);
	CHECK(mime.root.encoding == CLIF_MIME_ENC_QP);
	CHECK(mime.root.decoded != NULL);
	CHECK(mime.root.decoded_len == strlen("Hi there!\n"));
	CHECK(memcmp(mime.root.decoded, "Hi there!\n", 10) == 0);
	CHECK(memcmp(raw.bytes, qp, raw.total) == 0);
	clif_mime_free(&mime);
	clif_raw_free(&raw);

	puts_file("b64", b64);
	load_parse("b64", &raw, &mime);
	CHECK(mime.root.encoding == CLIF_MIME_ENC_BASE64);
	CHECK(mime.root.decoded != NULL);
	CHECK(mime.root.decoded_len == strlen("<h>Hi</h>"));
	CHECK(memcmp(mime.root.decoded, "<h>Hi</h>", 9) == 0);
	CHECK(memcmp(raw.bytes, b64, raw.total) == 0);
	clif_mime_free(&mime);
	clif_raw_free(&raw);
}

static void test_alternative(void)
{
	static const char msg[] =
		"MIME-Version: 1.0\n"
		"Content-Type: multipart/alternative; boundary=\"b1\"\n"
		"\n"
		"preamble\n"
		"--b1\n"
		"Content-Type: text/plain\n"
		"\n"
		"plain body\n"
		"--b1\n"
		"Content-Type: text/html\n"
		"\n"
		"<p>html</p>\n"
		"--b1--\n"
		"epilogue\n";
	struct clif_raw raw;
	struct clif_mime mime;

	puts_file("alt", msg);
	load_parse("alt", &raw, &mime);
	CHECK(strcmp(mime.root.type, "multipart") == 0);
	CHECK(strcmp(mime.root.subtype, "alternative") == 0);
	CHECK(mime.root.child_count == 2);
	CHECK(strcmp(mime.root.children[0].subtype, "plain") == 0);
	CHECK(memcmp(mime.root.children[0].raw, "plain body\n", 11) == 0);
	CHECK(strcmp(mime.root.children[1].subtype, "html") == 0);
	CHECK(memcmp(mime.root.children[1].raw, "<p>html</p>\n", 12) == 0);
	CHECK(memcmp(raw.bytes, msg, raw.total) == 0);
	clif_mime_free(&mime);
	clif_raw_free(&raw);
}

static void test_nested_mixed(void)
{
	static const char msg[] =
		"Content-Type: multipart/mixed; boundary=outer\n"
		"\n"
		"--outer\n"
		"Content-Type: multipart/alternative; boundary=inner\n"
		"\n"
		"--inner\n"
		"Content-Type: text/plain\n"
		"\n"
		"A\n"
		"--inner\n"
		"Content-Type: text/html\n"
		"\n"
		"<b>A</b>\n"
		"--inner--\n"
		"--outer\n"
		"Content-Type: application/octet-stream\n"
		"Content-Transfer-Encoding: base64\n"
		"Content-Disposition: attachment; filename=\"x.bin\"\n"
		"\n"
		"AQID\n"
		"--outer--\n";
	struct clif_raw raw;
	struct clif_mime mime;

	puts_file("nest", msg);
	load_parse("nest", &raw, &mime);
	CHECK(mime.root.child_count == 2);
	CHECK(strcmp(mime.root.children[0].type, "multipart") == 0);
	CHECK(mime.root.children[0].child_count == 2);
	CHECK(strcmp(mime.root.children[1].type, "application") == 0);
	CHECK((mime.root.children[1].problems & CLIF_MIME_UNKNOWN) != 0);
	CHECK(strcmp(mime.root.children[1].filename, "x.bin") == 0);
	CHECK(mime.root.children[1].decoded != NULL);
	CHECK(mime.root.children[1].decoded_len == 3);
	CHECK(mime.root.children[1].decoded[0] == 1 &&
	      mime.root.children[1].decoded[1] == 2 &&
	      mime.root.children[1].decoded[2] == 3);
	CHECK(memcmp(raw.bytes, msg, raw.total) == 0);
	clif_mime_free(&mime);
	clif_raw_free(&raw);
}

static void test_depth_cap(void)
{
	/* Nest multiparts deeper than a tiny depth_max. */
	char msg[4096];
	size_t n = 0;
	n += (size_t)sprintf(msg + n, "Content-Type: multipart/mixed; boundary=d0\n\n");
	for (int i = 0; i < 5; i++) {
		n += (size_t)sprintf(msg + n, "--d%d\n", i);
		n += (size_t)sprintf(msg + n,
			"Content-Type: multipart/mixed; boundary=d%d\n\n", i + 1);
	}
	n += (size_t)sprintf(msg + n, "--d5\nContent-Type: text/plain\n\ndeep\n");
	for (int i = 5; i >= 0; i--)
		n += (size_t)sprintf(msg + n, "--d%d--\n", i);

	struct clif_raw raw;
	struct clif_mime mime;
	puts_file("deep", msg);
	CHECK(clif_raw_load_full(dir, "deep", 0, &raw) == 0);
	clif_mime_parse_ex(&raw, &mime, 3, 0);
	CHECK((mime.problems & CLIF_MIME_DEPTH) != 0);
	/* Raw sender bytes unchanged. */
	CHECK(memcmp(raw.bytes, msg, raw.total) == 0);
	clif_mime_free(&mime);
	clif_raw_free(&raw);
}

static void test_decoded_budget(void)
{
	/* One base64 part that decodes past a tiny budget. "AAAA" -> 3 bytes. */
	static const char msg[] =
		"Content-Type: text/plain\n"
		"Content-Transfer-Encoding: base64\n"
		"\n"
		"AAAA\n";
	struct clif_raw raw;
	struct clif_mime mime;

	puts_file("budget", msg);
	CHECK(clif_raw_load_full(dir, "budget", 0, &raw) == 0);
	clif_mime_parse_ex(&raw, &mime, 0, 2);	/* budget 2 < 3 decoded */
	CHECK((mime.problems & CLIF_MIME_SIZE) != 0);
	CHECK(mime.root.decoded == NULL);
	CHECK(memcmp(raw.bytes, msg, raw.total) == 0);
	clif_mime_free(&mime);
	clif_raw_free(&raw);
}

static void test_bad_input(void)
{
	static const char nobound[] =
		"Content-Type: multipart/mixed\n"
		"\n"
		"no boundary here\n";
	static const char badb64[] =
		"Content-Type: text/plain\n"
		"Content-Transfer-Encoding: base64\n"
		"\n"
		"!!!!\n";
	struct clif_raw raw;
	struct clif_mime mime;

	puts_file("nobound", nobound);
	load_parse("nobound", &raw, &mime);
	CHECK((mime.problems & CLIF_MIME_BAD_BOUNDARY) != 0);
	CHECK(memcmp(raw.bytes, nobound, raw.total) == 0);
	clif_mime_free(&mime);
	clif_raw_free(&raw);

	puts_file("badb64", badb64);
	load_parse("badb64", &raw, &mime);
	CHECK((mime.problems & CLIF_MIME_BAD_CTE) != 0);
	CHECK(mime.root.decoded == NULL);
	CHECK(memcmp(raw.bytes, badb64, raw.total) == 0);
	clif_mime_free(&mime);
	clif_raw_free(&raw);
}

static void test_attachment_names(void)
{
	static const char disp[] =
		"Content-Type: application/pdf\n"
		"Content-Disposition: attachment; filename=\"report.pdf\"\n"
		"\n"
		"body\n";
	static const char ctype[] =
		"Content-Type: application/pdf; name=\"typed.pdf\"\n"
		"Content-Disposition: inline\n"
		"\n"
		"body\n";
	static const char both[] =
		"Content-Type: application/pdf; name=\"typed.pdf\"\n"
		"Content-Disposition: attachment; filename=\"disp.pdf\"\n"
		"\n"
		"body\n";
	struct clif_raw raw;
	struct clif_mime mime;

	puts_file("disp", disp);
	load_parse("disp", &raw, &mime);
	CHECK(mime.root.disp_attachment);
	CHECK(strcmp(mime.root.filename, "report.pdf") == 0);
	clif_mime_free(&mime);
	clif_raw_free(&raw);

	puts_file("ctype", ctype);
	load_parse("ctype", &raw, &mime);
	CHECK(!mime.root.disp_attachment);
	CHECK(strcmp(mime.root.filename, "typed.pdf") == 0);
	clif_mime_free(&mime);
	clif_raw_free(&raw);

	puts_file("both", both);
	load_parse("both", &raw, &mime);
	CHECK(mime.root.disp_attachment);
	CHECK(strcmp(mime.root.filename, "disp.pdf") == 0);
	clif_mime_free(&mime);
	clif_raw_free(&raw);
}

int main(void)
{
	char tmpl[] = "/tmp/tam-clif-mime-XXXXXX";
	char *root = mkdtemp(tmpl);

	if (!root) {
		perror("mkdtemp");
		return 1;
	}
	dir = open(root, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	CHECK(dir >= 0);
	if (dir >= 0) {
		test_plain_7bit();
		test_qp_and_base64();
		test_alternative();
		test_nested_mixed();
		test_depth_cap();
		test_decoded_budget();
		test_bad_input();
		test_attachment_names();
		close(dir);
	}
	int tmp = open("/tmp", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	CHECK(tmp >= 0 && tam_fs_remove_tree(tmp, root + 5) == 0);
	if (tmp >= 0)
		close(tmp);
	if (failures != 0) {
		fprintf(stderr, "test_mime: %d failure(s)\n", failures);
		return 1;
	}
	printf("test_mime: multipart, encodings, caps and raw retention passed\n");
	return 0;
}
