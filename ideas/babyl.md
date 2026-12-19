# Ideas from Babyl
## What it is
- **What it is:** Labels/categories attached to messages, surveys by label/string, recursive-edit survey mode like Dired; Babyl file format: dual headers (original + visible), status bits, label list in file header.
- **Principal developer:** Uncertain - MIT ITS/TOPS-20 Emacs community; format section attributed to ECC in one excerpt - flagged.
- **Language:** TECO Emacs Lisp era (language not verified - flagged). **Licence:** Uncertain - not verified - flagged.
- **Status:** Historical system; format legacy in Emacs. **Platform:** ITS/Twenex (TOPS-20)/Tenex originally; format read by GNU Emacs clients.
- **Source:** No public repo found
- **Catalogue category:** `historical` (see `linux-email-programs-research-2026-12-19.md`, § Historical / influential).

## Ideas worth taking
### 1. Labels/categories attached to messages, surveys by label/string, recursive-edit survey mod… — `consider`
- Labels/categories attached to messages, surveys by label/string, recursive-edit survey mode like Dired.
- Verdict reason: as a historical lesson only; revival or compatibility is not proposed.
### 2. Babyl file format: dual headers (original + visible), status bits, label list in file head… — `consider`
- Babyl file format: dual headers (original + visible), status bits, label list in file header.
### 3. Tamlinux relevance — `consider`
- Labels + surveys in 1970s = tags + saved searches; dual-header format preserves original while showing cleaned view. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 4. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Babyl** — MIT ITS/TOPS-20 Emacs mail with labels and survey mode (recursive edit, Dired-style) in the 1970s: tags and mark-then-execute before folders won. Its private format is the anti-lesson Rmail inherited.

## Relationship to tam-clif phases
- PH04 (threading/search, done) — reconcile any new idea against what landed; do not re-propose it.

## Things to avoid
- **Reviving or cloning it — `reject`.** Historical programs are evidence for design lessons, not candidates to resurrect or keep compatible with.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source: No public repo found (no public repository recorded in the catalogue; verify before relying on any detail).
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: Babyl).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Historical / influential.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial verification: developer, language and licence uncertain. No-repo: ITS/TOPS-20 archives (PDP-10 archive babyl.info); format survives in Rmail/Gnus/VM.
