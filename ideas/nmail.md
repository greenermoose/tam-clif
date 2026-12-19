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

## Catalogue cross-check (2026-12-19)

- **Catalogue category:** terminal-mua; detailed entry in `linux-email-programs-research-2026-12-19.md`.
- **Principal developer:** Kristofer Berggren.
- **Language(s):** C++. **Licence:** MIT. **Status:** Active as of 2026-12-19. **Platform:** Linux/macOS.
- **Source:** <https://github.com/d99kris/nmail>
- **Interesting ideas (catalogue):** Alpine-like screen UI, single IMAP/SMTP account focus, local SQLite cache optionally encrypted, OAuth invitation flow.
- **Tamlinux relevance (catalogue):** Approachable Alpine clone with encrypted cache; single-account simplicity vs multi-account complexity trade-off.
- **Verification:** Verified repo/licence/language/developer from repo and secondary listings; nothing run-tested. Upgraded 2026-12-19 by cross-checking the existing notes above against the catalogue and research report; an `adopt` here still requires a source check before code lands (see README-ideas).
- **Research summary:** Alpine-like UI, single-account focus, SQLite cache that can be encrypted. A reminder that "one account, done simply" is a legitimate product shape.
