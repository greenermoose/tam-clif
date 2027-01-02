/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: libtam-tui action table built directly from src/intent.c.
 */
#include "binds.h"

#include "intent.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#define CLIF_BINDS_MAX_ACTIONS 64
#define CLIF_BINDS_KEY_POOL 256

static char g_key_pool[CLIF_BINDS_KEY_POOL][32];
static size_t g_key_pool_used;
static tam_tui_action_t g_tables[CLIF_CTX_COUNT][CLIF_BINDS_MAX_ACTIONS];
static size_t g_table_counts[CLIF_CTX_COUNT];
static bool g_tables_ready;

static const char *intern_key(const tam_key_event_t *ev)
{
	char buf[32];

	if (tam_key_name_format(ev, buf, sizeof buf) >= sizeof buf)
		return NULL;
	for (size_t i = 0; i < g_key_pool_used; i++) {
		if (strcmp(g_key_pool[i], buf) == 0)
			return g_key_pool[i];
	}
	if (g_key_pool_used >= CLIF_BINDS_KEY_POOL)
		return NULL;
	snprintf(g_key_pool[g_key_pool_used], sizeof g_key_pool[0], "%s", buf);
	return g_key_pool[g_key_pool_used++];
}

static void init_tables(void)
{
	size_t nspecs = 0, nbinds = 0;
	const struct clif_intent_spec *specs = clif_intent_table(&nspecs);
	const struct clif_binding *binds = clif_builtin_bindings(&nbinds);

	if (g_tables_ready)
		return;
	for (unsigned c = 0; c < (unsigned)CLIF_CTX_COUNT; c++) {
		unsigned cmask = CLIF_CTX_MASK(c);
		size_t out_n = 0;

		if (c == CLIF_CTX_PROMPT)
			continue;
		for (size_t s = 0; s < nspecs; s++) {
			const struct clif_intent_spec *sp = &specs[s];
			tam_tui_action_t entry = { 0 };
			size_t nkeys = 0;
			bool has_flags =
				((sp->hint_contexts | sp->menu_contexts) & cmask) != 0;

			for (size_t b = 0; b < nbinds; b++) {
				tam_key_event_t ev = { 0 };
				const char *kname;

				if (binds[b].context != (enum clif_context)c ||
				    binds[b].intent != sp->intent)
					continue;
				ev.type = binds[b].type;
				ev.codepoint = binds[b].codepoint;
				ev.mods = binds[b].mods;
				kname = intern_key(&ev);
				if (kname && nkeys < TAM_TUI_KEYS_MAX)
					entry.keys[nkeys++] = kname;
			}
			if (nkeys == 0 && !has_flags &&
			    !(c == CLIF_CTX_DEFAULT &&
			      sp->intent == CLIF_INTENT_RELOAD_KEYS))
				continue;
			if (out_n >= CLIF_BINDS_MAX_ACTIONS)
				break;
			entry.id = sp->name;
			entry.title = sp->title;
			if (sp->hint_contexts & cmask)
				entry.flags |= TAM_TUI_HINT;
			if (sp->menu_contexts & cmask)
				entry.flags |= TAM_TUI_MENU;
			g_tables[c][out_n++] = entry;
		}
		g_table_counts[c] = out_n;
	}
	g_tables_ready = true;
}

/* Rewrite "path:12: msg" from tam_tui_actions_load into "path: line 12: msg"
 * when "line " is not yet present, matching tam-clif CLI diagnostics. */
static void normalize_diag(char *err, size_t errlen)
{
	char copy[300];
	const char *p, *colon1 = NULL, *colon2 = NULL;

	if (!err || !err[0] || strstr(err, ": line ") != NULL)
		return;
	for (p = err; *p; p++) {
		if (*p == ':' && isdigit((unsigned char)p[1])) {
			const char *q = p + 1;

			while (isdigit((unsigned char)*q))
				q++;
			if (*q == ':' && q[1] == ' ') {
				colon1 = p;
				colon2 = q;
				break;
			}
		}
	}
	if (!colon1 || !colon2)
		return;
	snprintf(copy, sizeof copy, "%.*s: line %.*s%s",
	         (int)(colon1 - err), err,
	         (int)(colon2 - (colon1 + 1)), colon1 + 1,
	         colon2);
	snprintf(err, errlen, "%s", copy);
}

tam_tui_actions_t *clif_binds_new(bool user, char *err, size_t errlen)
{
	tam_tui_actions_t *a;
	int rc;

	if (err && errlen > 0)
		err[0] = '\0';
	init_tables();
	a = tam_tui_actions_new("tam-clif");
	if (!a) {
		if (err && errlen > 0)
			snprintf(err, errlen, "out of memory");
		return NULL;
	}
	for (unsigned c = 0; c < (unsigned)CLIF_CTX_COUNT; c++) {
		if (c == CLIF_CTX_PROMPT || g_table_counts[c] == 0)
			continue;
		if (tam_tui_actions_add(a, clif_context_name((enum clif_context)c),
		                        g_tables[c], g_table_counts[c]) < 0) {
			if (err && errlen > 0)
				snprintf(err, errlen, "out of memory");
			tam_tui_actions_free(a);
			return NULL;
		}
	}
	rc = tam_tui_actions_load(a, user, NULL, err, errlen);
	if (rc < 0) {
		normalize_diag(err, errlen);
		tam_tui_actions_free(a);
		return NULL;
	}
	if (user) {
		struct clif_keymap km;
		char km_err[300] = "";

		clif_keymap_init(&km);
		if (clif_keymap_load_default(&km, NULL, km_err, sizeof km_err) < 0) {
			if (err && errlen > 0)
				snprintf(err, errlen, "%s", km_err);
			clif_keymap_free(&km);
			tam_tui_actions_free(a);
			return NULL;
		}
		clif_keymap_free(&km);
	}
	return a;
}

static int write_line(void *ctx, const char *line, size_t len)
{
	return fwrite(line, 1, len, (FILE *)ctx) == len ? 0 : -1;
}

int clif_binds_print(const tam_tui_actions_t *actions, FILE *out)
{
	if (!actions || !out)
		return -1;
	return tam_tui_actions_binds(actions, write_line, out);
}
