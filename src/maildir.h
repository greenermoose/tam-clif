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
	/* Read each message's header and label it with date, sender and
	 * subject. A message whose header cannot be read keeps the size-and-key
	 * label. 0.2.5 replaces this with labels for the visible rows only. */
	CLIF_SCAN_DESCRIBE = 1
};

/* List new/ and cur/ of an open mailbox. When a key is in both, cur/ wins.
 * Without CLIF_SCAN_DESCRIBE no message file is opened. On failure, out is
 * untouched. */
int clif_maildir_scan(int mailboxfd, unsigned opts,
                      struct clif_maildir_list *out);
void clif_maildir_free_messages(const struct clif_message *messages,
                                size_t count);
void clif_maildir_list_free(struct clif_maildir_list *list);

/* Load the raw header of a listed message, looking in cur/ and then new/,
 * so a move by mbsync between scan and read is still found. */
int clif_maildir_raw(int mailboxfd, const char *filename, size_t cap,
                     struct clif_raw *out);

#endif
