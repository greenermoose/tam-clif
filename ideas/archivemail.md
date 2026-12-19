# Ideas from archivemail
## What it is
- **What it is:** Archive-and-compress or delete mail older than a cutoff across mbox/MH/Maildir (and IMAP in old docs); retention as a single auditable command.
- **Principal developer:** Paul Rodger; later Peter Poeml, Nikolaus Schulz, Brandon Knitter.
- **Language:** Python (2.x era). **Licence:** GPL-2.0-or-later.
- **Status:** Unmaintained; 0.9.0 released 2011-07-09; mirror with fixes exists. **Platform:** Linux; Unix.
- **Source:** git://archivemail.git.sourceforge.net/gitroot/archivemail/archivemail
- **Catalogue category:** `maildir-tools-addressbook` (see `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book).

## Ideas worth taking
### 1. Archive-and-compress or delete mail older than a cutoff across mbox/MH/Maildir (and IMAP i… — `consider`
- Archive-and-compress or delete mail older than a cutoff across mbox/MH/Maildir (and IMAP in old docs).
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Retention as a single auditable command — `consider`
- retention as a single auditable command.
### 3. Tamlinux relevance — `consider`
- Retention policy lesson only: dry-run, cutoff, compress, verify before delete; Python 2 code is a warning. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 4. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **grepmail**, **mboxgrep**, **archivemail** — index-free search over mbox/Maildir (including compressed and HTML-as-rendered), a tiny C selector, and retention/compress/delete by age. archivemail is Python-2-era and unmaintained, but the retention lesson stands: dry-run, verify before delete. grepmail's `anonymize_mailbox` for bug reports is a feature worth copying.

## Relationship to tam-clif phases
- PH06 (async, ex-commands, binds.ini, help bar, planned) — main home for UI/command ideas.
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source: git://archivemail.git.sourceforge.net/gitroot/archivemail/archivemail (no public repository recorded in the catalogue; verify before relying on any detail).
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: archivemail).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Project page/mirror opened via search; repo URL from project page; partial.
