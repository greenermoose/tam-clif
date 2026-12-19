# Ideas from urlview (urlview-ng upstream)
## What it is
- **What it is:** Original curses URL menu from mutt contrib; regex-configurable extraction, edit-before-open, copy via xclip/xsel/wl-copy, non-tty stdout list; ng fork revived Debian packaging with tiny Makefile.
- **Principal developer:** Michael R. Elkins (original); nabijaczleweli (urlview-ng maintainer).
- **Language:** C; C++ parts. **Licence:** GPL-2.0-or-later and 0BSD parts.
- **Status:** Active fork; version 1e in Debian/AUR. **Platform:** Linux; BSD; Unix.
- **Source:** <https://git.sr.ht/~nabijaczleweli/urlview-ng>
- **Catalogue category:** `maildir-tools-addressbook` (see `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book).

## Ideas worth taking
### 1. Original curses URL menu from mutt contrib — `consider`
- Original curses URL menu from mutt contrib.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Regex-configurable extraction, edit-before-open, copy via xclip/xsel/wl-copy, non-tty stdo… — `consider`
- regex-configurable extraction, edit-before-open, copy via xclip/xsel/wl-copy, non-tty stdout list.
### 3. Ng fork revived Debian packaging with tiny Makefile — `consider`
- ng fork revived Debian packaging with tiny Makefile.
### 4. Tamlinux relevance — `consider`
- Wayland clipboard (wl-copy) and edit-before-open are directly relevant; small C picker fits Tamlinux. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 5. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **urlscan**, **urlview**, **extract_url** — decode MIME *before* extracting URLs (quoted-printable/base64 and format=flowed break naive regexes), show each URL with surrounding context, reveal the full unshortened target, edit before open, copy to clipboard (wl-copy), and run handlers via argv/pipe (`--run-safe`) instead of shell interpolation. Never auto-open; never build a shell command string out of a URL from mail.

## Relationship to tam-clif phases
- PH06 (async, ex-commands, binds.ini, help bar, planned) — main home for UI/command ideas.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://git.sr.ht/~nabijaczleweli/urlview-ng>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: urlview (urlview-ng upstream)).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Search sources (sr.ht, Debian, AUR); partial.
