/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: undoable bulk Maildir actions.
 */
#include "actions.h"

#include "maildir.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

void clif_actions_init(struct clif_actions *a)
{
	if (a)
		*a = (struct clif_actions){ 0 };
}

static void free_msgs(struct clif_action_msg *msgs, size_t count)
{
	if (!msgs)
		return;
	for (size_t i = 0; i < count; i++) {
		free(msgs[i].from_box);
		free(msgs[i].to_box);
		free(msgs[i].before);
		free(msgs[i].after);
	}
	free(msgs);
}

void clif_action_free(struct clif_action *act)
{
	if (!act)
		return;
	free_msgs(act->msgs, act->count);
	*act = (struct clif_action){ 0 };
}

static void free_stack(struct clif_action *stack, size_t count)
{
	if (!stack)
		return;
	for (size_t i = 0; i < count; i++)
		free_msgs(stack[i].msgs, stack[i].count);
	free(stack);
}

void clif_actions_free(struct clif_actions *a)
{
	if (!a)
		return;
	free_stack(a->undo, a->undo_count);
	free_stack(a->redo, a->redo_count);
	*a = (struct clif_actions){ 0 };
}

void clif_actions_clear(struct clif_actions *a)
{
	if (!a)
		return;
	free_stack(a->undo, a->undo_count);
	free_stack(a->redo, a->redo_count);
	a->undo = NULL;
	a->undo_count = 0;
	a->redo = NULL;
	a->redo_count = 0;
}

int clif_actions_push(struct clif_actions *a, struct clif_action *act)
{
	struct clif_action *stack;

	if (!a || !act || !act->msgs || act->count == 0) {
		errno = EINVAL;
		return -1;
	}
	/* A new action invalidates the redo future. */
	free_stack(a->redo, a->redo_count);
	a->redo = NULL;
	a->redo_count = 0;
	if (a->undo_count >= CLIF_ACTION_DEPTH_MAX) {
		free_msgs(a->undo[0].msgs, a->undo[0].count);
		memmove(a->undo, a->undo + 1,
		        (a->undo_count - 1) * sizeof *a->undo);
		a->undo_count--;
	}
	stack = realloc(a->undo, (a->undo_count + 1) * sizeof *stack);
	if (!stack)
		return -1;
	a->undo = stack;
	a->undo[a->undo_count++] = *act;
	*act = (struct clif_action){ 0 };
	return 0;
}

static int pop(struct clif_action **stack, size_t *count,
               struct clif_action *out)
{
	if (*count == 0) {
		errno = ENOENT;
		return -1;
	}
	*out = (*stack)[--*count];
	if (*count == 0) {
		free(*stack);
		*stack = NULL;
	}
	return 0;
}

int clif_actions_pop_undo(struct clif_actions *a, struct clif_action *out)
{
	if (!a || !out) {
		errno = EINVAL;
		return -1;
	}
	return pop(&a->undo, &a->undo_count, out);
}

int clif_actions_pop_redo(struct clif_actions *a, struct clif_action *out)
{
	if (!a || !out) {
		errno = EINVAL;
		return -1;
	}
	return pop(&a->redo, &a->redo_count, out);
}

/* Push onto the redo stack without clearing anything (undo/redo swap). */
static int push_redo(struct clif_actions *a, struct clif_action *act)
{
	struct clif_action *stack;

	if (a->redo_count >= CLIF_ACTION_DEPTH_MAX) {
		free_msgs(a->redo[0].msgs, a->redo[0].count);
		memmove(a->redo, a->redo + 1,
		        (a->redo_count - 1) * sizeof *a->redo);
		a->redo_count--;
	}
	stack = realloc(a->redo, (a->redo_count + 1) * sizeof *stack);
	if (!stack)
		return -1;
	a->redo = stack;
	a->redo[a->redo_count++] = *act;
	*act = (struct clif_action){ 0 };
	return 0;
}

/* Undo hands the batch to the redo stack; only the session drives this. */
int clif_actions_stage_redo(struct clif_actions *a, struct clif_action *act)
{
	if (!a || !act) {
		errno = EINVAL;
		return -1;
	}
	return push_redo(a, act);
}

/* Redo hands the batch back to the undo stack without clearing redo. */
int clif_actions_stage_undo(struct clif_actions *a, struct clif_action *act)
{
	struct clif_action *stack;

	if (!a || !act) {
		errno = EINVAL;
		return -1;
	}
	if (a->undo_count >= CLIF_ACTION_DEPTH_MAX) {
		free_msgs(a->undo[0].msgs, a->undo[0].count);
		memmove(a->undo, a->undo + 1,
		        (a->undo_count - 1) * sizeof *a->undo);
		a->undo_count--;
	}
	stack = realloc(a->undo, (a->undo_count + 1) * sizeof *stack);
	if (!stack)
		return -1;
	a->undo = stack;
	a->undo[a->undo_count++] = *act;
	*act = (struct clif_action){ 0 };
	return 0;
}

/* Basenames only: nonempty, below the Maildir cap, no controls, DEL,
 * slash or leading dot, so no name can escape the mailbox. */
static bool valid_name(const char *name)
{
	if (!name || name[0] == '\0' || name[0] == '.')
		return false;
	if (strlen(name) >= CLIF_MAILDIR_NAME_MAX)
		return false;
	for (const unsigned char *p = (const unsigned char *)name; *p; p++) {
		if (*p <= 0x20 || *p >= 0x7f || *p == '/')
			return false;
	}
	return true;
}

int clif_action_move_as(int fromfd, int tofd, const char *from_name,
                        const char *to_name, char *out, size_t outlen)
{
	static const char *const subs[] = { "cur", "new" };
	const char *dstsub = NULL;
	int srcfd = -1, dstfd = -1;
	const char *srcsub = NULL;
	size_t i;
	int rc = -1;

	if (!valid_name(from_name) || !valid_name(to_name)) {
		errno = EINVAL;
		return -1;
	}
	if (out && outlen < strlen(to_name) + 1) {
		errno = ENAMETOOLONG;
		return -1;
	}
	for (i = 0; i < sizeof subs / sizeof subs[0]; i++) {
		int fd = openat(fromfd, subs[i], CLIF_DIR_FLAGS);

		if (fd < 0)
			return -1;
		if (faccessat(fd, from_name, F_OK, AT_SYMLINK_NOFOLLOW) == 0) {
			srcfd = fd;
			srcsub = subs[i];
			break;
		}
		{
			int saved = errno;

			close(fd);
			if (saved != ENOENT) {
				errno = saved;
				return -1;
			}
		}
	}
	if (srcfd < 0) {
		errno = ENOENT;
		return -1;
	}
	dstsub = strstr(to_name, ":2,") != NULL ? "cur" : "new";
	if (fromfd == tofd && strcmp(srcsub, dstsub) == 0) {
		dstfd = srcfd;
	} else {
		dstfd = openat(tofd, dstsub, CLIF_DIR_FLAGS);
		if (dstfd < 0)
			goto done;
	}
	if (dstfd == srcfd && strcmp(from_name, to_name) == 0) {
		rc = 0;
		goto done;
	}
	/* Refuse to replace an existing different file. */
	if (faccessat(dstfd, to_name, F_OK, AT_SYMLINK_NOFOLLOW) == 0) {
		errno = EEXIST;
		goto done;
	}
	if (errno != ENOENT)
		goto done;
	if (renameat(srcfd, from_name, dstfd, to_name) < 0)
		goto done;
	rc = 0;

done:
	if (rc == 0 && out)
		memcpy(out, to_name, strlen(to_name) + 1);
	{
		int saved = errno;

		if (srcfd >= 0)
			close(srcfd);
		if (dstfd >= 0 && dstfd != srcfd)
			close(dstfd);
		errno = saved;
	}
	return rc;
}
