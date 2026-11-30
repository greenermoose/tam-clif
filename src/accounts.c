/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "accounts.h"
#include "config.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <tam.h>
#include <tam_uni.h>
#include <unistd.h>

#define ACCOUNT_NAME_MAX 64
#define DIR_FLAGS (O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC)

void clif_accounts_free(struct clif_snapshot *snapshot)
{
	for (size_t i = 0; i < snapshot->account_count; i++) {
		const struct clif_account *account = &snapshot->accounts[i];
		for (size_t j = 0; j < account->mailbox_count; j++) {
			free((char *)account->mailboxes[j].id);
			free((char *)account->mailboxes[j].label);
		}
		free((void *)account->mailboxes);
		free((char *)account->id);
	}
	free((void *)snapshot->accounts);
	*snapshot = (struct clif_snapshot){ 0 };
}

static int open_root(const char *value)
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
	fd = open("/", DIR_FLAGS);
	while (fd >= 0 && part) {
		int child = -1;
		if (strcmp(part, ".") == 0 || strcmp(part, "..") == 0)
			errno = EINVAL;
		else
			child = openat(fd, part, DIR_FLAGS);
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

/* 1 for a complete mailbox, 0 for an incomplete directory, -1 for an
 * unsafe or inaccessible component. Inspect every marker, even if one is
 * missing, so an incomplete mailbox cannot conceal an unsafe marker. */
static int mailbox_at(int fd, dev_t device)
{
	static const char *const markers[] = { "cur", "new", "tmp" };
	bool complete = true;
	for (size_t i = 0; i < sizeof markers / sizeof markers[0]; i++) {
		int child = openat(fd, markers[i], DIR_FLAGS);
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

static char *folder_label(const char *name)
{
	if (strcmp(name, ".") == 0)
		return strdup("INBOX");
	const char *p = name + 1;
	size_t len = strlen(p);
	char *label = malloc(len + 1);
	if (!label)
		return NULL;
	char *out = label;
	while (len > 0) {
		uint32_t cp;
		size_t n = tam_utf8_decode(p, len, &cp);
		if (cp == '.') {
			*out++ = '/';
		} else if (cp < 0x20 || (cp >= 0x7f && cp <= 0x9f) ||
		           (cp >= 0x2028 && cp <= 0x202e) ||
		           (cp >= 0x2066 && cp <= 0x2069) ||
		           (n == 1 && (unsigned char)*p >= 0x80)) {
			*out++ = '?';
		} else {
			memcpy(out, p, n);
			out += n;
		}
		p += n;
		len -= n;
	}
	*out = '\0';
	return label;
}

struct folder_scan {
	struct clif_mailbox *folders;
	size_t count;
	size_t capacity;
	dev_t device;
};

static int append_folder(struct folder_scan *scan, const char *name)
{
	if (scan->count == scan->capacity) {
		size_t capacity = scan->capacity ? scan->capacity * 2 : 8;
		struct clif_mailbox *folders = tam_reallocarray(scan->folders,
		                                             capacity, sizeof *folders);
		if (!folders)
			return -1;
		scan->folders = folders;
		scan->capacity = capacity;
	}
	char *id = strdup(name);
	char *label = folder_label(name);
	if (!id || !label) {
		free(id);
		free(label);
		errno = ENOMEM;
		return -1;
	}
	scan->folders[scan->count++] = (struct clif_mailbox){ .id = id, .label = label };
	return 0;
}

static int visit_folder(const tam_walk_entry_t *entry, void *user)
{
	struct folder_scan *scan = user;
	if (entry->name[0] != '.')
		return TAM_WALK_SKIP;
	if (S_ISLNK(entry->st->st_mode)) {
		errno = ELOOP;
		return -1;
	}
	if (!S_ISDIR(entry->st->st_mode))
		return TAM_WALK_SKIP;
	int fd = openat(entry->dirfd, entry->name, DIR_FLAGS);
	if (fd < 0)
		return errno == ENOENT ? TAM_WALK_SKIP : -1;
	struct stat st;
	int rc = fstat(fd, &st);
	if (rc == 0) {
		if (st.st_dev != scan->device || st.st_ino != entry->st->st_ino ||
		    st.st_dev != entry->st->st_dev) {
			errno = ESTALE;
			rc = -1;
		} else {
			rc = mailbox_at(fd, scan->device);
		}
	}
	int saved = errno;
	close(fd);
	errno = saved;
	if (rc < 0 || (rc == 1 && append_folder(scan, entry->name) < 0))
		return -1;
	return TAM_WALK_SKIP;
}

static int discover(struct clif_account *account, const char *value)
{
	int fd = open_root(value);
	if (fd < 0)
		return -1;
	struct folder_scan scan = { 0 };
	struct stat st;
	int rc = fstat(fd, &st);
	if (rc == 0) {
		scan.device = st.st_dev;
		rc = mailbox_at(fd, st.st_dev);
		if (rc == 0) {
			errno = ENOENT;
			rc = -1;
		}
	}
	if (rc > 0 && append_folder(&scan, ".") == 0) {
		/* tam_fs_walk opens a path. Reopen the pinned directory through
		 * procfs instead of resolving the configured pathname again. */
		char pinned[64];
		snprintf(pinned, sizeof pinned, "/proc/self/fd/%d", fd);
		rc = tam_fs_walk(pinned, 0, visit_folder, &scan);
	} else {
		rc = -1;
	}
	int saved = errno;
	close(fd);
	account->mailboxes = scan.folders;
	account->mailbox_count = scan.count;
	errno = saved;
	return rc;
}

struct account_parser {
	struct clif_snapshot snapshot;
	struct clif_account *current;
	size_t section_line;
	const char *problem;
	char detail[160];
};

static bool valid_name(const char *name)
{
	if (!*name || *name == '.' || strlen(name) > ACCOUNT_NAME_MAX)
		return false;
	return name[strspn(name, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz"
	                   "0123456789@._+-")] == '\0';
}

static int start_account(struct account_parser *p, char *header, size_t line)
{
	char *end = strchr(header, ']');
	if (!end || end[1] || strncmp(header, "[account.", 9) != 0) {
		p->problem = "expected an [account.<name>] section";
		return -1;
	}
	*end = '\0';
	const char *name = header + 9;
	if (!valid_name(name)) {
		p->problem = "invalid account name";
		return -1;
	}
	for (size_t i = 0; i < p->snapshot.account_count; i++) {
		if (strcmp(name, p->snapshot.accounts[i].id) == 0) {
			p->problem = "account section is given twice";
			return -1;
		}
	}
	char *id = strdup(name);
	if (!id) {
		p->problem = "out of memory";
		return -1;
	}
	struct clif_account *accounts = tam_reallocarray((void *)p->snapshot.accounts,
	                                 p->snapshot.account_count + 1, sizeof *accounts);
	if (!accounts) {
		free(id);
		p->problem = "out of memory";
		return -1;
	}
	p->snapshot.accounts = accounts;
	p->current = &accounts[p->snapshot.account_count++];
	*p->current = (struct clif_account){ .id = id, .label = id };
	p->section_line = line;
	return 0;
}

static int account_key(void *user, const char *section, const char *key,
                       const char *value)
{
	struct account_parser *p = user;
	(void)section;
	if (!p->current)
		p->problem = "key outside an account section";
	else if (strcmp(key, "maildir") != 0)
		p->problem = "unknown account key (expected 'maildir')";
	else if (p->current->mailbox_count != 0)
		p->problem = "'maildir' is given twice";
	else if (discover(p->current, value) < 0) {
		snprintf(p->detail, sizeof p->detail, "'maildir': %s", strerror(errno));
		p->problem = p->detail;
	}
	return p->problem != NULL;
}

int clif_accounts_load(const char *path, struct clif_snapshot *out,
                       char *err, size_t errlen)
{
	size_t len;
	char *text = tam_fs_read(path, CLIF_CONFIG_MAX, &len);
	if (!text) {
		if (errno == ENOENT) {
			*out = (struct clif_snapshot){ 0 };
			return 0;
		}
		snprintf(err, errlen, "%s: %s", path, strerror(errno));
		return -1;
	}

	struct account_parser p = { 0 };
	size_t line = 1;
	for (char *start = text; start < text + len; line++) {
		char *next = memchr(start, '\n', (size_t)(text + len - start));
		char *end = next ? next : text + len;
		if (memchr(start, '\0', (size_t)(end - start))) {
			p.problem = "contains a NUL byte";
			goto fail;
		}
		*end = '\0';
		start += strspn(start, " \t\r\v\f");
		while (end > start && strchr(" \t\r\v\f", end[-1]))
			*--end = '\0';
		if (*start == '[') {
			if (p.current && p.current->mailbox_count == 0)
				goto missing;
			if (start_account(&p, start, line) < 0)
				goto fail;
		} else if (tam_ini_parse_string(start, account_key, &p) != 0) {
			if (!p.problem)
				p.problem = "expected a key = value line";
			goto fail;
		}
		start = next ? next + 1 : text + len;
	}
	if (p.current && p.current->mailbox_count == 0)
		goto missing;
	free(text);
	*out = p.snapshot;
	return 0;

missing:
	line = p.section_line;
	p.problem = "account needs a 'maildir' key";
fail:
	snprintf(err, errlen, "%s: line %zu: %s", path, line, p.problem);
	clif_accounts_free(&p.snapshot);
	free(text);
	return -1;
}

int clif_accounts_load_default(struct clif_snapshot *out, char *err,
                               size_t errlen)
{
	char *path = tam_xdg_path(TAM_XDG_CONFIG, "tam-clif", "accounts.ini", false);
	if (!path) {
		snprintf(err, errlen, "cannot determine the accounts.ini path");
		return -1;
	}
	int rc = clif_accounts_load(path, out, err, errlen);
	free(path);
	return rc;
}
