# Ideas from xmh
## What it is
- **What it is:** First graphical MH interface: folder/message/compose panes, action procedures, accelerator/button customisation via X resources; all mail ops delegated to MH commands.
- **Principal developer:** Uncertain - MIT X Consortium Athena clients era; principal developer not verified - flagged.
- **Language:** C with X Toolkit/Athena widgets (inferred from man page - flagged). **Licence:** Uncertain - likely X11/MIT-style, not verified - flagged.
- **Status:** Historical. **Platform:** X11 Unix.
- **Source:** No public repo found
- **Catalogue category:** `historical` (see `linux-email-programs-research-2026-12-19.md`, § Historical / influential).

## Ideas worth taking
### 1. First graphical MH interface: folder/message/compose panes, action procedures, accelerator… — `consider`
- First graphical MH interface: folder/message/compose panes, action procedures, accelerator/button customisation via X resources.
- Verdict reason: as a historical lesson only; revival or compatibility is not proposed.
### 2. All mail ops delegated to MH commands — `consider`
- all mail ops delegated to MH commands.
### 3. Tamlinux relevance — `consider`
- Resource-file UI customisation and action-procedure model; three-pane layout origin for MH GUIs. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 4. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **exmh** and **xmh** — graphical faces over MH commands; exmh's Tcl hooks and background inc are early "thin front end, scriptable" evidence.

## Relationship to tam-clif phases
- PH05 (compose/send, in progress; 0.5.4 msmtp/tam-ring next) — `$EDITOR` handoff, secrets off `argv`.

## Things to avoid
- **Reviving or cloning it — `reject`.** Historical programs are evidence for design lessons, not candidates to resurrect or keep compatible with.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source: No public repo found (no public repository recorded in the catalogue; verify before relying on any detail).
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: xmh).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Historical / influential.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial verification: developer, language and licence not primary-verified. No-repo: X11 contrib/man-page distributions; no canonical repo verified in this slice.
