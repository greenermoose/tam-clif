/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: header text made safe to show.
 *
 * Header values are untrusted bytes. These functions turn them into valid
 * UTF-8 that cannot steer the terminal: RFC 2047 encoded words are decoded
 * first and every character is checked afterwards, so an escape hidden in
 * an encoded word is caught like a raw one.
 */
#ifndef TAM_CLIF_TEXT_H
#define TAM_CLIF_TEXT_H

#include <stddef.h>

enum clif_text_flags {
	CLIF_TEXT_TRUNCATED = 1,	/* out was too small; cut between characters */
	CLIF_TEXT_UNDECODED = 2,	/* an encoded word was left as it stands */
	CLIF_TEXT_REPLACED = 4		/* invalid or unsafe characters became U+FFFD */
};

/* Decode `len` bytes of an unstructured header value (or a phrase with its
 * quotes and comments already removed) into out, NUL-terminated.
 *
 * Encoded words =?charset?B|Q?text?= in UTF-8, US-ASCII, ISO-8859-1 and
 * Windows-1252 are decoded; white space between two adjacent encoded words
 * is dropped. A word in another charset, with a bad encoding or without its
 * end stays as it stands. Raw bytes are read as UTF-8. Tab becomes a space;
 * C0 and C1 controls, DEL and the bidirectional overrides and isolates
 * become U+FFFD. outlen must be at least 1. Returns the bytes written and
 * ORs clif_text_flags into *flags when flags is not NULL. */
size_t clif_text_decode(const char *in, size_t len, char *out, size_t outlen,
                        unsigned *flags);

/* The same, but encoded words are not decoded: for addresses and other
 * values where =? is literal text. */
size_t clif_text_plain(const char *in, size_t len, char *out, size_t outlen,
                       unsigned *flags);

#endif
