# tam-clif roadmap

`tam-clif` is Tamlinux's pure-C17 terminal e-mail client built on
`libtam`, inspired by `aerc` and designed for both modern terminals and
bare Linux virtual consoles (`TERM=linux`).

- **Current version:** `0.6.9` (branch `dev`)
- **Progress:** PH01, PH02, PH03 and PH04 done. PH05 in progress
  (0.5.8 done: download-only `mbsync` setup; 0.5.9 done: a download timer;
  0.6.5 done: Gmail with a token instead of an app password;
  0.6.8 done: a download goes back for mail the server refused;
  0.6.9 done: a download carries on after a cut connection).
  PH06 in progress (0.6.0 done: `Ctrl+U` and filters run in the background;
  0.6.4 done: KB26 shared binding format via `libtam-actions` and `--binds`);
  sending comes after
- **Versioning:** Semantic versioning. Before `1.0.0`, the minor marks a
  phase and the patch a milestone inside it. `1.0.0` is the daily-driver
  release.
- **Idea provenance:** adopted, rejected, and open ideas are tracked in
  `ideas/synthesis.md` and the per-project files in `ideas/`. An `adopt`
  verdict becomes a plan work item; a `consider` verdict stays in a plan's
  Open points; a `reject` verdict is listed below as out of scope. The
  notes are starter notes, so an idea is checked against source before it
  becomes code.

## Phase summary

| Phase | Versions | Goal | Plan | Status |
| --- | --- | --- | --- | --- |
| **PH01** | 0.1.0–0.1.5 | Build/sanitizer harness, INI config, `tam_tty` multi-pane compositor, state ownership, terminal foundations | [P01-foundation.md](plans/P01-foundation.md) | Done |
| **PH02** | 0.2.0–0.2.5 | Maildir/Maildir++ scanner, RFC 5322 parser, safe raw-source records, message list MVP | [P02-maildir-mvp.md](plans/P02-maildir-mvp.md) | Done |
| **PH03** | 0.3.0–0.3.3 | Recursive MIME parser, embedded pager, safe `[filters]` pipeline, attachments | [P03-mime-and-filters.md](plans/P03-mime-and-filters.md) | Done |
| **PH04** | 0.4.0–0.4.4 | JWZ threading, incremental search/filtering, stable identity, mailbox actions | [P04-threading-and-search.md](plans/P04-threading-and-search.md) | Done |
| **PH05** | 0.5.0–0.5.8, sending later | Compose/reply/forward templates, `$EDITOR` handoff, `msmtp` + `tam-ring` | [P05-compose-and-send.md](plans/P05-compose-and-send.md) | In progress |
| **PH06** | 0.6.0–0.6.6 | Async workers, `:` ex-commands, shared bindings (`libtam-actions`), intent dispatch, terminal parity | [P06-async-and-commands.md](plans/P06-async-and-commands.md) | In progress |
| **PH07** | 0.7.0–0.7.4, 1.0.0 | PGP/MIME via `gpg`, git-patch workflow, read-only `mbox`, fuzzing and hardening | [P07-hardening.md](plans/P07-hardening.md) | Planned |

## Decided

- **Pure C17 and `libtam` only:** static link against `libtam.a`, zero
  external library dependencies beyond POSIX libc.
- **Process-based async and tool delegation:** delegate `mbsync`,
  `msmtp`/`sendmail`, `tam-ring`, `gpg`, and filters to controlled child
  processes so TLS and protocol parsers stay out of the TUI binary.
- **Never block the UI:** indexing, sync, and filters run off the main
  input/redraw loop.
- **Linux VT and modern terminal parity:** direct ANSI/xterm rendering
  via `tam_tty` with graceful `TERM=linux` fallback.
- **Local-first, no in-process network:** read local Maildir/Maildir++
  stores directly and let sync, send, OAuth2, and indexing stay outside
  the core binary.
- **Existing tools move the mail (2026-11-29):** `mbsync` (Arch `isync`)
  downloads and syncs both ways, `msmtp` sends, and `tam-ring access`
  supplies every credential. A systemd user timer runs `mbsync -a`, and
  `Ctrl+U` syncs the current account on demand. No IMAP IDLE daemon.
  Rejected: our own IMAP code, OfflineIMAP, and download-only
  getmail/fetchmail. Design and provider notes:
  [arch/accounts-and-sync.md](arch/accounts-and-sync.md).
- **Configuration (2026-11-29):** built-in defaults, so no file is
  needed; each phase adds only the keys it uses; unknown or repeated keys
  are errors naming file and line; three files (`tam-clif.ini`,
  `accounts.ini`, `binds.ini`). Layout in
  [P01-foundation.md](plans/P01-foundation.md).
- **Untrusted mail bytes are bounded:** strip CR, LF, and NUL from
  outgoing header values, validate filenames and paths before atomic
  writes, keep credentials and OAuth tokens out of `argv`, logs, and
  world-readable config, and enforce deadlines and size bounds on every
  external process.
- **Stable identity, not row index:** cursor, marks, collapse state, and
  thread state key off stable Maildir filenames or `Message-ID` values so
  background rescans do not shift selections.
- **Intent-based actions with context guards:** name actions (`archive`,
  `reply`, `compose`) and route keybindings and `:` ex-commands through
  one dispatch table guarded by the active context.
- **Optional external tools only:** `notmuch`, SQLite, Xapian, and other
  indexers/search tools may be used externally or behind an explicit
  build boundary, but never become hard dependencies of the core binary.
- **Patch versions are milestones (2026-11-29):** before `1.0.0`, the
  minor marks a phase and the patch one testable milestone inside it. A
  code change bumps `VERSION` when the milestone lands.
- **Ideas are starter notes:** every `adopt` is checked against source and
  recorded in `UPSTREAM.md` if code is taken before it lands.

## Phases and milestones

### Phase PH01: Foundation and terminal compositor (0.1.0–0.1.5) — [P01-foundation.md](plans/P01-foundation.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.1.0** | Strict C17 build skeleton: `Makefile`, `src/`, `tests/`, `VERSION`, `--version`, `make test` under ASan/UBSan, static `libtam` link and `readelf` dependency check | Done |
| **0.1.1** | Strict config loader: XDG paths, `tam_ini` schema, built-in defaults, `[ui]` only, unknown/repeated/bad values named with file and line, no secrets in config or logs | Done |
| **0.1.2** | Terminal session and input: `tam_tty` raw-mode init/restore, resize, `Ctrl+L` redraw, `Ctrl+P` suspend/resume, `tam_key`/`tam_uni` decoding, `NO_COLOR` and `TERM=linux` detection | Done |
| **0.1.3** | Four-pane compositor with placeholder data: account tab bar, folder list, message list/view pane, status and `:` prompt line, focus cycling, ASCII/box-drawing and color/synchronized-output rendering | Done |
| **0.1.4** | Build and test against libtam 0.20.7 | Done |
| **0.1.5** | State ownership and stable identity skeleton: one owner per mutable value, account/mailbox/message keys, cursor/marks/focus state, fake-data rescan test proving no row-index state | Done |

### Phase PH02: Maildir engine and message list MVP (0.2.0–0.2.5) — [P02-maildir-mvp.md](plans/P02-maildir-mvp.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.2.0** | `accounts.ini` account roots and Maildir++ discovery: strict account keys, path validation and confinement, `cur/`, `new/` and `tmp/` walking for synthetic stores | Done |
| **0.2.1** | Raw-source message records: bounded reads, raw bytes authoritative, stable Maildir filename and `Message-ID` identity, no derived state treated as canonical | Done |
| **0.2.2** | Message-list cursor keys: `Up`/`Down`, `j`/`k`, `Home`/`End`, `g`/`G`, `PageUp`/`PageDown`, `b`/`Space` move the cursor by stable key, and the pane scrolls to keep it in view | Done |
| **0.2.3** | Bounded RFC 5322 / RFC 2047 header parsing: `From`, `To`, `Cc`, `Date`, `Subject`, `Message-ID`, `In-Reply-To`, `References`, encoded-word decoding and adversarial header fixtures; INBOX labels show date, sender and subject | Done |
| **0.2.4** | Maildir flags and atomic updates: `S`/`R`/`F`/`T`/`D` parsing, Seen and Flagged toggles, collision-safe atomic rename inside the account tree | Done |
| **0.2.5** | Virtualized message list and folder switching: lazy visible-row describe, folder-list navigation, stored viewport, cursor and marks stable across rescan (`[messages]` sort keys and mark-read-on-open deferred) | Done |

### Phase PH03: MIME viewer and filter pipeline (0.3.0–0.3.3) — [P03-mime-and-filters.md](plans/P03-mime-and-filters.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.3.0** | Recursive bounded MIME parser: `multipart/mixed`, `multipart/alternative`, `text/plain`, `text/html`, quoted-printable and base64, depth/size caps, raw source retained | Done |
| **0.3.1** | Embedded pager: `[view]` headers/wrap keys, scrolling, MIME-part cycling, raw-header toggle, next/previous message, plain-text rendering on both VT and modern terminals | Done |
| **0.3.2** | Safe `[filters]` pipeline: MIME type to command, `%1` escaped file placeholder, no shell interpolation, deadline, output cap, visible filtering status and fake-filter tests | Done |
| **0.3.3** | Attachments: part listing with type/filename/size, sanitized names, path confinement and atomic extraction; shell-metacharacter and traversal fixtures rejected | Done |

### Phase PH04: Threading, search, and mailbox actions (0.4.0–0.4.4) — [P04-threading-and-search.md](plans/P04-threading-and-search.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.4.0** | Intent dispatch and context guards: built-in action names for the four contexts and prompt, universal `Ctrl` map, forbidden `Alt+[`/`Alt+]`/VT chords refused; `binds.ini` stays in PH06 | Done |
| **0.4.1** | JWZ-style threading: `Message-ID`, `References`, `In-Reply-To`, subject fallback, cycle and broken-reference handling, collapsible trees and stable collapse state | Done |
| **0.4.2** | Incremental search and `:filter`: `/`, `\`, `n`, `N`, bounded header/body matcher and virtual filtered view; full ex-command bar arrives in `0.6.2` | Done |
| **0.4.3** | Multi-select and undoable Maildir actions: `v`, `Ctrl+A`, read/unread, flag, archive, move and trash through atomic renames and an undo stack | Done |
| **0.4.4** | Sidebar and virtual mailboxes: folder search-by-name, built-in virtual views and stable focus across rescans, with no notmuch/Xapian/SQLite dependency | Done |

### Phase PH05: Composition, templates, and sending (0.5.0–0.5.8, sending later) — [P05-compose-and-send.md](plans/P05-compose-and-send.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.5.0** | Compose buffers and templates: new, reply, reply-all, forward paths, `{{From}}`, `{{Date}}`, `{{Subject}}` and quoted-body substitution, `[compose]` keys | Done |
| **0.5.1** | `$EDITOR` handoff and Drafts persistence: suspend/restore `tam_tty`, `$EDITOR`/`tam-edit`, atomic draft writes, resume; quit-refusal kept while a draft is open | Done |
| **0.5.2** | Attachments and outbound safety: picker and detach, sanitized attachment paths, CR/LF/NUL stripped from header values and validation before submission | Done |
| **0.5.3** | Portability: request POSIX.1-2008 declarations so the build passes on musl | Done |
| **0.5.4** | Linkage check: recognize Void and Alpine musl libc SONAMEs under `LC_ALL=C` in `tests/cli.sh` while enforcing a single `NEEDED` libc entry | Done |
| **0.5.5** | Linkage check: verify `readelf -d` exit status before parsing `NEEDED` output in `tests/cli.sh`, with automated regression coverage | Done |
| **0.5.6** | Make runs without the timer when it cannot start | Done |
| **0.5.7** | A made-up IMAP and SMTP server for tests, with faults on request and a log of every command ([README](tests/mail-server/README-mail-server)) | Done |
| **0.5.8** | Download-only `mbsync` setup for Gmail and Yahoo, tested against the made-up server ([examples](examples/README-examples)) | Done |
| **0.5.9** | `tam-clif-fetch`, a download timer that needs no systemd; off until turned on | Done |
| **After 0.6.0** | Submission through `msmtp`/sendmail via `tam_exec`, `tam-ring access <account>` with secrets off `argv`, bounded stderr, `copy_to_sent` and mock end-to-end send tests | Planned |
| **Not settled** | Sendmail-compatible noninteractive path using the same sanitizer and credential core, so a script or cron invocation follows the same rules as the TUI | Planned |

### Phase PH06: Async workers, ex-commands, and keybinds (0.6.0–0.6.6) — [P06-async-and-commands.md](plans/P06-async-and-commands.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.6.0** | Non-blocking event loop: integrate `tam_tty` input with `tam_loop`/poll, timers and child watchers, `Ctrl+U` sync, async filters, `Ctrl+\` cancel, bounded pipes and clean child reaping; sends join this loop when built | Done |
| **0.6.1** | Shared binding format (KB26): strict context sections, physical key names, `unbind`, Meta and reserved-chord rejection, tam-keys-compatible format and mapping to the PH04 intent table | Planned |
| **0.6.2** | `:` ex-command bar: verb/object/flag grammar, history, tab completion and the documented commands, each guarded by the active context | Planned |
| **0.6.3** | On-screen help bar and `Ctrl+G` contextual guidance, accurate in every context and checked against the VT key collisions list | Planned |
| **0.6.4** | Multi-account tabs and isolation: `Alt+1`–`Alt+0`, `Alt+P`/`Alt+N`, independent folder, cursor, search and draft state, per-account sync status | Planned |
| **0.6.5** | Terminal parity completion: `NO_COLOR`, ASCII-only mode, synchronized output, 256/truecolor and conditional OSC-8/OSC-52 on a modern-terminal versus `TERM=linux` matrix | Planned |
| **0.6.6** | Sync setup assets: provider template blocks for `.mbsyncrc`, `msmtprc` and `accounts.ini`, systemd user timer/service units, and distinct transient versus credential-failure reports | Planned |

On 2026-12-27 the numbers 0.6.1 (shared footer), 0.6.2 (guide on `g`)
and 0.6.3 (shorter rebuilds) were used by work outside this table. The
planned milestones of those numbers need new ones. The guide covers part
of the planned 0.6.3. On 2026-12-28 0.6.5 was used for Gmail sign-in with
a token, so terminal parity needs a new number too.

### Phase PH07: PGP, patch workflows, and v1.0.0 hardening (0.7.0–0.7.4, 1.0.0) — [P07-hardening.md](plans/P07-hardening.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.7.0** | PGP/MIME read path: signature verification and decryption through bounded external `gpg`, with status shown in the viewer and no passphrase on `argv` | Planned |
| **0.7.1** | PGP send path: signing and encryption through the same external `gpg` boundary, integrated with the PH05 send pipeline and mock submission tests | Planned |
| **0.7.2** | Git patch workflow: `:pipe git am`, `:pipe git apply --check`, diff-color via filters and bounded output from the child process | Planned |
| **0.7.3** | Read-only `mbox` viewer for archives; send and move actions hidden for that view. The full provider capability model remains an open point | Planned |
| **0.7.4** | Fuzz and sanitizer corpus: RFC 5322, MIME and Maildir seeds, adversarial CRLF/charset/attachment/MIME fixtures, cold-start and large-Maildir benchmarks recorded | Planned |
| **1.0.0** | Daily-driver release: no new features, fixes from the corpus, final optional-tool documentation and Fred's acceptance of daily use | Planned |

## Out of scope

- Calendar, desktop bar widgets, and AI drafting assistants.
- GUI or Qt rich-text/image pipelines and inline image rendering.
- Embedded TLS, IMAP, SMTP, JMAP, or NNTP stacks in the core binary.
- `ncurses`, `terminfo`, or heavy multi-language runtimes.
- Xapian, notmuch, or SQLite as hard dependencies of the core binary.
- Embedded terminal emulators inside tabs.
- Calendar invites (`.ics` RSVP) and S/MIME as built-in features; S/MIME
  remains possible only through external tools.
- `consider` ideas from `ideas/` remain open questions until Fred decides;
  they are listed in the relevant plan's Open points rather than committed
  work.

## Keyboard slice · [P06](plans/P06-async-and-commands.md)

0.6.1 is KB26. It follows this repository's own 0.5.x and 0.6.0 work, which
continues in the meantime.

## How a milestone is done

A milestone is done when its acceptance checks in the phase plan pass and
Fred has tried the build. The plan holds the work items and acceptance
checks for each version in the phase. When a milestone lands, bump
`VERSION`, update the phase plan's status, and update this roadmap in the
same change. When an idea moves from `consider` to `adopt`, update the idea
file's verdict and the plan in the same change.
