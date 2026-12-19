# Ideas from UCB Mail / Berkeley Mail
## What it is
- **What it is:** Aliases/distribution lists, forwarding, multiple mailboxes; tilde escapes in compose; ed-like message addressing that became POSIX mailx syntax; delivermail split UA from transport.
- **Principal developer:** Kurt Shoens (UCB).
- **Language:** C (def.h source excerpt). **Licence:** BSD (Regents of University of California copyright in source header).
- **Status:** Historical origin; lineage lives in BSD mail/mailx, Heirloom mailx and s-nail (slice A). **Platform:** BSD Unix.
- **Source:** No public repo found
- **Catalogue category:** `historical` (see `linux-email-programs-research-2026-12-19.md`, § Historical / influential).

## Ideas worth taking
### 1. Aliases/distribution lists, forwarding, multiple mailboxes — `consider`
- Aliases/distribution lists, forwarding, multiple mailboxes.
- Verdict reason: as a historical lesson only; revival or compatibility is not proposed.
### 2. Tilde escapes in compose — `consider`
- tilde escapes in compose.
### 3. Ed-like message addressing that became POSIX mailx syntax — `consider`
- ed-like message addressing that became POSIX mailx syntax.
### 4. Delivermail split UA from transport — `consider`
- delivermail split UA from transport.
### 5. Tamlinux relevance — `consider`
- Tilde escapes and message-list syntax as tiny composable language; UA/MTA split. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 6. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **UCB Mail / Berkeley Mail**, **BSD mail/mailx**, **Heirloom mailx** — one family tree: origin, living base-system lineage, and the portable branch s-nail descends from. A small always-present mailx is feasible in a base system; Tamlinux's rootstock could carry the equivalent rescue mailer.

## Relationship to tam-clif phases
- PH05 (compose/send, in progress; 0.5.4 msmtp/tam-ring next) — `$EDITOR` handoff, secrets off `argv`.
- No current phase — address-book/calendar federation is an open question in the research report, not PH05–PH07 scope by default.

## Things to avoid
- **Reviving or cloning it — `reject`.** Historical programs are evidence for design lessons, not candidates to resurrect or keep compatible with.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source: No public repo found (no public repository recorded in the catalogue; verify before relying on any detail).
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: UCB Mail / Berkeley Mail).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Historical / influential.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial verification: licence clause count not verified. No-repo: BSD source-tree archives (TUHS 2.11BSD/4.3BSD ucb/Mail); modern descendants in BSD repos (see BSD mail/mailx row).
