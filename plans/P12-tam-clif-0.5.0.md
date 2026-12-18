**Status:** Done. 0.5.0 landed on `dev`.

## Goal

Land `tam-clif` 0.5.0, the first P5 milestone in
`tam-clif/plans/P05-compose-and-send.md`: in-memory compose buffers
plus template substitution for new, reply, reply-all, forward, and
edit-draft paths, with `[compose]` config keys accepted. No
`$EDITOR` handoff, no Drafts persistence, no sending — those stay in
0.5.1–0.5.3.

## Success Criteria

- `Ctrl+N` opens a compose buffer; reply, reply-all, forward, and
  edit-draft generate correct headers plus quoted body from the
  selected message.
- Template substitution supports exactly `{{From}}`, `{{Date}}`,
  `{{Subject}}`, and quoted body; unknown placeholders are left
  alone or refused, never silently expanded.
- `[compose]` accepts `editor`, `quote_prefix`, `signature_file`,
  `templates_dir` with strict unknown/repeated/bad-value errors
  naming file and line; defaults work with no config file.
- Generated reply headers preserve threading: `In-Reply-To` /
  `References` chain, `Re:` / `Fwd:` added once, reply-all To/Cc
  rules match the P5 spec.
- `VERSION` bumps to `0.5.0` with `ROADMAP.md`, P5 plan status,
  `work/WHATNOW`, and a `work/W26-*` record in the same change.

## Approach

Add a small pure module `src/compose.{h,c}` — buffer plus
header/body generation plus template expansion — with no terminal,
editor, filesystem, or network calls inside it. Wire it to the
existing `clif_session` as ephemeral state (like sidebar/search,
never in `clif_state`, which is positionally initialized under
`-Werror`), and route keys through the existing `src/intent.c`
table with `[messages]` / pager-closed context guards. Reuse
`src/header.c` parsing for source-message fields, `src/config.c`
strict-parse helpers for the four new keys, and the
`struct clif_header`-size discipline (heap-allocated, bounded) from
0.4.2. Editor suspension, atomic Drafts writes, and
`msmtp` / `tam-ring` submission are explicitly out of this slice.

## Steps

1. **Compose model:** new `src/compose.{h,c}` — buffer struct
   (headers, body, quote level, dirty flag, source-message key);
   constructors for new / reply / reply-all / forward / edit-draft;
   `Re:` / `Fwd:` idempotent prefixing; `In-Reply-To` /
   `References` threading linkage; heap-allocated bounded strings
   only.
2. **Template expansion:** `{{From}}`, `{{Date}}`, `{{Subject}}`,
   quoted-body substitution honoring `quote_prefix`; unknown
   `{{...}}` left literal with a status note; NUL bytes rejected;
   over-long template/query inputs refused with bounds from the
   0.4.2 matcher.
3. **Config:** extend `struct clif_config` with `clif_compose_cfg`
   (`editor`, `quote_prefix`, `signature_file`, `templates_dir`);
   strict parse, defaults when absent; no secrets in config or logs.
4. **Intent wiring:** `Ctrl+N` new-compose plus reply / reply-all /
   forward / edit-draft intents through `intent.c` with
   `[messages]` focus and pager-closed guards; refused contexts get
   a status note; no `Meta` or reserved `Alt` chords; no
   `binds.ini` (stays unprobed until P6).
5. **Session hooks:** ephemeral compose buffer on `clif_session`;
   cursor / marks / collapse / thread state untouched; `Ctrl+D` /
   `Ctrl+Q` prompt-if-unsaved behavior stubbed as dirty-flag only
   (real suspend prompt lands in 0.5.1); view resets unchanged.
6. **Fixtures + tests:** new `tests/test_compose.c` — new / reply /
   reply-all / forward header fixtures, `Re:` idempotence,
   `References` chaining, template substitution,
   unknown-placeholder, NUL / over-long, injection-shaped
   `Subject` / `From` values; `TZ=UTC` for date-sensitive tests.
7. **Bookkeeping:** extend `playpen/try.sh` hints for compose
   generation; bump `VERSION` to `0.5.0`; flip P5 / roadmap status
   for 0.5.0; write `work/W26-compose-buffers` plus revised
   `work/WHATNOW` (also correcting the stale "0.4.4 uncommitted"
   handoff line — `e5a78d3` is committed and the tree is clean).

## Validation Plan

- `make check` (plain) and `make test` (plain + ASan/UBSan) — must
  pass; run the sanitizer leg outside the sandbox (sandboxed
  sanitizer binaries abort on `ptrace`, per `work/WHATNOW`
  watch-outs).
- Focused: new `test_compose` plus `test_config` / `test_header` /
  `test_intent` / `test_session` for config-strictness and
  no-regression on stable identity.
- Manual: `sh playpen/try.sh`; `Ctrl+N`, reply / reply-all /
  forward generation, template preview, pager-closed refusal,
  `Ctrl+D` dirty prompt stub.
- Highest-risk check: reply-all To/Cc plus `References` chaining
  fixtures — a pass here is the release gate.

## Risks / Open Questions

- **Risk:** `state.h` snapshots are positionally initialized — keep
  compose buffers on `clif_session`, never in `clif_state`.
- **Risk:** `struct clif_header` is ~40 KiB (never stack-allocate);
  keep template / quote buffers heap-allocated and bounded.
- **Risk:** header injection from untrusted source fields —
  generation must strip or refuse CR / LF / NUL now even though
  full outbound safety is 0.5.2; never write test mail to Fred's
  live store (synthetic fixtures and fake editor / send paths
  only).
- **Open point (carried, not decided here):** `$EDITOR` handoff,
  Drafts persistence, attachment pickers, `msmtp` / `tam-ring`
  submission, sendmail-compat path, and provider capability model
  stay in 0.5.1–0.5.4.
