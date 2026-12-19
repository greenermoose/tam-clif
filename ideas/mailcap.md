# Ideas from mime-support / mailcap (run-mailcap)
## What it is
- **What it is:** mailcap/mime.types registry mapping MIME types to view/edit/compose/print commands; run-mailcap aliases see/edit/compose/print; user ~/.mailcap overrides system; update-mime generates entries.
- **Principal developer:** Brian White (run-mailcap); Debian mime-support maintainers (partial).
- **Language:** Perl; shell. **Licence:** Public domain (run-mailcap manpage); package PD in FreeBSD port.
- **Status:** Maintained as Debian package; split into mailcap/media-types reported (partial). **Platform:** Linux (Debian-origin); Unix ports.
- **Source:** No public repo found
- **Catalogue category:** `maildir-tools-addressbook` (see `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book).

## Ideas worth taking
### 1. Mailcap/mime.types registry mapping MIME types to view/edit/compose/print commands — `consider`
- mailcap/mime.types registry mapping MIME types to view/edit/compose/print commands.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Run-mailcap aliases see/edit/compose/print — `consider`
- run-mailcap aliases see/edit/compose/print.
### 3. User ~/.mailcap overrides system — `consider`
- user ~/.mailcap overrides system.
### 4. Update-mime generates entries — `consider`
- update-mime generates entries.
### 5. Tamlinux relevance — `consider`
- Attachment opening policy belongs in one auditable registry with user override, not scattered in the mail client; shell-command entries are an injection surface. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 6. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **mime-support / mailcap (run-mailcap)** — one auditable registry mapping MIME types to view/edit/compose/print commands with user override. Policy is code: every entry is a command template fed attacker-controlled filenames and types, so quote/validate, prefer argv-style handlers, and show the user what will run.

## Relationship to tam-clif phases
- PH03 (MIME/filters, done) — external `[filters]` pipeline with bounds is the settled shape.
- PH05 (compose/send, in progress; 0.5.4 msmtp/tam-ring next) — `$EDITOR` handoff, secrets off `argv`.
- PH06 (async, ex-commands, binds.ini, help bar, planned) — main home for UI/command ideas.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source: No public repo found (no public repository recorded in the catalogue; verify before relying on any detail).
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: mime-support / mailcap (run-mailcap)).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial: Debian sources/manpage via search; no upstream repo verified.
