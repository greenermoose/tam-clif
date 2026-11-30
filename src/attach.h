/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: attachment listing and safe extraction (0.3.3).
 *
 * Lists the leaf MIME parts worth saving and writes one part's decoded
 * bytes into a trusted directory. Filenames come from untrusted mail, so
 * they are validated before any write: safe names hold no separator and
 * are never "." or "..", so joining them under the destination cannot
 * escape it. Existing names (including planted symlinks) are never
 * overwritten or followed; a numeric suffix picks a free name instead.
 */
#ifndef TAM_CLIF_ATTACH_H
#define TAM_CLIF_ATTACH_H

#include <stddef.h>

#include "mime.h"

/* Sanitized names, NUL included; mirrors CLIF_MIME_PARAM_MAX. */
#define CLIF_ATTACH_SAFE_MAX 128

/* A leaf is attachment-listed when it is not a multipart container and it
 * is marked attachment, carries a filename, or is not plain body text. */
int clif_attach_is_listable(const struct clif_mime_part *part);

/* Validate `name` into `out` (NUL-terminated, truncated to fit). 0 when the
 * name is safe to use under a trusted directory; -1 with a short reason in
 * `reason` when it must be refused. ASCII space is allowed; every other
 * control character, `/`, and shell metacharacters are refused. */
int clif_attach_sanitize(const char *name, char *out, size_t outlen,
                         char *reason, size_t reasonlen);

/* Save the part's decoded bytes under `dirpath` (an existing directory
 * chosen by the user; NULL or "" selects "."). The filename is sanitized,
 * or derived as part-<leaf>.<subtype> when the part has none. Writes with
 * tam_fs_write_atomic and mode 0600. 0 with the joined path in `saved`;
 * -1 with a short reason in `reason`. Nothing is written on refusal. */
int clif_attach_save(const struct clif_mime_part *part, size_t leaf,
                     const char *dirpath, char *saved, size_t savedlen,
                     char *reason, size_t reasonlen);

#endif
