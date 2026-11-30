/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: reading and checking tam-clif.ini.
 *
 * The parse is strict: an unknown section or key, a key given twice, an
 * empty or bad value, or a control character is an error. Error messages
 * name keys and sections, never values. Config files contain no secrets.
 */
#include "config.h"

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <tam.h>
#include <unistd.h>

#define SIDEBAR_WIDTH_MIN 1
#define SIDEBAR_WIDTH_MAX 512
#define DATE_FORMAT_MAX 128
#define VIEW_HEADERS_MAX 256
#define VIEW_WRAP_MIN 1
#define VIEW_WRAP_MAX 512
#define VIEW_HEADERS_DEFAULT "From To Cc Date Subject"

struct parse_ctx {
	struct clif_config *cfg;
	char *err;
	size_t errlen;
	bool failed;
	bool seen_help_bar;
	bool seen_sidebar_width;
	bool seen_date_format;
	bool seen_ascii;
	bool seen_view_headers;
	bool seen_view_wrap;
};

static void set_err(char *err, size_t errlen, const char *fmt, ...)
	TAM_PRINTF(3, 4);

static void set_err(char *err, size_t errlen, const char *fmt, ...)
{
	if (!err || errlen == 0)
		return;
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(err, errlen, fmt, ap);
	va_end(ap);
}

int clif_config_init(struct clif_config *cfg)
{
	memset(cfg, 0, sizeof *cfg);
	cfg->ui.help_bar = true;
	cfg->ui.sidebar_width = 24;
	cfg->ui.date_format = strdup("%Y-%m-%d %H:%M");
	cfg->ui.ascii = CLIF_ASCII_AUTO;
	cfg->view.headers = strdup(VIEW_HEADERS_DEFAULT);
	cfg->view.wrap = 80;
	if (!cfg->ui.date_format || !cfg->view.headers) {
		free(cfg->ui.date_format);
		free(cfg->view.headers);
		memset(cfg, 0, sizeof *cfg);
		return -1;
	}
	return 0;
}

void clif_config_free(struct clif_config *cfg)
{
	if (!cfg)
		return;
	free(cfg->ui.date_format);
	free(cfg->view.headers);
	memset(cfg, 0, sizeof *cfg);
}

const char *clif_ascii_name(enum clif_ascii a)
{
	switch (a) {
	case CLIF_ASCII_AUTO:
		return "auto";
	case CLIF_ASCII_YES:
		return "yes";
	case CLIF_ASCII_NO:
		return "no";
	}
	return "auto";
}

static const char *check_text(const char *v)
{
	if (*v == '\0')
		return "has no value";
	for (const unsigned char *c = (const unsigned char *)v; *c; c++)
		if (*c < 0x20 || *c == 0x7f)
			return "contains a control character";
	return NULL;
}

static bool eq_ci(const char *a, const char *b)
{
	for (; *a && *b; a++, b++)
		if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
			return false;
	return *a == '\0' && *b == '\0';
}

static int parse_bool(const char *v, bool *out)
{
	if (eq_ci(v, "yes") || eq_ci(v, "true") || strcmp(v, "1") == 0) {
		*out = true;
		return 0;
	}
	if (eq_ci(v, "no") || eq_ci(v, "false") || strcmp(v, "0") == 0) {
		*out = false;
		return 0;
	}
	return -1;
}

static int parse_ascii(const char *v, enum clif_ascii *out)
{
	if (eq_ci(v, "auto")) {
		*out = CLIF_ASCII_AUTO;
		return 0;
	}
	if (eq_ci(v, "yes") || eq_ci(v, "true") || strcmp(v, "1") == 0) {
		*out = CLIF_ASCII_YES;
		return 0;
	}
	if (eq_ci(v, "no") || eq_ci(v, "false") || strcmp(v, "0") == 0) {
		*out = CLIF_ASCII_NO;
		return 0;
	}
	return -1;
}

static int parse_int_range(const char *v, int min, int max, int *out)
{
	if (*v == '\0')
		return -1;
	char *end = NULL;
	errno = 0;
	long n = strtol(v, &end, 10);
	if (errno != 0 || end == v || *end != '\0')
		return -1;
	if (n < min || n > max)
		return -1;
	*out = (int)n;
	return 0;
}

#define FAIL(...) do { \
	set_err(ctx->err, ctx->errlen, __VA_ARGS__); \
	ctx->failed = true; \
	return 1; \
} while (0)

static int handle_ui(struct parse_ctx *ctx, const char *section,
                     const char *name, const char *value)
{
	const char *why = check_text(value);
	if (why)
		FAIL("'%s' in [%s] %s", name, section, why);

	if (strcmp(name, "help_bar") == 0) {
		if (ctx->seen_help_bar)
			FAIL("'%s' is given twice in [%s]", name, section);
		ctx->seen_help_bar = true;
		if (parse_bool(value, &ctx->cfg->ui.help_bar) < 0)
			FAIL("'%s' in [%s] must be yes or no", name, section);
		return 0;
	}
	if (strcmp(name, "sidebar_width") == 0) {
		if (ctx->seen_sidebar_width)
			FAIL("'%s' is given twice in [%s]", name, section);
		ctx->seen_sidebar_width = true;
		if (parse_int_range(value, SIDEBAR_WIDTH_MIN, SIDEBAR_WIDTH_MAX,
		                    &ctx->cfg->ui.sidebar_width) < 0)
			FAIL("'%s' in [%s] must be a number from %d to %d",
			     name, section, SIDEBAR_WIDTH_MIN, SIDEBAR_WIDTH_MAX);
		return 0;
	}
	if (strcmp(name, "date_format") == 0) {
		if (ctx->seen_date_format)
			FAIL("'%s' is given twice in [%s]", name, section);
		ctx->seen_date_format = true;
		if (strlen(value) > DATE_FORMAT_MAX)
			FAIL("'%s' in [%s] is too long", name, section);
		char *dup = strdup(value);
		if (!dup)
			FAIL("out of memory");
		free(ctx->cfg->ui.date_format);
		ctx->cfg->ui.date_format = dup;
		return 0;
	}
	if (strcmp(name, "ascii") == 0) {
		if (ctx->seen_ascii)
			FAIL("'%s' is given twice in [%s]", name, section);
		ctx->seen_ascii = true;
		if (parse_ascii(value, &ctx->cfg->ui.ascii) < 0)
			FAIL("'%s' in [%s] must be auto, yes or no",
			     name, section);
		return 0;
	}

	FAIL("unknown key '%s' in [%s]", name, section);
}

static int handle_view(struct parse_ctx *ctx, const char *section,
                       const char *name, const char *value)
{
	const char *why = check_text(value);
	if (why)
		FAIL("'%s' in [%s] %s", name, section, why);

	if (strcmp(name, "headers") == 0) {
		if (ctx->seen_view_headers)
			FAIL("'%s' is given twice in [%s]", name, section);
		ctx->seen_view_headers = true;
		if (strlen(value) > VIEW_HEADERS_MAX)
			FAIL("'%s' in [%s] is too long", name, section);
		char *dup = strdup(value);
		if (!dup)
			FAIL("out of memory");
		free(ctx->cfg->view.headers);
		ctx->cfg->view.headers = dup;
		return 0;
	}
	if (strcmp(name, "wrap") == 0) {
		if (ctx->seen_view_wrap)
			FAIL("'%s' is given twice in [%s]", name, section);
		ctx->seen_view_wrap = true;
		if (parse_int_range(value, VIEW_WRAP_MIN, VIEW_WRAP_MAX,
		                    &ctx->cfg->view.wrap) < 0)
			FAIL("'%s' in [%s] must be a number from %d to %d",
			     name, section, VIEW_WRAP_MIN, VIEW_WRAP_MAX);
		return 0;
	}

	FAIL("unknown key '%s' in [%s]", name, section);
}

static int handler(void *user, const char *section, const char *name,
                   const char *value)
{
	struct parse_ctx *ctx = user;

	if (section[0] == '\0')
		FAIL("'%s' is outside any [section]", name);

	if (strcmp(section, "ui") == 0)
		return handle_ui(ctx, section, name, value);
	if (strcmp(section, "view") == 0)
		return handle_view(ctx, section, name, value);

	FAIL("unknown section [%s]", section);
}

int clif_config_parse(const char *text, struct clif_config *cfg, char *err,
                      size_t errlen)
{
	char msg[256] = "";
	struct parse_ctx ctx = { 0 };
	ctx.cfg = cfg;
	ctx.err = msg;
	ctx.errlen = sizeof msg;

	int line = tam_ini_parse_string(text, handler, &ctx);
	if (line < 0) {
		set_err(err, errlen, "cannot read the config text");
		return -1;
	}
	if (line > 0) {
		if (ctx.failed)
			set_err(err, errlen, "line %d: %s", line, msg);
		else
			set_err(err, errlen, "line %d: not a [section] or a "
			        "name = value line", line);
		return -1;
	}
	return 0;
}

int clif_config_load(const char *path, struct clif_config *cfg, bool *found,
                     char *err, size_t errlen)
{
	*found = false;
	int fd = open(path, O_RDONLY | O_CLOEXEC | O_NOCTTY | O_NONBLOCK);
	if (fd < 0) {
		if (errno == ENOENT)
			return 0;
		set_err(err, errlen, "%s: %s", path, strerror(errno));
		return -1;
	}
	struct stat st;
	if (fstat(fd, &st) < 0) {
		set_err(err, errlen, "%s: %s", path, strerror(errno));
		close(fd);
		return -1;
	}
	if (!S_ISREG(st.st_mode)) {
		set_err(err, errlen, "%s: not a regular file", path);
		close(fd);
		return -1;
	}
	if (st.st_size > CLIF_CONFIG_MAX) {
		set_err(err, errlen, "%s: larger than %d bytes", path,
		        CLIF_CONFIG_MAX);
		close(fd);
		return -1;
	}

	size_t size = (size_t)st.st_size;
	char *buf = malloc(size + 1);
	if (!buf) {
		set_err(err, errlen, "%s: out of memory", path);
		close(fd);
		return -1;
	}
	size_t len = 0;
	while (len < size) {
		ssize_t n = read(fd, buf + len, size - len);
		if (n < 0 && errno == EINTR)
			continue;
		if (n < 0) {
			set_err(err, errlen, "%s: %s", path, strerror(errno));
			free(buf);
			close(fd);
			return -1;
		}
		if (n == 0)
			break;
		len += (size_t)n;
	}
	close(fd);
	buf[len] = '\0';

	char msg[300];
	if (memchr(buf, '\0', len)) {
		set_err(err, errlen, "%s: contains a NUL byte", path);
		free(buf);
		return -1;
	}
	if (clif_config_parse(buf, cfg, msg, sizeof msg) < 0) {
		set_err(err, errlen, "%s: %s", path, msg);
		free(buf);
		return -1;
	}
	free(buf);
	*found = true;
	return 0;
}

int clif_config_load_default(struct clif_config *cfg, bool *found,
                             char **path_out, char *err, size_t errlen)
{
	if (path_out)
		*path_out = NULL;
	char *path = tam_xdg_path(TAM_XDG_CONFIG, "tam-clif", "tam-clif.ini",
	                          false);
	if (!path) {
		set_err(err, errlen, "cannot determine the config path");
		return -1;
	}
	if (path_out)
		*path_out = path;
	int rc = clif_config_load(path, cfg, found, err, errlen);
	if (!path_out)
		free(path);
	return rc;
}
