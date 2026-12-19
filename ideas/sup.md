# Ideas from Sup

## What it is

- **What it is:** A curses MUA in Ruby built around threads, labels and
  fast full-text search over local mail (Gmail-style archiving/muting).
- **Developers:** William Morgan and the sup-heliotrope community.
- **License:** GPL-2.0 or later.
- **Language:** Ruby.
- **Version:** 1.4.
- **Source:** <https://github.com/sup-heliotrope/sup>.
- **Arch:** not packaged (Ruby gem; Debian/Ubuntu package).

## Ideas worth taking

### 1. Thread-centric, label-centric UX — `consider`
- Gmail-style archiving, muting and labelling of threads is a good
  interaction model. tam-clif's JWZ threading (P4) can support it.
- Maps to P4/P6.

### 2. Fast full-text search over large archives — `consider`
- Xapian-backed search; tam-clif keeps this external (notmuch) or
  implements header/body search directly (P4).
- Maps to P4.

### 3. Automatic recent-contacts tracking — `consider`
- Tracking recent correspondents without a managed address book is a
  low-cost, high-value feature.
- Maps to P5.

## Things to avoid

- **Ruby runtime dependency.** Off-limits for the core binary.
- **No built-in IMAP/SMTP.** Needs isync and msmtp; fine, but tam-clif
  should not depend on Sup's sync-back behaviour.
- **Maintenance mode.** The maintainers focus on keeping the current
  feature set working rather than adding features; a risky base to build
  on.

## Where to look

- `supmua.dev` and the wiki.
- `~/.sup/config.yaml`, `~/.sup/sources.yaml`.
- `lib/sup.rb` and `bin/sup-add`.

## Notes

Starter notes from the project site and docs; not source-reviewed. Verify
before acting.

## Catalogue cross-check (2026-12-19)

- **Catalogue category:** terminal-mua; detailed entry in `linux-email-programs-research-2026-12-19.md`.
- **Principal developer:** William Morgan (originally); Sup developers.
- **Language(s):** Ruby. **Licence:** GPL-2.0-or-later. **Status:** Maintained/mature as of 2026-12-19. **Platform:** Linux/macOS; BSD/WSL from source/gem.
- **Source:** <https://github.com/sup-heliotrope/sup>
- **Interesting ideas (catalogue):** Threads-with-tags, Gmail-like archive/tag/mute, fast full-text search (claim), multiple mbox/Maildir sources, Ruby hooks, contact tracking.
- **Tamlinux relevance (catalogue):** Search-first thread/tag model predating notmuch clients; hooks as extension seam.
- **Verification:** Verified repo/licence/language from GitHub README; performance wording is project claim; nothing run-tested. Upgraded 2026-12-19 by cross-checking the existing notes above against the catalogue and research report; an `adopt` here still requires a source check before code lands (see README-ideas).
- **Research summary:** threads-with-tags, archive/tag/mute, full-text search (claim), Ruby hooks: search-first before the notmuch clients existed.
