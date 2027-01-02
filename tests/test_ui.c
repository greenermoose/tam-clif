/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * K95 shared libtam-tui tests: every main task by keyboard alone, clicking
 * every visible control, and 256/8/none color & Unicode/ASCII modes.
 */
#define _GNU_SOURCE
#include "accounts.h"
#include "binds.h"
#include "maildir.h"
#include "session.h"
#include "ui.h"

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define ROWS 30
#define COLS 100

static int failures;

#define CHECK(cond) do { \
	if (!(cond)) { \
		fprintf(stderr, "%s:%d: CHECK failed: %s\n", \
		        __FILE__, __LINE__, #cond); \
		failures++; \
	} \
} while (0)

static void row_text(tam_tui_t *tui, int row, char *out, size_t cap)
{
	size_t len = 0;
	tam_tui_cell_t cell;

	out[0] = '\0';
	for (int col = 0; tam_tui_cell(tui, row, col, &cell) && len + 1 < cap; col++)
		len += (size_t)snprintf(out + len, cap - len, "%s", cell.text);
}

static int find_cell_text(tam_tui_t *tui, const char *needle, int *out_row,
                          int *out_col)
{
	tam_tui_rect_t sc = tam_tui_screen(tui);
	char line[COLS * 4 + 1];

	for (int r = 0; r < sc.rows; r++) {
		row_text(tui, r, line, sizeof line);
		char *hit = strstr(line, needle);

		if (hit) {
			/* Map UTF-8 byte offset to cell column. */
			int col = 0;
			size_t bytes = 0;
			size_t target = (size_t)(hit - line);
			tam_tui_cell_t cell;

			while (bytes < target && tam_tui_cell(tui, r, col, &cell)) {
				bytes += strlen(cell.text);
				col++;
			}
			if (out_row)
				*out_row = r;
			if (out_col)
				*out_col = col;
			return 0;
		}
	}
	return -1;
}

static bool screen_has(tam_tui_t *tui, const char *needle)
{
	return find_cell_text(tui, needle, NULL, NULL) == 0;
}

static void pump_bytes(struct clif_session *s, const char *bytes, size_t len)
{
	size_t off = 0;
	tam_tui_event_t ev;

	while (off < len && s->running) {
		int took = tam_tui_feed(s->tui, bytes + off, len - off);

		CHECK(took > 0);
		if (took <= 0)
			break;
		off += (size_t)took;
		while (tam_tui_next(s->tui, &ev) == 1) {
			clif_ui_event(s, &ev);
			if (s->running)
				CHECK(clif_ui_draw(s) == 0);
		}
	}
	while (s->running && tam_tui_waiting(s->tui) &&
	       tam_tui_timeout(s->tui, &ev) == 1) {
		clif_ui_event(s, &ev);
		if (s->running)
			CHECK(clif_ui_draw(s) == 0);
	}
}

static void keys(struct clif_session *s, const char *str)
{
	pump_bytes(s, str, strlen(str));
}

static void mouse_click_at(struct clif_session *s, int button, int row, int col)
{
	char seq[64];

	snprintf(seq, sizeof seq, "\033[<%d;%d;%dM\033[<%d;%d;%dm",
	         button, col + 1, row + 1, button, col + 1, row + 1);
	keys(s, seq);
}

static void mouse_wheel_at(struct clif_session *s, int button, int row, int col)
{
	char seq[48];

	snprintf(seq, sizeof seq, "\033[<%d;%d;%dM", button, col + 1, row + 1);
	keys(s, seq);
}

static void click_text(struct clif_session *s, const char *needle, int button)
{
	int row = -1, col = -1;

	CHECK(find_cell_text(s->tui, needle, &row, &col) == 0);
	if (row >= 0 && col >= 0)
		mouse_click_at(s, button, row, col);
}

static void write_file(const char *path, const char *text)
{
	FILE *f = fopen(path, "w");

	CHECK(f != NULL);
	if (f) {
		CHECK(fputs(text, f) >= 0);
		CHECK(fclose(f) == 0);
	}
}

static void make_box(const char *root, const char *sub)
{
	char p[512];
	static const char *const dirs[] = { "", "/cur", "/new", "/tmp" };

	for (size_t i = 0; i < sizeof dirs / sizeof dirs[0]; i++) {
		if (sub[0])
			snprintf(p, sizeof p, "%s/%s%s", root, sub, dirs[i]);
		else
			snprintf(p, sizeof p, "%s%s", root, dirs[i]);
		CHECK(mkdir(p, 0700) == 0);
	}
}

static void setup_store(char *root, size_t cap, char *dir1, size_t cap1,
                        char *dir2, size_t cap2, char *att_path, size_t att_cap)
{
	char p[512];

	snprintf(root, cap, "/tmp/tam-clif-ui-XXXXXX");
	CHECK(mkdtemp(root) != NULL);
	snprintf(dir1, cap1, "%s/personal", root);
	snprintf(dir2, cap2, "%s/work", root);

	make_box(dir1, "");
	make_box(dir1, ".Archive");
	make_box(dir1, ".Trash");
	make_box(dir1, ".Drafts");
	make_box(dir1, ".Sent");
	make_box(dir2, "");

	snprintf(p, sizeof p, "%s/cur/1700000100.M1.h:2,S", dir1);
	write_file(p,
		"MIME-Version: 1.0\n"
		"From: Alice <alice@example.org>\n"
		"To: me@example.org\n"
		"Subject: Thread root\n"
		"Date: Tue, 14 Nov 2023 22:15:00 +0000\n"
		"Message-ID: <root@ex>\n"
		"Content-Type: multipart/mixed; boundary=\"bnd\"\n"
		"\n"
		"--bnd\n"
		"Content-Type: text/plain\n"
		"\n"
		"Line one of root\n"
		"Needle keyword here\n"
		"Line three\n"
		"--bnd\n"
		"Content-Type: text/plain; name=\"note.txt\"\n"
		"Content-Disposition: attachment; filename=\"note.txt\"\n"
		"\n"
		"attachment-body\n"
		"--bnd--\n");

	snprintf(p, sizeof p, "%s/cur/1700000200.M2.h:2,", dir1);
	write_file(p,
		"From: Bob <bob@example.org>\n"
		"To: me@example.org\n"
		"Subject: Re: Thread root\n"
		"Date: Tue, 14 Nov 2023 22:20:00 +0000\n"
		"Message-ID: <child@ex>\n"
		"References: <root@ex>\n"
		"\n"
		"Reply body line\n");

	snprintf(p, sizeof p, "%s/cur/1700000300.M3.h:2,FS", dir1);
	write_file(p,
		"From: Carol <carol@example.org>\n"
		"To: me@example.org\n"
		"Subject: Flagged item\n"
		"Date: Tue, 14 Nov 2023 22:25:00 +0000\n"
		"Message-ID: <solo@ex>\n"
		"\n"
		"Solo body\n");

	snprintf(p, sizeof p, "%s/cur/1700000400.M4.h:2,S", dir2);
	write_file(p,
		"From: Work <work@example.org>\n"
		"Subject: Work ticket\n"
		"Date: Tue, 14 Nov 2023 22:30:00 +0000\n"
		"\n"
		"Work body\n");

	snprintf(att_path, att_cap, "%s/sample.txt", root);
	write_file(att_path, "attached sample\n");
}

static void open_ui_session(struct clif_session *s, struct clif_config *cfg,
                            struct clif_snapshot *snap,
                            tam_tui_colors_t colors, tam_tui_chars_t chars)
{
	char err[256] = "";
	const tam_tui_options_t topt = {
		.rows = ROWS,
		.cols = COLS,
		.colors = colors,
		.chars = chars,
	};

	CHECK(clif_config_init(cfg) == 0);
	clif_session_init(s, cfg, "xterm-256color", NULL);
	s->snapshot = snap;
	CHECK(clif_state_reconcile(&s->state, snap) == 0);
	(void)clif_session_refresh_threads(s);
	s->tui_actions = clif_binds_new(false, err, sizeof err);
	CHECK(s->tui_actions != NULL && err[0] == '\0');
	s->tui = tam_tui_open(&topt);
	CHECK(s->tui != NULL);
	tam_tui_guide_set(s->tui, "tam-clif");
	tam_tui_use(s->tui, s->tui_actions, clif_ui_view_name(&s->state, &s->view));
	CHECK(clif_ui_draw(s) == 0);
}

static void test_keyboard_tasks(void)
{
	char root[128], dir1[160], dir2[160], att[192], ini[512], cmd[256];
	struct clif_config cfg;
	struct clif_snapshot snap = { 0 };
	struct clif_session s;
	char err[256] = "";

	setup_store(root, sizeof root, dir1, sizeof dir1, dir2, sizeof dir2,
	            att, sizeof att);
	snprintf(ini, sizeof ini, "%s/accounts.ini", root);
	{
		char content[512];
		snprintf(content, sizeof content,
		         "[account.personal]\nmaildir = %s\n"
		         "[account.work]\nmaildir = %s\n", dir1, dir2);
		write_file(ini, content);
	}
	CHECK(clif_accounts_load(ini, &snap, err, sizeof err) == 0);
	open_ui_session(&s, &cfg, &snap, TAM_TUI_COLORS_256,
	                TAM_TUI_CHARS_UNICODE);

	CHECK(screen_has(s.tui, "tam-clif"));
	CHECK(screen_has(s.tui, "personal"));
	CHECK(screen_has(s.tui, "work"));
	CHECK(screen_has(s.tui, "INBOX"));
	CHECK(screen_has(s.tui, "Thread root"));

	/* Account tab switching by keyboard (Alt+2 / Alt+1). */
	keys(&s, "\033" "2");
	CHECK(strcmp(s.state.account_id, "work") == 0);
	CHECK(screen_has(s.tui, "Work ticket"));
	keys(&s, "\033" "1");
	CHECK(strcmp(s.state.account_id, "personal") == 0);
	CHECK(screen_has(s.tui, "Thread root"));

	/* Focus Folders, filter folders, open Archive, then back to INBOX. */
	keys(&s, "\t");
	CHECK(s.state.focus == CLIF_PANE_FOLDERS);
	CHECK(screen_has(s.tui, "*Folders"));
	keys(&s, "/arch\r");
	CHECK(s.sidebar.filter_active);
	keys(&s, "\r");
	CHECK(strcmp(s.state.mailbox_id, ".Archive") == 0);
	CHECK(s.state.focus == CLIF_PANE_MESSAGES);
	keys(&s, "\033[Z"); /* Shift+Tab back to Folders */
	CHECK(s.state.focus == CLIF_PANE_FOLDERS);
	keys(&s, "\033"); /* Escape clears folder filter */
	CHECK(!s.sidebar.filter_active);
	keys(&s, "k\r"); /* back to INBOX */
	CHECK(strcmp(s.state.mailbox_id, ".") == 0);

	/* Thread collapse/expand, virtual view cycle, mark, flag, archive+undo. */
	keys(&s, "j"); /* child message */
	keys(&s, "t"); /* collapse thread */
	CHECK(screen_has(s.tui, "[+1]"));
	keys(&s, "t"); /* expand thread */
	CHECK(screen_has(s.tui, "Re: Thread root"));

	keys(&s, "V"); /* Unread */
	CHECK(s.sidebar.view == CLIF_VIEW_UNREAD);
	CHECK(screen_has(s.tui, "[unread]"));
	keys(&s, "V"); /* Flagged */
	CHECK(s.sidebar.view == CLIF_VIEW_FLAGGED);
	keys(&s, "V"); /* All */
	CHECK(s.sidebar.view == CLIF_VIEW_ALL);

	keys(&s, "v"); /* Mark */
	CHECK(s.state.mark_count == 1);
	keys(&s, "a"); /* Archive */
	CHECK(screen_has(s.tui, "archive 1"));
	keys(&s, "\x1a"); /* Ctrl+Z undo */
	CHECK(screen_has(s.tui, "undid 1"));
	keys(&s, "\x19"); /* Ctrl+Y redo */
	keys(&s, "\x1a"); /* Ctrl+Z undo back */

	/* Prompt search ('/' + 'n' + 'Escape') and ':filter'. */
	keys(&s, "/Flagged\r");
	CHECK(s.search.active);
	keys(&s, ":filter Flagged\r");
	CHECK(s.search.filter_active && s.search.row_count == 1);
	keys(&s, "\033"); /* clear filter */
	CHECK(!s.search.filter_active);
	keys(&s, "\033"); /* clear search */
	CHECK(!s.search.active);

	/* Open message viewer, navigate parts/headers/search/messages, close. */
	keys(&s, "\033[H\r"); /* Home -> Thread root -> Enter */
	CHECK(s.view.open);
	CHECK(screen_has(s.tui, "*View "));
	CHECK(screen_has(s.tui, "Line one of root"));
	keys(&s, "/Needle\r");
	CHECK(s.search.view_active);
	keys(&s, "]"); /* next MIME part */
	CHECK(s.view.part_index == 1);
	CHECK(screen_has(s.tui, "attachment-body"));
	keys(&s, "["); /* prev MIME part */
	CHECK(s.view.part_index == 0);
	keys(&s, "H"); /* raw headers */
	CHECK(s.view.show_raw_headers);
	keys(&s, "J"); /* next message */
	CHECK(strstr(s.view.title, "Thread root") != NULL);
	keys(&s, "q"); /* close viewer */
	CHECK(!s.view.open);

	/* Compose, attach via shared prompt, detach, save draft, discard. */
	keys(&s, "c");
	CHECK(s.compose_open);
	keys(&s, "a");
	CHECK(s.prompt_open && s.prompt_kind == CLIF_PROMPT_ATTACH);
	keys(&s, att);
	keys(&s, "\r");
	CHECK(s.compose.attach_count == 1);
	keys(&s, "d");
	CHECK(s.compose.attach_count == 0);
	keys(&s, "p");
	CHECK(screen_has(s.tui, "saved to Drafts"));
	keys(&s, "\x11"); /* Ctrl+Q refused while draft open */
	CHECK(s.running);
	CHECK(screen_has(s.tui, "unsent message"));
	keys(&s, "\x04"); /* Ctrl+D discards draft */
	CHECK(!s.compose_open);

	/* Guide overlay (g / Ctrl+G) and Commands palette (Ctrl+E). */
	keys(&s, "g");
	CHECK(tam_tui_modal(s.tui) == TAM_TUI_MODAL_HELP);
	CHECK(screen_has(s.tui, "Guide"));
	CHECK(screen_has(s.tui, "Reading mail"));
	keys(&s, "q");
	CHECK(tam_tui_modal(s.tui) == TAM_TUI_MODAL_NONE);

	keys(&s, "\x05"); /* Ctrl+E Commands menu */
	CHECK(tam_tui_modal(s.tui) == TAM_TUI_MODAL_MENU);
	CHECK(screen_has(s.tui, "Commands"));
	keys(&s, "\033");
	CHECK(tam_tui_modal(s.tui) == TAM_TUI_MODAL_NONE);

	/* Quit by keyboard. */
	keys(&s, "q");
	CHECK(!s.running);

	clif_session_free(&s);
	clif_accounts_free(&snap);
	clif_config_free(&cfg);
	snprintf(cmd, sizeof cmd, "rm -rf '%s'", root);
	CHECK(system(cmd) == 0);
}

static void test_click_every_control(void)
{
	char root[128], dir1[160], dir2[160], att[192], ini[512], cmd[256];
	struct clif_config cfg;
	struct clif_snapshot snap = { 0 };
	struct clif_session s;
	char err[256] = "";

	setup_store(root, sizeof root, dir1, sizeof dir1, dir2, sizeof dir2,
	            att, sizeof att);
	snprintf(ini, sizeof ini, "%s/accounts.ini", root);
	{
		char content[512];
		snprintf(content, sizeof content,
		         "[account.personal]\nmaildir = %s\n"
		         "[account.work]\nmaildir = %s\n", dir1, dir2);
		write_file(ini, content);
	}
	CHECK(clif_accounts_load(ini, &snap, err, sizeof err) == 0);
	open_ui_session(&s, &cfg, &snap, TAM_TUI_COLORS_256,
	                TAM_TUI_CHARS_UNICODE);

	/* 1. Account tabs on row 0. */
	click_text(&s, "work", 0);
	CHECK(strcmp(s.state.account_id, "work") == 0);
	CHECK(screen_has(s.tui, "Work ticket"));
	click_text(&s, "personal", 0);
	CHECK(strcmp(s.state.account_id, "personal") == 0);

	/* 2. Folder list rows: click, double-click open, right-click menu, wheel. */
	click_text(&s, "Archive", 0);
	CHECK(s.state.focus == CLIF_PANE_FOLDERS);
	CHECK(strcmp(s.state.folder_id, ".Archive") == 0);
	click_text(&s, "Archive", 0);
	CHECK(strcmp(s.state.mailbox_id, ".Archive") == 0);
	click_text(&s, "INBOX", 0);
	click_text(&s, "INBOX", 0);
	CHECK(strcmp(s.state.mailbox_id, ".") == 0);

	/* Right-click folder opens context menu. */
	click_text(&s, "Drafts", 2);
	CHECK(tam_tui_modal(s.tui) == TAM_TUI_MODAL_MENU);
	keys(&s, "\033");
	CHECK(tam_tui_modal(s.tui) == TAM_TUI_MODAL_NONE);

	/* 3. Message list rows: click, right-click menu, wheel, double-click open. */
	click_text(&s, "Flagged item", 0);
	CHECK(s.state.focus == CLIF_PANE_MESSAGES);
	CHECK(strcmp(s.state.cursor_key, "1700000300.M3.h") == 0);

	click_text(&s, "Thread root", 2); /* right-click opens message menu */
	CHECK(tam_tui_modal(s.tui) == TAM_TUI_MODAL_MENU);
	keys(&s, "\033");
	CHECK(tam_tui_modal(s.tui) == TAM_TUI_MODAL_NONE);

	/* Wheel down on message list. */
	{
		int mr = -1, mc = -1;
		CHECK(find_cell_text(s.tui, "Thread root", &mr, &mc) == 0);
		mouse_wheel_at(&s, 65, mr, mc);
	}

	/* Double-click Thread root to open [view]. */
	click_text(&s, "Thread root", 0);
	click_text(&s, "Thread root", 0);
	CHECK(s.view.open);
	CHECK(screen_has(s.tui, "*View "));

	/* 4. Click EVERY button in the [view] action bar. */
	click_text(&s, "Headers", 0);
	CHECK(s.view.show_raw_headers);
	click_text(&s, "Headers", 0);
	CHECK(!s.view.show_raw_headers);

	click_text(&s, "Part >", 0);
	CHECK(s.view.part_index == 1);
	click_text(&s, "< Part", 0);
	CHECK(s.view.part_index == 0);

	click_text(&s, "Msg >", 0);
	CHECK(strcmp(s.state.cursor_key, "1700000200.M2.h") == 0);
	click_text(&s, "< Msg", 0);
	CHECK(strcmp(s.state.cursor_key, "1700000100.M1.h") == 0);

	/* Wheel on viewer body. */
	{
		int vr = -1, vc = -1;
		CHECK(find_cell_text(s.tui, "Line one of root", &vr, &vc) == 0);
		mouse_wheel_at(&s, 65, vr, vc);
	}

	/* Save button (staying inside temp work dir via chdir). */
	{
		char cwd[512];
		CHECK(getcwd(cwd, sizeof cwd) != NULL);
		CHECK(chdir(root) == 0);
		click_text(&s, "Save", 0);
		CHECK(chdir(cwd) == 0);
	}

	/* Close button closes [view]. */
	click_text(&s, "Close", 0);
	CHECK(!s.view.open);

	/* 5. Click bottom status bar hints + Guide [X] button. */
	click_text(&s, "Guide", 0);
	CHECK(tam_tui_modal(s.tui) == TAM_TUI_MODAL_HELP);
	click_text(&s, "[X]", 0);
	CHECK(tam_tui_modal(s.tui) == TAM_TUI_MODAL_NONE);

	click_text(&s, "Commands", 0);
	CHECK(tam_tui_modal(s.tui) == TAM_TUI_MODAL_MENU);
	keys(&s, "\033");

	click_text(&s, "Quit", 0);
	CHECK(!s.running);

	clif_session_free(&s);
	clif_accounts_free(&snap);
	clif_config_free(&cfg);
	snprintf(cmd, sizeof cmd, "rm -rf '%s'", root);
	CHECK(system(cmd) == 0);
}

static void test_display_modes(void)
{
	const struct clif_message messages[] = {
		{ "m1:2,", "Café subject" },
	};
	const struct clif_mailbox boxes[] = {
		{ ".", "INBOX", messages, 1 },
	};
	const struct clif_account accounts[] = {
		{ "personal", "personal", boxes, 1, NULL },
	};
	struct clif_snapshot snap = { accounts, 1 };
	struct clif_config cfg;
	struct clif_session s;

	/* 8-color Linux console + ASCII. */
	open_ui_session(&s, &cfg, &snap, TAM_TUI_COLORS_8, TAM_TUI_CHARS_ASCII);
	CHECK(screen_has(s.tui, "|"));
	CHECK(!screen_has(s.tui, "│"));
	CHECK(screen_has(s.tui, "Caf? subject"));
	clif_session_free(&s);
	clif_config_free(&cfg);

	/* NO_COLOR + ASCII. */
	open_ui_session(&s, &cfg, &snap, TAM_TUI_COLORS_NONE, TAM_TUI_CHARS_ASCII);
	CHECK(screen_has(s.tui, "|"));
	CHECK(screen_has(s.tui, "tam-clif"));
	clif_session_free(&s);
	clif_config_free(&cfg);
}

int main(void)
{
	test_keyboard_tasks();
	test_click_every_control();
	test_display_modes();

	if (failures != 0) {
		fprintf(stderr, "test_ui: %d failure(s)\n", failures);
		return 1;
	}
	printf("test_ui: K95 keyboard, click-every-control and display modes passed\n");
	return 0;
}
