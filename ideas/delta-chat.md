# Ideas from Delta Chat (Desktop)
## What it is
- **What it is:** Chat UX over ordinary IMAP/SMTP; Autocrypt plus SecureJoin for guaranteed E2EE; no phone number or central account; chatmail servers as an option; per-account SQLite database.
- **Principal developer:** Delta Chat contributors.
- **Language:** TypeScript (Electron desktop; Rust core library). **Licence:** GPL-3.0-or-later (desktop; core library MPL-2.0 per Debian RFP).
- **Status:** Active (repo crawled 2026-12-19). **Platform:** Linux, macOS, Windows desktop; mobile clients separate.
- **Source:** <https://github.com/deltachat/deltachat-desktop>
- **Catalogue category:** `gui-boundary` (see `linux-email-programs-research-2026-12-19.md`, § GUI boundary).

## Ideas worth taking
### 1. Chat UX over ordinary IMAP/SMTP — `reject`
- Chat UX over ordinary IMAP/SMTP.
- Verdict reason: as a core dependency or model for the TUI; the distinct idea is `consider` only as a lesson.
### 2. Autocrypt plus SecureJoin for guaranteed E2EE — `consider`
- Autocrypt plus SecureJoin for guaranteed E2EE.
### 3. No phone number or central account — `consider`
- no phone number or central account.
### 4. Chatmail servers as an option — `consider`
- chatmail servers as an option.
### 5. Per-account SQLite database — `consider`
- per-account SQLite database.
### 6. Tamlinux relevance — `consider`
- Boundary only: proves Autocrypt works at consumer scale and that mail transport can carry a non-mail UX; Electron footprint is the opposite of Tamlinux goals. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 7. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Delta Chat (Desktop)** — chat-over-email with Autocrypt at consumer scale; the Electron cost is the counter-lesson.

## Relationship to tam-clif phases
- PH05 (compose/send, in progress; 0.5.4 msmtp/tam-ring next) — `$EDITOR` handoff, secrets off `argv`.
- PH06 (async, ex-commands, binds.ini, help bar, planned) — main home for UI/command ideas.
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.
- No phase — GUI boundary row; lesson only, out of scope for the TUI core (ROADMAP.md: out of scope).

## Things to avoid
- **GUI/desktop coupling for the core client — `reject`.** A graphical client, widget, or web view does not fit a pure-C17 `TERM=linux` TUI; take only the named lesson, if any.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/deltachat/deltachat-desktop>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: Delta Chat (Desktop)).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § GUI boundary.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Primary repo opened 2026-12-19; core licence from secondary source (partial); nothing run-tested.
