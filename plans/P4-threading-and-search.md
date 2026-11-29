# P4: Threading, search, and mailbox actions

- **Status:** not started (target version 0.4.0)
- **Versions:** 0.4.0

## Goal

Manage high-volume inboxes and mailing lists effortlessly.

## Versions

- **0.4.0:**
  - Client-side JWZ-style threading (`Message-ID` / `References` /
    `In-Reply-To` with optional `Subject` fallback) and collapsible
    thread trees.
  - Incremental search (`/`, `?`, `n`, `N`) and `:filter` across headers
    and body.
  - Multi-message marking and bulk actions: read/unread, flag, archive,
    move, trash, and undoable Maildir moves.
  - Stable identity: cursor, marks, and thread collapse state key off
    stable Maildir filenames or `Message-ID` values, so background
    `mbsync` rescans do not shift selections. (omamail #4, notmuch #2)
  - Sidebar and virtual views: folder sidebar with search-by-name and
    virtual mailboxes without a notmuch/Xapian hard dependency.
    (NeoMutt #1/#2)
  - Search-first views may expose named queries over headers and bodies
    while keeping Maildir primary and indexers optional. (notmuch #1,
    alot #1, Sup #1/#2)
  - Intent-based action names (`archive`, `reply`, `compose`) routed
    through one dispatch table. (omamail #3)

## Acceptance

- Threading, search, and bulk Maildir mutations pass synthetic fixture
  tests under ASan/UBSan.
- Threading handles cycles or broken references without crashing.
- Cursor, marks, and collapse state remain stable across a rescan.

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