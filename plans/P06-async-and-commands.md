# P6: Async workers, ex-commands, and custom keybinds

- **Status:** in progress (0.6.0 done 2026-12-26; KB26 done in 0.6.4 on 2026-12-27)
- **Versions:** 0.6.0–0.6.6

## Goal

Make `tam-clif` responsive under background sync and fully scriptable.

## Versions

- **0.5.9 (done 2026-12-26):** `tam-clif-fetch`, a timer of our own that
  runs `mbsync -a`, so systemd, OpenRC and runit behave alike. Off until
  `tam-clif-fetch on`; 15 minutes unless told otherwise. 0.6.0's `Ctrl+U`
  should take the same lock, for example by running `tam-clif-fetch once`
  (it downloads all accounts, so a one-account form may be wanted).
- **0.6.0 (done 2026-12-26):** `Ctrl+U` runs `tam-clif-fetch once
  ACCOUNT` in its own session, so no passphrase prompt can reach the
  terminal; `Ctrl+\` stops it with `SIGTERM`, which stops `mbsync` too.
  Filters run through `tam_exec_start` on the same loop. Sending does not
  exist yet, so it moves onto the loop when it is built. The plan was:
  - Non-blocking event loop: integrate `tam_tty` input with `tam_loop`
    (poll fd watches, timers and child watchers) rather than a second,
    private loop; move P3 filters and P5 sends onto it.
  - `Ctrl+U` runs `mbsync <account>` for the current account as a child
    with a deadline; `Ctrl+\` cancels a running worker. Handle `SIGCHLD`
    and bounded pipe buffers without deadlocks or zombies.
  - Show one-line progress and completion status for each worker.
- **0.6.1:**
  - Context-aware keybinding engine loaded from `binds.ini`
    (`[default]`, `[messages]`, `[view]`, `[compose]`), with physical key
    names, `unbind`, Meta rejection and reserved-chord rejection.
  - Map bindings to the intent table from `0.4.0`; keep the file format
    compatible with tam-keys so it can rewrite `binds.ini` without
    touching the other config files.
- **0.6.2:**
  - `:` ex-command parser with tab-completion and history
    (`:check-mail`, `:cf`, `:filter`, `:pipe`, `:save`, `:compose`,
    account switching).
  - Uniform verb/object/flag command grammar for ex-commands and any
    scripting surface. (Himalaya #1) Route commands through the same
    intent table and context guards as keybindings.
- **0.6.3:**
  - On-screen help bar listing available commands on every screen.
    (alpine #1)
  - `Ctrl+G` contextual guidance overlay, checked against the key file
    so no Meta bindings or kernel VT/legacy ASCII collisions are
    introduced.
- **0.6.4:**
  - Multi-account tabs and per-account isolation (aerc, meli, NeoMutt
    sidebar): `Alt+1`–`Alt+0`, `Alt+P` / `Alt+N`, independent folder,
    cursor, search and draft state, and per-account sync status.
- **0.6.5:**
  - Terminal parity completion: `NO_COLOR`, ASCII-only rendering,
    synchronized output, 256/truecolor and OSC-8 hyperlinks only where
    the terminal supports them; no inline image rendering. (meli #1)
  - Verify the same help bar and guidance overlay on `TERM=linux`.
- **0.6.6:**
  - Provider template blocks for `.mbsyncrc`, `msmtprc` and
    `accounts.ini`. Scheduled downloads are `tam-clif-fetch` (0.5.9), so
    no systemd units are shipped. The download-only Gmail and Yahoo blocks shipped in 0.5.8
    ([examples](../examples/README-examples)).
  - Report temporary failures and credential failures differently, with
    a pointer to `tam-ring authorize <account>` for the latter
    ([arch/accounts-and-sync.md](../arch/accounts-and-sync.md)).
  - External hook table, provider detection and per-account overrides
    stay open; no embedded scripting runtime. (alot #3, NeoMutt #3,
    considered)

## Acceptance

- **0.6.0:** with a slow fake `mbsync`, filter and (once built) send child,
  keystrokes
  and redraws continue; no pipe deadlocks, zombies or missed deadlines
  appear under ASan/UBSan.
- **0.6.1:** `binds.ini` loads strict context sections; unknown keys,
  repeated keys, Meta chords and reserved chords fail with file and line;
  valid overrides call the expected intents.
- **0.6.2:** ex-command parsing, completion, history and the documented
  commands pass tests; context guards prevent actions in the wrong mode.
- **0.6.3:** the help bar is visible and accurate on every screen and
  every context; a key-binding audit finds no Meta or VT collisions.
- **0.6.4:** two synthetic accounts keep independent state through tab
  switches and syncs.
- **0.6.5:** a modern-terminal versus `TERM=linux` matrix confirms
  colors, ASCII fallback, synchronized output and conditional OSC-8/OSC-52
  with no inline images.
- **0.6.6:** template blocks contain placeholders only; fake `mbsync`
  credential and transient failures produce the two distinct reports.
  Fred tries the build before the phase is done.

## Shared binding format

Since 2026-12-21, 0.6.1 uses the format from tam-idol P05 through libtam.
It replaces the private `binds.ini` syntax described above; the contexts,
guards and refusals stay. No desktop process is required.

## Slices

One prompt does one slice. Take the first `todo` slice whose needs are done.
The [slice
order](https://github.com/greenermoose/tamlinux/blob/dev/plans/P40-keyboard-actions.md#slice-order)
covers the other repositories. If other work has taken a version, use the
next free one and keep the KB number.

### KB26 — Use the shared binding format (0.6.4; originally slotted at 0.6.1)

- **Status:** done 2026-12-27, 0.6.4 ([W43](../work/W43-shared-bindings))
- **Who:** agent
- **Needs:** KB08, and this repo's own 0.6.0
- **Claim:** key dispatch sources, keys/, tests/, Makefile
- **Do:** Use KB07's format and libtam's checker in place of a private
  binds.ini parser. Keep the four contexts, intent guards and Meta refusal.
  Add a records option that prints effective bindings.
- **Check:** make check and make test.
- **Done when:** P06's 0.6.1 acceptance passes with the shared format, and
  KB24 can read the records.

## Dependencies

`libtam` (static); external `mbsync` invoked via non-blocking child
process. `Ctrl+U` runs `mbsync <account>` with a deadline; scheduled
sync is `tam-clif-fetch`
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
