/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "server.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define LOCK_MS 5000

static const struct { unsigned flag; const char *name; } FLAGS[] = {
	{ MSG_SEEN, "\\Seen" }, { MSG_ANSWERED, "\\Answered" },
	{ MSG_FLAGGED, "\\Flagged" }, { MSG_DELETED, "\\Deleted" },
	{ MSG_DRAFT, "\\Draft" },
};

struct path {
	char s[4096];
};

static struct path at(const struct store *st, const char *fmt, ...)
	TAM_PRINTF(2, 3);

static struct path at(const struct store *st, const char *fmt, ...)
{
	struct path p;
	int n = snprintf(p.s, sizeof p.s, "%s/", st->root);
	va_list ap;
	va_start(ap, fmt);
	int m = vsnprintf(p.s + n, sizeof p.s - (size_t)n, fmt, ap);
	va_end(ap);
	if (m < 0 || (size_t)(n + m) >= sizeof p.s)
		die("path too long");
	return p;
}

static int lock(const struct store *st)
{
	int fd = tam_fs_lock(at(st, "lock").s, LOCK_MS);
	if (fd < 0)
		die("cannot lock the store");
	return fd;
}

static int write_file(const char *path, const char *data, size_t len)
{
	return tam_fs_write_atomic(path, data, len, 0, 0600) < 0 ? -1 : 0;
}

static uint32_t read_number(const char *path, uint32_t fallback)
{
	size_t len;
	uint64_t n;
	char *text = tam_fs_read(path, 64, &len);
	if (text == NULL)
		return fallback;
	int rc = tam_parse_u64(text, len, 10, TAM_PARSE_NEWLINE, &n);
	free(text);
	return rc == 0 && n > 0 && n <= UINT32_MAX ? (uint32_t)n : fallback;
}

static int write_number(const char *path, uint32_t n)
{
	char text[16];
	int len = snprintf(text, sizeof text, "%u\n", n);
	return write_file(path, text, (size_t)len);
}

bool store_open(struct store *st, const char *root)
{
	if (strlen(root) >= sizeof st->root) {
		errno = ENAMETOOLONG;
		return false;
	}
	strcpy(st->root, root);
	return tam_fs_mkdir_p(at(st, "imap/INBOX").s, 0700) &&
	       tam_fs_mkdir_p(at(st, "sent").s, 0700);
}

/* `accounts` holds "user secret" lines. Without it there is one account. */
bool store_login(const struct store *st, const char *user, const char *secret)
{
	size_t len;
	char *text = tam_fs_read(at(st, "accounts").s, MAX_LINE, &len);
	if (text == NULL)
		return strcmp(user, "you@example.org") == 0 &&
		       strcmp(secret, "made-up-password") == 0;
	bool ok = false;
	char *save = NULL;
	for (char *line = strtok_r(text, "\n", &save); line != NULL && !ok;
	     line = strtok_r(NULL, "\n", &save)) {
		char *space = strchr(line, ' ');
		if (space == NULL)
			continue;
		*space = '\0';
		ok = strcmp(user, line) == 0 && strcmp(secret, space + 1) == 0;
	}
	free(text);
	return ok;
}

/* A mailbox is a folder below imap/, so a name may not leave it. */
bool box_name(const char *raw, size_t len, char out[256])
{
	if (len == 0 || len > 200 || has_control(raw, len))
		return false;
	memcpy(out, raw, len);
	out[len] = '\0';
	if (word_is(raw, len, "INBOX"))
		strcpy(out, "INBOX");
	for (const char *part = out;;) {
		size_t n = strcspn(part, "/");
		if (n == 0 || part[0] == '.' ||
		    (n >= 4 && strncmp(part + n - 4, ".eml", 4) == 0))
			return false;
		if (part[n] == '\0')
			return true;
		part += n + 1;
	}
}

bool box_exists(const struct store *st, const char *name)
{
	struct stat sb;
	return lstat(at(st, "imap/%s", name).s, &sb) == 0 &&
	       S_ISDIR(sb.st_mode) &&
	       access(at(st, "imap/%s/noselect", name).s, F_OK) != 0;
}

static int by_uid(const void *a, const void *b)
{
	const struct msg *x = a, *y = b;
	return (x->uid > y->uid) - (x->uid < y->uid);
}

/* Called with the store locked. */
static int load(const struct store *st, const char *name, struct box *box)
{
	*box = (struct box){ 0 };
	if (!box_exists(st, name)) {
		errno = ENOENT;
		return -1;
	}
	snprintf(box->name, sizeof box->name, "%s", name);
	DIR *dir = opendir(at(st, "imap/%s", name).s);
	if (dir == NULL)
		return -1;
	tam_vec_t v = TAM_VEC_INIT(struct msg);
	uint32_t top = 0;
	for (struct dirent *e; (e = readdir(dir)) != NULL;) {
		uint64_t uid;
		size_t len = strlen(e->d_name);
		if (len < 5 || strcmp(e->d_name + len - 4, ".eml") != 0 ||
		    tam_parse_u64(e->d_name, len - 4, 10, 0, &uid) != 0 ||
		    uid == 0 || uid >= UINT32_MAX)
			continue;
		size_t flen;
		char *text = tam_fs_read(at(st, "imap/%s/%u.flags", name,
		                            (uint32_t)uid).s, 1024, &flen);
		struct msg m = { (uint32_t)uid,
		                 text ? flags_parse(text, flen) : 0 };
		free(text);
		if (tam_vec_push(&v, &m) != 0)
			die("out of memory");
		if (m.uid > top)
			top = m.uid;
	}
	closedir(dir);
	if (v.len > 1)
		qsort(v.data, v.len, sizeof(struct msg), by_uid);
	box->msgs = v.data;
	box->count = v.len;
	box->validity = read_number(at(st, "imap/%s/uidvalidity", name).s, 1);

	/* A UID is never used twice, even after its message is gone. */
	uint32_t kept = read_number(at(st, "imap/%s/uidnext", name).s, 0);
	box->next = kept > top ? kept : top + 1;
	if (box->next != kept)
		write_number(at(st, "imap/%s/uidnext", name).s, box->next);
	return 0;
}

int box_load(const struct store *st, const char *name, struct box *box)
{
	int fd = lock(st);
	int rc = load(st, name, box);
	tam_fs_unlock(fd);
	return rc;
}

void box_free(struct box *box)
{
	free(box->msgs);
	*box = (struct box){ 0 };
}

int box_create(const struct store *st, const char *name)
{
	int fd = lock(st), rc = -1;
	if (box_exists(st, name)) {
		errno = EEXIST;
	} else if (tam_fs_mkdir_p(at(st, "imap/%s", name).s, 0700)) {
		/* A mailbox made again must not look like the old one. */
		uint32_t n = read_number(at(st, "uidvalidity").s, 1000);
		unlink(at(st, "imap/%s/noselect", name).s);
		rc = write_number(at(st, "uidvalidity").s, n + 1);
		if (rc == 0)
			rc = write_number(at(st, "imap/%s/uidvalidity",
			                     name).s, n);
	}
	tam_fs_unlock(fd);
	return rc;
}

/* `name` may have several parts, and the tree is removed by its last. */
static int remove_box(const struct store *st, const char *name)
{
	const char *slash = strrchr(name, '/');
	struct path up = slash == NULL ? at(st, "imap") :
		at(st, "imap/%.*s", (int)(slash - name), name);
	int dir = open(up.s, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	if (dir < 0)
		return -1;
	int rc = tam_fs_remove_tree(dir, slash ? slash + 1 : name);
	close(dir);
	return rc;
}

int box_delete(const struct store *st, const char *name)
{
	int fd = lock(st), rc = -1;
	if (strcmp(name, "INBOX") == 0 || !box_exists(st, name))
		errno = EINVAL;
	else
		rc = remove_box(st, name);
	tam_fs_unlock(fd);
	return rc;
}

static int add_box(const tam_walk_entry_t *e, void *user)
{
	tam_vec_t *names = user;
	if (!S_ISDIR(e->st->st_mode))
		return TAM_WALK_CONTINUE;
	tam_str_t s = str_ok(tam_str_new(e->path));
	if (tam_vec_push(names, &s) != 0)
		die("out of memory");
	return TAM_WALK_CONTINUE;
}

tam_vec_t store_boxes(const struct store *st)
{
	tam_vec_t names = TAM_VEC_INIT(tam_str_t);
	if (tam_fs_walk(at(st, "imap").s, 0, add_box, &names) != 0)
		die("cannot list the store");
	return names;
}

void store_boxes_free(tam_vec_t *names)
{
	for (size_t i = 0; i < names->len; i++)
		tam_str_free(TAM_VEC_DATA(names, tam_str_t)[i]);
	tam_vec_free(names);
}

int msg_add(const struct store *st, const char *name, const char *data,
            size_t len, unsigned flags, time_t date, uint32_t *uid,
            uint32_t *validity)
{
	struct box box;
	int fd = lock(st), rc = load(st, name, &box);
	if (rc == 0) {
		*uid = box.next;
		*validity = box.validity;
		struct path p = at(st, "imap/%s/%u.eml", name, *uid);
		rc = write_number(at(st, "imap/%s/uidnext", name).s,
		                  box.next + 1);
		if (rc == 0)
			rc = msg_flags(st, name, *uid, flags);
		if (rc == 0)
			rc = write_file(p.s, data, len);
		struct timespec t[2] = { { .tv_sec = date }, { .tv_sec = date } };
		if (rc == 0)
			rc = utimensat(AT_FDCWD, p.s, t, 0);
		box_free(&box);
	}
	tam_fs_unlock(fd);
	return rc;
}

tam_str_t msg_read(const struct store *st, const char *name, uint32_t uid,
                   time_t *date)
{
	struct path p = at(st, "imap/%s/%u.eml", name, uid);
	struct stat sb;
	size_t len;
	char *data = tam_fs_read(p.s, MAX_MESSAGE, &len);
	if (data == NULL)
		return NULL;
	*date = stat(p.s, &sb) == 0 ? sb.st_mtime : 0;
	tam_str_t out = str_ok(tam_str_new(""));
	size_t from = 0;
	for (size_t i = 0; i < len; i++) {
		if (data[i] != '\n' || (i > 0 && data[i - 1] == '\r'))
			continue;
		out = str_add(out, data + from, i - from);
		out = str_add(out, "\r\n", 2);
		from = i + 1;
	}
	out = str_add(out, data + from, len - from);
	free(data);
	return out;
}

int msg_flags(const struct store *st, const char *name, uint32_t uid,
              unsigned flags)
{
	tam_str_t text = flags_text(flags);
	int rc = write_file(at(st, "imap/%s/%u.flags", name, uid).s, text,
	                    tam_str_len(text));
	tam_str_free(text);
	return rc;
}

int msg_remove(const struct store *st, const char *name, uint32_t uid)
{
	if (unlink(at(st, "imap/%s/%u.eml", name, uid).s) != 0)
		return -1;
	unlink(at(st, "imap/%s/%u.flags", name, uid).s);
	return 0;
}

int sent_add(const struct store *st, const char *envelope, const char *data,
             size_t len)
{
	int fd = lock(st), rc = -1;
	uint32_t n = read_number(at(st, "sent/next").s, 1);
	if (write_number(at(st, "sent/next").s, n + 1) == 0 &&
	    write_file(at(st, "sent/%u.envelope", n).s, envelope,
	               strlen(envelope)) == 0)
		rc = write_file(at(st, "sent/%u.eml", n).s, data, len);
	tam_fs_unlock(fd);
	return rc;
}

tam_str_t flags_text(unsigned flags)
{
	tam_str_t s = str_ok(tam_str_new(""));
	for (size_t i = 0; i < sizeof FLAGS / sizeof *FLAGS; i++)
		if (flags & FLAGS[i].flag)
			s = str_ok(tam_str_cat_printf(s, "%s%s",
			           tam_str_len(s) ? " " : "", FLAGS[i].name));
	return s;
}

/* Words that are not one of the five flags are passed over. */
unsigned flags_parse(const char *s, size_t len)
{
	unsigned flags = 0;
	for (size_t i = 0; i < len;) {
		size_t n = 0;
		while (i + n < len && strchr(" ()\r\n", s[i + n]) == NULL)
			n++;
		for (size_t f = 0; f < sizeof FLAGS / sizeof *FLAGS; f++)
			if (word_is(s + i, n, FLAGS[f].name))
				flags |= FLAGS[f].flag;
		i += n + 1;
	}
	return flags;
}
