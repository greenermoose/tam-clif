# Ideas from Andrew Messages / AMS
## What it is
- **What it is:** Multimedia mail+bboards before MIME: drawings, spreadsheets, raster images, animations, equations in messages; distributed AMS over AFS; multiple interfaces incl. Messages GUI; Advisor help system.
- **Principal developer:** Nathaniel S. Borenstein (Messages author/system designer); Craig F. Everhart, Jonathan Rosenberg, Adam Stoller (AMS architecture); IBM-CMU Information Technology Center.
- **Language:** C (Andrew Toolkit era; not verified from primary source - flagged). **Licence:** Uncertain - not verified - flagged.
- **Status:** Historical research system. **Platform:** IBM RT, DEC MicroVAX, Sun, IBM PC, Macintosh, VAX Unix/VMS per CMU report.
- **Source:** No public repo found
- **Catalogue category:** `historical` (see `linux-email-programs-research-2026-12-19.md`, § Historical / influential).

## Ideas worth taking
### 1. Multimedia mail+bboards before MIME: drawings, spreadsheets, raster images, animations, eq… — `consider`
- Multimedia mail+bboards before MIME: drawings, spreadsheets, raster images, animations, equations in messages.
- Verdict reason: as a historical lesson only; revival or compatibility is not proposed.
### 2. Distributed AMS over AFS — `consider`
- distributed AMS over AFS.
### 3. Multiple interfaces incl. Messages GUI — `consider`
- multiple interfaces incl. Messages GUI.
### 4. Advisor help system — `consider`
- Advisor help system.
### 5. Tamlinux relevance — `consider`
- Rich-media messages + bboards unified; user-tested UI evolution; caution: custom formats lost to MIME standardisation. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 6. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Andrew Messages / AMS** — rich structured mail with custom formats that lost to MIME: interoperability beats expressiveness.

## Relationship to tam-clif phases
- PH03 (MIME/filters, done) — external `[filters]` pipeline with bounds is the settled shape.
- PH06 (async, ex-commands, binds.ini, help bar, planned) — main home for UI/command ideas.

## Things to avoid
- **Reviving or cloning it — `reject`.** Historical programs are evidence for design lessons, not candidates to resurrect or keep compatible with.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source: No public repo found (no public repository recorded in the catalogue; verify before relying on any detail).
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: Andrew Messages / AMS).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Historical / influential.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial verification: language and licence not primary-verified. No-repo: CMU/Andrew distribution historically; no public repo verified in this slice.
