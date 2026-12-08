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

/* Outbound attachment bounds (0.5.2). A compose buffer holds at most 16
 * attachments. Each existing regular file is at most 4 MiB and the total
 * attached bytes at most 5 MiB. A canonical absolute path is at most
 * CLIF_ATTACH_PATH_MAX bytes without its terminator; a basename is at
 * most CLIF_ATTACH_NAME_MAX bytes without its terminator. */
#define CLIF_ATTACH_MAX 16u
#define CLIF_ATTACH_FILE_MAX (4u * 1024u * 1024u)
#define CLIF_ATTACH_TOTAL_MAX (5u * 1024u * 1024u)
#define CLIF_ATTACH_PATH_MAX 900u
#define CLIF_ATTACH_NAME_MAX 128u

/* A leaf is attachment-listed when it is not a multipart container and it
 * is marked attachment, carries a filename, or is not plain body text. */
int clif_attach_is_listable(const struct clif_mime_part *part);

/* Validate `name` into `out` (NUL-terminated, truncated to fit). 0 when the
 * name is safe to use under a trusted directory; -1 with a short reason in
 * `reason` when it must be refused. ASCII space is allowed; every other
 * control character, `/`, and shell metacharacters are refused. */
int clif_attach_sanitize(const char *name, char *out, size_t outlen,
                         char *reason, size_t reasonlen);

/* Validate an outbound attachment basename: non-empty, not "." or "..",
 * no longer than CLIF_ATTACH_NAME_MAX, with no CR, LF, NUL, other control
 * byte, or '/'. Shell metacharacters are allowed because an outbound path
 * is opened, not run through a shell. 0, or -1 with a short reason. */
int clif_attach_outbound_name(const char *name, char *reason,
                              size_t reasonlen);

/* Check the shape of a stored absolute attachment path without touching
 * the filesystem: non-empty, absolute, no longer than CLIF_ATTACH_PATH_MAX,
 * and its basename passes clif_attach_outbound_name. 0, or -1 with a short
 * reason. */
int clif_attach_path_ok(const char *path, char *reason, size_t reasonlen);

/* Resolve a user-entered path into a canonical absolute path. The file must
 * exist, be a regular file, and be at most CLIF_ATTACH_FILE_MAX bytes. The
 * result must fit in out (including the terminator) and in
 * CLIF_ATTACH_PATH_MAX, and its basename must pass the outbound rule.
 * 0 with out and *size_out filled; -1 with a short reason. */
int clif_attach_resolve(const char *input, char *out, size_t outlen,
                        size_t *size_out, char *reason, size_t reasonlen);

/* Sum the sizes of existing regular files among paths. Missing or
 * non-regular entries count as zero. Never fails. */
size_t clif_attach_total(const char *const *paths, size_t count);

/* Save the part's decoded bytes under `dirpath` (an existing directory
 * chosen by the user; NULL or "" selects "."). The filename is sanitized,
 * or derived as part-<leaf>.<subtype> when the part has none. Writes with
 * tam_fs_write_atomic and mode 0600. 0 with the joined path in `saved`;
 * -1 with a short reason in `reason`. Nothing is written on refusal. */
int clif_attach_save(const struct clif_mime_part *part, size_t leaf,
                     const char *dirpath, char *saved, size_t savedlen,
                     char *reason, size_t reasonlen);

#endif
