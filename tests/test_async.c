/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Runs the built tam-clif in a pseudo-terminal with a fake mbsync and a fake
 * filter that can be held, so keys are tried while each one is running.
 * Usage: test_async BUILD_DIR
 */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define WAIT_MS 20000
#define SCR_ROWS 40
#define SCR_COLS 160

static char work[256];
static char seen[1 << 20];
static size_t seen_len;
static char scr[SCR_ROWS][SCR_COLS];
static int scr_row, scr_col;
static enum { SCR_TEXT, SCR_ESC, SCR_CSI, SCR_OSC, SCR_OSC_ESC } scr_st;
static int scr_par[8], scr_np;
static bool scr_have_num;
static int master = -1, events = -1, gate = -1;
static pid_t clif;

static void scr_clear(void)
{
	memset(scr, ' ', sizeof scr);
	scr_row = 0;
	scr_col = 0;
}

static void scr_feed(const char *bytes, size_t len)
{
	for (size_t i = 0; i < len; i++) {
		unsigned char c = (unsigned char)bytes[i];

		switch (scr_st) {
		case SCR_TEXT:
			if (c == '\033') {
				scr_st = SCR_ESC;
			} else if (c == '\r') {
				scr_col = 0;
			} else if (c == '\n') {
				if (scr_row + 1 < SCR_ROWS)
					scr_row++;
			} else if (c >= 0x20 && c != 0x7f) {
				if ((c & 0xc0) != 0x80 && scr_row >= 0 &&
				    scr_row < SCR_ROWS && scr_col >= 0 &&
				    scr_col < SCR_COLS) {
					scr[scr_row][scr_col] =
						c < 0x7f ? (char)c : ' ';
					scr_col++;
				}
			}
			break;
		case SCR_ESC:
			if (c == '[') {
				scr_st = SCR_CSI;
				scr_np = 0;
				scr_par[0] = 0;
				scr_have_num = false;
			} else if (c == ']') {
				scr_st = SCR_OSC;
			} else {
				scr_st = SCR_TEXT;
			}
			break;
		case SCR_CSI:
			if (c >= '0' && c <= '9') {
				if (scr_np < 8)
					scr_par[scr_np] = scr_par[scr_np] * 10 + (c - '0');
				scr_have_num = true;
			} else if (c == ';') {
				if (scr_np < 7) {
					scr_np++;
					scr_par[scr_np] = 0;
				}
				scr_have_num = false;
			} else if (c >= 0x20 && c <= 0x3f) {
				/* intermediate/private bytes such as '?' */
			} else {
				int count = (scr_np > 0 || scr_have_num) ? scr_np + 1 : 0;

				if (c == 'H' || c == 'f') {
					int r = (count >= 1 && scr_par[0] > 0) ? scr_par[0] - 1 : 0;
					int col = (count >= 2 && scr_par[1] > 0) ? scr_par[1] - 1 : 0;

					if (r >= SCR_ROWS) r = SCR_ROWS - 1;
					if (col >= SCR_COLS) col = SCR_COLS - 1;
					scr_row = r;
					scr_col = col;
				} else if (c == 'J' && count >= 1 && scr_par[0] == 2) {
					scr_clear();
				} else if (c == 'K' && (count == 0 || scr_par[0] == 0)) {
					if (scr_row >= 0 && scr_row < SCR_ROWS && scr_col >= 0) {
						for (int k = scr_col; k < SCR_COLS; k++)
							scr[scr_row][k] = ' ';
					}
				} else if (c == 'h' && count >= 1 && scr_par[0] == 1049) {
					scr_clear();
				}
				scr_st = SCR_TEXT;
			}
			break;
		case SCR_OSC:
			if (c == '\007')
				scr_st = SCR_TEXT;
			else if (c == '\033')
				scr_st = SCR_OSC_ESC;
			break;
		case SCR_OSC_ESC:
			scr_st = (c == '\\') ? SCR_TEXT : SCR_OSC;
			break;
		}
	}
}

static bool scr_has(const char *want)
{
	size_t wlen = strlen(want);

	for (int r = 0; r < SCR_ROWS; r++) {
		if (memmem(scr[r], SCR_COLS, want, wlen) != NULL)
			return true;
	}
	return false;
}

static void die(const char *what)
{
	fprintf(stderr, "async test FAILED: %s\n", what);
	if (seen_len > 0) {
		size_t start = seen_len > 800 ? seen_len - 800 : 0;

		for (size_t i = start; i < seen_len; i++) {
			unsigned char c = (unsigned char)seen[i];

			if (c == '\033')
				fputs("\\e", stderr);
			else if (c < 0x20 || c >= 0x7f)
				fprintf(stderr, "\\x%02x", c);
			else
				fputc(c, stderr);
		}
		fputc('\n', stderr);
	}
	if (clif > 0)
		kill(clif, SIGKILL);
	exit(1);
}

static const char *at(const char *rel)
{
	static char path[4][512];
	static int i;

	i = (i + 1) % 4;
	snprintf(path[i], sizeof path[i], "%s/%s", work, rel);
	return path[i];
}

static void put(const char *rel, const char *text, mode_t mode)
{
	FILE *f = fopen(at(rel), "w");

	if (!f || fputs(text, f) == EOF || fclose(f) != 0 ||
	    chmod(at(rel), mode) != 0)
		die(rel);
}

static long now_ms(void)
{
	struct timespec t;

	clock_gettime(CLOCK_MONOTONIC, &t);
	return t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

/* Read until the output or screen since the last key holds `want`. */
static void expect(const char *want)
{
	long end = now_ms() + WAIT_MS;

	while (!memmem(seen, seen_len, want, strlen(want)) && !scr_has(want)) {
		struct pollfd p = { .fd = master, .events = POLLIN };
		long left = end - now_ms();
		ssize_t n;

		if (left <= 0 || poll(&p, 1, (int)left) <= 0)
			die(want);
		if (seen_len > sizeof seen - 8192)
			seen_len = 0;
		n = read(master, seen + seen_len, sizeof seen - 1 - seen_len);
		if (n <= 0)
			die(want);
		scr_feed(seen + seen_len, (size_t)n);
		seen_len += (size_t)n;
		seen[seen_len] = '\0';
	}
}

static void key(const char *bytes)
{
	/* Forget what was drawn before this key. */
	struct pollfd p = { .fd = master, .events = POLLIN };
	ssize_t r;

	while (poll(&p, 1, 0) > 0 && (r = read(master, seen, 4096)) > 0)
		scr_feed(seen, (size_t)r);
	seen_len = 0;
	if (write(master, bytes, strlen(bytes)) != (ssize_t)strlen(bytes))
		die("write");
}

/* The next line a fake wrote when it started: its words and process id. */
static pid_t started(const char *want)
{
	char line[256];
	size_t n = 0;
	char *space;

	while (n + 1 < sizeof line) {
		struct pollfd p = { .fd = events, .events = POLLIN };

		if (poll(&p, 1, WAIT_MS) <= 0 || read(events, line + n, 1) != 1)
			die("a fake did not start");
		if (line[n] == '\n')
			break;
		n++;
	}
	line[n] = '\0';
	space = strrchr(line, ' ');
	if (!space || strncmp(line, want, strlen(want)) != 0)
		die(line);
	return (pid_t)atol(space + 1);
}

static void release(void)
{
	if (write(gate, "go\n", 3) != 3)
		die("gate");
}

/* A killed grandchild may take a moment to be collected. */
static void gone(pid_t pid)
{
	long end = now_ms() + WAIT_MS;

	while (kill(pid, 0) == 0) {
		if (now_ms() > end)
			die("a child was left running");
		usleep(10000);
	}
}

static void start(const char *build)
{
	struct winsize ws = { .ws_row = 40, .ws_col = 160 };
	char bin[1024], path[2048];
	const char *name;

	master = posix_openpt(O_RDWR | O_NOCTTY | O_CLOEXEC);
	if (master < 0 || grantpt(master) < 0 || unlockpt(master) < 0 ||
	    !(name = ptsname(master)) || ioctl(master, TIOCSWINSZ, &ws) < 0)
		die("pty");
	snprintf(bin, sizeof bin, "%s/tam-clif", build);
	snprintf(path, sizeof path, "%s/bin:%s:%s", work, build,
		 getenv("PATH"));
	clif = fork();
	if (clif < 0)
		die("fork");
	if (clif == 0) {
		int fd;

		setsid();
		fd = open(name, O_RDWR);
		if (fd < 0 || ioctl(fd, TIOCSCTTY, 0) < 0)
			_exit(126);
		dup2(fd, 0);
		dup2(fd, 1);
		dup2(fd, 2);
		setenv("HOME", at("home"), 1);
		setenv("WORK", work, 1);
		setenv("PATH", path, 1);
		setenv("TERM", "xterm", 1);
		setenv("GPG_TTY", name, 1);
		unsetenv("XDG_CONFIG_HOME");
		unsetenv("XDG_STATE_HOME");
		execl(bin, "tam-clif", (char *)NULL);
		_exit(127);
	}
}

static void setup(void)
{
	static const char *const dirs[] = {
		"bin", "home", "home/.config", "home/.config/tamlinux",
		"home/.config/tamlinux/tam-clif", "home/Mail",
		"home/Mail/cur", "home/Mail/new", "home/Mail/tmp",
	};
	char ini[512];
	const char *tmp = getenv("TMPDIR");

	snprintf(work, sizeof work, "%s/tam-clif-async.XXXXXX",
		 tmp ? tmp : "/tmp");
	if (!mkdtemp(work))
		die("mkdtemp");
	for (size_t i = 0; i < sizeof dirs / sizeof dirs[0]; i++)
		if (mkdir(at(dirs[i]), 0700) != 0)
			die(dirs[i]);
	snprintf(ini, sizeof ini, "[account.mine]\nmaildir = %s\n",
		 at("home/Mail"));
	put("home/.config/tamlinux/tam-clif/accounts.ini", ini, 0600);
	put("home/.config/tamlinux/tam-clif/tam-clif.ini",
	    "[filters]\ntext/html = slowfilter\n", 0600);
	put("home/Mail/cur/1.a:2,S",
	    "From: a@example.org\nSubject: first-letter\n"
	    "Content-Type: text/html\n\n<p>hello</p>\n", 0600);
	/* One argument, no terminal, no GPG_TTY. */
	put("bin/mbsync",
	    "#!/bin/sh\n"
	    "[ \"$#\" = 1 ] && [ \"$1\" = mine ] || exit 2\n"
	    "if (: </dev/tty) 2>/dev/null || [ -n \"${GPG_TTY:-}\" ]; then\n"
	    "  echo 'the terminal is in reach' >&2; exit 3\n"
	    "fi\n"
	    "if [ -e \"$WORK/refuse\" ]; then echo boom >&2; exit 1; fi\n"
	    "echo \"mbsync $$\" > \"$WORK/events\"\n"
	    "read -r _ < \"$WORK/gate\"\n"
	    "mkdir -p \"$HOME/Mail/.Later/cur\" \"$HOME/Mail/.Later/new\""
	    " \"$HOME/Mail/.Later/tmp\"\n"
	    "printf 'Subject: second-letter\\n\\nhi\\n'"
	    " > \"$HOME/Mail/new/2.b\"\n", 0700);
	put("bin/slowfilter",
	    "#!/bin/sh\n"
	    "echo \"filter $$\" > \"$WORK/events\"\n"
	    "read -r _ < \"$WORK/gate\"\n"
	    "echo FILTERED-TEXT\n", 0700);
	if (mkfifo(at("events"), 0600) || mkfifo(at("gate"), 0600))
		die("mkfifo");
	/* Held open so that no side blocks on opening or sees an end. */
	events = open(at("events"), O_RDWR | O_CLOEXEC);
	gate = open(at("gate"), O_RDWR | O_CLOEXEC);
	if (events < 0 || gate < 0)
		die("fifo");
}

int main(int argc, char **argv)
{
	char *build;
	int status;
	pid_t child;

	build = argc == 2 ? realpath(argv[1], NULL) : NULL;
	if (!build)
		die("usage: test_async BUILD_DIR");
	setup();
	start(build);
	expect("first-letter");
	key("\t\t"); /* from the tabs to the message list */
	expect("first-letter");

	/* A slow filter leaves the keys working, and \ can be typed. */
	key("\r");
	expect("[filtering...]");
	child = started("filter");
	key("/hel");
	expect("Find:");
	expect("hel");
	key("\r");
	expect("[filtering...]");
	release();
	expect("FILTERED-TEXT");
	gone(child);
	key("q");
	expect("first-letter");

	/* Closing the message stops its filter; so does Ctrl+\. */
	key("\r");
	child = started("filter");
	key("q");
	gone(child);
	key("\r");
	child = started("filter");
	key("\x1c");
	expect("filter cancelled");
	gone(child);
	key("q");
	expect("first-letter");

	/* A slow download: keys work, then the new mail appears. */
	key("\x15");
	expect("downloading mail");
	child = started("mbsync");
	key("/abc");
	expect("Find:");
	expect("abc");
	key("\033"); /* in the prompt Esc ends the prompt, not the download */
	usleep(70000);
	key("\x15");
	expect("downloading mail");
	release();
	expect("mail downloaded");
	expect("second-letter");
	expect("Later"); /* a folder the download made */
	gone(child);

	/* Cancel. */
	key("\x15");
	child = started("mbsync");
	key("\x1c");
	expect("download cancelled");
	gone(child);

	/* A failure is one line. */
	put("refuse", "", 0600);
	key("\x15");
	expect("download failed (1): boom");
	unlink(at("refuse"));

	/* Quitting stops a running download. */
	key("\x15");
	child = started("mbsync");
	key("\x11");
	gone(child);
	{
		/* Keep the terminal drained so that the exit cannot block. */
		struct pollfd p = { .fd = master, .events = POLLIN };

		while (poll(&p, 1, WAIT_MS) > 0 && read(master, seen, 4096) > 0)
			;
	}
	if (waitpid(clif, &status, 0) != clif || !WIFEXITED(status) ||
	    WEXITSTATUS(status) != 0)
		die("tam-clif did not end cleanly");
	clif = 0;

	{
		char cmd[320];

		snprintf(cmd, sizeof cmd, "rm -rf '%s'", work);
		if (system(cmd) != 0)
			die("cannot remove the work folder");
	}
	free(build);
	puts("async test passed");
	return 0;
}
