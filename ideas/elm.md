# Ideas from Elm
## What it is
- **What it is:** One of first full-screen text UIs for mail; single-key commands, menu/help lines for novices; aliases; freely available source popularised TUI mail.
- **Principal developer:** Dave Taylor (original, at HP); later volunteer team; Bill Pemberton coordinator/maintainer per secondary source.
- **Language:** C (not verified from primary source - flagged). **Licence:** BSD-like / Elm licence (USENET Community Trust + Dave Taylor copyright; custom terms).
- **Status:** Historical/discontinued as upstream; forks exist per secondary source. **Platform:** Unix.
- **Source:** No public repo found
- **Catalogue category:** `historical` (see `linux-email-programs-research-2026-12-19.md`, § Historical / influential).

## Ideas worth taking
### 1. One of first full-screen text UIs for mail — `consider`
- One of first full-screen text UIs for mail.
- Verdict reason: as a historical lesson only; revival or compatibility is not proposed.
### 2. Single-key commands, menu/help lines for novices — `consider`
- single-key commands, menu/help lines for novices.
### 3. Aliases — `consider`
- aliases.
### 4. Freely available source popularised TUI mail — `consider`
- freely available source popularised TUI mail.
### 5. Tamlinux relevance — `consider`
- Novice-visible key help and one-screen index - discoverability lesson for tam-last mail UI. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 6. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Elm** and **Pine** — on-screen menus and single-key commands for novices; Pine's Pico composer and roles. Pine's semi-free University of Washington licence barred modified redistribution and eventually produced Alpine — licensing as a design force.

## Relationship to tam-clif phases
- PH04 (threading/search, done) — reconcile any new idea against what landed; do not re-propose it.
- PH06 (async, ex-commands, binds.ini, help bar, planned) — main home for UI/command ideas.

## Things to avoid
- **Reviving or cloning it — `reject`.** Historical programs are evidence for design lessons, not candidates to resurrect or keep compatible with.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source: No public repo found (no public repository recorded in the catalogue; verify before relying on any detail).
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: Elm).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Historical / influential.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial verification: language and current fork status not primary-verified. No-repo: historical source distributions/forks; no canonical public repo verified.
