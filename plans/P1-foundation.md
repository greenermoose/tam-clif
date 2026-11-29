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
    `accounts.ini`, `binds.ini`), following "Configuration" below. In
    0.1.0 it accepts only the `[ui]` keys.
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

## Configuration (decided 2026-11-29)

Fred accepted these rules:

1. **Built-in defaults.** tam-clif runs with no config file at all. The
   file holds only what the user changes; no long default file is
   installed.
2. **Each phase adds its own section.** A version accepts only the keys
   it actually uses: 0.1.0 has `[ui]` only, and later phases add their
   sections when their code lands.
3. **Strict checking.** An unknown, misspelled or repeated key, or a bad
   value, stops tam-clif with an error naming the file and line, as
   tam-ring does. Error messages name keys, never values.
4. **Three files.** `tam-clif.ini` (settings), `accounts.ini`
   (accounts) and `binds.ini` (keybindings), all under
   `$XDG_CONFIG_HOME/tamlinux/tam-clif/`. tam-keys can then rewrite
   `binds.ini` without touching the others.

Starting layout of `tam-clif.ini`. Each phase's plan confirms its own
section's keys before its code lands:

```ini
[ui]                      # P1
help_bar = yes            # list of commands always shown (Alpine #1)
sidebar_width = 24
date_format = %Y-%m-%d %H:%M
ascii = auto              # auto: plain ASCII on TERM=linux or NO_COLOR

[messages]                # P2, P4
sort = date-newest
threads = yes
threads_collapsed = no
mark_read_on_open = yes

[view]                    # P3
headers = From To Cc Date Subject
wrap = 80

[compose]                 # P5
editor =                  # empty: $EDITOR, then tam-edit
quote_prefix = "> "
signature_file =
templates_dir =           # empty: built-in reply and forward templates

[filters]                 # P3: MIME type = command, part on stdin
text/html = w3m -T text/html -dump
text/x-diff = colordiff
timeout = 5s
```

Never in `tam-clif.ini`: sync timing (the systemd timer owns it) and
secrets (tam-ring holds them).

## Acceptance

- `make` and `make test` pass cleanly under ASan/UBSan.
- `tam-clif --version` prints `VERSION`; `readelf -d` lists libc only.
- `TERM=linux` smoke test covers the `NO_COLOR`/ASCII fallback path.
- Config and logging contain no secrets; the secret source is documented.
- With no config file, tam-clif starts on built-in defaults. An unknown
  key, a repeated key and a bad value each fail with the file and line.

## Dependencies

`libtam` (static) and POSIX libc only. Optional external indexers remain
outside the core binary.

libtam's `tam_ini` is a callback parser (`tam_ini_parse_file`,
`tam_ini_parse_string`). Strictness lives in tam-clif's handler: an
unknown or repeated key is an error, as in tam-ring's `src/config.c`.
tam-ring's B1 (the parse copy is not wiped) does not matter here,
because tam-clif's config holds no secrets.

## Risks

- Layout differences between `TERM=linux` and modern terminals; test both
  8/16-color ASCII fallback and UTF-8 box drawing early.
- State keyed by row index would silently break under background rescans;
  enforce stable keys from the first data structure.
- The survey notes are starter notes; verify adopted ideas against source
  before code lands.

## Open points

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