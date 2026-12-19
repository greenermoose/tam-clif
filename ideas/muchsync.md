# Ideas from muchsync
## What it is
- **What it is:** Pairwise replica sync of mail + notmuch tags over ssh; version vectors, heavily pipelined for high latency (claim); separately syncs message-to-directory links and message-id-to-tag map; never deletes mail files (safety).
- **Principal developer:** David Mazières.
- **Language:** C++. **Licence:** GPL-2.0-or-later.
- **Status:** Mature, slow-moving. **Platform:** Linux/Unix-like.
- **Source:** <http://www.muchsync.org/muchsync.git>
- **Catalogue category:** `search-index-tag` (see `linux-email-programs-research-2026-12-19.md`, § Search / index / tag).

## Ideas worth taking
### 1. Pairwise replica sync of mail + notmuch tags over ssh — `consider`
- Pairwise replica sync of mail + notmuch tags over ssh.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Version vectors, heavily pipelined for high latency (claim) — `consider`
- version vectors, heavily pipelined for high latency (claim).
### 3. Separately syncs message-to-directory links and message-id-to-tag map — `consider`
- separately syncs message-to-directory links and message-id-to-tag map.
### 4. Never deletes mail files (safety) — `consider`
- never deletes mail files (safety).
### 5. Tamlinux relevance — `consider`
- Tag sync across Fred's machines without cloud; version-vector minimal exchange; no-delete safety stance. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 6. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **muchsync**, **notmuch-sync**, **nmbug / notmuch git** — three more answers to "tags must sync or they die": pairwise version vectors (and muchsync never deletes mail files), mbsync-compatible revision sync, and tags stored in git keyed by Message-ID, with guards against mass tag changes.

## Relationship to tam-clif phases
- PH04 (threading/search, done) — reconcile any new idea against what landed; do not re-propose it.
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A hard index dependency (Xapian/notmuch/SQLite) in the core binary — `reject`.** External or optional only; mail files remain the truth and the index a rebuildable cache.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <http://www.muchsync.org/muchsync.git>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: muchsync).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Search / index / tag.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Verified from project site opened 2026-12-19; licence from distro metadata; not run-tested.
