# Ideas from Mutt

## What it is

- **What it is:** The original text-based MUA (1995); the base NeoMutt
  forked from. Small, stable, minimal.
- **Developers:** Michael Elkins and the Mutt developers.
- **License:** GPL-2.0 or later.
- **Language:** C.
- **Version:** 2.4.3 (Arch package).
- **Source:** <http://www.mutt.org>.
- **Arch:** official package (`mutt`).

## Ideas worth taking

### 1. Minimal, stable base — `adopt`
- Mutt's small, predictable core is the right shape for a client that
  must run on bare Linux VTs. tam-clif aims for the same footprint.

### 2. Mutt-compatible `muttrc` reading — `reject`
- NeoMutt already reads muttrc; tam-clif uses its own `tam_ini` files.
  Compatibility is not worth the constraint.

### 3. PGP/MIME via external `gpg` — `adopt`
- Confirms the P7 decision to shell out to `gpg` rather than embed crypto.

## Things to avoid

- **Slow release cadence and abandoned patches.** NeoMutt absorbed the
  momentum; prefer NeoMutt as the reference for any Mutt-era idea.
- **No native notmuch/JMAP.** Use external tools or skip.

## Where to look

- Mutt manual and `muttrc(5)`.
- Mutt's PGP and MIME handling documentation.

## Notes

Starter notes from the project site and docs; not source-reviewed. Verify
before acting.

## Catalogue cross-check (2026-12-19)

- **Catalogue category:** terminal-mua; detailed entry in `linux-email-programs-research-2026-12-19.md`.
- **Principal developer:** Kevin McCarthy (maintainer; originally Michael Elkins).
- **Language(s):** C. **Licence:** GPL-2.0-or-later. **Status:** Active as of 2026-12-19. **Platform:** Unix-like.
- **Source:** <https://gitlab.com/muttmua/mutt>
- **Interesting ideas (catalogue):** Small powerful MIME MUA; keybindings, macros, threading, regex search, external editor/pager composition.
- **Tamlinux relevance (catalogue):** Baseline Unix composition model: delegate editing/viewing, keep core small.
- **Verification:** Verified from project manual/GitLab references in search results; nothing run-tested. Upgraded 2026-12-19 by cross-checking the existing notes above against the catalogue and research report; an `adopt` here still requires a source check before code lands (see README-ideas).
- **Research summary:** the small MIME core that delegates editor and pager, with macros, threading, and regex patterns. The delegation habit (compose in `$EDITOR`, page in `$PAGER`, query addresses externally) is the idea that outlived every feature.
