# Data structures

A read-only snapshot groups mailboxes by account and messages by mailbox.
The data provider supplies the records in display order and owns their
storage. The terminal session currently supplies a static synthetic
snapshot. The renderer borrows the records for one frame.

The session owns pane focus, the active account and mailbox IDs, the
message cursor key, and the active mailbox's marks. It copies these keys
so their lifetime is independent of the snapshot. Mailbox IDs are
relative to the account. Message keys are relative to the mailbox and
use the Maildir basename before the `:2,` flag suffix. The snapshot
provider supplies unique keys within each parent.

Reconciliation looks up the existing IDs in the replacement snapshot.
Missing selections fall back to the first available entry at that
level. Empty lists clear the corresponding selection. Marks survive
only while their messages remain in the same active mailbox. Allocation
failure keeps the previous state intact.

The compositor computes screen geometry and displays the current
selection and marks. Row positions are used when drawing a frame.
Terminal resize recomputes geometry independently of pane focus.

The separation of state by lifetime follows the ownership and identity
principles in [Omamail's architecture](https://github.com/huacnlee/omamail/blob/main/docs/ARCHITECTURE.md#state-ownership).

## Maildir messages and raw records (0.2.1)

`src/maildir.c` lists a mailbox's `new/` and `cur/` without opening any
message. Every directory is opened relative to the pinned account root
with `O_NOFOLLOW`. Only regular files with printable ASCII names that do
not start with a period are listed; links, other file types and unsafe
names are counted as skipped. A message's key is its name before `:2,`.
When the same key is in both `new/` and `cur/` (mid-move), the `cur/`
file is listed and the other one counted as skipped. Messages are sorted
by key, which for Maildir unique names is roughly arrival order. The
label shows `N` for `new/`, the size and the key.

`src/raw.c` reads one message's header section on demand, in 4 KiB
reads that stop at the blank line, never past a cap (256 KiB by
default). The body is not read. The record keeps the exact header bytes
and flags a missing blank line within the cap (truncated), NUL bytes and
bare CRs. The raw bytes are the only authority: field values are derived
from them each time and never written back, so a parser fix applies to
mail already on disk. A field lookup unfolds continuation lines and
refuses a value holding NUL, CR, LF or another control byte, or one
longer than the RFC 5322 line limit of 998 bytes.

Because the key ignores flags and the `new/`/`cur/` directory, a rescan
after `mbsync` renames a message keeps its cursor and marks. Raw access
looks in `cur/` and then `new/` by name, so a move between scan and read
is still found. `Message-ID` is read from the raw record when threading
needs it (P4); it is not the list key.

## Cursor movement (0.2.2)

Navigation keys move the cursor by a step through the active mailbox
(`clif_state_move_cursor`), stopping at either end, and store the new
message's key, never its row. The renderer finds the cursor's row when
it draws and scrolls the message pane just far enough to show it. The
scroll position is not stored; the virtualized viewport in 0.2.5 owns
it.
