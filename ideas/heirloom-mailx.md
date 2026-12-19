# Ideas from Heirloom mailx
## What it is
- **What it is:** Berkeley Mail 8.1 descendant with MIME, IMAP/POP3/SMTP, S/MIME, attachments; bsdcompat mode recreates 1978 UI; POSIX mailx functionality in small C program.
- **Principal developer:** Gunnar Ritter (formerly nail).
- **Language:** C (source header excerpt). **Licence:** BSD-4-Clause (FreeBSD port metadata; UC Regents + Ritter copyrights).
- **Status:** Legacy; packaged (FreeBSD heirloom-mailx) as of 2026-12-19; upstream quiet. **Platform:** Unix-like.
- **Source:** No public repo found
- **Catalogue category:** `historical` (see `linux-email-programs-research-2026-12-19.md`, § Historical / influential).

## Ideas worth taking
### 1. Berkeley Mail 8.1 descendant with MIME, IMAP/POP3/SMTP, S/MIME, attachments — `consider`
- Berkeley Mail 8.1 descendant with MIME, IMAP/POP3/SMTP, S/MIME, attachments.
- Verdict reason: as a historical lesson only; revival or compatibility is not proposed.
### 2. Bsdcompat mode recreates 1978 UI — `consider`
- bsdcompat mode recreates 1978 UI.
### 3. POSIX mailx functionality in small C program — `consider`
- POSIX mailx functionality in small C program.
### 4. Tamlinux relevance — `consider`
- Small single-binary mailx with modern protocols proves rescue-mailer feasibility; compat mode as UI archaeology. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 5. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **UCB Mail / Berkeley Mail**, **BSD mail/mailx**, **Heirloom mailx** — one family tree: origin, living base-system lineage, and the portable branch s-nail descends from. A small always-present mailx is feasible in a base system; Tamlinux's rootstock could carry the equivalent rescue mailer.

## Relationship to tam-clif phases
- PH03 (MIME/filters, done) — external `[filters]` pipeline with bounds is the settled shape.
- PH05 (compose/send, in progress; 0.5.4 msmtp/tam-ring next) — `$EDITOR` handoff, secrets off `argv`.
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.

## Things to avoid
- **Reviving or cloning it — `reject`.** Historical programs are evidence for design lessons, not candidates to resurrect or keep compatible with.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source: No public repo found (no public repository recorded in the catalogue; verify before relying on any detail).
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: Heirloom mailx).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Historical / influential.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial verification: upstream activity not verified; s-nail (slice A) is the living descendant line. No-repo: SourceForge tarballs/homepage (heirloom.sourceforge.net/mailx.html per FreshPorts); no repo URL verified verbatim.
