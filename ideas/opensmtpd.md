# Ideas from OpenSMTPD (boundary row)
## What it is
- **What it is:** Full SMTP server (boundary, not a client sync/send tool): privilege separation, smtpctl impersonates sendmail/newaliases/makemap, readable smtpd.conf rules.
- **Principal developer:** Gilles Chehade; Eric Faurot; Charles Longeau; OpenBSD contributors.
- **Language:** C. **Licence:** ISC (with BSD components; no GPL).
- **Status:** Active as of 2026-12-19; portable 7.9.0p0 Sep 2026 seen; portable tree may lag OpenBSD. **Platform:** OpenBSD; Linux; BSD; macOS (portable).
- **Source:** <https://github.com/OpenSMTPD/OpenSMTPD.git>
- **Catalogue category:** `sync-fetch-filter-send` (see `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send).

## Ideas worth taking
### 1. Full SMTP server (boundary, not a client sync/send tool): privilege separation, smtpctl im… — `consider`
- Full SMTP server (boundary, not a client sync/send tool): privilege separation, smtpctl impersonates sendmail/newaliases/makemap, readable smtpd.conf rules.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Tamlinux relevance — `consider`
- Only as boundary: if Tamlinux ever needs local submission daemon, steal config readability and privsep, not whole server by default. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 3. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **OpenSMTPD** — boundary row only: a full SMTP server. If Tamlinux ever needs a local submission daemon, the lessons are readable config rules, privilege separation, and `smtpctl` impersonating the historical sendmail commands — not "ship a mail server by default." Cross-cutting: single-maintainer longevity is the norm (imapsync, DavMail, fdm, dma, getmail6's fork), several decades old and still the right tool. Plan for auth/TLS churn, not feature competition.

## Relationship to tam-clif phases
- PH05 (compose/send, in progress; 0.5.4 msmtp/tam-ring next) — `$EDITOR` handoff, secrets off `argv`.
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A second, competing sync/send owner — `reject` unless it replaces a settled choice.** `mbsync` + `msmtp` + `tam-ring access` are already decided; new tools must show a distinct job, not duplicate them.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/OpenSMTPD/OpenSMTPD.git>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: OpenSMTPD (boundary row)).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Search-verified licence/developers; not run-tested.
