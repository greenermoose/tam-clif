# Ideas from alot

## What it is

- **What it is:** A full-screen terminal front end for notmuch, offered as
  an alternative to the notmuch Emacs mode.
- **Developers:** Patrick Totzke (pazz) and contributors.
- **License:** GPL-3.0 or later.
- **Language:** Python.
- **Version:** 0.12 (Arch package).
- **Source:** <https://github.com/pazz/alot>.
- **Arch:** official package (`alot`).

## Ideas worth taking

### 1. Tag-based searches instead of folders — `consider`
- alot's whole UI is built on notmuch queries. tam-clif can borrow the
  *interaction* (search-first, named queries) without the dependency.
- Maps to P4.

### 2. Full PGP/MIME signing and encryption — `adopt`
- alot does PGP/MIME well via external tooling. Confirms the P7 plan.
- Maps to P7.

### 3. Python hooks for custom behaviour — `consider`
- Hooks are valuable; tam-clif should expose them as external commands or
  a small documented hook table rather than a Python runtime.
- Maps to P6.

### 4. INI-style config plus optional hooks — `adopt`
- tam-clif's `binds.ini`/`tam-clif.ini` already follows this shape.
- Maps to P1/P6.

## Things to avoid

- **Python runtime dependency.** Off-limits for the core binary.
- **No direct IMAP/SMTP.** alot needs mbsync and msmtp; that is fine for
  a notmuch frontend but tam-clif must also work as a plain Maildir MUA.
- **No S/MIME.** tam-clif plans S/MIME via external tools if at all.

## Where to look

- `alot.readthedocs.io` (configuration, accounts).
- `~/.config/alot/config` examples.
- Hooks documentation.

## Notes

Starter notes from the project site and docs; not source-reviewed. Verify
before acting.

## Catalogue cross-check (2026-12-19)

- **Catalogue category:** terminal-mua; detailed entry in `linux-email-programs-research-2026-12-19.md`.
- **Principal developer:** Patrick Totzke.
- **Language(s):** Python. **Licence:** GPL-3.0-or-later. **Status:** Active as of 2026-12-19. **Platform:** Linux/macOS/BSD; Windows via WSL.
- **Source:** <https://github.com/pazz/alot>
- **Interesting ideas (catalogue):** notmuch front end: tag/search/thread buffers, modular command-prompt interface, urwid TUI, alternative to Emacs notmuch mode.
- **Tamlinux relevance (catalogue):** Command-prompt buffer model and Python extensibility; notmuch tags visible/searchable.
- **Verification:** Partial: some packaging says GPL-3.0-only, pyproject says GPL-3.0-or-later; nothing run-tested. Upgraded 2026-12-19 by cross-checking the existing notes above against the catalogue and research report; an `adopt` here still requires a source check before code lands (see README-ideas).
- **Research summary:** notmuch buffers behind a command-prompt interface (Python/urwid). **Astroid** is the same idea as a graphical GTK/WebKit client that delegates fetch/sync/send entirely; its WebKit weight is the anti-pattern for old hardware. **bower** is a curses notmuch front end that can call notmuch on a remote mail host over ssh — thin client, remote index. **mutt-kz** put libnotmuch inside Mutt (virtual folders as saved queries, tag editing, sidebar) and is deprecated in favour of NeoMutt, which absorbed the idea. **Heliotrope** (backend, JSON-over-HTTP API) and **Turnsole** (its thin curses client) split the search-first design across a network seam; both are archived, which is itself data about maintenance cost. - Newer TUIs sampled: **TideMail** (Go/Bubble Tea, one-screen accounts/labels/list/reader, unified inbox, OAuth, headless JSON sharing the same cache/outbox), **Matcha** (Go/Bubble Tea, IMAP/JMAP/POP3/Maildir, plugin marketplace and daemon per secondary claims), **tuimail** (Rust/ratatui, autodiscovery, keychain, offline cache, a `--demo` fake-mail mode and setup diagnostics, MCP agent access), **Indicium Mail TUI** (Rust three-pane, SQLite/FTS, IMAP IDLE, in-TUI OAuth, single-binary claim), **Vmail** (Vim itself as a Gmail UI — the editor-as-MUA extreme). The recurring new ideas are autodiscovery wizards, demo/diagnostic modes, and agent access; the recurring risk is single-maintainer churn.
