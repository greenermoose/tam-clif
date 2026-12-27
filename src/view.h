/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: embedded MIME message pager (0.3.1).
 *
 * Opens a Maildir message, walks its MIME tree, and renders plain-text
 * lines for the Messages pane. Ephemeral: session-owned, not part of
 * stable-identity state. Non-plain parts use [filters] when configured.
 */
#ifndef TAM_CLIF_VIEW_H
#define TAM_CLIF_VIEW_H

#include <stdbool.h>
#include <stddef.h>

#include "config.h"
#include "filter.h"
#include "mime.h"
#include "raw.h"

#define CLIF_VIEW_LEAVES_MAX 256

struct clif_view {
	bool open;
	struct clif_raw raw;
	struct clif_mime mime;
	struct clif_mime_part *leaves[CLIF_VIEW_LEAVES_MAX];
	size_t leaf_count;
	size_t part_index;
	size_t offset;
	bool show_raw_headers;
	char **lines;
	size_t line_count;
	size_t line_cap;
	char title[1024];
	/* Short filter note for the status bar; empty when unused. */
	char filter_status[96];
	/* Filters on an event loop. With defer_filters set (it outlives open
	 * and close), a rebuild never runs one: it asks through filter_wanted
	 * and shows the output once the caller has handed it back. `serial`
	 * changes with every open and close. */
	bool defer_filters;
	bool filter_wanted;
	unsigned serial;
	bool filtered;       /* `output` holds the run for filtered_part */
	size_t filtered_part;
	int wrap; /* width of the last rebuild, for the filter output */
	struct clif_filter_result output;
};

void clif_view_init(struct clif_view *v);
void clif_view_close(struct clif_view *v);

/* Load and parse filename under an open mailbox. 0 on success. */
int clif_view_open(struct clif_view *v, int mailboxfd, const char *filename,
                   const struct clif_config *cfg, int cols);

/* Rebuild display lines after wrap, part, or header-toggle changes. */
int clif_view_rebuild(struct clif_view *v, const struct clif_config *cfg,
                      int cols);

/* Scroll by step lines (LONG_MIN/MAX jump ends). 1 when offset changed. */
int clif_view_scroll(struct clif_view *v, long step, size_t shown);

/* Cycle leaf parts; rebuilds lines. 1 when the part changed. */
int clif_view_cycle_part(struct clif_view *v, int dir,
                         const struct clif_config *cfg, int cols);

/* Toggle raw RFC 5322 headers vs configured header fields. */
int clif_view_toggle_headers(struct clif_view *v,
                             const struct clif_config *cfg, int cols);

/* Save the leaf part at `leaf` into `dirpath` (NULL or "" selects ".")
 * and report through the status bar. 1 when saved, 0 when refused with a
 * reason, -1 on misuse. */
int clif_view_save_part(struct clif_view *v, size_t leaf,
                        const char *dirpath);

const struct clif_mime_part *clif_view_current_part(const struct clif_view *v);

/* The filter the current part needs while filter_wanted is set. */
const struct clif_filter_entry *
clif_view_filter_request(const struct clif_view *v,
                         const struct clif_config *cfg,
                         const void **data, size_t *len);

/* Take over the result for part_index; call clif_view_rebuild next. */
void clif_view_filtered(struct clif_view *v, size_t part_index,
                        struct clif_filter_result *out);

#endif
