# Ideas from fdm
## What it is
- **What it is:** Fetch POP3/IMAP/stdin and deliver by ruleset to pipe/file/Maildir/mbox/SMTP in one small program; poll mode reports counts without fetching.
- **Principal developer:** Nicholas Marriott.
- **Language:** C. **Licence:** ISC.
- **Status:** Maintained, slow cadence as of 2026-12-19; 2.2 (2023) latest seen. **Platform:** Unix-like; Linux; OpenBSD.
- **Source:** <https://github.com/nicm/fdm>
- **Catalogue category:** `sync-fetch-filter-send` (see `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send).

## Ideas worth taking
### 1. Fetch POP3/IMAP/stdin and deliver by ruleset to pipe/file/Maildir/mbox/SMTP in one small p… — `consider`
- Fetch POP3/IMAP/stdin and deliver by ruleset to pipe/file/Maildir/mbox/SMTP in one small program.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Poll mode reports counts without fetching — `consider`
- poll mode reports counts without fetching.
### 3. Tamlinux relevance — `consider`
- Closest one-binary fetch+filter+deliver model; by tmux author; ISC and C suit a small Tamlinux utility. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 4. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Fetch owner:** **fetchmail**, **getmail6**, **mpop**, **fdm** retrieve and hand off to Maildir/mbox/MDA. Fetch is one-way and destructive-by-default (delete-after-download is a setting, not a law); it is not sync. fetchmail's forwarding into a local SMTP/LMTP server assumes a local mail system exists — an assumption Tamlinux should make explicitly or not at all.

## Relationship to tam-clif phases
- PH03 (MIME/filters, done) — external `[filters]` pipeline with bounds is the settled shape.
- PH05 (compose/send, in progress; 0.5.4 msmtp/tam-ring next) — `$EDITOR` handoff, secrets off `argv`.
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A second, competing sync/send owner — `reject` unless it replaces a settled choice.** `mbsync` + `msmtp` + `tam-ring access` are already decided; new tools must show a distinct job, not duplicate them.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/nicm/fdm>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: fdm).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): PARTIAL: language inferred from source/man pages via search, not stated on opened primary page; not run-tested.
