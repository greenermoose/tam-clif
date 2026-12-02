/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: tam-clif.ini configuration.
 *
 * Built-in defaults mean no config file is required. The file holds only
 * what the user changes. Parsing is strict: unknown sections or keys,
 * repeated keys, and bad values are errors that name the file and line.
 * Config files and logs contain no secrets.
 */
#ifndef TAM_CLIF_CONFIG_H
#define TAM_CLIF_CONFIG_H

#include <stdbool.h>
#include <stddef.h>

#define CLIF_CONFIG_MAX (64 * 1024) /* bytes */

enum clif_ascii {
	CLIF_ASCII_AUTO = 0,
	CLIF_ASCII_YES,
	CLIF_ASCII_NO
};

struct clif_ui {
	bool help_bar;
	int sidebar_width;
	char *date_format;
	enum clif_ascii ascii;
};

/* Message list threading (0.4.1). */
struct clif_messages_cfg {
	bool threads;
	bool threads_collapsed;
};

/* Message pager (0.3.1). headers is a space-separated list of field names. */
struct clif_view_cfg {
	char *headers;
	int wrap;
};

/* Compose buffers and templates (0.5.0). editor names the $EDITOR
 * fallback for the 0.5.1 handoff; signature_file and templates_dir
 * stay unused until later; quote_prefix applies to quoted bodies. */
struct clif_compose_cfg {
	char *editor;
	char *quote_prefix;
	char *signature_file;
	char *templates_dir;
};

/* MIME type → external command (0.3.2). mime is "type/subtype". */
struct clif_filter_entry {
	char *mime;
	char *command;
};

struct clif_filters_cfg {
	struct clif_filter_entry *entries;
	size_t count;
	int timeout_ms;	  /* wall-clock deadline for each filter */
	size_t max_output; /* stdout/stderr cap passed to tam_exec */
};

struct clif_config {
	struct clif_ui ui;
	struct clif_messages_cfg messages;
	struct clif_view_cfg view;
	struct clif_compose_cfg compose;
	struct clif_filters_cfg filters;
};

/* Fill cfg with built-in defaults. 0 on success, -1 on out of memory. */
int clif_config_init(struct clif_config *cfg);

/* Free owned strings in cfg and restore defaults. Safe on a zeroed cfg. */
void clif_config_free(struct clif_config *cfg);

/* Parse INI text into cfg (initialized by the caller). 0 on success;
 * -1 with a message in err ("line N: ...") otherwise. cfg must be freed
 * either way. */
int clif_config_parse(const char *text, struct clif_config *cfg, char *err,
                      size_t errlen);

/* Read path and parse it into cfg. A missing file is not an error: cfg
 * stays at defaults and *found is false. 0 on success; -1 with a message
 * in err ("<path>: ...") otherwise. */
int clif_config_load(const char *path, struct clif_config *cfg, bool *found,
                     char *err, size_t errlen);

/* Load the default tam-clif.ini from $XDG_CONFIG_HOME/tamlinux/tam-clif/
 * (or the XDG fallback). path_out, when not NULL, receives a malloc'd copy
 * of the path used (even when the file is missing); the caller frees it.
 * 0 on success; -1 with a message in err otherwise. */
int clif_config_load_default(struct clif_config *cfg, bool *found,
                             char **path_out, char *err, size_t errlen);

const char *clif_ascii_name(enum clif_ascii a);

#endif
