# Ideas from lei
## What it is
- **What it is:** Local email interface: import/search personal mail and public-inboxes in one query; local writable store on public-inbox v2/extindex; query across local + remote read-only inboxes; early-stage warnings historically.
- **Principal developer:** Eric Wong and public-inbox contributors.
- **Language:** Perl. **Licence:** AGPL-3.0-or-later.
- **Status:** Experimental/early in origin docs; shipped with public-inbox. **Platform:** Linux/Unix-like.
- **Source:** <https://80x24.org/public-inbox.git>
- **Catalogue category:** `search-index-tag` (see `linux-email-programs-research-2026-12-19.md`, § Search / index / tag).

## Ideas worth taking
### 1. Local email interface: import/search personal mail and public-inboxes in one query — `consider`
- Local email interface: import/search personal mail and public-inboxes in one query.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Local writable store on public-inbox v2/extindex — `consider`
- local writable store on public-inbox v2/extindex.
### 3. Query across local + remote read-only inboxes — `consider`
- query across local + remote read-only inboxes.
### 4. Early-stage warnings historically — `consider`
- early-stage warnings historically.
### 5. Tamlinux relevance — `consider`
- Unified search over own mail + public archives without subscribing; extindex idea. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 6. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **public-inbox** and **lei** — mailing-list archives as git repositories, Message-ID permalinks, and local search over fetched mail. Message-ID as a durable handle is the transferable idea.

## Relationship to tam-clif phases
- PH04 (threading/search, done) — reconcile any new idea against what landed; do not re-propose it.
- PH06 (async, ex-commands, binds.ini, help bar, planned) — main home for UI/command ideas.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A hard index dependency (Xapian/notmuch/SQLite) in the core binary — `reject`.** External or optional only; mail files remain the truth and the index a rebuildable cache.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://80x24.org/public-inbox.git>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: lei).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Search / index / tag.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial: current maturity as of 2026-12-19 not verified from primary release notes; not run-tested.
