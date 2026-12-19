# Ideas from oama (successor to mailctl)
## What it is
- **What it is:** OAuth2 credential manager: authorize/renew/access tokens for IMAP/SMTP clients that cannot; credentials in GNOME keyring or GnuPG-encrypted files; transparent background renewal.
- **Principal developer:** Peter Dobsan (pdobsan).
- **Language:** Haskell. **Licence:** BSD-3-Clause.
- **Status:** Active as of 2026-12-19; successor to mailctl. **Platform:** Linux.
- **Source:** <https://github.com/pdobsan/oama>
- **Catalogue category:** `sync-fetch-filter-send` (see `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send).

## Ideas worth taking
### 1. OAuth2 credential manager: authorize/renew/access tokens for IMAP/SMTP clients that cannot — `consider`
- OAuth2 credential manager: authorize/renew/access tokens for IMAP/SMTP clients that cannot.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Credentials in GNOME keyring or GnuPG-encrypted files — `consider`
- credentials in GNOME keyring or GnuPG-encrypted files.
### 3. Transparent background renewal — `consider`
- transparent background renewal.
### 4. Tamlinux relevance — `consider`
- Auth is its own owner: sync/send tools call a token command instead of each implementing OAuth browser flow. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 5. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Auth owner:** **oama** (successor to mailctl) authorises and renews OAuth2 tokens for clients that can use a token but cannot run a browser flow; sync/send tools call a token command instead of each embedding OAuth. getmail6's `password_command` and goimapnotify's `passwordCMD` show the same seam from the consumer side. Deaths in this slice come from auth/TLS churn, not features — OAuth token ownership is now a first-class component.

## Relationship to tam-clif phases
- PH05 (compose/send, in progress; 0.5.4 msmtp/tam-ring next) — `$EDITOR` handoff, secrets off `argv`.
- PH07 (PGP via external `gpg`, planned) — never embed a crypto stack.
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A second, competing sync/send owner — `reject` unless it replaces a settled choice.** `mbsync` + `msmtp` + `tam-ring access` are already decided; new tools must show a distinct job, not duplicate them.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/pdobsan/oama>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: oama (successor to mailctl)).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): PARTIAL: canonical repo via AUR upstream field; README opened on a fork; not run-tested.
