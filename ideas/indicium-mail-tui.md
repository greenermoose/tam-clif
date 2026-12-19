# Ideas from Indicium Mail TUI
## What it is
- **What it is:** Three-pane IMAP/SMTP, SQLite cache/full-text search, IMAP IDLE push, HTML inline without browser, OAuth in TUI, MCP tools, single binary claim.
- **Principal developer:** a2-stuff (principal person uncertain).
- **Language:** Rust. **Licence:** MIT.
- **Status:** Active/new as of 2026-12-19. **Platform:** Linux/Unix (partial).
- **Source:** <https://github.com/a2-stuff/Indicium-Mail-TUI>
- **Catalogue category:** `terminal-mua` (see `linux-email-programs-research-2026-12-19.md`, § Terminal MUAs).

## Ideas worth taking
### 1. Three-pane IMAP/SMTP, SQLite cache/full-text search, IMAP IDLE push, HTML inline without b… — `consider`
- Three-pane IMAP/SMTP, SQLite cache/full-text search, IMAP IDLE push, HTML inline without browser, OAuth in TUI, MCP tools, single binary claim.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Tamlinux relevance — `consider`
- IDLE push, in-TUI OAuth and attachment previews; MCP surface again needs permission model. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 3. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **alot** — notmuch buffers behind a command-prompt interface (Python/urwid). **Astroid** is the same idea as a graphical GTK/WebKit client that delegates fetch/sync/send entirely; its WebKit weight is the anti-pattern for old hardware. **bower** is a curses notmuch front end that can call notmuch on a remote mail host over ssh — thin client, remote index. **mutt-kz** put libnotmuch inside Mutt (virtual folders as saved queries, tag editing, sidebar) and is deprecated in favour of NeoMutt, which absorbed the idea. **Heliotrope** (backend, JSON-over-HTTP API) and **Turnsole** (its thin curses client) split the search-first design across a network seam; both are archived, which is itself data about maintenance cost. - Newer TUIs sampled: **TideMail** (Go/Bubble Tea, one-screen accounts/labels/list/reader, unified inbox, OAuth, headless JSON sharing the same cache/outbox), **Matcha** (Go/Bubble Tea, IMAP/JMAP/POP3/Maildir, plugin marketplace and daemon per secondary claims), **tuimail** (Rust/ratatui, autodiscovery, keychain, offline cache, a `--demo` fake-mail mode and setup diagnostics, MCP agent access), **Indicium Mail TUI** (Rust three-pane, SQLite/FTS, IMAP IDLE, in-TUI OAuth, single-binary claim), **Vmail** (Vim itself as a Gmail UI — the editor-as-MUA extreme). The recurring new ideas are autodiscovery wizards, demo/diagnostic modes, and agent access; the recurring risk is single-maintainer churn.

## Relationship to tam-clif phases
- PH04 (threading/search, done) — reconcile any new idea against what landed; do not re-propose it.
- PH03 (MIME/filters, done) — external `[filters]` pipeline with bounds is the settled shape.
- PH05 (compose/send, in progress; 0.5.4 msmtp/tam-ring next) — `$EDITOR` handoff, secrets off `argv`.
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/a2-stuff/Indicium-Mail-TUI>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: Indicium Mail TUI).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Terminal MUAs.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial: developer/platform/licence from secondary listings; single-binary is project claim; nothing run-tested.
