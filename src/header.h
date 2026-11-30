/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: the header fields a mail client shows and threads by.
 *
 * clif_header_parse reads From, To, Cc, Date, Subject, Message-ID,
 * In-Reply-To and References out of a raw record. Mail is untrusted, so
 * nothing here fails on a malformed message: each field is parsed on its
 * own, a bad one is left empty and noted in `problems`, and every string is
 * bounded, valid UTF-8 with no control characters (see text.h). The values
 * are derived; the raw record stays the authority.
 */
#ifndef TAM_CLIF_HEADER_H
#define TAM_CLIF_HEADER_H

#include <stdbool.h>
#include <stddef.h>
#include <tam_time.h>

#include "raw.h"

#define CLIF_TEXT_MAX 1024u	/* decoded Subject, with the terminator */
#define CLIF_NAME_MAX 256u	/* decoded display name */
#define CLIF_ADDR_MAX 256u	/* address; RFC 5321 paths are shorter */
#define CLIF_ADDR_LIST_MAX 32u	/* addresses kept from To or Cc */
#define CLIF_ID_MAX 256u	/* one message ID, without angle brackets */
#define CLIF_REFS_MAX 4096u	/* all References IDs, NUL-separated */

enum clif_header_problem {
	CLIF_HDR_BAD_SUBJECT = 1u << 0,
	CLIF_HDR_BAD_FROM = 1u << 1,
	CLIF_HDR_BAD_TO = 1u << 2,
	CLIF_HDR_BAD_CC = 1u << 3,
	CLIF_HDR_BAD_DATE = 1u << 4,
	CLIF_HDR_BAD_MESSAGE_ID = 1u << 5,
	CLIF_HDR_BAD_IN_REPLY_TO = 1u << 6,
	CLIF_HDR_BAD_REFERENCES = 1u << 7,
	CLIF_HDR_CUT = 1u << 8,		/* a value or list was shortened */
	CLIF_HDR_UNDECODED = 1u << 9,	/* an encoded word was left as it stands */
	CLIF_HDR_REPLACED = 1u << 10	/* unsafe characters became U+FFFD */
};

struct clif_addr {
	char name[CLIF_NAME_MAX];	/* "" when there is none */
	char addr[CLIF_ADDR_MAX];	/* "" when there is none */
};

struct clif_addr_list {
	struct clif_addr items[CLIF_ADDR_LIST_MAX];
	size_t count;
	size_t dropped;			/* addresses past CLIF_ADDR_LIST_MAX */
};

/* About 40 KiB: allocate one and reuse it for every message. An absent
 * field is empty and is not a problem. */
struct clif_header {
	char subject[CLIF_TEXT_MAX];
	bool has_from;
	struct clif_addr from;		/* the first author */
	struct clif_addr_list to;
	struct clif_addr_list cc;
	bool has_date;
	tam_instant_t date;
	int date_offset;		/* the sender's zone, seconds east of UTC */
	char message_id[CLIF_ID_MAX];
	char in_reply_to[CLIF_ID_MAX];
	/* References, oldest first. When they do not all fit, the first (the
	 * thread root) and as many of the newest as fit are kept. */
	char references[CLIF_REFS_MAX];
	size_t ref_count;
	unsigned problems;		/* enum clif_header_problem */
	char work[CLIF_UNFOLDED_MAX + 1];	/* parser scratch space */
};

/* Fill *out from a raw record. Always succeeds; see `problems`. */
void clif_header_parse(const struct clif_raw *raw, struct clif_header *out);

/* Parse an RFC 5322 date-time, including the obsolete forms of section 4.3:
 * optional weekday and seconds, comments, two- and three-digit years, and
 * named zones. 0, or -1 with errno EINVAL and the outputs untouched. */
int clif_date_parse(const char *s, size_t len, tam_instant_t *out,
                    int *offset);

/* Parse an address list (also a single mailbox, or groups) into list.
 * Returns the problem bits found, using `bad` for a malformed address. */
unsigned clif_addr_parse(const char *s, size_t len, struct clif_addr_list *list,
                         unsigned bad);

#endif
