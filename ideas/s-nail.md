# Ideas from S-nail

## What it is

- **What it is:** A POSIX `mailx(1)` implementation: line-oriented prompt
  or scripting, with POP3, IMAP, SMTP, Maildir, mbox and S/MIME.
- **Developers:** Steffen Daode Nurpmeso.
- **License:** ISC / BSD (mixed).
- **Language:** C.
- **Version:** 14.9.25 (Arch package).
- **Source:** <https://www.sdaoden.eu/code.html#s-mailx>.
- **Arch:** official package (`s-nail`).

## Ideas worth taking

### 1. Drop-in POSIX mailx for scripts/cron — `consider`
- A classic mail command is invaluable for automation; tam-clif need not
  be it, but should not break the ecosystem (e.g. `sendmail`-compatible
  submission in P5).

### 2. S/MIME built in — `reject`
- tam-clif delegates crypto to `gpg`; S/MIME via external tools only if
  needed.

### 3. Disconnected IMAP mode / cache — `consider`
- Offline use of cached IMAP data is a nice property; tam-clif's Maildir
  model gives this for free.

## Things to avoid

- **Aging IMAP code.** Upstream warns that the IMAP support is kept at
  an older level and should be used with care. Do not copy it.
- **In-process TLS/SMTP/IMAP stack.** Off-limits for the core binary.
- **Line-oriented UX as the primary interface.** tam-clif is a TUI.

## Where to look

- `nail(1)` manpage.
- `make.rc` for build options.
- Upstream's documented `gpg` pipe workaround.

## Notes

Starter notes from the project site and docs; not source-reviewed. Verify
before acting.

## Catalogue cross-check (2026-12-19)

- **Catalogue category:** terminal-mua; detailed entry in `linux-email-programs-research-2026-12-19.md`.
- **Principal developer:** Steffen Nurpmeso.
- **Language(s):** C. **Licence:** ISC and BSD-2-Clause and BSD-3-Clause and BSD-4-Clause (mixed). **Status:** Active/maintained as of 2026-12-19. **Platform:** Linux/BSD/macOS/Unix.
- **Source:** <https://repo.or.cz/s-mailx.git>
- **Interesting ideas (catalogue):** POSIX mailx/Berkeley Mail descendant; ed-like command syntax, MIME, IMAP/SMTP, macros/accounts, rescue-shell style small MUA.
- **Tamlinux relevance (catalogue):** Tiny always-available mailx for Tamlinux base/rescue; scriptable without TUI.
- **Verification:** Partial: repo URL shortened from repo.or.cz s-mailx blame paths in results; licence mix from package metadata; nothing run-tested. Upgraded 2026-12-19 by cross-checking the existing notes above against the catalogue and research report; an `adopt` here still requires a source check before code lands (see README-ideas).
- **Research summary:** the living POSIX mailx/Berkeley Mail descendant: ed-like commands, macros, small enough to be a base-system rescue mailer.
