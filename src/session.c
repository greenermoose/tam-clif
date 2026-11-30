/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: terminal session and input.
 *
 * The loop follows libtam's terminal pattern: wait with tam_tty_read, feed
 * bytes to tam_key, release timed-out escapes with tam_key_timeout, and
 * let tam_tty close every mode it enabled. Only the keys this milestone
 * uses are handled; intent dispatch arrives with the compositor.
 */
#include "session.h"

#include <tam_uni.h>

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>

#ifndef TAM_CLIF_VERSION
#define TAM_CLIF_VERSION "unknown"
#endif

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
	s->running = true;
	s->need_draw = true;
	s->clear_screen = true;
}

enum clif_key_action clif_session_key(struct clif_session *s,
                                      const tam_key_event_t *ev)
{
	if (!s || !ev)
		return CLIF_KEY_NONE;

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
		default:
			break;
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

static int draw(struct clif_session *s)
{
	char line[256];
	char fitted[256];
	char err[300];
	int rows = s->tty.rows > 0 ? s->tty.rows : 24;
	int cols = s->tty.cols > 0 ? s->tty.cols : 80;
	int len = snprintf(line, sizeof line,
	                   "tam-clif %s  %dx%d  %s/%s  "
	                   "Ctrl+L redraw  Ctrl+P pause  Ctrl+Q quit",
	                   TAM_CLIF_VERSION, rows, cols,
	                   s->display.ascii ? "ASCII" : "UTF-8",
	                   s->display.color ? "color" : "plain");
	if (len < 0 || (size_t)len >= sizeof line) {
		set_err(err, sizeof err, "status line is too long");
		return -1;
	}
	(void)tam_uni_fit(line, (size_t)len, cols > 1 ? cols - 1 : 0,
	                  fitted, sizeof fitted);

	bool framed = s->display.sync_output &&
		tam_tty_frame_begin(&s->tty) == 0;
	if (s->clear_screen && tam_tty_write(&s->tty, "\033[2J", 4) < 0)
		return -1;
	if (tam_tty_write(&s->tty, "\033[H\033[K", 6) < 0 ||
	    tam_tty_write(&s->tty, fitted, strlen(fitted)) < 0 ||
	    tam_tty_write(&s->tty, "\r\n", 2) < 0)
		return -1;
	if (framed && tam_tty_frame_end(&s->tty) < 0)
		return -1;
	return 0;
}

int clif_session_run(const struct clif_config *cfg, char *err, size_t errlen)
{
	struct clif_session s;
	unsigned char buf[512];
	int status = 0;

	clif_session_init(&s, cfg, getenv("TERM"), getenv("NO_COLOR"));
	if (tam_tty_open(&s.tty, STDIN_FILENO, STDOUT_FILENO) < 0) {
		set_err(err, errlen, "cannot open the terminal");
		return -1;
	}
	if (!s.tty.interactive) {
		tam_tty_close(&s.tty);
		return 0;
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

	while (s.running) {
		tam_key_event_t ev;
		int n;

		if (s.need_draw) {
			if (draw(&s) < 0) {
				set_err(err, errlen, "cannot draw the status line");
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
	return status;
}
