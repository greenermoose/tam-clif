/* SPDX-License-Identifier: GPL-3.0-or-later */
#define _GNU_SOURCE   /* POLLRDHUP */
#include "server.h"

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>

void conn_init(struct conn *c, const char *proto, int in, int out, int log,
               struct store *st, const struct options *opt)
{
	memset(c, 0, sizeof *c);
	c->proto = proto;
	c->in = in;
	c->out = out;
	c->log = log;
	c->store = st;
	c->opt = *opt;
	c->pending = str_ok(tam_str_new(""));
}

void conn_free(struct conn *c)
{
	tam_str_free(c->pending);
	c->pending = NULL;
}

/* "imap 4242 change UID STORE 5 +FLAGS (\Seen)": one line, one write, so
 * connections never mix. Control bytes are written as \xNN. */
void conn_log(struct conn *c, const char *kind, const char *text, size_t len)
{
	if (c->log < 0)
		return;
	tam_str_t s = str_ok(tam_str_new(""));
	s = str_ok(tam_str_cat_printf(s, "%s %ld %s", c->proto,
	                              (long)getpid(), kind));
	if (len > 0)
		s = str_add(s, " ", 1);
	for (size_t i = 0; i < len && i < 1024; i++) {
		if (has_control(text + i, 1))
			s = str_ok(tam_str_cat_printf(s, "\\x%02X",
			           (unsigned)(unsigned char)text[i]));
		else
			s = str_add(s, text + i, 1);
	}
	if (len > 1024)
		s = str_ok(tam_str_cat(s, "..."));
	s = str_ok(tam_str_cat(s, "\n"));
	if (write(c->log, s, tam_str_len(s)) != (ssize_t)tam_str_len(s))
		die("cannot write the log");
	tam_str_free(s);
}

/* Leaves at once: the memory of the calls above goes with the process. */
static _Noreturn void leave(struct conn *c, const char *why)
{
	conn_log(c, "close", why, strlen(why));
	_exit(0);
}

static _Noreturn void drop(struct conn *c, const char *what)
{
	conn_log(c, "fault", what, strlen(what));
	_exit(0);
}

void conn_say_bytes(struct conn *c, const char *data, size_t len)
{
	c->pending = str_add(c->pending, data, len);
}

void conn_say(struct conn *c, const char *fmt, ...)
{
	char line[4096];
	va_list ap;
	va_start(ap, fmt);
	int n = vsnprintf(line, sizeof line, fmt, ap);
	va_end(ap);
	if (n < 0 || (size_t)n >= sizeof line)
		die("reply too long");
	conn_say_bytes(c, line, (size_t)n);
}

void conn_flush(struct conn *c)
{
	size_t len = tam_str_len(c->pending), done = 0;
	bool cut = false;
	if (c->opt.drop_out > 0 && c->total_out + len >= c->opt.drop_out) {
		len = (size_t)(c->opt.drop_out - c->total_out);
		cut = true;
	}
	while (done < len) {
		ssize_t n = write(c->out, c->pending + done, len - done);
		if (n < 0 && errno == EINTR)
			continue;
		if (n <= 0)
			leave(c, "client gone");
		done += (size_t)n;
	}
	c->total_out += len;
	if (cut)
		drop(c, "drop-out");
	tam_str_clear(c->pending);
	c->mark = 0;
}

static bool fill(struct conn *c)
{
	conn_flush(c);
	size_t want = sizeof c->buf;
	if (c->opt.drop_in > 0) {
		uint64_t left = c->opt.drop_in - c->total_in;
		if (left == 0)
			drop(c, "drop-in");
		if (left < want)
			want = (size_t)left;
	}
	ssize_t n;
	do
		n = read(c->in, c->buf, want);
	while (n < 0 && errno == EINTR);
	if (n <= 0)
		return false;
	c->at = 0;
	c->end = (size_t)n;
	c->total_in += (uint64_t)n;
	return true;
}

int conn_line(struct conn *c, tam_str_t *line, size_t max)
{
	size_t had = tam_str_len(*line);
	for (;;) {
		if (c->at == c->end && !fill(c))
			return 0;
		const char *from = c->buf + c->at;
		size_t n = c->end - c->at;
		const char *nl = memchr(from, '\n', n);
		if (nl != NULL)
			n = (size_t)(nl - from) + 1;
		if (tam_str_len(*line) - had + n > max)
			return -1;
		*line = str_add(*line, from, n);
		c->at += n;
		if (nl != NULL)
			return 1;
	}
}

bool conn_bytes(struct conn *c, tam_str_t *to, size_t len)
{
	while (len > 0) {
		if (c->at == c->end && !fill(c))
			return false;
		size_t n = c->end - c->at;
		if (n > len)
			n = len;
		*to = str_add(*to, c->buf + c->at, n);
		c->at += n;
		len -= n;
	}
	return true;
}

/* Wait for one byte in the store's `release` pipe, or for the client to go.
 * The pipe is open for writing too, so it never reads as ended. */
static void hold(struct conn *c)
{
	char path[2100], byte;
	conn_flush(c);
	snprintf(path, sizeof path, "%s/release", c->store->root);
	int fd = open(path, O_RDWR | O_CLOEXEC | O_NONBLOCK);
	if (fd < 0)
		die("cannot open the release pipe");
	struct pollfd p[2] = { { .fd = fd, .events = POLLIN },
	                       { .fd = c->in, .events = POLLRDHUP } };
	for (;;) {
		if (poll(p, 2, -1) < 0 && errno != EINTR)
			die("poll failed");
		if (p[1].revents != 0)
			leave(c, "client gone");
		/* Another held connection may have taken the byte first. */
		if (p[0].revents != 0 && read(fd, &byte, 1) == 1)
			break;
	}
	close(fd);
}

enum fault_kind conn_fault(struct conn *c, const char *verb)
{
	enum fault_kind out = FAULT_NONE;
	for (size_t i = 0; i < c->opt.fault_count; i++) {
		struct fault *f = &c->opt.faults[i];
		if (strcmp(f->verb, verb) != 0)
			continue;
		f->seen++;
		if (f->nth != 0 && f->nth != f->seen)
			continue;
		char what[64];
		static const char *const names[] = {
			"", "refuse", "drop", "drop-after", "hold"
		};
		snprintf(what, sizeof what, "%s %s", names[f->kind], verb);
		if (f->kind == FAULT_DROP) {
			conn_flush(c);
			drop(c, what);
		}
		conn_log(c, "fault", what, strlen(what));
		if (f->kind == FAULT_HOLD)
			hold(c);
		else
			out = f->kind;
	}
	return out;
}

_Noreturn void conn_lose_reply(struct conn *c)
{
	tam_str_t before = str_ok(tam_str_new_len(c->pending, c->mark));
	tam_str_free(c->pending);
	c->pending = before;
	conn_flush(c);
	leave(c, "reply lost");
}

bool conn_hides(const struct conn *c, const char *capability)
{
	for (size_t i = 0; i < c->opt.hide_count; i++)
		if (strcasecmp(c->opt.hide[i], capability) == 0)
			return true;
	return false;
}
