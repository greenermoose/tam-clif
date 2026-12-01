/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "maildir.h"

#include <dirent.h>
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <tam.h>
#include <tam_uni.h>
#include <unistd.h>

#include "header.h"

int (*clif_maildir_renameat_hook)(int, const char *, int, const char *) = NULL;

static int do_renameat(int olddirfd, const char *oldpath, int newdirfd,
                       const char *newpath)
{
	if (clif_maildir_renameat_hook)
		return clif_maildir_renameat_hook(olddirfd, oldpath, newdirfd,
		                                  newpath);
	return renameat(olddirfd, oldpath, newdirfd, newpath);
}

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

/* First status cell: N (new/), U (unread in cur/), space (Seen). Second: F or
 * space. Marks stay in the layout's separate column. */
static void status_chars(const struct entry *e, char *a, char *b)
{
	unsigned flags = clif_maildir_flags(e->name);

	if (e->is_new)
		*a = 'N';
	else if (flags & CLIF_FLAG_SEEN)
		*a = ' ';
	else
		*a = 'U';
	*b = (flags & CLIF_FLAG_FLAGGED) ? 'F' : ' ';
}

static char *message_label(const struct entry *e)
{
	char size[24], st0, st1;
	format_size(size, e->size);
	status_chars(e, &st0, &st1);
	size_t cells = strlen(size) > 5 ? strlen(size) : 5;
	size_t len = 3 + cells + 2 + e->key + 1;
	char *label = malloc(len);
	if (label)
		snprintf(label, len, "%c%c %5s  %.*s", st0, st1, size, (int)e->key,
		         e->name);
	return label;
}

/* Display cells given to the sender in a described label. */
#define SENDER_CELLS 20

/* The delivery time Maildir puts before the first dot of a name. */
static bool delivery_time(const char *name, tam_instant_t *out)
{
	size_t n = strspn(name, "0123456789");
	uint64_t sec;

	if (n == 0 || name[n] != '.' ||
	    tam_parse_u64(name, n, 10, TAM_PARSE_NONE, &sec) < 0 ||
	    sec > 253402300799u)	/* 9999-12-31T23:59:59Z */
		return false;
	*out = (tam_instant_t){ (int64_t)sec, 0 };
	return true;
}

static void format_date(char out[16], const struct clif_header *h,
                        const char *name)
{
	tam_instant_t when;
	tam_datetime_t dt;
	bool have = h->has_date;

	if (have)
		when = h->date;
	else
		have = delivery_time(name, &when);
	if (have && tam_instant_to_local(when, &dt, NULL) == 0 &&
	    dt.year >= 0 && dt.year <= 9999)
		snprintf(out, 16, "%04d-%02d-%02d", (int)dt.year, dt.month, dt.day);
	else
		strcpy(out, "----------");
}

/* "NF 2026-11-29  Sender               Subject" from a parsed header. */
static char *described_label(const struct entry *e, const struct clif_header *h)
{
	char date[16], who[4 * SENDER_CELLS + 1], st0, st1;
	const char *from = h->from.name[0] ? h->from.name : h->from.addr;
	const char *subject = h->subject[0] ? h->subject : "(no subject)";

	format_date(date, h, e->name);
	status_chars(e, &st0, &st1);
	int width = tam_uni_fit(from, strlen(from), SENDER_CELLS, who, sizeof who);
	int pad = width >= 0 && width < SENDER_CELLS ? SENDER_CELLS - width : 0;
	size_t len = 3 + strlen(date) + 2 + strlen(who) + (size_t)pad + 2 +
	             strlen(subject) + 1;
	char *label = malloc(len);
	if (label)
		snprintf(label, len, "%c%c %s  %s%*s  %s", st0, st1, date, who, pad,
		         "", subject);
	return label;
}

/* The label for an entry: described from its header when `h` is given and
 * the header can be read, otherwise the size and key. */
static char *entry_label(const struct entry *e, int newfd, int curfd,
                         struct clif_header *h)
{
	struct clif_raw raw;

	if (!h || clif_raw_load(e->is_new ? newfd : curfd, e->name, 0, &raw) < 0)
		return message_label(e);
	clif_header_parse(&raw, h);
	clif_raw_free(&raw);
	return described_label(e, h);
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

/* 1 when filename is only under new/, 0 when under cur/, -1 on error. */
static int message_is_new(int newfd, int curfd, const char *filename)
{
	struct stat st;

	if (fstatat(curfd, filename, &st, AT_SYMLINK_NOFOLLOW) == 0)
		return 0;
	if (errno != ENOENT)
		return -1;
	if (fstatat(newfd, filename, &st, AT_SYMLINK_NOFOLLOW) == 0)
		return 1;
	return -1;
}

static int describe_one(int newfd, int curfd, struct clif_header *header,
                        struct clif_message *msg)
{
	struct entry e = { 0 };
	struct clif_raw raw;
	char *label;
	int is_new;

	if (!msg->filename || !safe_name(msg->filename))
		return 0;
	is_new = message_is_new(newfd, curfd, msg->filename);
	if (is_new < 0)
		return 0;
	e.name = (char *)msg->filename;
	e.key = key_length(msg->filename);
	e.is_new = is_new != 0;
	if (clif_raw_load(is_new ? newfd : curfd, msg->filename, 0, &raw) < 0)
		return 0;
	clif_header_parse(&raw, header);
	clif_raw_free(&raw);
	label = described_label(&e, header);
	if (!label)
		return -1;
	free((char *)msg->label);
	msg->label = label;
	return 0;
}

int clif_maildir_describe(int mailboxfd, struct clif_message *messages,
                          size_t count, size_t start, size_t n)
{
	struct clif_header *header;
	int newfd = -1, curfd = -1;
	int rc = 0;

	if (!messages && count != 0) {
		errno = EINVAL;
		return -1;
	}
	if (start >= count || n == 0)
		return 0;
	if (n > count - start)
		n = count - start;

	header = malloc(sizeof *header);
	newfd = openat(mailboxfd, "new", CLIF_DIR_FLAGS);
	curfd = openat(mailboxfd, "cur", CLIF_DIR_FLAGS);
	if (!header || newfd < 0 || curfd < 0) {
		rc = -1;
		goto done;
	}
	for (size_t i = start; i < start + n; i++) {
		if (describe_one(newfd, curfd, header, &messages[i]) < 0) {
			rc = -1;
			break;
		}
	}

done:
	{
		int saved = errno;
		free(header);
		if (newfd >= 0)
			close(newfd);
		if (curfd >= 0)
			close(curfd);
		errno = saved;
	}
	return rc;
}

int clif_maildir_describe_indices(int mailboxfd, struct clif_message *messages,
                                  size_t count, const size_t *indices,
                                  size_t index_count)
{
	struct clif_header *header;
	int newfd = -1, curfd = -1;
	int rc = 0;

	if ((!messages && count != 0) || (!indices && index_count != 0)) {
		errno = EINVAL;
		return -1;
	}
	if (count == 0 || index_count == 0)
		return 0;

	header = malloc(sizeof *header);
	newfd = openat(mailboxfd, "new", CLIF_DIR_FLAGS);
	curfd = openat(mailboxfd, "cur", CLIF_DIR_FLAGS);
	if (!header || newfd < 0 || curfd < 0) {
		rc = -1;
		goto done;
	}
	for (size_t i = 0; i < index_count; i++) {
		if (indices[i] >= count)
			continue;
		if (describe_one(newfd, curfd, header, &messages[indices[i]]) < 0) {
			rc = -1;
			break;
		}
	}

done:
	{
		int saved = errno;
		free(header);
		if (newfd >= 0)
			close(newfd);
		if (curfd >= 0)
			close(curfd);
		errno = saved;
	}
	return rc;
}

int clif_maildir_scan(int mailboxfd, unsigned opts,
                      struct clif_maildir_list *out)
{
	struct entries list = { 0 };
	struct clif_message *messages = NULL;
	struct clif_header *header = NULL;
	int newfd = -1, curfd = -1;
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
	if (rc == 0 && list.count > 0 && (opts & CLIF_SCAN_DESCRIBE)) {
		header = malloc(sizeof *header);
		newfd = openat(mailboxfd, "new", CLIF_DIR_FLAGS);
		curfd = openat(mailboxfd, "cur", CLIF_DIR_FLAGS);
		if (!header)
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
		char *label = entry_label(e, newfd, curfd, header);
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
	free(header);
	if (newfd >= 0)
		close(newfd);
	if (curfd >= 0)
		close(curfd);
	if (rc < 0) {
		clif_maildir_free_messages(messages, count);
		errno = saved;
		return -1;
	}
	*out = (struct clif_maildir_list){ .messages = messages, .count = count,
	                                   .skipped = list.skipped };
	return 0;
}

static int maildir_raw_load(int mailboxfd, const char *filename, size_t cap,
                            struct clif_raw *out, int full)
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
		int rc = full ? clif_raw_load_full(fd, filename, cap, out)
		              : clif_raw_load(fd, filename, cap, out);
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

int clif_maildir_raw(int mailboxfd, const char *filename, size_t cap,
                     struct clif_raw *out)
{
	return maildir_raw_load(mailboxfd, filename, cap, out, 0);
}

int clif_maildir_raw_full(int mailboxfd, const char *filename, size_t cap,
                          struct clif_raw *out)
{
	return maildir_raw_load(mailboxfd, filename, cap, out, 1);
}

static char flag_letter(unsigned bit)
{
	switch (bit) {
	case CLIF_FLAG_DRAFT:
		return 'D';
	case CLIF_FLAG_FLAGGED:
		return 'F';
	case CLIF_FLAG_REPLIED:
		return 'R';
	case CLIF_FLAG_SEEN:
		return 'S';
	case CLIF_FLAG_TRASHED:
		return 'T';
	default:
		return '\0';
	}
}

static unsigned flag_bit(unsigned char c)
{
	switch (c) {
	case 'D':
		return CLIF_FLAG_DRAFT;
	case 'F':
		return CLIF_FLAG_FLAGGED;
	case 'R':
		return CLIF_FLAG_REPLIED;
	case 'S':
		return CLIF_FLAG_SEEN;
	case 'T':
		return CLIF_FLAG_TRASHED;
	default:
		return 0;
	}
}

unsigned clif_maildir_flags(const char *filename)
{
	const char *suffix;
	unsigned flags = 0;

	if (!filename)
		return 0;
	suffix = strstr(filename, ":2,");
	if (!suffix)
		return 0;
	for (suffix += 3; *suffix; suffix++)
		flags |= flag_bit((unsigned char)*suffix);
	return flags;
}

/* Collect every flag letter (known and unknown) after ":2,". */
static void read_flag_letters(const char *filename, bool present[128])
{
	const char *suffix = strstr(filename, ":2,");

	memset(present, 0, 128 * sizeof *present);
	if (!suffix)
		return;
	for (suffix += 3; *suffix; suffix++) {
		unsigned char c = (unsigned char)*suffix;
		if (c < 128)
			present[c] = true;
	}
}

static void apply_flag_bits(bool present[128], unsigned set, unsigned clear)
{
	static const unsigned bits[] = {
		CLIF_FLAG_DRAFT, CLIF_FLAG_FLAGGED, CLIF_FLAG_REPLIED,
		CLIF_FLAG_SEEN, CLIF_FLAG_TRASHED
	};

	for (size_t i = 0; i < sizeof bits / sizeof bits[0]; i++) {
		char c = flag_letter(bits[i]);
		if (set & bits[i])
			present[(unsigned char)c] = true;
		if (clear & bits[i])
			present[(unsigned char)c] = false;
	}
}

/* Build key:2,<flags in ASCII order>. Returns length, or -1 if it will not
 * fit. */
static int format_flagged_name(const char *filename, const bool present[128],
                               char *out, size_t outlen)
{
	size_t key = key_length(filename);
	size_t n = 0;
	char flags[128];
	size_t nflags = 0;

	for (int c = 0; c < 128; c++)
		if (present[c])
			flags[nflags++] = (char)c;
	if (key > SIZE_MAX - 4 || key + 3 + nflags + 1 > outlen) {
		errno = ENAMETOOLONG;
		return -1;
	}
	memcpy(out, filename, key);
	n = key;
	out[n++] = ':';
	out[n++] = '2';
	out[n++] = ',';
	memcpy(out + n, flags, nflags);
	n += nflags;
	out[n] = '\0';
	return (int)n;
}

/* Open cur/ then new/ and find filename. Sets *subdir to "cur" or "new". */
static int locate_message(int mailboxfd, const char *filename, int *dirfd,
                          const char **subdir)
{
	static const char *const subs[] = { "cur", "new" };

	for (size_t i = 0; i < sizeof subs / sizeof subs[0]; i++) {
		int fd = openat(mailboxfd, subs[i], CLIF_DIR_FLAGS);
		if (fd < 0)
			return -1;
		if (faccessat(fd, filename, F_OK, AT_SYMLINK_NOFOLLOW) == 0) {
			*dirfd = fd;
			*subdir = subs[i];
			return 0;
		}
		int saved = errno;
		close(fd);
		if (saved != ENOENT) {
			errno = saved;
			return -1;
		}
	}
	errno = ENOENT;
	return -1;
}

int clif_maildir_set_flags(int mailboxfd, const char *filename,
                           unsigned set, unsigned clear,
                           char *out, size_t outlen)
{
	bool present[128];
	char newname[CLIF_MAILDIR_NAME_MAX];
	int srcfd = -1, curfd = -1, destfd;
	const char *subdir = NULL;
	int rc = -1;

	if (!safe_name(filename) || (set & clear) != 0) {
		errno = EINVAL;
		return -1;
	}
	read_flag_letters(filename, present);
	apply_flag_bits(present, set, clear);
	if (format_flagged_name(filename, present, newname, sizeof newname) < 0)
		return -1;
	if (locate_message(mailboxfd, filename, &srcfd, &subdir) < 0)
		return -1;

	/* Flag changes always land in cur/; new/ has no info suffix. */
	if (strcmp(subdir, "cur") == 0) {
		destfd = srcfd;
	} else {
		curfd = openat(mailboxfd, "cur", CLIF_DIR_FLAGS);
		if (curfd < 0)
			goto done;
		destfd = curfd;
	}

	if (out && outlen < strlen(newname) + 1) {
		errno = ENAMETOOLONG;
		goto done;
	}
	if (destfd == srcfd && strcmp(filename, newname) == 0) {
		rc = 0;
		goto done;
	}

	/* Refuse to replace an existing different file. */
	if (faccessat(destfd, newname, F_OK, AT_SYMLINK_NOFOLLOW) == 0) {
		errno = EEXIST;
		goto done;
	}
	if (errno != ENOENT)
		goto done;

	if (do_renameat(srcfd, filename, destfd, newname) < 0)
		goto done;
	rc = 0;

done:
	if (rc == 0 && out)
		memcpy(out, newname, strlen(newname) + 1);
	{
		int saved = errno;
		if (srcfd >= 0)
			close(srcfd);
		if (curfd >= 0)
			close(curfd);
		errno = saved;
	}
	return rc;
}
