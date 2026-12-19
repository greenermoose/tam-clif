# Ideas from syncmaildir (smd)
## What it is
- **What it is:** Sync two Maildirs over SSH with no IMAP server; C mechanism (mddiff delta) plus Lua/shell policy; xdelta transfer.
- **Principal developer:** Enrico Tassi.
- **Language:** C; Lua; shell. **Licence:** GPL-3.0-or-later (SourceForge listing said GPLv2).
- **Status:** Archived/inactive as of 2026-12-19; upstream not developed since 2020 per AUR deletion note; 1.3.0 (2018). **Platform:** Linux; Unix-like.
- **Source:** <https://github.com/gares/syncmaildir/>
- **Catalogue category:** `sync-fetch-filter-send` (see `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send).

## Ideas worth taking
### 1. Sync two Maildirs over SSH with no IMAP server — `consider`
- Sync two Maildirs over SSH with no IMAP server.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. C mechanism (mddiff delta) plus Lua/shell policy — `consider`
- C mechanism (mddiff delta) plus Lua/shell policy.
### 3. Xdelta transfer — `consider`
- xdelta transfer.
### 4. Tamlinux relevance — `consider`
- Mechanism/policy split in C+Lua is very Tamlinux-shaped; Maildir rename-as-state makes naive file sync wrong. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 5. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **syncmaildir (smd)** — archived, but its shape is Tamlinux-like: C mechanism computing a Maildir delta (`mddiff`), Lua/shell policy on top. It exists because Maildir state is filenames: flags live in renames, so naive file sync misreads state changes as delete+create.

## Relationship to tam-clif phases
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A second, competing sync/send owner — `reject` unless it replaces a settled choice.** `mbsync` + `msmtp` + `tam-ring access` are already decided; new tools must show a distinct job, not duplicate them.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/gares/syncmaildir/>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: syncmaildir (smd)).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): PARTIAL: licence discrepancy between README (GPLv3) and SourceForge listing (GPLv2); not run-tested.
