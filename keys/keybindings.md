# tam-clif Keybindings (First Draft)

`tam-clif` follows the
[Tamlinux keybinding standard](https://github.com/greenermoose/tam-idol/blob/dev/keys/keybindings.md).
This document specifies the first-draft keybindings across `tam-clif`'s
contexts (`[default]`, `[messages]`, `[view]`, `[compose]`, and the
prompt / `:` ex-command bar), how universal `Ctrl` chords behave in
each context, and how every essential action works on both graphical
terminals (`tam-last`) and the Linux console (`TERM=linux`).

## Principles

- **Universal `Ctrl` map, zero collisions.** Every `Ctrl` chord keeps
  its single Tamlinux meaning. Actions that do not apply in a context
  (for example `Ctrl+R` Replace in `[messages]` or `[view]`) are no-ops
  rather than taking on an unrelated second meaning.
- **No `Meta` bindings.** `Meta` is owned exclusively by `tam-pane`.
- **No kernel VT or legacy ASCII collisions.** `Alt+Left`, `Alt+Right`,
  and `Alt+F1`–`Alt+F12` are never bound (captured by the Linux kernel VT
  driver on `TERM=linux`). `Ctrl+H` (`Backspace`), `Ctrl+I` (`Tab`),
  `Ctrl+J` / `Ctrl+M` (`Enter`), and `Ctrl+[` (`Escape`) are never
  assigned separately. `Alt+[` and `Alt+]` are never bound: they send
  `ESC [` and `ESC ]`, the bytes that start CSI and OSC escape
  sequences, so a terminal cannot tell them from real sequences.
- **Three-physical-key ceiling.** No default chord uses more than two
  modifiers plus one primary key.
- **Physical key names and canonical widgets.** Documentation and
  `binds.ini` use physical key names (`Ctrl`, `Alt`, `Shift`, `Enter`,
  `Backspace`, `Delete`, `Tab`, `Escape`, `Space`, `Left`, `Right`,
  `Up`, `Down`, `Home`, `End`, `PageUp`, `PageDown`) and lowercase
  hyphenated widget names.
- **One default map, user-rebindable.** No built-in vi or readline
  modes; users override or unbind keys through the shared Tamlinux
  keyboard action files (`libtam-actions`, contexts `tam-clif.default`,
  `tam-clif.messages`, `tam-clif.view`, `tam-clif.compose`, and
  `tam-clif.prompt`). Run `tam-clif --binds` to print the effective
  bindings as tab-separated records (`context`, `key`, `action`, `title`)
  for `tam-keys`.

## Intentional departures from `aerc`

`tam-clif` adopts `aerc`'s context-aware modal ergonomics and `:`
ex-command line while replacing `aerc` bindings that conflict with the
Tamlinux keybinding standard:

| `aerc` binding | `aerc` action | Why it changes in `tam-clif` | `tam-clif` replacement |
| --- | --- | --- | --- |
| `Ctrl+U` | Half-page up | `Ctrl+U` is universal `update` | `PageUp` / `b` (`Ctrl+U` syncs mailbox) |
| `Ctrl+D` | Half-page down | `Ctrl+D` is universal `close` | `PageDown` / `Space` (`Ctrl+D` closes tab/pane) |
| `Ctrl+J` | Next MIME part | Collides with `Enter` (`0x0A`) on `TERM=linux` | `Alt+J` (alias `]`) |
| `Ctrl+K` | Prev MIME part | `Ctrl+K` is universal `kill-line` | `Alt+K` (alias `[`) |

## Universal `Ctrl` map

All 22 ASCII-clean `Ctrl+<letter>` slots plus `Ctrl+\` follow the
Tamlinux standard verbatim:

| Key | Widget | Behavior in `tam-clif` |
| --- | --- | --- |
| `Ctrl+A` | `select-all` | Select all messages in `[messages]`, or select all text in prompt/compose fields |
| `Ctrl+B` | *(reserved)* | No-op |
| `Ctrl+C` | `copy` | Copy selected text (viewer/prompt/compose), or selected message Subject/`Message-ID` (OSC 52 write + internal clipboard) |
| `Ctrl+D` | `close` | Close active account tab, `[view]` pane, or `[compose]` buffer (prompts if unsaved) |
| `Ctrl+E` | `execute` | Open named-command palette & one-handed chord composer (`Tab` cycles modifiers on `TERM=linux`) |
| `Ctrl+F` | `find` | Incremental search in `[messages]` list, `[view]` body, or folder sidebar |
| `Ctrl+G` | `guidance` | Toggle contextual keybinding guidance overlay |
| `Ctrl+K` | `kill-line` | Clear current prompt / `:` input line; no-op in read-only lists and `[view]` |
| `Ctrl+L` | `clear-screen` | Clear and redraw terminal screen |
| `Ctrl+N` | `new` | Compose a new message (opens `[compose]`) |
| `Ctrl+O` | `open` | Open selected message in `[view]`, or open folder/attachment switcher |
| `Ctrl+P` | `pause` | Suspend `tam-clif` (`SIGTSTP`), restoring `tam_tty` modes cleanly |
| `Ctrl+Q` | `quit` | Quit `tam-clif` (prompts if unsent `[compose]` buffers exist) |
| `Ctrl+R` | `replace` | Find-and-replace in editable fields; no-op in read-only views |
| `Ctrl+S` | `save` | Save part/message in `[view]`; save draft in `[compose]`; no-op in `[messages]` |
| `Ctrl+T` | *(reserved)* | No-op |
| `Ctrl+U` | `update` | Sync/refresh current mailbox and folder list |
| `Ctrl+V` | `paste` | Paste from clipboard into prompt or `[compose]` fields |
| `Ctrl+W` | *(reserved)* | No-op |
| `Ctrl+X` | `cut` | Cut selection in prompt or `[compose]` fields |
| `Ctrl+Y` | `redo` | Redo edit in prompt/`[compose]`, or redo undone Maildir action in `[messages]` |
| `Ctrl+Z` | `undo` | Undo edit in prompt/`[compose]`, or undo last Maildir move/flag action in `[messages]` |
| `Ctrl+\` | `break` | Cancel active prompt, modal, or running background worker (`mbsync`/filter) |

## Context-specific bindings

### `[default]` (global across tabs, sidebar, and panes)

| Key | `TERM=linux` fallback | Widget | Behavior |
| --- | --- | --- | --- |
| `:` | `:` | `command-prompt` | Open the `:` ex-command bar (0.4.2: only `:filter <text>` applies; the full bar arrives in 0.6.2) |
| `Tab` / `Shift+Tab` | `Tab` / `Alt+I` | `focus-next` / `focus-prev` | Cycle focus across all four panes: account tab bar, folder list, message list/view, and status / `:` prompt |
| `Alt+1`–`Alt+9`, `Alt+0` | `Alt+1`–`Alt+9`, `Alt+0` | `tab-1`..`tab-9`, `tab-0` | Switch directly to account tab 1–10 |
| `Alt+P` / `Alt+N` | `Alt+P` / `Alt+N` | `tab-prev` / `tab-next` | Switch to previous / next account tab |
| `Escape` | `Escape` | `cancel-mode` | Close overlay/prompt or clear active search highlight |

### `[messages]` (folder sidebar and message list)

| Key | `TERM=linux` fallback | Widget | Behavior |
| --- | --- | --- | --- |
| `Up` / `Down`, `k` / `j` | same | `line-up` / `line-down` | Move selection up / down one message or folder |
| `PageUp` / `PageDown`, `b` / `Space` | same | `page-up` / `page-down` | Scroll message list up / down one page |
| `Home` / `End`, `G` (last) | same | `buffer-start` / `buffer-end` | Jump to first / last message |
| `/` / `\` | `/` / `\` | `find` / `find-back` | Search messages forward / backward in current folder (`/` aliases `Ctrl+F`) |
| `n` / `N` | `n` / `N` | `find-next` / `find-prev` | Step to next / previous match in the search direction and against it |
| `Enter` | `Enter` | `open-message` | Open selected message in `[view]` (or switch to selected folder) |
| `c` | `c` | `compose` | Compose a new message (alias for `Ctrl+N`) |
| `r` / `R` | `r` / `R` | `reply` / `reply-all` | Reply to sender / reply to all recipients |
| `f` | `f` | `forward` | Forward selected message |
| `e` | `e` | `open-in-editor` / resume | Edit the open draft in `$EDITOR`, or resume the Drafts message under the cursor |
| `p` | `p` | `save-draft` | Save the open draft to Drafts |
| `a` | `a` | `attach-file` / `archive-message` | Attach a file while a draft is open; otherwise archive selected/marked messages |
| `d` | `d` | `detach-file` / `delete-message` | Detach the newest attachment while a draft is open; otherwise trash selected/marked messages (`Delete` is trash only) |
| `v` | `v` | `toggle-mark` | Toggle selection mark on current message for bulk actions |
| `u` | `u` | `toggle-read` | Toggle Seen (`S`) flag on selected/marked messages |
| `*` | `*` | `toggle-flag` | Toggle Flagged (`F`) flag on selected/marked messages |
| `t` | `t` | `toggle-thread` | Collapse or expand the focused message thread |
| `V` | `V` | `cycle-view` | Cycle the virtual mailbox view: all, unread, flagged |
| `g` | `g` | `guidance` | Open or close the guide (also `Ctrl+G`) |
| `q` | `q` | `quit` | Quit `tam-clif` (alias for `Ctrl+Q`) |

In the Folders pane, `/` (`Ctrl+F`) types a folder search-by-name
query instead of a message search (`Enter` applies, `Escape` cancels
typing or clears the filter). Virtual views compose with the 0.4.2
`:filter` view and the 0.4.3 multi-select: `Ctrl+A` marks and bulk
actions (`u`, `*`, `a`, `d`) stay inside the current view. While a
draft is open, plain `a`/`d` are rewritten to attach/detach before
dispatch, so archive/delete wait until the draft closes; `Delete`
still trashes.

### `[view]` (MIME message pager)

| Key | `TERM=linux` fallback | Widget | Behavior |
| --- | --- | --- | --- |
| `Up` / `Down`, `k` / `j` | same | `line-up` / `line-down` | Scroll message body up / down one line |
| `PageUp` / `PageDown`, `b` / `Space` | same | `page-up` / `page-down` | Scroll message body up / down one page |
| `Home` / `End`, `G` (last) | same | `buffer-start` / `buffer-end` | Jump to top / bottom of message |
| `/` / `\`, `n`, `N` | same | `find`, `find-back`, `find-next`, `find-prev` | Search within message body forward / backward and step through matches |
| `J` / `K` | `J` / `K` | `next-message` / `prev-message` | Open next / previous message in the folder |
| `Alt+J` / `Alt+K`, `]` / `[` | same | `next-part` / `prev-part` | Cycle to next / previous MIME part |
| `H` | `H` | `toggle-headers` | Toggle full raw RFC 5322 headers |
| `Enter` | `Enter` | `open-part` | Open or pipe the focused MIME attachment |
| `S` | `S` | `save-part` | Save the focused MIME part or attachment (alias for `Ctrl+S`) |
| `r` / `R` / `f` | same | `reply` / `reply-all` / `forward` | Reply / reply-all / forward current message |
| `e` | `e` | `open-in-editor` / resume | Edit the open draft in `$EDITOR`, or resume this Drafts message |
| `p` | `p` | `save-draft` | Save the open draft to Drafts |
| `a` | `a` | `attach-file` | Attach a file to the open draft (no-op without a draft) |
| `d` | `d` | `detach-file` | Detach the newest attachment from the open draft (no-op without a draft) |
| `g` | `g` | `guidance` | Open or close the guide (also `Ctrl+G`) |
| `q` | `q` | `close` | Close `[view]` and return to `[messages]` (alias for `Ctrl+D`) |

### `[compose]` (header editor, attachments, and `$EDITOR` handoff)

In 0.5.2 the buffer is still modeless: `c` / `r` / `R` / `f` open a
generated draft (reply-all keeps every recipient except self,
forwards carry no threading headers), `e` edits the body in
`$EDITOR` (else `[compose] editor`, else `tam-edit`), `p` saves the
draft to Drafts, and `a`/`d` attach a file or peel the newest one,
all from the list and the pager while a draft is open. `e` with no
open draft resumes a Drafts message instead (`open Drafts`, cursor on
the draft, `e`). `Ctrl+D` discards the buffer, and quitting with an
open draft is still refused. Header-field editing and sending arrive
in 0.5.3; the modal `[compose]` map above (header fields, `Tab`
cycling) stays for the later header editor.

| Key | `TERM=linux` fallback | Widget | Behavior |
| --- | --- | --- | --- |
| `Tab` / `Shift+Tab` | `Tab` / `Alt+I` | `field-next` / `field-prev` | Move between header fields (`To`, `Cc`, `Subject`) and attachment list |
| `e`, `Alt+E` | `e`, `Alt+E` | `open-in-editor` | Suspend `tam_tty` and edit body in `$EDITOR` |
| `a` | `a` | `attach-file` | Open attachment picker to attach a file |
| `d` | `d` | `detach-file` | Remove selected attachment |
| `y` | `y` | `send-message` | Submit message via configured `msmtp`/`sendmail` command |
| `p` | `p` | `save-draft` | Postpone message to Drafts (alias for `Ctrl+S`) |
| `q` | `q` | `close` | Discard/close composer with confirmation (alias for `Ctrl+D`) |

## Attachments and outbound safety (0.5.2)

While a draft is open, `a` opens the shared prompt in attach mode:
type an absolute path or a relative path under the current directory,
`Enter` resolves it (must be an existing regular file) and appends it,
`Escape` cancels. `d` peels the most recently attached file and names
it in the status line, so repeated `d` removes the list newest first.
Both keys work from `[messages]` and `[view]`; with no draft they
keep archive/delete in the list and do nothing in the pager. The
prompt accepts at most 900 bytes of path, and the buffer holds at most
16 attachments of 4 MiB each and 5 MiB total. Outbound basenames may
contain shell metacharacters because the file is opened, not shelled;
CR, LF, NUL, other control bytes and `/` are refused, as are `.` and
`..`. Drafts store the list as repeated
`X-Tam-Clif-Attachment:` headers, and rendering strips CR/LF/NUL from
every header value and folds long lines at whitespace. Reserved `Alt`
bindings stay free; `binds.ini` remains unprobed until P6.

### Prompt and `:` ex-command bar (all text-input fields)

Text inputs (`:` ex-command bar, `/` search bar, `[compose]` header
fields) follow the universal editing bindings from
`tam-idol/keys/keybindings.md`:

| Action | Graphical primary | `TERM=linux` / compact fallback | Widget |
| --- | --- | --- | --- |
| Move char | `Left` / `Right` | `Left` / `Right` | `char-left` / `char-right` |
| Move word | `Ctrl+Left` / `Ctrl+Right` | `Alt+,` / `Alt+.` | `word-left` / `word-right` |
| Move line | `Home` / `End` | `Home` / `End` | `line-start` / `line-end` |
| Move buffer | `Ctrl+Home` / `Ctrl+End` | `Alt+<` / `Alt+>` | `buffer-start` / `buffer-end` |
| Delete char | `Backspace` / `Delete` | `Backspace` / `Delete` | `delete-char-left` / `delete-char-right` |
| Delete word | `Ctrl+Backspace` / `Ctrl+Delete` | `Alt+Backspace` / `Alt+D` | `delete-word-left` / `delete-word-right` |
| History / complete | `Up` / `Down`, `Tab` / `Shift+Tab` | `Up` / `Down`, `Tab` / `Alt+I` | `history-prev` / `history-next`, `complete-next` / `complete-prev` |
| Mark selection | `Shift+Left` / `Shift+Right` | `Alt+M` then navigation | `select-char-left` / `select-char-right` / `toggle-mark` |
| Submit / cancel | `Enter` / `Escape` | `Enter` / `Escape` | `accept-line` / `cancel-mode` |

## Planned `binds.ini` format

User overrides live in `$XDG_CONFIG_HOME/tamlinux/tam-clif/binds.ini`
using `tam_ini` sections matching each context. `Meta+` chords are
rejected on load:

```ini
[default]
Ctrl+PageUp = tab-prev
Ctrl+PageDown = tab-next

[messages]
F5 = update
q = unbind

[view]
] = next-part
[ = prev-part

[compose]
Alt+E = open-in-editor
```
