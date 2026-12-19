# Ideas from maildir-tools (formerly maildir-utils; requested as mdir-utils/md)
## What it is
- **What it is:** Three primitives (list folders; list messages; show message) with format strings incl. #{from.name}/#{from.email}; read-only console client as proof the primitives suffice.
- **Principal developer:** Steve Kemp (skx).
- **Language:** Go. **Licence:** GPL-2.0.
- **Status:** Archived on GitHub. **Platform:** Linux; Unix (Go).
- **Source:** <https://github.com/skx/maildir-utils>
- **Catalogue category:** `maildir-tools-addressbook` (see `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book).

## Ideas worth taking
### 1. Three primitives (list folders — `consider`
- Three primitives (list folders.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. List messages — `consider`
- list messages.
### 3. Show message) with format strings incl. #{from.name}/#{from.email} — `consider`
- show message) with format strings incl. #{from.name}/#{from.email}.
### 4. Read-only console client as proof the primitives suffice — `consider`
- read-only console client as proof the primitives suffice.
### 5. Tamlinux relevance — `consider`
- Format-string listing is a cheap, Lua-friendly seam; read-only-first is a safe default for old mail. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 6. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **maildir-tools** (formerly maildir-utils) — three format-string primitives (folders/messages/message) with a read-only client built on them; `#{from.name}`-style formatting as a seam. Archived; see the naming caveat in Methodology.

## Relationship to tam-clif phases
- PH06/PH07 at earliest — no landed phase claims this idea; treat as `consider` until a plan names it.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/skx/maildir-utils>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: maildir-tools (formerly maildir-utils; requested as mdir-utils/md)).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial: no distinct 'mdir-utils (md)' project found in search; skx repo redirects maildir-utils->maildir-tools and is archived; identity with requested name unconfirmed.
