**Status:** Done. 0.4.2 landed on `dev`.

## Goal

Land `tam-clif` 0.4.2, the next P4 milestone in
[plans/P04-threading-and-search.md](plans/P04-threading-and-search.md):
incremental search (`/`, `\`, `n`, `N`) plus a bounded `:filter` predicate
over headers and body, shown as a virtual filtered view. Full `:` ex-command
bar stays in 0.6.2.

## Success Criteria

- `/` searches forward, `\` searches backward, `n`/`N` step through matches
  in `[messages]` and `[view]`; `Ctrl+F` remains the forward-find alias per
  `keys/keybindings.md`. (Plain `\` is currently unbound — only `Ctrl+\` is
  taken, as `break` — and `?` was never bound in `src/intent.c`, so `?` stays
  unbound.)
- `:filter <predicate>` builds a virtual filtered view from Maildir state
  alone; clearing it restores the full threaded list with cursor, marks, and
  thread collapse state intact.
- Matcher is bounded (length caps, per-message byte cap, match-count cap);
  raw bytes stay authoritative, no derived state cached as canonical.
- Cursor, marks, and collapse state stay keyed by stable identity (Maildir
  filename / `Message-ID`), so a rescan does not shift selection — the P4
  acceptance for 0.4.2.
- `VERSION` bumps to `0.4.2` with `ROADMAP.md`,
  `plans/P04-threading-and-search.md` status, `work/WHATNOW`, and a
  `work/W23-*` record updated in the same change, per roadmap convention.
- Fred tries the build (`sh playpen/try.sh`) before 0.4.2 is marked done.

## Approach

Reuse the existing threaded-list and pager plumbing rather than adding an
indexer or ex-command grammar. `src/thread.c` already linearizes threads into
visible rows on `clif_session`; `src/session.c:clif_session_key` already routes
`t`, `j`/`k`, and pager keys; `src/state.c` already owns stable
cursor/marks/`thread_toggles`. Add a small bounded matcher unit (new
`src/search.c`/`search.h`, mirroring how 0.3.2 reused `tam_exec` in
`src/filter.c` and 0.3.3 added `src/attach.c`), keep search/filter state
ephemeral on `clif_session` (not in `clif_state`, which is positionally
initialized in `session.c` and tests under `-Werror`), and project
thread-visible rows through the predicate into a virtual index list.
Prompt-line text input is minimal and modal: `:` opens the prompt,
`Escape`/`Ctrl+\` cancels, `Enter` applies; no `binds.ini` (stays unprobed
until P6) and no reserved `Alt` chords.

## Steps

1. **Search/filter model:** ephemeral `clif_search` on `clif_session` —
   query bytes, direction (set by entry key: `/` forward, `\` backward),
   active-match index, filtered index list over the
   current thread-visible rows; clear on mailbox switch. Predicate scope for
   this slice: case-insensitive substring over decoded `From`/`Subject`/`Date`
   labels plus bounded body text (via the existing `clif_raw`/`mime` decode
   path with `clif_raw_load_full` semantics, never raw caching).
2. **Bounded matcher:** implement `clif_search_match` with explicit caps
   (query length, per-message scanned bytes, max matches); empty query matches
   nothing; NUL bytes rejected; no regex in this slice.
3. **List projection:** filter the thread-visible row list into a virtual index
   vector; cursor moves (`j`/`k`, `Home`/`End`, `g`/`G`, pages) and describe
   (`clif_maildir_describe_indices`) operate on the projection; `n`/`N` step
   match-to-match without moving the underlying cursor except to land on the
   match.
4. **View search:** same matcher over the open message's rendered plain-text
   leaves; `/` or `\` starts the pager search in that direction, `n`, `N`
   step matches; highlight is
   status-line plus scrolled-to position (no new color pipeline in this slice).
5. **Prompt wiring:** `:` enters `CLIF_CTX_PROMPT` text-input mode (printable
   chars, `Backspace`, `Ctrl+K` kill-line, `Escape`/`Ctrl+\` cancel, `Enter`
   apply); wire `/`, `\`, `n`, `N`, `Ctrl+F`, `Escape` clear-highlight through
   the existing intent table with context guards (`src/intent.c`), refusing
   out-of-scope contexts with a status note.
6. **Fixtures + tests:** new `tests/test_search.c` plus session/layout
   updates — forward/backward stepping, wrap behavior, empty-query, over-long
   query, NUL/binary body, match-cap, filter-view cursor/collapse stability
   across synthetic rescan, thread-collapse + filter interaction; `TZ=UTC`
   for label-sensitive tests.
7. **Demo + bookkeeping:** extend `playpen/try.sh` with a searchable synthetic
   thread set; bump `VERSION` to `0.4.2`; flip P4/roadmap status; write
   `work/W23-search-filter` plus revised `work/WHATNOW`
   (`STATE`/`NEXT`/`WAITING-FOR-FRED`).

## Validation Plan

- `make check` (plain) and `make test` (plain + ASan/UBSan) per `Makefile` —
  must pass; run the sanitizer leg outside the sandbox (sandboxed sanitizer
  binaries abort on `ptrace`, per `work/WHATNOW` watch-outs).
- Focused: `TZ=UTC ./build/tests/test_search` plus
  `test_session`/`test_thread`/`test_state` for stability across rescan.
- Manual: `sh playpen/try.sh`, `/` + `\` + `n`/`N` in list and pager,
  `:filter <word>`, clear filter, rescan with collapse toggled, confirm cursor
  and `t` state survive.
- Highest-risk check: filtered-view + rescan stability fixtures — a pass here
  is the release gate.

## Risks / Open questions

- **Risk:** `struct clif_header` is ~40 KiB (never stack-allocate); keep
  matcher buffers heap-allocated and bounded.
- **Risk:** `state.h` snapshots are positionally initialized — keep all
  search/filter state out of `clif_state`.
- **Risk:** `:` prompt input is the first real text-input mode
  (`CLIF_PANE_PROMPT` currently stays in `CLIF_CTX_DEFAULT`); scope it to
  search/filter only so 0.6.2 ex-commands stay clean.
- **Open point (carried, not decided here):** named-query/tag vocabulary from
  the P4 plan stays open; this slice ships one-shot substring predicates only.
