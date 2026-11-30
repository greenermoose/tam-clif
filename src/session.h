/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: terminal session, input decoding and display mode.
 *
 * 0.1.2 owns raw mode, resize, pause, redraw and quit. The four-pane
 * compositor arrives in 0.1.3; this stage draws a placeholder line so
 * the terminal handling can be tried on its own.
 */
#ifndef TAM_CLIF_SESSION_H
#define TAM_CLIF_SESSION_H

#include <stdbool.h>
#include <stddef.h>

#include <tam.h>
#include <tam_key.h>
#include <tam_tty.h>

#include "config.h"

enum clif_key_action {
	CLIF_KEY_NONE = 0,
	CLIF_KEY_REDRAW,	/* Ctrl+L: clear and draw again */
	CLIF_KEY_PAUSE,		/* Ctrl+P: stop with terminal restored */
	CLIF_KEY_QUIT		/* Ctrl+Q: leave the session */
};

struct clif_display {
	bool ascii;
	bool color;
	bool sync_output;
};

struct clif_session {
	tam_tty_t tty;
	tam_key_parser_t keys;
	const struct clif_config *cfg;
	struct clif_display display;
	bool running;
	bool need_draw;
	bool clear_screen;
};

/* Choose glyph and color settings from config, terminal and environment.
 * NO_COLOR with any non-empty value disables color; TERM=linux and TERM=dumb
 * select plain ASCII in auto mode. */
struct clif_display clif_display_detect(const struct clif_config *cfg,
                                        const char *term,
                                        const char *no_color, int colors,
                                        bool sync_output);

/* Prepare a session for key tests. No terminal is touched. */
void clif_session_init(struct clif_session *s, const struct clif_config *cfg,
                       const char *term, const char *no_color);

/* Translate one decoded key into an action. Updates only the session flags:
 * the caller performs the terminal side effect for CLIF_KEY_PAUSE. */
enum clif_key_action clif_session_key(struct clif_session *s,
                                      const tam_key_event_t *ev);

/* Run the interactive session on stdin/stdout. With no terminal, load
 * nothing extra and return 0; scripted config checks use that path.
 * 0 on success, -1 with a message in err otherwise. */
int clif_session_run(const struct clif_config *cfg, char *err, size_t errlen);

#endif
