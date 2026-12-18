**Status:** Done. 0.4.4 landed on `dev`.

## Goal

Land `tam-clif` 0.4.4, the last P4 milestone in
`tam-clif/plans/P04-threading-and-search.md`: a folder sidebar with
search-by-name plus built-in virtual views computed from Maildir
state alone, with no notmuch/Xapian/SQLite dependency, closing P4.

## Success Criteria

- Folders pane supports search-by-name: typing filters the folder
  list by case-insensitive substring, `Enter` opens the highlighted
  folder, `Escape` clears the sidebar filter first (never silently
  clears marks).
- Built-in virtual views (Unread, Flagged, All) render from Maildir
  state alone: flag-derived (`S`/`F` via existing
  `clif_maildir_flags` path), no indexer, no derived cache treated
  as canonical.
- Cursor, marks, thread-collapse state, folder highlight
  (`folder_id` vs `mailbox_id`), and sidebar-filter/virtual-view
  selection stay keyed by stable identity across rescan, extending
  the 0.4.1–0.4.3 acceptance.
- Virtual views compose with 0.4.2 `:filter` and 0.4.3
  multi-select: select-all and bulk actions operate on the visible
  virtual projection with cursor fallback preserved.
- `VERSION` bumps to `0.4.4` with `ROADMAP.md`, P4 plan status
  flipped to done, `work/WHATNOW`, and a `work/W25-*` record in the
  same change; Fred tries the build (`sh playpen/try.sh`) before
  0.4.4 is marked done.

## Approach

Reuse the existing snapshot/state/session projection plumbing
rather than adding an indexer or config surface.
`src/state.{h,c}` already owns `folder_id`/`mailbox_id`,
cursor/marks/`thread_toggles` by stable key; `src/session.c`
already recomputes thread/search/filter projections on rescan;
`src/maildir.{h,c}` already scans names-only and flags. Add two
small ephemeral projections on `clif_session` (never in
`clif_state`, which is positionally initialized in `session.c` and
tests under `-Werror`): a sidebar name filter and a virtual-view
selector projecting to a folder index list and a message index
list. Render through the existing `clif_layout_draw` four-pane path
with no new panes. Keep all matcher buffers heap-allocated and
bounded (`struct clif_header` ~40 KiB rule).

## Steps

1. **Sidebar search model:** ephemeral sidebar filter on
   `clif_session` — query bytes plus filtered folder-index list
   over the current account's mailboxes; `Ctrl+F` in Folders pane
   (per `keys/keybindings.md`) or `/` there enters name search;
   clear on account switch; folder moves (`Up`/`Down`, `j`/`k`,
   `Home`/`End`, `g`/`G`) operate on the projection.
2. **Virtual views:** ephemeral view selector (`All`, `Unread`,
   `Flagged`) projecting the open mailbox's thread-visible/filtered
   rows through a flag predicate; view switching preserves
   cursor/marks/collapse by stable key where the row still exists;
   acted-on rows leave the view only via existing projection rules.
3. **Layout/render:** extend Folders pane to show sidebar-filter
   status and virtual-view rows (as pseudo-folders or a status
   segment, reusing the folder list pane — no fifth pane);
   Messages pane `describe` stays on
   `clif_maildir_describe_indices` for visible rows only.
4. **Intent wiring:** add intents for sidebar-search enter/step/clear
   and virtual-view cycle/select through the existing `src/intent.c`
   table with `[messages]`/folder-focus context guards; refused
   contexts get a status note; no `Meta` or reserved `Alt` chords
   (`keys/keybindings.md`); no `binds.ini` (stays unprobed until P6).
5. **Stability hooks:** after rescan and after 0.4.3 bulk moves,
   recompute sidebar + virtual + thread + `:filter` projections and
   re-resolve folder highlight, cursor, marks, collapse by stable
   key; undo/redo stacks still clear on mailbox switch.
6. **Fixtures + tests:** new `tests/test_sidebar.c` (or extend
   `test_session.c`) — name search forward/backward, empty/over-long
   query, NUL rejection, Unread/Flagged/All projections from flag
   fixtures, rescan stability with collapse toggled, `:filter` ×
   virtual-view interaction, `:filter`-scoped select-all inside a
   virtual view; `TZ=UTC` for label-sensitive tests.
7. **Demo + bookkeeping:** extend `playpen/try.sh` with a
   multi-folder synthetic store (INBOX, Archive, Trash, Lists) plus
   unread/flagged fixtures and virtual-view hints; bump `VERSION` to
   `0.4.4`; flip P4/roadmap status; write `work/W25-sidebar-views`
   plus revised `work/WHATNOW`.

## Validation Plan

- `make check` (plain) and `make test` (plain + ASan/UBSan) per
  `Makefile` — must pass; run the sanitizer leg outside the sandbox
  (sandboxed sanitizer binaries abort on `ptrace`, per
  `work/WHATNOW` watch-outs).
- Focused: new sidebar/virtual tests plus
  `test_state`/`test_thread`/`test_search`/`test_actions` for
  stability across rescan and bulk-action interaction.
- Manual: `sh playpen/try.sh`; sidebar name search, virtual-view
  switching, bulk flag/archive/trash inside a virtual view,
  `Ctrl+Z`/`Ctrl+Y`, rescan with collapse toggled, confirm folder
  highlight, cursor, marks, and `t` state survive.
- Highest-risk check: virtual-view + rescan-stability fixtures — a
  pass here is the release gate.

## Risks / Open Questions

- **Risk:** `state.h` snapshots are positionally initialized — keep
  sidebar-filter and virtual-view state on `clif_session`, never in
  `clif_state`.
- **Risk:** `struct clif_header` is ~40 KiB (never stack-allocate);
  keep name/virtual matchers heap-allocated and bounded like the
  0.4.2 matcher.
- **Risk:** sidebar vs virtual-view affordance (pseudo-folders vs
  status segment) — default to pseudo-folder rows in the existing
  Folders pane reusing `folder_id` selection; no new config keys in
  this slice.
- **Open point (carried, not decided here):** named-query/tag
  vocabulary, thread-centric labels/muting/archive semantics,
  composable `pick`-like matcher, and the optional `notmuch`
  integration boundary from the P4 plan stay open; this slice ships
  only built-in Unread/Flagged/All views.
