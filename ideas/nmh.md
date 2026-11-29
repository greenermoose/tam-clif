# Ideas from nmh

## What it is

- **What it is:** The MH message handling system: separate shell commands
  (`inc`, `scan`, `show`, `comp`, `repl`, `pick`) instead of one mail
  program; one plain file per message in an MH folder.
- **Developers:** The nmh maintainers (based on MH 6.8.3, RAND/UC).
- **License:** BSD-3-Clause.
- **Language:** C.
- **Version:** 1.8.
- **Source:** <https://www.nongnu.org/nmh/>.
- **Arch:** AUR only.

## Ideas worth taking

### 1. One file per message — `adopt`
- Same conclusion as mblaze; reinforces the Maildir-as-plain-records model.
- Maps to P2.

### 2. `pick` for header/text matching — `consider`
- A small, composable filter command is a useful primitive for scripting
  and for tam-clif's `:filter`.
- Maps to P4.

### 3. `mhical` for calendar invites — `reject`
- Out of scope; calendar belongs in separate tools.

### 4. POP3 + SMTP built in with TLS/SASL — `reject`
- tam-clif delegates sync/send to mbsync/msmtp. Embedding these is the
  wrong layer.

## Things to avoid

- **No IMAP.** IMAP mail must be synced to a Maildir first; tam-clif
  already assumes this.
- **No threading, no PGP/S/MIME.** nmh is intentionally minimal.
- **Cyrus SASL dependency** for SMTP auth. tam-clif uses password commands
  / `tam-ring` instead.

## Where to look

- `man/inc.man`, `man/send.man`, `man/mh-profile.man`.
- `sbr/credentials.c` for credential handling (as a cautionary example).

## Notes

Starter notes from the project site and docs; not source-reviewed. Verify
before acting.
