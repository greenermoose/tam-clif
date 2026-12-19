# Ideas from notmuch-sync
## What it is
- **What it is:** mbsync-compatible sync of notmuch DBs/files across machines over ssh/custom command; uses notmuch revision (lastmod) + DB UUID sync state; syncs filenames and mbsync state.
- **Principal developer:** Lars Kotthoff.
- **Language:** Python. **Licence:** BSD-3-Clause.
- **Status:** New/alpha (introduced 2025). **Platform:** Linux/Unix-like.
- **Source:** <https://github.com/larskotthoff/notmuch-sync>
- **Catalogue category:** `search-index-tag` (see `linux-email-programs-research-2026-12-19.md`, § Search / index / tag).

## Ideas worth taking
### 1. Mbsync-compatible sync of notmuch DBs/files across machines over ssh/custom command — `consider`
- mbsync-compatible sync of notmuch DBs/files across machines over ssh/custom command.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Uses notmuch revision (lastmod) + DB UUID sync state — `consider`
- uses notmuch revision (lastmod) + DB UUID sync state.
### 3. Syncs filenames and mbsync state — `consider`
- syncs filenames and mbsync state.
### 4. Tamlinux relevance — `consider`
- Modern alternative to muchsync that coexists with mbsync; revision-based incremental sync. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 5. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **muchsync**, **notmuch-sync**, **nmbug / notmuch git** — three more answers to "tags must sync or they die": pairwise version vectors (and muchsync never deletes mail files), mbsync-compatible revision sync, and tags stored in git keyed by Message-ID, with guards against mass tag changes.

## Relationship to tam-clif phases
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A hard index dependency (Xapian/notmuch/SQLite) in the core binary — `reject`.** External or optional only; mail files remain the truth and the index a rebuildable cache.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/larskotthoff/notmuch-sync>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: notmuch-sync).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Search / index / tag.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial: maturity/performance unverified; developer from PyPI profile; not run-tested.
