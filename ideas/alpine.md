# Ideas from Alpine

## What it is

- **What it is:** A menu-driven, full-screen terminal mail and news
  client descended from Pine; configured through built-in setup screens.
- **Developers:** Eduardo Chappa (continuing University of Washington
  Alpine).
- **License:** Apache 2.0.
- **Language:** C.
- **Version:** 2.26 (stable); newer work in alpha builds.
- **Source:** <https://repo.or.cz/alpine.git>, <https://alpineapp.email>.
- **Arch:** AUR only.

## Ideas worth taking

### 1. Always-visible command list — `adopt`
- Alpine shows available commands at the bottom of every screen. This is
  the single best beginner affordance in this survey and costs little.
  Maps to P6 UI.

### 2. Built-in setup screens — `consider`
- A guided configuration flow is valuable for first run; tam-clif could
  ship an optional `:setup` ex-command or a separate helper.
- Maps to P5/P6.

### 3. Built-in HTML-to-text rendering — `consider`
- Alpine renders HTML inline rather than shelling out. tam-clif delegates
  to `[filters]`, but a minimal built-in fallback for `text/html` would
  improve the `TERM=linux` experience when no filter is installed.

### 4. XOAUTH2 and S/MIME built in — `reject`
- tam-clif delegates auth to `tam-ring` and crypto to `gpg`; embedding
  these violates the constraint.

## Things to avoid

- **No Maildir, notmuch or JMAP support.** Alpine is mbox/IMAP/POP only;
  do not let its storage model leak into tam-clif.
- **Menu-driven interaction model.** Fine for beginners, but tam-clif's
  primary interface is modal keys plus an ex-command bar.
- **Alpha-only newer releases.** Treat Alpine as a stable reference, not a
  moving target.

## Where to look

- `alpineapp.email/alpine/alpine-info/` (full documentation).
- `pith/` — core mail handling.
- `xoauth2.html` for the OAuth flow documentation.

## Notes

Starter notes from the project site and docs; not source-reviewed. Verify
before acting.

## Catalogue cross-check (2026-12-19)

- **Catalogue category:** terminal-mua; detailed entry in `linux-email-programs-research-2026-12-19.md`.
- **Principal developer:** Eduardo Chappa (current; originally University of Washington).
- **Language(s):** C. **Licence:** Apache-2.0. **Status:** Active/maintained as of 2026-12-19 (slow cadence). **Platform:** Linux/BSD/macOS/Windows/Unix.
- **Source:** <https://repo.or.cz/alpine.git>
- **Interesting ideas (catalogue):** Menu-driven novice-friendly screens, built-in help/setup, Pico composer, roles and collections; Unicode rewrite of Pine.
- **Tamlinux relevance (catalogue):** Onboarding lesson: discoverable menus and help for non-expert Tamlinux users on old laptops.
- **Verification:** Partial: status cadence from secondary summaries; repo/licence from repo.or.cz result; nothing run-tested. Upgraded 2026-12-19 by cross-checking the existing notes above against the catalogue and research report; an `adopt` here still requires a source check before code lands (see README-ideas).
- **Research summary:** **Alpine** (and **re-alpine**, the community fork that bridged the University of Washington era to the current one) — discoverable on-screen menus, built-in help and setup, the Pico composer, and roles (identities). This is the novice path Pine invented, kept alive; re-alpine is also a governance lesson in how a semi-free licence eventually forces a fork.
