# Ideas from nmail

## What it is

- **What it is:** An ncurses, Alpine-like TUI for a single IMAP/SMTP
  account, with a local SQLite cache and setup wizards.
- **Developers:** Kristofer Berggren (d99kris).
- **License:** MIT (source); GPL-2.0 (binaries).
- **Language:** C++ with vendored third-party libraries.
- **Version:** 5.16.4.
- **Source:** <https://github.com/d99kris/nmail>.
- **Arch:** AUR only.

## Ideas worth taking

### 1. Setup wizard — `consider`
- Detects the provider from the email address and prompts for the rest.
  A good model for an optional first-run helper.
- Maps to P5/P6.

### 2. External command argument quoting — `adopt`
- The `%1` placeholder, single-quoted and escaped by nmail, is a small,
  safe convention for invoking external filters/viewers. tam-clif should
  copy this exactly.
- Maps to P3.

### 3. Cache encryption and password storage warnings — `consider`
- nmail is honest that storing the password is insecure. tam-clif should
  keep secrets in `tam-ring` and document the risk plainly.
- Maps to P5.

### 4. Markdown compose and built-in HTML-to-Markdown view — `consider`
- Composing HTML mail from Markdown and rendering HTML mail as Markdown
  is a nice default. Could be an external filter instead.
- Maps to P3/P5.

## Things to avoid

- **C++ with vendored libetpan, lexbor, sqlite, xapian, md4c.** A large
  dependency stack that violates the `libc` + `libtam`-only constraint.
- **Single account per session.** tam-clif plans multi-account tabs.
- **No threading.** Out of scope for nmail; tam-clif needs it.
- **SQLite cache as the storage model.** tam-clif reads Maildir directly.

## Where to look

- `README.md` (configuration reference).
- `doc/OAUTH2.md`, `doc/TIPS.md`.
- `src/imap.cpp`, `src/smtp.cpp` for the (vendored) protocol code.

## Notes

Starter notes from the README; not source-reviewed. Verify before acting.
