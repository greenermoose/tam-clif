# Ideas from imap-backup
## What it is
- **What it is:** Backup/restore/migrate IMAP accounts; keep-all vs mirror modes; copy tracking to avoid duplicates; menu setup; container image.
- **Principal developer:** Joe Yates.
- **Language:** Ruby. **Licence:** MIT.
- **Status:** Active as of 2026-12-19; 16.6.0 / 17.0.0.rc0 seen. **Platform:** Linux; macOS; container.
- **Source:** <https://github.com/joeyates/imap-backup>
- **Catalogue category:** `sync-fetch-filter-send` (see `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send).

## Ideas worth taking
### 1. Backup/restore/migrate IMAP accounts — `consider`
- Backup/restore/migrate IMAP accounts.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Keep-all vs mirror modes — `consider`
- keep-all vs mirror modes.
### 3. Copy tracking to avoid duplicates — `consider`
- copy tracking to avoid duplicates.
### 4. Menu setup — `consider`
- menu setup.
### 5. Container image — `consider`
- container image.
### 6. Tamlinux relevance — `consider`
- Backup semantics differ from sync: keep-all protects against server deletion, mirror does not; make the mode explicit in UI. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 7. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Backup/migration owner:** **imapsync** (IMAP→IMAP, one-way, no duplicates) and **imap-backup** (keep-all vs mirror) are not daily sync. Keep-all protects against server-side deletion; a mirror faithfully propagates it. Conflating backup with sync is how people lose mail confidently.

## Relationship to tam-clif phases
- PH06 (async, ex-commands, binds.ini, help bar, planned) — main home for UI/command ideas.
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A second, competing sync/send owner — `reject` unless it replaces a settled choice.** `mbsync` + `msmtp` + `tam-ring access` are already decided; new tools must show a distinct job, not duplicate them.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/joeyates/imap-backup>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: imap-backup).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Primary GitHub repo opened; not run-tested.
