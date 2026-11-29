# tam-clif roadmap

`tam-clif` is Tamlinux's pure-C17 terminal e-mail client built on
`libtam`, inspired by `aerc` and designed for both modern terminals and
bare Linux virtual consoles (`TERM=linux`).

- **Current version:** `0.0.0` (branch `dev`; planning only, no code yet)
- **Progress:** 0 of 7 phases done (P1 next)
- **Versioning:** Semantic versioning; pre-1.0 minor versions mark
  phases, culminating in `1.0.0` for daily-driver hardening.
- **Idea provenance:** adopted, rejected, and open ideas are tracked in
  `ideas/synthesis.md` and the per-project files in `ideas/`. An `adopt`
  verdict becomes a plan work item; a `consider` verdict stays in a plan's
  Open points; a `reject` verdict is listed below as out of scope. The
  notes are starter notes, so an idea is checked against source before it
  becomes code.

## Phase summary

| Phase | Versions | Goal | Plan | Status |
| --- | --- | --- | --- | --- |
| **P1** | 0.1.0 | Build/sanitizer harness, INI config, `tam_tty` multi-pane compositor, state ownership, terminal foundations | [P1-foundation.md](plans/P1-foundation.md) | Planned |
| **P2** | 0.2.0 | Maildir/Maildir++ scanner, RFC 5322 parser, safe raw-source records, message list MVP | [P2-maildir-mvp.md](plans/P2-maildir-mvp.md) | Planned |
| **P3** | 0.3.0 | Recursive MIME parser, embedded pager, safe `[filters]` pipeline, attachments | [P3-mime-and-filters.md](plans/P3-mime-and-filters.md) | Planned |
| **P4** | 0.4.0 | JWZ threading, incremental search/filtering, stable identity, mailbox actions | [P4-threading-and-search.md](plans/P4-threading-and-search.md) | Planned |
| **P5** | 0.5.0 | Compose/reply/forward templates, `$EDITOR` handoff, `msmtp` + `tam-ring` | [P5-compose-and-send.md](plans/P5-compose-and-send.md) | Planned |
| **P6** | 0.6.0 | Async workers, `:` ex-commands, `binds.ini`, intent dispatch, terminal parity | [P6-async-and-commands.md](plans/P6-async-and-commands.md) | Planned |
| **P7** | 1.0.0 | PGP/MIME via `gpg`, git-patch workflow, read-only `mbox`, fuzzing and hardening | [P7-hardening.md](plans/P7-hardening.md) | Planned |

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
  [P1-foundation.md](plans/P1-foundation.md).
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
- **Ideas are starter notes:** every `adopt` is checked against source and
  recorded in `UPSTREAM.md` if code is taken before it lands.

## Phases and milestones

### Phase P1: Foundation and terminal compositor (0.1.0) — [P1-foundation.md](plans/P1-foundation.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.1.0** | Repo skeleton, C17 Makefile, ASan/UBSan test harness, `tam_ini` config, `tam_tty` multi-pane shell, state ownership and stable identity types, secret-free config, `NO_COLOR`/ASCII fallback | Planned |

### Phase P2: Maildir engine and message list MVP (0.2.0) — [P2-maildir-mvp.md](plans/P2-maildir-mvp.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.2.0** | Maildir/Maildir++ scanner, RFC 5322/2047 header parser, atomic flag updates, virtualized message list, raw-source records, bounded parsing, stable message identity | Planned |

### Phase P3: MIME viewer and filter pipeline (0.3.0) — [P3-mime-and-filters.md](plans/P3-mime-and-filters.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.3.0** | Recursive MIME parser, embedded pager, timeout-bounded `[filters]` pipeline with safe external command quoting, atomic attachment saving, raw-source caching | Planned |

### Phase P4: Threading, search, and mailbox actions (0.4.0) — [P4-threading-and-search.md](plans/P4-threading-and-search.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.4.0** | Client-side JWZ threading, incremental search and `:filter`, stable cursor/marks/collapse state, multi-select and undoable Maildir actions | Planned |

### Phase P5: Composition, templates, and sending (0.5.0) — [P5-compose-and-send.md](plans/P5-compose-and-send.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.5.0** | Compose/reply/forward with templates, `$EDITOR` handoff, Drafts persistence, `msmtp` + `tam-ring` sending, outbound header sanitization | Planned |

### Phase P6: Async workers, ex-commands, and keybinds (0.6.0) — [P6-async-and-commands.md](plans/P6-async-and-commands.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.6.0** | Non-blocking `poll()` sync/filter workers, `:` ex-command bar with completion, context-aware `binds.ini`, intent dispatch, on-screen help, terminal parity | Planned |

### Phase P7: PGP, patch workflows, and v1.0.0 hardening (1.0.0) — [P7-hardening.md](plans/P7-hardening.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **1.0.0** | PGP/MIME via `gpg`, git-patch workflow (`:pipe`), read-only `mbox`, fuzz/sanitizer hardening, adversarial fixtures, benchmarks | Planned |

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

## How a milestone is done

A milestone is done when its acceptance checks in the phase plan pass and
Fred has tried the build. When a milestone lands, bump `VERSION`, update
the phase plan's status, and update this roadmap in the same change. When
an idea moves from `consider` to `adopt`, update the idea file's verdict
and the plan in the same change.