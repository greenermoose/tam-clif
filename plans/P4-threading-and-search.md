# P4: Threading, search, and mailbox actions

- **Status:** not started (target versions 0.4.0–0.4.4; 0.4.0 next)
- **Versions:** 0.4.0–0.4.4

## Goal

Manage high-volume inboxes and mailing lists effortlessly.

## Versions

- **0.4.0:**
  - Intent-based action names (`archive`, `reply`, `compose`) routed
    through one dispatch table, with context guards for `[default]`,
    `[messages]`, `[view]`, `[compose]` and the prompt. (omamail #3)
  - Built-in bindings follow `keys/keybindings.md`: the universal `Ctrl`
    map, no `Meta` bindings, and rejection of `Alt+Left`, `Alt+Right`,
    `Alt+F1`–`Alt+F12`, `Alt+[` and `Alt+]`. User overrides
    (`binds.ini`) arrive in P6.
- **0.4.1:**
  - Client-side JWZ-style threading (`Message-ID` / `References` /
    `In-Reply-To` with optional `Subject` fallback) and collapsible
    thread trees.
  - Cycle and broken-reference detection; `[messages]` thread keys
    (`threads`, `threads_collapsed`) accepted in this version and
    collapse state keyed by stable message identity.
- **0.4.2:**
  - Incremental search (`/`, `?`, `n`, `N`) and a bounded `:filter`
    predicate across headers and body, with a virtual filtered view;
    the full `:` ex-command bar arrives in `0.6.2`.
  - Search-first views may expose named queries over headers and bodies
    while keeping Maildir primary and indexers optional. (notmuch #1,
    alot #1, Sup #1/#2)
- **0.4.3:**
  - Multi-message marking and bulk actions: read/unread, flag, archive,
    move, trash, and undoable Maildir moves using P2's atomic renames.
  - Cursor, marks and collapse state key off stable Maildir filenames or
    `Message-ID` values, so background `mbsync` rescans do not shift
    selections. (omamail #4, notmuch #2)
- **0.4.4:**
  - Sidebar and virtual views: folder sidebar with search-by-name and
    virtual mailboxes without a notmuch/Xapian hard dependency.
    (NeoMutt #1/#2)

## Acceptance

- **0.4.0:** every documented intent resolves in its allowed contexts and
  is refused in the others; forbidden chords are rejected by tests.
- **0.4.1:** threading, cycles and broken references pass synthetic
  fixture tests under ASan/UBSan; collapse state survives a rescan.
- **0.4.2:** incremental search and filtering are bounded, step through
  matches, and do not shift the cursor.
- **0.4.3:** bulk Maildir mutations are atomic and undoable, and cursor,
  marks and collapse state remain stable across a rescan.
- **0.4.4:** the sidebar searches folders by name and virtual views render
  from Maildir state alone. Fred tries the build before the phase is
  done.

## Dependencies

`libtam` (static) and POSIX libc only. Optional external indexers remain
outside the core binary.

## Risks

- Cycles or broken references in `References` headers; enforce cycle
  detection in JWZ threading.
- Search-first and tag semantics can expand scope; keep Maildir primary.
- The survey notes are starter notes; verify adopted ideas against source
  before code lands.

## Open points

- Named-query and tag vocabulary. (notmuch #1, alot #1, Sup #1)
- Thread-centric labels, muting, and archive semantics. (Sup #1)
- Composable `pick`-like matcher and newline-delimited sequence export
  for `:pipe` and multi-select. (nmh #2, mblaze #3)
- Optional `notmuch` integration boundary. (notmuch #4, NeoMutt #2)

## Ideas applied

- aerc #5 (tabbed multi-account workspace and client-side threading)
- notmuch #1 (tags/search as a mental model)
- notmuch #2 (stable message identity and thread reconstruction)
- alot #1 (tag-based searches instead of folders)
- Sup #1 (thread-centric, label-centric UX)
- NeoMutt #1 (sidebar and virtual mailboxes)
- NeoMutt #2 (notmuch integration as optional external tool)
- omamail #3 (action-oriented keyboard architecture and context guards)
- omamail #4 (explicit state ownership and stable identity)
