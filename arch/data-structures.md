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
