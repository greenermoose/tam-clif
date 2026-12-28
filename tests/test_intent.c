/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Unit tests for 0.4.0 intent dispatch, context guards and forbidden chords.
 */
#include "intent.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static int failures;

#define CHECK(cond) do { \
	if (!(cond)) { \
		fprintf(stderr, "%s:%d: CHECK failed: %s\n", \
		        __FILE__, __LINE__, #cond); \
		failures++; \
	} \
} while (0)

static enum clif_intent resolve_name(enum clif_context ctx, const char *name)
{
	tam_key_event_t ev;

	if (!tam_key_name_parse(name, &ev))
		return CLIF_INTENT_NONE;
	return clif_intent_resolve(ctx, &ev);
}

static void test_contexts(void)
{
	enum clif_context ctx;

	static const char *const names[CLIF_CTX_COUNT] = {
		"default", "messages", "view", "compose", "prompt"
	};

	for (unsigned i = 0; i < (unsigned)CLIF_CTX_COUNT; i++) {
		const char *n = clif_context_name((enum clif_context)i);
		CHECK(n != NULL && strcmp(n, names[i]) == 0);
		CHECK(clif_context_by_name(names[i], &ctx));
		CHECK(ctx == (enum clif_context)i);
	}
	CHECK(clif_context_name(CLIF_CTX_COUNT) == NULL);
	CHECK(!clif_context_by_name(NULL, &ctx));
	CHECK(!clif_context_by_name("", &ctx));
	CHECK(!clif_context_by_name("unknown", &ctx));
}

static void test_intent_catalog(void)
{
	size_t count = 0;
	const struct clif_intent_spec *specs = clif_intent_table(&count);
	bool seen[CLIF_INTENT_COUNT] = { false };

	CHECK(specs != NULL);
	CHECK(count == (size_t)(CLIF_INTENT_COUNT - 1));

	for (size_t i = 0; i < count; i++) {
		enum clif_intent intent = specs[i].intent;

		CHECK(intent > CLIF_INTENT_NONE && intent < CLIF_INTENT_COUNT);
		CHECK(!seen[intent]);
		seen[intent] = true;

		CHECK(specs[i].name != NULL && specs[i].name[0] != '\0');
		CHECK(strcmp(clif_intent_name(intent), specs[i].name) == 0);
		CHECK(clif_intent_by_name(specs[i].name) == intent);
		CHECK(specs[i].allowed_contexts != 0u);
		CHECK((specs[i].allowed_contexts & ~CLIF_CTX_MASK_ALL) == 0u);

		for (unsigned c = 0; c < (unsigned)CLIF_CTX_COUNT; c++) {
			bool want = (specs[i].allowed_contexts & CLIF_CTX_MASK(c)) != 0u;
			CHECK(clif_intent_allowed(intent, (enum clif_context)c) == want);
		}
		CHECK(!clif_intent_allowed(intent, CLIF_CTX_COUNT));
	}

	/* Every enum slot except NONE must be represented. */
	for (unsigned i = 1; i < (unsigned)CLIF_INTENT_COUNT; i++)
		CHECK(seen[i]);

	/* Aliases and invalid names. */
	CHECK(clif_intent_by_name("new") == CLIF_INTENT_COMPOSE);
	CHECK(clif_intent_by_name("archive") == CLIF_INTENT_ARCHIVE_MESSAGE);
	CHECK(clif_intent_by_name("archive-message") == CLIF_INTENT_ARCHIVE_MESSAGE);
	CHECK(clif_intent_by_name("reply") == CLIF_INTENT_REPLY);
	CHECK(clif_intent_by_name("compose") == CLIF_INTENT_COMPOSE);
	CHECK(clif_intent_by_name(NULL) == CLIF_INTENT_NONE);
	CHECK(clif_intent_by_name("") == CLIF_INTENT_NONE);
	CHECK(clif_intent_by_name("not-an-intent") == CLIF_INTENT_NONE);
	CHECK(clif_intent_name(CLIF_INTENT_NONE) == NULL);
	CHECK(!clif_intent_allowed(CLIF_INTENT_NONE, CLIF_CTX_DEFAULT));
}

static void test_builtin_table_audit(void)
{
	size_t count = 0;
	const struct clif_binding *bindings = clif_builtin_bindings(&count);

	CHECK(bindings != NULL && count > 0);

	for (size_t i = 0; i < count; i++) {
		const struct clif_binding *b = &bindings[i];
		tam_key_event_t ev = { 0 };

		ev.type = b->type;
		ev.codepoint = b->codepoint;
		ev.mods = b->mods;

		/* No built-in binding may be a forbidden chord. */
		CHECK(!clif_chord_forbidden(&ev));

		/* No duplicate (context, key) pairs. */
		for (size_t j = i + 1; j < count; j++) {
			const struct clif_binding *o = &bindings[j];
			bool same = b->context == o->context &&
				b->type == o->type &&
				b->mods == o->mods &&
				(b->type != TAM_KEY_CHAR || b->codepoint == o->codepoint);
			CHECK(!same);
		}

		/* Context-specific bindings must resolve in their own context. */
		if (b->context != CLIF_CTX_DEFAULT) {
			CHECK(clif_intent_allowed(b->intent, b->context));
			CHECK(clif_intent_resolve(b->context, &ev) == b->intent);
		}
	}
}

static void test_universal_ctrl_map(void)
{
	/* Reserved Ctrl slots stay no-ops in every context. */
	static const char *const reserved[] = { "Ctrl+B", "Ctrl+T", "Ctrl+W" };
	for (size_t i = 0; i < sizeof reserved / sizeof reserved[0]; i++) {
		for (unsigned c = 0; c < (unsigned)CLIF_CTX_COUNT; c++)
			CHECK(resolve_name((enum clif_context)c, reserved[i]) ==
			      CLIF_INTENT_NONE);
	}

	/* Everywhere-allowed Ctrl chords. */
	static const struct {
		const char *key;
		enum clif_intent intent;
	} global_ctrl[] = {
		{ "Ctrl+E",  CLIF_INTENT_EXECUTE },
		{ "Ctrl+G",  CLIF_INTENT_GUIDANCE },
		{ "Ctrl+L",  CLIF_INTENT_CLEAR_SCREEN },
		{ "Ctrl+P",  CLIF_INTENT_PAUSE },
		{ "Ctrl+Q",  CLIF_INTENT_QUIT },
		{ "Ctrl+\\", CLIF_INTENT_BREAK },
	};
	for (size_t i = 0; i < sizeof global_ctrl / sizeof global_ctrl[0]; i++) {
		for (unsigned c = 0; c < (unsigned)CLIF_CTX_COUNT; c++)
			CHECK(resolve_name((enum clif_context)c, global_ctrl[i].key) ==
			      global_ctrl[i].intent);
	}

	/* Context-guarded Ctrl chords: refused where they do not apply. */
	CHECK(resolve_name(CLIF_CTX_VIEW, "Ctrl+S") == CLIF_INTENT_SAVE);
	CHECK(resolve_name(CLIF_CTX_COMPOSE, "Ctrl+S") == CLIF_INTENT_SAVE);
	CHECK(resolve_name(CLIF_CTX_DEFAULT, "Ctrl+S") == CLIF_INTENT_NONE);
	CHECK(resolve_name(CLIF_CTX_MESSAGES, "Ctrl+S") == CLIF_INTENT_NONE);
	CHECK(resolve_name(CLIF_CTX_PROMPT, "Ctrl+S") == CLIF_INTENT_NONE);

	static const struct {
		const char *key;
		enum clif_intent intent;
	} edit_only[] = {
		{ "Ctrl+K", CLIF_INTENT_KILL_LINE },
		{ "Ctrl+R", CLIF_INTENT_REPLACE },
		{ "Ctrl+V", CLIF_INTENT_PASTE },
		{ "Ctrl+X", CLIF_INTENT_CUT },
	};
	for (size_t i = 0; i < sizeof edit_only / sizeof edit_only[0]; i++) {
		CHECK(resolve_name(CLIF_CTX_COMPOSE, edit_only[i].key) == edit_only[i].intent);
		CHECK(resolve_name(CLIF_CTX_PROMPT, edit_only[i].key) == edit_only[i].intent);
		CHECK(resolve_name(CLIF_CTX_DEFAULT, edit_only[i].key) == CLIF_INTENT_NONE);
		CHECK(resolve_name(CLIF_CTX_MESSAGES, edit_only[i].key) == CLIF_INTENT_NONE);
		CHECK(resolve_name(CLIF_CTX_VIEW, edit_only[i].key) == CLIF_INTENT_NONE);
	}

	CHECK(resolve_name(CLIF_CTX_MESSAGES, "Ctrl+F") == CLIF_INTENT_FIND);
	CHECK(resolve_name(CLIF_CTX_VIEW, "Ctrl+F") == CLIF_INTENT_FIND);
	CHECK(resolve_name(CLIF_CTX_DEFAULT, "Ctrl+F") == CLIF_INTENT_NONE);
	CHECK(resolve_name(CLIF_CTX_COMPOSE, "Ctrl+F") == CLIF_INTENT_NONE);
	CHECK(resolve_name(CLIF_CTX_PROMPT, "Ctrl+F") == CLIF_INTENT_NONE);

	CHECK(resolve_name(CLIF_CTX_MESSAGES, "Ctrl+Z") == CLIF_INTENT_UNDO);
	CHECK(resolve_name(CLIF_CTX_COMPOSE, "Ctrl+Z") == CLIF_INTENT_UNDO);
	CHECK(resolve_name(CLIF_CTX_PROMPT, "Ctrl+Z") == CLIF_INTENT_UNDO);
	CHECK(resolve_name(CLIF_CTX_VIEW, "Ctrl+Z") == CLIF_INTENT_NONE);
	CHECK(resolve_name(CLIF_CTX_DEFAULT, "Ctrl+Z") == CLIF_INTENT_NONE);

	CHECK(resolve_name(CLIF_CTX_MESSAGES, "Ctrl+A") == CLIF_INTENT_SELECT_ALL);
	CHECK(resolve_name(CLIF_CTX_VIEW, "Ctrl+A") == CLIF_INTENT_NONE);
}

static void test_context_bindings(void)
{
	/* [default] */
	CHECK(resolve_name(CLIF_CTX_DEFAULT, ":") == CLIF_INTENT_COMMAND_PROMPT);
	CHECK(resolve_name(CLIF_CTX_MESSAGES, ":") == CLIF_INTENT_COMMAND_PROMPT);
	CHECK(resolve_name(CLIF_CTX_VIEW, ":") == CLIF_INTENT_COMMAND_PROMPT);
	CHECK(resolve_name(CLIF_CTX_PROMPT, ":") == CLIF_INTENT_NONE);
	CHECK(resolve_name(CLIF_CTX_COMPOSE, ":") == CLIF_INTENT_NONE);
	CHECK(resolve_name(CLIF_CTX_DEFAULT, "Tab") == CLIF_INTENT_FOCUS_NEXT);
	CHECK(resolve_name(CLIF_CTX_DEFAULT, "Shift+Tab") == CLIF_INTENT_FOCUS_PREV);
	CHECK(resolve_name(CLIF_CTX_DEFAULT, "Alt+I") == CLIF_INTENT_FOCUS_PREV);
	CHECK(resolve_name(CLIF_CTX_DEFAULT, "Alt+1") == CLIF_INTENT_TAB_1);
	CHECK(resolve_name(CLIF_CTX_DEFAULT, "Alt+0") == CLIF_INTENT_TAB_0);
	CHECK(resolve_name(CLIF_CTX_DEFAULT, "Alt+P") == CLIF_INTENT_TAB_PREV);
	CHECK(resolve_name(CLIF_CTX_DEFAULT, "Alt+N") == CLIF_INTENT_TAB_NEXT);
	CHECK(resolve_name(CLIF_CTX_PROMPT, "Alt+1") == CLIF_INTENT_NONE);

	/* [messages] vs other contexts */
	CHECK(resolve_name(CLIF_CTX_MESSAGES, "a") == CLIF_INTENT_ARCHIVE_MESSAGE);
	CHECK(resolve_name(CLIF_CTX_VIEW, "a") == CLIF_INTENT_ATTACH_FILE);
	CHECK(resolve_name(CLIF_CTX_COMPOSE, "a") == CLIF_INTENT_ATTACH_FILE);
	CHECK(resolve_name(CLIF_CTX_MESSAGES, "d") == CLIF_INTENT_DELETE_MESSAGE);
	CHECK(resolve_name(CLIF_CTX_MESSAGES, "Delete") == CLIF_INTENT_DELETE_MESSAGE);
	CHECK(resolve_name(CLIF_CTX_VIEW, "d") == CLIF_INTENT_DETACH_FILE);
	CHECK(resolve_name(CLIF_CTX_COMPOSE, "d") == CLIF_INTENT_DETACH_FILE);
	CHECK(resolve_name(CLIF_CTX_MESSAGES, "u") == CLIF_INTENT_TOGGLE_READ);
	CHECK(resolve_name(CLIF_CTX_VIEW, "u") == CLIF_INTENT_NONE);
	CHECK(resolve_name(CLIF_CTX_MESSAGES, "*") == CLIF_INTENT_TOGGLE_FLAG);
	CHECK(resolve_name(CLIF_CTX_MESSAGES, "t") == CLIF_INTENT_TOGGLE_THREAD);
	CHECK(resolve_name(CLIF_CTX_MESSAGES, "v") == CLIF_INTENT_TOGGLE_MARK);
	CHECK(resolve_name(CLIF_CTX_MESSAGES, "V") == CLIF_INTENT_CYCLE_VIEW);
	CHECK(resolve_name(CLIF_CTX_VIEW, "V") == CLIF_INTENT_NONE);
	CHECK(resolve_name(CLIF_CTX_COMPOSE, "V") == CLIF_INTENT_NONE);
	CHECK(resolve_name(CLIF_CTX_MESSAGES, "c") == CLIF_INTENT_COMPOSE);
	CHECK(resolve_name(CLIF_CTX_MESSAGES, "e") == CLIF_INTENT_OPEN_IN_EDITOR);
	CHECK(resolve_name(CLIF_CTX_VIEW, "e") == CLIF_INTENT_OPEN_IN_EDITOR);
	CHECK(resolve_name(CLIF_CTX_MESSAGES, "p") == CLIF_INTENT_SAVE_DRAFT);
	CHECK(resolve_name(CLIF_CTX_VIEW, "p") == CLIF_INTENT_SAVE_DRAFT);
	CHECK(resolve_name(CLIF_CTX_MESSAGES, "r") == CLIF_INTENT_REPLY);
	CHECK(resolve_name(CLIF_CTX_MESSAGES, "R") == CLIF_INTENT_REPLY_ALL);
	CHECK(resolve_name(CLIF_CTX_MESSAGES, "f") == CLIF_INTENT_FORWARD);
	CHECK(resolve_name(CLIF_CTX_MESSAGES, "Enter") == CLIF_INTENT_OPEN_MESSAGE);
	CHECK(resolve_name(CLIF_CTX_MESSAGES, "q") == CLIF_INTENT_QUIT);

	/* [view] */
	CHECK(resolve_name(CLIF_CTX_VIEW, "]") == CLIF_INTENT_NEXT_PART);
	CHECK(resolve_name(CLIF_CTX_VIEW, "Alt+J") == CLIF_INTENT_NEXT_PART);
	CHECK(resolve_name(CLIF_CTX_VIEW, "[") == CLIF_INTENT_PREV_PART);
	CHECK(resolve_name(CLIF_CTX_VIEW, "Alt+K") == CLIF_INTENT_PREV_PART);
	CHECK(resolve_name(CLIF_CTX_MESSAGES, "]") == CLIF_INTENT_NONE);
	CHECK(resolve_name(CLIF_CTX_MESSAGES, "/") == CLIF_INTENT_FIND);
	CHECK(resolve_name(CLIF_CTX_MESSAGES, "\\") == CLIF_INTENT_FIND_BACK);
	CHECK(resolve_name(CLIF_CTX_VIEW, "/") == CLIF_INTENT_FIND);
	CHECK(resolve_name(CLIF_CTX_VIEW, "\\") == CLIF_INTENT_FIND_BACK);
	CHECK(resolve_name(CLIF_CTX_MESSAGES, "n") == CLIF_INTENT_FIND_NEXT);
	CHECK(resolve_name(CLIF_CTX_MESSAGES, "N") == CLIF_INTENT_FIND_PREV);
	CHECK(resolve_name(CLIF_CTX_VIEW, "n") == CLIF_INTENT_FIND_NEXT);
	CHECK(resolve_name(CLIF_CTX_VIEW, "N") == CLIF_INTENT_FIND_PREV);
	CHECK(resolve_name(CLIF_CTX_DEFAULT, "\\") == CLIF_INTENT_NONE);
	CHECK(resolve_name(CLIF_CTX_COMPOSE, "\\") == CLIF_INTENT_NONE);
	CHECK(resolve_name(CLIF_CTX_PROMPT, "\\") == CLIF_INTENT_NONE);
	CHECK(resolve_name(CLIF_CTX_VIEW, "H") == CLIF_INTENT_TOGGLE_HEADERS);
	CHECK(resolve_name(CLIF_CTX_MESSAGES, "H") == CLIF_INTENT_NONE);
	CHECK(resolve_name(CLIF_CTX_VIEW, "S") == CLIF_INTENT_SAVE_PART);
	CHECK(resolve_name(CLIF_CTX_MESSAGES, "S") == CLIF_INTENT_NONE);
	CHECK(resolve_name(CLIF_CTX_VIEW, "J") == CLIF_INTENT_NEXT_MESSAGE);
	CHECK(resolve_name(CLIF_CTX_VIEW, "K") == CLIF_INTENT_PREV_MESSAGE);
	CHECK(resolve_name(CLIF_CTX_VIEW, "Enter") == CLIF_INTENT_OPEN_PART);
	CHECK(resolve_name(CLIF_CTX_VIEW, "q") == CLIF_INTENT_CLOSE);

	/* [compose] */
	CHECK(resolve_name(CLIF_CTX_COMPOSE, "Tab") == CLIF_INTENT_FIELD_NEXT);
	CHECK(resolve_name(CLIF_CTX_COMPOSE, "Shift+Tab") == CLIF_INTENT_FIELD_PREV);
	CHECK(resolve_name(CLIF_CTX_COMPOSE, "Alt+I") == CLIF_INTENT_FIELD_PREV);
	CHECK(resolve_name(CLIF_CTX_COMPOSE, "e") == CLIF_INTENT_OPEN_IN_EDITOR);
	CHECK(resolve_name(CLIF_CTX_COMPOSE, "Alt+E") == CLIF_INTENT_OPEN_IN_EDITOR);
	CHECK(resolve_name(CLIF_CTX_COMPOSE, "y") == CLIF_INTENT_SEND_MESSAGE);
	CHECK(resolve_name(CLIF_CTX_COMPOSE, "p") == CLIF_INTENT_SAVE_DRAFT);
	CHECK(resolve_name(CLIF_CTX_COMPOSE, "q") == CLIF_INTENT_CLOSE);
	CHECK(resolve_name(CLIF_CTX_MESSAGES, "y") == CLIF_INTENT_NONE);

	/* [prompt] */
	CHECK(resolve_name(CLIF_CTX_PROMPT, "Left") == CLIF_INTENT_CHAR_LEFT);
	CHECK(resolve_name(CLIF_CTX_PROMPT, "Right") == CLIF_INTENT_CHAR_RIGHT);
	CHECK(resolve_name(CLIF_CTX_PROMPT, "Ctrl+Left") == CLIF_INTENT_WORD_LEFT);
	CHECK(resolve_name(CLIF_CTX_PROMPT, "Alt+,") == CLIF_INTENT_WORD_LEFT);
	CHECK(resolve_name(CLIF_CTX_PROMPT, "Ctrl+Right") == CLIF_INTENT_WORD_RIGHT);
	CHECK(resolve_name(CLIF_CTX_PROMPT, "Alt+.") == CLIF_INTENT_WORD_RIGHT);
	CHECK(resolve_name(CLIF_CTX_PROMPT, "Home") == CLIF_INTENT_LINE_START);
	CHECK(resolve_name(CLIF_CTX_PROMPT, "End") == CLIF_INTENT_LINE_END);
	CHECK(resolve_name(CLIF_CTX_PROMPT, "Ctrl+Home") == CLIF_INTENT_BUFFER_START);
	CHECK(resolve_name(CLIF_CTX_PROMPT, "Alt+<") == CLIF_INTENT_BUFFER_START);
	CHECK(resolve_name(CLIF_CTX_PROMPT, "Ctrl+End") == CLIF_INTENT_BUFFER_END);
	CHECK(resolve_name(CLIF_CTX_PROMPT, "Alt+>") == CLIF_INTENT_BUFFER_END);
	CHECK(resolve_name(CLIF_CTX_PROMPT, "Backspace") == CLIF_INTENT_DELETE_CHAR_LEFT);
	CHECK(resolve_name(CLIF_CTX_PROMPT, "Delete") == CLIF_INTENT_DELETE_CHAR_RIGHT);
	CHECK(resolve_name(CLIF_CTX_PROMPT, "Ctrl+Backspace") == CLIF_INTENT_DELETE_WORD_LEFT);
	CHECK(resolve_name(CLIF_CTX_PROMPT, "Alt+Backspace") == CLIF_INTENT_DELETE_WORD_LEFT);
	CHECK(resolve_name(CLIF_CTX_PROMPT, "Ctrl+Delete") == CLIF_INTENT_DELETE_WORD_RIGHT);
	CHECK(resolve_name(CLIF_CTX_PROMPT, "Alt+D") == CLIF_INTENT_DELETE_WORD_RIGHT);
	CHECK(resolve_name(CLIF_CTX_PROMPT, "Up") == CLIF_INTENT_HISTORY_PREV);
	CHECK(resolve_name(CLIF_CTX_PROMPT, "Down") == CLIF_INTENT_HISTORY_NEXT);
	CHECK(resolve_name(CLIF_CTX_PROMPT, "Tab") == CLIF_INTENT_COMPLETE_NEXT);
	CHECK(resolve_name(CLIF_CTX_PROMPT, "Shift+Tab") == CLIF_INTENT_COMPLETE_PREV);
	CHECK(resolve_name(CLIF_CTX_PROMPT, "Alt+I") == CLIF_INTENT_COMPLETE_PREV);
	CHECK(resolve_name(CLIF_CTX_PROMPT, "Shift+Left") == CLIF_INTENT_SELECT_CHAR_LEFT);
	CHECK(resolve_name(CLIF_CTX_PROMPT, "Shift+Right") == CLIF_INTENT_SELECT_CHAR_RIGHT);
	CHECK(resolve_name(CLIF_CTX_PROMPT, "Alt+M") == CLIF_INTENT_TOGGLE_MARK);
	CHECK(resolve_name(CLIF_CTX_PROMPT, "Enter") == CLIF_INTENT_ACCEPT_LINE);
	CHECK(resolve_name(CLIF_CTX_PROMPT, "Escape") == CLIF_INTENT_CANCEL_MODE);

	/* CSI-u shifted character normalization. */
	tam_key_event_t csiu = {
		.type = TAM_KEY_CHAR,
		.codepoint = 'G',
		.mods = TAM_MOD_SHIFT
	};
	CHECK(clif_intent_resolve(CLIF_CTX_MESSAGES, &csiu) == CLIF_INTENT_BUFFER_END);
}

static void test_forbidden_chords(void)
{
	static const char *const forbidden_names[] = {
		/* Meta belongs exclusively to tam-pane. */
		"Meta+Q", "Meta+Left", "Meta+a", "Meta+1",
		/* Kernel VT collisions. */
		"Alt+Left", "Alt+Right", "Alt+Shift+Left", "Ctrl+Alt+Right",
		"Alt+F1", "Alt+F2", "Alt+F3", "Alt+F4", "Alt+F5", "Alt+F6",
		"Alt+F7", "Alt+F8", "Alt+F9", "Alt+F10", "Alt+F11", "Alt+F12",
		/* CSI / OSC escape-sequence prefixes. */
		"Alt+[", "Alt+]",
		/* Legacy ASCII collisions. */
		"Ctrl+H", "Ctrl+I", "Ctrl+J", "Ctrl+M", "Ctrl+[",
		/* Exceeds three-physical-key ceiling. */
		"Ctrl+Alt+Shift+A", "Ctrl+Alt+Shift+Tab",
	};

	for (size_t i = 0; i < sizeof forbidden_names / sizeof forbidden_names[0]; i++) {
		tam_key_event_t ev;

		CHECK(!clif_key_name_allowed(forbidden_names[i], &ev));
		if (tam_key_name_parse(forbidden_names[i], &ev)) {
			CHECK(clif_chord_forbidden(&ev));
			for (unsigned c = 0; c < (unsigned)CLIF_CTX_COUNT; c++)
				CHECK(clif_intent_resolve((enum clif_context)c, &ev) ==
				      CLIF_INTENT_NONE);
		}
	}

	/* Allowed chords pass clif_key_name_allowed. */
	static const char *const allowed_names[] = {
		"Ctrl+Q", "Ctrl+\\", "Alt+I", "Alt+J", "Alt+K", "Alt+1",
		"Shift+Tab", "PageUp", "F5", "G", "]", "[", "\\", "/", "n", "N"
	};
	for (size_t i = 0; i < sizeof allowed_names / sizeof allowed_names[0]; i++) {
		tam_key_event_t ev;
		CHECK(clif_key_name_allowed(allowed_names[i], &ev));
		CHECK(!clif_chord_forbidden(&ev));
	}
}

static void test_keymap_builtin_parity(void)
{
	struct clif_keymap km;
	char err[256] = "";
	size_t count = 0;
	const struct clif_binding *bindings = clif_builtin_bindings(&count);

	clif_keymap_init(&km);
	CHECK(clif_keymap_load_sources(&km, NULL, 0, err, sizeof err) == 0);

	for (size_t i = 0; i < count; i++) {
		const struct clif_binding *b = &bindings[i];
		tam_key_event_t ev = {
			.type = b->type,
			.codepoint = b->codepoint,
			.mods = b->mods
		};
		enum clif_intent want = clif_intent_resolve(b->context, &ev);
		enum clif_intent got = clif_keymap_resolve(&km, b->context, &ev);

		CHECK(got == want);
	}

	/* Plain characters in [prompt] stay text instead of hitting [default]. */
	tam_key_event_t plain_g = { .type = TAM_KEY_CHAR, .codepoint = 'g', .mods = 0 };
	tam_key_event_t plain_colon = { .type = TAM_KEY_CHAR, .codepoint = ':', .mods = 0 };
	tam_key_event_t ctrl_g = { .type = TAM_KEY_CHAR, .codepoint = 'g', .mods = TAM_MOD_CTRL };

	CHECK(clif_keymap_resolve(&km, CLIF_CTX_PROMPT, &plain_g) == CLIF_INTENT_NONE);
	CHECK(clif_keymap_resolve(&km, CLIF_CTX_PROMPT, &plain_colon) == CLIF_INTENT_NONE);
	CHECK(clif_keymap_resolve(&km, CLIF_CTX_PROMPT, &ctrl_g) == CLIF_INTENT_GUIDANCE);

	clif_keymap_free(&km);
}

static void test_keymap_overrides_and_rejections(void)
{
	struct clif_keymap km;
	char err[256] = "";

	/* Valid override: bind 'x' in messages to archive-message, and replace 'a'. */
	static const char good[] =
		"version 1.0\n"
		"bind tam-clif.messages x archive-message\n"
		"bind tam-clif.messages a toggle-flag replace\n";
	struct tam_action_source good_src = {
		.layer = TAM_ACTION_LAYER_USER,
		.path = "user.actions",
		.data = good,
		.len = sizeof good - 1
	};

	clif_keymap_init(&km);
	CHECK(clif_keymap_load_sources(&km, &good_src, 1, err, sizeof err) == 0);
	tam_key_event_t ev_x = { .type = TAM_KEY_CHAR, .codepoint = 'x', .mods = 0 };
	tam_key_event_t ev_a = { .type = TAM_KEY_CHAR, .codepoint = 'a', .mods = 0 };
	CHECK(clif_keymap_resolve(&km, CLIF_CTX_MESSAGES, &ev_x) == CLIF_INTENT_ARCHIVE_MESSAGE);
	CHECK(clif_keymap_resolve(&km, CLIF_CTX_MESSAGES, &ev_a) == CLIF_INTENT_TOGGLE_FLAG);

	/* --binds prints 4 tab-separated fields per line, including overrides. */
	FILE *tmp = tmpfile();
	CHECK(tmp != NULL);
	if (tmp) {
		CHECK(clif_keymap_print_binds(&km, tmp) == 0);
		rewind(tmp);
		char line[256];
		bool saw_quit = false;
		bool saw_override = false;
		size_t lines = 0;

		while (fgets(line, sizeof line, tmp)) {
			size_t len = strlen(line);
			int tabs = 0;

			if (len > 0 && line[len - 1] == '\n')
				line[--len] = '\0';
			for (size_t i = 0; i < len; i++) {
				if (line[i] == '\t')
					tabs++;
				else
					CHECK((unsigned char)line[i] >= 0x20 && line[i] != 0x7F);
			}
			CHECK(tabs == 3);
			if (strcmp(line, "default\tCtrl+q\tquit\tQuit") == 0)
				saw_quit = true;
			if (strncmp(line, "messages\tx\tarchive-message\t", 27) == 0)
				saw_override = true;
			lines++;
		}
		CHECK(lines > 20);
		CHECK(saw_quit);
		CHECK(saw_override);
		fclose(tmp);
	}
	clif_keymap_free(&km);

	/* Rejections: every bad case fails with file and line in err. */
	static const struct {
		const char *data;
		const char *want_substr;
	} bad_cases[] = {
		{ "version 1.0\nbind tam-clif.bogus x quit\n", "line 2" },
		{ "version 1.0\nbind tam-clif x quit\n", "line 2" },
		{ "version 1.0\nbind tam-clif.messages x no-such-intent\n", "line 2" },
		{ "version 1.0\nbind tam-clif.messages x send-message\n", "line 2" },
		{ "version 1.0\nbind tam-clif.messages Meta+x archive-message\n", "line 2" },
		{ "version 1.0\nbind tam-clif.messages Ctrl+h archive-message\n", "line 2" },
		{ "version 1.0\nbind tam-clif.messages Alt+F1 archive-message\n", "line 2" },
		{ "version 1.0\nbind tam-clif.messages j archive-message\n", "line 2" },
	};

	for (size_t i = 0; i < sizeof bad_cases / sizeof bad_cases[0]; i++) {
		struct tam_action_source bad_src = {
			.layer = TAM_ACTION_LAYER_USER,
			.path = "bad.actions",
			.data = bad_cases[i].data,
			.len = strlen(bad_cases[i].data)
		};

		err[0] = '\0';
		clif_keymap_init(&km);
		CHECK(clif_keymap_load_sources(&km, &bad_src, 1, err, sizeof err) < 0);
		CHECK(strstr(err, "bad.actions") != NULL);
		CHECK(strstr(err, bad_cases[i].want_substr) != NULL);
		clif_keymap_free(&km);
	}
}

int main(void)
{
	test_contexts();
	test_intent_catalog();
	test_builtin_table_audit();
	test_universal_ctrl_map();
	test_context_bindings();
	test_forbidden_chords();
	test_keymap_builtin_parity();
	test_keymap_overrides_and_rejections();

	if (failures != 0) {
		fprintf(stderr, "test_intent: %d failure(s)\n", failures);
		return 1;
	}
	printf("test_intent: contexts, catalog, bindings, guards, shared format and forbidden chords passed\n");
	return 0;
}
