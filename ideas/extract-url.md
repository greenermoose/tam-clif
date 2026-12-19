# Ideas from extract_url
## What it is
- **What it is:** Correctly decodes MIME/format=flowed (incl. delsp) and quoted-printable before extracting; rejoins line-broken URLs; sanitises URLs against shell breakout; pre-parser for urlview or standalone curses UI.
- **Principal developer:** Kyle Wheeler.
- **Language:** Perl. **Licence:** BSD-2-Clause (FreeBSD port).
- **Status:** Old; 1.6.2 packaged. **Platform:** Linux; Unix; macOS.
- **Source:** <https://github.com/m3m0ryh0l3/extracturl>
- **Catalogue category:** `maildir-tools-addressbook` (see `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book).

## Ideas worth taking
### 1. Correctly decodes MIME/format=flowed (incl. delsp) and quoted-printable before extracting — `consider`
- Correctly decodes MIME/format=flowed (incl. delsp) and quoted-printable before extracting.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Rejoins line-broken URLs — `consider`
- rejoins line-broken URLs.
### 3. Sanitises URLs against shell breakout — `consider`
- sanitises URLs against shell breakout.
### 4. Pre-parser for urlview or standalone curses UI — `consider`
- pre-parser for urlview or standalone curses UI.
### 5. Tamlinux relevance — `consider`
- Lesson: URL extraction on raw encoded mail is wrong; decode first, then sanitise for shell. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 6. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **urlscan**, **urlview**, **extract_url** — decode MIME *before* extracting URLs (quoted-printable/base64 and format=flowed break naive regexes), show each URL with surrounding context, reveal the full unshortened target, edit before open, copy to clipboard (wl-copy), and run handlers via argv/pipe (`--run-safe`) instead of shell interpolation. Never auto-open; never build a shell command string out of a URL from mail.

## Relationship to tam-clif phases
- PH03 (MIME/filters, done) — external `[filters]` pipeline with bounds is the settled shape.
- PH06 (async, ex-commands, binds.ini, help bar, planned) — main home for UI/command ideas.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/m3m0ryh0l3/extracturl>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: extract_url).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Search sources; distinct from urlview/urlscan as decode-first pre-parser; partial.
