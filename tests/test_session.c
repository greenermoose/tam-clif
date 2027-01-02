/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Unit and PTY tests for the 0.1.2 terminal session.
 */
#define _GNU_SOURCE
#include "accounts.h"
#include "session.h"

#include "maildir.h"

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

static int failures;

#define CHECK(cond) do { \
	if (!(cond)) { \
		fprintf(stderr, "%s:%d: CHECK failed: %s\n", \
		        __FILE__, __LINE__, #cond); \
		failures++; \
	} \
} while (0)

static void test_display(void)
{
	struct clif_config cfg;
	struct clif_display d;

	CHECK(clif_config_init(&cfg) == 0);
	d = clif_display_detect(&cfg, "linux", NULL, 16, false);
	CHECK(d.ascii == true && d.color == true && d.sync_output == false);
	d = clif_display_detect(&cfg, "dumb", NULL, 16, false);
	CHECK(d.ascii == true && d.color == true);
	d = clif_display_detect(&cfg, "xterm-256color", "1", 256, true);
	CHECK(d.ascii == true && d.color == false && d.sync_output == true);
	d = clif_display_detect(&cfg, "xterm", NULL, 0, false);
	CHECK(d.ascii == false && d.color == false);

	cfg.ui.ascii = CLIF_ASCII_YES;
	d = clif_display_detect(&cfg, "xterm", NULL, 256, true);
	CHECK(d.ascii == true && d.color == true);
	cfg.ui.ascii = CLIF_ASCII_NO;
	d = clif_display_detect(&cfg, "linux", NULL, 16, false);
	CHECK(d.ascii == false && d.color == true);
	clif_config_free(&cfg);
}

static void test_keys(void)
{
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t p;
	tam_key_event_t ev;

	CHECK(clif_config_init(&cfg) == 0);
	clif_session_init(&s, &cfg, "xterm", NULL);
	tam_key_init(&p);
	CHECK(tam_key_feed(&p, "\x0c\x10\x11l", 4) == 4);

	CHECK(tam_key_next(&p, &ev) == 1);
	CHECK(clif_session_key(&s, &ev) == CLIF_KEY_REDRAW);
	CHECK(s.need_draw == true && s.clear_screen == true && s.running);
	s.need_draw = false;
	s.clear_screen = false;

	CHECK(tam_key_next(&p, &ev) == 1);
	CHECK(clif_session_key(&s, &ev) == CLIF_KEY_PAUSE);
	CHECK(s.need_draw == false && s.clear_screen == false && s.running);

	CHECK(tam_key_next(&p, &ev) == 1);
	CHECK(clif_session_key(&s, &ev) == CLIF_KEY_QUIT);
	CHECK(s.running == false);

	clif_session_init(&s, &cfg, "xterm", NULL);
	bool was_drawing = s.need_draw;
	tam_key_init(&p);
	CHECK(tam_key_feed(&p, "l", 1) == 1);
	CHECK(tam_key_next(&p, &ev) == 1);
	CHECK(clif_session_key(&s, &ev) == CLIF_KEY_NONE);
	CHECK(s.need_draw == was_drawing && s.running == true);

	/* S and Ctrl+S save only with an open view; elsewhere no-ops. */
	CHECK(tam_key_feed(&p, "S", 1) == 1);
	CHECK(tam_key_next(&p, &ev) == 1);
	CHECK(clif_session_key(&s, &ev) == CLIF_KEY_NONE);
	CHECK(tam_key_feed(&p, "\x13", 1) == 1);
	CHECK(tam_key_next(&p, &ev) == 1);
	CHECK(clif_session_key(&s, &ev) == CLIF_KEY_NONE);

	clif_session_init(&s, &cfg, "xterm", NULL);
	tam_key_init(&p);
	CHECK(tam_key_feed(&p, "\t\033[Z\033i", 6) == 6);
	CHECK(tam_key_next(&p, &ev) == 1);
	CHECK(clif_session_key(&s, &ev) == CLIF_KEY_FOCUS_NEXT);
	CHECK(s.state.focus == CLIF_PANE_FOLDERS && s.need_draw);
	s.need_draw = false;
	CHECK(tam_key_next(&p, &ev) == 1);
	CHECK(clif_session_key(&s, &ev) == CLIF_KEY_FOCUS_PREV);
	CHECK(s.state.focus == CLIF_PANE_TABS);
	CHECK(tam_key_next(&p, &ev) == 1);
	CHECK(clif_session_key(&s, &ev) == CLIF_KEY_FOCUS_PREV);
	CHECK(s.state.focus == CLIF_PANE_PROMPT);
	CHECK(clif_session_context(&s) == CLIF_CTX_DEFAULT);

	/* Forbidden chords are always refused by session dispatch. */
	tam_key_event_t forb = {
		.type = TAM_KEY_LEFT,
		.mods = TAM_MOD_ALT
	};
	CHECK(clif_session_key(&s, &forb) == CLIF_KEY_NONE);
	forb = (tam_key_event_t){
		.type = TAM_KEY_CHAR,
		.codepoint = '[',
		.mods = TAM_MOD_ALT
	};
	CHECK(clif_session_key(&s, &forb) == CLIF_KEY_NONE);

	/* Context-guarded Ctrl chords no-op in [messages]; q quits in [messages]. */
	s.state.focus = CLIF_PANE_MESSAGES;
	CHECK(clif_session_context(&s) == CLIF_CTX_MESSAGES);
	tam_key_init(&p);
	CHECK(tam_key_feed(&p, "\x12\x0b\x13q", 4) == 4);
	CHECK(tam_key_next(&p, &ev) == 1);
	CHECK(clif_session_key(&s, &ev) == CLIF_KEY_NONE); /* Ctrl+R */
	CHECK(tam_key_next(&p, &ev) == 1);
	CHECK(clif_session_key(&s, &ev) == CLIF_KEY_NONE); /* Ctrl+K */
	CHECK(tam_key_next(&p, &ev) == 1);
	CHECK(clif_session_key(&s, &ev) == CLIF_KEY_NONE); /* Ctrl+S */
	CHECK(tam_key_next(&p, &ev) == 1);
	CHECK(clif_session_key(&s, &ev) == CLIF_KEY_QUIT); /* q */
	CHECK(s.running == false);

	clif_config_free(&cfg);
}

static void test_navigation(void)
{
	static char names[30][16];
	struct clif_message messages[30];
	for (int i = 0; i < 30; i++) {
		snprintf(names[i], sizeof names[i], "m%02d", i);
		messages[i] = (struct clif_message){ names[i], names[i] };
	}
	struct clif_mailbox boxes[] = {{ "inbox", "INBOX", messages, 30 }};
	struct clif_account accounts[] = {{ "personal", "personal", boxes, 1, NULL }};
	struct clif_snapshot snapshot = { accounts, 1 };
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t p;
	tam_key_event_t ev;
	/* Down, j, k, End, Home, G, Home, PageDown, PageUp, Space, b, Enter */
	static const char keys[] = "\033[Bjk\033[F\033[HG\033[H\033[6~\033[5~ b\x0a";
	static const long expect[] = { 1, 2, 1, 29, 0, 29, 0, -1, 0, -1, 0, 0 };

	CHECK(clif_config_init(&cfg) == 0);
	clif_session_init(&s, &cfg, "xterm", NULL);
	s.snapshot = &snapshot;
	CHECK(clif_state_reconcile(&s.state, &snapshot) == 0);
	long page = s.layout.panes[CLIF_PANE_MESSAGES].rows - 2;
	CHECK(page > 1 && page < 29);

	/* Outside the message pane the keys do nothing. */
	tam_key_init(&p);
	CHECK(tam_key_feed(&p, "j", 1) == 1);
	CHECK(tam_key_next(&p, &ev) == 1);
	CHECK(clif_session_key(&s, &ev) == CLIF_KEY_NONE);
	CHECK(clif_state_cursor_index(&s.state, &boxes[0]) == 0);

	s.state.focus = CLIF_PANE_MESSAGES;
	tam_key_init(&p);
	CHECK(tam_key_feed(&p, keys, sizeof keys - 1) == (int)(sizeof keys - 1));
	for (size_t i = 0; i < sizeof expect / sizeof expect[0]; i++) {
		s.need_draw = false;
		CHECK(tam_key_next(&p, &ev) == 1);
		enum clif_key_action action = clif_session_key(&s, &ev);
		long want = expect[i] < 0 ? page : expect[i];
		if (i + 1 == sizeof expect / sizeof expect[0]) {
			/* Enter opens; without a maildir the pager stays closed. */
			CHECK(action == CLIF_KEY_OPEN);
			CHECK(s.view.open == false);
		} else {
			CHECK(action == CLIF_KEY_MOVE);
		}
		if (clif_state_cursor_index(&s.state, &boxes[0]) != (size_t)want)
			fprintf(stderr, "key %zu: cursor %zu, want %ld\n", i,
			        clif_state_cursor_index(&s.state, &boxes[0]), want);
		CHECK(clif_state_cursor_index(&s.state, &boxes[0]) == (size_t)want);
	}

	/* u and * are no-ops without a maildir path to rename (0.4.3). */
	tam_key_init(&p);
	CHECK(tam_key_feed(&p, "u*", 2) == 2);
	CHECK(tam_key_next(&p, &ev) == 1);
	CHECK(clif_session_key(&s, &ev) == CLIF_KEY_NONE);
	CHECK(tam_key_next(&p, &ev) == 1);
	CHECK(clif_session_key(&s, &ev) == CLIF_KEY_NONE);
	clif_state_free(&s.state);
	clif_config_free(&cfg);
}

static void test_folder_keys(void)
{
	struct clif_message inbox_msgs[] = {{ "a", "A" }};
	struct clif_mailbox boxes[] = {
		{ ".", "INBOX", inbox_msgs, 1 },
		{ ".Lists", "Lists", NULL, 0 },
	};
	struct clif_account accounts[] = {{ "personal", "personal", boxes, 2, NULL }};
	struct clif_snapshot snapshot = { accounts, 1 };
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t p;
	tam_key_event_t ev;

	CHECK(clif_config_init(&cfg) == 0);
	clif_session_init(&s, &cfg, "xterm", NULL);
	s.snapshot = &snapshot;
	CHECK(clif_state_reconcile(&s.state, &snapshot) == 0);
	s.state.focus = CLIF_PANE_FOLDERS;

	tam_key_init(&p);
	CHECK(tam_key_feed(&p, "j", 1) == 1);
	CHECK(tam_key_next(&p, &ev) == 1);
	CHECK(clif_session_key(&s, &ev) == CLIF_KEY_MOVE);
	CHECK(strcmp(s.state.folder_id, ".Lists") == 0);
	CHECK(strcmp(s.state.mailbox_id, ".") == 0);

	/* Enter opens the highlight and focuses Messages (no disk without maildir). */
	tam_key_init(&p);
	CHECK(tam_key_feed(&p, "\r", 1) == 1);
	CHECK(tam_key_next(&p, &ev) == 1);
	CHECK(clif_session_key(&s, &ev) == CLIF_KEY_SWITCH);
	CHECK(s.state.focus == CLIF_PANE_MESSAGES);
	CHECK(strcmp(s.state.mailbox_id, ".Lists") == 0);

	clif_state_free(&s.state);
	clif_config_free(&cfg);
}

static void write_file(const char *path, const char *text)
{
	FILE *f = fopen(path, "w");
	CHECK(f != NULL);
	if (f) {
		fputs(text, f);
		fclose(f);
	}
}

/* Open a real Maildir message, exercise pager keys, and close. */
static void test_view_keys(void)
{
	char dir[] = "/tmp/tam-clif-session-view-XXXXXX";
	char path[512];
	struct clif_message messages[2];
	char name0[] = "1000.M1P1.host:2,S";
	char name1[] = "1001.M2P1.host:2,S";
	static const char msg0[] =
		"MIME-Version: 1.0\n"
		"From: a@example.org\n"
		"Subject: First\n"
		"Content-Type: multipart/alternative; boundary=\"b\"\n"
		"\n"
		"--b\n"
		"Content-Type: text/plain\n"
		"\n"
		"plain-a\n"
		"--b\n"
		"Content-Type: text/html\n"
		"\n"
		"<p>html-a</p>\n"
		"--b--\n";
	static const char msg1[] =
		"From: b@example.org\n"
		"Subject: Second\n"
		"\n"
		"body-b\n";
	struct clif_mailbox boxes[] = {{ ".", "INBOX", messages, 2 }};
	struct clif_account accounts[] = {
		{ "personal", "personal", boxes, 1, NULL }
	};
	struct clif_snapshot snapshot = { accounts, 1 };
	struct clif_config cfg;
	struct clif_session s;
	tam_key_parser_t p;
	tam_key_event_t ev;

	CHECK(mkdtemp(dir) != NULL);
	snprintf(path, sizeof path, "%s/cur", dir);
	CHECK(mkdir(path, 0700) == 0);
	snprintf(path, sizeof path, "%s/new", dir);
	CHECK(mkdir(path, 0700) == 0);
	snprintf(path, sizeof path, "%s/tmp", dir);
	CHECK(mkdir(path, 0700) == 0);
	snprintf(path, sizeof path, "%s/cur/%s", dir, name0);
	write_file(path, msg0);
	snprintf(path, sizeof path, "%s/cur/%s", dir, name1);
	write_file(path, msg1);
	messages[0] = (struct clif_message){ name0, "First" };
	messages[1] = (struct clif_message){ name1, "Second" };
	accounts[0].maildir = dir;

	CHECK(clif_config_init(&cfg) == 0);
	clif_session_init(&s, &cfg, "xterm", NULL);
	s.snapshot = &snapshot;
	CHECK(clif_state_reconcile(&s.state, &snapshot) == 0);
	s.state.focus = CLIF_PANE_MESSAGES;

	tam_key_init(&p);
	CHECK(tam_key_feed(&p, "\r", 1) == 1);
	CHECK(tam_key_next(&p, &ev) == 1);
	CHECK(clif_session_key(&s, &ev) == CLIF_KEY_OPEN);
	CHECK(s.view.open);
	CHECK(strstr(s.view.title, "First") != NULL);

	tam_key_init(&p);
	CHECK(tam_key_feed(&p, "j", 1) == 1);
	CHECK(tam_key_next(&p, &ev) == 1);
	CHECK(clif_session_key(&s, &ev) == CLIF_KEY_MOVE);

	tam_key_init(&p);
	CHECK(tam_key_feed(&p, "]", 1) == 1);
	CHECK(tam_key_next(&p, &ev) == 1);
	CHECK(clif_session_key(&s, &ev) == CLIF_KEY_PART);
	CHECK(clif_view_current_part(&s.view) != NULL);
	CHECK(strcmp(clif_view_current_part(&s.view)->subtype, "html") == 0);

	tam_key_init(&p);
	CHECK(tam_key_feed(&p, "H", 1) == 1);
	CHECK(tam_key_next(&p, &ev) == 1);
	CHECK(clif_session_key(&s, &ev) == CLIF_KEY_HEADERS);
	CHECK(s.view.show_raw_headers);

	tam_key_init(&p);
	CHECK(tam_key_feed(&p, "J", 1) == 1);
	CHECK(tam_key_next(&p, &ev) == 1);
	CHECK(clif_session_key(&s, &ev) == CLIF_KEY_OPEN);
	CHECK(s.view.open);
	CHECK(strstr(s.view.title, "Second") != NULL);

	tam_key_init(&p);
	CHECK(tam_key_feed(&p, "q", 1) == 1);
	CHECK(tam_key_next(&p, &ev) == 1);
	CHECK(clif_session_key(&s, &ev) == CLIF_KEY_CLOSE);
	CHECK(s.view.open == false);

	/* Ctrl+O opens again. */
	tam_key_init(&p);
	CHECK(tam_key_feed(&p, "\x0f", 1) == 1);
	CHECK(tam_key_next(&p, &ev) == 1);
	CHECK(clif_session_key(&s, &ev) == CLIF_KEY_OPEN);
	CHECK(s.view.open);

	tam_key_init(&p);
	CHECK(tam_key_feed(&p, "\x04", 1) == 1);
	CHECK(tam_key_next(&p, &ev) == 1);
	CHECK(clif_session_key(&s, &ev) == CLIF_KEY_CLOSE);
	CHECK(s.view.open == false);

	clif_view_close(&s.view);
	clif_state_free(&s.state);
	clif_config_free(&cfg);
	snprintf(path, sizeof path, "rm -rf '%s'", dir);
	if (system(path) != 0)
		fprintf(stderr, "could not run: %s\n", path);
}

static void nap(int ms)
{
	struct timespec pause = { ms / 1000, (ms % 1000) * 1000000L };
	nanosleep(&pause, NULL);
}

static int open_pty(int *slave)
{
	int master = posix_openpt(O_RDWR | O_NOCTTY);
	if (master < 0 || grantpt(master) < 0 || unlockpt(master) < 0)
		return -1;
	*slave = open(ptsname(master), O_RDWR | O_NOCTTY);
	return *slave < 0 ? -1 : master;
}

static size_t drain_append(int master, char *out, size_t *len, size_t cap)
{
	int flags = fcntl(master, F_GETFL);
	if (*len + 1 >= cap)
		return *len;
	if (flags >= 0)
		(void)fcntl(master, F_SETFL, flags | O_NONBLOCK);
	for (;;) {
		ssize_t n = read(master, out + *len, cap - 1 - *len);
		if (n <= 0)
			break;
		*len += (size_t)n;
		out[*len] = '\0';
		if (*len + 1 >= cap)
			break;
	}
	if (flags >= 0)
		(void)fcntl(master, F_SETFL, flags);
	return *len;
}

static bool wait_output(int master, const char *needle, char *out, size_t *len,
                        size_t cap)
{
	for (int i = 0; i < 100; i++) {
		drain_append(master, out, len, cap);
		if (strstr(out, needle) != NULL)
			return true;
		nap(20);
	}
	return false;
}

static bool wait_stopped(pid_t pid, int *status)
{
	for (int i = 0; i < 100; i++) {
		pid_t r = waitpid(pid, status, WUNTRACED | WNOHANG);
		if (r == pid)
			return WIFSTOPPED(*status) != 0;
		if (r < 0 && errno != EINTR)
			return false;
		nap(20);
	}
	return false;
}

static bool wait_exited(pid_t pid, int *status)
{
	for (int i = 0; i < 100; i++) {
		pid_t r = waitpid(pid, status, WNOHANG);
		if (r == pid)
			return WIFEXITED(*status) != 0;
		if (r < 0 && errno != EINTR)
			return false;
		nap(20);
	}
	return false;
}

/* Drive a real session under a PTY: raw mode, pause, resize and quit. */
static bool run_pty_session(void)
{
	int slave = -1;
	int master = open_pty(&slave);
	pid_t pid = -1;
	int status = 0;
	struct termios before, now;
	struct winsize ws = { .ws_row = 24, .ws_col = 80 };
	char out[8192];
	size_t len = 0;
	bool ok = false;

	if (master < 0 || tcgetattr(slave, &before) < 0 ||
	    ioctl(master, TIOCSWINSZ, &ws) < 0)
		goto cleanup;

	pid = fork();
	if (pid < 0)
		goto cleanup;
	if (pid == 0) {
		(void)setsid();
		(void)ioctl(slave, TIOCSCTTY, 0);
		if (dup2(slave, STDIN_FILENO) < 0 || dup2(slave, STDOUT_FILENO) < 0)
			_exit(2);
		(void)close(master);
		(void)close(slave);
		(void)setenv("TERM", "xterm-256color", 1);
		(void)unsetenv("NO_COLOR");
		struct clif_config cfg;
		if (clif_config_init(&cfg) < 0)
			_exit(2);
		char err[300] = "";
		int rc = clif_session_run(&cfg, NULL, err, sizeof err);
		clif_config_free(&cfg);
		_exit(rc == 0 ? 0 : 3);
	}

	if (!wait_output(master, "tam-clif", out, &len, sizeof out))
		goto cleanup;
	if (strstr(out, "\033[?1049h") == NULL ||
	    strstr(out, "│") == NULL ||
	    strstr(out, "INBOX") == NULL)
		goto cleanup;
	if (tcgetattr(slave, &now) < 0 ||
	    (now.c_lflag & (ICANON | ECHO)) != 0)
		goto cleanup;

	if (write(master, "\x10", 1) != 1 || !wait_stopped(pid, &status))
		goto cleanup;
	if (tcgetattr(slave, &now) < 0 || now.c_lflag != before.c_lflag)
		goto cleanup;
	drain_append(master, out, &len, sizeof out);
	if (strstr(out, "\033[?1049l") == NULL)
		goto cleanup;

	/* Ignore the alt-screen-on bytes from startup and wait for the resume. */
	len = 0;
	out[0] = '\0';
	if (kill(pid, SIGCONT) < 0 ||
	    !wait_output(master, "\033[?1049h", out, &len, sizeof out))
		goto cleanup;

	len = 0;
	out[0] = '\0';
	if (write(master, "\t", 1) != 1 ||
	    !wait_output(master, "*Folders", out, &len, sizeof out))
		goto cleanup;

	/* Open and close the shared Guide (Meta+G or g). */
	if (tam_tty_guide_request(master)) {
		len = 0;
		out[0] = '\0';
		if (!wait_output(master, "Guide", out, &len, sizeof out))
			goto cleanup;
		len = 0;
		out[0] = '\0';
		if (write(master, "\033", 1) != 1 ||
		    !wait_output(master, "Welcome", out, &len, sizeof out))
			goto cleanup;
	}

	/* Live key reload via tam_tui_keys_signal (when XDG_RUNTIME_DIR is set). */
	if (getenv("XDG_RUNTIME_DIR")) {
		len = 0;
		out[0] = '\0';
		if (tam_tui_keys_signal("tam-clif") != 0 ||
		    !wait_output(master, "reloaded keys", out, &len, sizeof out))
			goto cleanup;
	}

	ws.ws_row = 33;
	ws.ws_col = 101;
	len = 0;
	out[0] = '\0';
	if (ioctl(master, TIOCSWINSZ, &ws) < 0 || kill(pid, SIGWINCH) < 0 ||
	    !wait_output(master, "INBOX", out, &len, sizeof out))
		goto cleanup;

	if (write(master, "\x11", 1) != 1 || !wait_exited(pid, &status) ||
	    !WIFEXITED(status) || WEXITSTATUS(status) != 0)
		goto cleanup;
	if (tcgetattr(slave, &now) < 0 || now.c_lflag != before.c_lflag)
		goto cleanup;
	len = 0;
	out[0] = '\0';
	drain_append(master, out, &len, sizeof out);
	if (strstr(out, "\033[?1049l") == NULL)
		goto cleanup;
	ok = true;

cleanup:
	if (!ok && pid > 0) {
		(void)kill(pid, SIGKILL);
		(void)waitpid(pid, &status, 0);
	}
	if (slave >= 0)
		(void)close(slave);
	if (master >= 0)
		(void)close(master);
	return ok;
}

/* Drive a TERM=linux session with NO_COLOR: ASCII borders, no colour. */
static bool run_pty_linux(const char *bin)
{
	int slave = -1;
	int master = open_pty(&slave);
	pid_t pid = -1;
	int status = 0;
	struct termios before, now;
	struct winsize ws = { .ws_row = 24, .ws_col = 80 };
	char out[8192] = "";
	size_t len = 0;
	bool ok = false;

	if (master < 0 || tcgetattr(slave, &before) < 0 ||
	    ioctl(master, TIOCSWINSZ, &ws) < 0)
		goto cleanup;
	pid = fork();
	if (pid < 0)
		goto cleanup;
	if (pid == 0) {
		(void)setsid();
		(void)ioctl(slave, TIOCSCTTY, 0);
		if (dup2(slave, STDIN_FILENO) < 0 ||
		    dup2(slave, STDOUT_FILENO) < 0)
			_exit(2);
		(void)close(master);
		(void)close(slave);
		(void)setenv("TERM", "linux", 1);
		(void)setenv("NO_COLOR", "1", 1);
		if (bin) {
			execl(bin, bin, (char *)NULL);
			_exit(2);
		}
		struct clif_config cfg;
		if (clif_config_init(&cfg) < 0)
			_exit(2);
		char err[300] = "";
		int rc = clif_session_run(&cfg, NULL, err, sizeof err);
		clif_config_free(&cfg);
		_exit(rc == 0 ? 0 : 3);
	}

	if (!wait_output(master, "tam-clif", out, &len, sizeof out))
		goto cleanup;
	if (strstr(out, "┌") != NULL || strstr(out, "│") != NULL ||
	    strstr(out, "Folders") == NULL)
		goto cleanup;

	if (bin) {
		const char *first = strstr(out, "fixture-one ");
		const char *second = strstr(out, "fixture-two ");
		const char *inbox = strstr(out, "> INBOX");
		const char *nested = strstr(out, "Projects/Linux");
		if (!first || !second || first >= second || !inbox || !nested ||
		    inbox >= nested || !strstr(out, "Caf?") || !strstr(out, "Bad?Name") ||
		    strstr(out, "SecondOnly") ||
		    !strstr(out, "N  2026-01-01  Fixture Sender        Fixture") ||
		    strstr(out, "second-account-message") ||
		    strstr(out, "Welcome to tam-clif"))
			goto cleanup;
	} else if (!strstr(out, "Welcome to tam-clif")) {
		goto cleanup;
	}

	len = 0;
	out[0] = '\0';
	if (write(master, "\t", 1) != 1 ||
	    !wait_output(master, "*Folders", out, &len, sizeof out))
		goto cleanup;
	if (write(master, "\x11", 1) != 1 ||
	    !wait_exited(pid, &status) || !WIFEXITED(status) ||
	    WEXITSTATUS(status) != 0)
		goto cleanup;
	if (tcgetattr(slave, &now) < 0 || now.c_lflag != before.c_lflag)
		goto cleanup;
	ok = true;

cleanup:
	if (!ok && pid > 0) {
		(void)kill(pid, SIGKILL);
		(void)waitpid(pid, &status, 0);
	}
	if (slave >= 0)
		(void)close(slave);
	if (master >= 0)
		(void)close(master);
	return ok;
}

static void test_thread_keys(void)
{
	char dir[] = "/tmp/tam-clif-sess-thread-XXXXXX";
	CHECK(mkdtemp(dir) != NULL);
	char p[300];
	snprintf(p, sizeof p, "%s/cur", dir); CHECK(mkdir(p, 0700) == 0);
	snprintf(p, sizeof p, "%s/new", dir); CHECK(mkdir(p, 0700) == 0);
	snprintf(p, sizeof p, "%s/tmp", dir); CHECK(mkdir(p, 0700) == 0);

	FILE *f;
	snprintf(p, sizeof p, "%s/cur/1700000100.M1.h:2,S", dir);
	f = fopen(p, "w"); CHECK(f != NULL);
	if (f) {
		fputs("From: A <a@ex>\nSubject: Thread\n"
		      "Date: Tue, 14 Nov 2023 22:15:00 +0000\n"
		      "Message-ID: <t1@ex>\n\nRoot\n", f);
		fclose(f);
	}
	snprintf(p, sizeof p, "%s/cur/1700000200.M2.h:2,S", dir);
	f = fopen(p, "w"); CHECK(f != NULL);
	if (f) {
		fputs("From: B <b@ex>\nSubject: Re: Thread\n"
		      "Date: Tue, 14 Nov 2023 22:20:00 +0000\n"
		      "Message-ID: <t2@ex>\nReferences: <t1@ex>\n\nReply\n", f);
		fclose(f);
	}
	snprintf(p, sizeof p, "%s/cur/1700000300.M3.h:2,S", dir);
	f = fopen(p, "w"); CHECK(f != NULL);
	if (f) {
		fputs("From: C <c@ex>\nSubject: Solo\n"
		      "Date: Tue, 14 Nov 2023 22:25:00 +0000\n"
		      "Message-ID: <t3@ex>\n\nSolo\n", f);
		fclose(f);
	}

	snprintf(p, sizeof p, "%s/accounts.ini", dir);
	f = fopen(p, "w"); CHECK(f != NULL);
	if (f) {
		fprintf(f, "[account.test]\nmaildir = %s\n", dir);
		fclose(f);
	}

	struct clif_config cfg;
	struct clif_snapshot snap = { 0 };
	struct clif_session s;
	char err[256] = "";
	CHECK(clif_config_init(&cfg) == 0);
	CHECK(clif_accounts_load(p, &snap, err, sizeof err) == 0);
	clif_session_init(&s, &cfg, "xterm-256color", NULL);
	s.snapshot = &snap;
	CHECK(clif_state_reconcile(&s.state, &snap) == 0);
	s.state.focus = CLIF_PANE_MESSAGES;
	CHECK(clif_session_refresh_threads(&s) == 0);
	CHECK(s.threads.active);
	CHECK(s.threads.visible_count == 3);

	/* Move down to child t2, then press 't' to collapse thread: cursor snaps to t1. */
	tam_key_event_t down = { .type = TAM_KEY_CHAR, .codepoint = 'j' };
	tam_key_event_t toggle = { .type = TAM_KEY_CHAR, .codepoint = 't' };
	tam_key_event_t flag = { .type = TAM_KEY_CHAR, .codepoint = '*' };
	CHECK(clif_session_key(&s, &down) == CLIF_KEY_MOVE);
	CHECK(strcmp(s.state.cursor_key, "1700000200.M2.h") == 0);
	CHECK(clif_session_key(&s, &toggle) == CLIF_KEY_THREAD);
	CHECK(s.threads.visible_count == 2);
	CHECK(strcmp(s.state.cursor_key, "1700000100.M1.h") == 0);

	/* Flagging the collapsed root triggers rename + rescan; collapse survives. */
	CHECK(clif_session_key(&s, &flag) == CLIF_KEY_ACTION);
	CHECK(s.threads.visible_count == 2);

	/* Moving down skips collapsed child and lands on solo t3. */
	CHECK(clif_session_key(&s, &down) == CLIF_KEY_MOVE);
	CHECK(strcmp(s.state.cursor_key, "1700000300.M3.h") == 0);

	clif_session_free(&s);
	clif_accounts_free(&snap);
	clif_config_free(&cfg);

	snprintf(p, sizeof p, "%s/cur/1700000100.M1.h:2,FS", dir); unlink(p);
	snprintf(p, sizeof p, "%s/cur/1700000100.M1.h:2,S", dir); unlink(p);
	snprintf(p, sizeof p, "%s/cur/1700000200.M2.h:2,S", dir); unlink(p);
	snprintf(p, sizeof p, "%s/cur/1700000300.M3.h:2,S", dir); unlink(p);
	snprintf(p, sizeof p, "%s/accounts.ini", dir); unlink(p);
	snprintf(p, sizeof p, "%s/cur", dir); rmdir(p);
	snprintf(p, sizeof p, "%s/new", dir); rmdir(p);
	snprintf(p, sizeof p, "%s/tmp", dir); rmdir(p);
	rmdir(dir);
}

int main(int argc, char **argv)
{
	if (argc == 3 && strcmp(argv[1], "--accounts") == 0) {
		if (run_pty_linux(argv[2]))
			return 0;
		fprintf(stderr, "test_session: configured Maildir frame failed\n");
		return 1;
	}

	test_display();
	test_keys();
	test_navigation();
	test_folder_keys();
	test_view_keys();
	test_thread_keys();
	CHECK(run_pty_session() == true);
	CHECK(run_pty_linux(NULL) == true);
	if (failures != 0) {
		fprintf(stderr, "test_session: %d failure(s)\n", failures);
		return 1;
	}
	printf("test_session: display, keys, raw/pause/resize, ");
	printf("modern and linux frames passed\n");
	return 0;
}
