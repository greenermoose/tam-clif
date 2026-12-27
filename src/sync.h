/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: one "tam-clif-fetch once ACCOUNT" child on the event loop.
 *
 * The child has its own session, so nothing below it (gpg, pinentry) can
 * open this terminal. Cancelling sends SIGTERM, which tam-clif-fetch turns
 * into stopping mbsync too.
 */
#ifndef TAM_CLIF_SYNC_H
#define TAM_CLIF_SYNC_H

#include <stdbool.h>
#include <stddef.h>
#include <sys/types.h>

#include <tam.h>

#define CLIF_SYNC_NOTE_MAX 160

struct clif_sync;

/* Called once when the child has ended. `note` is one printable line. */
typedef void (*clif_sync_done_fn)(void *user, const char *note);

struct clif_sync {
	tam_loop_t *loop;
	pid_t pid; /* 0 when nothing runs */
	int fd;    /* the child's standard error, or -1 */
	bool cancelled;
	clif_sync_done_fn done;
	void *user;
	char err[512];
	size_t len;
};

void clif_sync_init(struct clif_sync *s);
bool clif_sync_running(const struct clif_sync *s);

/* Start a download. 0 on success, -1 with errno. */
int clif_sync_start(struct clif_sync *s, tam_loop_t *loop, const char *account,
		    clif_sync_done_fn done, void *user);

/* Ask the child to stop; `done` is still called when it has. */
void clif_sync_cancel(struct clif_sync *s);

/* Stop the child and wait for it, without calling `done`. */
void clif_sync_stop(struct clif_sync *s);

#endif
