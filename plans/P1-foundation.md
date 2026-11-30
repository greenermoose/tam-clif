# P1: Foundation and terminal compositor

- **Status:** Done. Fred passed the 0.1.5 terminal trial on 2026-11-30
- **Versions:** 0.1.0–0.1.5

## Goal

Establish the build system, sanitizer test suite, INI config loading,
flicker-free multi-pane terminal layout engine, and the state and terminal
foundations borrowed from the mail-client survey.

## Versions

- **0.1.0:**
  - `Makefile` with strict C17 flags (`-std=c17 -Wall -Wextra -Werror`)
    and `make test` under ASan/UBSan.
  - `src/` and `tests/` skeleton, `VERSION` and `tam-clif --version`.
  - Static link against `libtam.a`; `readelf -d` shows libc only.
  - `arch/dependencies.md` and `arch/principles.md` land with the first
    code. Minimal dependency discipline and UI/indexer separation remain
    explicit: no `notmuch`, Xapian, or SQLite hard dependency.
    (mblaze #5, notmuch #3)
- **0.1.1:**
  - Config loader using `tam_ini` and `tam_xdg_path` (`tam-clif.ini`,
    `accounts.ini`, `binds.ini`), following "Configuration" below. In
    0.1.1 it accepts only the `[ui]` keys.
  - Secret-free configuration: config files and logs contain no secrets;
    `tam-ring` or documented password commands are the only secret
    source, and secrets never appear on `argv`. (omamail #1)
- **0.1.2:**
  - `tam_tty` raw-mode init and restore, resize handling, `Ctrl+L`
    clear-screen redraw and `Ctrl+P` suspend/resume.
  - `tam_key` and `tam_uni` input decoding, with `NO_COLOR` and
    `TERM=linux` detection.
  - 0.1.2 draws one placeholder status line, not the four panes. Keys
    are limited to `Ctrl+L`, `Ctrl+P` and `Ctrl+Q` until intent dispatch
    lands. Without a TTY, tam-clif loads config and exits so scripted
    config checks keep working.
- **0.1.3:**
  - Multi-pane screen compositor built on `tam_tty`, `tam_key`, and
    `tam_uni`: top account tab bar, left folder list, main message
    list/view pane, and bottom status / `:` ex-command line, driven by
    placeholder data.
  - Terminal parity foundations: ASCII-only rendering, UTF-8 box
    drawing, colors and synchronized-output detection, with clean
    `TERM=linux` fallback. Embedded terminal emulators remain out of
    scope. (meli #1)
  - Focus cycles through all four panes: account tab bar, folders,
    message list/view, status and `:` prompt. `Tab` / `Shift+Tab`
    move forward / back; `Alt+I` is the `TERM=linux` fallback for
    `Shift+Tab`.
- **0.1.4:**
  - Build and test against libtam 0.20.7.
- **0.1.5:**
  - State ownership and stable identity types: every mutable value has
    one authoritative owner by lifetime, and list/pane state keys off
    stable Maildir filenames or `Message-ID` values rather than display
    row indexes. (omamail #4)
  - Fake-data rescan exercises cursor, marks and focus across a rebuild.

## Configuration (decided 2026-11-29)

Fred accepted these rules:

1. **Built-in defaults.** tam-clif runs with no config file at all. The
   file holds only what the user changes; no long default file is
   installed.
2. **Each phase adds its own section.** A version accepts only the keys
   it actually uses: 0.1.1 has `[ui]` only, and later phases add their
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

- **0.1.0:** `make` and `make test` pass cleanly under ASan/UBSan;
  `tam-clif --version` prints `VERSION`; `readelf -d` lists libc only.
- **0.1.1:** with no config file, tam-clif starts on built-in defaults.
  An unknown key, a repeated key and a bad value each fail with the file
  and line. Config and logging contain no secrets; the secret source is
  documented.
- **0.1.2:** raw mode is restored on normal exit, `Ctrl+P` suspend and
  resize; key and resize tests pass under ASan/UBSan.
- **0.1.3:** `TERM=linux` smoke test covers the `NO_COLOR`/ASCII fallback;
  the same compositor renders with UTF-8 box drawing and color in a
  modern terminal, and focus cycles through all four panes.
- **0.1.4:** `make test` passes against libtam 0.20.7.
- **0.1.5:** fake-data rescans preserve cursor, marks and focus; no
  mutable state is keyed by row index. Fred tries the build before the
  phase is done.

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
