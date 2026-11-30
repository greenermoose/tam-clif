/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: bounded raw message records.
 *
 * The raw bytes of a message are the only authority. A record holds the
 * header section exactly as stored; anything shown or derived is computed
 * from these bytes and never written back, so parser fixes apply to mail
 * already on disk. The body is not read here.
 */
#ifndef TAM_CLIF_RAW_H
#define TAM_CLIF_RAW_H

#include <stddef.h>
#include <sys/types.h>

/* Default cap on the header section read from one message. */
#define CLIF_HEADER_MAX (256u * 1024u)

/* RFC 5322 limit on one line, used as the cap on an unfolded field. */
#define CLIF_FIELD_MAX 998u

enum clif_raw_flags {
	CLIF_RAW_TRUNCATED = 1,	/* no blank line within the cap */
	CLIF_RAW_HAS_NUL = 2,	/* a NUL byte in the header section */
	CLIF_RAW_BARE_CR = 4	/* a CR not followed by LF */
};

struct clif_raw {
	char *bytes;		/* header section, NUL-terminated (not in len) */
	size_t len;		/* header bytes, without the blank line */
	size_t body_offset;	/* file offset of the body; 0 when truncated */
	off_t file_size;
	unsigned flags;
};

/* Read the header section of regular file `name` under dirfd: at most `cap`
 * bytes (0 selects CLIF_HEADER_MAX), in small reads that stop at the blank
 * line. Links, FIFOs and other non-regular files are refused. 0, or -1 with
 * errno and out untouched. */
int clif_raw_load(int dirfd, const char *name, size_t cap, struct clif_raw *out);

/* Copy the first `field` (matched without case) into out, unfolded and with
 * surrounding white space removed. -1 with errno: ENOENT when absent,
 * EINVAL when the value holds NUL, CR, LF or another control byte after
 * unfolding, ERANGE when it is longer than CLIF_FIELD_MAX or outlen - 1.
 * The raw bytes are not changed. */
int clif_raw_field(const struct clif_raw *raw, const char *field, char *out,
                   size_t outlen);

void clif_raw_free(struct clif_raw *raw);

#endif
