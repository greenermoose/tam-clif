# Ideas from Matcha

## What it is

- **What it is:** A modern, mouse-capable full-screen terminal MUA
  (Bubble Tea) with IMAP, JMAP, POP3, Maildir, PGP/S/MIME, threads,
  inline images and Lua plugins.
- **Developers:** Floatpane.
- **License:** MIT.
- **Language:** Go.
- **Version:** v1.0.1.
- **Source:** <https://github.com/floatpane/matcha>.
- **Arch:** not packaged (Snap/Flatpak/brew/winget).

## Ideas worth taking

### 1. Provider presets (Gmail, iCloud, Outlook) — `consider`
- Presets reduce first-run friction; tam-clif could ship example
  `accounts.ini` snippets instead.
- Maps to P5/P6.

### 2. `pass_cmd` for secrets — `adopt`
- Same pattern as Himalaya/nmail; confirms tam-clif's decision.
- Maps to P5.

### 3. Calendar invites (`.ics` RSVP) — `reject`
- Out of scope; calendar belongs in separate tools.

## Things to avoid

- **Go runtime dependency.** Off-limits for the core binary.
- **Inline image rendering.** Terminal image protocols are incompatible
  with `TERM=linux`; tam-clif stays text-only.
- **JSON config.** Less readable to hand-edit than INI; tam-clif uses
  `tam_ini`.
- **Daemon for new-mail notifications.** Unnecessary coupling; use a
  simple new-mail hook or external watcher.

## Where to look

- `docs/docs/Configuration.md`, `docs/docs/Features/PassCmd.md`.
- `config/config.go`, `fetcher/fetcher.go`, `sender/sender.go`.

## Notes

Starter notes from the project site and docs; not source-reviewed. Verify
before acting.

## Catalogue cross-check (2026-12-19)

- **Catalogue category:** terminal-mua; detailed entry in `linux-email-programs-research-2026-12-19.md`.
- **Principal developer:** Floatpane (principal person uncertain).
- **Language(s):** Go. **Licence:** MIT. **Status:** Active as of 2026-12-19. **Platform:** Linux/macOS/Windows; BSD from source.
- **Source:** <https://github.com/floatpane/matcha>
- **Interesting ideas (catalogue):** Bubble Tea rich-content TUI, IMAP/JMAP/POP3/Maildir, plugin marketplace and daemon/menu-bar helper (secondary claims).
- **Tamlinux relevance (catalogue):** Plugin marketplace/daemon split in terminal mail; visual polish vs footprint trade-off.
- **Verification:** Partial: principal person uncertain; plugin/daemon details secondary claims; nothing run-tested. Upgraded 2026-12-19 by cross-checking the existing notes above against the catalogue and research report; an `adopt` here still requires a source check before code lands (see README-ideas).
