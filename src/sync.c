/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "sync.h"

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define FETCH_NAME "tam-clif-fetch"
#define FETCH_BUSY 75

void clif_sync_init(struct clif_sync *s)
{
	memset(s, 0, sizeof *s);
	s->fd = -1;
}

bool clif_sync_running(const struct clif_sync *s)
{
	return s->pid > 0;
}

/* Keep the newest bytes of standard error. */
static void drain(struct clif_sync *s)
{
	char buf[256];
	ssize_t n;

	while (s->fd >= 0 && (n = read(s->fd, buf, sizeof buf)) != 0) {
		if (n < 0) {
			if (errno == EINTR)
				continue;
			return;
		}
		if (s->len + (size_t)n > sizeof s->err - 1) {
			size_t drop = s->len + (size_t)n - (sizeof s->err - 1);

			memmove(s->err, s->err + drop, s->len - drop);
			s->len -= drop;
		}
		memcpy(s->err + s->len, buf, (size_t)n);
		s->len += (size_t)n;
	}
	/* End of file: stop watching, or poll would spin. */
	if (s->fd >= 0) {
		tam_loop_unwatch(s->loop, s->fd);
		close(s->fd);
		s->fd = -1;
	}
}

static void on_output(int fd, unsigned events, void *data)
{
	(void)fd;
	(void)events;
	drain(data);
}

static void close_output(struct clif_sync *s)
{
	if (s->fd < 0)
		return;
	tam_loop_unwatch(s->loop, s->fd);
	close(s->fd);
	s->fd = -1;
}

/* The last line the child wrote, printable ASCII only. */
static void last_line(const struct clif_sync *s, char *out, size_t size)
{
	static const char prefix[] = FETCH_NAME ": ";
	size_t end = s->len, start, n = 0;

	while (end && s->err[end - 1] == '\n')
		end--;
	for (start = end; start && s->err[start - 1] != '\n'; start--)
		;
	if (end - start >= sizeof prefix - 1 &&
	    memcmp(s->err + start, prefix, sizeof prefix - 1) == 0)
		start += sizeof prefix - 1;
	while (start < end && n + 1 < size) {
		unsigned char c = (unsigned char)s->err[start++];

		out[n++] = c >= 0x20 && c < 0x7f ? (char)c : '?';
	}
	out[n] = '\0';
}

static void on_exit_of(pid_t pid, int status, void *data)
{
	struct clif_sync *s = data;
	char note[CLIF_SYNC_NOTE_MAX], line[CLIF_SYNC_NOTE_MAX - 16];
	int code = status != -1 && WIFEXITED(status) ? WEXITSTATUS(status) : -1;

	(void)pid;
	drain(s);
	close_output(s);
	s->pid = 0;
	last_line(s, line, sizeof line);
	if (code == 0)
		snprintf(note, sizeof note, "mail downloaded");
	else if (s->cancelled)
		snprintf(note, sizeof note, "download cancelled");
	else if (code == FETCH_BUSY)
		snprintf(note, sizeof note, "a download is already running");
	else if (line[0])
		snprintf(note, sizeof note, "%s", line);
	else
		snprintf(note, sizeof note, "download failed");
	s->done(s->user, note);
}

static void child(const char *account, int err_fd)
{
	int null_fd = open("/dev/null", O_RDWR);
	sigset_t none;

	sigemptyset(&none);
	(void)sigprocmask(SIG_SETMASK, &none, NULL);
	(void)signal(SIGPIPE, SIG_DFL);
	(void)signal(SIGINT, SIG_DFL);
	if (setsid() < 0 || null_fd < 0 || dup2(null_fd, STDIN_FILENO) < 0 ||
	    dup2(null_fd, STDOUT_FILENO) < 0 ||
	    dup2(err_fd, STDERR_FILENO) < 0)
		_exit(126);
	if (null_fd > STDERR_FILENO)
		close(null_fd);
	/* A curses pinentry must not be told where this terminal is. */
	(void)unsetenv("GPG_TTY");
	execlp(FETCH_NAME, FETCH_NAME, "once", account, (char *)NULL);
	dprintf(STDERR_FILENO, FETCH_NAME " was not found\n");
	_exit(127);
}

int clif_sync_start(struct clif_sync *s, tam_loop_t *loop, const char *account,
		    clif_sync_done_fn done, void *user)
{
	int fds[2], saved;
	pid_t pid;

	if (clif_sync_running(s)) {
		errno = EBUSY;
		return -1;
	}
	if (pipe(fds) < 0)
		return -1;
	if (fcntl(fds[0], F_SETFD, FD_CLOEXEC) < 0 ||
	    fcntl(fds[1], F_SETFD, FD_CLOEXEC) < 0 ||
	    fcntl(fds[0], F_SETFL, O_NONBLOCK) < 0 || (pid = fork()) < 0) {
		saved = errno;
		close(fds[0]);
		close(fds[1]);
		errno = saved;
		return -1;
	}
	if (pid == 0)
		child(account, fds[1]);
	close(fds[1]);
	s->loop = loop;
	s->pid = pid;
	s->fd = fds[0];
	s->len = 0;
	s->cancelled = false;
	s->done = done;
	s->user = user;
	if (tam_loop_watch(loop, s->fd, TAM_FD_READ, on_output, s) < 0 ||
	    tam_loop_add_child(loop, pid, on_exit_of, s) < 0) {
		saved = errno;
		clif_sync_stop(s);
		errno = saved;
		return -1;
	}
	return 0;
}

void clif_sync_cancel(struct clif_sync *s)
{
	if (!clif_sync_running(s))
		return;
	s->cancelled = true;
	(void)kill(s->pid, SIGTERM);
}

void clif_sync_stop(struct clif_sync *s)
{
	if (!clif_sync_running(s))
		return;
	(void)kill(s->pid, SIGTERM);
	tam_loop_remove_child(s->loop, s->pid);
	while (waitpid(s->pid, NULL, 0) < 0 && errno == EINTR)
		;
	close_output(s);
	s->pid = 0;
}
