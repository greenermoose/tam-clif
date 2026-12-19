# Ideas from afew
## What it is
- **What it is:** Initial tagging on new mail: rules from headers/maildir folders; spam and killed-thread handling; tag propagation to whole thread; list-id tagging; mail mover by notmuch query.
- **Principal developer:** afewmail project.
- **Language:** Python. **Licence:** ISC.
- **Status:** Active (2026 package/release evidence). **Platform:** Linux/Unix-like.
- **Source:** <https://github.com/afewmail/afew>
- **Catalogue category:** `search-index-tag` (see `linux-email-programs-research-2026-12-19.md`, § Search / index / tag).

## Ideas worth taking
### 1. Initial tagging on new mail: rules from headers/maildir folders — `consider`
- Initial tagging on new mail: rules from headers/maildir folders.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Spam and killed-thread handling — `consider`
- spam and killed-thread handling.
### 3. Tag propagation to whole thread — `consider`
- tag propagation to whole thread.
### 4. List-id tagging — `consider`
- list-id tagging.
### 5. Mail mover by notmuch query — `consider`
- mail mover by notmuch query.
### 6. Tamlinux relevance — `consider`
- Declarative auto-tag rules + thread propagation; dry-run mover pattern for safe automation. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 7. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **afew** — auto-tagging rules over notmuch: header/folder rules, list-id tags, killed threads, spam flush, thread propagation, and a mover with dry-run. Rules plus dry-run is the safe shape for automation that moves mail.

## Relationship to tam-clif phases
- PH04 (threading/search, done) — reconcile any new idea against what landed; do not re-propose it.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A hard index dependency (Xapian/notmuch/SQLite) in the core binary — `reject`.** External or optional only; mail files remain the truth and the index a rebuildable cache.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/afewmail/afew>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: afew).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Search / index / tag.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial: principal developer not verified; features from README/manpage snippets; not run-tested.
