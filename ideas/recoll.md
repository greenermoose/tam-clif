# Ideas from Recoll
## What it is
- **What it is:** Boundary row (general desktop search, not mail-specific): Xapian full-text over documents and email stores/attachments recursively; field/phrase/proximity queries, stemming; indexer decoupled from GUI/CLI.
- **Principal developer:** Jean-François Dockes.
- **Language:** C++; Python. **Licence:** GPL-2.0-or-later.
- **Status:** Active (2026 releases). **Platform:** Linux; macOS; Windows.
- **Source:** <https://framagit.org/medoc92/recoll>
- **Catalogue category:** `search-index-tag` (see `linux-email-programs-research-2026-12-19.md`, § Search / index / tag).

## Ideas worth taking
### 1. Boundary row (general desktop search, not mail-specific): Xapian full-text over documents … — `consider`
- Boundary row (general desktop search, not mail-specific): Xapian full-text over documents and email stores/attachments recursively.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Field/phrase/proximity queries, stemming — `consider`
- field/phrase/proximity queries, stemming.
### 3. Indexer decoupled from GUI/CLI — `consider`
- indexer decoupled from GUI/CLI.
### 4. Tamlinux relevance — `consider`
- Shows mail as one corpus among files; nested-attachment indexing; relevance ranking vs boolean mail query. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 5. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Recoll** — one labelled boundary row: relevance-ranked general desktop search that indexes mail. Mail wants boolean fielded precision more than ranking.

## Relationship to tam-clif phases
- PH04 (threading/search, done) — reconcile any new idea against what landed; do not re-propose it.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A hard index dependency (Xapian/notmuch/SQLite) in the core binary — `reject`.** External or optional only; mail files remain the truth and the index a rebuildable cache.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://framagit.org/medoc92/recoll>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: Recoll).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Search / index / tag.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial: licence variant from distro/secondary sources; GUI/Qt weight is anti-pattern for Tamlinux core; not run-tested.
