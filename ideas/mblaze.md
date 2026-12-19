# Ideas from mblaze

## What it is

- **What it is:** A set of small, composable Unix utilities for reading,
  searching, threading and composing mail stored in Maildir folders. No
  full-screen UI; each command does one job and is combined in pipes.
- **Developers:** Leah Neukirchen.
- **License:** CC0 1.0 (public domain) with tiny MIT-licensed pieces.
- **Language:** Portable C, POSIX only (one tiny Linux-only optimization),
  depending on `iconv(3)`.
- **Version:** 1.4 (2026-06-03).
- **Source:** <https://github.com/leahneukirchen/mblaze>.
- **Arch:** AUR only (`mblaze`); no official package.

## Ideas worth taking

### 1. "One file per message" as the storage assumption — `adopt`
- Maildir files are plain records; every tool in the chain operates on
  paths. This keeps parsers simple and lets `grep`, `find`, `git` work on
  mail directly.
- Maps to P2 and P4.

### 2. Composable command families — `consider`
- `mlist`, `mscan`, `mshow`, `mthread`, `mpick`, `msort`, `mflag`,
  `mcom`, `mrep`, `mfwd`, `mless`. A TUI need not expose all of them,
  but the split between listing, rendering, threading, filtering and
  mutation is a clean internal decomposition.
- Maps to P2/P4/P5.

### 3. Sequences as newline-delimited file lists — `consider`
- Saving a working set of messages as a file of paths (with indentation
  for threading) is a simple, scriptable way to persist a selection.
  tam-clif could reuse this for `:pipe` and multi-select export.
- Maps to P4/P7.

### 4. External `$EDITOR` / `$PAGER` handoff — `adopt`
- `mcom`/`mrep` hand composition to `$EDITOR`; `mless` wraps `less`.
  Confirms the suspend-raw-mode approach for `TERM=linux`.
- Maps to P5.

### 5. Minimal dependency discipline — `adopt`
- C + POSIX + `iconv`, no external libraries. This is the closest
  existing project to tam-clif's own constraint and a useful reference
  for what is achievable.
- Maps to P1.

## Things to avoid

- **No network at all.** mblaze has no IMAP/SMTP; it relies on mbsync
  and msmtp. tam-clif already delegates these, so this is a feature, not
  a gap, but a user expecting a self-contained client will be surprised.
- **Not 100% RFC-conforming.** The README says so explicitly; tam-clif's
  parser must be stricter for hostile input.
- **`mless` as the UI.** A pager is not a multi-pane client; do not let
  the "mless experience" substitute for the TUI.

## Where to look

- `blaze822.c`/`blaze822.h` — Maildir + RFC 5322/2047 parsing.
- `mthread.c` — threading over sequences.
- `mshow.c` — MIME part rendering and filter pipe.
- `mflag.c` — Maildir flag mutations.
- Man pages `mblaze(7)`, `mshow(1)`, `mthread(1)`.

## Notes

Starter notes from the README and manpages; not source-reviewed. Verify
before acting.

## Catalogue cross-check (2026-12-19)

- **Catalogue category:** maildir-tools-addressbook; detailed entry in `linux-email-programs-research-2026-12-19.md`.
- **Principal developer:** Leah Neukirchen.
- **Language(s):** C; shell. **Licence:** Public domain (CC0 waiver in README). **Status:** Active; 1.4 in pkgsrc 2026 (partial date check). **Platform:** Linux; BSD; macOS/Unix.
- **Source:** <https://github.com/leahneukirchen/mblaze>
- **Interesting ideas (catalogue):** MH-style one-job tools over Maildir with no cache/database; sequences as newline lists of files; current message as symlink; mshow MIME render/extract; mpick filter language; mthread; pipe composition.
- **Tamlinux relevance (catalogue):** Closest model for a small Tamlinux mail toolset: files+sequences, no index to corrupt, scriptable primitives under a TUI.
- **Verification:** Primary repo README opened 2026-12-19; nothing run-tested. Upgraded 2026-12-19 by cross-checking the existing notes above against the catalogue and research report; an `adopt` here still requires a source check before code lands (see README-ideas).
- **Research summary:** the reference design: MH-inspired one-job C tools (mlist/mscan/mshow/mthread/mpick/mcom), no cache or database, sequences as newline-separated file lists, current message as a symlink, explicit arguments for scripting versus defaults interactively.
