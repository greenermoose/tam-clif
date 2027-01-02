# P6: Async workers, ex-commands, and custom keybinds

- **Status:** in progress (0.6.0 done 2026-12-26; KB26 done in 0.6.4 on 2026-12-27; NB51 done in 0.6.10 on 2027-01-02)
- **Versions:** 0.6.0–0.6.17 (0.6.12 is in P05)

## Goal

Keep `tam-clif` responsive under background sync and make its
interactive commands discoverable.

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
- **0.6.4 (done, KB26):**
  - Load context-aware bindings in the shared libtam-actions format.
    Dispatch through the PH04 intent table and expose effective bindings
    with `--binds`.
- **0.6.10 (done 2027-01-02, NB51):**
  - Move `tam-clif`'s entire terminal interface onto `libtam-tui`: shared
    screen/title/tabs/split panes/lists/pager/buttons/status bar, shared
    prompts (`Find`, `Find back`, `Folders`, `:`, `Attach`), shared Commands
    menu (`Ctrl+E`), mouse click and wheel interaction, live key reload
    (`tam_tui_keys_watch`/`reload`), and shared Guide (`g`, `Ctrl+G`, `Meta+G`).
  - Keep `tam_loop` non-blocking background workers (`mbsync` download and
    `[filters]`) and `clif_session_key()` behavior intact.
- **0.6.11 (proposed, before P05 submission):**
  - Validate an opt-in marks and moves profile with the fake server.
    Check what the selected mbsync version actually supports. Keep the
    shipped download examples pull-only until separate rollout review.
  - Exercise an interrupted move and restart, a rejected operation,
    and another client changing flags. A failed operation must retain
    the source or a verified destination copy and report what happened.
    Keep expunge outside this milestone. Hylki's provider fixes reinforce
    the case for exercising failures at the transfer boundary.
- **0.6.13 (proposed):**
  - Provider template blocks for `.mbsyncrc`, `msmtprc` and
    `accounts.ini`. Scheduled downloads are `tam-clif-fetch` (0.5.9), so
    no systemd units are shipped. The download-only Gmail and Yahoo
    blocks shipped in 0.5.8 ([examples](../examples/README-examples)).
  - Report temporary failures and credential failures differently, with
    a pointer to `tam-ring authorize <account>` for the latter
    ([arch/accounts-and-sync.md](../arch/accounts-and-sync.md)).
  - External hook table, provider detection and per-account overrides
    stay open; no embedded scripting runtime. (alot #3, NeoMutt #3,
    considered)

- **0.6.14 (proposed):**
  - `:` ex-command parser with tab-completion and history
    (`:check-mail`, `:cf`, `:filter`, `:pipe`, `:save`, `:compose`,
    account switching).
  - Uniform verb/object/flag command grammar for ex-commands and any
    scripting surface. (Himalaya #1) Route commands through the same
    intent table and context guards as keybindings.
- **0.6.15 (proposed):**
  - On-screen help bar listing available commands on every screen.
    (alpine #1)
  - Audit the existing guide overlay against effective key bindings.
    Check its shortcuts and any new bindings for VT collisions.
- **0.6.16 (proposed):**
  - Multi-account tabs and per-account isolation (aerc, meli, NeoMutt
    sidebar): `Alt+1`–`Alt+0`, `Alt+P` / `Alt+N`, independent folder,
    cursor, search and draft state, and per-account sync status.
- **0.6.17 (proposed):**
  - Terminal parity completion: `NO_COLOR`, ASCII-only rendering,
    synchronized output, 256/truecolor and OSC-8 hyperlinks only where
    the terminal supports them; no inline image rendering. (meli #1)
  - Verify the same help bar and guidance overlay on `TERM=linux`.

Completed maintenance milestones 0.6.1–0.6.3 and 0.6.5–0.6.9 are
recorded in the [roadmap](../ROADMAP.md). The shared guide already
opens with g, Ctrl+G and Meta+G. The remaining help milestone audits
its contents and coverage.

## Acceptance

- **0.6.0:** with a slow fake `mbsync`, filter and (once built) send child,
  keystrokes and redraws continue; no pipe deadlocks, zombies or missed deadlines
  appear under ASan/UBSan.
- **0.6.4 (done, KB26):** `binds.ini` loads strict context sections; unknown keys,
  repeated keys, Meta chords and reserved chords fail with file and line;
  valid overrides call the expected intents.
- **0.6.10 (done 2027-01-02, NB51):** `test_ui` exercises K95 keyboard
  navigation, clicking every visible control, and modern/`tam-balm`/`TERM=linux`
  display modes; `make test` (plain and ASan/UBSan), `check-keys.lua` (repo
  and `--binds`), and `idol-check` pass.
- **0.6.11:** fake-server traces and Maildir checks prove the opt-in
  profile converges after interruption, preserves mail on rejection,
  and leaves the download-only profile free of server writes.
- **0.6.13 (proposed):** template blocks contain placeholders only; fake `mbsync`
  and fake submission failures distinguish credentials, transient failures
  and unsupported operations when the tool provides enough evidence.
  Fred tries the build before the phase is done.
- **0.6.14 (proposed):** ex-command parsing, completion, history and the documented
  commands pass tests; context guards prevent actions in the wrong mode.
- **0.6.15 (proposed):** the help bar is visible and accurate on every screen and
  every context; a key-binding audit checks reserved chords and the
  existing guide shortcuts on both terminal types.
- **0.6.16 (proposed):** two synthetic accounts keep independent state through tab
  switches and syncs.
- **0.6.17 (proposed):** a modern-terminal versus `TERM=linux` matrix confirms
  colors, ASCII fallback, synchronized output and conditional OSC-8/OSC-52
  with no inline images.

## Shared binding format

KB26 landed in 0.6.4 and uses the format from tam-idol P05 through libtam.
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
- **Done when:** P06's 0.6.4 acceptance passes with the shared format, and
  KB24 can read the records.

## Dependencies

`libtam` (static); external `mbsync` invoked via non-blocking child
process. `Ctrl+U` runs `tam-clif-fetch once ACCOUNT` with a deadline.
The same helper owns scheduled sync
([arch/accounts-and-sync.md](../arch/accounts-and-sync.md)). Provider diagnostics in 0.6.13 distinguish temporary and
credential failures.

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
