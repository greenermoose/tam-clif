**Status:** Done. 0.5.2 landed on `dev`.

## Goal

Land `tam-clif` 0.5.2, the next P5 milestone in
`tam-clif/plans/P05-compose-and-send.md`: an attachment picker and
detach for the open compose buffer, plus outbound safety for header
values and attachment paths. This is item 1 in `work/WHATNOW`'s NEXT;
0.5.1 (editor handoff, Drafts, W27) is done and committed on `dev`
(`efc3051`).

Fred settled the open detach choice: `d` removes the most recently
attached file and names it, and repeated `d` peels the list from the
newest back.

## Success Criteria

- `a` with a draft open prompts for a path (existing prompt editing),
  resolves it to a canonical absolute path, and appends it to the
  buffer; `d` removes the newest attachment and reports its basename.
  Both work from `[messages]` and `[view]` while a draft is open, and
  `a`/`d` keep archive/delete meanings when no draft is open.
- Attachment paths persist through Drafts as repeated
  `X-Tam-Clif-Attachment:` headers and round-trip render/parse.
- Outbound header values remove CR, LF, and NUL at render time; long
  header lines fold at whitespace and refuse with `E2BIG` only when a
  single unbreakable token exceeds one field (998 bytes).
- Attachment names and stored paths are bounded (16 files, 4 MiB each,
  5 MiB total, path ≤ 900 bytes, basename ≤ 128 bytes) and validated
  before submission; outbound basenames may contain shell
  metacharacters because files are opened, not shelled.
- `VERSION` bumps to `0.5.2` with `ROADMAP.md`, P5 plan status,
  `work/WHATNOW`, and a `work/W28-*` record in the same change.

## Approach

Keep `src/compose.{h,c}` filesystem-free: extend `struct clif_compose`
with a bounded list of canonical absolute paths and pure attach/detach
operations. Put path resolution, existence, regular-file and size
checks in `src/attach.{h,c}`, beside the 0.3.3 inbound sanitizer but
with a separate outbound rule (no shell-metacharacter ban; CR/LF/NUL,
control bytes and `/` still refused). Add `clif_raw_field_at()` so
draft parsing can read repeated headers; `clif_raw_field()` delegates
at index 0, keeping every existing caller unchanged.

The draft format gains repeated `X-Tam-Clif-Attachment:` lines between
the generated headers and the blank separator. Rendering strips
CR/LF/NUL from every header value as a safety net and folds long lines
at spaces or tabs; parsing reuses the same outbound path rule and
refuses more than 16 attachments. Missing attachment files are
accepted when a draft is parsed; existence and total size are checked
again at submission in 0.5.3.

Reuse the existing prompt editor with an attach mode rather than
adding a second input path: the buffer grows to
`CLIF_ATTACH_PATH_MAX + 1`, `Enter` resolves and appends, `Escape`
cancels, and the status line carries an ` attach:` marker so the
layout help can explain the prompt. Rewrite plain `a`/`d` in
`[messages]` to attach/detach only while a draft is open; bind `a`/`d`
in `[view]` with the same draft guard. Archive/delete and the reserved
Alt map stay untouched, and `binds.ini` stays unprobed until P6.

## Steps

1. **Raw fields:** add `clif_raw_field_at()` and tests for repeated
   case-insensitive headers.
2. **Outbound rules:** add `clif_attach_outbound_name()`,
   `clif_attach_path_ok()`, `clif_attach_resolve()` and
   `clif_attach_total()` with the caps above.
3. **Compose list:** extend `struct clif_compose` and add pure
   `clif_compose_attach()` / `clif_compose_detach()`; free paths with
   the buffer.
4. **Draft format:** render repeated attachment headers, strip
   CR/LF/NUL and fold long lines; parse attachments with the bounds
   and path rule.
5. **Session wiring:** attach prompt, draft-aware `a`/`d` dispatch,
   detach status naming the removed file, and prompt help text.
6. **Fixtures + tests:** compose attach/detach and caps, outbound
   helpers on synthetic files, draft round-trip with repeated headers
   and folding/refusals, and session key flows through list, prompt,
   detach and the pager — synthetic Maildir stores and fake tools
   only, never Fred's live mail.
7. **Bookkeeping:** `playpen/try.sh` attachment hints, `VERSION`
   0.5.2, roadmap/P5 status flips, `keys/keybindings.md` scope notes,
   `arch/data-structures.md` attachment section, `work/W28-*` plus
   revised `work/WHATNOW`.

## Validation Plan

- `make check` (plain) and `make test` (plain + ASan/UBSan); run the
  sanitizer leg outside the sandbox (sandboxed sanitizer binaries
  abort on `ptrace`, per WHATNOW watch-outs).
- Focused: new compose/attach/draft coverage plus `test_raw`,
  `test_intent`, `test_layout` and `test_session` for repeated
  headers, context guards, prompt help and no-regression on archive
  and delete.
- Manual: `sh playpen/try.sh`; open a draft, `a` a synthetic file,
  `d` to peel it, save to Drafts, restart and resume with the
  attachment intact.
- Highest-risk check: a header value with CR/LF never splits into a
  new header, and a path that is relative, a directory, missing, or
  over the size cap never reaches the buffer.

## Risks / Open Questions

- **Risk:** unbounded prompt input or path growth; the input buffer
  and stored path are both capped before any copy.
- **Risk:** `struct clif_header` is ~40 KiB, never stack-allocate;
  compose lists stay on the heap and bounded by `CLIF_ATTACH_MAX`.
- **Risk:** dropping archive/delete while a draft is open surprises
  the list user; the rewrite happens only with an open draft and the
  help line says `a` attaches then.
- **Out of scope:** reading attachment bytes and MIME-encoding them
  at send time, plus existence/size revalidation, land with
  submission in 0.5.3; sendmail-compat path in 0.5.4.
