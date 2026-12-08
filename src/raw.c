/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "raw.h"

#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define RAW_CHUNK 4096u

static size_t min_size(size_t a, size_t b)
{
	return a < b ? a : b;
}

static ssize_t pread_full(int fd, char *buf, size_t len, off_t offset)
{
	for (;;) {
		ssize_t n = pread(fd, buf, len, offset);
		if (n >= 0 || errno != EINTR)
			return n;
	}
}

static unsigned scan_flags(const char *buf, size_t len, bool truncated)
{
	unsigned flags = truncated ? CLIF_RAW_TRUNCATED : 0;

	if (memchr(buf, '\0', len))
		flags |= CLIF_RAW_HAS_NUL;
	for (size_t i = 0; i < len; i++) {
		if (buf[i] != '\r')
			continue;
		/* A CR cut off by the cap may be half of a CRLF. */
		if (i + 1 == len ? !truncated : buf[i + 1] != '\n')
			flags |= CLIF_RAW_BARE_CR;
	}
	return flags;
}

static int open_regular(int dirfd, const char *name, struct stat *st)
{
	int fd = openat(dirfd, name,
	                O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_NOCTTY | O_CLOEXEC);
	if (fd < 0)
		return -1;
	if (fstat(fd, st) < 0) {
		int saved = errno;
		close(fd);
		errno = saved;
		return -1;
	}
	if (!S_ISREG(st->st_mode)) {
		close(fd);
		errno = EINVAL;
		return -1;
	}
	return fd;
}

/* Read up to `cap` bytes. When `header_only` is true, stop after the blank
 * line that ends the headers and keep only that section. Otherwise keep the
 * body too. */
static int load_bytes(int dirfd, const char *name, size_t cap, bool header_only,
                      struct clif_raw *out)
{
	struct stat st;
	int fd = open_regular(dirfd, name, &st);
	if (fd < 0)
		return -1;

	char *buf = NULL;
	size_t alloc = min_size(cap, RAW_CHUNK);
	buf = malloc(alloc + 1);
	if (!buf)
		goto fail;

	size_t len = 0, line = 0, header = 0, body = 0;
	bool found_blank = false, eof = false;
	while (len < cap && !(header_only && found_blank)) {
		if (len == alloc) {
			size_t grown = min_size(cap, alloc * 2);
			char *next = realloc(buf, grown + 1);
			if (!next)
				goto fail;
			buf = next;
			alloc = grown;
		}
		ssize_t n = pread_full(fd, buf + len, min_size(alloc - len, RAW_CHUNK),
		                       (off_t)len);
		if (n < 0)
			goto fail;
		if (n == 0) {
			eof = true;
			break;
		}
		if (!found_blank) {
			for (size_t i = len; i < len + (size_t)n; i++) {
				if (buf[i] != '\n')
					continue;
				if (i == line || (i == line + 1 && buf[line] == '\r')) {
					header = line;
					body = i + 1;
					found_blank = true;
					break;
				}
				line = i + 1;
			}
		}
		len += (size_t)n;
	}

	bool truncated = false;
	if (!found_blank) {
		char probe;
		ssize_t more = eof ? 0 : pread_full(fd, &probe, 1, (off_t)len);
		if (more < 0)
			goto fail;
		truncated = more > 0;
		header = len;
		body = truncated ? 0 : len;
	} else if (!header_only) {
		char probe;
		ssize_t more = eof ? 0 : pread_full(fd, &probe, 1, (off_t)len);
		if (more < 0)
			goto fail;
		truncated = more > 0;
	}
	close(fd);

	size_t keep = header_only ? header : len;
	char *shrunk = realloc(buf, keep + 1);
	if (shrunk)
		buf = shrunk;
	buf[keep] = '\0';
	*out = (struct clif_raw){
		.bytes = buf,
		.len = header,
		.total = keep,
		.body_offset = body,
		.file_size = st.st_size,
		.flags = scan_flags(buf, keep, truncated),
	};
	return 0;

fail:;
	int saved = errno;
	free(buf);
	close(fd);
	errno = saved;
	return -1;
}

int clif_raw_load(int dirfd, const char *name, size_t cap, struct clif_raw *out)
{
	if (cap == 0)
		cap = CLIF_HEADER_MAX;
	return load_bytes(dirfd, name, cap, true, out);
}

int clif_raw_load_full(int dirfd, const char *name, size_t cap,
                       struct clif_raw *out)
{
	if (cap == 0)
		cap = CLIF_MESSAGE_MAX;
	return load_bytes(dirfd, name, cap, false, out);
}

static bool is_wsp(char c)
{
	return c == ' ' || c == '\t';
}

/* Offset of the value after "field:" (white space allowed before the
 * colon, as in RFC 5322 obsolete syntax), or 0 when the line is another
 * field. */
static size_t match_name(const char *line, size_t len, const char *field,
                         size_t flen)
{
	if (len <= flen)
		return 0;
	for (size_t i = 0; i < flen; i++) {
		unsigned char a = (unsigned char)line[i];
		unsigned char b = (unsigned char)field[i];
		if (a >= 'A' && a <= 'Z')
			a = (unsigned char)(a - 'A' + 'a');
		if (b >= 'A' && b <= 'Z')
			b = (unsigned char)(b - 'A' + 'a');
		if (a != b)
			return 0;
	}
	size_t i = flen;
	while (i < len && is_wsp(line[i]))
		i++;
	return i < len && line[i] == ':' ? i + 1 : 0;
}

/* Unfold the value that starts at `p`: drop folding line breaks and the
 * white space around the value. With out NULL only measure. The length, or
 * -1 with errno EINVAL (control byte) or ERANGE (longer than cap). */
static long unfold(const char *b, size_t p, size_t end, char *out, size_t cap)
{
	size_t n = 0, kept = 0;

	for (; p < end; p++) {
		char c = b[p];
		if (c == '\r' && p + 1 < end && b[p + 1] == '\n')
			continue;
		if (c == '\n') {
			if (p + 1 < end && is_wsp(b[p + 1]))
				continue;	/* folded: drop the line break */
			break;
		}
		if ((unsigned char)c < 0x20 ? c != '\t' : c == 0x7f) {
			errno = EINVAL;
			return -1;
		}
		if (n == 0 && is_wsp(c))
			continue;
		if (n == cap) {
			/* Trailing white space past the cap is still fine. */
			if (is_wsp(c))
				continue;
			errno = ERANGE;
			return -1;
		}
		if (out)
			out[n] = c;
		n++;
		if (!is_wsp(c))
			kept = n;
	}
	return (long)kept;
}

int clif_raw_field_at(const struct clif_raw *raw, const char *field,
                      size_t nth, char *out, size_t outlen)
{
	const char *b = raw->bytes;
	size_t end = raw->len;
	size_t flen = strlen(field);
	size_t seen = 0;

	if (outlen == 0) {
		errno = ERANGE;
		return -1;
	}
	size_t cap = min_size(outlen - 1, CLIF_UNFOLDED_MAX);

	/* The last line of a truncated header is incomplete. Header-only loads
	 * that hit the cap before a blank line set body_offset to 0. */
	if ((raw->flags & CLIF_RAW_TRUNCATED) && raw->body_offset == 0)
		while (end > 0 && b[end - 1] != '\n')
			end--;

	for (size_t i = 0; i < end;) {
		const char *nl = memchr(b + i, '\n', end - i);
		size_t eol = nl ? (size_t)(nl - b) : end;
		size_t value = is_wsp(b[i]) ? 0 : match_name(b + i, eol - i, field, flen);
		if (value == 0) {
			i = eol + 1;
			continue;
		}
		if (seen++ < nth) {
			i = eol + 1;
			continue;
		}
		/* Measure first, so out is untouched on error. */
		long n = unfold(b, i + value, end, NULL, cap);
		if (n < 0)
			return -1;
		unfold(b, i + value, end, out, cap);
		out[n] = '\0';
		return 0;
	}
	errno = ENOENT;
	return -1;
}

int clif_raw_field(const struct clif_raw *raw, const char *field, char *out,
                   size_t outlen)
{
	return clif_raw_field_at(raw, field, 0, out, outlen);
}

void clif_raw_free(struct clif_raw *raw)
{
	free(raw->bytes);
	*raw = (struct clif_raw){ 0 };
}
