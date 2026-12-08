/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "raw.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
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

static void test_plain(void)
{
	static const char msg[] =
		"From: a@example.org\n"
		"Message-ID: <one@example.org>\n"
		"Subject: hello\n"
		"\n"
		"Body line\n";
	struct clif_raw raw;
	char id[64];

	puts_file("plain", msg);
	CHECK(clif_raw_load(dir, "plain", 0, &raw) == 0);
	CHECK(raw.flags == 0);
	CHECK(raw.len == strlen(msg) - strlen("\nBody line\n"));
	CHECK(raw.body_offset == strlen(msg) - strlen("Body line\n"));
	CHECK(raw.file_size == (off_t)strlen(msg));
	CHECK(raw.bytes[raw.len] == '\0');
	CHECK(memcmp(raw.bytes, msg, raw.len) == 0);
	CHECK(clif_raw_field(&raw, "message-id", id, sizeof id) == 0);
	CHECK(strcmp(id, "<one@example.org>") == 0);
	CHECK(clif_raw_field(&raw, "Subject", id, sizeof id) == 0);
	CHECK(strcmp(id, "hello") == 0);
	errno = 0;
	CHECK(clif_raw_field(&raw, "Subj", id, sizeof id) == -1 && errno == ENOENT);
	CHECK(clif_raw_field(&raw, "Body line", id, sizeof id) == -1);
	/* Raw bytes stay exactly as read after deriving values. */
	CHECK(memcmp(raw.bytes, msg, raw.len) == 0);
	clif_raw_free(&raw);
	CHECK(raw.bytes == NULL);
}

static void test_crlf_and_folding(void)
{
	static const char msg[] =
		"Message-ID:\r\n"
		"\t<folded@example.org>  \r\n"
		"Subject : first\r\n"
		"Subject: second\r\n"
		"\r\n"
		"body\r\n";
	struct clif_raw raw;
	char id[64];

	puts_file("crlf", msg);
	CHECK(clif_raw_load(dir, "crlf", 0, &raw) == 0);
	CHECK(raw.flags == 0);
	CHECK(raw.body_offset == strlen(msg) - strlen("body\r\n"));
	CHECK(raw.len == raw.body_offset - 2);
	CHECK(clif_raw_field(&raw, "Message-ID", id, sizeof id) == 0);
	CHECK(strcmp(id, "<folded@example.org>") == 0);
	CHECK(clif_raw_field(&raw, "subject", id, sizeof id) == 0);
	CHECK(strcmp(id, "first") == 0);
	errno = 0;
	CHECK(clif_raw_field(&raw, "Message-ID", id, 5) == -1 && errno == ERANGE);
	clif_raw_free(&raw);
}

static void test_unsafe_values(void)
{
	static const char nul[] = "Message-ID: <a\0b@example.org>\nX: y\n\nbody";
	static const char cr[] = "Message-ID: <a@example.org>\rBcc: evil\n\n";
	static const char ctl[] = "Message-ID: <a\033[2J@example.org>\n\n";
	struct clif_raw raw;
	char id[64] = "unchanged";

	put("nul", nul, sizeof nul - 1);
	CHECK(clif_raw_load(dir, "nul", 0, &raw) == 0);
	CHECK((raw.flags & CLIF_RAW_HAS_NUL) != 0);
	errno = 0;
	CHECK(clif_raw_field(&raw, "Message-ID", id, sizeof id) == -1 &&
	      errno == EINVAL);
	CHECK(strcmp(id, "unchanged") == 0);
	CHECK(clif_raw_field(&raw, "X", id, sizeof id) == 0 && strcmp(id, "y") == 0);
	clif_raw_free(&raw);

	puts_file("cr", cr);
	CHECK(clif_raw_load(dir, "cr", 0, &raw) == 0);
	CHECK((raw.flags & CLIF_RAW_BARE_CR) != 0);
	errno = 0;
	CHECK(clif_raw_field(&raw, "Message-ID", id, sizeof id) == -1 &&
	      errno == EINVAL);
	clif_raw_free(&raw);

	puts_file("ctl", ctl);
	CHECK(clif_raw_load(dir, "ctl", 0, &raw) == 0);
	errno = 0;
	CHECK(clif_raw_field(&raw, "Message-ID", id, sizeof id) == -1 &&
	      errno == EINVAL);
	clif_raw_free(&raw);
}

static void test_bounds(void)
{
	struct clif_raw raw;
	char id[CLIF_FIELD_MAX + 8];
	size_t big = 64 * 1024;
	char *buf = malloc(big);

	CHECK(buf != NULL);
	if (!buf)
		return;

	/* No blank line within the cap: truncated, never more than the cap. */
	memset(buf, 'a', big);
	memcpy(buf, "Message-ID: <cut@example.org>\nX-Long: ", 38);
	put("long", buf, big);
	CHECK(clif_raw_load(dir, "long", 4096, &raw) == 0);
	CHECK((raw.flags & CLIF_RAW_TRUNCATED) != 0);
	CHECK(raw.len == 4096 && raw.body_offset == 0);
	CHECK(raw.file_size == (off_t)big);
	CHECK(clif_raw_field(&raw, "Message-ID", id, sizeof id) == 0);
	/* The cut-off last line is incomplete, so it is not a field. */
	CHECK(clif_raw_field(&raw, "X-Long", id, sizeof id) == -1);
	clif_raw_free(&raw);

	/* A body bigger than the cap is never read. */
	memset(buf, 'b', big);
	memcpy(buf, "Subject: s\n\n", 12);
	put("bigbody", buf, big);
	CHECK(clif_raw_load(dir, "bigbody", 4096, &raw) == 0);
	CHECK(raw.flags == 0 && raw.len == 11 && raw.body_offset == 12);
	clif_raw_free(&raw);

	/* A header exactly the size of the cap, ending the file, is whole. */
	memset(buf, 'c', 4096);
	memcpy(buf, "X: ", 3);
	put("exact", buf, 4096);
	CHECK(clif_raw_load(dir, "exact", 4096, &raw) == 0);
	CHECK(raw.flags == 0 && raw.len == 4096 && raw.body_offset == 4096);
	clif_raw_free(&raw);

	/* A value over the RFC 5322 line limit fits only a bigger buffer. */
	memset(buf, 'd', big);
	memcpy(buf, "Message-ID: ", 12);
	memcpy(buf + 12 + CLIF_FIELD_MAX + 1, "\n\n", 2);
	put("wide", buf, 12 + CLIF_FIELD_MAX + 3);
	CHECK(clif_raw_load(dir, "wide", 0, &raw) == 0);
	errno = 0;
	CHECK(clif_raw_field(&raw, "Message-ID", id, CLIF_FIELD_MAX + 1) == -1 &&
	      errno == ERANGE);
	CHECK(clif_raw_field(&raw, "Message-ID", id, sizeof id) == 0);
	CHECK(strlen(id) == CLIF_FIELD_MAX + 1);
	clif_raw_free(&raw);

	/* A long folded References fits; one over CLIF_UNFOLDED_MAX never does,
	 * however big the buffer. */
	char *wide = malloc(CLIF_UNFOLDED_MAX + 64);
	CHECK(wide != NULL);
	size_t at = 0;
	at += (size_t)sprintf(buf, "References:");
	while (at < CLIF_UNFOLDED_MAX + 2000)
		at += (size_t)sprintf(buf + at, "\n <%05zu@example.org>", at);
	memcpy(buf + at, "\n\n", 2);
	put("refs", buf, at + 2);
	CHECK(clif_raw_load(dir, "refs", 0, &raw) == 0);
	errno = 0;
	CHECK(wide && clif_raw_field(&raw, "References", wide,
	                             CLIF_UNFOLDED_MAX + 64) == -1 &&
	      errno == ERANGE);
	clif_raw_free(&raw);
	memcpy(buf + 3998, "\n\n", 2);
	put("refs", buf, 4000);
	CHECK(clif_raw_load(dir, "refs", 0, &raw) == 0);
	CHECK(wide && clif_raw_field(&raw, "References", wide,
	                             CLIF_UNFOLDED_MAX + 64) == 0);
	CHECK(wide && strlen(wide) > CLIF_FIELD_MAX && wide[0] == '<');
	clif_raw_free(&raw);
	free(wide);
	free(buf);

	/* Header-only and empty messages. */
	puts_file("headonly", "Subject: only\n");
	CHECK(clif_raw_load(dir, "headonly", 0, &raw) == 0);
	CHECK(raw.flags == 0 && raw.len == 14 && raw.body_offset == 14);
	clif_raw_free(&raw);
	puts_file("empty", "");
	CHECK(clif_raw_load(dir, "empty", 0, &raw) == 0);
	CHECK(raw.len == 0 && raw.body_offset == 0 && raw.bytes[0] == '\0');
	CHECK(clif_raw_field(&raw, "Message-ID", id, sizeof id) == -1);
	clif_raw_free(&raw);
	puts_file("nohead", "\nbody\n");
	CHECK(clif_raw_load(dir, "nohead", 0, &raw) == 0);
	CHECK(raw.len == 0 && raw.body_offset == 1);
	clif_raw_free(&raw);
}

static void test_full_load(void)
{
	static const char msg[] =
		"From: a@example.org\n"
		"Subject: full\n"
		"\n"
		"Body line one\n"
		"Body line two\n";
	struct clif_raw raw;
	char id[64];

	puts_file("full", msg);
	CHECK(clif_raw_load_full(dir, "full", 0, &raw) == 0);
	CHECK(raw.flags == 0);
	CHECK(raw.total == strlen(msg));
	CHECK(raw.len == strlen(msg) - strlen("\nBody line one\nBody line two\n"));
	CHECK(raw.body_offset == strlen(msg) - strlen("Body line one\nBody line two\n"));
	CHECK(memcmp(raw.bytes, msg, raw.total) == 0);
	CHECK(raw.bytes[raw.total] == '\0');
	CHECK(clif_raw_field(&raw, "Subject", id, sizeof id) == 0);
	CHECK(strcmp(id, "full") == 0);
	/* Header-only load still drops the body. */
	struct clif_raw head;
	CHECK(clif_raw_load(dir, "full", 0, &head) == 0);
	CHECK(head.total == head.len);
	CHECK(head.total < raw.total);
	clif_raw_free(&head);
	clif_raw_free(&raw);

	/* Cap cuts the body; headers stay whole and TRUNCATED is set. */
	size_t cap = strlen("From: a@example.org\nSubject: full\n\nBody");
	CHECK(clif_raw_load_full(dir, "full", cap, &raw) == 0);
	CHECK((raw.flags & CLIF_RAW_TRUNCATED) != 0);
	CHECK(raw.total == cap);
	CHECK(raw.body_offset > 0 && raw.body_offset < raw.total);
	CHECK(clif_raw_field(&raw, "Subject", id, sizeof id) == 0);
	clif_raw_free(&raw);
}

static void test_repeated_fields(void)
{
	static const char msg[] =
		"From: a@example.org\n"
		"X-Tam-Clif-Attachment: /tmp/one.bin\n"
		"Subject: repeated\n"
		"X-Tam-Clif-Attachment: /tmp/two.bin\n"
		"X-Tam-Clif-Attachment: /tmp/three.bin\n"
		"\n"
		"body\n";
	struct clif_raw raw = { 0 };
	char val[128];

	puts_file("repeat", msg);
	CHECK(clif_raw_load(dir, "repeat", 0, &raw) == 0);
	CHECK(clif_raw_field_at(&raw, "X-Tam-Clif-Attachment", 0, val,
	                        sizeof val) == 0);
	CHECK(strcmp(val, "/tmp/one.bin") == 0);
	CHECK(clif_raw_field_at(&raw, "x-tam-clif-attachment", 1, val,
	                        sizeof val) == 0);
	CHECK(strcmp(val, "/tmp/two.bin") == 0);
	CHECK(clif_raw_field_at(&raw, "X-Tam-Clif-Attachment", 2, val,
	                        sizeof val) == 0);
	CHECK(strcmp(val, "/tmp/three.bin") == 0);
	errno = 0;
	CHECK(clif_raw_field_at(&raw, "X-Tam-Clif-Attachment", 3, val,
	                        sizeof val) == -1 && errno == ENOENT);
	/* clif_raw_field still returns the first occurrence. */
	CHECK(clif_raw_field(&raw, "X-Tam-Clif-Attachment", val,
	                     sizeof val) == 0);
	CHECK(strcmp(val, "/tmp/one.bin") == 0);
	/* A unique field is the same at nth 0 and absent at nth 1. */
	CHECK(clif_raw_field_at(&raw, "Subject", 0, val, sizeof val) == 0);
	CHECK(strcmp(val, "repeated") == 0);
	errno = 0;
	CHECK(clif_raw_field_at(&raw, "Subject", 1, val, sizeof val) == -1 &&
	      errno == ENOENT);
	/* The out buffer is untouched on a missing nth. */
	CHECK(strcmp(val, "repeated") == 0);
	clif_raw_free(&raw);
}

static void test_refused(void)
{
	struct clif_raw raw = { 0 };

	puts_file("target", "Subject: t\n\n");
	CHECK(symlinkat("target", dir, "link") == 0);
	errno = 0;
	CHECK(clif_raw_load(dir, "link", 0, &raw) == -1 && errno == ELOOP);
	CHECK(mkfifoat(dir, "fifo", 0600) == 0);
	errno = 0;
	CHECK(clif_raw_load(dir, "fifo", 0, &raw) == -1 && errno == EINVAL);
	CHECK(mkdirat(dir, "sub", 0700) == 0);
	CHECK(clif_raw_load(dir, "sub", 0, &raw) == -1);
	errno = 0;
	CHECK(clif_raw_load(dir, "missing", 0, &raw) == -1 && errno == ENOENT);
	CHECK(raw.bytes == NULL);
}

int main(void)
{
	char tmpl[] = "/tmp/tam-clif-raw-XXXXXX";
	char *root = mkdtemp(tmpl);

	if (!root) {
		perror("mkdtemp");
		return 1;
	}
	dir = open(root, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	CHECK(dir >= 0);
	if (dir >= 0) {
		test_plain();
		test_crlf_and_folding();
		test_unsafe_values();
		test_bounds();
		test_full_load();
		test_repeated_fields();
		test_refused();
		close(dir);
	}
	int tmp = open("/tmp", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	CHECK(tmp >= 0 && tam_fs_remove_tree(tmp, root + 5) == 0);
	if (tmp >= 0)
		close(tmp);
	if (failures != 0) {
		fprintf(stderr, "test_raw: %d failure(s)\n", failures);
		return 1;
	}
	printf("test_raw: bounded reads, fields, unsafe values and refusals passed\n");
	return 0;
}
