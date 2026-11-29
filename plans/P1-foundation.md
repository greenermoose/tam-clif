# P1: Foundation and terminal compositor

- **Status:** not started (target version 0.1.0)
- **Versions:** 0.1.0

## Goal

Establish the build system, sanitizer test suite, INI config loading,
flicker-free multi-pane terminal layout engine, and the state and terminal
foundations borrowed from the mail-client survey.

## Versions

- **0.1.0:**
  - `Makefile` with strict C17 flags (`-std=c17 -Wall -Wextra -Werror`)
    and `make test` under ASan/UBSan.
  - Config loader using `tam_ini` and `tam_xdg_path` (`tam-clif.ini`,
    `accounts.ini`, `binds.ini`).
  - Multi-pane screen compositor built on `tam_tty`, `tam_key`, and
    `tam_uni`: top account tab bar, left folder list, main message
    list/viewer pane, and bottom status / `:` ex-command line.
  - State ownership and stable identity types: every mutable value has one
    authoritative owner by lifetime, and list/pane state keys off stable
    Maildir filenames or `Message-ID` values rather than display row
    indexes. (omamail #4)
  - Secret-free configuration: config files and logs contain no secrets;
    `tam-ring` or documented password commands are the only secret
    source, and secrets never appear on `argv`. (omamail #1)
  - Terminal parity foundations: `NO_COLOR`, ASCII-only rendering, and
    synchronized-output detection in `tam_tty`, with clean `TERM=linux`
    fallback. Embedded terminal emulators remain out of scope. (meli #1)
  - Minimal dependency discipline and UI/indexer separation remain
    explicit: no `notmuch`, Xapian, or SQLite hard dependency. (mblaze #5,
    notmuch #3)

## Acceptance

- `make` and `make test` pass cleanly under ASan/UBSan.
- `tam-clif --version` prints `VERSION`; `readelf -d` lists libc only.
- `TERM=linux` smoke test covers the `NO_COLOR`/ASCII fallback path.
- Config and logging contain no secrets; the secret source is documented.

## Dependencies

`libtam` (static) and POSIX libc only. Optional external indexers remain
outside the core binary.

`tam_ini` does not exist yet (libtam 0.19.1 has `tam_xdg_path`, `tam_fs`
and `tam_exec`, but no INI reader). Before the config loader lands, add a
strict INI reader to libtam, based on tam-ring's `src/config.c` rules
(unknown or repeated keys are errors). tam-keys PH03 needs the same
reader for `binds.ini` files.

## Risks

- Layout differences between `TERM=linux` and modern terminals; test both
  8/16-color ASCII fallback and UTF-8 box drawing early.
- State keyed by row index would silently break under background rescans;
  enforce stable keys from the first data structure.
- The survey notes are starter notes; verify adopted ideas against source
  before code lands.

## Open points

- Confirm initial default `tam-clif.ini` schema with Fred before coding.
- Per-account and per-mailbox override semantics. (meli #2, Himalaya #4)
- First-run setup wizard/helper scope. (nmail #1, alpine #2, Himalaya #4,
  Matcha #1)
- OSC-8 hyperlinks and DEC 2026 behavior beyond the ASCII fallback.
  (meli #1)

## Ideas applied

- mblaze #5 (minimal dependency discipline)
- notmuch #3 (indexer/UI separation)
- omamail #1 (security boundaries for untrusted mail bytes and secrets)
- omamail #4 (explicit state ownership and stable identity)
- meli #1 (terminal parity, excluding embedded terminals)
- alot #4 (INI-style config)