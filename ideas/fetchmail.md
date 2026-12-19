# Ideas from fetchmail
## What it is
- **What it is:** Retrieves POP3/IMAP/ETRN/ODMR and forwards to local SMTP/LMTP/MDA; daemon polling and IDLE; multidrop; the historical fetch-then-deliver split.
- **Principal developer:** Eric S. Raymond (original); Matthias Andree (maintainer).
- **Language:** C. **Licence:** GPL-2.0-or-later with OpenSSL exception (plus other file licences).
- **Status:** Active as of 2026-12-19; 6.6.x releases in 2026 seen. **Platform:** POSIX; Linux; BSD.
- **Source:** <https://gitlab.com/fetchmail/fetchmail>
- **Catalogue category:** `sync-fetch-filter-send` (see `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send).

## Ideas worth taking
### 1. Retrieves POP3/IMAP/ETRN/ODMR and forwards to local SMTP/LMTP/MDA — `consider`
- Retrieves POP3/IMAP/ETRN/ODMR and forwards to local SMTP/LMTP/MDA.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Daemon polling and IDLE — `consider`
- daemon polling and IDLE.
### 3. Multidrop — `consider`
- multidrop.
### 4. The historical fetch-then-deliver split — `consider`
- the historical fetch-then-deliver split.
### 5. Tamlinux relevance — `consider`
- Fetch-to-local-MTA assumes a local mail system Tamlinux may not ship; security history warns against one big privileged fetcher. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 6. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Fetch owner:** **fetchmail**, **getmail6**, **mpop**, **fdm** retrieve and hand off to Maildir/mbox/MDA. Fetch is one-way and destructive-by-default (delete-after-download is a setting, not a law); it is not sync. fetchmail's forwarding into a local SMTP/LMTP server assumes a local mail system exists — an assumption Tamlinux should make explicitly or not at all.

## Relationship to tam-clif phases
- PH05 (compose/send, in progress; 0.5.4 msmtp/tam-ring next) — `$EDITOR` handoff, secrets off `argv`.
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A second, competing sync/send owner — `reject` unless it replaces a settled choice.** `mbsync` + `msmtp` + `tam-ring access` are already decided; new tools must show a distinct job, not duplicate them.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://gitlab.com/fetchmail/fetchmail>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: fetchmail).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Primary fetchmail.info and security advisory via search; not run-tested.
