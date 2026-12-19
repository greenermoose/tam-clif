# Ideas from Patchwork
## What it is
- **What it is:** Patch workflow tool: web patch tracking from mailing list; maintainer scans patches marking Accepted/Rejected/Under Review; REST API; state layered over mail rather than replacing it.
- **Principal developer:** Jeremy Kerr (original); Stephen Finucane (developer).
- **Language:** Python (Django). **Licence:** GPL-2.0-or-later.
- **Status:** Active/maintained. **Platform:** Web server (Linux).
- **Source:** <https://github.com/getpatchwork/patchwork>
- **Catalogue category:** `search-index-tag` (see `linux-email-programs-research-2026-12-19.md`, § Search / index / tag).

## Ideas worth taking
### 1. Patch workflow tool: web patch tracking from mailing list — `consider`
- Patch workflow tool: web patch tracking from mailing list.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Maintainer scans patches marking Accepted/Rejected/Under Review — `consider`
- maintainer scans patches marking Accepted/Rejected/Under Review.
### 3. REST API — `consider`
- REST API.
### 4. State layered over mail rather than replacing it — `consider`
- state layered over mail rather than replacing it.
### 5. Tamlinux relevance — `consider`
- Patch state machine over email; contrast with tag-based triage (nmbug/b4 trailers). Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 6. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **b4**, **git send-email**, **patatt**, **Patchwork** — the patch workflow is mail workflow with state: fetch a series by one Message-ID, trailers, PGP attestation, review states. Any Tamlinux mail tool that ignores patches ignores how a large part of Linux development actually moves.

## Relationship to tam-clif phases
- PH04 (threading/search, done) — reconcile any new idea against what landed; do not re-propose it.
- PH07 (git-patch workflow, planned) — `:pipe git am` pattern, bounded child output.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A hard index dependency (Xapian/notmuch/SQLite) in the core binary — `reject`.** External or optional only; mail files remain the truth and the index a rebuildable cache.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/getpatchwork/patchwork>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: Patchwork).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Search / index / tag.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial: developer/status from secondary sources; not run-tested.
