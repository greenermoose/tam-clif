/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: safe [filters] pipeline (0.3.2).
 *
 * Maps a MIME type/subtype to an external command run through tam_exec
 * (argv, no shell). A bare %1 token becomes one argv element naming a
 * private temp file of the part bytes; without %1 the part is stdin.
 */
#ifndef TAM_CLIF_FILTER_H
#define TAM_CLIF_FILTER_H

#include <stddef.h>

#include "config.h"

#define CLIF_FILTER_ARGV_MAX 64

enum clif_filter_outcome {
	CLIF_FILTER_OK = 0,
	CLIF_FILTER_TIMEOUT,
	CLIF_FILTER_TRUNCATED,
	CLIF_FILTER_FAILED,
	CLIF_FILTER_BAD_COMMAND
};

struct clif_filter_result {
	char *stdout_buf; /* NUL-terminated; owned */
	size_t stdout_len;
	enum clif_filter_outcome outcome;
	int exit_code;
	int error; /* errno from tam_exec when the child did not run */
};

/* Exact "type/subtype" match, or NULL when no entry. */
const struct clif_filter_entry *
clif_filter_lookup(const struct clif_config *cfg, const char *type,
                   const char *subtype);

/* Expand command into argv. %1 becomes path (may be NULL when unused).
 * argv[out] is NULL-terminated; each slot except the trailing NULL is
 * strdup'd. Returns token count, or -1 with a short reason in err. */
int clif_filter_expand(const char *command, const char *path,
                       char **argv, size_t argv_cap, char *err, size_t errlen);

/* Run the filter for the given part bytes. Always fills *out; free with
 * clif_filter_result_free. Returns 0 when the child ran (even on timeout
 * or non-zero exit); -1 when the command could not be started or expanded. */
int clif_filter_run(const struct clif_config *cfg,
                    const struct clif_filter_entry *entry,
                    const void *data, size_t len,
                    struct clif_filter_result *out);

void clif_filter_result_free(struct clif_filter_result *res);

/* The same run on an event loop. `done` gets the result, which it owns, and
 * the job is gone by then. NULL when nothing was started. */
struct tam_loop;
struct clif_filter_job;
typedef void (*clif_filter_done_fn)(void *user,
                                    struct clif_filter_result *out);

struct clif_filter_job *
clif_filter_start(struct tam_loop *loop, const struct clif_config *cfg,
                  const struct clif_filter_entry *entry, const void *data,
                  size_t len, clif_filter_done_fn done, void *user);

/* Kill the filter; `done` is not called. NULL is fine. */
void clif_filter_cancel(struct clif_filter_job *job);

#endif
