# Ideas from Heliotrope
## What it is
- **What it is:** Not a TUI itself: personal threaded search-centric mail server/backend with JSON-over-HTTP API for clients like Turnsole.
- **Principal developer:** William Morgan.
- **Language:** Ruby and C. **Licence:** Not stated in sources consulted.
- **Status:** Unmaintained/archived as of 2026-12-19. **Platform:** Linux/Unix (Ruby).
- **Source:** <https://github.com/sup-heliotrope/heliotrope>
- **Catalogue category:** `terminal-mua` (see `linux-email-programs-research-2026-12-19.md`, § Terminal MUAs).

## Ideas worth taking
### 1. Not a TUI itself: personal threaded search-centric mail server/backend with JSON-over-HTTP… — `consider`
- Not a TUI itself: personal threaded search-centric mail server/backend with JSON-over-HTTP API for clients like Turnsole.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Tamlinux relevance — `consider`
- Client/server split: local mail daemon + thin TUIs, API-first design for Tamlinux. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 3. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **alot** — notmuch buffers behind a command-prompt interface (Python/urwid). **Astroid** is the same idea as a graphical GTK/WebKit client that delegates fetch/sync/send entirely; its WebKit weight is the anti-pattern for old hardware. **bower** is a curses notmuch front end that can call notmuch on a remote mail host over ssh — thin client, remote index. **mutt-kz** put libnotmuch inside Mutt (virtual folders as saved queries, tag editing, sidebar) and is deprecated in favour of NeoMutt, which absorbed the idea. **Heliotrope** (backend, JSON-over-HTTP API) and **Turnsole** (its thin curses client) split the search-first design across a network seam; both are archived, which is itself data about maintenance cost. - Newer TUIs sampled: **TideMail** (Go/Bubble Tea, one-screen accounts/labels/list/reader, unified inbox, OAuth, headless JSON sharing the same cache/outbox), **Matcha** (Go/Bubble Tea, IMAP/JMAP/POP3/Maildir, plugin marketplace and daemon per secondary claims), **tuimail** (Rust/ratatui, autodiscovery, keychain, offline cache, a `--demo` fake-mail mode and setup diagnostics, MCP agent access), **Indicium Mail TUI** (Rust three-pane, SQLite/FTS, IMAP IDLE, in-TUI OAuth, single-binary claim), **Vmail** (Vim itself as a Gmail UI — the editor-as-MUA extreme). The recurring new ideas are autodiscovery wizards, demo/diagnostic modes, and agent access; the recurring risk is single-maintainer churn.

## Relationship to tam-clif phases
- PH04 (threading/search, done) — reconcile any new idea against what landed; do not re-propose it.
- PH07 (PGP via external `gpg`, planned) — never embed a crypto stack.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/sup-heliotrope/heliotrope>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: Heliotrope).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Terminal MUAs.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial: included per brief though backend not MUA; licence not found in repo listing consulted; nothing run-tested.
