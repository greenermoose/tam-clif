# Ideas from meli

## What it is

- **What it is:** A configurable, extensible terminal MUA with sane
  defaults, built for both casual and power users.
- **Developers:** Manos Pitsidianakis and contributors.
- **License:** EUPL-1.2 or GPL-3.0-or-later.
- **Language:** Rust (95%+ of the codebase).
- **Version:** 0.9.0 (2026-11-01).
- **Source:** <https://git.meli-email.org/meli/meli>
  (mirrors: codeberg, github, gitlab).
- **Arch:** official package (`meli`).

## Ideas worth taking

### 1. Terminal parity features — `adopt`
- `NO_COLOR` support, ascii-only rendering, synchronized output
  (DEC mode 2026), OSC-8 hyperlinks, embedded terminal. These map
  directly onto tam-clif's `TERM=linux` + modern terminal parity goal.
- Maps to P1/P6.

### 2. TOML config with per-account/per-mailbox overrides — `consider`
- A single config file with overrides is ergonomic; tam-clif's `tam_ini`
  already supports sections, so the idea is mostly about override
  semantics. Maps to P1/P6.

### 3. Contact sources (vCard, mutt aliases, notmuch-address) — `consider`
- Multiple read-only contact sources without a built-in address book
  editor. Maps to P5.

### 4. Git patch email workflows — `adopt`
- First-class patch send/review. Maps to P7.

### 5. Optional sqlite index for fast local full-text search — `reject`
- An index is useful, but it must not become a hard dependency of the
  core binary. If ever added, it stays an optional external tool.

## Things to avoid

- **Rust runtime and in-process IMAP/JMAP/SMTP/NNTP.** Violates the
  `libc` + `libtam`-only constraint and duplicates mbsync/msmtp.
- **Embedded xterm-compatible terminal emulator** inside compose tabs.
  Suspend raw mode and run `$EDITOR` instead.
- **mbox read-only support.** Fine as a future P7 feature, but do not
  let it drive the storage model; Maildir is primary.

## Where to look

- `meli-email.org` features and documentation.
- `meli.conf(5)` (v0.8.13 manpage in the repo).
- `BUILD.md` for compile-time feature flags.

## Notes

Starter notes from the project site and README; not source-reviewed.
Verify before acting.

## Catalogue cross-check (2026-12-19)

- **Catalogue category:** terminal-mua; detailed entry in `linux-email-programs-research-2026-12-19.md`.
- **Principal developer:** Manos Pitsidianakis.
- **Language(s):** Rust. **Licence:** GPL-3.0-or-later. **Status:** Active as of 2026-12-19. **Platform:** BSD/Linux/macOS.
- **Source:** <https://git.meli-email.org/meli/meli>
- **Interesting ideas (catalogue):** One TUI over Maildir/mbox/notmuch/IMAP/JMAP/NNTP; TOML config/themes, compile-time Cargo features, melib library split.
- **Tamlinux relevance (catalogue):** Backend abstraction and feature-gating for old hardware; NNTP+mail unified view.
- **Verification:** Partial: crate metadata also lists EUPL-1.2 OR GPL-3.0-or-later, man pages say GPL-3-or-greater; nothing run-tested. Upgraded 2026-12-19 by cross-checking the existing notes above against the catalogue and research report; an `adopt` here still requires a source check before code lands (see README-ideas).
- **Research summary:** one Rust TUI over Maildir/mbox/notmuch/IMAP/JMAP/NNTP, TOML themes, Cargo feature-gating so backends can be compiled out, and a melib library split under the UI. Feature-gating is an old-hardware footprint idea; the size claims are claims, to be measured.
