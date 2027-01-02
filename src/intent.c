/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: intent catalog, context guards and built-in keybindings.
 */
#include "intent.h"

#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#define M_DEF  CLIF_CTX_MASK_DEFAULT
#define M_MSG  CLIF_CTX_MASK_MESSAGES
#define M_VIEW CLIF_CTX_MASK_VIEW
#define M_COMP CLIF_CTX_MASK_COMPOSE
#define M_PRMT CLIF_CTX_MASK_PROMPT
#define M_ALL  CLIF_CTX_MASK_ALL

static const char *const context_names[CLIF_CTX_COUNT] = {
	[CLIF_CTX_DEFAULT]  = "default",
	[CLIF_CTX_MESSAGES] = "messages",
	[CLIF_CTX_VIEW]     = "view",
	[CLIF_CTX_COMPOSE]  = "compose",
	[CLIF_CTX_PROMPT]   = "prompt",
};

static const struct clif_intent_spec intent_specs[] = {
	/* Universal Ctrl map */
	{ CLIF_INTENT_SELECT_ALL,    "select-all",    "Select all",      M_MSG | M_COMP | M_PRMT, 0, M_MSG },
	{ CLIF_INTENT_COPY,          "copy",          "Copy",            M_MSG | M_VIEW | M_COMP | M_PRMT, 0, 0 },
	{ CLIF_INTENT_CLOSE,         "close",         "Close",           M_DEF | M_MSG | M_VIEW | M_COMP, M_VIEW, M_VIEW },
	{ CLIF_INTENT_EXECUTE,       "execute",       "Commands",        M_ALL, M_ALL, 0 },
	{ CLIF_INTENT_FIND,          "find",          "Find",            M_MSG | M_VIEW, 0, M_MSG | M_VIEW },
	{ CLIF_INTENT_GUIDANCE,      "guidance",      "Guide",           M_ALL, M_ALL, 0 },
	{ CLIF_INTENT_KILL_LINE,     "kill-line",     "Kill line",       M_COMP | M_PRMT, 0, 0 },
	{ CLIF_INTENT_CLEAR_SCREEN,  "clear-screen",  "Redraw screen",   M_ALL, 0, 0 },
	{ CLIF_INTENT_COMPOSE,       "new",           "Compose message", M_DEF | M_MSG | M_VIEW, 0, M_MSG },
	{ CLIF_INTENT_OPEN,          "open",          "Open",            M_MSG | M_VIEW, 0, 0 },
	{ CLIF_INTENT_PAUSE,         "pause",         "Pause tam-clif",  M_ALL, 0, 0 },
	{ CLIF_INTENT_QUIT,          "quit",          "Quit",            M_ALL, M_ALL, 0 },
	{ CLIF_INTENT_REPLACE,       "replace",       "Replace",         M_COMP | M_PRMT, 0, 0 },
	{ CLIF_INTENT_SAVE,          "save",          "Save",            M_VIEW | M_COMP, 0, 0 },
	{ CLIF_INTENT_UPDATE,        "update",        "Download mail",   M_DEF | M_MSG | M_VIEW, 0, M_MSG },
	{ CLIF_INTENT_PASTE,         "paste",         "Paste",           M_COMP | M_PRMT, 0, 0 },
	{ CLIF_INTENT_CUT,           "cut",           "Cut",             M_COMP | M_PRMT, 0, 0 },
	{ CLIF_INTENT_REDO,          "redo",          "Redo",            M_MSG | M_COMP | M_PRMT, 0, M_MSG },
	{ CLIF_INTENT_UNDO,          "undo",          "Undo",            M_MSG | M_COMP | M_PRMT, 0, M_MSG },
	{ CLIF_INTENT_BREAK,         "break",         "Cancel job",      M_ALL, 0, 0 },

	/* [default] */
	{ CLIF_INTENT_COMMAND_PROMPT, "command-prompt", "Command :",      M_DEF | M_MSG | M_VIEW, 0, M_MSG },
	{ CLIF_INTENT_FOCUS_NEXT,     "focus-next",     "Next pane",      M_DEF | M_MSG | M_VIEW, 0, 0 },
	{ CLIF_INTENT_FOCUS_PREV,     "focus-prev",     "Previous pane",  M_DEF | M_MSG | M_VIEW, 0, 0 },
	{ CLIF_INTENT_TAB_1,          "tab-1",          "Account 1",      M_DEF | M_MSG | M_VIEW | M_COMP, 0, 0 },
	{ CLIF_INTENT_TAB_2,          "tab-2",          "Account 2",      M_DEF | M_MSG | M_VIEW | M_COMP, 0, 0 },
	{ CLIF_INTENT_TAB_3,          "tab-3",          "Account 3",      M_DEF | M_MSG | M_VIEW | M_COMP, 0, 0 },
	{ CLIF_INTENT_TAB_4,          "tab-4",          "Account 4",      M_DEF | M_MSG | M_VIEW | M_COMP, 0, 0 },
	{ CLIF_INTENT_TAB_5,          "tab-5",          "Account 5",      M_DEF | M_MSG | M_VIEW | M_COMP, 0, 0 },
	{ CLIF_INTENT_TAB_6,          "tab-6",          "Account 6",      M_DEF | M_MSG | M_VIEW | M_COMP, 0, 0 },
	{ CLIF_INTENT_TAB_7,          "tab-7",          "Account 7",      M_DEF | M_MSG | M_VIEW | M_COMP, 0, 0 },
	{ CLIF_INTENT_TAB_8,          "tab-8",          "Account 8",      M_DEF | M_MSG | M_VIEW | M_COMP, 0, 0 },
	{ CLIF_INTENT_TAB_9,          "tab-9",          "Account 9",      M_DEF | M_MSG | M_VIEW | M_COMP, 0, 0 },
	{ CLIF_INTENT_TAB_0,          "tab-0",          "Account 10",     M_DEF | M_MSG | M_VIEW | M_COMP, 0, 0 },
	{ CLIF_INTENT_TAB_PREV,       "tab-prev",       "Prev account",   M_DEF | M_MSG | M_VIEW | M_COMP, 0, 0 },
	{ CLIF_INTENT_TAB_NEXT,       "tab-next",       "Next account",   M_DEF | M_MSG | M_VIEW | M_COMP, 0, 0 },
	{ CLIF_INTENT_CANCEL_MODE,    "cancel-mode",    "Cancel",         M_ALL, 0, 0 },
	{ CLIF_INTENT_RELOAD_KEYS,    "reload-keys",    "Reload keys",    M_ALL, 0, 0 },

	/* [messages] and [view] */
	{ CLIF_INTENT_LINE_UP,         "line-up",         "Move up",          M_MSG | M_VIEW, 0, 0 },
	{ CLIF_INTENT_LINE_DOWN,       "line-down",       "Move down",        M_MSG | M_VIEW, 0, 0 },
	{ CLIF_INTENT_PAGE_UP,         "page-up",         "Page up",          M_MSG | M_VIEW, 0, 0 },
	{ CLIF_INTENT_PAGE_DOWN,       "page-down",       "Page down",        M_MSG | M_VIEW, 0, 0 },
	{ CLIF_INTENT_BUFFER_START,    "buffer-start",    "First",            M_MSG | M_VIEW | M_PRMT | M_COMP, 0, 0 },
	{ CLIF_INTENT_BUFFER_END,      "buffer-end",      "Last",             M_MSG | M_VIEW | M_PRMT | M_COMP, 0, 0 },
	{ CLIF_INTENT_FIND_NEXT,       "find-next",       "Find next",        M_MSG | M_VIEW, 0, 0 },
	{ CLIF_INTENT_FIND_PREV,       "find-prev",       "Find previous",    M_MSG | M_VIEW, 0, 0 },
	{ CLIF_INTENT_FIND_BACK,       "find-back",       "Find backward",    M_MSG | M_VIEW, 0, 0 },
	{ CLIF_INTENT_OPEN_MESSAGE,    "open-message",    "Open",             M_MSG, 0, M_MSG },
	{ CLIF_INTENT_REPLY,           "reply",           "Reply",            M_MSG | M_VIEW, 0, M_MSG | M_VIEW },
	{ CLIF_INTENT_REPLY_ALL,       "reply-all",       "Reply all",        M_MSG | M_VIEW, 0, M_MSG | M_VIEW },
	{ CLIF_INTENT_FORWARD,         "forward",         "Forward",          M_MSG | M_VIEW, 0, M_MSG | M_VIEW },
	{ CLIF_INTENT_TOGGLE_MARK,     "toggle-mark",     "Mark or unmark",   M_MSG | M_PRMT | M_COMP, 0, M_MSG },
	{ CLIF_INTENT_TOGGLE_READ,     "toggle-read",     "Read or unread",   M_MSG, 0, M_MSG },
	{ CLIF_INTENT_TOGGLE_FLAG,     "toggle-flag",     "Flag or unflag",   M_MSG, 0, M_MSG },
	{ CLIF_INTENT_DELETE_MESSAGE,  "delete-message",  "Trash",            M_MSG, 0, M_MSG },
	{ CLIF_INTENT_ARCHIVE_MESSAGE, "archive-message", "Archive",          M_MSG, 0, M_MSG },
	{ CLIF_INTENT_TOGGLE_THREAD,   "toggle-thread",   "Thread",           M_MSG, 0, M_MSG },
	{ CLIF_INTENT_CYCLE_VIEW,      "cycle-view",      "Cycle view",       M_MSG, 0, M_MSG },
	{ CLIF_INTENT_NEXT_MESSAGE,    "next-message",    "Next msg",         M_VIEW, 0, M_VIEW },
	{ CLIF_INTENT_PREV_MESSAGE,    "prev-message",    "Prev msg",         M_VIEW, 0, M_VIEW },
	{ CLIF_INTENT_NEXT_PART,       "next-part",       "Next part",        M_VIEW, 0, M_VIEW },
	{ CLIF_INTENT_PREV_PART,       "prev-part",       "Prev part",        M_VIEW, 0, M_VIEW },
	{ CLIF_INTENT_TOGGLE_HEADERS,  "toggle-headers",  "Headers",          M_VIEW, 0, M_VIEW },
	{ CLIF_INTENT_OPEN_PART,       "open-part",       "Open part",        M_VIEW, 0, 0 },
	{ CLIF_INTENT_SAVE_PART,       "save-part",       "Save part",        M_VIEW, 0, M_VIEW },

	/* [compose] */
	{ CLIF_INTENT_FIELD_NEXT,      "field-next",      "Next field",       M_COMP, 0, 0 },
	{ CLIF_INTENT_FIELD_PREV,      "field-prev",      "Prev field",       M_COMP, 0, 0 },
	{ CLIF_INTENT_OPEN_IN_EDITOR,  "open-in-editor",  "Edit/resume draft",M_MSG | M_VIEW | M_COMP, 0, M_MSG | M_VIEW },
	/* attach/detach also serve the list and pager while a draft is open;
	 * plain a/d in [messages] are rewritten from archive/delete in 0.5.2. */
	{ CLIF_INTENT_ATTACH_FILE,     "attach-file",     "Attach file",      M_MSG | M_VIEW | M_COMP, 0, M_MSG | M_VIEW },
	{ CLIF_INTENT_DETACH_FILE,     "detach-file",     "Detach file",      M_MSG | M_VIEW | M_COMP, 0, M_MSG | M_VIEW },
	{ CLIF_INTENT_SEND_MESSAGE,    "send-message",    "Send message",     M_COMP, 0, 0 },
	/* save-draft stays modeless in 0.5.1 (like open-in-editor): the
	 * buffer is ephemeral, not a mode, so e and p work from the list
	 * and the pager while a draft is open. The modal [compose] map
	 * above stays for the later header editor. */
	{ CLIF_INTENT_SAVE_DRAFT,      "save-draft",      "Save draft",       M_MSG | M_VIEW | M_COMP, 0, M_MSG | M_VIEW },

	/* [prompt] */
	{ CLIF_INTENT_CHAR_LEFT,         "char-left",         "Char left",         M_PRMT | M_COMP, 0, 0 },
	{ CLIF_INTENT_CHAR_RIGHT,        "char-right",        "Char right",        M_PRMT | M_COMP, 0, 0 },
	{ CLIF_INTENT_WORD_LEFT,         "word-left",         "Word left",         M_PRMT | M_COMP, 0, 0 },
	{ CLIF_INTENT_WORD_RIGHT,        "word-right",        "Word right",        M_PRMT | M_COMP, 0, 0 },
	{ CLIF_INTENT_LINE_START,        "line-start",        "Line start",        M_PRMT | M_COMP, 0, 0 },
	{ CLIF_INTENT_LINE_END,          "line-end",          "Line end",          M_PRMT | M_COMP, 0, 0 },
	{ CLIF_INTENT_DELETE_CHAR_LEFT,  "delete-char-left",  "Delete char left",  M_PRMT | M_COMP, 0, 0 },
	{ CLIF_INTENT_DELETE_CHAR_RIGHT, "delete-char-right", "Delete char right", M_PRMT | M_COMP, 0, 0 },
	{ CLIF_INTENT_DELETE_WORD_LEFT,  "delete-word-left",  "Delete word left",  M_PRMT | M_COMP, 0, 0 },
	{ CLIF_INTENT_DELETE_WORD_RIGHT, "delete-word-right", "Delete word right", M_PRMT | M_COMP, 0, 0 },
	{ CLIF_INTENT_HISTORY_PREV,      "history-prev",      "Previous history",  M_PRMT, 0, 0 },
	{ CLIF_INTENT_HISTORY_NEXT,      "history-next",      "Next history",      M_PRMT, 0, 0 },
	{ CLIF_INTENT_COMPLETE_NEXT,     "complete-next",     "Next completion",   M_PRMT, 0, 0 },
	{ CLIF_INTENT_COMPLETE_PREV,     "complete-prev",     "Prev completion",   M_PRMT, 0, 0 },
	{ CLIF_INTENT_SELECT_CHAR_LEFT,  "select-char-left",  "Select left",       M_PRMT | M_COMP, 0, 0 },
	{ CLIF_INTENT_SELECT_CHAR_RIGHT, "select-char-right", "Select right",      M_PRMT | M_COMP, 0, 0 },
	{ CLIF_INTENT_ACCEPT_LINE,       "accept-line",       "Accept",            M_PRMT, 0, 0 },
};

/* Short action aliases accepted by clif_intent_by_name. */
static const struct {
	const char *alias;
	enum clif_intent intent;
} intent_aliases[] = {
	{ "compose", CLIF_INTENT_COMPOSE },
	{ "archive", CLIF_INTENT_ARCHIVE_MESSAGE },
};

#define BIND_KEY(ctx, ktype, kmods, act) \
	{ (ctx), (ktype), 0, (kmods), (act) }
#define BIND_CHAR(ctx, cp, kmods, act) \
	{ (ctx), TAM_KEY_CHAR, (uint32_t)(cp), (kmods), (act) }

static const struct clif_binding builtin_bindings[] = {
	/* Universal Ctrl map (in [default], guarded by allowed_contexts).
	 * Ctrl+B, Ctrl+T and Ctrl+W are reserved no-ops and stay unbound. */
	BIND_CHAR(CLIF_CTX_DEFAULT, 'a',  TAM_MOD_CTRL, CLIF_INTENT_SELECT_ALL),
	BIND_CHAR(CLIF_CTX_DEFAULT, 'c',  TAM_MOD_CTRL, CLIF_INTENT_COPY),
	BIND_CHAR(CLIF_CTX_DEFAULT, 'd',  TAM_MOD_CTRL, CLIF_INTENT_CLOSE),
	BIND_CHAR(CLIF_CTX_DEFAULT, 'e',  TAM_MOD_CTRL, CLIF_INTENT_EXECUTE),
	BIND_CHAR(CLIF_CTX_DEFAULT, 'f',  TAM_MOD_CTRL, CLIF_INTENT_FIND),
	/* Prefer single-key 'g' in displayed hints before Ctrl+G. */
	BIND_CHAR(CLIF_CTX_DEFAULT, 'g',  0,            CLIF_INTENT_GUIDANCE),
	BIND_CHAR(CLIF_CTX_DEFAULT, 'g',  TAM_MOD_CTRL, CLIF_INTENT_GUIDANCE),
	BIND_CHAR(CLIF_CTX_DEFAULT, 'k',  TAM_MOD_CTRL, CLIF_INTENT_KILL_LINE),
	BIND_CHAR(CLIF_CTX_DEFAULT, 'l',  TAM_MOD_CTRL, CLIF_INTENT_CLEAR_SCREEN),
	BIND_CHAR(CLIF_CTX_DEFAULT, 'n',  TAM_MOD_CTRL, CLIF_INTENT_COMPOSE),
	BIND_CHAR(CLIF_CTX_DEFAULT, 'o',  TAM_MOD_CTRL, CLIF_INTENT_OPEN),
	BIND_CHAR(CLIF_CTX_DEFAULT, 'p',  TAM_MOD_CTRL, CLIF_INTENT_PAUSE),
	BIND_CHAR(CLIF_CTX_DEFAULT, 'q',  TAM_MOD_CTRL, CLIF_INTENT_QUIT),
	BIND_CHAR(CLIF_CTX_DEFAULT, 'r',  TAM_MOD_CTRL, CLIF_INTENT_REPLACE),
	BIND_CHAR(CLIF_CTX_DEFAULT, 's',  TAM_MOD_CTRL, CLIF_INTENT_SAVE),
	BIND_CHAR(CLIF_CTX_DEFAULT, 'u',  TAM_MOD_CTRL, CLIF_INTENT_UPDATE),
	BIND_CHAR(CLIF_CTX_DEFAULT, 'v',  TAM_MOD_CTRL, CLIF_INTENT_PASTE),
	BIND_CHAR(CLIF_CTX_DEFAULT, 'x',  TAM_MOD_CTRL, CLIF_INTENT_CUT),
	BIND_CHAR(CLIF_CTX_DEFAULT, 'y',  TAM_MOD_CTRL, CLIF_INTENT_REDO),
	BIND_CHAR(CLIF_CTX_DEFAULT, 'z',  TAM_MOD_CTRL, CLIF_INTENT_UNDO),
	BIND_CHAR(CLIF_CTX_DEFAULT, '\\', TAM_MOD_CTRL, CLIF_INTENT_BREAK),

	/* [default] global bindings */
	BIND_CHAR(CLIF_CTX_DEFAULT, ':',  0,            CLIF_INTENT_COMMAND_PROMPT),
	BIND_KEY(CLIF_CTX_DEFAULT,  TAM_KEY_TAB, 0,             CLIF_INTENT_FOCUS_NEXT),
	BIND_KEY(CLIF_CTX_DEFAULT,  TAM_KEY_TAB, TAM_MOD_SHIFT, CLIF_INTENT_FOCUS_PREV),
	BIND_CHAR(CLIF_CTX_DEFAULT, 'i',  TAM_MOD_ALT,  CLIF_INTENT_FOCUS_PREV),
	BIND_CHAR(CLIF_CTX_DEFAULT, '1',  TAM_MOD_ALT,  CLIF_INTENT_TAB_1),
	BIND_CHAR(CLIF_CTX_DEFAULT, '2',  TAM_MOD_ALT,  CLIF_INTENT_TAB_2),
	BIND_CHAR(CLIF_CTX_DEFAULT, '3',  TAM_MOD_ALT,  CLIF_INTENT_TAB_3),
	BIND_CHAR(CLIF_CTX_DEFAULT, '4',  TAM_MOD_ALT,  CLIF_INTENT_TAB_4),
	BIND_CHAR(CLIF_CTX_DEFAULT, '5',  TAM_MOD_ALT,  CLIF_INTENT_TAB_5),
	BIND_CHAR(CLIF_CTX_DEFAULT, '6',  TAM_MOD_ALT,  CLIF_INTENT_TAB_6),
	BIND_CHAR(CLIF_CTX_DEFAULT, '7',  TAM_MOD_ALT,  CLIF_INTENT_TAB_7),
	BIND_CHAR(CLIF_CTX_DEFAULT, '8',  TAM_MOD_ALT,  CLIF_INTENT_TAB_8),
	BIND_CHAR(CLIF_CTX_DEFAULT, '9',  TAM_MOD_ALT,  CLIF_INTENT_TAB_9),
	BIND_CHAR(CLIF_CTX_DEFAULT, '0',  TAM_MOD_ALT,  CLIF_INTENT_TAB_0),
	BIND_CHAR(CLIF_CTX_DEFAULT, 'p',  TAM_MOD_ALT,  CLIF_INTENT_TAB_PREV),
	BIND_CHAR(CLIF_CTX_DEFAULT, 'n',  TAM_MOD_ALT,  CLIF_INTENT_TAB_NEXT),
	BIND_KEY(CLIF_CTX_DEFAULT,  TAM_KEY_ESC, 0,     CLIF_INTENT_CANCEL_MODE),

	/* [messages] */
	BIND_KEY(CLIF_CTX_MESSAGES,  TAM_KEY_UP,        0, CLIF_INTENT_LINE_UP),
	BIND_CHAR(CLIF_CTX_MESSAGES, 'k',               0, CLIF_INTENT_LINE_UP),
	BIND_KEY(CLIF_CTX_MESSAGES,  TAM_KEY_DOWN,      0, CLIF_INTENT_LINE_DOWN),
	BIND_CHAR(CLIF_CTX_MESSAGES, 'j',               0, CLIF_INTENT_LINE_DOWN),
	BIND_KEY(CLIF_CTX_MESSAGES,  TAM_KEY_PAGE_UP,   0, CLIF_INTENT_PAGE_UP),
	BIND_CHAR(CLIF_CTX_MESSAGES, 'b',               0, CLIF_INTENT_PAGE_UP),
	BIND_KEY(CLIF_CTX_MESSAGES,  TAM_KEY_PAGE_DOWN, 0, CLIF_INTENT_PAGE_DOWN),
	BIND_CHAR(CLIF_CTX_MESSAGES, ' ',               0, CLIF_INTENT_PAGE_DOWN),
	BIND_KEY(CLIF_CTX_MESSAGES,  TAM_KEY_HOME,      0, CLIF_INTENT_BUFFER_START),
	BIND_KEY(CLIF_CTX_MESSAGES,  TAM_KEY_END,       0, CLIF_INTENT_BUFFER_END),
	BIND_CHAR(CLIF_CTX_MESSAGES, 'G',               0, CLIF_INTENT_BUFFER_END),
	BIND_CHAR(CLIF_CTX_MESSAGES, '/',               0, CLIF_INTENT_FIND),
	BIND_CHAR(CLIF_CTX_MESSAGES, '\\',              0, CLIF_INTENT_FIND_BACK),
	BIND_CHAR(CLIF_CTX_MESSAGES, 'n',               0, CLIF_INTENT_FIND_NEXT),
	BIND_CHAR(CLIF_CTX_MESSAGES, 'N',               0, CLIF_INTENT_FIND_PREV),
	BIND_KEY(CLIF_CTX_MESSAGES,  TAM_KEY_ENTER,     0, CLIF_INTENT_OPEN_MESSAGE),
	BIND_CHAR(CLIF_CTX_MESSAGES, 'c',               0, CLIF_INTENT_COMPOSE),
	BIND_CHAR(CLIF_CTX_MESSAGES, 'r',               0, CLIF_INTENT_REPLY),
	BIND_CHAR(CLIF_CTX_MESSAGES, 'R',               0, CLIF_INTENT_REPLY_ALL),
	BIND_CHAR(CLIF_CTX_MESSAGES, 'f',               0, CLIF_INTENT_FORWARD),
	BIND_CHAR(CLIF_CTX_MESSAGES, 'e',               0, CLIF_INTENT_OPEN_IN_EDITOR),
	BIND_CHAR(CLIF_CTX_MESSAGES, 'p',               0, CLIF_INTENT_SAVE_DRAFT),
	BIND_CHAR(CLIF_CTX_MESSAGES, 'v',               0, CLIF_INTENT_TOGGLE_MARK),
	BIND_CHAR(CLIF_CTX_MESSAGES, 'u',               0, CLIF_INTENT_TOGGLE_READ),
	BIND_CHAR(CLIF_CTX_MESSAGES, '*',               0, CLIF_INTENT_TOGGLE_FLAG),
	BIND_CHAR(CLIF_CTX_MESSAGES, 'd',               0, CLIF_INTENT_DELETE_MESSAGE),
	BIND_KEY(CLIF_CTX_MESSAGES,  TAM_KEY_DELETE,    0, CLIF_INTENT_DELETE_MESSAGE),
	BIND_CHAR(CLIF_CTX_MESSAGES, 'a',               0, CLIF_INTENT_ARCHIVE_MESSAGE),
	BIND_CHAR(CLIF_CTX_MESSAGES, 't',               0, CLIF_INTENT_TOGGLE_THREAD),
	BIND_CHAR(CLIF_CTX_MESSAGES, 'V',               0, CLIF_INTENT_CYCLE_VIEW),
	BIND_CHAR(CLIF_CTX_MESSAGES, 'q',               0, CLIF_INTENT_QUIT),

	/* [view] */
	BIND_KEY(CLIF_CTX_VIEW,  TAM_KEY_UP,        0,           CLIF_INTENT_LINE_UP),
	BIND_CHAR(CLIF_CTX_VIEW, 'k',               0,           CLIF_INTENT_LINE_UP),
	BIND_KEY(CLIF_CTX_VIEW,  TAM_KEY_DOWN,      0,           CLIF_INTENT_LINE_DOWN),
	BIND_CHAR(CLIF_CTX_VIEW, 'j',               0,           CLIF_INTENT_LINE_DOWN),
	BIND_KEY(CLIF_CTX_VIEW,  TAM_KEY_PAGE_UP,   0,           CLIF_INTENT_PAGE_UP),
	BIND_CHAR(CLIF_CTX_VIEW, 'b',               0,           CLIF_INTENT_PAGE_UP),
	BIND_KEY(CLIF_CTX_VIEW,  TAM_KEY_PAGE_DOWN, 0,           CLIF_INTENT_PAGE_DOWN),
	BIND_CHAR(CLIF_CTX_VIEW, ' ',               0,           CLIF_INTENT_PAGE_DOWN),
	BIND_KEY(CLIF_CTX_VIEW,  TAM_KEY_HOME,      0,           CLIF_INTENT_BUFFER_START),
	BIND_KEY(CLIF_CTX_VIEW,  TAM_KEY_END,       0,           CLIF_INTENT_BUFFER_END),
	BIND_CHAR(CLIF_CTX_VIEW, 'G',               0,           CLIF_INTENT_BUFFER_END),
	BIND_CHAR(CLIF_CTX_VIEW, '/',               0,           CLIF_INTENT_FIND),
	BIND_CHAR(CLIF_CTX_VIEW, '\\',              0,           CLIF_INTENT_FIND_BACK),
	BIND_CHAR(CLIF_CTX_VIEW, 'n',               0,           CLIF_INTENT_FIND_NEXT),
	BIND_CHAR(CLIF_CTX_VIEW, 'N',               0,           CLIF_INTENT_FIND_PREV),
	BIND_CHAR(CLIF_CTX_VIEW, 'J',               0,           CLIF_INTENT_NEXT_MESSAGE),
	BIND_CHAR(CLIF_CTX_VIEW, 'K',               0,           CLIF_INTENT_PREV_MESSAGE),
	BIND_CHAR(CLIF_CTX_VIEW, 'j',               TAM_MOD_ALT, CLIF_INTENT_NEXT_PART),
	BIND_CHAR(CLIF_CTX_VIEW, ']',               0,           CLIF_INTENT_NEXT_PART),
	BIND_CHAR(CLIF_CTX_VIEW, 'k',               TAM_MOD_ALT, CLIF_INTENT_PREV_PART),
	BIND_CHAR(CLIF_CTX_VIEW, '[',               0,           CLIF_INTENT_PREV_PART),
	BIND_CHAR(CLIF_CTX_VIEW, 'H',               0,           CLIF_INTENT_TOGGLE_HEADERS),
	BIND_CHAR(CLIF_CTX_VIEW, 'e',               0,           CLIF_INTENT_OPEN_IN_EDITOR),
	BIND_CHAR(CLIF_CTX_VIEW, 'p',               0,           CLIF_INTENT_SAVE_DRAFT),
	BIND_KEY(CLIF_CTX_VIEW,  TAM_KEY_ENTER,     0,           CLIF_INTENT_OPEN_PART),
	BIND_CHAR(CLIF_CTX_VIEW, 'S',               0,           CLIF_INTENT_SAVE_PART),
	BIND_CHAR(CLIF_CTX_VIEW, 'r',               0,           CLIF_INTENT_REPLY),
	BIND_CHAR(CLIF_CTX_VIEW, 'R',               0,           CLIF_INTENT_REPLY_ALL),
	BIND_CHAR(CLIF_CTX_VIEW, 'f',               0,           CLIF_INTENT_FORWARD),
	BIND_CHAR(CLIF_CTX_VIEW, 'a',               0,           CLIF_INTENT_ATTACH_FILE),
	BIND_CHAR(CLIF_CTX_VIEW, 'd',               0,           CLIF_INTENT_DETACH_FILE),
	BIND_CHAR(CLIF_CTX_VIEW, 'q',               0,           CLIF_INTENT_CLOSE),

	/* [compose] */
	BIND_KEY(CLIF_CTX_COMPOSE,  TAM_KEY_TAB, 0,             CLIF_INTENT_FIELD_NEXT),
	BIND_KEY(CLIF_CTX_COMPOSE,  TAM_KEY_TAB, TAM_MOD_SHIFT, CLIF_INTENT_FIELD_PREV),
	BIND_CHAR(CLIF_CTX_COMPOSE, 'i',         TAM_MOD_ALT,   CLIF_INTENT_FIELD_PREV),
	BIND_CHAR(CLIF_CTX_COMPOSE, 'e',         0,             CLIF_INTENT_OPEN_IN_EDITOR),
	BIND_CHAR(CLIF_CTX_COMPOSE, 'e',         TAM_MOD_ALT,   CLIF_INTENT_OPEN_IN_EDITOR),
	BIND_CHAR(CLIF_CTX_COMPOSE, 'a',         0,             CLIF_INTENT_ATTACH_FILE),
	BIND_CHAR(CLIF_CTX_COMPOSE, 'd',         0,             CLIF_INTENT_DETACH_FILE),
	BIND_CHAR(CLIF_CTX_COMPOSE, 'y',         0,             CLIF_INTENT_SEND_MESSAGE),
	BIND_CHAR(CLIF_CTX_COMPOSE, 'p',         0,             CLIF_INTENT_SAVE_DRAFT),
	BIND_CHAR(CLIF_CTX_COMPOSE, 'q',         0,             CLIF_INTENT_CLOSE),

	/* [prompt] (text-input editing and completion) */
	BIND_KEY(CLIF_CTX_PROMPT,  TAM_KEY_LEFT,      0,             CLIF_INTENT_CHAR_LEFT),
	BIND_KEY(CLIF_CTX_PROMPT,  TAM_KEY_RIGHT,     0,             CLIF_INTENT_CHAR_RIGHT),
	BIND_KEY(CLIF_CTX_PROMPT,  TAM_KEY_LEFT,      TAM_MOD_CTRL,  CLIF_INTENT_WORD_LEFT),
	BIND_CHAR(CLIF_CTX_PROMPT, ',',               TAM_MOD_ALT,   CLIF_INTENT_WORD_LEFT),
	BIND_KEY(CLIF_CTX_PROMPT,  TAM_KEY_RIGHT,     TAM_MOD_CTRL,  CLIF_INTENT_WORD_RIGHT),
	BIND_CHAR(CLIF_CTX_PROMPT, '.',               TAM_MOD_ALT,   CLIF_INTENT_WORD_RIGHT),
	BIND_KEY(CLIF_CTX_PROMPT,  TAM_KEY_HOME,      0,             CLIF_INTENT_LINE_START),
	BIND_KEY(CLIF_CTX_PROMPT,  TAM_KEY_END,       0,             CLIF_INTENT_LINE_END),
	BIND_KEY(CLIF_CTX_PROMPT,  TAM_KEY_HOME,      TAM_MOD_CTRL,  CLIF_INTENT_BUFFER_START),
	BIND_CHAR(CLIF_CTX_PROMPT, '<',               TAM_MOD_ALT,   CLIF_INTENT_BUFFER_START),
	BIND_KEY(CLIF_CTX_PROMPT,  TAM_KEY_END,       TAM_MOD_CTRL,  CLIF_INTENT_BUFFER_END),
	BIND_CHAR(CLIF_CTX_PROMPT, '>',               TAM_MOD_ALT,   CLIF_INTENT_BUFFER_END),
	BIND_KEY(CLIF_CTX_PROMPT,  TAM_KEY_BACKSPACE, 0,             CLIF_INTENT_DELETE_CHAR_LEFT),
	BIND_KEY(CLIF_CTX_PROMPT,  TAM_KEY_DELETE,    0,             CLIF_INTENT_DELETE_CHAR_RIGHT),
	BIND_KEY(CLIF_CTX_PROMPT,  TAM_KEY_BACKSPACE, TAM_MOD_CTRL,  CLIF_INTENT_DELETE_WORD_LEFT),
	BIND_KEY(CLIF_CTX_PROMPT,  TAM_KEY_BACKSPACE, TAM_MOD_ALT,   CLIF_INTENT_DELETE_WORD_LEFT),
	BIND_KEY(CLIF_CTX_PROMPT,  TAM_KEY_DELETE,    TAM_MOD_CTRL,  CLIF_INTENT_DELETE_WORD_RIGHT),
	BIND_CHAR(CLIF_CTX_PROMPT, 'd',               TAM_MOD_ALT,   CLIF_INTENT_DELETE_WORD_RIGHT),
	BIND_KEY(CLIF_CTX_PROMPT,  TAM_KEY_UP,        0,             CLIF_INTENT_HISTORY_PREV),
	BIND_KEY(CLIF_CTX_PROMPT,  TAM_KEY_DOWN,      0,             CLIF_INTENT_HISTORY_NEXT),
	BIND_KEY(CLIF_CTX_PROMPT,  TAM_KEY_TAB,       0,             CLIF_INTENT_COMPLETE_NEXT),
	BIND_KEY(CLIF_CTX_PROMPT,  TAM_KEY_TAB,       TAM_MOD_SHIFT, CLIF_INTENT_COMPLETE_PREV),
	BIND_CHAR(CLIF_CTX_PROMPT, 'i',               TAM_MOD_ALT,   CLIF_INTENT_COMPLETE_PREV),
	BIND_KEY(CLIF_CTX_PROMPT,  TAM_KEY_LEFT,      TAM_MOD_SHIFT, CLIF_INTENT_SELECT_CHAR_LEFT),
	BIND_KEY(CLIF_CTX_PROMPT,  TAM_KEY_RIGHT,     TAM_MOD_SHIFT, CLIF_INTENT_SELECT_CHAR_RIGHT),
	BIND_CHAR(CLIF_CTX_PROMPT, 'm',               TAM_MOD_ALT,   CLIF_INTENT_TOGGLE_MARK),
	BIND_KEY(CLIF_CTX_PROMPT,  TAM_KEY_ENTER,     0,             CLIF_INTENT_ACCEPT_LINE),
};

static const struct clif_intent_spec *find_spec(enum clif_intent intent)
{
	for (size_t i = 0; i < sizeof intent_specs / sizeof intent_specs[0]; i++) {
		if (intent_specs[i].intent == intent)
			return &intent_specs[i];
	}
	return NULL;
}

const char *clif_context_name(enum clif_context ctx)
{
	if ((unsigned)ctx >= (unsigned)CLIF_CTX_COUNT)
		return NULL;
	return context_names[ctx];
}

bool clif_context_by_name(const char *name, enum clif_context *out)
{
	if (!name)
		return false;
	for (unsigned i = 0; i < (unsigned)CLIF_CTX_COUNT; i++) {
		if (strcmp(name, context_names[i]) == 0) {
			if (out)
				*out = (enum clif_context)i;
			return true;
		}
	}
	return false;
}

const char *clif_intent_name(enum clif_intent intent)
{
	const struct clif_intent_spec *spec = find_spec(intent);

	return spec ? spec->name : NULL;
}

enum clif_intent clif_intent_by_name(const char *name)
{
	if (!name || name[0] == '\0')
		return CLIF_INTENT_NONE;
	for (size_t i = 0; i < sizeof intent_specs / sizeof intent_specs[0]; i++) {
		if (strcmp(name, intent_specs[i].name) == 0)
			return intent_specs[i].intent;
	}
	for (size_t i = 0; i < sizeof intent_aliases / sizeof intent_aliases[0]; i++) {
		if (strcmp(name, intent_aliases[i].alias) == 0)
			return intent_aliases[i].intent;
	}
	return CLIF_INTENT_NONE;
}

unsigned clif_intent_contexts(enum clif_intent intent)
{
	const struct clif_intent_spec *spec = find_spec(intent);

	return spec ? spec->allowed_contexts : 0u;
}

bool clif_intent_allowed(enum clif_intent intent, enum clif_context ctx)
{
	if (intent == CLIF_INTENT_NONE || (unsigned)ctx >= (unsigned)CLIF_CTX_COUNT)
		return false;
	return (clif_intent_contexts(intent) & CLIF_CTX_MASK(ctx)) != 0u;
}

/* Normalize an incoming key event for chord validation and table lookup. */
static void normalize_event(const tam_key_event_t *in, tam_key_event_t *out)
{
	*out = *in;
	if (out->type == TAM_KEY_CHAR && out->mods == 0 &&
	    (out->codepoint == '\r' || out->codepoint == '\n')) {
		out->type = TAM_KEY_ENTER;
		out->codepoint = 0;
		return;
	}
	if (out->type == TAM_KEY_CHAR) {
		if ((out->mods & (TAM_MOD_CTRL | TAM_MOD_ALT)) != 0) {
			if (out->codepoint >= 'A' && out->codepoint <= 'Z')
				out->codepoint = out->codepoint - 'A' + 'a';
		} else if (out->mods == TAM_MOD_SHIFT &&
		           out->codepoint > 0x20 && out->codepoint < 0x7F &&
		           !(out->codepoint >= 'a' && out->codepoint <= 'z')) {
			/* Terminals with CSI-u may report Shift alongside an
			 * already-shifted character ('G', 'H', '*', ...). */
			out->mods = 0;
		}
	}
}

bool clif_chord_forbidden(const tam_key_event_t *ev)
{
	tam_key_event_t norm;
	unsigned all_mods = TAM_MOD_CTRL | TAM_MOD_ALT | TAM_MOD_SHIFT;

	if (!ev || ev->type == TAM_KEY_NONE)
		return false;

	normalize_event(ev, &norm);

	/* Three-physical-key ceiling: at most two modifiers + one primary key. */
	if ((norm.mods & all_mods) == all_mods)
		return true;

	/* Linux kernel VT collisions: Alt+Left, Alt+Right, Alt+F1..Alt+F12. */
	if ((norm.mods & TAM_MOD_ALT) != 0) {
		if (norm.type == TAM_KEY_LEFT || norm.type == TAM_KEY_RIGHT)
			return true;
		if (norm.type >= TAM_KEY_F1 && norm.type <= TAM_KEY_F12)
			return true;
		/* CSI (ESC [) and OSC (ESC ]) escape-sequence prefixes. */
		if (norm.type == TAM_KEY_CHAR &&
		    (norm.codepoint == '[' || norm.codepoint == ']'))
			return true;
	}

	/* Legacy ASCII control collisions: Ctrl+H/I/J/M/[. */
	if ((norm.mods & TAM_MOD_CTRL) != 0 && norm.type == TAM_KEY_CHAR) {
		switch (norm.codepoint) {
		case 'h':
		case 'i':
		case 'j':
		case 'm':
		case '[':
			return true;
		default:
			break;
		}
	}

	return false;
}

bool clif_key_name_allowed(const char *name, tam_key_event_t *out)
{
	tam_key_event_t ev;

	if (!name || !tam_key_name_parse(name, &ev))
		return false;
	if (clif_chord_forbidden(&ev))
		return false;
	if (out)
		*out = ev;
	return true;
}

static enum clif_intent lookup_context(enum clif_context ctx,
                                       const tam_key_event_t *ev)
{
	for (size_t i = 0; i < sizeof builtin_bindings / sizeof builtin_bindings[0]; i++) {
		const struct clif_binding *b = &builtin_bindings[i];

		if (b->context != ctx || b->type != ev->type || b->mods != ev->mods)
			continue;
		if (b->type == TAM_KEY_CHAR && b->codepoint != ev->codepoint)
			continue;
		return b->intent;
	}
	return CLIF_INTENT_NONE;
}

enum clif_intent clif_intent_resolve(enum clif_context ctx,
                                     const tam_key_event_t *ev)
{
	tam_key_event_t norm;
	enum clif_intent intent;

	if (!ev || (unsigned)ctx >= (unsigned)CLIF_CTX_COUNT)
		return CLIF_INTENT_NONE;
	if (clif_chord_forbidden(ev))
		return CLIF_INTENT_NONE;

	normalize_event(ev, &norm);
	intent = lookup_context(ctx, &norm);
	/* A plain character typed in the prompt is text, never a shortcut. */
	if (intent == CLIF_INTENT_NONE && ctx != CLIF_CTX_DEFAULT &&
	    !(ctx == CLIF_CTX_PROMPT && norm.type == TAM_KEY_CHAR &&
	      norm.mods == 0))
		intent = lookup_context(CLIF_CTX_DEFAULT, &norm);
	if (!clif_intent_allowed(intent, ctx))
		return CLIF_INTENT_NONE;
	return intent;
}

const struct clif_intent_spec *clif_intent_table(size_t *count)
{
	if (count)
		*count = sizeof intent_specs / sizeof intent_specs[0];
	return intent_specs;
}

const struct clif_binding *clif_builtin_bindings(size_t *count)
{
	if (count)
		*count = sizeof builtin_bindings / sizeof builtin_bindings[0];
	return builtin_bindings;
}

/* ---- Shared binding format (libtam-actions, KB26) ---- */

static void set_km_err(char *err, size_t errlen, const char *fmt, ...)
{
	va_list ap;

	if (!err || errlen == 0)
		return;
	va_start(ap, fmt);
	vsnprintf(err, errlen, fmt, ap);
	va_end(ap);
}

static bool event_to_action_spec(const tam_key_event_t *ev, char *out,
                                 size_t cap)
{
	static const char *const key_names[] = {
		[TAM_KEY_ENTER]     = "Enter",
		[TAM_KEY_TAB]       = "Tab",
		[TAM_KEY_BACKSPACE] = "Backspace",
		[TAM_KEY_ESC]       = "Escape",
		[TAM_KEY_UP]        = "Up",
		[TAM_KEY_DOWN]      = "Down",
		[TAM_KEY_LEFT]      = "Left",
		[TAM_KEY_RIGHT]     = "Right",
		[TAM_KEY_HOME]      = "Home",
		[TAM_KEY_END]       = "End",
		[TAM_KEY_PAGE_UP]   = "PageUp",
		[TAM_KEY_PAGE_DOWN] = "PageDown",
		[TAM_KEY_INSERT]    = "Insert",
		[TAM_KEY_DELETE]    = "Delete",
	};
	unsigned mods = ev->mods;
	char name[24] = "";
	int n;

	if (ev->type == TAM_KEY_CHAR) {
		uint32_t cp = ev->codepoint;

		if (cp >= 'A' && cp <= 'Z') {
			mods |= TAM_MOD_SHIFT;
			cp += 'a' - 'A';
		}
		if (cp == ' ')
			snprintf(name, sizeof name, "space");
		else if (cp == '\\')
			snprintf(name, sizeof name, "backslash");
		else if (cp > 0x20 && cp < 0x7F) {
			name[0] = (char)cp;
			name[1] = '\0';
		} else {
			return false;
		}
	} else if (ev->type >= TAM_KEY_F1 && ev->type <= TAM_KEY_F12) {
		snprintf(name, sizeof name, "F%d",
		         (int)(ev->type - TAM_KEY_F1 + 1));
	} else if ((size_t)ev->type < sizeof key_names / sizeof key_names[0] &&
	           key_names[ev->type] != NULL) {
		snprintf(name, sizeof name, "%s", key_names[ev->type]);
	} else {
		return false;
	}

	n = snprintf(out, cap, "%s%s%s%s",
	             (mods & TAM_MOD_CTRL) ? "Ctrl+" : "",
	             (mods & TAM_MOD_ALT) ? "Alt+" : "",
	             (mods & TAM_MOD_SHIFT) ? "Shift+" : "",
	             name);
	return n > 0 && (size_t)n < cap;
}

static bool format_action_key_human(const struct tam_action_key *ak, char *out,
                                    size_t cap)
{
	static const struct {
		const char *keysym;
		const char *shown;
	} map[] = {
		{ "Return",       "Enter" },
		{ "BackSpace",    "Backspace" },
		{ "Prior",        "PageUp" },
		{ "Next",         "PageDown" },
		{ "space",        "Space" },
		{ "slash",        "/" },
		{ "question",     "?" },
		{ "period",       "." },
		{ "comma",        "," },
		{ "less",         "<" },
		{ "greater",      ">" },
		{ "minus",        "-" },
		{ "plus",         "+" },
		{ "equal",        "=" },
		{ "asciitilde",   "~" },
		{ "colon",        ":" },
		{ "semicolon",    ";" },
		{ "apostrophe",   "'" },
		{ "backslash",    "\\" },
		{ "asterisk",     "*" },
		{ "bracketleft",  "[" },
		{ "bracketright", "]" },
	};
	char spec[64];
	const char *last;
	const char *shown;
	int n;

	if (tam_actions_format_key(ak, spec, sizeof spec) < 0)
		return false;
	last = strrchr(spec, '+');
	last = last ? last + 1 : spec;
	shown = last;
	for (size_t i = 0; i < sizeof map / sizeof map[0]; i++) {
		if (strcmp(last, map[i].keysym) == 0) {
			shown = map[i].shown;
			break;
		}
	}
	n = snprintf(out, cap, "%.*s%s", (int)(last - spec), spec, shown);
	return n > 0 && (size_t)n < cap;
}

static bool action_key_to_event(const struct tam_action_key *ak,
                                tam_key_event_t *out)
{
	char human[64];

	if (!format_action_key_human(ak, human, sizeof human))
		return false;
	return tam_key_name_parse(human, out);
}

struct strbuf {
	char *data;
	size_t len;
	size_t cap;
};

static int sb_appendf(struct strbuf *sb, const char *fmt, ...)
{
	va_list ap;
	va_list ap2;
	int need;

	va_start(ap, fmt);
	va_copy(ap2, ap);
	need = vsnprintf(NULL, 0, fmt, ap);
	va_end(ap);
	if (need < 0) {
		va_end(ap2);
		return -1;
	}
	if (sb->len + (size_t)need + 1 > sb->cap) {
		size_t ncap = sb->cap ? sb->cap * 2 : 4096;
		char *ndata;

		while (ncap < sb->len + (size_t)need + 1)
			ncap *= 2;
		ndata = realloc(sb->data, ncap);
		if (!ndata) {
			va_end(ap2);
			return -1;
		}
		sb->data = ndata;
		sb->cap = ncap;
	}
	vsnprintf(sb->data + sb->len, sb->cap - sb->len, fmt, ap2);
	va_end(ap2);
	sb->len += (size_t)need;
	return 0;
}

static void make_title(const char *intent_name, char *out, size_t cap)
{
	size_t i = 0;

	if (!intent_name || cap == 0) {
		if (cap > 0)
			out[0] = '\0';
		return;
	}
	for (; intent_name[i] && i + 1 < cap; i++) {
		unsigned char ch = (unsigned char)intent_name[i];

		if (i == 0)
			out[i] = (char)toupper(ch);
		else if (ch == '-')
			out[i] = ' ';
		else
			out[i] = (char)ch;
	}
	out[i] = '\0';
}

/* Generate the in-memory 00-builtin-tam-clif.actions file from
 * builtin_bindings[] so user action files layer on top through libtam. */
static int build_builtin_actions(char **out_buf, size_t *out_len)
{
	struct strbuf sb = { 0 };
	size_t nbinds = sizeof builtin_bindings / sizeof builtin_bindings[0];

	if (sb_appendf(&sb, "version 1.0\n") < 0)
		goto oom;

	for (unsigned c = 0; c < (unsigned)CLIF_CTX_COUNT; c++) {
		const char *cname = clif_context_name((enum clif_context)c);

		for (size_t s = 0; s < sizeof intent_specs / sizeof intent_specs[0]; s++) {
			enum clif_intent intent = intent_specs[s].intent;
			const char *iname = intent_specs[s].name;
			bool has_any = false;
			char title[64];

			for (size_t b = 0; b < nbinds; b++) {
				if (builtin_bindings[b].context == (enum clif_context)c &&
				    builtin_bindings[b].intent == intent) {
					has_any = true;
					break;
				}
			}
			if (!has_any)
				continue;

			make_title(iname, title, sizeof title);
			if (sb_appendf(&sb, "\naction tam-clif.%s.%s\n"
			                    "title %s\n"
			                    "context tam-clif.%s\n",
			               cname, iname, title, cname) < 0)
				goto oom;

			for (size_t b = 0; b < nbinds; b++) {
				const struct clif_binding *bind = &builtin_bindings[b];
				tam_key_event_t ev = { 0 };
				char spec[64];
				bool overrides_default = false;

				if (bind->context != (enum clif_context)c ||
				    bind->intent != intent)
					continue;
				ev.type = bind->type;
				ev.codepoint = bind->codepoint;
				ev.mods = bind->mods;
				if (!event_to_action_spec(&ev, spec, sizeof spec))
					continue;
				if (c != (unsigned)CLIF_CTX_DEFAULT &&
				    lookup_context(CLIF_CTX_DEFAULT, &ev) !=
				    CLIF_INTENT_NONE)
					overrides_default = true;
				if (sb_appendf(&sb, "chord %s%s\n",
				               spec,
				               overrides_default ? " replace" : "") < 0)
					goto oom;
			}

			if (sb_appendf(&sb, "command %s\nend\n", iname) < 0)
				goto oom;
		}
	}

	*out_buf = sb.data;
	*out_len = sb.len;
	return 0;

oom:
	free(sb.data);
	return -1;
}

static bool parse_clif_context(const char *full, enum clif_context *out,
                               bool *is_clif)
{
	if (!full) {
		*is_clif = false;
		return false;
	}
	if (strcmp(full, "tam-clif") == 0) {
		*is_clif = true;
		return false;
	}
	if (strncmp(full, "tam-clif.", 9) != 0) {
		*is_clif = false;
		return false;
	}
	*is_clif = true;
	return clif_context_by_name(full + 9, out);
}

static int validate_loaded_set(const tam_actions_t *set, char *err,
                               size_t errlen)
{
	size_t n = tam_actions_count(set);

	for (size_t i = 0; i < n; i++) {
		const struct tam_action_entry *e = tam_actions_get(set, i);
		enum clif_context ctx = CLIF_CTX_DEFAULT;
		bool is_clif = false;
		enum clif_intent intent;

		if (!parse_clif_context(e->context, &ctx, &is_clif)) {
			if (is_clif) {
				set_km_err(err, errlen,
				           "%s: line %u: unknown tam-clif context '%s'",
				           e->file ? e->file : "actions",
				           e->line, e->context);
				return -1;
			}
			continue;
		}
		if (e->disabled)
			continue;
		if (e->kind != TAM_ACTION_COMMAND || e->argc < 1 || !e->argv[0]) {
			set_km_err(err, errlen,
			           "%s: line %u: tam-clif action '%s' must use 'command <intent>'",
			           e->file ? e->file : "actions",
			           e->line, e->id);
			return -1;
		}
		intent = clif_intent_by_name(e->argv[0]);
		if (intent == CLIF_INTENT_NONE) {
			set_km_err(err, errlen,
			           "%s: line %u: unknown intent '%s'",
			           e->file ? e->file : "actions",
			           e->line, e->argv[0]);
			return -1;
		}
		if (ctx != CLIF_CTX_DEFAULT && !clif_intent_allowed(intent, ctx)) {
			set_km_err(err, errlen,
			           "%s: line %u: intent '%s' is not allowed in context '%s'",
			           e->file ? e->file : "actions",
			           e->line, e->argv[0],
			           clif_context_name(ctx));
			return -1;
		}
		for (size_t t = 0; t < e->trigger_count; t++) {
			const struct tam_action_trigger *tr = &e->triggers[t];
			tam_key_event_t ev;
			char human[64];

			if (tr->kind != TAM_ACTION_TRIGGER_CHORD)
				continue;
			if ((tr->chord.mods & TAM_ACTION_MOD_META) != 0) {
				set_km_err(err, errlen,
				           "%s: line %u: Meta chords are forbidden in tam-clif",
				           tr->file ? tr->file : "actions",
				           tr->line);
				return -1;
			}
			if (tr->chord.keycode != 0)
				continue;
			if (!action_key_to_event(&tr->chord, &ev)) {
				set_km_err(err, errlen,
				           "%s: line %u: unsupported terminal key",
				           tr->file ? tr->file : "actions",
				           tr->line);
				return -1;
			}
			if (clif_chord_forbidden(&ev)) {
				if (!format_action_key_human(&tr->chord, human,
				                             sizeof human))
					snprintf(human, sizeof human, "chord");
				set_km_err(err, errlen,
				           "%s: line %u: forbidden terminal chord '%s'",
				           tr->file ? tr->file : "actions",
				           tr->line, human);
				return -1;
			}
		}
	}
	return 0;
}

static void report_first_diag(const struct tam_action_diag_list *diags,
                              char *err, size_t errlen)
{
	if (!diags || diags->count == 0) {
		set_km_err(err, errlen, "cannot load keyboard actions");
		return;
	}
	for (size_t i = 0; i < diags->count; i++) {
		if (diags->items[i].level == TAM_ACTION_DIAG_ERROR) {
			const struct tam_action_diag *d = &diags->items[i];

			if (d->file[0] && d->line > 0)
				set_km_err(err, errlen, "%s: line %u: %s",
				           d->file, d->line, d->message);
			else
				set_km_err(err, errlen, "%s", d->message);
			return;
		}
	}
	set_km_err(err, errlen, "%s", diags->items[0].message);
}

void clif_keymap_init(struct clif_keymap *km)
{
	if (km)
		km->set = NULL;
}

void clif_keymap_free(struct clif_keymap *km)
{
	if (!km)
		return;
	tam_actions_free(km->set);
	km->set = NULL;
}

int clif_keymap_load_default(struct clif_keymap *km, const char *prefix,
                             char *err, size_t errlen)
{
	char *buf = NULL;
	size_t len = 0;
	struct tam_action_source base = { 0 };
	struct tam_action_diag_list diags = { 0 };
	tam_actions_t *set = NULL;
	int rc;

	if (!km)
		return -1;
	if (build_builtin_actions(&buf, &len) < 0) {
		set_km_err(err, errlen, "out of memory");
		return -1;
	}
	base.layer = TAM_ACTION_LAYER_SYSTEM;
	base.path = "00-builtin-tam-clif.actions";
	base.data = buf;
	base.len = len;

	rc = tam_actions_load_default_over(&base, prefix, &set, &diags);
	free(buf);
	if (rc < 0) {
		report_first_diag(&diags, err, errlen);
		tam_action_diag_list_free(&diags);
		return -1;
	}
	tam_action_diag_list_free(&diags);

	if (validate_loaded_set(set, err, errlen) < 0) {
		tam_actions_free(set);
		return -1;
	}
	tam_actions_free(km->set);
	km->set = set;
	return 0;
}

int clif_keymap_load_sources(struct clif_keymap *km,
                             const struct tam_action_source *extra,
                             size_t extra_count, char *err, size_t errlen)
{
	char *buf = NULL;
	size_t len = 0;
	struct tam_action_source *sources = NULL;
	struct tam_action_diag_list diags = { 0 };
	tam_actions_t *set = NULL;
	int rc;

	if (!km)
		return -1;
	if (build_builtin_actions(&buf, &len) < 0) {
		set_km_err(err, errlen, "out of memory");
		return -1;
	}
	sources = calloc(extra_count + 1, sizeof *sources);
	if (!sources) {
		free(buf);
		set_km_err(err, errlen, "out of memory");
		return -1;
	}
	sources[0].layer = TAM_ACTION_LAYER_SYSTEM;
	sources[0].path = "00-builtin-tam-clif.actions";
	sources[0].data = buf;
	sources[0].len = len;
	for (size_t i = 0; i < extra_count; i++)
		sources[i + 1] = extra[i];

	rc = tam_actions_load_sources(sources, extra_count + 1, &set, &diags);
	free(sources);
	free(buf);
	if (rc < 0) {
		report_first_diag(&diags, err, errlen);
		tam_action_diag_list_free(&diags);
		return -1;
	}
	tam_action_diag_list_free(&diags);

	if (validate_loaded_set(set, err, errlen) < 0) {
		tam_actions_free(set);
		return -1;
	}
	tam_actions_free(km->set);
	km->set = set;
	return 0;
}

enum clif_intent clif_keymap_resolve(const struct clif_keymap *km,
                                     enum clif_context ctx,
                                     const tam_key_event_t *ev)
{
	tam_key_event_t norm;
	char spec[64];
	char full_ctx[32];
	struct tam_action_key ak;
	const struct tam_action_entry *e;
	enum clif_intent intent;

	if (!km || !km->set)
		return clif_intent_resolve(ctx, ev);
	if (!ev || (unsigned)ctx >= (unsigned)CLIF_CTX_COUNT)
		return CLIF_INTENT_NONE;
	if (clif_chord_forbidden(ev))
		return CLIF_INTENT_NONE;

	normalize_event(ev, &norm);
	if (!event_to_action_spec(&norm, spec, sizeof spec))
		return CLIF_INTENT_NONE;
	if (tam_actions_parse_key(spec, &ak) < 0)
		return CLIF_INTENT_NONE;

	snprintf(full_ctx, sizeof full_ctx, "tam-clif.%s",
	         clif_context_name(ctx));
	e = tam_actions_lookup_chord(km->set, full_ctx, &ak);
	if (!e || e->kind != TAM_ACTION_COMMAND || e->argc < 1 || !e->argv[0])
		return CLIF_INTENT_NONE;

	/* A plain character typed in the prompt is text, never a [default]
	 * shortcut (e.g. 'g' or ':' must stay text in the prompt). */
	if (ctx == CLIF_CTX_PROMPT && norm.type == TAM_KEY_CHAR &&
	    norm.mods == 0 && strcmp(e->context, "tam-clif.prompt") != 0)
		return CLIF_INTENT_NONE;

	intent = clif_intent_by_name(e->argv[0]);
	if (!clif_intent_allowed(intent, ctx))
		return CLIF_INTENT_NONE;
	return intent;
}

static bool clean_field(const char *s, char *out, size_t cap)
{
	size_t i = 0;

	if (!s || s[0] == '\0' || cap == 0)
		return false;
	for (; s[i] && i + 1 < cap; i++) {
		unsigned char ch = (unsigned char)s[i];

		out[i] = (ch < 0x20 || ch == 0x7F) ? ' ' : (char)ch;
	}
	out[i] = '\0';
	return i > 0;
}

int clif_keymap_print_binds(const struct clif_keymap *km, FILE *out)
{
	size_t n;

	if (!km || !km->set || !out)
		return -1;
	n = tam_actions_count(km->set);

	for (unsigned c = 0; c < (unsigned)CLIF_CTX_COUNT; c++) {
		const char *cname = clif_context_name((enum clif_context)c);
		char full_ctx[32];

		snprintf(full_ctx, sizeof full_ctx, "tam-clif.%s", cname);
		for (size_t i = 0; i < n; i++) {
			const struct tam_action_entry *e =
				tam_actions_get(km->set, i);
			char title_buf[128];
			const char *title;

			if (e->disabled || strcmp(e->context, full_ctx) != 0)
				continue;
			if (e->kind != TAM_ACTION_COMMAND || e->argc < 1 ||
			    !e->argv[0])
				continue;
			if (e->title && e->title[0]) {
				clean_field(e->title, title_buf, sizeof title_buf);
				title = title_buf;
			} else {
				make_title(e->argv[0], title_buf, sizeof title_buf);
				title = title_buf;
			}
			for (size_t t = 0; t < e->trigger_count; t++) {
				const struct tam_action_trigger *tr = &e->triggers[t];
				char key_str[64];

				if (tr->kind != TAM_ACTION_TRIGGER_CHORD)
					continue;
				if (tam_actions_lookup_chord(km->set, full_ctx,
				                             &tr->chord) != e)
					continue;
				if (!format_action_key_human(&tr->chord,
				                             key_str,
				                             sizeof key_str))
					continue;
				if (fprintf(out, "%s\t%s\t%s\t%s\n",
				            cname, key_str, e->argv[0],
				            title) < 0)
					return -1;
			}
		}
	}
	return ferror(out) ? -1 : 0;
}
