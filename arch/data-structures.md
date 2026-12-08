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
longer than the caller's buffer or 16 KiB (`CLIF_UNFOLDED_MAX`; 0.2.3
raised this from 998 bytes, because long `References`, `To` and `Cc`
fold over many lines).

Because the key ignores flags and the `new/`/`cur/` directory, a rescan
after `mbsync` renames a message keeps its cursor and marks. Raw access
looks in `cur/` and then `new/` by name, so a move between scan and read
is still found. `Message-ID` is read from the raw record when threading
needs it (P4); it is not the list key.

## Header view (0.2.3)

`src/header.c` derives a `struct clif_header` from a raw record: the
decoded Subject, the first From mailbox, up to 32 To and 32 Cc
mailboxes (name and address), the Date as an instant with the sender's
offset, Message-ID, In-Reply-To and References (IDs without angle
brackets, oldest first). The struct has fixed-size buffers, about 40
KiB with its scratch space, and one is reused for every message.

Parsing never fails. Each field is read on its own, so a bad Subject
leaves From intact; a malformed or refused field stays empty and sets a
bit in `problems`. Values cut to fit set `CLIF_HDR_CUT`. When
References do not fit 4 KiB, the first ID (the thread root) and as many
of the newest as fit are kept. Dates follow RFC 5322 and its obsolete
forms (two- and three-digit years, named and military zones, no
seconds, comments); invalid calendar values are refused.

`src/text.c` makes header text safe to show. It decodes RFC 2047
encoded words in UTF-8, US-ASCII, ISO-8859-1 and Windows-1252 (Latin-1
is read as Windows-1252, as WHATWG does), joins adjacent words and the
bytes of a character split between them, and leaves a word in any other
charset as written. Raw bytes are read as UTF-8. After decoding, tab
becomes a space and C0, C1, DEL and the bidirectional overrides and
isolates become U+FFFD, so an escape hidden in an encoded word cannot
reach the terminal. No iconv: results match on glibc and musl.

`clif_maildir_scan` lists names only for the UI. Optional
`CLIF_SCAN_DESCRIBE` still labels every row for tests. The session
calls `clif_maildir_describe` on the visible window so each shown row
becomes `N  2026-11-29  <sender in 20 cells>  <subject>`, with the
date in local time. Without a usable Date the delivery time at the
start of the Maildir name is shown; a header that cannot be read keeps
the size-and-key label.

The two status cells before the date are new/unread/seen and flagged:
`N` for `new/`, `U` for unread mail in `cur/`, a space when Seen is
set, and `F` in the second cell when Flagged is set. The layout's mark
column is separate and still shows selection marks.

## Cursor, folder highlight and viewport (0.2.2 / 0.2.5)

Navigation keys move the cursor by a step through the active mailbox
(`clif_state_move_cursor`), stopping at either end, and store the new
message's key, never its row. `viewport_top` is the first visible
message row; `clif_state_ensure_viewport` keeps the cursor on screen.
The Folders pane has its own highlight (`folder_id`); Enter copies it
to `mailbox_id`, refreshes that folder's names, and focuses Messages.

## Maildir flags (0.2.4)

`clif_maildir_flags` reads the known letters after `:2,`
(`S`/`R`/`F`/`T`/`D`). `clif_maildir_set_flags` applies set and clear
masks with one `renameat` under the mailbox's `cur/` and `new/`
descriptors (`O_NOFOLLOW`). Mail in `new/` moves to `cur/` with an
info suffix. Unknown flag letters are kept and rewritten in ASCII
order. A colliding target name fails with `EEXIST` and leaves the
source file. `u` toggles Seen and `*` toggles Flagged on the cursor
message; the account loader rescans that mailbox and reconciles state
by key. Bulk actions and undo arrive in P4.

## Virtualized list and folder switching (0.2.5)

Startup and refresh scan without opening message files. Before each
draw (and after moves, folder switches, flag refreshes and resizes) the
session describes only the rows from `viewport_top` for the height of
the Messages pane. Folder `j`/`k`/`Up`/`Down` move `folder_id` without
loading; Enter opens that folder. Cursor and marks stay on Maildir keys
across rescans. `[messages]` sort keys and mark-read-on-open are not in
this milestone.

## Full raw load and MIME tree (0.3.0)

`clif_raw_load` still reads only the header section for list labels.
`clif_raw_load_full` keeps headers and body under `CLIF_MESSAGE_MAX`
(8 MiB). `total` is every byte held; `len` stays the header length so
field lookup is unchanged. Truncation past the cap sets
`CLIF_RAW_TRUNCATED`.

`clif_mime_parse` builds a part tree from a full raw record. Each part
holds type/subtype, charset, boundary, optional filename, the raw body
span into the authoritative buffer, and an owned decoded buffer when
quoted-printable or base64 is applied (`tam_b64_decode` for base64).
`multipart/mixed` and `multipart/alternative` recurse; other multipart
subtypes still split on a boundary but set `CLIF_MIME_UNKNOWN`. Depth
stops at `CLIF_MIME_DEPTH_MAX` (16). Total decoded bytes stop at
`CLIF_MIME_DECODED_MAX` (4 MiB). Bad input sets problem bits and never
crashes; the raw bytes are never modified.

## Embedded pager (0.3.1)

`clif_view` is session-owned and ephemeral (not stable-identity state).
Enter or `Ctrl+O` loads the cursor message with
`clif_maildir_raw_full`, parses MIME, and replaces the Messages list
with a scrollable pager in the same pane. Leaf parts are collected
depth-first; opening prefers the first `text/plain` under a
`multipart/alternative` ancestor. `text/plain` bodies render with soft
wrap from `[view] wrap`. Other types look up `[filters]` by exact
`type/subtype` and run the command through `tam_exec` (argv, no shell;
`%1` is a temp-file argv element, else stdin) with the configured
deadline and output cap; missing filters keep a one-line stub. The
status bar shows filtering / filtered / timed out / truncated /
failed. Configured `[view] headers` (or raw headers via `H`) sit above
the body. `J`/`K` move to the next or previous message; `q` / `Ctrl+D`
closes back to the list.

## Attachments (0.3.3)

Each part also holds `filename` (from `Content-Disposition`, else the
`Content-Type` `name` parameter) and whether the disposition was
`attachment`. `clif_attach` lists the leaf parts worth saving and writes
one part's decoded bytes into a caller-given directory with
`tam_fs_write_atomic` (mode `0600`). Names are validated before any
write: no `/`, no leading dot, no shell metacharacters, ASCII space the
only whitespace allowed. Existing names (including planted symlinks, seen
only via `lstat`) are never followed or overwritten; a numeric suffix
picks a free name. Nameless parts save as `part-<leaf>.<subtype>`. The
pager shows an `Attachments (N):` section above the body and `S` /
`Ctrl+S` saves the current part into the working directory with the
outcome on the status bar; undecodable parts are refused.

## Intent dispatch and context guards (0.4.0)

`src/intent.c` separates named user intents (`archive-message`/`archive`,
`reply`, `compose`/`new`, `save`, `quit`, …) from physical keybindings.
Every intent carries an explicit bitmask of allowed contexts across
`[default]`, `[messages]`, `[view]`, `[compose]` and `[prompt]`.
`clif_intent_resolve` first rejects forbidden chords (`Alt+Left`,
`Alt+Right`, `Alt+F1`–`Alt+F12`, `Alt+[`, `Alt+]`, legacy ASCII
`Ctrl+H`/`I`/`J`/`M`/`[`, and four-key `Ctrl+Alt+Shift` chords; `Meta+`
is refused by `tam_key_name_parse`), looks up the active context and then
`[default]` (which holds the universal `Ctrl` map), and enforces
`clif_intent_allowed`. `clif_session_key` routes every terminal event
through `clif_session_context` and `clif_intent_resolve`. `binds.ini`
remains unprobed until P6 (`0.6.1`).

## JWZ threading (0.4.1)

`src/thread.c` implements client-side JWZ-style threading from header-only
raw reads (`Message-ID`, `References`, `In-Reply-To`, and optional
`Subject` fallback with `Re:`/`Re[N]:`/`Fwd:`/`Fw:` stripping). Lookup
tables use SipHash-keyed `tam_map_t` and all tree passes are iterative so
malformed or deeply nested mail cannot trigger hash flooding or stack
overflow. Self-loops and multi-node `References` cycles are detected and
broken before linking; replies to a missing parent stay grouped through
subject fallback and then promote their oldest child to root so every
displayed row is a real openable message.

Collapse state lives on `clif_state.thread_toggles` as stable Maildir
keys (the basename before `:2,`) recording overrides against
`[messages] threads_collapsed`, so collapse state survives flag renames
and background rescans and clears on mailbox switch. The projected
`clif_thread_tree` is ephemeral on `clif_session`. `t`
(`CLIF_INTENT_TOGGLE_THREAD`) collapses or expands the focused thread,
snapping the cursor to the root if collapsing hides it.

## Incremental search and :filter (0.4.2)

`src/search.c` holds the only search state, ephemeral on `clif_session`
(never in `clif_state`): the prompt input buffer, the applied query and
direction, list and pager match lists, and the `:filter` row projection.
The matcher is an ASCII case-insensitive substring over the row label
first (no I/O), then one bounded read per message
(`CLIF_SEARCH_FILE_MAX`, 64 KiB) for decoded `From`/`To`/`Cc`/`Subject`/
`Message-ID` fields and the body; missing or moved files simply do not
match. Match lists stop at `CLIF_SEARCH_HITS_MAX` (4096) and report the
overflow instead of growing.

`/` searches forward and `\` backward (`find`/`find-back`, both in
`[messages]` and `[view]`; `Ctrl+F` stays the forward alias); `n` steps
in the search direction and `N` against it, wrapping at the ends. Typing
recomputes matches live without moving the cursor; `Enter` lands on the
current match and `Escape` (or `Ctrl+\`) cancels. `:` types a command and
only `:filter <text>` applies, projecting the natural row order (thread
rows, or mailbox order with threading off) into a virtual view the
layout draws through `struct clif_msg_filter`; the cursor snaps to the
first row only when it falls outside. Rescans, flag renames, and
collapse toggles recompute matches and rows without moving the cursor,
which always resolves by stable Maildir key.

## Multi-select and undoable actions (0.4.3)

`src/actions.{h,c}` holds the only undo state, ephemeral on
`clif_session` (never in `clif_state`): bounded undo and redo stacks of
batches, each batch recording per-message before/after locations (box
id plus basename). `v` (`toggle-mark`) flips the cursor row's mark and
`Ctrl+A` (`select-all`) marks every row of the current thread/filtered
view; both are pure `clif_state` changes with no I/O. Bulk flag
toggles (`u`/`\*`), archive (`a`), and trash (`d`) resolve the marked
set in view order, or the cursor message when nothing is marked, then
rename through confined helpers: flags via `clif_maildir_set_flags`,
moves via `clif_action_move_as` (same-basename rename between two open
mailbox fds, destination `cur/` or `new/` by `:2,` suffix, collisions
refused with `EEXIST`). Mid-batch failure rolls the applied prefix back
and reports instead of pushing; undo (`Ctrl+Z`) walks the batch
backward onto the redo stack and redo (`Ctrl+Y`) walks it forward back
onto the undo stack, each followed by a rescan-anchored refresh
(cursor, marks, collapse state, threads, search, labels). Archive and
Trash resolve by folder id (`archive`/`trash`, `.Archive`/`.Trash`) or
label, and refuse with a status note when the folder is missing; both
stacks clear on mailbox switch.

## Sidebar search and virtual views (0.4.4)

`src/sidebar.{h,c}` holds the only sidebar state, ephemeral on
`clif_session` (never in `clif_state`): a folder search-by-name
projection (query plus matching account mailbox indices in account
order) and a virtual mailbox view (`all`, `unread`, `flagged`) as
cached message indices in natural row order. `/` (`find`, and the
`Ctrl+F` alias) with Folders focus types a folder query into the
shared prompt buffer instead of a message search; `Enter` applies it
and `Escape` cancels typing or clears the filter, with focus back on
Folders. `V` (`cycle-view`) rotates all -> unread -> flagged over the
message list and snaps the cursor into the view only when it falls
outside. View membership parses Maildir info flags straight from the
basename (`clif_maildir_flags`), with no indexer, no I/O, and no
derived cache: rescans recompute the rows, so flag renames by `mbsync`
or bulk actions move messages between views on the next refresh.
`:filter` predicates apply on top of the view, and `Ctrl+A` plus bulk
actions resolve through the same projection, so they stay inside the
visible rows. The layout draws the Folders pane through
`struct clif_folder_filter` and the Messages pane through the view or
filter rows; folder `j`/`k` steps through the filtered projection.
Cursor, marks, collapse state, and the folder highlight stay keyed by
stable identity across rescans, and the view resets to `all` on
mailbox switch while the folder filter persists.

## Compose buffers and templates (0.5.0)

`src/compose.{h,c}` holds the only compose state, ephemeral on
`clif_session` (never in `clif_state`): a generated header set plus a
quoted body, all heap-allocated and bounded. `c` (`compose`, and the
`Ctrl+N` alias) starts a blank draft addressed from the current
account id; `r`/`R`/`f` (`reply`/`reply-all`/`forward`) answer the
cursor message, or the open message when the pager is showing it
(through the view's already-loaded raw bytes). Reply targets
`Reply-To` when the source carries one, else `From`; reply-all leads
with that target and then the source `To`/`Cc` minus self. Subjects
gain one `Re:`/`Fwd:` prefix (`Fw:` counts as present); replies chain
`In-Reply-To`/`References` (root plus the newest that fit, as in the
header policy) while forwards carry neither. Quoting prefers the
first text/plain non-attachment MIME part (decoded bytes, else the raw
span for 7bit/8bit/binary) and falls back to the raw body slice;
controls become `?`, output is capped with a truncation marker, and
generated header values refuse CR/LF/NUL. `{{From}}`, `{{Date}}`,
`{{Subject}}`, and `{{Body}}` expand in templates; unknown and
unclosed placeholders stay literal. `[compose]` accepts `editor`,
`quote_prefix`, `signature_file`, and `templates_dir` under the usual
strict rules, but the INI layer trims surrounding whitespace, so a
trailing space in `quote_prefix` does not survive (`"> "` stays the
default). `Ctrl+D` discards the open draft (before the viewer, which
opened first); quitting with an open draft is refused until it is
discarded.

## $EDITOR handoff and Drafts (0.5.1)

`src/draft.{h,c}` persists the buffer from 0.5.0 without touching
the terminal or the network. A draft file is one plain RFC 5322
message in the account's Drafts Maildir++ folder (`.Drafts`,
created with `cur/`, `new/`, and `tmp/` on first save): the
generated headers, an `X-Tam-Clif-Kind` marker (`new`,
`reply`, `reply-all`, or `forward`), a blank line, then the body
verbatim. Saves go through `tmp/` plus rename into `new/` under a
fresh unique name, so a crash never leaves a half-written draft;
the saved buffer stays open but turns clean (`dirty` clears).
`e` with no open draft resumes a Drafts message (cursor row, or
the open pager message) by parsing the file back into a buffer;
anything that is not our format refuses with a status note.
`e` with an open draft runs `$EDITOR`, else `[compose] editor`,
else `tam-edit` on a temp copy of the body: the command splits
like a `[filters]` command (quotes and backslash, no shell), a
bare `%1` token names the temp file and the path is appended
otherwise, and the child inherits the terminal while `tam_tty`
stays suspended around it. A changed body marks the buffer dirty;
a failing editor or a NUL/over-cap result keeps the old body.
`p` (`save-draft`) saves from the list and the pager while a
draft is open (`Ctrl+S` in the pager still saves the MIME part).
After a save
the active mailbox and Drafts rescan by stable key; a brand-new
Drafts folder lists on the next start, like any new folder.
Sending waits for 0.5.3.

## Attachments and outbound safety (0.5.2)

`struct clif_compose` carries at most `CLIF_ATTACH_MAX` (16)
canonical absolute attachment paths; `src/compose.c` only appends and
peels them and never touches the filesystem. `src/attach.c` owns the
outbound rule: a path must be absolute, at most `CLIF_ATTACH_PATH_MAX`
(900) bytes, name an existing regular file of at most
`CLIF_ATTACH_FILE_MAX` (4 MiB), and have a basename of at most
`CLIF_ATTACH_NAME_MAX` (128) bytes with no CR, LF, NUL, other control
byte, or `/`. A basename may hold shell metacharacters because the
file is opened, not shelled. `clif_attach_total()` sums existing files
against `CLIF_ATTACH_TOTAL_MAX` (5 MiB).

With a draft open, `a` prompts on the shared prompt editor (attach
mode, input sized to the path cap) and appends the resolved path; `d`
removes the most recently attached file and names it, so repeated `d`
peels the list. Both work from `[messages]` and `[view]`; with no
draft, `a`/`d` keep their archive/delete meanings. The pager gains the
same guarded `a`/`d` bindings, and the prompt help shows attach
guidance while the status carries the ` attach:` marker.

Drafts persist the list as one `X-Tam-Clif-Attachment:` header per
path in attach order, read back through `clif_raw_field_at()`; a
missing file is accepted on parse and rechecked at submission.
Rendering removes CR, LF, and NUL from every header value and folds
long lines at spaces or tabs, refusing with `E2BIG` only when an
unbreakable token exceeds one 998-byte field.

