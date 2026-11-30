/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "maildir.h"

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

	CHECK(clif_maildir_scan(box, &list) == 0);
	CHECK(list.count == 4);
	/* bad name, empty key, link, dir and the stale new/ copy. */
	CHECK(list.skipped == 5);
	if (list.count == 4) {
		CHECK(strcmp(list.messages[0].filename, "100.a.host") == 0);
		CHECK(strcmp(list.messages[1].filename, "200.b.host:2,S") == 0);
		CHECK(strcmp(list.messages[2].filename, "300.c.host:2,") == 0);
		CHECK(strcmp(list.messages[3].filename, "400.d.host:2,F") == 0);
		CHECK(strcmp(list.messages[0].label, "N   31B  100.a.host") == 0);
		CHECK(strcmp(list.messages[2].label, "    16B  300.c.host") == 0);
		CHECK(strcmp(list.messages[3].label, "   1.5K  400.d.host") == 0);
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

	CHECK(clif_maildir_scan(box, &before) == 0);
	struct clif_snapshot s1 = snapshot_of(&before, &b1, &a1);
	CHECK(clif_state_reconcile(&state, &s1) == 0);
	CHECK(clif_state_set_cursor(&state, &s1, "100.a.host") == 0);
	CHECK(clif_state_set_mark(&state, &s1, "200.b.host:2,S", true) == 0);

	move("new/100.a.host", "cur/100.a.host:2,S");
	move("cur/200.b.host:2,S", "cur/200.b.host:2,RS");
	put("new/050.z.host", "Subject: newer arrival sorts first\n\n");

	CHECK(clif_maildir_scan(box, &after) == 0);
	struct clif_snapshot s2 = snapshot_of(&after, &b2, &a2);
	CHECK(after.count == before.count + 1);
	CHECK(clif_state_reconcile(&state, &s2) == 0);
	CHECK(clif_state_at_cursor(&state, "100.a.host:2,S"));
	CHECK(clif_state_is_marked(&state, "200.b.host:2,RS"));
	CHECK(!clif_state_is_marked(&state, "050.z.host"));
	CHECK(find(&after, "100.a.host:2,S") != NULL);
	const struct clif_message *moved = find(&after, "100.a.host:2,S");
	CHECK(moved && moved->label[0] == ' ');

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

static void test_empty(int rootfd)
{
	struct clif_maildir_list list = { 0 };
	mkbox(".Empty");
	int fd = clif_maildir_open(rootfd, ".Empty");
	CHECK(fd >= 0);
	if (fd < 0)
		return;
	CHECK(clif_maildir_scan(fd, &list) == 0);
	CHECK(list.count == 0 && list.messages == NULL && list.skipped == 0);
	clif_maildir_list_free(&list);
	close(fd);
}

int main(void)
{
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
	printf("test_maildir: open, scan, raw lookup and rescan identity passed\n");
	return 0;
}
