# P2: Maildir engine and message list MVP

- **Status:** In progress. 0.2.0–0.2.4 done; 0.2.5 is next
- **Versions:** 0.2.0–0.2.5

## Goal

Open and browse real local Maildir/Maildir++ mailboxes quickly and safely.

## Versions

- **0.2.0:**
  - Extend the strict config loader to `accounts.ini`: account names,
    Maildir++ roots and path validation, with no secrets in the file.
  - Maildir/Maildir++ discovery (`cur/`, `new/`, `tmp/`) via
    `tam_fs_walk`, confined to each account root. Show the account tabs
    and the first account’s folders in the existing panes. See the
    [account format](../arch/accounts-and-sync.md#accountsini-in-020).
  - One file per message remains the storage model, so ordinary tools
    (`grep`, `find`, `git`) can work on mail directly. (mblaze #1, nmh #1)
  - No indexer hard dependency: Maildir is primary and `notmuch` stays an
    optional external tool. (notmuch #3)
- **0.2.1:**
  - Raw-source records: scanning and parsing operate on raw Maildir
    bytes; no derived rendering is authoritative, so parser fixes apply
    retroactively. (omamail #2)
  - Bounded reads and buffered/`mmap` header scanning, with size limits
    and CR, LF and NUL validation before a value is used. (omamail #1/#2)
  - Stable identity: message and folder keys derive from Maildir filenames
    or `Message-ID` and survive rescans. (omamail #4, notmuch #2)
- **0.2.2:**
  - Cursor keys in the message list from the `[messages]` table in
    `keys/keybindings.md`: `Up`/`Down`, `j`/`k`, `Home`/`End`, `g`/`G`,
    `PageUp`/`PageDown`, `b`/`Space`. Moves go by stable key
    (`clif_state_move_cursor`), so a rescan cannot shift them.
  - The message pane scrolls just far enough to keep the cursor in view.
    The virtualized viewport replaces this in 0.2.5.
  - Added after Fred tried 0.2.1 and found the arrow keys did nothing.
- **0.2.3:**
  - Fast RFC 5322 / RFC 2047 header parser (`From`, `To`, `Cc`, `Date`,
    `Subject`, `Message-ID`, `In-Reply-To`, `References`, encoded-word
    UTF-8 decoding).
  - Adversarial fixtures for malformed headers, non-UTF-8 charsets,
    oversized headers and CR/LF/NUL injection. (omamail #1/#2)
  - Charsets are built in: UTF-8, US-ASCII, ISO-8859-1 and
    Windows-1252, with no iconv; words in other charsets stay as
    written. (Fred, 2026-11-30)
  - INBOX labels show date, sender and subject now, read at startup
    through `clif_maildir_scan`'s `CLIF_SCAN_DESCRIBE` option, so Fred
    can see the parser work. 0.2.5 makes this lazy. (Fred, 2026-11-30)
- **0.2.4:**
  - Maildir flag parsing (`S`, `R`, `F`, `T`, `D`) and atomic
    flag-rename updates for Seen and Flagged (`u` / `*`).
  - Collision-safe renames inside `cur/` (and `new/` → `cur/` when
    needed); no write escapes the account tree. Labels show unread and
    flagged status. Bulk and undoable mutations arrive in P4.
- **0.2.5:**
  - Virtualized message-list viewport with folder-list navigation and
    folder switching, using P1's compositor and state types. Headers
    are read for visible rows only, replacing `CLIF_SCAN_DESCRIBE` at
    startup.
  - Marks and cursor key off stable Maildir filenames or `Message-ID`
    values, so background `mbsync` rescans do not shift selections.
    (omamail #4, notmuch #2)

## Acceptance

- **0.2.0:** discover synthetic multi-account stores with `cur/`, `new/` and
  `tmp/`. Verify account order and folder labels in the terminal, and
  file and line diagnostics for bad roots and escapes under ASan/UBSan.
- **0.2.1:** raw bytes remain available after parsing; oversized and
  malformed records are bounded without crashing; identity stays the same
  after a rescan.
- **0.2.2:** each key moves the cursor as the table says, stops at
  the ends, and does nothing outside the message pane; a 40-message
  list keeps the cursor on screen. Fred tries it in `playpen/try.sh`.
- **0.2.3:** unit and fixture tests against synthetic Maildir stores pass
  under ASan/UBSan, including the adversarial header corpus. Fred sees
  dates, senders and subjects in `playpen/try.sh`.
- **0.2.4:** flag renames are atomic under failure injection and do not
  write outside the account tree.
- **0.2.5:** a large synthetic folder scrolls without loading every row;
  cursor and marks remain stable across a background rescan. Fred tries
  the build before the phase is done.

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
