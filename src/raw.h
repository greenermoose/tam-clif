/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: bounded raw message records.
 *
 * The raw bytes of a message are the only authority. A record holds those
 * bytes exactly as stored; anything shown or derived is computed from them
 * and never written back, so parser fixes apply to mail already on disk.
 * clif_raw_load reads only the header section; clif_raw_load_full keeps the
 * body too, still under a hard size cap.
 */
#ifndef TAM_CLIF_RAW_H
#define TAM_CLIF_RAW_H

#include <stddef.h>
#include <sys/types.h>

/* Default cap on the header section read from one message. */
#define CLIF_HEADER_MAX (256u * 1024u)

/* Default cap on a full message (headers and body) for MIME parsing. */
#define CLIF_MESSAGE_MAX (8u * 1024u * 1024u)

/* RFC 5322 limit on one line: the buffer size for a single-value field. */
#define CLIF_FIELD_MAX 998u

/* Cap on any unfolded field, whatever the buffer: long References, To and
 * Cc values fold over many lines. */
#define CLIF_UNFOLDED_MAX (16u * 1024u)

enum clif_raw_flags {
	CLIF_RAW_TRUNCATED = 1,	/* cut by the cap before the end of the file */
	CLIF_RAW_HAS_NUL = 2,	/* a NUL byte in the loaded bytes */
	CLIF_RAW_BARE_CR = 4	/* a CR not followed by LF */
};

struct clif_raw {
	char *bytes;		/* loaded bytes, NUL-terminated (not in total) */
	size_t len;		/* header bytes, without the blank line */
	size_t total;		/* bytes held in `bytes` (header only, or more) */
	size_t body_offset;	/* offset of the body; 0 when unknown/truncated */
	off_t file_size;
	unsigned flags;
};

/* Read the header section of regular file `name` under dirfd: at most `cap`
 * bytes (0 selects CLIF_HEADER_MAX), in small reads that stop at the blank
 * line. Links, FIFOs and other non-regular files are refused. 0, or -1 with
 * errno and out untouched. */
int clif_raw_load(int dirfd, const char *name, size_t cap, struct clif_raw *out);

/* Read headers and body up to `cap` bytes (0 selects CLIF_MESSAGE_MAX). The
 * header length stays in `len`; `total` is every byte kept. Truncation sets
 * CLIF_RAW_TRUNCATED when the file continues past the cap. */
int clif_raw_load_full(int dirfd, const char *name, size_t cap,
                       struct clif_raw *out);

/* Copy the first `field` (matched without case) into out, unfolded and with
 * surrounding white space removed. -1 with errno, out untouched: ENOENT when
 * absent, EINVAL when the value holds NUL, CR, LF or another control byte
 * after unfolding, ERANGE when it is longer than outlen - 1 or
 * CLIF_UNFOLDED_MAX. The raw bytes are not changed. */
int clif_raw_field(const struct clif_raw *raw, const char *field, char *out,
                   size_t outlen);

/* Copy the nth (0-based) `field` occurrence into out, with the same rules,
 * refusals and bounds as clif_raw_field. ENOENT when fewer than nth + 1
 * occurrences exist. Repeated headers (X-Tam-Clif-Attachment) use this. */
int clif_raw_field_at(const struct clif_raw *raw, const char *field,
                      size_t nth, char *out, size_t outlen);

void clif_raw_free(struct clif_raw *raw);

#endif
