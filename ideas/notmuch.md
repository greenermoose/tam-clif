# Ideas from notmuch

## What it is

- **What it is:** A C library and CLI that indexes a Maildir with Xapian
  and provides fast global search and arbitrary tags. It is "not much of
  an email program": no POP/IMAP, no sending, no composer.
- **Developers:** Carl Worth and the notmuch community.
- **License:** GPL-3.0.
- **Language:** C (with Xapian dependency).
- **Version:** 0.40 (Arch package).
- **Source:** <https://notmuchmail.org>.
- **Arch:** official package (`notmuch`).

## Ideas worth taking

### 1. Tags instead of folders — `consider`
- Treating mailboxes as saved searches over tags is the strongest idea in
  this survey. tam-clif's `:filter`/`:query` can approximate it over
  Maildir without an index.
- Maps to P4.

### 2. Stable message identity and thread reconstruction — `adopt`
- notmuch's `Message-ID`/`References` threading is the same JWZ approach
  tam-clif plans.
- Maps to P4.

### 3. Separation of indexer from UI — `adopt`
- notmuch (indexer) and its frontends (Emacs, alot, aerc) are separate.
  tam-clif should remain a pure UI over Maildir and let notmuch be an
  optional external tool.
- Maps to P1/P2.

### 4. Library interface for integration — `consider`
- A C library API is the right shape if tam-clif ever wants optional
  notmuch support; keep it behind a build flag or external call.

## Things to avoid

- **Xapian as a hard dependency.** It is a large C++ library; embedding
  it violates the constraint. Keep notmuch optional and external.
- **No sending/receiving.** notmuch is an indexer, not a MUA; do not
  build tam-clif on top of it exclusively.

## Where to look

- `notmuchmail.org` (getting started, frontends list).
- `notmuch(1)`, `notmuch-search(1)`, `notmuch-tag(1)`.
- `lib/notmuch.h` for the library API.

## Notes

Starter notes from the project site and docs; not source-reviewed. Verify
before acting.

## Catalogue cross-check (2026-12-19)

- **Catalogue category:** search-index-tag; detailed entry in `linux-email-programs-research-2026-12-19.md`.
- **Principal developer:** Carl Worth and many others.
- **Language(s):** C; C++; Python bindings. **Licence:** GPL-3.0-or-later. **Status:** Active/maintained as of 2026-12-19 (distro packages in 2026). **Platform:** Linux/Unix-like.
- **Source:** <https://git.notmuchmail.org/git/notmuch>
- **Interesting ideas (catalogue):** Thread-based index/search/tagging over maildir/MH; tags replace folders; query language; library + CLI + hooks; Xapian does search heavy lifting; no receive/send/UI by design.
- **Tamlinux relevance (catalogue):** Core model for Tamlinux mail: small indexer library other tools compose around; visible tags; search-first not folder-first.
- **Verification:** Partial: exact language mix not fully verified from primary source; performance claims are upstream claims, not run-tested. Upgraded 2026-12-19 by cross-checking the existing notes above against the catalogue and research report; an `adopt` here still requires a source check before code lands (see README-ideas).
- **Research summary:** one Maildir pool, Xapian index, tags and fielded queries (`from:`/`tag:`/`date:`) instead of folders; CLI plus library plus hooks, with alot/aerc/Emacs/mu4e as replaceable front ends. The mail files are the truth; the index is a rebuildable cache. Backup means backing up mail, not the index.
