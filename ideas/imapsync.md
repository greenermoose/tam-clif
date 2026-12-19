# Ideas from imapsync
## What it is
- **What it is:** One-way IMAP-to-IMAP copy/migration without duplicates; incremental reruns; provider presets and OAuth2; single Perl script; paid builds/support fund free source.
- **Principal developer:** Gilles Lamiral.
- **Language:** Perl. **Licence:** NOLIMIT / NLPL (No Limit Public License).
- **Status:** Active as of 2026-12-19; long-lived single-maintainer project. **Platform:** Unix-like; Linux; macOS; Windows.
- **Source:** <https://github.com/imapsync/imapsync>
- **Catalogue category:** `sync-fetch-filter-send` (see `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send).

## Ideas worth taking
### 1. One-way IMAP-to-IMAP copy/migration without duplicates — `consider`
- One-way IMAP-to-IMAP copy/migration without duplicates.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Incremental reruns — `consider`
- incremental reruns.
### 3. Provider presets and OAuth2 — `consider`
- provider presets and OAuth2.
### 4. Single Perl script — `consider`
- single Perl script.
### 5. Paid builds/support fund free source — `consider`
- paid builds/support fund free source.
### 6. Tamlinux relevance — `consider`
- Migration/backup is a distinct job from daily offline sync; do not conflate one-way copy with two-way ownership. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 7. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Backup/migration owner:** **imapsync** (IMAP→IMAP, one-way, no duplicates) and **imap-backup** (keep-all vs mirror) are not daily sync. Keep-all protects against server-side deletion; a mirror faithfully propagates it. Conflating backup with sync is how people lose mail confidently.

## Relationship to tam-clif phases
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A second, competing sync/send owner — `reject` unless it replaces a settled choice.** `mbsync` + `msmtp` + `tam-ring access` are already decided; new tools must show a distinct job, not duplicate them.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/imapsync/imapsync>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: imapsync).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Search-verified primary site/repo references; not run-tested.
