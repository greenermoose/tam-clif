# Ideas from Proton Mail Bridge
## What it is
- **What it is:** Local IMAP/SMTP bridge decrypting a proprietary encrypted mailbox for any standard client; signed self-updating launcher; OS keychain or pass for credentials; GUI plus background daemon.
- **Principal developer:** Proton AG.
- **Language:** Go. **Licence:** GPL-3.0 (repo LICENSE; COPYING_NOTES for details).
- **Status:** Active (repo crawled 2026-12-19). **Platform:** Linux, macOS, Windows (paid Proton plans).
- **Source:** <https://github.com/ProtonMail/proton-bridge>
- **Catalogue category:** `gui-boundary` (see `linux-email-programs-research-2026-12-19.md`, § GUI boundary).

## Ideas worth taking
### 1. Local IMAP/SMTP bridge decrypting a proprietary encrypted mailbox for any standard client — `reject`
- Local IMAP/SMTP bridge decrypting a proprietary encrypted mailbox for any standard client.
- Verdict reason: as a core dependency or model for the TUI; the distinct idea is `consider` only as a lesson.
### 2. Signed self-updating launcher — `consider`
- signed self-updating launcher.
### 3. OS keychain or pass for credentials — `consider`
- OS keychain or pass for credentials.
### 4. GUI plus background daemon — `consider`
- GUI plus background daemon.
### 5. Tamlinux relevance — `consider`
- Boundary/proprietary-service note: source is public GPL, but it only works with a paid Proton account; the reusable idea is a localhost protocol bridge in front of a terminal client, not the service lock-in. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 6. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Proton Mail Bridge** — verified 2026-12-19: the repo is public and GPL-3.0; the lock-in is the paid Proton account, not closed code. The reusable idea is the localhost IMAP/SMTP bridge in front of an ordinary client.

## Relationship to tam-clif phases
- PH05 (compose/send, in progress; 0.5.4 msmtp/tam-ring next) — `$EDITOR` handoff, secrets off `argv`.
- PH07 (PGP via external `gpg`, planned) — never embed a crypto stack.
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.
- No phase — GUI boundary row; lesson only, out of scope for the TUI core (ROADMAP.md: out of scope).

## Things to avoid
- **GUI/desktop coupling for the core client — `reject`.** A graphical client, widget, or web view does not fit a pure-C17 `TERM=linux` TUI; take only the named lesson, if any.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/ProtonMail/proton-bridge>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: Proton Mail Bridge).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § GUI boundary.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Primary repo opened 2026-12-19, correcting any assumption it is closed source; paid-plan requirement from secondary source (partial); nothing run-tested.
