# P3: MIME viewer and filter pipeline

- **Status:** in progress (0.3.0–0.3.2 done; 0.3.3 next)
- **Versions:** 0.3.0–0.3.3

## Goal

Read complex multipart emails cleanly and safely.

## Versions

- **0.3.0:**
  - Recursive MIME parser (`multipart/mixed`, `multipart/alternative`,
    `text/plain`, `text/html`, `quoted-printable`, `base64`).
  - Raw-source caching and bounded parsing: retain raw sender bytes,
    enforce `MAX_TREE_DEPTH` and size limits, and never treat derived
    filter output as authoritative. (omamail #2)
  - No built-in HTML engine is assumed; `[filters]` remains the primary
    rendering path.
- **0.3.1:**
  - Embedded scrollable message pager with MIME part cycling (`Alt+J` /
    `Alt+K`, `[` / `]`), raw-header toggle (`H`) and next/previous
    message (`J` / `K`).
  - `[view]` keys (`headers`, `wrap`) are accepted by the strict config
    loader in this version; plain-text rendering is checked on both VT
    and modern terminals.
- **0.3.2:**
  - `aerc`-style `[filters]` pipeline using timeout-bounded `tam_exec`
    (e.g., `text/html` through `w3m`/`lynx`, `text/patch` through a diff
    colorizer).
  - Safe external command quoting: `%1`-style placeholders for filter
    and viewer commands, with the file path escaped so spaces and shell
    metacharacters cannot inject commands. (nmail #2)
  - `[filters]` keys are accepted in this version. Filters run with a
    visible status and a hard deadline; P6 moves them onto the
    non-blocking event loop. Output is byte-capped.
- **0.3.3:**
  - Attachment listing and atomic extraction via `tam_fs_write_atomic`,
    with sanitized filenames and path validation. (omamail #1)
  - Traversal, absolute path, NUL and shell-metacharacter fixtures are
    rejected before a write.

## Acceptance

- **0.3.0:** multipart and nested MIME fixtures parse under the depth and
  size caps without crashing; raw sender bytes remain available after
  decoding.
- **0.3.1:** nested MIME fixtures render cleanly; part cycling, header
  toggle and next/previous message work under ASan/UBSan.
- **0.3.2:** a hanging filter is killed at its deadline and the UI is not
  held past that deadline; a fixture with spaces and shell metacharacters
  in an attachment path cannot inject a command, and output over the cap
  is truncated.
- **0.3.3:** attachment extraction preserves safe filenames and refuses
  unsafe paths. Derived render output is not cached as authoritative.
  Fred tries the build before the phase is done.

## Dependencies

`libtam` (static); optional external filter commands invoked via
`tam_exec`.

## Risks

- Deeply nested MIME or malicious attachment filenames; bound recursion
  depth and sanitize output paths.
- External filters can hang or produce unbounded output; enforce deadlines
  and byte caps.
- The survey notes are starter notes; verify adopted ideas against source
  before code lands.

## Open points

- Minimal built-in HTML-to-text fallback for `TERM=linux` when no filter
  is installed. (alpine #3, nmail #4)
- Markdown compose and HTML-to-Markdown rendering. (nmail #4)
- Exact `%1` quoting and escaping semantics. (nmail #2) —
  **Decided 2026-11-30:** `tam_exec` has no shell, so `%1` is one argv
  element (temp file path); without `%1` the part is stdin. Shell
  metacharacters in filter commands are refused at config time.

## Ideas applied

- aerc #4 (external `[filters]` MIME pipeline)
- nmail #2 (quoted `%1`-style external command arguments)
- omamail #1 (security boundaries for untrusted mail bytes)
- omamail #2 (bounded parsing and raw-source caching)
