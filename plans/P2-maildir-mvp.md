# P2: Maildir engine and message list MVP

- **Status:** not started (target version 0.2.0)
- **Versions:** 0.2.0

## Goal

Open and browse real local Maildir/Maildir++ mailboxes quickly and safely.

## Versions

- **0.2.0:**
  - Maildir/Maildir++ discovery (`cur/`, `new/`, `tmp/`) via
    `tam_fs_walk` and buffered/`mmap` header scanning.
  - Fast RFC 5322 / RFC 2047 header parser (`From`, `To`, `Subject`,
    `Date`, `Message-ID`, `In-Reply-To`, `References`, encoded-word UTF-8
    decoding).
  - Maildir flag parsing (`S`, `R`, `F`, `T`, `D`) and atomic
    flag-rename updates.
  - Virtualized message-list viewport with navigation and folder
    switching.
  - One file per message remains the storage model, so ordinary tools
    (`grep`, `find`, `git`) can work on mail directly. (mblaze #1, nmh #1)
  - Raw-source records: scanning and parsing operate on raw Maildir bytes;
    no derived rendering is authoritative, so parser fixes apply
    retroactively. (omamail #2)
  - Bounded parsing: header length, recursion, and size limits; CR, LF,
    and NUL validation before any header value is used. (omamail #1/#2)
  - Stable identity: message and folder keys survive background rescans;
    marks and cursor state key off stable Maildir filenames or
    `Message-ID`. (omamail #4, notmuch #2)
  - No indexer hard dependency: Maildir is primary and `notmuch` stays an
    optional external tool. (notmuch #3)

## Acceptance

- Unit and fixture tests against synthetic Maildir stores pass under
  ASan/UBSan.
- Adversarial header fixtures pass (malformed RFC 5322, non-UTF-8
  charsets, oversized headers, CR/LF/NUL injection).
- Cursor and marks remain stable across a background rescan in tests.

## Dependencies

`libtam` (static) and POSIX libc only. Optional external indexers remain
outside the core binary.

Maildirs are filled by `mbsync`, never by tam-clif
([arch/accounts-and-sync.md](../arch/accounts-and-sync.md)). Tests use
made-up Maildir stores only.

## Risks

- Malformed RFC 5322 headers or non-UTF-8 charsets; fuzz header parser
  with synthetic corpora.
- Row-index state would silently shift under `mbsync`; enforce stable
  keys from P1.
- The survey notes are starter notes; verify adopted ideas against source
  before code lands.

## Open points

- `pick`-like composable header/text matcher. (nmh #2)
- Optional `notmuch` integration boundary and build flag. (notmuch #4)
- None otherwise.

## Ideas applied

- mblaze #1 (one file per message)
- nmh #1 (one file per message)
- notmuch #2 (stable message identity and thread reconstruction)
- notmuch #3 (separation of indexer from UI)
- omamail #1 (security boundaries for untrusted mail bytes)
- omamail #2 (bounded parsing and raw-source caching)
- omamail #4 (explicit state ownership and stable identity)