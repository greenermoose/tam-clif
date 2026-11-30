/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "maildir.h"

#include <dirent.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <tam.h>
#include <unistd.h>

int clif_maildir_open_root(const char *value)
{
	for (const unsigned char *p = (const unsigned char *)value; *p; p++) {
		if (*p < 0x20 || *p == 0x7f) {
			errno = EINVAL;
			return -1;
		}
	}
	char *path = NULL;
	if (value[0] == '/') {
		path = strdup(value);
	} else if (strncmp(value, "~/", 2) == 0) {
		const char *home = getenv("HOME");
		if (home && home[0] == '/')
			path = tam_path_join(home, value + 2);
		else
			errno = EINVAL;
	} else {
		errno = EINVAL;
	}
	if (!path)
		return -1;

	char *rest = path;
	char *part = strtok_r(rest, "/", &rest);
	int fd = -1;
	if (!part) {
		errno = EINVAL;
		goto done;
	}
	fd = open("/", CLIF_DIR_FLAGS);
	while (fd >= 0 && part) {
		int child = -1;
		if (strcmp(part, ".") == 0 || strcmp(part, "..") == 0)
			errno = EINVAL;
		else
			child = openat(fd, part, CLIF_DIR_FLAGS);
		int saved = errno;
		close(fd);
		errno = saved;
		fd = child;
		part = strtok_r(NULL, "/", &rest);
	}
done:
	free(path);
	return fd;
}

/* Inspect every marker, even if one is missing, so an incomplete mailbox
 * cannot conceal an unsafe marker. */
int clif_maildir_is_mailbox(int fd, dev_t device)
{
	static const char *const markers[] = { "cur", "new", "tmp" };
	bool complete = true;
	for (size_t i = 0; i < sizeof markers / sizeof markers[0]; i++) {
		int child = openat(fd, markers[i], CLIF_DIR_FLAGS);
		if (child < 0) {
			if (errno != ENOENT)
				return -1;
			complete = false;
			continue;
		}
		struct stat st;
		int rc = fstat(child, &st);
		int saved = errno;
		close(child);
		if (rc < 0 || st.st_dev != device) {
			errno = rc < 0 ? saved : EXDEV;
			return -1;
		}
	}
	return complete ? 1 : 0;
}

int clif_maildir_open(int rootfd, const char *id)
{
	struct stat root, box;
	if (strcmp(id, ".") != 0 &&
	    (id[0] != '.' || strcmp(id, "..") == 0 || strchr(id, '/'))) {
		errno = EINVAL;
		return -1;
	}
	if (fstat(rootfd, &root) < 0)
		return -1;
	int fd = openat(rootfd, id, CLIF_DIR_FLAGS);
	if (fd < 0)
		return -1;
	int rc = fstat(fd, &box);
	if (rc == 0 && box.st_dev != root.st_dev) {
		errno = EXDEV;
		rc = -1;
	}
	if (rc == 0) {
		rc = clif_maildir_is_mailbox(fd, root.st_dev);
		if (rc == 0) {
			errno = ENOENT;
			rc = -1;
		}
	}
	if (rc < 0) {
		int saved = errno;
		close(fd);
		errno = saved;
		return -1;
	}
	return fd;
}

struct entry {
	char *name;
	size_t key;	/* bytes before ":2," */
	bool is_new;
	off_t size;
};

struct entries {
	struct entry *items;
	size_t count;
	size_t capacity;
	size_t skipped;
};

static size_t key_length(const char *name)
{
	const char *flags = strstr(name, ":2,");

	return flags ? (size_t)(flags - name) : strlen(name);
}

/* Maildir writers use printable ASCII names. Anything else is not shown. */
static bool safe_name(const char *name)
{
	for (const unsigned char *p = (const unsigned char *)name; *p; p++)
		if (*p <= 0x20 || *p >= 0x7f)
			return false;
	return name[0] != '.' && key_length(name) > 0;
}

static int list_dir(int mailboxfd, dev_t device, const char *sub, bool is_new,
                    struct entries *list)
{
	int fd = openat(mailboxfd, sub, CLIF_DIR_FLAGS);
	if (fd < 0)
		return -1;
	struct stat st;
	int bad = fstat(fd, &st) < 0 ? errno : st.st_dev != device ? EXDEV : 0;
	if (bad) {
		close(fd);
		errno = bad;
		return -1;
	}
	DIR *dir = fdopendir(fd);
	if (!dir) {
		int saved = errno;
		close(fd);
		errno = saved;
		return -1;
	}

	int rc = 0;
	for (;;) {
		errno = 0;
		struct dirent *d = readdir(dir);
		if (!d) {
			rc = errno ? -1 : 0;
			break;
		}
		if (d->d_name[0] == '.')
			continue;	/* ".", ".." and hidden files */
		if (!safe_name(d->d_name)) {
			list->skipped++;
			continue;
		}
		if (fstatat(dirfd(dir), d->d_name, &st, AT_SYMLINK_NOFOLLOW) < 0) {
			if (errno == ENOENT)
				continue;	/* moved since the listing */
			rc = -1;
			break;
		}
		if (!S_ISREG(st.st_mode)) {
			list->skipped++;
			continue;
		}
		if (list->count == CLIF_MAILDIR_MESSAGES_MAX) {
			errno = EFBIG;
			rc = -1;
			break;
		}
		if (list->count == list->capacity) {
			size_t capacity = list->capacity ? list->capacity * 2 : 64;
			struct entry *items = tam_reallocarray(list->items, capacity,
			                                       sizeof *items);
			if (!items) {
				rc = -1;
				break;
			}
			list->items = items;
			list->capacity = capacity;
		}
		char *name = strdup(d->d_name);
		if (!name) {
			rc = -1;
			break;
		}
		list->items[list->count++] = (struct entry){
			.name = name, .key = key_length(name), .is_new = is_new,
			.size = st.st_size,
		};
	}
	int saved = errno;
	closedir(dir);
	errno = saved;
	return rc;
}

static int compare_entries(const void *pa, const void *pb)
{
	const struct entry *a = pa, *b = pb;
	size_t n = a->key < b->key ? a->key : b->key;
	int c = memcmp(a->name, b->name, n);
	if (c != 0)
		return c;
	if (a->key != b->key)
		return a->key < b->key ? -1 : 1;
	if (a->is_new != b->is_new)
		return a->is_new ? 1 : -1;	/* cur/ before new/ */
	return strcmp(a->name, b->name);
}

static void format_size(char out[24], off_t size)
{
	static const char units[] = "BKMGT";
	unsigned long long n = size > 0 ? (unsigned long long)size : 0;
	size_t u = 0;
	unsigned long long tenths = 0;

	while (n >= 1024 && u + 1 < sizeof units - 1) {
		tenths = (n % 1024) * 10 / 1024;
		n /= 1024;
		u++;
	}
	if (u > 0 && n < 10)
		snprintf(out, 24, "%llu.%llu%c", n, tenths, units[u]);
	else
		snprintf(out, 24, "%4llu%c", n, units[u]);
}

static char *message_label(const struct entry *e)
{
	char size[24];
	format_size(size, e->size);
	size_t cells = strlen(size) > 5 ? strlen(size) : 5;
	size_t len = 2 + cells + 2 + e->key + 1;
	char *label = malloc(len);
	if (label)
		snprintf(label, len, "%c %5s  %.*s", e->is_new ? 'N' : ' ', size,
		         (int)e->key, e->name);
	return label;
}

void clif_maildir_free_messages(const struct clif_message *messages,
                                size_t count)
{
	for (size_t i = 0; i < count; i++) {
		free((char *)messages[i].filename);
		free((char *)messages[i].label);
	}
	free((void *)messages);
}

void clif_maildir_list_free(struct clif_maildir_list *list)
{
	clif_maildir_free_messages(list->messages, list->count);
	*list = (struct clif_maildir_list){ 0 };
}

int clif_maildir_scan(int mailboxfd, struct clif_maildir_list *out)
{
	struct entries list = { 0 };
	struct clif_message *messages = NULL;
	size_t count = 0;
	struct stat st;
	int rc = fstat(mailboxfd, &st);

	if (rc == 0)
		rc = list_dir(mailboxfd, st.st_dev, "new", true, &list);
	if (rc == 0)
		rc = list_dir(mailboxfd, st.st_dev, "cur", false, &list);
	if (rc == 0 && list.count > 0) {
		qsort(list.items, list.count, sizeof *list.items, compare_entries);
		messages = calloc(list.count, sizeof *messages);
		if (!messages)
			rc = -1;
	}
	for (size_t i = 0; rc == 0 && i < list.count; i++) {
		struct entry *e = &list.items[i];
		const char *kept = count > 0 ? messages[count - 1].filename : NULL;
		if (kept && key_length(kept) == e->key &&
		    memcmp(kept, e->name, e->key) == 0) {
			list.skipped++;	/* same key twice: keep the first */
			continue;
		}
		char *label = message_label(e);
		if (!label) {
			rc = -1;
			break;
		}
		messages[count++] = (struct clif_message){ .filename = e->name,
		                                           .label = label };
		e->name = NULL;
	}

	int saved = errno;
	for (size_t i = 0; i < list.count; i++)
		free(list.items[i].name);
	free(list.items);
	if (rc < 0) {
		clif_maildir_free_messages(messages, count);
		errno = saved;
		return -1;
	}
	*out = (struct clif_maildir_list){ .messages = messages, .count = count,
	                                   .skipped = list.skipped };
	return 0;
}

int clif_maildir_raw(int mailboxfd, const char *filename, size_t cap,
                     struct clif_raw *out)
{
	static const char *const subs[] = { "cur", "new" };

	if (!safe_name(filename)) {
		errno = EINVAL;
		return -1;
	}
	for (size_t i = 0; i < sizeof subs / sizeof subs[0]; i++) {
		int fd = openat(mailboxfd, subs[i], CLIF_DIR_FLAGS);
		if (fd < 0)
			return -1;
		int rc = clif_raw_load(fd, filename, cap, out);
		int saved = errno;
		close(fd);
		if (rc == 0 || saved != ENOENT) {
			errno = saved;
			return rc;
		}
	}
	errno = ENOENT;
	return -1;
}
