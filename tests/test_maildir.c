/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "maildir.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <tam.h>
#include <time.h>
#include <unistd.h>

static int failures;

#define CHECK(cond) do { \
	if (!(cond)) { \
		fprintf(stderr, "%s:%d: CHECK failed: %s\n", \
		        __FILE__, __LINE__, #cond); \
		failures++; \
	} \
} while (0)

static char root[64];

static void put(const char *rel, const char *text)
{
	char path[256];
	snprintf(path, sizeof path, "%s/%s", root, rel);
	CHECK(tam_fs_write_atomic(path, text, strlen(text), 0, 0600) == 0);
}

static void move(const char *from, const char *to)
{
	char a[256], b[256];
	snprintf(a, sizeof a, "%s/%s", root, from);
	snprintf(b, sizeof b, "%s/%s", root, to);
	CHECK(rename(a, b) == 0);
}

static void mkbox(const char *rel)
{
	static const char *const subs[] = { "cur", "new", "tmp" };
	for (size_t i = 0; i < 3; i++) {
		char path[256];
		snprintf(path, sizeof path, "%s/%s/%s", root, rel, subs[i]);
		CHECK(tam_fs_mkdir_p(path, 0700));
	}
}

static const struct clif_message *find(const struct clif_maildir_list *list,
                                       const char *filename)
{
	for (size_t i = 0; i < list->count; i++)
		if (strcmp(list->messages[i].filename, filename) == 0)
			return &list->messages[i];
	return NULL;
}

static void test_open(int rootfd)
{
	errno = 0;
	CHECK(clif_maildir_open(rootfd, "..") == -1 && errno == EINVAL);
	CHECK(clif_maildir_open(rootfd, "cur") == -1 && errno == EINVAL);
	CHECK(clif_maildir_open(rootfd, ".A/.B") == -1 && errno == EINVAL);
	char path[256];
	snprintf(path, sizeof path, "%s/.Partial/cur", root);
	CHECK(tam_fs_mkdir_p(path, 0700));
	errno = 0;
	CHECK(clif_maildir_open(rootfd, ".Partial") == -1 && errno == ENOENT);
	snprintf(path, sizeof path, "%s/.Linked", root);
	CHECK(symlink(root, path) == 0);
	errno = 0;
	CHECK(clif_maildir_open(rootfd, ".Linked") == -1 &&
	      (errno == ENOTDIR || errno == ELOOP));
	mkbox(".Projects.Linux");
	int fd = clif_maildir_open(rootfd, ".Projects.Linux");
	CHECK(fd >= 0);
	if (fd >= 0)
		close(fd);
}

static void test_scan(int box)
{
	char path[256];
	struct clif_maildir_list list;

	put("new/100.a.host", "Message-ID: <a@example.org>\n\nA\n");
	put("cur/200.b.host:2,S", "Message-ID: <b@example.org>\n\nB\n");
	put("new/300.c.host", "stale copy\n");
	put("cur/300.c.host:2,", "Subject: moved\n\n");
	char kilo[1537];
	memset(kilo, 'k', sizeof kilo - 1);
	kilo[sizeof kilo - 1] = '\0';
	put("cur/400.d.host:2,F", kilo);
	put("cur/.hidden", "not mail\n");
	put("cur/bad name", "space\n");
	put("cur/:2,S", "no key\n");
	snprintf(path, sizeof path, "%s/cur/link", root);
	CHECK(symlink("200.b.host:2,S", path) == 0);
	snprintf(path, sizeof path, "%s/cur/dir", root);
	CHECK(mkdir(path, 0700) == 0);

	CHECK(clif_maildir_scan(box, 0, &list) == 0);
	CHECK(list.count == 4);
	/* bad name, empty key, link, dir and the stale new/ copy. */
	CHECK(list.skipped == 5);
	if (list.count == 4) {
		CHECK(strcmp(list.messages[0].filename, "100.a.host") == 0);
		CHECK(strcmp(list.messages[1].filename, "200.b.host:2,S") == 0);
		CHECK(strcmp(list.messages[2].filename, "300.c.host:2,") == 0);
		CHECK(strcmp(list.messages[3].filename, "400.d.host:2,F") == 0);
		CHECK(strcmp(list.messages[0].label, "N    31B  100.a.host") == 0);
		CHECK(strcmp(list.messages[1].label, "     31B  200.b.host") == 0);
		CHECK(strcmp(list.messages[2].label, "U    16B  300.c.host") == 0);
		CHECK(strcmp(list.messages[3].label, "UF  1.5K  400.d.host") == 0);
		CHECK(clif_maildir_flags("200.b.host:2,S") == CLIF_FLAG_SEEN);
		CHECK(clif_maildir_flags("400.d.host:2,F") == CLIF_FLAG_FLAGGED);
		CHECK(clif_maildir_flags("100.a.host") == 0);
	}

	struct clif_raw raw;
	char id[64];
	CHECK(clif_maildir_raw(box, "100.a.host", 0, &raw) == 0);
	CHECK(clif_raw_field(&raw, "Message-ID", id, sizeof id) == 0);
	CHECK(strcmp(id, "<a@example.org>") == 0);
	clif_raw_free(&raw);
	CHECK(clif_maildir_raw(box, "300.c.host:2,", 0, &raw) == 0);
	CHECK(strcmp(raw.bytes, "Subject: moved\n") == 0);
	clif_raw_free(&raw);
	errno = 0;
	CHECK(clif_maildir_raw(box, "../tmp/x", 0, &raw) == -1 && errno == EINVAL);
	errno = 0;
	CHECK(clif_maildir_raw(box, "link", 0, &raw) == -1 && errno == ELOOP);
	errno = 0;
	CHECK(clif_maildir_raw(box, "999.gone", 0, &raw) == -1 && errno == ENOENT);
	clif_maildir_list_free(&list);
	CHECK(list.messages == NULL && list.count == 0);
}

static struct clif_snapshot snapshot_of(const struct clif_maildir_list *list,
                                        struct clif_mailbox *box,
                                        struct clif_account *account)
{
	*box = (struct clif_mailbox){ .id = ".", .label = "INBOX",
	                             .messages = list->messages,
	                             .message_count = list->count };
	*account = (struct clif_account){ .id = "fixture", .label = "fixture",
	                                 .mailboxes = box, .mailbox_count = 1 };
	return (struct clif_snapshot){ .accounts = account, .account_count = 1 };
}

/* mbsync moves new/ mail to cur/ and changes flags by renaming. The cursor
 * and marks key off the name before ":2,", so they stay put. */
static void test_rescan(int box)
{
	struct clif_maildir_list before, after;
	struct clif_mailbox b1, b2;
	struct clif_account a1, a2;
	struct clif_state state = { 0 };

	CHECK(clif_maildir_scan(box, 0, &before) == 0);
	struct clif_snapshot s1 = snapshot_of(&before, &b1, &a1);
	CHECK(clif_state_reconcile(&state, &s1) == 0);
	CHECK(clif_state_set_cursor(&state, &s1, "100.a.host") == 0);
	CHECK(clif_state_set_mark(&state, &s1, "200.b.host:2,S", true) == 0);

	move("new/100.a.host", "cur/100.a.host:2,S");
	move("cur/200.b.host:2,S", "cur/200.b.host:2,RS");
	put("new/050.z.host", "Subject: newer arrival sorts first\n\n");

	CHECK(clif_maildir_scan(box, 0, &after) == 0);
	struct clif_snapshot s2 = snapshot_of(&after, &b2, &a2);
	CHECK(after.count == before.count + 1);
	CHECK(clif_state_reconcile(&state, &s2) == 0);
	CHECK(clif_state_at_cursor(&state, "100.a.host:2,S"));
	CHECK(clif_state_is_marked(&state, "200.b.host:2,RS"));
	CHECK(!clif_state_is_marked(&state, "050.z.host"));
	CHECK(find(&after, "100.a.host:2,S") != NULL);
	const struct clif_message *moved = find(&after, "100.a.host:2,S");
	CHECK(moved && moved->label[0] == ' ' && moved->label[1] == ' ');

	/* The same raw bytes are found under the new name. */
	struct clif_raw raw;
	char id[64];
	CHECK(clif_maildir_raw(box, "100.a.host:2,S", 0, &raw) == 0);
	CHECK(clif_raw_field(&raw, "Message-ID", id, sizeof id) == 0);
	CHECK(strcmp(id, "<a@example.org>") == 0);
	clif_raw_free(&raw);

	clif_state_free(&state);
	clif_maildir_list_free(&before);
	clif_maildir_list_free(&after);
}

static void test_describe(int rootfd)
{
	struct clif_maildir_list list = { 0 };
	char path[256];

	mkbox(".Described");
	put(".Described/new/1764400000.M1.host",
	    "From: Ana Lima <ana@example.org>\n"
	    "Subject: Hello\n"
	    "Date: Fri, 2 Jan 2026 10:00:00 +0000\n\nbody\n");
	put(".Described/cur/1764403600.M2.host:2,S",
	    "From: bare@example.org\n"
	    "Subject: =?utf-8?q?Caf=C3=A9_=1B[2J?=\n\n");
	put(".Described/cur/1764405000.M4.host:2,S",
	    "From: =?utf-8?b?5by15YGJ5by15YGJ5by15YGJ5by15YGJ5by15YGJ5by15YGJ?= "
	    "<w@example.org>\nSubject: wide\n"
	    "Date: not a date\n\n");
	put(".Described/cur/1764407200.M3.host:2,S", "Subject: locked\n\n");
	put(".Described/cur/nodate.host:2,S", "X-Nothing: here\n\n");
	snprintf(path, sizeof path, "%s/.Described/cur/1764407200.M3.host:2,S",
	         root);
	CHECK(chmod(path, 0) == 0);

	int fd = clif_maildir_open(rootfd, ".Described");
	CHECK(fd >= 0);
	if (fd < 0)
		return;
	CHECK(clif_maildir_scan(fd, CLIF_SCAN_DESCRIBE, &list) == 0);
	CHECK(list.count == 5);
	if (list.count == 5) {
		CHECK(strcmp(list.messages[0].label,
		             "N  2026-01-02  Ana Lima              Hello") == 0);
		/* No Date: the delivery time in the name. An escape inside an
		 * encoded word is shown as U+FFFD. */
		CHECK(strcmp(list.messages[1].label,
		             "   2025-11-29  bare@example.org      Caf\xc3\xa9 "
		             "\xef\xbf\xbd[2J") == 0);
		/* A bad Date also falls back; wide names fit 20 cells. */
		CHECK(strcmp(list.messages[2].label,
		             "   2025-11-29  \xe5\xbc\xb5\xe5\x81\x89\xe5\xbc\xb5"
		             "\xe5\x81\x89\xe5\xbc\xb5\xe5\x81\x89\xe5\xbc\xb5"
		             "\xe5\x81\x89\xe5\xbc\xb5\xe5\x81\x89  wide") == 0);
		/* Unreadable: the size-and-key label (root reads it anyway). */
		if (geteuid() != 0)
			CHECK(strcmp(list.messages[3].label,
			             "     17B  1764407200.M3.host") == 0);
		CHECK(strcmp(list.messages[4].label,
		             "   ----------                        (no subject)") == 0);
	}
	clif_maildir_list_free(&list);

	/* Without the option the labels stay size and key. */
	CHECK(clif_maildir_scan(fd, 0, &list) == 0);
	CHECK(list.count == 5 &&
	      strcmp(list.messages[0].label, "N    91B  1764400000.M1.host") == 0);

	/* Describe only a window: other rows keep size/key labels. */
	CHECK(clif_maildir_describe(fd, list.messages, list.count, 0, 1) == 0);
	CHECK(strcmp(list.messages[0].label,
	             "N  2026-01-02  Ana Lima              Hello") == 0);
	CHECK(strstr(list.messages[1].label, "1764403600.M2.host") != NULL);
	clif_maildir_list_free(&list);
	CHECK(chmod(path, 0600) == 0);
	close(fd);
}

static void test_empty(int rootfd)
{
	struct clif_maildir_list list = { 0 };
	mkbox(".Empty");
	int fd = clif_maildir_open(rootfd, ".Empty");
	CHECK(fd >= 0);
	if (fd < 0)
		return;
	CHECK(clif_maildir_scan(fd, 0, &list) == 0);
	CHECK(list.count == 0 && list.messages == NULL && list.skipped == 0);
	clif_maildir_list_free(&list);
	close(fd);
}

static int rename_fail_count;
static int rename_fail_after;

static int failing_renameat(int olddirfd, const char *oldpath, int newdirfd,
                            const char *newpath)
{
	(void)olddirfd;
	(void)oldpath;
	(void)newdirfd;
	(void)newpath;
	if (rename_fail_count++ >= rename_fail_after) {
		errno = EIO;
		return -1;
	}
	return renameat(olddirfd, oldpath, newdirfd, newpath);
}

static void test_flags(int rootfd)
{
	char path[256], newname[CLIF_MAILDIR_NAME_MAX];
	struct stat st;

	mkbox(".Flags");
	put(".Flags/new/500.e.host", "Subject: fresh\n\n");
	put(".Flags/cur/600.f.host:2,RS", "Subject: replied seen\n\n");
	put(".Flags/cur/700.g.host:2,FS", "Subject: flagged seen\n\n");
	put(".Flags/cur/800.h.host:2,F", "Subject: flagged unread\n\n");

	int fd = clif_maildir_open(rootfd, ".Flags");
	CHECK(fd >= 0);
	if (fd < 0)
		return;

	/* new/ → cur/:2,S when marking Seen. */
	CHECK(clif_maildir_set_flags(fd, "500.e.host", CLIF_FLAG_SEEN, 0,
	                             newname, sizeof newname) == 0);
	CHECK(strcmp(newname, "500.e.host:2,S") == 0);
	snprintf(path, sizeof path, "%s/.Flags/cur/500.e.host:2,S", root);
	CHECK(stat(path, &st) == 0);
	snprintf(path, sizeof path, "%s/.Flags/new/500.e.host", root);
	CHECK(stat(path, &st) < 0 && errno == ENOENT);

	/* Clearing Seen keeps Replied (RS → R). */
	CHECK(clif_maildir_set_flags(fd, "600.f.host:2,RS", 0, CLIF_FLAG_SEEN,
	                             newname, sizeof newname) == 0);
	CHECK(strcmp(newname, "600.f.host:2,R") == 0);
	CHECK(clif_maildir_flags(newname) == CLIF_FLAG_REPLIED);

	/* Flagged toggles preserve Seen (FS ↔ S). */
	CHECK(clif_maildir_set_flags(fd, "700.g.host:2,FS", 0, CLIF_FLAG_FLAGGED,
	                             newname, sizeof newname) == 0);
	CHECK(strcmp(newname, "700.g.host:2,S") == 0);
	CHECK(clif_maildir_set_flags(fd, "700.g.host:2,S", CLIF_FLAG_FLAGGED, 0,
	                             newname, sizeof newname) == 0);
	CHECK(strcmp(newname, "700.g.host:2,FS") == 0);

	/* Unchanged name is a no-op success. */
	CHECK(clif_maildir_set_flags(fd, "700.g.host:2,FS", CLIF_FLAG_FLAGGED, 0,
	                             newname, sizeof newname) == 0);
	CHECK(strcmp(newname, "700.g.host:2,FS") == 0);

	/* Collision: target exists → EEXIST, source kept. */
	put(".Flags/cur/800.h.host:2,FS", "collider\n");
	errno = 0;
	CHECK(clif_maildir_set_flags(fd, "800.h.host:2,F", CLIF_FLAG_SEEN, 0,
	                             newname, sizeof newname) == -1 &&
	      errno == EEXIST);
	snprintf(path, sizeof path, "%s/.Flags/cur/800.h.host:2,F", root);
	CHECK(stat(path, &st) == 0);

	/* Escapes and unsafe names are refused. */
	errno = 0;
	CHECK(clif_maildir_set_flags(fd, "../tmp/x", CLIF_FLAG_SEEN, 0,
	                             newname, sizeof newname) == -1 &&
	      errno == EINVAL);
	errno = 0;
	CHECK(clif_maildir_set_flags(fd, "bad name", CLIF_FLAG_SEEN, 0,
	                             newname, sizeof newname) == -1 &&
	      errno == EINVAL);

	/* Injected rename failure leaves the original file. */
	put(".Flags/cur/900.i.host:2,S", "inject\n");
	rename_fail_count = 0;
	rename_fail_after = 0;
	clif_maildir_renameat_hook = failing_renameat;
	errno = 0;
	CHECK(clif_maildir_set_flags(fd, "900.i.host:2,S", 0, CLIF_FLAG_SEEN,
	                             newname, sizeof newname) == -1 &&
	      errno == EIO);
	clif_maildir_renameat_hook = NULL;
	snprintf(path, sizeof path, "%s/.Flags/cur/900.i.host:2,S", root);
	CHECK(stat(path, &st) == 0);
	snprintf(path, sizeof path, "%s/.Flags/cur/900.i.host:2,", root);
	CHECK(stat(path, &st) < 0 && errno == ENOENT);

	close(fd);
}

int main(void)
{
	setenv("TZ", "UTC", 1);
	tzset();
	snprintf(root, sizeof root, "/tmp/tam-clif-maildir-XXXXXX");
	if (!mkdtemp(root)) {
		perror("mkdtemp");
		return 1;
	}
	mkbox(".");
	int rootfd = clif_maildir_open_root(root);
	CHECK(rootfd >= 0);
	if (rootfd >= 0) {
		test_open(rootfd);
		int box = clif_maildir_open(rootfd, ".");
		CHECK(box >= 0);
		if (box >= 0) {
			test_scan(box);
			test_rescan(box);
			close(box);
		}
		test_empty(rootfd);
		test_describe(rootfd);
		test_flags(rootfd);
		close(rootfd);
	}
	int tmp = open("/tmp", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	if (tmp < 0 || tam_fs_remove_tree(tmp, root + 5) != 0) {
		perror(root);
		failures++;
	}
	if (tmp >= 0)
		close(tmp);
	if (failures != 0) {
		fprintf(stderr, "test_maildir: %d failure(s)\n", failures);
		return 1;
	}
	printf("test_maildir: open, scan, describe window, flags, raw lookup "
	       "and rescan identity passed\n");
	return 0;
}
