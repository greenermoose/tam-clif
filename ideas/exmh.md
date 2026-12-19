# Ideas from exmh
## What it is
- **What it is:** Graphical MH front end in Tcl/Tk: nested folders, background inc, MIME via metamail, PGP, pick dialog, faces, pre-sorting (slocal), HTML docs inside app.
- **Principal developer:** Brent Welch (Xerox PARC; original version by Ed Oskiewicz per source header).
- **Language:** Tcl/Tk (plus Perl/sh helpers per Debian sloc). **Licence:** Uncertain - Xerox/Sun/Welch copyrights in header; licence text not verified - flagged.
- **Status:** Historical/legacy; SourceForge-hosted; activity as of 2026-12-19 not verified. **Platform:** X11 Unix (requires MH/nmh, Tcl/Tk).
- **Source:** <http://sourceforge.net/projects/exmh/>
- **Catalogue category:** `historical` (see `linux-email-programs-research-2026-12-19.md`, § Historical / influential).

## Ideas worth taking
### 1. Graphical MH front end in Tcl/Tk: nested folders, background inc, MIME via metamail, PGP, … — `consider`
- Graphical MH front end in Tcl/Tk: nested folders, background inc, MIME via metamail, PGP, pick dialog, faces, pre-sorting (slocal), HTML docs inside app.
- Verdict reason: as a historical lesson only; revival or compatibility is not proposed.
### 2. Tamlinux relevance — `consider`
- Scripted GUI over CLI core (MH) with background processing; customisation via Tcl hooks - Lua analogue. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 3. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **exmh** and **xmh** — graphical faces over MH commands; exmh's Tcl hooks and background inc are early "thin front end, scriptable" evidence.

## Relationship to tam-clif phases
- PH03 (MIME/filters, done) — external `[filters]` pipeline with bounds is the settled shape.
- PH07 (PGP via external `gpg`, planned) — never embed a crypto stack.

## Things to avoid
- **Reviving or cloning it — `reject`.** Historical programs are evidence for design lessons, not candidates to resurrect or keep compatible with.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <http://sourceforge.net/projects/exmh/>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: exmh).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Historical / influential.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial verification: licence and current status not verified.
