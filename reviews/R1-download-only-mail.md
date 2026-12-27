# R1: download-only mail

- **Date:** 2026-12-26
- **Reviewer:** Claude Code 2.1.358, claude-sonnet-5-6
- **Revision:** `891c13a` (0.6.0)
- **Scope:** `examples/`, `src/fetch.c`, `src/sync.c`, the reload after a
  download, filters in the background, and how server folder names reach
  the disk and the screen. Not looked at: composing, sending, attachments.
  `tests/mail-server` is never installed and was only checked to listen on
  127.0.0.1 alone.

## Summary

No finding that needs a change. The setup only pulls mail. `mbsync` 1.5.1
refuses folder names that would leave the mail folder, and `tam-clif`
replaces control characters in names before drawing them.

## Findings

None.

## What was checked

- `make check` and `make sanitize` with `mbsync` 1.5.1 (the signed Arch
  package, unpacked and not installed). `tests/sync.sh` shows the server
  is told to change nothing and server deletions erase no local mail.
- A stand-in server offered names with `..`, a leading `/`, a `/` under
  another delimiter and a leading dot. `mbsync` refused or skipped each,
  and nothing appeared outside the mail folder. A name with an escape
  character became a folder with that name; `folder_label` draws it as `?`.
- With umask 022, `mbsync` made the mail folders mode 0700.
- The background download gets its own session, no terminal and no
  `GPG_TTY`; the account name cannot be taken for an `mbsync` option.
- Records and settings are written privately, and server text in them is
  cut to printable ASCII.

## Limits

No real account, TLS server or gpg pinentry, the Linux console or a musl
system. Certificate checking is left to `mbsync` and was not tested here.
A download started by `Ctrl+U` runs to its end if `tam-clif` is killed by
a signal, as W38 records. An AI reviewed code an AI wrote, so this is not
a human audit.
