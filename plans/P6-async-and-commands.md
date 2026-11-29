# P6: Async workers, ex-commands, and custom keybinds

- **Status:** not started (target version 0.6.0)
- **Versions:** 0.6.0

## Goal

Make `tam-clif` responsive under background sync and fully scriptable.

## Versions

- **0.6.0:**
  - Non-blocking `poll()` event loop integrating `tam_tty` input with
    child process pipes (background `mbsync`, periodic refresh, async
    filters).
  - `:` ex-command parser with tab-completion and history (`:check-mail`,
    `:cf`, `:filter`, `:pipe`, `:save`, `:compose`, account switching).
  - Uniform verb/object/flag command grammar for ex-commands and any
    scripting surface. (Himalaya #1)
  - Context-aware keybinding engine loaded from `binds.ini` (`[default]`,
    `[messages]`, `[view]`, `[compose]`).
  - Intent-based actions and context guards: one dispatch table for
    keybindings and ex-commands, guarded by the active context.
    (omamail #3)
  - On-screen help bar listing available commands on every screen.
    (alpine #1)
  - Multi-account tabs and per-account isolation. (aerc, meli, NeoMutt
    sidebar)
  - Terminal parity: `NO_COLOR`, ASCII-only rendering, synchronized
    output, and OSC-8 hyperlinks only where the terminal supports them;
    no inline image rendering. (meli #1)
  - External hook table: named, documented actions and commands rather
    than an embedded scripting runtime. (alot #3, NeoMutt #3, considered)

## Acceptance

- Background workers never block keystrokes or redraws.
- Ex-command and keybind tests pass under ASan/UBSan.
- Context guards prevent actions from running in the wrong mode.
- Help bar is visible and accurate on every screen.
- No Meta bindings or kernel VT collisions are introduced.

## Dependencies

`libtam` (static); external `mbsync` invoked via non-blocking child
process. `Ctrl+U` runs `mbsync <account>` with a deadline; scheduled
sync is a systemd user timer that tam-clif ships but does not run itself
([arch/accounts-and-sync.md](../arch/accounts-and-sync.md)). tam-clif
reports temporary failures and credential failures differently.

## Risks

- Child-process pipe deadlocks or zombie processes; handle `SIGCHLD` and
  bounded pipe buffers cleanly.
- Hook and override semantics can sprawl; keep them documented and small.
- The survey notes are starter notes; verify adopted ideas against source
  before code lands.

## Open points

- External hook table format and events. (alot #3, NeoMutt #3)
- Per-account and per-mailbox config override semantics. (meli #2,
  Himalaya #4)
- OSC-8 and DEC 2026 behavior on `TERM=linux`. (meli #1)
- Provider presets and example `accounts.ini`, `.mbsyncrc` and
  `msmtprc` snippets; the provider table is in
  `arch/accounts-and-sync.md`. (Matcha #1, nmail #1, Himalaya #4)
- Sidebar and virtual mailbox integration with P4. (NeoMutt #1/#2)

## Ideas applied

- aerc #2 (Vim-like modal ergonomics and `:` ex-command bar)
- aerc #3 (context-aware keybindings)
- alpine #1 (always-visible command list)
- Himalaya #1 (uniform command surface)
- meli #1 (terminal parity features)
- omamail #3 (action-oriented keyboard architecture and context guards)
- omamail #4 (explicit state ownership and stable identity)