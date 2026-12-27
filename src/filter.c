/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: run [filters] through tam_exec with argv-only expansion.
 */
#include "filter.h"

#include "mime.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <tam.h>
#include <unistd.h>

/* Keep in sync with FILTER_COMMAND_MAX in config.c. */
#define FILTER_COMMAND_MAX 1024

static void set_err(char *err, size_t errlen, const char *msg)
{
	if (!err || errlen == 0)
		return;
	snprintf(err, errlen, "%s", msg);
}

const struct clif_filter_entry *
clif_filter_lookup(const struct clif_config *cfg, const char *type,
                   const char *subtype)
{
	char key[CLIF_MIME_TYPE_MAX * 2 + 2];
	int n;

	if (!cfg || !type || !subtype || !type[0] || !subtype[0])
		return NULL;
	n = snprintf(key, sizeof key, "%s/%s", type, subtype);
	if (n < 0 || (size_t)n >= sizeof key)
		return NULL;
	for (size_t i = 0; i < cfg->filters.count; i++) {
		if (strcmp(cfg->filters.entries[i].mime, key) == 0)
			return &cfg->filters.entries[i];
	}
	return NULL;
}

static int push_arg(char **argv, size_t *count, size_t argv_cap, char *token,
                    char *err, size_t errlen)
{
	if (*count + 1 >= argv_cap) {
		free(token);
		set_err(err, errlen, "too many arguments");
		return -1;
	}
	argv[(*count)++] = token;
	argv[*count] = NULL;
	return 0;
}

int clif_filter_expand(const char *command, const char *path,
                       char **argv, size_t argv_cap, char *err, size_t errlen)
{
	size_t count = 0;
	const char *p;
	char buf[FILTER_COMMAND_MAX + 1];
	size_t bi;

	if (!command || !argv || argv_cap < 2) {
		set_err(err, errlen, "bad arguments");
		return -1;
	}
	argv[0] = NULL;
	p = command;
	while (*p) {
		char quote = 0;

		while (*p == ' ' || *p == '\t')
			p++;
		if (!*p)
			break;
		bi = 0;
		if (*p == '\'' || *p == '"') {
			quote = *p++;
			while (*p && *p != quote) {
				if (*p == '\\' && quote == '"' && p[1]) {
					p++;
					if (bi + 1 >= sizeof buf) {
						set_err(err, errlen, "argument too long");
						goto fail;
					}
					buf[bi++] = *p++;
					continue;
				}
				if (bi + 1 >= sizeof buf) {
					set_err(err, errlen, "argument too long");
					goto fail;
				}
				buf[bi++] = *p++;
			}
			if (*p != quote) {
				set_err(err, errlen, "unclosed quote");
				goto fail;
			}
			p++;
		} else {
			while (*p && *p != ' ' && *p != '\t') {
				if (*p == '\\' && p[1]) {
					p++;
					if (bi + 1 >= sizeof buf) {
						set_err(err, errlen, "argument too long");
						goto fail;
					}
					buf[bi++] = *p++;
					continue;
				}
				if (bi + 1 >= sizeof buf) {
					set_err(err, errlen, "argument too long");
					goto fail;
				}
				buf[bi++] = *p++;
			}
		}
		buf[bi] = '\0';
		if (strcmp(buf, "%1") == 0) {
			char *dup;

			if (!path) {
				set_err(err, errlen, "%1 used without a temp file");
				goto fail;
			}
			dup = strdup(path);
			if (!dup) {
				set_err(err, errlen, "out of memory");
				goto fail;
			}
			if (push_arg(argv, &count, argv_cap, dup, err, errlen) < 0)
				goto fail;
		} else {
			char *dup = strdup(buf);

			if (!dup) {
				set_err(err, errlen, "out of memory");
				goto fail;
			}
			if (push_arg(argv, &count, argv_cap, dup, err, errlen) < 0)
				goto fail;
		}
	}
	if (count == 0) {
		set_err(err, errlen, "empty command");
		return -1;
	}
	return (int)count;

fail:
	for (size_t i = 0; i < count; i++)
		free(argv[i]);
	argv[0] = NULL;
	return -1;
}

static int command_needs_percent1(const char *command)
{
	char *argv[CLIF_FILTER_ARGV_MAX];
	char err[64];
	int n;
	int needs = 0;

	n = clif_filter_expand(command, "/tmp/clif-filter-sentinel",
	                       argv, CLIF_FILTER_ARGV_MAX, err, sizeof err);
	if (n < 0)
		return -1;
	for (int i = 0; i < n; i++) {
		if (strcmp(argv[i], "/tmp/clif-filter-sentinel") == 0)
			needs = 1;
		free(argv[i]);
	}
	return needs;
}

static int write_temp(const void *data, size_t len, char *path, size_t pathlen)
{
	const char *tmpdir;
	int fd;
	size_t written = 0;

	tmpdir = getenv("TMPDIR");
	if (!tmpdir || !tmpdir[0])
		tmpdir = "/tmp";
	if (snprintf(path, pathlen, "%s/tam-clif-filter-XXXXXX", tmpdir) < 0 ||
	    strlen(path) + 1 > pathlen)
		return -1;
	fd = mkstemp(path);
	if (fd < 0)
		return -1;
	if (fchmod(fd, 0600) < 0) {
		close(fd);
		unlink(path);
		return -1;
	}
	while (written < len) {
		ssize_t n = write(fd, (const char *)data + written, len - written);
		if (n < 0 && errno == EINTR)
			continue;
		if (n < 0) {
			close(fd);
			unlink(path);
			return -1;
		}
		written += (size_t)n;
	}
	if (close(fd) < 0) {
		unlink(path);
		return -1;
	}
	return 0;
}

void clif_filter_result_free(struct clif_filter_result *res)
{
	if (!res)
		return;
	free(res->stdout_buf);
	memset(res, 0, sizeof *res);
}

/* One prepared run: the argv, the limits and the temp file if any. */
struct filter_call {
	char *argv[CLIF_FILTER_ARGV_MAX];
	int argc;
	char path[512];
	tam_exec_opts_t opts;
};

static void call_end(struct filter_call *call)
{
	for (int i = 0; i < call->argc; i++)
		free(call->argv[i]);
	call->argc = 0;
	if (call->path[0])
		unlink(call->path);
	call->path[0] = '\0';
}

/* 0 when ready to run; -1 with the reason in *out. */
static int call_begin(struct filter_call *call, const struct clif_config *cfg,
                      const struct clif_filter_entry *entry,
                      const void *data, size_t len,
                      struct clif_filter_result *out)
{
	char err[128];
	int needs;

	memset(call, 0, sizeof *call);
	memset(out, 0, sizeof *out);
	out->outcome = CLIF_FILTER_FAILED;
	if (!cfg || !entry || !entry->command || (!data && len > 0)) {
		errno = EINVAL;
		return -1;
	}
	needs = command_needs_percent1(entry->command);
	if (needs < 0) {
		out->outcome = CLIF_FILTER_BAD_COMMAND;
		return -1;
	}
	if (needs && write_temp(data ? data : "", len, call->path,
	                        sizeof call->path) < 0) {
		out->error = errno;
		call->path[0] = '\0';
		return -1;
	}
	call->argc = clif_filter_expand(entry->command,
	                                needs ? call->path : NULL, call->argv,
	                                CLIF_FILTER_ARGV_MAX, err, sizeof err);
	if (call->argc < 0) {
		call->argc = 0;
		out->outcome = CLIF_FILTER_BAD_COMMAND;
		call_end(call);
		return -1;
	}
	call->opts.timeout_ms = cfg->filters.timeout_ms > 0
		? cfg->filters.timeout_ms : 5000;
	call->opts.max_output = cfg->filters.max_output > 0
		? cfg->filters.max_output : (4u * 1024u * 1024u);
	if (!needs) {
		call->opts.input = data;
		call->opts.input_len = len;
	}
	return 0;
}

/* Take the output from res and say how the run went. */
static void take_result(tam_exec_result_t *res, struct clif_filter_result *out)
{
	out->exit_code = res->exit_code;
	out->error = res->error;
	out->stdout_len = res->stdout_len;
	out->stdout_buf = res->stdout_buf;
	res->stdout_buf = NULL;
	if (res->timed_out)
		out->outcome = CLIF_FILTER_TIMEOUT;
	else if (res->truncated)
		out->outcome = CLIF_FILTER_TRUNCATED;
	else if (res->error != 0 || res->exit_code != 0)
		out->outcome = CLIF_FILTER_FAILED;
	else
		out->outcome = CLIF_FILTER_OK;
}

int clif_filter_run(const struct clif_config *cfg,
                    const struct clif_filter_entry *entry,
                    const void *data, size_t len,
                    struct clif_filter_result *out)
{
	struct filter_call call;
	tam_exec_result_t res;
	int rc = 0;

	if (!out) {
		errno = EINVAL;
		return -1;
	}
	if (call_begin(&call, cfg, entry, data, len, out) < 0)
		return -1;
	res = tam_exec_opts((const char *const *)call.argv, &call.opts);
	call_end(&call);
	take_result(&res, out);
	if (res.error != 0 && !out->stdout_buf)
		rc = -1;
	tam_exec_result_free(&res);
	return rc;
}

struct clif_filter_job {
	struct filter_call call;
	tam_exec_proc_t *proc;
	clif_filter_done_fn done;
	void *user;
};

static void on_filtered(tam_exec_result_t *res, void *data)
{
	struct clif_filter_job *job = data;
	struct clif_filter_result out = { 0 };
	clif_filter_done_fn done = job->done;
	void *user = job->user;

	take_result(res, &out);
	call_end(&job->call);
	tam_exec_finish(job->proc);
	free(job);
	done(user, &out);
}

struct clif_filter_job *
clif_filter_start(struct tam_loop *loop, const struct clif_config *cfg,
                  const struct clif_filter_entry *entry, const void *data,
                  size_t len, clif_filter_done_fn done, void *user)
{
	struct clif_filter_job *job = calloc(1, sizeof *job);
	struct clif_filter_result out;

	if (!job)
		return NULL;
	if (call_begin(&job->call, cfg, entry, data, len, &out) < 0) {
		free(job);
		return NULL;
	}
	job->done = done;
	job->user = user;
	job->proc = tam_exec_start(loop, (const char *const *)job->call.argv,
	                           &job->call.opts, on_filtered, job);
	if (!job->proc) {
		call_end(&job->call);
		free(job);
		return NULL;
	}
	return job;
}

void clif_filter_cancel(struct clif_filter_job *job)
{
	if (!job)
		return;
	tam_exec_finish(job->proc); /* kills the filter's process group */
	call_end(&job->call);
	free(job);
}
