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
