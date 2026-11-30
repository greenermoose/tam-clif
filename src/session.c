/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: terminal session and input.
 *
 * The loop follows libtam's terminal pattern: wait with tam_tty_read, feed
 * bytes to tam_key, release timed-out escapes with tam_key_timeout, and
 * let tam_tty close every mode it enabled. Pane focus is a local key action;
 * intent dispatch and binds.ini arrive in later phases.
 */
#include "session.h"

#include "accounts.h"
#include "maildir.h"

#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>

#ifndef TAM_CLIF_VERSION
#define TAM_CLIF_VERSION "unknown"
#endif

static const struct clif_message demo_messages[] = {
	{ "welcome", "2026-11-29  Welcome to tam-clif" },
	{ "scanning", "2026-11-28  Maildir scanning comes next" },
	{ "panes", "2026-11-27  Four panes, no mail read" },
	{ "placeholder", "2026-11-26  Placeholder data only" },
};

static const struct clif_mailbox demo_mailboxes[] = {
	{ "inbox", "INBOX", demo_messages, sizeof demo_messages / sizeof demo_messages[0] },
	{ "drafts", "Drafts", NULL, 0 },
	{ "sent", "Sent", NULL, 0 },
	{ "archive", "Archive", NULL, 0 },
	{ "trash", "Trash", NULL, 0 },
};

static const struct clif_account demo_accounts[] = {
	{ "personal", "personal", demo_mailboxes,
	  sizeof demo_mailboxes / sizeof demo_mailboxes[0], NULL },
	{ "work", "work", NULL, 0, NULL },
};

static const struct clif_snapshot demo_snapshot = {
	demo_accounts, sizeof demo_accounts / sizeof demo_accounts[0]
};

static void set_err(char *err, size_t errlen, const char *fmt, ...)
	TAM_PRINTF(3, 4);

static void set_err(char *err, size_t errlen, const char *fmt, ...)
{
	if (!err || errlen == 0)
		return;
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(err, errlen, fmt, ap);
	va_end(ap);
}

struct clif_display clif_display_detect(const struct clif_config *cfg,
                                        const char *term,
                                        const char *no_color, int colors,
                                        bool sync_output)
{
	struct clif_display d = { false, false, false };
	bool plain_term = term != NULL &&
		(strcasecmp(term, "linux") == 0 || strcasecmp(term, "dumb") == 0);
	bool no_color_set = no_color != NULL && no_color[0] != '\0';

	if (!cfg)
		return d;

	switch (cfg->ui.ascii) {
	case CLIF_ASCII_YES:
		d.ascii = true;
		break;
	case CLIF_ASCII_NO:
		d.ascii = false;
		break;
	default:
		d.ascii = plain_term || no_color_set;
		break;
	}
	d.color = !no_color_set && colors > 0;
	d.sync_output = sync_output;
	return d;
}

void clif_session_init(struct clif_session *s, const struct clif_config *cfg,
                       const char *term, const char *no_color)
{
	memset(s, 0, sizeof *s);
	s->cfg = cfg;
	tam_key_init(&s->keys);
	s->display = clif_display_detect(cfg, term, no_color, 0, false);
	clif_layout_compute(&s->layout, 24, 80, cfg);
	clif_view_init(&s->view);
	s->running = true;
	s->need_draw = true;
	s->clear_screen = true;
}

static int view_cols(const struct clif_session *s)
{
	int cols = s->layout.panes[CLIF_PANE_MESSAGES].cols - 2;

	return cols > 1 ? cols : 1;
}

/* Open the cursor message in the embedded pager. */
static int open_message(struct clif_session *s)
{
	const struct clif_account *account;
	const struct clif_mailbox *box;
	const struct clif_message *msg = NULL;
	int rootfd = -1, boxfd = -1;
	int rc = -1;

	if (!s->snapshot || !s->state.cursor_key || !s->cfg)
		return -1;
	account = clif_state_account(&s->state, s->snapshot);
	box = clif_state_mailbox(&s->state, account);
	if (!account || !account->maildir || !box)
		return -1;
	for (size_t i = 0; i < box->message_count; i++) {
		if (clif_state_at_cursor(&s->state, box->messages[i].filename)) {
			msg = &box->messages[i];
			break;
		}
	}
	if (!msg)
		return -1;
	rootfd = clif_maildir_open_root(account->maildir);
	if (rootfd < 0)
		return -1;
	boxfd = clif_maildir_open(rootfd, box->id);
	if (boxfd < 0)
		goto done;
	rc = clif_view_open(&s->view, boxfd, msg->filename, s->cfg,
	                    view_cols(s));
done:
	{
		int saved = errno;
		if (boxfd >= 0)
			close(boxfd);
		if (rootfd >= 0)
			close(rootfd);
		errno = saved;
	}
	return rc;
}

static void close_view(struct clif_session *s)
{
	clif_view_close(&s->view);
}

/* Rows the message pane shows, for a page step and visible describe. */
static size_t shown_rows(const struct clif_session *s)
{
	int rows = s->layout.panes[CLIF_PANE_MESSAGES].rows - 2;

	return rows > 1 ? (size_t)rows : 1;
}

static long page_rows(const struct clif_session *s)
{
	return (long)shown_rows(s);
}

/* Describe labels for the visible message window under the open mailbox. */
static void describe_visible(struct clif_session *s)
{
	const struct clif_account *account;
	const struct clif_mailbox *box;
	struct clif_message *messages;
	int rootfd = -1, boxfd = -1;

	if (!s->snapshot)
		return;
	account = clif_state_account(&s->state, s->snapshot);
	box = clif_state_mailbox(&s->state, account);
	if (!account || !account->maildir || !box || box->message_count == 0)
		return;
	clif_state_ensure_viewport(&s->state, box, shown_rows(s));
	messages = (struct clif_message *)box->messages;
	rootfd = clif_maildir_open_root(account->maildir);
	if (rootfd < 0)
		return;
	boxfd = clif_maildir_open(rootfd, box->id);
	if (boxfd >= 0) {
		(void)clif_maildir_describe(boxfd, messages, box->message_count,
		                            s->state.viewport_top, shown_rows(s));
		close(boxfd);
	}
	close(rootfd);
}

/* Toggle Seen or Flagged on the cursor message and refresh the mailbox. */
static int toggle_cursor_flag(struct clif_session *s, unsigned flag)
{
	const struct clif_account *account;
	const struct clif_mailbox *box;
	const struct clif_message *msg = NULL;
	int rootfd = -1, boxfd = -1;
	char newname[CLIF_MAILDIR_NAME_MAX];
	unsigned have;
	int rc = -1;

	if (!s->snapshot || !s->state.cursor_key)
		return -1;
	account = clif_state_account(&s->state, s->snapshot);
	box = clif_state_mailbox(&s->state, account);
	if (!account || !account->maildir || !box)
		return -1;
	for (size_t i = 0; i < box->message_count; i++) {
		if (clif_state_at_cursor(&s->state, box->messages[i].filename)) {
			msg = &box->messages[i];
			break;
		}
	}
	if (!msg)
		return -1;

	have = clif_maildir_flags(msg->filename);

	rootfd = clif_maildir_open_root(account->maildir);
	if (rootfd < 0)
		return -1;
	boxfd = clif_maildir_open(rootfd, box->id);
	if (boxfd < 0)
		goto done;
	if (have & flag)
		rc = clif_maildir_set_flags(boxfd, msg->filename, 0, flag,
		                            newname, sizeof newname);
	else
		rc = clif_maildir_set_flags(boxfd, msg->filename, flag, 0,
		                            newname, sizeof newname);
	if (rc < 0)
		goto done;
	if (clif_accounts_refresh_mailbox(s->snapshot, account->id, box->id) < 0) {
		rc = -1;
		goto done;
	}
	rc = clif_state_reconcile(&s->state, s->snapshot);
	if (rc == 0)
		describe_visible(s);

done:
	{
		int saved = errno;
		if (boxfd >= 0)
			close(boxfd);
		if (rootfd >= 0)
			close(rootfd);
		errno = saved;
	}
	return rc;
}

/* Open the highlighted folder: refresh its messages and focus Messages. */
static int switch_folder(struct clif_session *s)
{
	const struct clif_account *account;
	int changed;

	if (!s->snapshot)
		return -1;
	account = clif_state_account(&s->state, s->snapshot);
	if (!account)
		return -1;
	changed = clif_state_open_folder(&s->state, s->snapshot);
	if (changed < 0)
		return -1;
	if (changed > 0 && account->maildir) {
		if (clif_accounts_refresh_mailbox(s->snapshot, account->id,
		                                  s->state.mailbox_id) < 0)
			return -1;
	}
	if (changed > 0 && clif_state_reconcile(&s->state, s->snapshot) < 0)
		return -1;
	s->state.focus = CLIF_PANE_MESSAGES;
	describe_visible(s);
	return 0;
}

/* Cursor step for a [messages] navigation key, or 0 for another key. */
static long message_step(const struct clif_session *s, const tam_key_event_t *ev)
{
	if (ev->mods & ~TAM_MOD_SHIFT)
		return 0;
	switch (ev->type) {
	case TAM_KEY_UP:
		return -1;
	case TAM_KEY_DOWN:
		return 1;
	case TAM_KEY_HOME:
		return LONG_MIN;
	case TAM_KEY_END:
		return LONG_MAX;
	case TAM_KEY_PAGE_UP:
		return -page_rows(s);
	case TAM_KEY_PAGE_DOWN:
		return page_rows(s);
	case TAM_KEY_CHAR:
		break;
	default:
		return 0;
	}
	switch (ev->codepoint) {
	case 'k':
		return -1;
	case 'j':
		return 1;
	case 'g':
		return LONG_MIN;
	case 'G':
		return LONG_MAX;
	case 'b':
		return -page_rows(s);
	case ' ':
		return page_rows(s);
	default:
		return 0;
	}
}

/* Folder step: line keys only (no page/Home/End in the sidebar). */
static long folder_step(const tam_key_event_t *ev)
{
	if (ev->mods & ~TAM_MOD_SHIFT)
		return 0;
	switch (ev->type) {
	case TAM_KEY_UP:
		return -1;
	case TAM_KEY_DOWN:
		return 1;
	case TAM_KEY_CHAR:
		break;
	default:
		return 0;
	}
	switch (ev->codepoint) {
	case 'k':
		return -1;
	case 'j':
		return 1;
	default:
		return 0;
	}
}

enum clif_key_action clif_session_key(struct clif_session *s,
                                      const tam_key_event_t *ev)
{
	if (!s || !ev)
		return CLIF_KEY_NONE;

	if (ev->type == TAM_KEY_TAB) {
		int step = (ev->mods & TAM_MOD_SHIFT) != 0 ? -1 : 1;

		clif_state_focus(&s->state, step);
		s->need_draw = true;
		return step > 0 ? CLIF_KEY_FOCUS_NEXT : CLIF_KEY_FOCUS_PREV;
	}
	if (ev->type == TAM_KEY_CHAR && (ev->mods & TAM_MOD_ALT) != 0 &&
	    ev->codepoint == 'i') {
		clif_state_focus(&s->state, -1);
		s->need_draw = true;
		return CLIF_KEY_FOCUS_PREV;
	}

	/* Universal Ctrl chords that apply in every context. */
	if (ev->type == TAM_KEY_CHAR && (ev->mods & TAM_MOD_CTRL) != 0) {
		switch (ev->codepoint) {
		case 'l':
			s->need_draw = true;
			s->clear_screen = true;
			return CLIF_KEY_REDRAW;
		case 'p':
			return CLIF_KEY_PAUSE;
		case 'q':
			s->running = false;
			return CLIF_KEY_QUIT;
		case 'd':
			if (s->view.open) {
				close_view(s);
				s->need_draw = true;
				return CLIF_KEY_CLOSE;
			}
			break;
		case 's':
			if (s->view.open) {
				clif_view_save_part(&s->view, s->view.part_index,
				                    ".");
				s->need_draw = true;
				return CLIF_KEY_SAVE;
			}
			break;
		case 'o':
			if (s->state.focus == CLIF_PANE_MESSAGES && s->snapshot &&
			    !s->view.open) {
				if (open_message(s) == 0)
					s->need_draw = true;
				return CLIF_KEY_OPEN;
			}
			break;
		default:
			break;
		}
	}

	/* Embedded pager: scroll, part cycle, headers, next/prev, close. */
	if (s->view.open && s->state.focus == CLIF_PANE_MESSAGES) {
		long step = message_step(s, ev);
		if (step != 0) {
			if (clif_view_scroll(&s->view, step, shown_rows(s)) > 0)
				s->need_draw = true;
			return CLIF_KEY_MOVE;
		}
		if (ev->type == TAM_KEY_CHAR && ev->mods == 0) {
			if (ev->codepoint == 'q') {
				close_view(s);
				s->need_draw = true;
				return CLIF_KEY_CLOSE;
			}
			if (ev->codepoint == 'H') {
				if (clif_view_toggle_headers(&s->view, s->cfg,
				                             view_cols(s)) > 0)
					s->need_draw = true;
				return CLIF_KEY_HEADERS;
			}
			if (ev->codepoint == 'S') {
				clif_view_save_part(&s->view, s->view.part_index,
				                    ".");
				s->need_draw = true;
				return CLIF_KEY_SAVE;
			}
			if (ev->codepoint == ']' || ev->codepoint == '[') {
				int dir = ev->codepoint == ']' ? 1 : -1;
				if (clif_view_cycle_part(&s->view, dir, s->cfg,
				                         view_cols(s)) > 0)
					s->need_draw = true;
				return CLIF_KEY_PART;
			}
			if (ev->codepoint == 'J' || ev->codepoint == 'K') {
				long move = ev->codepoint == 'J' ? 1 : -1;
				if (clif_state_move_cursor(&s->state, s->snapshot,
				                           move) > 0) {
					close_view(s);
					if (open_message(s) == 0)
						s->need_draw = true;
					else
						s->need_draw = true;
				}
				return CLIF_KEY_OPEN;
			}
		}
		if (ev->type == TAM_KEY_CHAR && (ev->mods & TAM_MOD_ALT) != 0 &&
		    (ev->codepoint == 'j' || ev->codepoint == 'k')) {
			int dir = ev->codepoint == 'j' ? 1 : -1;
			if (clif_view_cycle_part(&s->view, dir, s->cfg,
			                         view_cols(s)) > 0)
				s->need_draw = true;
			return CLIF_KEY_PART;
		}
		return CLIF_KEY_NONE;
	}

	if (s->state.focus == CLIF_PANE_FOLDERS && s->snapshot) {
		long step = folder_step(ev);
		if (step != 0) {
			if (clif_state_move_folder(&s->state, s->snapshot, step) > 0)
				s->need_draw = true;
			return CLIF_KEY_MOVE;
		}
		if ((ev->type == TAM_KEY_ENTER) ||
		    (ev->type == TAM_KEY_CHAR && ev->mods == 0 &&
		     (ev->codepoint == '\r' || ev->codepoint == '\n'))) {
			if (switch_folder(s) == 0)
				s->need_draw = true;
			return CLIF_KEY_SWITCH;
		}
	}
	if (s->state.focus == CLIF_PANE_MESSAGES && s->snapshot) {
		long step = message_step(s, ev);
		if (step != 0) {
			if (clif_state_move_cursor(&s->state, s->snapshot, step) > 0) {
				describe_visible(s);
				s->need_draw = true;
			}
			return CLIF_KEY_MOVE;
		}
		if ((ev->type == TAM_KEY_ENTER) ||
		    (ev->type == TAM_KEY_CHAR && ev->mods == 0 &&
		     (ev->codepoint == '\r' || ev->codepoint == '\n'))) {
			if (open_message(s) == 0)
				s->need_draw = true;
			return CLIF_KEY_OPEN;
		}
		if (ev->type == TAM_KEY_CHAR && ev->mods == 0 &&
		    (ev->codepoint == 'u' || ev->codepoint == '*')) {
			if (toggle_cursor_flag(s, ev->codepoint == 'u' ?
			                       CLIF_FLAG_SEEN : CLIF_FLAG_FLAGGED) == 0)
				s->need_draw = true;
			return CLIF_KEY_FLAG;
		}
	}
	return CLIF_KEY_NONE;
}

static void handle_event(struct clif_session *s, const tam_key_event_t *ev)
{
	if (clif_session_key(s, ev) == CLIF_KEY_PAUSE) {
		(void)tam_tty_job_stop(&s->tty);
		(void)tam_tty_resume(&s->tty);
		s->need_draw = true;
		s->clear_screen = true;
	}
}

static int tty_sink(void *ctx, const char *buf, size_t len)
{
	struct clif_session *s = ctx;

	return tam_tty_write(&s->tty, buf, len);
}

static int draw(struct clif_session *s, const struct clif_snapshot *snapshot)
{
	const struct clif_account *account =
		clif_state_account(&s->state, snapshot);
	const struct clif_mailbox *box =
		clif_state_mailbox(&s->state, account);
	char status[192];
	int len;

	if (s->view.open && s->view.filter_status[0])
		len = snprintf(status, sizeof status,
		               "tam-clif %s  %dx%d  %s/%s  %s",
		               TAM_CLIF_VERSION, s->layout.rows, s->layout.cols,
		               s->display.ascii ? "ASCII" : "UTF-8",
		               s->display.color ? "color" : "plain",
		               s->view.filter_status);
	else
		len = snprintf(status, sizeof status,
		               "tam-clif %s  %dx%d  %s/%s",
		               TAM_CLIF_VERSION, s->layout.rows, s->layout.cols,
		               s->display.ascii ? "ASCII" : "UTF-8",
		               s->display.color ? "color" : "plain");

	if (len < 0 || (size_t)len >= sizeof status)
		return -1;

	clif_state_ensure_viewport(&s->state, box, shown_rows(s));
	describe_visible(s);

	bool framed = s->display.sync_output &&
		tam_tty_frame_begin(&s->tty) == 0;
	if (s->clear_screen && tam_tty_write(&s->tty, "\033[2J", 4) < 0)
		return -1;
	if (clif_layout_draw(&s->layout, &s->display, &s->state,
	                     snapshot, &s->view, status,
	                     tty_sink, s) < 0)
		return -1;
	if (framed && tam_tty_frame_end(&s->tty) < 0)
		return -1;
	return 0;
}

int clif_session_run(const struct clif_config *cfg,
                     struct clif_snapshot *snapshot, char *err, size_t errlen)
{
	struct clif_session s;
	unsigned char buf[512];
	int status = 0;
	/* Demo is const; flag toggles no-op without a maildir path. */
	static struct clif_snapshot demo = { 0 };

	clif_session_init(&s, cfg, getenv("TERM"), getenv("NO_COLOR"));
	if (tam_tty_open(&s.tty, STDIN_FILENO, STDOUT_FILENO) < 0) {
		set_err(err, errlen, "cannot open the terminal");
		return -1;
	}
	if (!s.tty.interactive) {
		tam_tty_close(&s.tty);
		return 0;
	}

	if (!snapshot || snapshot->account_count == 0) {
		demo = demo_snapshot;
		snapshot = &demo;
	}
	s.snapshot = snapshot;
	if (clif_state_reconcile(&s.state, snapshot) < 0) {
		set_err(err, errlen, "cannot initialize mailbox state: out of memory");
		tam_tty_close(&s.tty);
		return -1;
	}

	s.display = clif_display_detect(cfg, getenv("TERM"), getenv("NO_COLOR"),
	                                s.tty.colors, s.tty.sync_output);
	if (tam_tty_install_restore(&s.tty) < 0 ||
	    tam_tty_watch_resize(&s.tty) < 0 ||
	    tam_tty_alt_screen(&s.tty, true) < 0 ||
	    tam_tty_cursor_visible(&s.tty, false) < 0 ||
	    tam_tty_raw(&s.tty, true) < 0) {
		set_err(err, errlen, "cannot set up the terminal: %s",
		        strerror(errno));
		status = -1;
		goto done;
	}
	(void)tam_tty_size(&s.tty, &s.tty.rows, &s.tty.cols);
	clif_layout_compute(&s.layout, s.tty.rows, s.tty.cols, cfg);

	while (s.running) {
		tam_key_event_t ev;
		int n;

		if (s.need_draw) {
			if (draw(&s, snapshot) < 0) {
				set_err(err, errlen, "cannot draw the screen");
				status = -1;
				break;
			}
			s.need_draw = false;
			s.clear_screen = false;
		}

		n = tam_tty_read(&s.tty, buf, sizeof buf,
		                 tam_key_pending(&s.keys) > 0 ? 50 : -1);
		if (n == 0) {
			while (tam_key_timeout(&s.keys, &ev) == 1) {
				handle_event(&s, &ev);
				if (!s.running)
					break;
			}
			continue;
		}
		if (n == TAM_TTY_EOF)
			break;
		if (n == TAM_TTY_RESIZED) {
			clif_layout_compute(&s.layout, s.tty.rows, s.tty.cols,
			                    cfg);
			if (s.view.open)
				(void)clif_view_rebuild(&s.view, cfg,
				                        view_cols(&s));
			else
				describe_visible(&s);
			s.need_draw = true;
			s.clear_screen = true;
			continue;
		}
		if (n < 0) {
			if (errno == EINTR)
				continue;
			set_err(err, errlen, "cannot read the terminal: %s",
			        strerror(errno));
			status = -1;
			break;
		}

		size_t off = 0;
		while (off < (size_t)n && s.running) {
			int took = tam_key_feed(&s.keys, buf + off, (size_t)n - off);
			if (took <= 0)
				break;
			off += (size_t)took;
			while (tam_key_next(&s.keys, &ev) == 1) {
				handle_event(&s, &ev);
				if (!s.running)
					break;
			}
		}
	}

done:
	(void)tam_tty_cursor_visible(&s.tty, true);
	(void)tam_tty_alt_screen(&s.tty, false);
	tam_tty_close(&s.tty);
	clif_view_close(&s.view);
	clif_state_free(&s.state);
	return status;
}
