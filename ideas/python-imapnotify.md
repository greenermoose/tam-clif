# Ideas from python-imapnotify
## What it is
- **What it is:** Original IDLE script-executor whose config format goimapnotify mostly kept; small single-purpose watcher.
- **Principal developer:** Skurikhin Alexander (a-sk).
- **Language:** Python. **Licence:** Licence not verified.
- **Status:** Inactive as of 2026-12-19; AUR deletion 2020 cited inactivity. **Platform:** Linux; Unix-like.
- **Source:** <https://github.com/a-sk/python-imapnotify>
- **Catalogue category:** `sync-fetch-filter-send` (see `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send).

## Ideas worth taking
### 1. Original IDLE script-executor whose config format goimapnotify mostly kept — `consider`
- Original IDLE script-executor whose config format goimapnotify mostly kept.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Small single-purpose watcher — `consider`
- small single-purpose watcher.
### 3. Tamlinux relevance — `consider`
- Config-format compatibility across rewrites (Python to Go) is the lesson; do not adopt inactive watcher. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 4. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Notify owner:** **goimapnotify** (and its inactive predecessor **python-imapnotify**) holds the IMAP IDLE connection and runs a script on change, making sync event-driven instead of polled.

## Relationship to tam-clif phases
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A second, competing sync/send owner — `reject` unless it replaces a settled choice.** `mbsync` + `msmtp` + `tam-ring access` are already decided; new tools must show a distinct job, not duplicate them.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/a-sk/python-imapnotify>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: python-imapnotify).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): PARTIAL: licence not verified in sources found; repo URL verbatim from Guix/goimapnotify references; not run-tested.
