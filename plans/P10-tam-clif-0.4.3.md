**Status:** Done. 0.4.3 landed on `dev`.

## Goal

Land `tam-clif` 0.4.3, the next P4 milestone in
`tam-clif/plans/P04-threading-and-search.md`: multi-select (`v`,
`Ctrl+A`) plus undoable Maildir actions (read/unread, flag, archive,
move, trash) through atomic renames with an undo stack, keeping
cursor, marks, and collapse state keyed by stable identity across
rescans.

## Success Criteria

- `v` toggles the mark on the cursor row; `Ctrl+A` marks all rows in
  the current (possibly filtered/threaded) view; marks survive rescan
  by stable key and clear on mailbox switch, consistent with existing
  `clif_state` mark semantics.
- Read/unread (`S`/`R`-family), flag toggle, archive, move, and trash
  act on the marked set (or cursor row when nothing is marked) via
  atomic rename inside the account tree, reusing the P2
  `clif_maildir_set_flags` / rename path; no partial application on
  failure.
- `Ctrl+Z` undoes and `Ctrl+Y` redoes the last Maildir action (flag
  change or move), restoring prior filename/location; undo stack is
  bounded and ephemeral on `clif_session`.
- Cursor, marks, and thread-collapse state stay stable across rescan
  after bulk actions, extending the 0.4.1/0.4.2 acceptance; bulk
  actions work inside the 0.4.2 `:filter` virtual view.
- `VERSION` bumps to `0.4.3` with `ROADMAP.md`, P4 plan status,
  `work/WHATNOW`, and a `work/W24-*` record in the same change; Fred
  tries the build (`sh playpen/try.sh`) before 0.4.3 is marked done.

## Approach

Reuse the existing stable-identity and atomic-rename plumbing rather
than adding a new store or indexer. `src/state.{h,c}` already owns
cursor/marks/`thread_toggles` by stable key; `src/maildir.{h,c}`
already does atomic flag renames; `src/session.c` already resolves
the cursor by key and recomputes search/filter/thread projections on
rescan; `src/intent.c` already routes context-guarded intents. Add a
small ephemeral undo unit on `clif_session` (inverse-operation
records: prior flag set or prior mailbox path + filename), wire
`v`/`Ctrl+A`/action/undo intents through the existing table, and
project bulk targets through the current thread-visible/filtered row
list. Keep all new state off `clif_state` (positionally initialized
under `-Werror`) and off the stack (`struct clif_header` ~40 KiB
rule).

## Steps

1. **Selection model:** `v` toggles mark for cursor row by stable key;
   `Ctrl+A` marks all rows in the current thread-visible/filtered
   projection; `Escape` behavior unchanged (clears search highlight
   first, never silently clears marks — explicit unmark only).
2. **Action intents:** add/extend intents for read/unread, flag toggle,
   archive, move, and trash with `[messages]`-context guards;
   empty-mark set falls back to cursor row; refused contexts get a
   status note.
3. **Atomic mutations:** flag changes go through
   `clif_maildir_set_flags`; archive/move/trash go through confined
   atomic renames within the account tree (destination =
   Archive/Trash folder or prompted folder; traversal/absolute-path
   refused pre-write, mirroring the 0.3.3 attach sanitizer); failures
   leave the set unmodified with a status reason.
4. **Undo stack:** bounded LIFO of inverse ops on `clif_session`
   (prior flags or prior location per message); `Ctrl+Z`/`Ctrl+Y`
   apply inverses through the same atomic path; stack clears on
   mailbox switch; redo cleared by a new action.
5. **Stability hooks:** after each mutation and on rescan, recompute
   thread/search/filter projections and re-resolve cursor/marks/
   collapse by stable key; filtered-view rows stay consistent
   (acted-on rows leave the view only via the existing projection
   rules).
6. **Fixtures + tests:** extend `tests/test_maildir.c`/`test_state.c`
   plus a new `tests/test_actions.c` — mark/unmark, select-all,
   empty-mark fallback to cursor row, flag round-trip,
   archive/move/trash round-trip with byte-identical body, traversal
   refusal, undo/redo cycle, rescan stability with collapse toggled,
   filter-view interaction; `TZ=UTC` for label-sensitive tests.
7. **Demo + bookkeeping:** extend `playpen/try.sh` with a synthetic
   multi-message set plus Archive/Trash folders; bump `VERSION` to
   `0.4.3`; flip P4/roadmap status; write `work/W24-actions` plus
   revised `work/WHATNOW`.

## Validation Plan

- `make check` (plain) and `make test` (plain + ASan/UBSan) — must
  pass; run the sanitizer leg outside the sandbox (sandboxed
  sanitizer binaries abort on `ptrace`, per `work/WHATNOW`
  watch-outs).
- Focused: new `test_actions` plus `test_state`/`test_thread`/
  `test_search` for stability across rescan and filter interaction.
- Manual: `sh playpen/try.sh`; `v` + `Ctrl+A` marking, bulk
  flag/archive/trash, `Ctrl+Z`/`Ctrl+Y`, rescan with collapse
  toggled, confirm cursor and `t` state survive.
- Highest-risk check: undo-stack + rescan-stability fixtures — a pass
  here is the release gate.

## Risks / Open Questions

- **Risk:** `state.h` snapshots are positionally initialized — keep
  selection/undo state on `clif_session`, never in `clif_state`.
- **Risk:** archive/move destination UX (prompt-line folder input vs.
  fixed Archive dir) — default to explicit folder prompt reusing the
  0.4.2 prompt pane; no new config keys in this slice.
- **Open point (carried, not decided here):** archive/muting semantics
  and named-query/tag vocabulary from the P4 plan stay open; this
  slice ships one-shot folder moves only.
