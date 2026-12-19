# Ideas from MM (Columbia MM)
## What it is
- **What it is:** Command-line (shell-like) interface with TOPS-20 COMND parsing: context-sensitive help, completion, history before Unix norm; message sequences/filtering later echoed in Pine; CCMD parser library.
- **Principal developer:** Original TOPS-20 MM: Stuart McLure Cracraft, Mike McMahon, Mark Crispin; Columbia C version: Chris Maio, Andy Lowry, Melissa Metz, Fuat Baran, Howie Kaye; PI Frank da Cruz.
- **Language:** PDP-10 assembler (original); C (Columbia MM). **Licence:** Uncertain - not verified - flagged.
- **Status:** Historical; Columbia work ceased 2015 per da Cruz page update. **Platform:** TOPS-20 originally; Unix, DOS, VMS for Columbia MM.
- **Source:** No public repo found
- **Catalogue category:** `historical` (see `linux-email-programs-research-2026-12-19.md`, § Historical / influential).

## Ideas worth taking
### 1. Command-line (shell-like) interface with TOPS-20 COMND parsing: context-sensitive help, co… — `consider`
- Command-line (shell-like) interface with TOPS-20 COMND parsing: context-sensitive help, completion, history before Unix norm.
- Verdict reason: as a historical lesson only; revival or compatibility is not proposed.
### 2. Message sequences/filtering later echoed in Pine — `consider`
- message sequences/filtering later echoed in Pine.
### 3. CCMD parser library — `consider`
- CCMD parser library.
### 4. Tamlinux relevance — `consider`
- Completion/help/history in a mail command language; message sequences as named filtered sets; parser library reuse (CCMD). Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 5. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **MM (Columbia MM)** — context-sensitive help, completion, and command history in a mail shell; discoverability ideas Alpine later popularised.

## Relationship to tam-clif phases
- PH03 (MIME/filters, done) — external `[filters]` pipeline with bounds is the settled shape.
- PH06 (async, ex-commands, binds.ini, help bar, planned) — main home for UI/command ideas.

## Things to avoid
- **Reviving or cloning it — `reject`.** Historical programs are evidence for design lessons, not candidates to resurrect or keep compatible with.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source: No public repo found (no public repository recorded in the catalogue; verify before relying on any detail).
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: MM (Columbia MM)).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Historical / influential.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial verification: licence not verified. No-repo: Columbia/Kermit Project tarball distributions; no canonical repo verified.
