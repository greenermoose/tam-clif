# Ideas from metamail
## What it is
- **What it is:** Patch any text mailer to handle MIME: mailcap dispatch to external viewers per content type; metasend/mmencode/splitmail tools; shipped alongside MIME RFC drafts.
- **Principal developer:** Nathaniel S. Borenstein (Bellcore).
- **Language:** C (not verified from primary source - flagged). **Licence:** MIT-like Bellcore permission (use/copy/modify/distribute with notice; FreeBSD port lists MIT).
- **Status:** Historical; still packaged in BSD ports with no maintainer per port notice. **Platform:** Unix; DOS port appeared within days per Borenstein interview.
- **Source:** No public repo found
- **Catalogue category:** `historical` (see `linux-email-programs-research-2026-12-19.md`, § Historical / influential).

## Ideas worth taking
### 1. Patch any text mailer to handle MIME: mailcap dispatch to external viewers per content typ… — `consider`
- Patch any text mailer to handle MIME: mailcap dispatch to external viewers per content type.
- Verdict reason: as a historical lesson only; revival or compatibility is not proposed.
### 2. Metasend/mmencode/splitmail tools — `consider`
- metasend/mmencode/splitmail tools.
### 3. Shipped alongside MIME RFC drafts — `consider`
- shipped alongside MIME RFC drafts.
### 4. Tamlinux relevance — `consider`
- mailcap external-handler dispatch is the Tamlinux-friendly pattern: core stays small, viewers are replaceable programs (cf. xdg-open). Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 5. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **metamail** — mailcap dispatch of MIME parts to external viewers: the small-core version of the FLIM/SEMI split, and the ancestor of xdg-open style handler registries.

## Relationship to tam-clif phases
- PH03 (MIME/filters, done) — external `[filters]` pipeline with bounds is the settled shape.
- PH05 (compose/send, in progress; 0.5.4 msmtp/tam-ring next) — `$EDITOR` handoff, secrets off `argv`.
- PH07 (git-patch workflow, planned) — `:pipe git am` pattern, bounded child output.

## Things to avoid
- **Reviving or cloning it — `reject`.** Historical programs are evidence for design lessons, not candidates to resurrect or keep compatible with.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source: No public repo found (no public repository recorded in the catalogue; verify before relying on any detail).
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: metamail).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Historical / influential.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial verification: language not primary-verified. No-repo: Bellcore freely-available distribution; distro ports (FreeBSD metamail) carry patches.
