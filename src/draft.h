/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: Drafts persistence and $EDITOR handoff (0.5.1).
 *
 * A draft file is one plain RFC 5322 message in the account's Drafts
 * Maildir++ folder (".Drafts"), written through tmp/ and renamed into
 * new/ so a crash never leaves a half-written draft behind. The file
 * carries the generated headers plus the X-Tam-Clif-Kind marker, then
 * a blank line and the body verbatim. Sending (0.5.3) reuses the same
 * file bytes after its own sanitizer pass.
 *
 * This module owns no terminal state: the session suspends and resumes
 * tam_tty around clif_draft_edit, which only needs the child to inherit
 * the terminal. No network, no secrets on argv.
 */
#ifndef TAM_CLIF_DRAFT_H
#define TAM_CLIF_DRAFT_H

#include <stddef.h>

#include "compose.h"

/* Maildir++ folder id holding drafts, under the account root. */
#define CLIF_DRAFTS_ID ".Drafts"

/* Marker header naming the buffer kind inside a draft file. */
#define CLIF_DRAFT_KIND_HEADER "X-Tam-Clif-Kind"

/* Repeated header carrying one canonical absolute attachment path. */
#define CLIF_DRAFT_ATTACH_HEADER "X-Tam-Clif-Attachment"

/* Cap on a rendered draft file and on an editor round trip. Quoted
 * bodies stay far below this; it only bounds hand-edited text. */
#define CLIF_DRAFT_MAX (1u * 1024u * 1024u)

/* Resolve the editor command: $EDITOR when set and non-empty, else the
 * configured [compose] editor, else "tam-edit". Never returns NULL. */
const char *clif_draft_editor(const char *cfg_editor);

/* Render c as one RFC 5322 message: the generated headers, the kind
 * marker, one attachment header per path, a blank line, then the body
 * verbatim. CR, LF, and NUL are stripped from header values; long
 * header values fold at spaces and tabs. *out is malloc'd; *outlen
 * (without NUL) goes with it when outlen is not NULL. 0, or -1 with
 * errno (EINVAL for a bad kind, E2BIG past CLIF_DRAFT_MAX or an
 * unbreakable header token, ENOMEM). */
int clif_draft_render(const struct clif_compose *c, char **out,
                      size_t *outlen);

/* Parse bytes (len bytes of one RFC 5322 message, as clif_draft_render
 * writes) back into out, replacing any buffer there. A NUL anywhere,
 * a missing blank line, an unknown kind marker, a header value the raw
 * lookup refuses, an invalid attachment path or more than
 * CLIF_ATTACH_MAX of them, or a body past CLIF_DRAFT_MAX, fails with
 * errno (EINVAL, E2BIG or ENOMEM) and leaves out empty. Attachment
 * files need not exist here; send-time checks wait for 0.5.3. 0 on
 * success. */
int clif_draft_parse(const char *bytes, size_t len, struct clif_compose *out);

/* Write c into the account's Drafts folder, creating ".Drafts" with
 * cur/, new/ and tmp/ when missing. The file lands in new/ under a
 * fresh unique name through tmp/ plus rename. key_out takes that
 * basename when not NULL (keylen must hold it plus NUL).
 * 0, or -1 with errno. */
int clif_draft_save(const char *maildir, const struct clif_compose *c,
                    char *key_out, size_t keylen);

/* Load one Drafts message by exact Maildir basename (with any ":2,"
 * suffix the listing carries), looking in new/ then cur/, and parse
 * it into out. 0, or -1 with errno. */
int clif_draft_load(const char *maildir, const char *filename,
                    struct clif_compose *out);

/* Run the resolved editor command on a copy of *body: the command is
 * split like a [filters] command (quotes and backslash honored, no
 * shell), a bare %1 token becomes the temp file and the temp path is
 * appended otherwise. The child inherits the terminal; the caller
 * suspends raw mode first. 1 when the body changed, 0 when the edit
 * left it identical, -1 with errno when the editor cannot run, fails,
 * or its result is over CLIF_DRAFT_MAX or holds a NUL. */
int clif_draft_edit(const char *editor, char **body);

#endif
