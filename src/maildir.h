/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: Maildir access anchored to an opened root.
 *
 * Every directory is opened relative to a descriptor with O_NOFOLLOW, so a
 * symbolic link cannot carry a scan outside the account tree. Scanning lists
 * names only; message bytes are read on demand through clif_maildir_raw.
 */
#ifndef TAM_CLIF_MAILDIR_H
#define TAM_CLIF_MAILDIR_H

#include <fcntl.h>
#include <stddef.h>
#include <sys/types.h>

#include "raw.h"
#include "state.h"

#define CLIF_DIR_FLAGS (O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC)

/* More messages than this in one mailbox fail the scan with EFBIG. */
#define CLIF_MAILDIR_MESSAGES_MAX 1000000

/* Open a configured root (absolute, or starting with "~/") one component at
 * a time without following links. A descriptor, or -1 with errno. */
int clif_maildir_open_root(const char *value);

/* 1 when fd holds cur/, new/ and tmp/ on `device`, 0 when one is missing,
 * -1 with errno for an unsafe or inaccessible marker. */
int clif_maildir_is_mailbox(int fd, dev_t device);

/* Open mailbox `id` ("." for INBOX or one ".Name" component) under rootfd.
 * It must be a complete mailbox on the root's device. -1 with errno. */
int clif_maildir_open(int rootfd, const char *id);

/* Messages of one mailbox, sorted by key (the name before ":2,"). Each
 * record's filename is the Maildir basename; its label shows an N for
 * new/, then the size and the key (or, with CLIF_SCAN_DESCRIBE, the date,
 * sender and subject). `skipped` counts entries left out: links,
 * non-regular files, unsafe names and a second file with the same key. */
struct clif_maildir_list {
	struct clif_message *messages;
	size_t count;
	size_t skipped;
};

enum clif_scan_opts {
	/* Read each message's header while scanning and label it with date,
	 * sender and subject. Kept for tests; the UI describes visible rows
	 * with clif_maildir_describe instead. */
	CLIF_SCAN_DESCRIBE = 1
};

/* List new/ and cur/ of an open mailbox. When a key is in both, cur/ wins.
 * Without CLIF_SCAN_DESCRIBE no message file is opened. On failure, out is
 * untouched. */
int clif_maildir_scan(int mailboxfd, unsigned opts,
                      struct clif_maildir_list *out);
/* Replace labels for messages[start .. start+n) with date/sender/subject
 * when the header can be read. Failures keep the existing label. n is
 * clamped to the end of the array. */
int clif_maildir_describe(int mailboxfd, struct clif_message *messages,
                          size_t count, size_t start, size_t n);
/* Describe a non-contiguous set of message indices (e.g. visible rows of a
 * threaded view), reusing one header buffer. Out-of-range indices are skipped. */
int clif_maildir_describe_indices(int mailboxfd, struct clif_message *messages,
                                  size_t count, const size_t *indices,
                                  size_t index_count);
void clif_maildir_free_messages(const struct clif_message *messages,
                                size_t count);
void clif_maildir_list_free(struct clif_maildir_list *list);

/* Load the raw header of a listed message, looking in cur/ and then new/,
 * so a move by mbsync between scan and read is still found. */
int clif_maildir_raw(int mailboxfd, const char *filename, size_t cap,
                     struct clif_raw *out);

/* Same lookup as clif_maildir_raw, but keep the body for MIME parsing. */
int clif_maildir_raw_full(int mailboxfd, const char *filename, size_t cap,
                          struct clif_raw *out);

/* Known Maildir info flags after ":2,". Unknown letters are kept on rewrite. */
enum clif_mail_flag {
	CLIF_FLAG_SEEN = 1u << 0,	/* S */
	CLIF_FLAG_REPLIED = 1u << 1,	/* R */
	CLIF_FLAG_FLAGGED = 1u << 2,	/* F */
	CLIF_FLAG_TRASHED = 1u << 3,	/* T */
	CLIF_FLAG_DRAFT = 1u << 4	/* D */
};

/* Basename buffer for a rewritten Maildir name (key + ":2," + flags). */
#define CLIF_MAILDIR_NAME_MAX 256

/* Known flags from the ":2," suffix, or 0 when the name has none. */
unsigned clif_maildir_flags(const char *filename);

/* Set and clear known flags with one atomic renameat under mailboxfd.
 * new/ mail moves to cur/. Unchanged names return 0 without renaming.
 * On success, writes the new basename into out when out is not NULL.
 * Collision (EEXIST) and bad names leave the file untouched. */
int clif_maildir_set_flags(int mailboxfd, const char *filename,
                           unsigned set, unsigned clear,
                           char *out, size_t outlen);

/* Tests may point this at a stub; NULL uses renameat. */
extern int (*clif_maildir_renameat_hook)(int olddirfd, const char *oldpath,
                                         int newdirfd, const char *newpath);

#endif
