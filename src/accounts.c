/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "accounts.h"
#include "config.h"
#include "maildir.h"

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

void clif_accounts_free(struct clif_snapshot *snapshot)
{
	for (size_t i = 0; i < snapshot->account_count; i++) {
		const struct clif_account *account = &snapshot->accounts[i];
		for (size_t j = 0; j < account->mailbox_count; j++) {
			clif_maildir_free_messages(account->mailboxes[j].messages,
			                           account->mailboxes[j].message_count);
			free((char *)account->mailboxes[j].id);
			free((char *)account->mailboxes[j].label);
		}
		free((void *)account->mailboxes);
		free((char *)account->id);
		free((char *)account->maildir);
	}
	free((void *)snapshot->accounts);
	*snapshot = (struct clif_snapshot){ 0 };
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
	int fd = openat(entry->dirfd, entry->name, CLIF_DIR_FLAGS);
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
			rc = clif_maildir_is_mailbox(fd, scan->device);
		}
	}
	int saved = errno;
	close(fd);
	errno = saved;
	if (rc < 0 || (rc == 1 && append_folder(scan, entry->name) < 0))
		return -1;
	return TAM_WALK_SKIP;
}

/* Find the folders under a root. With `messages`, also list INBOX, which is
 * the root itself, while the root is still pinned. */
static int discover(struct clif_account *account, const char *value,
                    bool messages)
{
	int fd = clif_maildir_open_root(value);
	if (fd < 0)
		return -1;
	struct folder_scan scan = { 0 };
	struct stat st;
	int rc = fstat(fd, &st);
	if (rc == 0) {
		scan.device = st.st_dev;
		rc = clif_maildir_is_mailbox(fd, st.st_dev);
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
		struct clif_maildir_list inbox;
		if (rc == 0 && messages && clif_maildir_scan(fd, CLIF_SCAN_DESCRIBE, &inbox) == 0) {
			scan.folders[0].messages = inbox.messages;
			scan.folders[0].message_count = inbox.count;
		} else if (rc == 0 && messages) {
			rc = -1;
		}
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
	else if (discover(p->current, value, p->snapshot.account_count == 1) < 0) {
		snprintf(p->detail, sizeof p->detail, "'maildir': %s", strerror(errno));
		p->problem = p->detail;
	} else {
		char *path = strdup(value);
		if (!path)
			p->problem = "out of memory";
		else
			p->current->maildir = path;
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

int clif_accounts_refresh_mailbox(struct clif_snapshot *snapshot,
                                  const char *account_id,
                                  const char *mailbox_id)
{
	if (!snapshot || !account_id || !mailbox_id)
		return -1;

	struct clif_account *account = NULL;
	for (size_t i = 0; i < snapshot->account_count; i++) {
		if (strcmp(snapshot->accounts[i].id, account_id) == 0) {
			account = (struct clif_account *)&snapshot->accounts[i];
			break;
		}
	}
	if (!account || !account->maildir) {
		errno = ENOENT;
		return -1;
	}

	struct clif_mailbox *box = NULL;
	for (size_t i = 0; i < account->mailbox_count; i++) {
		if (strcmp(account->mailboxes[i].id, mailbox_id) == 0) {
			box = (struct clif_mailbox *)&account->mailboxes[i];
			break;
		}
	}
	if (!box) {
		errno = ENOENT;
		return -1;
	}

	int rootfd = clif_maildir_open_root(account->maildir);
	if (rootfd < 0)
		return -1;
	int boxfd = clif_maildir_open(rootfd, mailbox_id);
	int saved = errno;
	close(rootfd);
	errno = saved;
	if (boxfd < 0)
		return -1;

	unsigned opts = strcmp(mailbox_id, ".") == 0 ? CLIF_SCAN_DESCRIBE : 0;
	struct clif_maildir_list list;
	int rc = clif_maildir_scan(boxfd, opts, &list);
	saved = errno;
	close(boxfd);
	errno = saved;
	if (rc < 0)
		return -1;

	clif_maildir_free_messages(box->messages, box->message_count);
	box->messages = list.messages;
	box->message_count = list.count;
	return 0;
}
