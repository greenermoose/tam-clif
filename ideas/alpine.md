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
