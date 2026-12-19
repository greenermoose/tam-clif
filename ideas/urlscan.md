# Ideas from urlscan
## What it is
- **What it is:** Decode quoted-printable/base64 before URL extraction; show URL with message context; queue multiple; copy to clipboard; --run-safe with {} placeholder or pipe instead of shell interpolation; scan List-*/Archived-At headers; -n plain list for scripts.
- **Principal developer:** Scott Hansen (maintainer); Daniel Burrows (original author).
- **Language:** Python (urwid). **Licence:** GPL-2.0.
- **Status:** Active. **Platform:** Linux; Unix; macOS.
- **Source:** <https://github.com/firecat53/urlscan>
- **Catalogue category:** `maildir-tools-addressbook` (see `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book).

## Ideas worth taking
### 1. Decode quoted-printable/base64 before URL extraction — `consider`
- Decode quoted-printable/base64 before URL extraction.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Show URL with message context — `consider`
- show URL with message context.
### 3. Queue multiple — `consider`
- queue multiple.
### 4. Copy to clipboard — `consider`
- copy to clipboard.
### 5. --run-safe with {} placeholder or pipe instead of shell interpolation — `consider`
- --run-safe with {} placeholder or pipe instead of shell interpolation.
### 6. Scan List-*/Archived-At headers — `consider`
- scan List-*/Archived-At headers.
### 7. -n plain list for scripts — `consider`
- -n plain list for scripts.
### 8. Tamlinux relevance — `consider`
- Model link picker: show full URL+context, never auto-open, shell-safe invocation, plain-list mode for Lua/scripts. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 9. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **urlscan**, **urlview**, **extract_url** — decode MIME *before* extracting URLs (quoted-printable/base64 and format=flowed break naive regexes), show each URL with surrounding context, reveal the full unshortened target, edit before open, copy to clipboard (wl-copy), and run handlers via argv/pipe (`--run-safe`) instead of shell interpolation. Never auto-open; never build a shell command string out of a URL from mail.

## Relationship to tam-clif phases
- PH06 (async, ex-commands, binds.ini, help bar, planned) — main home for UI/command ideas.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/firecat53/urlscan>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: urlscan).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Primary repo README opened.
