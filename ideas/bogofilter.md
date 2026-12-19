# Ideas from bogofilter
## What it is
- **What it is:** Trainable Bayesian spam/ham classification from headers+body; learns from corrections; pluggable database backends, SQLite3 default in 1.3.0 line; fast claim is upstream, unbenchmarked here.
- **Principal developer:** Eric S. Raymond (original); David Relson; Matthias Andree (maintainer).
- **Language:** C. **Licence:** GPL-2.0-or-later (some files GPL-3.0-or-later/other).
- **Status:** Active maintenance as of 2026-12-19; 1.3.0 release candidates 2025-2026 seen, 1.2.5 stable. **Platform:** Linux; BSD; Unix-like; macOS.
- **Source:** <https://gitlab.com/bogofilter/bogofilter.git>
- **Catalogue category:** `sync-fetch-filter-send` (see `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send).

## Ideas worth taking
### 1. Trainable Bayesian spam/ham classification from headers+body — `consider`
- Trainable Bayesian spam/ham classification from headers+body.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Learns from corrections — `consider`
- learns from corrections.
### 3. Pluggable database backends, SQLite3 default in 1.3.0 line — `consider`
- pluggable database backends, SQLite3 default in 1.3.0 line.
### 4. Fast claim is upstream, unbenchmarked here — `consider`
- fast claim is upstream, unbenchmarked here.
### 5. Tamlinux relevance — `consider`
- Local trainable filter as a pipe stage before delivery; user corrections are training data the UI must make easy and visible. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 6. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Filter owner:** **procmail**/**maildrop**/**fdm** rules at delivery time, **imapfilter** rules on the server before anything downloads, **bogofilter** as a trainable pipe stage. Three places to filter, with different bandwidth and visibility trade-offs. imapfilter is also the Lua data point: Lua as configuration *and* extension language, with Lua 5.5 listed among supported versions — directly checkable against Fred's Lua 5.5-written-5.4-compatible rule.

## Relationship to tam-clif phases
- PH04 (threading/search, done) — reconcile any new idea against what landed; do not re-propose it.
- PH03 (MIME/filters, done) — external `[filters]` pipeline with bounds is the settled shape.
- PH06 (async, ex-commands, binds.ini, help bar, planned) — main home for UI/command ideas.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A second, competing sync/send owner — `reject` unless it replaces a settled choice.** `mbsync` + `msmtp` + `tam-ring access` are already decided; new tools must show a distinct job, not duplicate them.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://gitlab.com/bogofilter/bogofilter.git>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: bogofilter).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Search-verified repo clone URL and licence via copyright files; not run-tested.
