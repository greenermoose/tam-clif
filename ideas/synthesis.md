# Synthesis of CLI email client ideas

Gathers the best ideas from the per-project files in this folder and
judges them against tam-clif's constraints (pure C17, `libtam` only,
zero external runtime dependencies, `TERM=linux` parity). This is the
place to start when looking for things to borrow.

## Scope and method

- Surveyed the 19 clients in the [terminalemail.com](https://terminalemail.com/best)
  catalogue as a map, then read each shortlisted project's own site,
  README and manpages.
- **Starter notes only.** Nothing here comes from reading source. Every
  `adopt` is checked against the source (and recorded in `UPSTREAM.md`
  if code is taken) before it lands.
- Versions and facts are as of 2026-11-29. The catalogue site is
  vendor-maintained by Forward Email; verify any claim against the
  project's own docs before acting.
- Existing notes in `aerc.md` (the seed) and `omamail.md` (desktop/AI
  client, out of scope here) are not duplicated.

## Top ideas to act on, by phase

### P2 (Maildir MVP)

- **Local-first, no in-process network.** Every serious C client here
  (mblaze, nmh, S-nail) reads local Maildir/mbox and delegates sync/send
  to external tools. tam-clif already decides this; nothing contradicts it.
  (mblaze, nmh, S-nail)
- **One file per message.** Treating each Maildir file as a plain record
  lets ordinary tools (`grep`, `find`, `git`) work on mail and keeps
  parsers simple. (nmh, mblaze)
- **Stable identity, not row index.** Cursor, marks and collapse state
  must key off stable Maildir filenames or `Message-ID`, so a background
  `mbsync` rescan does not shift selections. (omamail adopt #4; reinforced
  by notmuch/alot's tag model)

### P3 (MIME and filters)

- **External `[filters]` pipeline with bounded timeouts.** Pipe MIME parts
  through `w3m`/`lynx`/colorizers with explicit deadlines and size bounds.
  (aerc, omamail #1/#2)
- **Quoted `%1`-style external command arguments.** nmail's convention of
  substituting an escaped file path into an external command is the kind
  of small, safe interface worth copying. (nmail)
- **Raw-source caching.** Cache the raw sender bytes, not sanitized
  output, so parser fixes apply retroactively. (omamail #2)

### P4 (Threading, search, mutations)

- **Client-side JWZ threading** over `References`/`In-Reply-To`/`Subject`.
  (aerc; mblaze `mthread`)
- **Tag-and-search as the mental model.** notmuch/alot/Sup treat folders as
  saved searches. Even a folder-based client benefits from fast search over
  headers and bodies. (notmuch, alot, Sup)
- **Undoable Maildir flag mutations.** Atomic `rename()` updates with
  undo. (aerc; mblaze `mflag`)

### P5 (Compose and send)

- **`$EDITOR` handoff, not an embedded terminal.** Suspend raw mode, run
  the editor, restore. Simpler and works on `TERM=linux`. (aerc avoid;
  mblaze, meli, nmail all use external editors)
- **Template substitution** (`{{From}}`, `{{Date}}`, `{{Subject}}`).
  (aerc)
- **Secrets never on `argv`.** Pass them via stdin, a password command, or
  `tam-ring`. (omamail #1; nmail, Himalaya, S-nail)
- **Setup wizard for common providers.** nmail's wizard that detects the
  provider from the address and prompts for the rest is a good model for a
  future optional helper. (nmail)

### P6 (Async, ex-commands, keybinds)

- **Context-aware keybindings.** Separate binding tables per mode
  (`[default]`, `[messages]`, `[view]`, `[compose]`) plus one dispatch
  table. (aerc, omamail #3)
- **Intent-based actions.** Name actions (`archive`, `reply`, `compose`),
  not raw key presses. (omamail #3)
- **`:` ex-command bar** with history and tab-completion. (aerc)
- **Per-account tabs.** (aerc, meli, NeoMutt sidebar)
- **On-screen help bar.** Alpine's always-visible command list is the
  single best beginner affordance in this survey. (Alpine)
- **`NO_COLOR` / `TERM=linux` / ascii-only fallback.** meli documents
  ascii-only rendering, `NO_COLOR`, and synchronized output (DEC 2026).
  Worth mirroring for parity. (meli)

### P7 (PGP, patches, hardening)

- **Patch workflow as first-class.** `:pipe git am` / `git apply --check`
  and clean diff viewing. (aerc; meli)
- **PGP via external `gpg`.** Never embed a crypto stack. (aerc, S-nail's
  documented gpg pipe workaround)
- **Adversarial fixtures and benchmarks.** Corpus-driven mail benchmarks
  and CRLF/charset/attachment edge cases. (omamail #5)
- **Bounded parsing.** `MAX_TREE_DEPTH`, size limits, strict header
  validation. (omamail #2)

## Ideas to reject outright

- Embedding TLS/IMAP/SMTP/JMAP inside the TUI binary. (aerc, Himalaya,
  nmail, Matcha, Alpine)
- Embedded terminal emulator (PTY) inside tabs. (aerc, meli)
- `ncurses`/`tcell`/`terminfo` dependency. (NeoMutt, Alpine, nmail,
  Matcha)
- Heavy multi-language runtime (Rust + tokio, Python, Ruby, Go). (Himalaya,
  alot, Sup, meli, Matcha)
- Xapian/notmuch index as a hard dependency of the core binary. (notmuch,
  alot, Sup)
- GUI/bar-widget/AI coupling. (omamail; out of scope)

## Cross-cutting cautions

- **Vendor bias.** terminalemail.com is published by Forward Email and
  features its own client. Cross-check claims against primary sources.
- **Arch packaging.** Only a subset is in the official repos; the rest are
  AUR. tam-clif depends on ecosystem packages only where it must, and
  prefers delegation to tools already in the base install (mbsync, msmtp,
  gpg, w3m).
- **OAuth2 friction.** Most of these clients leave Google and Microsoft
  sign-in to app passwords or an external token helper. tam-clif does the
  same on purpose: `tam-ring authorize` does the browser sign-in once,
  and `tam-ring access` hands tokens to `mbsync` and `msmtp`. See
  `arch/accounts-and-sync.md`.

## Per-project files

- `aerc.md` — seed; do not duplicate.
- `omamail.md` — desktop/AI client; out of scope for CLI, but its
  security/parsing/state ideas apply.
- `mblaze.md`, `neomutt.md`, `mutt.md`, `meli.md`, `alpine.md`,
  `himalaya.md`, `nmail.md`, `notmuch.md`, `alot.md`, `sup.md`,
  `nmh.md`, `s-nail.md`, `matcha.md` — this survey.
