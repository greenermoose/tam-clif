# Ideas from mujmap
## What it is
- **What it is:** JMAP <-> notmuch bridge: downloads messages, syncs tags with mailboxes/keywords both ways; lieer-like model for Fastmail/JMAP; paranoia around permanent changes (claim).
- **Principal developer:** Eliza (elizagamedev).
- **Language:** Rust. **Licence:** GPL-3.0.
- **Status:** Early state; upstream/fork status unclear, forks exist. **Platform:** Linux/Unix-like.
- **Source:** <https://github.com/elizagamedev/mujmap>
- **Catalogue category:** `search-index-tag` (see `linux-email-programs-research-2026-12-19.md`, § Search / index / tag).

## Ideas worth taking
### 1. JMAP <-> notmuch bridge: downloads messages, syncs tags with mailboxes/keywords both ways — `consider`
- JMAP <-> notmuch bridge: downloads messages, syncs tags with mailboxes/keywords both ways.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Lieer-like model for Fastmail/JMAP — `consider`
- lieer-like model for Fastmail/JMAP.
### 3. Paranoia around permanent changes (claim) — `consider`
- paranoia around permanent changes (claim).
### 4. Tamlinux relevance — `consider`
- JMAP is cleaner than IMAP for tag/keyword sync; Rust single binary option. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 5. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **lieer (formerly gmailieer)** and **mujmap** — tag synchronisation with Gmail labels and JMAP keywords respectively. Provider labels are tags with foreign vocabularies; mapping tables and ignore lists are part of the design. lieer also shows the deployment cost when a provider requires your own OAuth client, and it cannot delete remote messages — a safety property worth copying deliberately.

## Relationship to tam-clif phases
- PH04 (threading/search, done) — reconcile any new idea against what landed; do not re-propose it.
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A hard index dependency (Xapian/notmuch/SQLite) in the core binary — `reject`.** External or optional only; mail files remain the truth and the index a rebuildable cache.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/elizagamedev/mujmap>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: mujmap).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Search / index / tag.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial: current canonical repo/fork and status not settled; licence from crate metadata; not run-tested.
