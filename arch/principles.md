# Principles

The rules every tam-clif change follows. A change that breaks one
changes this file first.

## C17 and libtam, nothing else linked

The binary links libc dynamically and libtam statically. `make test`
checks both. No ncurses, terminfo, GLib, OpenSSL, Go runtime or Python
runtime enters the core binary.

## The UI never moves the mail

tam-clif reads local Maildir stores and delegates sync, sending and
credentials to `mbsync`, `msmtp` and `tam-ring`. TLS and protocol
parsers stay in those child processes. See accounts-and-sync.md.

## Slow work never blocks input

Indexing, sync, filters and sends run off the main input and redraw
loop, with deadlines and bounded pipes. The UI stays responsive on a
bare Linux virtual console as well as in a modern terminal.

## Untrusted bytes are bounded

Mail bytes are untrusted input. Reads and derived records are size
bounded; CR, LF and NUL are stripped from outgoing header values;
filenames and paths are validated before atomic writes. Secrets never
appear in argv, logs or world-readable config.

## Strict input

A config file holds only what the user changes. An unknown, repeated
or misspelled key, or a bad value, stops tam-clif with the file and
line. Each phase accepts only the sections it uses.

## One owner per mutable value

Cursor, marks, focus and thread state key off stable Maildir filenames
or Message-ID values, never display row indexes. Background rescans
must not shift a selection.

## Plain output, no surprise writes

Rendering works without color or UTF-8. Output stays readable in a
Linux console. tam-clif writes only what an action is for, and replaces
files atomically.
