# Ideas from MH (original)
## What it is
- **What it is:** Each mail operation is a separate Unix command (inc/scan/show/repl/forw/pick/refile); one message per file; sequences; current folder/message state in profile; compose with any editor.
- **Principal developer:** Bruce S. Borden (implementation); R. Stockton Gaines and Norman Z. Shapiro (design) at RAND; later Marshall T. Rose and John L. Romine at UC Irvine.
- **Language:** C (language not verified from primary source in this slice - flagged). **Licence:** Public domain (RAND declaration per MH papers).
- **Status:** Historical; last original MH release line ended in 1990s per secondary source; nmh continues (slice A). **Platform:** Unix/BSD.
- **Source:** No public repo found
- **Catalogue category:** `historical` (see `linux-email-programs-research-2026-12-19.md`, § Historical / influential).

## Ideas worth taking
### 1. Each mail operation is a separate Unix command (inc/scan/show/repl/forw/pick/refile) — `consider`
- Each mail operation is a separate Unix command (inc/scan/show/repl/forw/pick/refile).
- Verdict reason: as a historical lesson only; revival or compatibility is not proposed.
### 2. One message per file — `consider`
- one message per file.
### 3. Sequences — `consider`
- sequences.
### 4. Current folder/message state in profile — `consider`
- current folder/message state in profile.
### 5. Compose with any editor — `consider`
- compose with any editor.
### 6. Tamlinux relevance — `consider`
- Foundational Tamlinux lesson: small composable commands + plain files + shell as UI; sequences/pick as query language. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 7. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **MH (original)** — file-per-message folders and one command per job, from RAND and UC Irvine; nmh is the living descendant. The idea that a mailbox is a directory of plain files still underpins Maildir practice.

## Relationship to tam-clif phases
- PH04 (threading/search, done) — reconcile any new idea against what landed; do not re-propose it.
- PH05 (compose/send, in progress; 0.5.4 msmtp/tam-ring next) — `$EDITOR` handoff, secrets off `argv`.

## Things to avoid
- **Reviving or cloning it — `reject`.** Historical programs are evidence for design lessons, not candidates to resurrect or keep compatible with.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source: No public repo found (no public repository recorded in the catalogue; verify before relying on any detail).
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: MH (original)).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Historical / influential.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial verification: language not primary-verified; no-repo explanation above. No-repo: historical RAND/UCI distribution and BSD contrib copies; successor nmh is slice A, not original MH repo.
