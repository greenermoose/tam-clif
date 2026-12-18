**Status:** Done. 0.5.1 landed on `dev`.

## Goal

Land `tam-clif` 0.5.1, the next P5 milestone in
`tam-clif/plans/P05-compose-and-send.md`: clean `$EDITOR` handoff plus
Drafts Maildir persistence, including the `edit-draft` path deferred
from 0.5.0. This is item 1 in `work/WHATNOW`'s NEXT; 0.5.0 (compose
buffers, W26) is done and committed on `dev` (`d08603d` filed plans;
tree clean).

## Success Criteria

- `e` in `[compose]` suspends `tam_tty` raw mode, runs `$EDITOR`
  (fallback `tam-edit`) on the draft body, restores the terminal on
  success, failure, and interrupt, and reloads the edited body with
  CR/LF/NUL header discipline intact.
- `p` saves the open draft atomically to the account's
  Drafts Maildir (`Ctrl+S` stays as it was: part save in the pager,
  no-op in the list, per the pinned 0.5.0 intent contract);
  reopening (resume after quit/interrupt, plus `edit-draft` on a
  saved draft) restores headers plus quoted/edited body.
- Quitting with an unsaved dirty draft prompts (keep the current
  refusal as the safe default until the prompt lands); `Ctrl+D`
  still discards only the in-memory buffer.
- `VERSION` bumps to `0.5.1` with `ROADMAP.md`, P5 plan status,
  `work/WHATNOW`, and a `work/W27-*` record in the same change.

## Approach

Add a small persistence sibling (e.g. `src/draft.{h,c}`) for
serialize/parse plus atomic Drafts writes, and a thin editor-handoff
helper in `session.c` that mirrors the existing `Ctrl+P`
suspend/restore path. Keep `src/compose.{h,c}` pure (no terminal,
filesystem, or network calls, per its header contract). Reuse the
`tam_tty` suspend/restore discipline, the `tam_exec`-style child
discipline from the 0.3.2 `[filters]` pipeline for deadlines and
bounded stderr (the editor itself inherits the tty, it is not a piped
filter), the `clif_maildir_*` root-pinning plus `O_NOFOLLOW` and
atomic-write patterns from 0.2.x/0.3.3 for Drafts, and the strict
`[compose]` `editor` key parsing already in `src/config.c`. Resolve
the two open design points this way (assumptions, reversible):
editor command is split on ASCII whitespace into argv with no shell
and secrets never on argv; Drafts is the per-account `Drafts`
Maildir++ folder created on demand, one file per draft named by
Maildir unique-name rules, body stored as a plain RFC 5322 message so
`copy_to_sent` and later `msmtp` stages can reuse it. Wire keys
through the existing `src/intent.c` table with `[compose]` context
guards only: `e`/`Alt+E` open-in-editor, `Ctrl+S`/`p` save-draft,
plus `edit-draft` answering a Drafts cursor row. No `binds.ini`
(stays unprobed until P6), no reserved `Alt` chords, no `Meta`.

## Steps

1. **Editor handoff:** suspend `tam_tty`, spawn `$EDITOR` else
   `tam-edit` on a temp file holding the draft body, restore on every
   exit path; surface a one-line status on editor failure and keep
   the pre-edit buffer intact.
2. **Draft format + persistence:** define serialize/parse for the
   `struct clif_compose` buffer; atomic write into Drafts,
   resume/load by stable Maildir key, `edit-draft` constructor from a
   saved draft.
3. **Session wiring:** ephemeral state stays on `clif_session`
   (never `clif_state`, which is positionally initialized under
   `-Werror`); quit/save/discard prompts keyed off the existing
   `dirty` flag; cursor/marks/collapse/thread state untouched.
4. **Config:** honor the existing `[compose] editor` key with
   `$EDITOR` to config to `tam-edit` precedence; no new secrets in
   config or logs.
5. **Fixtures + tests:** new `tests/test_draft.c` (round-trip,
   interrupted-draft resume, bad-name refusal,
   header-injection-shaped values) plus session key tests for
   `e`/`p`/`Ctrl+S`/quit-prompt using a fake editor script and
   synthetic Maildir stores only — never Fred's live mail.
6. **Bookkeeping:** `playpen/try.sh` editor/draft hints, `VERSION`
   0.5.1, P5/roadmap status flips, `keys/keybindings.md` `[compose]`
   scope note update, `arch/data-structures.md` Drafts section,
   `work/W27-*` plus revised `work/WHATNOW`.

## Validation Plan

- `make check` (plain) and `make test` (plain + ASan/UBSan); run the
  sanitizer leg outside the sandbox (sandboxed sanitizer binaries
  abort on `ptrace`, per WHATNOW watch-outs).
- Focused: new draft/editor tests plus `test_compose` / `test_config`
  / `test_session` for no-regression on stable identity and strict
  config errors naming file and line; `TZ=UTC` for date-sensitive
  fixtures.
- Manual: `sh playpen/try.sh`; open draft, `e` round-trip with fake
  editor, `p` save, quit-resume, `edit-draft` from Drafts, `Ctrl+D`
  discard.
- Highest-risk check: terminal restore on editor failure/interrupt —
  a pass here is the release gate.

## Risks / Open Questions

- **Risk:** terminal left in raw mode on editor crash/signal —
  restore must run on every path, mirroring the `Ctrl+P`
  discipline.
- **Risk:** `struct clif_header` is ~40 KiB, never stack-allocate;
  keep draft/edit buffers heap-allocated and bounded
  (`CLIF_COMPOSE_*_MAX` caps).
- **Risk:** lost drafts or accidental loss on quit — atomic writes
  before any close path; tests use synthetic stores and fake
  `msmtp`/`tam-ring` only.
- **Out of scope:** attachments and outbound sanitizer bounds
  (0.5.2), `msmtp`/`tam-ring` submission (0.5.3), sendmail-compat
  path (0.5.4), provider capability model and setup wizard (P5 open
  points).
