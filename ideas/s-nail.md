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
