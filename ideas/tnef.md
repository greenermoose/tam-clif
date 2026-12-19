# Ideas from tnef
## What it is
- **What it is:** Unpacks application/ms-tnef (winmail.dat) so Outlook-encapsulated attachments/body are recoverable without Outlook; --body-pref, numbered backups.
- **Principal developer:** Mark Simpson / verdammelt project (partial).
- **Language:** C. **Licence:** GPL-2.0-or-later (GitHub shows GPL-2.0).
- **Status:** Active; 1.5.0 with CVE fixes reported Dec 2026. **Platform:** GNU/Linux; Cygwin; other Unix.
- **Source:** <https://github.com/verdammelt/tnef>
- **Catalogue category:** `maildir-tools-addressbook` (see `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book).

## Ideas worth taking
### 1. Unpacks application/ms-tnef (winmail.dat) so Outlook-encapsulated attachments/body are rec… — `consider`
- Unpacks application/ms-tnef (winmail.dat) so Outlook-encapsulated attachments/body are recoverable without Outlook.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. --body-pref, numbered backups — `consider`
- --body-pref, numbered backups.
### 3. Tamlinux relevance — `consider`
- winmail.dat must be treated as an opaque container to list-then-extract, with path traversal defence; CVE history shows parser risk. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 4. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **ripMIME**, **tnef**, **reformime**, **alterMIME** — attachment handling: list parts with type/size/name first, extract with unique names, no overwrite, path-traversal defence, recursion limits; tnef for winmail.dat containers; reformime as a stdin/stdout MIME transformer seam; alterMIME for the inverse operation — strip the payload, keep the message. These parsers are security-critical; their CVE histories say so.

## Relationship to tam-clif phases
- PH06/PH07 at earliest — no landed phase claims this idea; treat as `consider` until a plan names it.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/verdammelt/tnef>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: tnef).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Primary repo opened; principal name partial.
