/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: recursive bounded MIME parser.
 *
 * Builds a part tree from a raw message. The raw bytes stay the authority;
 * decoded bodies are derived, owned by the tree, and never written back.
 * Depth and decoded-size caps stop adversarial nesting and huge payloads
 * from exhausting memory. Parsing never crashes on bad input: each failure
 * sets a problem bit and continues with what it has.
 */
#ifndef TAM_CLIF_MIME_H
#define TAM_CLIF_MIME_H

#include <stdbool.h>
#include <stddef.h>

#include "raw.h"

#define CLIF_MIME_DEPTH_MAX 16u
#define CLIF_MIME_DECODED_MAX (4u * 1024u * 1024u)
#define CLIF_MIME_TYPE_MAX 64u
#define CLIF_MIME_PARAM_MAX 128u
#define CLIF_MIME_CHILDREN_MAX 64u

enum clif_mime_encoding {
	CLIF_MIME_ENC_7BIT = 0,
	CLIF_MIME_ENC_8BIT,
	CLIF_MIME_ENC_BINARY,
	CLIF_MIME_ENC_QP,
	CLIF_MIME_ENC_BASE64,
	CLIF_MIME_ENC_OTHER
};

enum clif_mime_problem {
	CLIF_MIME_DEPTH = 1u << 0,	/* recursion stopped at the depth cap */
	CLIF_MIME_SIZE = 1u << 1,	/* decoded budget exhausted */
	CLIF_MIME_BAD_CTE = 1u << 2,	/* transfer encoding could not be decoded */
	CLIF_MIME_BAD_BOUNDARY = 1u << 3,	/* multipart missing or broken */
	CLIF_MIME_TRUNCATED = 1u << 4,	/* raw message or part cut short */
	CLIF_MIME_UNKNOWN = 1u << 5,	/* type outside the handled set */
	CLIF_MIME_NOMEM = 1u << 6
};

struct clif_mime_part {
	char type[CLIF_MIME_TYPE_MAX];		/* e.g. "text" */
	char subtype[CLIF_MIME_TYPE_MAX];	/* e.g. "plain" */
	char charset[CLIF_MIME_PARAM_MAX];
	char boundary[CLIF_MIME_PARAM_MAX];
	char filename[CLIF_MIME_PARAM_MAX];	/* Content-Disposition
					 * filename, else Content-Type
					 * name; attachment listing
					 * (0.3.3) */
	bool disp_attachment;		/* Content-Disposition was attachment */
	enum clif_mime_encoding encoding;
	const char *raw;			/* span into the authoritative buffer */
	size_t raw_len;
	unsigned char *decoded;			/* owned; NULL when not decoded */
	size_t decoded_len;
	struct clif_mime_part *children;
	size_t child_count;
	unsigned problems;			/* enum clif_mime_problem */
};

struct clif_mime {
	struct clif_mime_part root;
	size_t decoded_used;
	unsigned problems;			/* union of every part's problems */
};

/* Parse `raw` into *out. Always succeeds structurally; see `problems`.
 * Requires a full load (`total` covers the body) for multipart bodies. */
void clif_mime_parse(const struct clif_raw *raw, struct clif_mime *out);

/* Same with explicit caps; 0 selects CLIF_MIME_DEPTH_MAX /
 * CLIF_MIME_DECODED_MAX. */
void clif_mime_parse_ex(const struct clif_raw *raw, struct clif_mime *out,
                        unsigned depth_max, size_t decoded_max);

void clif_mime_free(struct clif_mime *mime);

#endif
