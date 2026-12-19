# Ideas from goimapnotify
## What it is
- **What it is:** IMAP IDLE watcher executing scripts on new/deleted/updated mail; mostly compatible with python-imapnotify config; passwordCMD and XOAUTH2 options.
- **Principal developer:** Jorge Javier Araya Navarro (shackra).
- **Language:** Go. **Licence:** GPL-3.0-or-later.
- **Status:** Active as of 2026-12-19; 2.6.0 seen; GitLab is now a backup mirror, canonical repo on Radicle per pkg.go.dev. **Platform:** Linux; macOS; FreeBSD.
- **Source:** <https://gitlab.com/shackra/goimapnotify>
- **Catalogue category:** `sync-fetch-filter-send` (see `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send).

## Ideas worth taking
### 1. IMAP IDLE watcher executing scripts on new/deleted/updated mail — `consider`
- IMAP IDLE watcher executing scripts on new/deleted/updated mail.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Mostly compatible with python-imapnotify config — `consider`
- mostly compatible with python-imapnotify config.
### 3. PasswordCMD and XOAUTH2 options — `consider`
- passwordCMD and XOAUTH2 options.
### 4. Tamlinux relevance — `consider`
- Event-driven sync trigger instead of polling: IDLE watcher runs mbsync/indexer; separate notify owner. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 5. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Notify owner:** **goimapnotify** (and its inactive predecessor **python-imapnotify**) holds the IMAP IDLE connection and runs a script on change, making sync event-driven instead of polled.

## Relationship to tam-clif phases
- PH04 (threading/search, done) — reconcile any new idea against what landed; do not re-propose it.
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A second, competing sync/send owner — `reject` unless it replaces a settled choice.** `mbsync` + `msmtp` + `tam-ring access` are already decided; new tools must show a distinct job, not duplicate them.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://gitlab.com/shackra/goimapnotify>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: goimapnotify).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Search-verified; canonical-repo move noted; not run-tested.
