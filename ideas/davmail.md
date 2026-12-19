# Ideas from DavMail
## What it is
- **What it is:** Gateway translating Exchange/Office 365 to POP/IMAP/SMTP/CalDAV/CardDAV/LDAP so standard clients work; local daemon as protocol adapter.
- **Principal developer:** Mickaël Guessant.
- **Language:** Java. **Licence:** GPL-2.0-or-later.
- **Status:** Active as of 2026-12-19; 7.2.0 Dec 2026 seen. **Platform:** Linux; macOS; Windows (Java).
- **Source:** <https://github.com/mguessan/davmail>
- **Catalogue category:** `sync-fetch-filter-send` (see `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send).

## Ideas worth taking
### 1. Gateway translating Exchange/Office 365 to POP/IMAP/SMTP/CalDAV/CardDAV/LDAP so standard c… — `consider`
- Gateway translating Exchange/Office 365 to POP/IMAP/SMTP/CalDAV/CardDAV/LDAP so standard clients work.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Local daemon as protocol adapter — `consider`
- local daemon as protocol adapter.
### 3. Tamlinux relevance — `consider`
- Adapter pattern for hostile providers instead of baking Exchange into the MUA; Java footprint is the cost on old hardware. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 4. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Adapter owner:** **DavMail** translates Exchange/Office 365 into local POP/IMAP/SMTP/CalDAV/CardDAV/LDAP so the MUA never learns Exchange. The pattern transfers even if a Java daemon does not fit old hardware.

## Relationship to tam-clif phases
- PH05 (compose/send, in progress; 0.5.4 msmtp/tam-ring next) — `$EDITOR` handoff, secrets off `argv`.
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A second, competing sync/send owner — `reject` unless it replaces a settled choice.** `mbsync` + `msmtp` + `tam-ring access` are already decided; new tools must show a distinct job, not duplicate them.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/mguessan/davmail>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: DavMail).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Primary GitHub repo opened; not run-tested.
