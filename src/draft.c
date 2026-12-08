/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: Drafts persistence and $EDITOR handoff (0.5.1).
 */
#include "draft.h"

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "filter.h"
#include "maildir.h"
#include "raw.h"

/* How many fresh names to try before giving up on a collision. */
#define DRAFT_NAME_TRIES 32

static unsigned draft_counter;

const char *clif_draft_editor(const char *cfg_editor)
{
	const char *e = getenv("EDITOR");

	if (e && *e)
		return e;
	if (cfg_editor && *cfg_editor)
		return cfg_editor;
	return "tam-edit";
}

static const char *kind_name(enum clif_compose_kind kind)
{
	switch (kind) {
	case CLIF_COMPOSE_NEW:
		return "new";
	case CLIF_COMPOSE_REPLY:
		return "reply";
	case CLIF_COMPOSE_REPLY_ALL:
		return "reply-all";
	case CLIF_COMPOSE_FORWARD:
		return "forward";
	}
	return NULL;
}

static int kind_parse(const char *s, enum clif_compose_kind *out)
{
	static const char *const names[] = {
		"new", "reply", "reply-all", "forward"
	};

	for (size_t i = 0; i < sizeof names / sizeof names[0]; i++) {
		if (strcmp(s, names[i]) == 0) {
			*out = (enum clif_compose_kind)i;
			return 0;
		}
	}
	errno = EINVAL;
	return -1;
}

/* Bytes kept from a header value after CR and LF are dropped. */
static size_t clean_len(const char *s)
{
	size_t n = 0;

	for (const unsigned char *p = (const unsigned char *)s; *p; p++)
		if (*p != '\r' && *p != '\n')
			n++;
	return n;
}

/* Account for the largest possible folded form of one header. */
static int header_bound(size_t *total, const char *label, const char *value)
{
	size_t clen = clean_len(value);
	size_t cost;

	if (clen > CLIF_DRAFT_MAX / 2) {
		errno = E2BIG;
		return -1;
	}
	cost = strlen(label) + clen * 2 + 2;
	if (cost > CLIF_DRAFT_MAX || *total > CLIF_DRAFT_MAX - cost) {
		errno = E2BIG;
		return -1;
	}
	*total += cost;
	return 0;
}

/* Append one header, stripping CR/LF and folding words at spaces and tabs
 * so each line stays within CLIF_FIELD_MAX. A token too long for a
 * continuation line is refused. */
static int emit_header(char *buf, size_t cap, size_t *pos,
                       const char *label, const char *value)
{
	size_t label_len = strlen(label);
	size_t line = label_len;
	const char *p = value;
	bool first = true;

	if (*pos + label_len > cap) {
		errno = E2BIG;
		return -1;
	}
	memcpy(buf + *pos, label, label_len);
	*pos += label_len;
	while (*p) {
		const char *ws, *word;
		size_t wslen, wlen, sep;

		if (*p == '\r' || *p == '\n') {
			p++;
			continue;
		}
		ws = p;
		while (*p == ' ' || *p == '\t')
			p++;
		wslen = (size_t)(p - ws);
		if (*p == '\0')
			break;
		word = p;
		while (*p && *p != ' ' && *p != '\t' &&
		       *p != '\r' && *p != '\n')
			p++;
		wlen = (size_t)(p - word);
		sep = (!first && wslen) ? wslen : 0;
		if (line + sep + wlen > CLIF_FIELD_MAX) {
			if (wlen > CLIF_FIELD_MAX - 1 ||
			    *pos + 2 + wlen > cap) {
				errno = E2BIG;
				return -1;
			}
			buf[(*pos)++] = '\n';
			buf[(*pos)++] = ' ';
			line = 1;
			sep = 0;
		}
		if (*pos + sep + wlen > cap) {
			errno = E2BIG;
			return -1;
		}
		if (sep) {
			memcpy(buf + *pos, ws, sep);
			*pos += sep;
			line += sep;
		}
		memcpy(buf + *pos, word, wlen);
		*pos += wlen;
		line += wlen;
		first = false;
	}
	if (*pos + 1 > cap) {
		errno = E2BIG;
		return -1;
	}
	buf[(*pos)++] = '\n';
	return 0;
}

int clif_draft_render(const struct clif_compose *c, char **out,
                      size_t *outlen)
{
	const char *kind;
	const char *from, *to, *cc, *subject, *date, *in_reply_to;
	const char *references, *body;
	size_t total = 0, body_len, pos = 0;
	char *buf;

	if (!c || !out) {
		errno = EINVAL;
		return -1;
	}
	from = c->from ? c->from : "";
	to = c->to ? c->to : "";
	cc = c->cc ? c->cc : "";
	subject = c->subject ? c->subject : "";
	date = c->date ? c->date : "";
	in_reply_to = c->in_reply_to ? c->in_reply_to : "";
	references = c->references ? c->references : "";
	body = c->body ? c->body : "";
	body_len = strlen(body);
	kind = kind_name(c->kind);
	if (!kind) {
		errno = EINVAL;
		return -1;
	}
	if (body_len >= CLIF_DRAFT_MAX ||
	    header_bound(&total, "From: ", from) < 0 ||
	    header_bound(&total, "To: ", to) < 0 ||
	    header_bound(&total, "Cc: ", cc) < 0 ||
	    header_bound(&total, "Subject: ", subject) < 0 ||
	    header_bound(&total, "Date: ", date) < 0 ||
	    header_bound(&total, "In-Reply-To: ", in_reply_to) < 0 ||
	    header_bound(&total, "References: ", references) < 0 ||
	    header_bound(&total, CLIF_DRAFT_KIND_HEADER ": ", kind) < 0)
		return -1;
	for (size_t i = 0; i < c->attach_count; i++)
		if (header_bound(&total, CLIF_DRAFT_ATTACH_HEADER ": ",
		                 c->attachments[i] ?
		                 c->attachments[i] : "") < 0)
			return -1;
	if (total > CLIF_DRAFT_MAX - body_len - 1) {
		errno = E2BIG;
		return -1;
	}
	total += body_len + 1;
	buf = malloc(total + 1);
	if (!buf) {
		errno = ENOMEM;
		return -1;
	}
#define EMIT(label, value) do { \
		if (emit_header(buf, total, &pos, label, value) < 0) { \
			free(buf); \
			return -1; \
		} \
	} while (0)
	EMIT("From: ", from);
	EMIT("To: ", to);
	EMIT("Cc: ", cc);
	EMIT("Subject: ", subject);
	EMIT("Date: ", date);
	EMIT("In-Reply-To: ", in_reply_to);
	EMIT("References: ", references);
	EMIT(CLIF_DRAFT_KIND_HEADER ": ", kind);
	for (size_t i = 0; i < c->attach_count; i++)
		EMIT(CLIF_DRAFT_ATTACH_HEADER ": ",
		     c->attachments[i] ? c->attachments[i] : "");
#undef EMIT
	buf[pos++] = '\n';
	memcpy(buf + pos, body, body_len);
	pos += body_len;
	buf[pos] = '\0';
	*out = buf;
	if (outlen)
		*outlen = pos;
	return 0;
}

/* Copy one header field out of a fabricated raw record. Missing
 * optional fields become "". */
static int field_dup(const struct clif_raw *raw, const char *name,
                     bool required, char **out)
{
	char field[CLIF_UNFOLDED_MAX + 1];

	if (clif_raw_field(raw, name, field, sizeof field) == 0)
		return (*out = strdup(field)) ? 0 : -1;
	if (!required && errno == ENOENT)
		return (*out = strdup("")) ? 0 : -1;
	return -1;
}

int clif_draft_parse(const char *bytes, size_t len, struct clif_compose *out)
{
	struct clif_raw raw = { 0 };
	const char *blank;
	struct clif_compose tmp;
	char kind[64];
	char *body = NULL;
	size_t body_len;

	if (!bytes || len == 0 || !out) {
		errno = EINVAL;
		return -1;
	}
	if (memchr(bytes, '\0', len)) {
		errno = EINVAL;
		return -1;
	}
	blank = NULL;
	for (size_t i = 0; i + 1 < len; i++) {
		if (bytes[i] == '\n' && bytes[i + 1] == '\n') {
			blank = bytes + i;
			break;
		}
	}
	if (!blank || len - (size_t)(blank - bytes) - 2 > CLIF_DRAFT_MAX) {
		errno = blank ? E2BIG : EINVAL;
		return -1;
	}
	clif_compose_init(&tmp);
	raw.bytes = (char *)bytes;
	raw.len = (size_t)(blank - bytes);
	raw.total = len;
	raw.body_offset = (size_t)(blank - bytes) + 2;
	if (field_dup(&raw, "From", true, &tmp.from) < 0 ||
	    field_dup(&raw, "To", true, &tmp.to) < 0 ||
	    field_dup(&raw, "Cc", true, &tmp.cc) < 0 ||
	    field_dup(&raw, "Subject", true, &tmp.subject) < 0 ||
	    field_dup(&raw, "Date", true, &tmp.date) < 0 ||
	    field_dup(&raw, "In-Reply-To", false, &tmp.in_reply_to) < 0 ||
	    field_dup(&raw, "References", false, &tmp.references) < 0) {
		int saved = errno;

		clif_compose_free(&tmp);
		errno = saved ? saved : EINVAL;
		return -1;
	}
	if (clif_raw_field(&raw, CLIF_DRAFT_KIND_HEADER, kind,
	                   sizeof kind) < 0 ||
	    kind_parse(kind, &tmp.kind) < 0) {
		int saved = errno;

		clif_compose_free(&tmp);
		errno = saved ? saved : EINVAL;
		return -1;
	}
	for (size_t nth = 0;; nth++) {
		char path[CLIF_ATTACH_PATH_MAX + 1];

		if (clif_raw_field_at(&raw, CLIF_DRAFT_ATTACH_HEADER, nth,
		                      path, sizeof path) < 0) {
			int saved = errno;

			if (saved == ENOENT)
				break;
			clif_compose_free(&tmp);
			errno = saved == ERANGE ? E2BIG : saved;
			return -1;
		}
		if (clif_compose_attach(&tmp, path) < 0) {
			int saved = errno;

			clif_compose_free(&tmp);
			errno = saved ? saved : EINVAL;
			return -1;
		}
	}
	body_len = len - raw.body_offset;
	body = malloc(body_len + 1);
	if (!body) {
		clif_compose_free(&tmp);
		errno = ENOMEM;
		return -1;
	}
	memcpy(body, bytes + raw.body_offset, body_len);
	body[body_len] = '\0';
	tmp.body = body;
	tmp.dirty = false;
	if (!clif_compose_header_ok(tmp.from) ||
	    !clif_compose_header_ok(tmp.to) ||
	    !clif_compose_header_ok(tmp.cc) ||
	    !clif_compose_header_ok(tmp.subject) ||
	    !clif_compose_header_ok(tmp.date) ||
	    !clif_compose_header_ok(tmp.in_reply_to) ||
	    !clif_compose_header_ok(tmp.references)) {
		clif_compose_free(&tmp);
		errno = EINVAL;
		return -1;
	}
	clif_compose_free(out);
	*out = tmp;
	return 0;
}

/* Create dir/ and dir/cur, dir/new, dir/tmp under rootfd. 0, or -1. */
static int ensure_box(int rootfd, const char *dir)
{
	char sub[64];
	static const char *const subs[] = { "", "/cur", "/new", "/tmp" };

	for (size_t i = 0; i < sizeof subs / sizeof subs[0]; i++) {
		int rc;

		if (snprintf(sub, sizeof sub, "%s%s", dir,
		             subs[i]) < 0 ||
		    strlen(sub) + 1 > sizeof sub)
			return -1;
		rc = mkdirat(rootfd, sub, 0700);
		if (rc < 0 && errno != EEXIST)
			return -1;
	}
	return 0;
}

/* Write len bytes then rename tmp_rel to new_rel inside boxfd. */
static int write_and_rename(int boxfd, const char *tmp_rel,
                            const char *new_rel, const char *data, size_t len)
{
	int fd = openat(boxfd, tmp_rel,
	                O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
	size_t written = 0;

	if (fd < 0)
		return -1;
	while (written < len) {
		ssize_t n = write(fd, data + written, len - written);

		if (n < 0 && errno == EINTR)
			continue;
		if (n < 0) {
			int saved = errno;

			close(fd);
			unlinkat(boxfd, tmp_rel, 0);
			errno = saved;
			return -1;
		}
		written += (size_t)n;
	}
	if (fsync(fd) < 0) {
		int saved = errno;

		close(fd);
		unlinkat(boxfd, tmp_rel, 0);
		errno = saved;
		return -1;
	}
	if (close(fd) < 0) {
		int saved = errno;

		unlinkat(boxfd, tmp_rel, 0);
		errno = saved;
		return -1;
	}
	if (renameat(boxfd, tmp_rel, boxfd, new_rel) < 0) {
		int saved = errno;

		unlinkat(boxfd, tmp_rel, 0);
		errno = saved;
		return -1;
	}
	return 0;
}

int clif_draft_save(const char *maildir, const struct clif_compose *c,
                    char *key_out, size_t keylen)
{
	char *rendered = NULL;
	size_t rendered_len = 0;
	int rootfd = -1, boxfd = -1;
	int rc = -1;

	if (!maildir || !c) {
		errno = EINVAL;
		return -1;
	}
	if (clif_draft_render(c, &rendered, &rendered_len) < 0)
		return -1;
	rootfd = clif_maildir_open_root(maildir);
	if (rootfd < 0)
		goto done;
	if (ensure_box(rootfd, CLIF_DRAFTS_ID) < 0)
		goto done;
	boxfd = clif_maildir_open(rootfd, CLIF_DRAFTS_ID);
	if (boxfd < 0)
		goto done;
	for (int tries = 0; tries < DRAFT_NAME_TRIES; tries++) {
		char key[128];
		char tmp_rel[160];
		char new_rel[160];
		int r1, r2;

		r1 = snprintf(key, sizeof key, "%lu.M%luP%dQ%u.tam-clif",
		              (unsigned long)time(NULL),
		              (unsigned long)draft_counter,
		              (int)getpid(), draft_counter);
		draft_counter++;
		r2 = snprintf(tmp_rel, sizeof tmp_rel, "tmp/%s", key);
		if (r1 < 0 || (size_t)r1 >= sizeof key || r2 < 0 ||
		    (size_t)r2 >= sizeof tmp_rel)
			continue;
		if (snprintf(new_rel, sizeof new_rel, "new/%s",
		             key) < 0 ||
		    strlen(new_rel) + 1 > sizeof new_rel)
			continue;
		if (write_and_rename(boxfd, tmp_rel, new_rel, rendered,
		                     rendered_len) == 0) {
			if (key_out) {
				if (strlen(key) + 1 > keylen) {
					unlinkat(boxfd, new_rel, 0);
					errno = ERANGE;
					goto done;
				}
				memcpy(key_out, key, strlen(key) + 1);
			}
			rc = 0;
			break;
		}
		if (errno != EEXIST)
			break;
	}
done: {
		int saved = errno;

		free(rendered);
		if (boxfd >= 0)
			close(boxfd);
		if (rootfd >= 0)
			close(rootfd);
		errno = saved;
		return rc;
	}
}

int clif_draft_load(const char *maildir, const char *filename,
                    struct clif_compose *out)
{
	int rootfd = -1, boxfd = -1;
	int rc = -1;

	if (!maildir || !filename || filename[0] == '\0' ||
	    strchr(filename, '/') || !out) {
		errno = EINVAL;
		return -1;
	}
	rootfd = clif_maildir_open_root(maildir);
	if (rootfd < 0)
		return -1;
	boxfd = clif_maildir_open(rootfd, CLIF_DRAFTS_ID);
	if (boxfd < 0)
		goto done;
	{
		char rel[CLIF_MAILDIR_NAME_MAX + 8];
		struct clif_raw raw = { 0 };
		bool have = false;

		if (snprintf(rel, sizeof rel, "new/%s", filename) < 0 ||
		    strlen(rel) + 1 > sizeof rel) {
			errno = ENAMETOOLONG;
			goto done;
		}
		if (clif_raw_load_full(boxfd, rel, 0, &raw) == 0)
			have = true;
		else if (snprintf(rel, sizeof rel, "cur/%s",
		                  filename) < 0 ||
		         strlen(rel) + 1 > sizeof rel) {
			errno = ENAMETOOLONG;
			goto done;
		} else if (clif_raw_load_full(boxfd, rel, 0, &raw) == 0) {
			have = true;
		}
		if (!have)
			goto done;
		if (raw.flags & CLIF_RAW_TRUNCATED) {
			clif_raw_free(&raw);
			errno = EFBIG;
			goto done;
		}
		rc = clif_draft_parse(raw.bytes, raw.total, out);
		clif_raw_free(&raw);
	}
done: {
		int saved = errno;

		if (boxfd >= 0)
			close(boxfd);
		if (rootfd >= 0)
			close(rootfd);
		errno = saved;
		return rc;
	}
}

/* Write len bytes to path (created with mkstemp). 0, or -1. */
static int write_temp(const char *path, const void *data, size_t len)
{
	int fd = open(path, O_WRONLY | O_TRUNC | O_CLOEXEC);
	size_t written = 0;

	if (fd < 0)
		return -1;
	while (written < len) {
		ssize_t n = write(fd, (const char *)data + written,
		                  len - written);

		if (n < 0 && errno == EINTR)
			continue;
		if (n < 0) {
			int saved = errno;

			close(fd);
			errno = saved;
			return -1;
		}
		written += (size_t)n;
	}
	if (close(fd) < 0)
		return -1;
	return 0;
}

int clif_draft_edit(const char *editor, char **body)
{
	char path[512];
	char err[128];
	char *argv[CLIF_FILTER_ARGV_MAX];
	char *old;
	size_t old_len, new_len = 0;
	char *fresh = NULL;
	struct stat st;
	pid_t pid;
	int status = -1;
	int rc = -1;

	if (!editor || !*editor || !body || !*body) {
		errno = EINVAL;
		return -1;
	}
	old = *body;
	old_len = strlen(old);
	{
		const char *tmpdir = getenv("TMPDIR");

		if (!tmpdir || !*tmpdir)
			tmpdir = "/tmp";
		if (snprintf(path, sizeof path, "%s/tam-clif-draft-XXXXXX",
		             tmpdir) < 0 ||
		    strlen(path) + 1 > sizeof path) {
			errno = ENAMETOOLONG;
			return -1;
		}
	}
	{
		int tmpfd = mkstemp(path);

		if (tmpfd < 0)
			return -1;
		close(tmpfd);
	}
	if (write_temp(path, old, old_len) < 0)
		goto done;
	{
		int n = clif_filter_expand(editor, path, argv,
		                           CLIF_FILTER_ARGV_MAX, err,
		                           sizeof err);

		if (n < 0) {
			errno = EINVAL;
			goto done;
		}
		if (n + 1 >= (int)CLIF_FILTER_ARGV_MAX) {
			bool found = false;

			for (int i = 0; i < n; i++) {
				if (strcmp(argv[i], path) == 0) {
					found = true;
					break;
				}
			}
			for (int i = 0; i < n; i++)
				free(argv[i]);
			if (!found) {
				errno = E2BIG;
				goto done;
			}
		} else {
			bool found = false;

			for (int i = 0; i < n; i++) {
				if (strcmp(argv[i], path) == 0) {
					found = true;
					break;
				}
			}
			if (!found) {
				argv[n] = strdup(path);
				if (!argv[n]) {
					for (int i = 0; i < n; i++)
						free(argv[i]);
					errno = ENOMEM;
					goto done;
				}
				argv[n + 1] = NULL;
				n++;
			}
		}
		pid = fork();
		if (pid < 0) {
			for (int i = 0; i < n; i++)
				free(argv[i]);
			goto done;
		}
		if (pid == 0) {
			execvp(argv[0], argv);
			_exit(127);
		}
		for (int i = 0; i < n; i++)
			free(argv[i]);
		while (waitpid(pid, &status, 0) < 0) {
			if (errno != EINTR)
				goto done;
		}
		if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
			errno = ECANCELED;
			goto done;
		}
	}
	{
		int fd = open(path, O_RDONLY | O_NOFOLLOW | O_CLOEXEC);

		if (fd < 0)
			goto done;
		if (fstat(fd, &st) < 0) {
			int saved = errno;

			close(fd);
			errno = saved;
			goto done;
		}
		if (st.st_size < 0 ||
		    (size_t)st.st_size > CLIF_DRAFT_MAX) {
			close(fd);
			errno = E2BIG;
			goto done;
		}
		new_len = (size_t)st.st_size;
		fresh = malloc(new_len + 1);
		if (!fresh) {
			close(fd);
			errno = ENOMEM;
			goto done;
		}
		{
			size_t got = 0;

			while (got < new_len) {
				ssize_t n = read(fd, fresh + got,
				                 new_len - got);

				if (n < 0 && errno == EINTR)
					continue;
				if (n <= 0) {
					int saved = errno;

					close(fd);
					free(fresh);
					errno = n < 0 ? saved : EIO;
					goto done;
				}
				got += (size_t)n;
			}
		}
		close(fd);
		fresh[new_len] = '\0';
		if (memchr(fresh, '\0', new_len)) {
			free(fresh);
			errno = EINVAL;
			goto done;
		}
	}
	if (new_len == old_len && memcmp(fresh, old, new_len) == 0) {
		free(fresh);
		rc = 0;
	} else {
		free(old);
		*body = fresh;
		rc = 1;
	}
done:
	unlink(path);
	return rc;
}
