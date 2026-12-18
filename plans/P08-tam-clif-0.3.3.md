**Status:** Done. 0.3.3 landed on `dev`.

## Goal

Land `tam-clif` 0.3.3, the last P3 milestone in
[plans/P03-mime-and-filters.md](plans/P03-mime-and-filters.md): list MIME
attachments (type/filename/size) in the pager and extract them safely via
atomic, confined writes. This closes P3 so P4 threading can start.

## Success Criteria

- A multipart message with attachments shows a part list with MIME type,
  sanitized filename, and decoded size; parts without a usable filename
  are still listable by type/index.
- Extracting an attachment writes exactly the part's decoded bytes
  atomically inside an explicit destination directory, preserves safe
  names, and refuses traversal, absolute paths, NUL bytes, and shell
  metacharacters before any write.
- Derived render/filter output is never cached as authoritative; raw
  bytes stay the authority per the P3 plan.
- `VERSION` bumps to `0.3.3` with `ROADMAP.md`,
  `plans/P03-mime-and-filters.md` status, and `work/WHATNOW` updated in
  the same change, per roadmap convention.
- Fred tries the build (`sh playpen/try.sh`) before P3 is marked done.

## Approach

Reuse the existing bounded MIME tree and pager leaves rather than adding
a new parser or UI framework. `struct clif_mime_part` already carries
`filename` (parsed in `src/mime.c:parse_disposition`, currently unused
until 0.3.3), `decoded`/`decoded_len`, and `type`/`subtype`;
`struct clif_view` already collects `leaves[]` in `src/view.h`. Add a
small `src/attach.c`/`attach.h` unit for sanitize-plus-write built on the
verified `tam_fs_write_atomic` in `libtam/src/tam_fs.c:165`, mirroring
how 0.3.2 reused `tam_exec` in `src/filter.c`. Keep all new state
ephemeral on `clif_view`/`clif_session`, not in stable-identity
`clif_state`, per `work/WHATNOW` watch-outs. No `binds.ini` (stays
unprobed until P6); bind the save action to an unused plain key checked
against `keys/keybindings.md` and the reserved `Alt+[`/`Alt+]`/VT chords.

## Steps

1. **Attachment model + listing:** add leaf-enumeration helpers exposing
   only parts with a `Content-Disposition: attachment` or non-`text/plain`
   disposition with filename/name parameter; render an attachment list
   (index, `type/subtype`, sanitized display name, `decoded_len`) in the
   pager, reusing the `view.c` line builder and `[view] wrap` path.
2. **Filename sanitizer:** implement `clif_attach_sanitize` — reject NUL,
   `/`, absolute paths, `..` segments, and shell metacharacters
   (`;|&$"'`\(){}<>!*?~#` plus whitespace/control); truncate to
   `CLIF_MIME_PARAM_MAX`-safe length; return a short reason string for
   the status bar. No writes happen on rejection.
3. **Confined atomic extraction:** implement
   `clif_attach_save(part, dirfd/dir-path)` — validate the destination
   stays inside the user-given directory (no `openat`-escape, no
   symlink-to-outside follow), then write via `tam_fs_write_atomic` with
   mode `0600`; surface busy/error status in `filter_status`-style status
   text without blocking the input loop (P6 moves this async; 0.3.3 keeps
   the bounded synchronous write with a size cap).
4. **Pager wiring:** add part-list navigation (reuse `Alt+J`/`Alt+K`,
   `[`/`]` leaf cycling) plus one save action (e.g. `s` if free per
   `keys/keybindings.md`, else nearest free plain key) that prompts for
   the destination directory on the existing `:` prompt line; out-of-scope
   keys and contexts are refused with a status note.
5. **Fixtures + tests:** extend `tests/test_mime.c` (or a new
   `tests/test_attach.c`) with traversal (`../evil`, `/abs`), NUL,
   metacharacter, over-long-name, and no-filename fixtures; assert safe
   names preserved byte-for-byte and unsafe paths refused pre-write; add
   a happy-path round-trip reading back extracted bytes.
6. **Release bookkeeping:** bump `VERSION` to `0.3.3`, flip P3/roadmap
   status for 0.3.3, write `work/W20-attachments` record plus revised
   `work/WHATNOW` (STATE/NEXT/WAITING-FOR-FRED), update `playpen/try.sh`
   if a new demo message is needed.

## Validation Plan

- `make check` (plain) and `make test` (plain + ASan/UBSan) from
  `Makefile:5-6,66-71` — must pass; new tests run under both.
- Focused: `TZ=UTC ./build/tests/test_attach` (or `test_mime`/`test_view`)
  for label/date stability per WHATNOW; adversarial fixtures prove no file
  is created outside the destination dir.
- Manual: `sh playpen/try.sh`, open folder, `Enter` on multipart message,
  check attachment list, save one safe file, attempt one `../` name and
  confirm refusal with status text.
- Highest-risk check: the sanitizer/confined-write fixtures — a pass here
  is the release gate.

## Risks / Open questions

- **Risk:** `struct clif_header` is ~40 KiB (never stack-allocate) and
  `state.h` snapshots are positionally initialized (new fields break
  `-Werror`) — keep attachment state out of `clif_state`.
- **Risk:** `filename` truncates at 127 chars (`mime.h:48`); two distinct
  long names can collide after sanitizing — mitigate by numeric suffixing
  before the atomic write, never by overwriting.
- **Risk:** destination-directory UX (prompt-line input vs. fixed
  `~/Downloads`-style dir) — default to explicit prompt-line directory in
  this slice; no new config keys unless Fred asks.
- **Open question:** None blocking; confirm the chosen save key with Fred
  at review if `s` collides with a P4-planned action.
