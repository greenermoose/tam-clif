/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: intent-based action dispatch and context guards.
 *
 * Separates named user intents (archive, reply, compose, save, ...) from
 * physical keybindings and guards every dispatch by the active context
 * ([default], [messages], [view], [compose], [prompt]). Built-in bindings
 * follow keys/keybindings.md; binds.ini user overrides arrive in P6.
 */
#ifndef TAM_CLIF_INTENT_H
#define TAM_CLIF_INTENT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include <tam_actions.h>
#include <tam_key.h>

enum clif_context {
	CLIF_CTX_DEFAULT = 0,
	CLIF_CTX_MESSAGES,
	CLIF_CTX_VIEW,
	CLIF_CTX_COMPOSE,
	CLIF_CTX_PROMPT,
	CLIF_CTX_COUNT
};

#define CLIF_CTX_MASK(c)       (1u << (unsigned)(c))
#define CLIF_CTX_MASK_DEFAULT  CLIF_CTX_MASK(CLIF_CTX_DEFAULT)
#define CLIF_CTX_MASK_MESSAGES CLIF_CTX_MASK(CLIF_CTX_MESSAGES)
#define CLIF_CTX_MASK_VIEW     CLIF_CTX_MASK(CLIF_CTX_VIEW)
#define CLIF_CTX_MASK_COMPOSE  CLIF_CTX_MASK(CLIF_CTX_COMPOSE)
#define CLIF_CTX_MASK_PROMPT   CLIF_CTX_MASK(CLIF_CTX_PROMPT)
#define CLIF_CTX_MASK_ALL      ((1u << (unsigned)CLIF_CTX_COUNT) - 1u)

enum clif_intent {
	CLIF_INTENT_NONE = 0,

	/* Universal Ctrl map */
	CLIF_INTENT_SELECT_ALL,
	CLIF_INTENT_COPY,
	CLIF_INTENT_CLOSE,
	CLIF_INTENT_EXECUTE,
	CLIF_INTENT_FIND,
	CLIF_INTENT_GUIDANCE,
	CLIF_INTENT_KILL_LINE,
	CLIF_INTENT_CLEAR_SCREEN,
	CLIF_INTENT_COMPOSE,
	CLIF_INTENT_OPEN,
	CLIF_INTENT_PAUSE,
	CLIF_INTENT_QUIT,
	CLIF_INTENT_REPLACE,
	CLIF_INTENT_SAVE,
	CLIF_INTENT_UPDATE,
	CLIF_INTENT_PASTE,
	CLIF_INTENT_CUT,
	CLIF_INTENT_REDO,
	CLIF_INTENT_UNDO,
	CLIF_INTENT_BREAK,

	/* [default] global navigation and mode control */
	CLIF_INTENT_COMMAND_PROMPT,
	CLIF_INTENT_FOCUS_NEXT,
	CLIF_INTENT_FOCUS_PREV,
	CLIF_INTENT_TAB_1,
	CLIF_INTENT_TAB_2,
	CLIF_INTENT_TAB_3,
	CLIF_INTENT_TAB_4,
	CLIF_INTENT_TAB_5,
	CLIF_INTENT_TAB_6,
	CLIF_INTENT_TAB_7,
	CLIF_INTENT_TAB_8,
	CLIF_INTENT_TAB_9,
	CLIF_INTENT_TAB_0,
	CLIF_INTENT_TAB_PREV,
	CLIF_INTENT_TAB_NEXT,
	CLIF_INTENT_CANCEL_MODE,
	CLIF_INTENT_RELOAD_KEYS,

	/* [messages] and [view] */
	CLIF_INTENT_LINE_UP,
	CLIF_INTENT_LINE_DOWN,
	CLIF_INTENT_PAGE_UP,
	CLIF_INTENT_PAGE_DOWN,
	CLIF_INTENT_BUFFER_START,
	CLIF_INTENT_BUFFER_END,
	CLIF_INTENT_FIND_NEXT,
	CLIF_INTENT_FIND_PREV,
	CLIF_INTENT_FIND_BACK,
	CLIF_INTENT_OPEN_MESSAGE,
	CLIF_INTENT_REPLY,
	CLIF_INTENT_REPLY_ALL,
	CLIF_INTENT_FORWARD,
	CLIF_INTENT_TOGGLE_MARK,
	CLIF_INTENT_TOGGLE_READ,
	CLIF_INTENT_TOGGLE_FLAG,
	CLIF_INTENT_DELETE_MESSAGE,
	CLIF_INTENT_ARCHIVE_MESSAGE,
	CLIF_INTENT_TOGGLE_THREAD,
	CLIF_INTENT_CYCLE_VIEW,
	CLIF_INTENT_NEXT_MESSAGE,
	CLIF_INTENT_PREV_MESSAGE,
	CLIF_INTENT_NEXT_PART,
	CLIF_INTENT_PREV_PART,
	CLIF_INTENT_TOGGLE_HEADERS,
	CLIF_INTENT_OPEN_PART,
	CLIF_INTENT_SAVE_PART,

	/* [compose] */
	CLIF_INTENT_FIELD_NEXT,
	CLIF_INTENT_FIELD_PREV,
	CLIF_INTENT_OPEN_IN_EDITOR,
	CLIF_INTENT_ATTACH_FILE,
	CLIF_INTENT_DETACH_FILE,
	CLIF_INTENT_SEND_MESSAGE,
	CLIF_INTENT_SAVE_DRAFT,

	/* [prompt] text-input editing */
	CLIF_INTENT_CHAR_LEFT,
	CLIF_INTENT_CHAR_RIGHT,
	CLIF_INTENT_WORD_LEFT,
	CLIF_INTENT_WORD_RIGHT,
	CLIF_INTENT_LINE_START,
	CLIF_INTENT_LINE_END,
	CLIF_INTENT_DELETE_CHAR_LEFT,
	CLIF_INTENT_DELETE_CHAR_RIGHT,
	CLIF_INTENT_DELETE_WORD_LEFT,
	CLIF_INTENT_DELETE_WORD_RIGHT,
	CLIF_INTENT_HISTORY_PREV,
	CLIF_INTENT_HISTORY_NEXT,
	CLIF_INTENT_COMPLETE_NEXT,
	CLIF_INTENT_COMPLETE_PREV,
	CLIF_INTENT_SELECT_CHAR_LEFT,
	CLIF_INTENT_SELECT_CHAR_RIGHT,
	CLIF_INTENT_ACCEPT_LINE,

	CLIF_INTENT_COUNT
};

struct clif_intent_spec {
	enum clif_intent intent;
	const char *name;
	const char *title;
	unsigned allowed_contexts;
	unsigned hint_contexts;
	unsigned menu_contexts;
};

struct clif_binding {
	enum clif_context context;
	tam_key_type_t type;
	uint32_t codepoint;
	unsigned mods;
	enum clif_intent intent;
};

const char *clif_context_name(enum clif_context ctx);
bool clif_context_by_name(const char *name, enum clif_context *out);

const char *clif_intent_name(enum clif_intent intent);
enum clif_intent clif_intent_by_name(const char *name);
unsigned clif_intent_contexts(enum clif_intent intent);
bool clif_intent_allowed(enum clif_intent intent, enum clif_context ctx);

/* True when a key event is forbidden by the Tamlinux keybinding standard:
 * Alt+Left, Alt+Right, Alt+F1..Alt+F12 (kernel VT), Alt+[ and Alt+]
 * (CSI/OSC prefixes), legacy ASCII collisions (Ctrl+H/I/J/M/[), or chords
 * exceeding the three-physical-key ceiling (Ctrl+Alt+Shift+key). */
bool clif_chord_forbidden(const tam_key_event_t *ev);

/* Parse a physical key name via tam_key_name_parse (which rejects Meta+)
 * and reject forbidden chords. Writes the normalized event to out when
 * non-NULL. */
bool clif_key_name_allowed(const char *name, tam_key_event_t *out);

/* Resolve a key event in ctx through the built-in dispatch table and
 * context guards. Forbidden chords and disallowed intents return
 * CLIF_INTENT_NONE. */
enum clif_intent clif_intent_resolve(enum clif_context ctx,
                                     const tam_key_event_t *ev);

/* Read-only table accessors for tests and P6 guidance/binds.ini wiring. */
const struct clif_intent_spec *clif_intent_table(size_t *count);
const struct clif_binding *clif_builtin_bindings(size_t *count);

/* Effective keymap loaded through libtam-actions (built-in defaults plus
 * system/local/user action files). */
struct clif_keymap {
	tam_actions_t *set;
};

void clif_keymap_init(struct clif_keymap *km);
void clif_keymap_free(struct clif_keymap *km);

/* Load built-in defaults layered with standard Tamlinux action files.
 * Returns 0 on success, -1 with file:line diagnostic in err on failure. */
int clif_keymap_load_default(struct clif_keymap *km, const char *prefix,
                             char *err, size_t errlen);

/* Load built-in defaults layered with caller-supplied extra sources (tests).
 * Returns 0 on success, -1 with file:line diagnostic in err on failure. */
int clif_keymap_load_sources(struct clif_keymap *km,
                             const struct tam_action_source *extra,
                             size_t extra_count, char *err, size_t errlen);

/* Resolve a key event through km (falling back to built-ins if km is NULL
 * or unloaded), enforcing context guards and forbidden-chord refusals. */
enum clif_intent clif_keymap_resolve(const struct clif_keymap *km,
                                     enum clif_context ctx,
                                     const tam_key_event_t *ev);

/* Print effective bindings as "context\tkey\taction\ttitle\n" for --binds
 * (consumed by tam-keys). Returns 0 on success, -1 on write error. */
int clif_keymap_print_binds(const struct clif_keymap *km, FILE *out);

#endif
