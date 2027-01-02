/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: terminal session, input decoding and display mode.
 *
 * The session owns raw mode, resize, pause, redraw and quit. It drives rendering and session state from terminal events.
 */
#ifndef TAM_CLIF_SESSION_H
#define TAM_CLIF_SESSION_H

#include <stdbool.h>
#include <stddef.h>

#include <tam.h>
#include <tam_key.h>
#include <tam_tty.h>
#include <tam_tui.h>

#include "actions.h"
#include "compose.h"
#include "config.h"
#include "intent.h"
#include "layout.h"
#include "search.h"
#include "sidebar.h"
#include "sync.h"
#include "thread.h"
#include "ui.h"
#include "view.h"

enum clif_key_action {
	CLIF_KEY_NONE = 0,
	CLIF_KEY_REDRAW,	/* Ctrl+L: clear and draw again */
	CLIF_KEY_PAUSE,		/* Ctrl+P: stop with terminal restored */
	CLIF_KEY_QUIT,		/* Ctrl+Q: leave the session */
	CLIF_KEY_FOCUS_NEXT,	/* Tab: next pane */
	CLIF_KEY_FOCUS_PREV,	/* Shift+Tab or Alt+I: previous pane */
	CLIF_KEY_MOVE,		/* message or folder list: Up/Down, j/k,
				 * and message Home/End, g/G, PageUp/PageDown,
				 * b/Space; view scroll uses the same */
	CLIF_KEY_SWITCH,	/* folders: Enter opens the highlighted folder */
	CLIF_KEY_FLAG,		/* message list: u Seen, * Flagged */
	CLIF_KEY_OPEN,		/* messages: Enter/Ctrl+O open in [view] */
	CLIF_KEY_CLOSE,		/* view: q / Ctrl+D return to the list */
	CLIF_KEY_PART,		/* view: Alt+J/K or [/] cycle MIME parts */
	CLIF_KEY_HEADERS,	/* view: H toggle raw headers */
	CLIF_KEY_SAVE,		/* view: S / Ctrl+S save the current part */
	CLIF_KEY_THREAD,	/* messages: t collapse or expand a thread */
	CLIF_KEY_SEARCH,	/* search/filter state changed (/, \, n, N, :filter, Escape) */
	CLIF_KEY_TEXT,		/* prompt input buffer edited */
	CLIF_KEY_MARK,		/* messages: selection marks changed (v, Ctrl+A) */
	CLIF_KEY_ACTION,	/* messages: bulk mutation, undo or redo applied */
	CLIF_KEY_COMPOSE,	/* compose: a draft buffer opened, replaced or discarded */
	CLIF_KEY_SYNC,		/* Ctrl+U: download the current account's mail */
	CLIF_KEY_BREAK,		/* Ctrl+\: cancel a download or filter */
	CLIF_KEY_GUIDE		/* g / Ctrl+G: the guide opened or closed */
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
	struct clif_layout layout;
	struct clif_state state;
	struct clif_view view;
	struct clif_thread_tree threads;
	struct clif_search search;
	struct clif_sidebar sidebar;
	struct clif_actions actions;
	struct clif_keymap keymap;
	struct clif_compose compose;	/* open draft; compose_open guards it */
	bool compose_open;
	/* Borrowed; owned snapshots may be refreshed after flag renames.
	 * NULL in key tests. */
	struct clif_snapshot *snapshot;
	bool running;
	bool need_draw;
	bool clear_screen;
	/* Background work, used by clif_session_run only. */
	tam_loop_t *loop;
	bool tty_ready;
	struct clif_sync sync;
	struct clif_filter_job *filter;
	unsigned filter_serial; /* the view and part `filter` works for */
	size_t filter_part;
	char job_note[CLIF_SYNC_NOTE_MAX]; /* shown in the status line */
	/* Shared libtam-tui state (NULL in headless key-only unit tests). */
	tam_tui_t *tui;
	tam_tui_actions_t *tui_actions;
	tam_tui_list_t folders_list;
	tam_tui_list_t messages_list;
	tam_tui_view_t tui_view;
	enum clif_prompt_kind prompt_kind;
	bool prompt_open;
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

/* Release owned state, view, and thread buffers on s. */
void clif_session_free(struct clif_session *s);

/* Build or clear the active mailbox's JWZ thread tree per cfg->messages. */
int clif_session_refresh_threads(struct clif_session *s);

/* Active keybinding context for the current focus and view state. */
enum clif_context clif_session_context(const struct clif_session *s);

/* Translate one decoded key into an action. Updates session state and flags.
 * the caller performs the terminal side effect for CLIF_KEY_PAUSE, and
 * the background work for CLIF_KEY_SYNC and CLIF_KEY_BREAK. */
enum clif_key_action clif_session_key(struct clif_session *s,
                                      const tam_key_event_t *ev);

/* Dispatch an already-resolved intent (used by both clif_session_key and
 * libtam-tui event handling). */
enum clif_key_action clif_session_dispatch_intent(struct clif_session *s,
                                                  enum clif_intent intent,
                                                  const tam_key_event_t *ev);

/* Switch active account tab (0-based index). 1 when changed, 0 when same,
 * -1 on invalid index or OOM. */
int clif_session_switch_account(struct clif_session *s, size_t index);

/* Helpers shared with src/ui.c for libtam-tui rendering and prompts. */
void clif_session_ensure_viewport(struct clif_session *s,
                                  const struct clif_mailbox *box);
void clif_session_describe_visible(struct clif_session *s);
void clif_session_append_status(const struct clif_session *s, char *status,
                                size_t size);
void clif_session_prompt_changed(struct clif_session *s);
void clif_session_prompt_submit(struct clif_session *s,
                                enum clif_pane cancel_focus);
void clif_session_prompt_cancel(struct clif_session *s,
                                enum clif_pane cancel_focus);
void clif_session_start_sync(struct clif_session *s);
void clif_session_cancel_work(struct clif_session *s);

/* Run the interactive session on stdin/stdout, borrowing the snapshot.
 * An empty or NULL snapshot selects the demo. Owned account snapshots may
 * be refreshed in place after Seen/Flagged toggles. Without a terminal,
 * return 0. 0 on success, -1 with a message in err otherwise. */
int clif_session_run(const struct clif_config *cfg,
                     struct clif_snapshot *snapshot, char *err, size_t errlen);

#endif
