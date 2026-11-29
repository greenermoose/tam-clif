# Ideas from alot

## What it is

- **What it is:** A full-screen terminal front end for notmuch, offered as
  an alternative to the notmuch Emacs mode.
- **Developers:** Patrick Totzke (pazz) and contributors.
- **License:** GPL-3.0 or later.
- **Language:** Python.
- **Version:** 0.12 (Arch package).
- **Source:** <https://github.com/pazz/alot>.
- **Arch:** official package (`alot`).

## Ideas worth taking

### 1. Tag-based searches instead of folders — `consider`
- alot's whole UI is built on notmuch queries. tam-clif can borrow the
  *interaction* (search-first, named queries) without the dependency.
- Maps to P4.

### 2. Full PGP/MIME signing and encryption — `adopt`
- alot does PGP/MIME well via external tooling. Confirms the P7 plan.
- Maps to P7.

### 3. Python hooks for custom behaviour — `consider`
- Hooks are valuable; tam-clif should expose them as external commands or
  a small documented hook table rather than a Python runtime.
- Maps to P6.

### 4. INI-style config plus optional hooks — `adopt`
- tam-clif's `binds.ini`/`tam-clif.ini` already follows this shape.
- Maps to P1/P6.

## Things to avoid

- **Python runtime dependency.** Off-limits for the core binary.
- **No direct IMAP/SMTP.** alot needs mbsync and msmtp; that is fine for
  a notmuch frontend but tam-clif must also work as a plain Maildir MUA.
- **No S/MIME.** tam-clif plans S/MIME via external tools if at all.

## Where to look

- `alot.readthedocs.io` (configuration, accounts).
- `~/.config/alot/config` examples.
- Hooks documentation.

## Notes

Starter notes from the project site and docs; not source-reviewed. Verify
before acting.
