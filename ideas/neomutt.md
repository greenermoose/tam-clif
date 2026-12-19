# Ideas from NeoMutt

## What it is

- **What it is:** A keyboard-driven, full-screen terminal MUA; a maintained
  fork of Mutt that bundles and documents long-standing patches.
- **Developers:** Richard Russon (flatcap) and contributors.
- **License:** GPL-2.0 or later.
- **Language:** C.
- **Version:** 2026-06-16 release (package `1:20260616-1` on Arch).
- **Source:** <https://github.com/neomutt/neomutt>, <https://neomutt.org>.
- **Arch:** official package (`neomutt`).

## Ideas worth taking

### 1. Sidebar + virtual mailboxes — `adopt`
- Folder sidebar with search-by-name and notmuch-backed virtual mailboxes.
  Maps to P6 multi-account tabs and P4 search.

### 2. Notmuch integration — `adopt`
- Tag-based virtual mailboxes and full-text search over a local Maildir.
  Reinforces the tag-and-search model in `notmuch.md`.
- Maps to P4/P7.

### 3. Lua scripting hooks — `consider`
- Embedded Lua for user automation (new-mail hooks, global hooks). tam-clif
  would implement this as external commands or a tiny hook table, not a
  Lua runtime; but the *idea* of named, documented hooks is worth copying.
- Maps to P6.

### 4. Context-aware keybindings and macros — `adopt`
- Per-context bindings with macros; pairs with aerc's `[default]`/
  `[messages]`/`[view]`/`[compose]` contexts.
- Maps to P6.

### 5. NNTP / Usenet — `reject`
- Out of scope for a mail client; adds protocol surface for little gain.

### 6. Compressed folders, header cache (LMDB/Kyoto) — `reject`
- tam-clif reads Maildir directly; a header cache is a performance
  optimization to revisit only if benchmarks demand it (P7).

## Things to avoid

- **Synchronous IMAP that can stall the UI.** NeoMutt's IMAP runs on the
  main thread; tam-clif must keep everything off the UI loop.
- **Hundreds of options in one text file with no setup wizard.** Adopt
  sane defaults and a documented minimal config instead.
- **External token scripts for OAuth2.** Acceptable as a stopgap, but
  tam-clif should prefer `tam-ring`/password commands.
- **`ncurses`/`terminfo` dependency.** Replaced by `tam_tty`/`tam_key`/
  `tam_uni`.

## Where to look

- `neomutt.org/feature` — feature list and stability status.
- `muttrc` documentation and sample configs.
- Sidebar, notmuch and hooks source under `src/`.

## Notes

Starter notes from the project site and docs; not source-reviewed. Verify
before acting.

## Catalogue cross-check (2026-12-19)

- **Catalogue category:** terminal-mua; detailed entry in `linux-email-programs-research-2026-12-19.md`.
- **Principal developer:** Richard Russon (lead; originally Michael Elkins).
- **Language(s):** C. **Licence:** GPL-2.0-or-later. **Status:** Active as of 2026-12-19. **Platform:** Linux/BSD/macOS/Unix.
- **Source:** <https://github.com/neomutt/neomutt>
- **Interesting ideas (catalogue):** Patch-collection fork turned project-of-projects; sidebar, notmuch/NNTP/Lua hooks, deep muttrc configurability, visible mailbox state.
- **Tamlinux relevance (catalogue):** Benchmark power-user MUA for Tamlinux; Lua and notmuch seams worth studying, config complexity is the caution.
- **Verification:** Verified repo/licence/language from GitHub search result; nothing run-tested. Upgraded 2026-12-19 by cross-checking the existing notes above against the catalogue and research report; an `adopt` here still requires a source check before code lands (see README-ideas).
- **Research summary:** the patch-collection fork that became the project: sidebar, notmuch integration, NNTP, Lua scripting, visible state everywhere. Its deep configuration is both the power and the burden; a new user faces a config file before they face their mail.
