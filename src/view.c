/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: embedded MIME message pager.
 *
 * Collects leaf MIME parts, prefers text/plain under multipart/alternative
 * on open, and builds wrapped display lines from configured headers (or raw
 * headers when toggled) plus the current part body. Non-plain parts run
 * through [filters] when configured, else a one-line stub.
 */
#include "view.h"

#include "attach.h"
#include "filter.h"
#include "header.h"
#include "maildir.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <tam_time.h>

void clif_view_init(struct clif_view *v)
{
	memset(v, 0, sizeof *v);
}

static void free_lines(struct clif_view *v)
{
	for (size_t i = 0; i < v->line_count; i++)
		free(v->lines[i]);
	free(v->lines);
	v->lines = NULL;
	v->line_count = 0;
	v->line_cap = 0;
}

void clif_view_close(struct clif_view *v)
{
	if (!v)
		return;
	free_lines(v);
	clif_mime_free(&v->mime);
	clif_raw_free(&v->raw);
	clif_filter_result_free(&v->output);
	bool defer = v->defer_filters;
	unsigned serial = v->serial;
	memset(v, 0, sizeof *v);
	v->defer_filters = defer;
	v->serial = serial + 1;
}

static int push_line(struct clif_view *v, const char *text)
{
	char *dup;
	char **grown;

	if (!text)
		text = "";
	if (v->line_count == v->line_cap) {
		size_t ncap = v->line_cap ? v->line_cap * 2 : 64;
		grown = realloc(v->lines, ncap * sizeof *grown);
		if (!grown)
			return -1;
		v->lines = grown;
		v->line_cap = ncap;
	}
	dup = strdup(text);
	if (!dup)
		return -1;
	v->lines[v->line_count++] = dup;
	return 0;
}

static int eq_ci_n(const char *a, size_t alen, const char *b)
{
	size_t i;

	for (i = 0; i < alen && b[i]; i++) {
		if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i]))
			return 0;
	}
	return i == alen && b[i] == '\0';
}

static void collect_leaves(struct clif_mime_part *part, struct clif_view *v,
                           bool under_alt, size_t *plain_alt)
{
	if (!part || v->leaf_count >= CLIF_VIEW_LEAVES_MAX)
		return;
	if (part->child_count == 0) {
		size_t idx = v->leaf_count++;

		v->leaves[idx] = part;
		if (under_alt && strcmp(part->type, "text") == 0 &&
		    strcmp(part->subtype, "plain") == 0 && *plain_alt == SIZE_MAX)
			*plain_alt = idx;
		return;
	}
	bool alt = under_alt ||
		(strcmp(part->type, "multipart") == 0 &&
		 strcmp(part->subtype, "alternative") == 0);
	for (size_t i = 0; i < part->child_count; i++)
		collect_leaves(&part->children[i], v, alt, plain_alt);
}

static int wrap_width(const struct clif_config *cfg, int cols)
{
	int w = cfg && cfg->view.wrap > 0 ? cfg->view.wrap : 80;

	if (cols > 0 && w > cols)
		w = cols;
	if (w < 1)
		w = 1;
	return w;
}

static int append_wrapped(struct clif_view *v, const char *data, size_t len,
                          int width)
{
	size_t i = 0;

	while (i < len) {
		size_t start = i;
		size_t end;
		char buf[4096];
		size_t out = 0;
		int cells = 0;

		while (i < len && (data[i] == '\r' || data[i] == '\n'))
			i++;
		if (i >= len)
			break;
		start = i;
		while (i < len && data[i] != '\n' && data[i] != '\r')
			i++;
		end = i;
		if (start == end) {
			if (push_line(v, "") < 0)
				return -1;
			continue;
		}
		while (start < end) {
			unsigned char c = (unsigned char)data[start];
			int need = c < 0x20 || c == 0x7f ? 1 : 1;

			if (cells + need > width && cells > 0) {
				buf[out] = '\0';
				if (push_line(v, buf) < 0)
					return -1;
				out = 0;
				cells = 0;
			}
			if (c < 0x20 || c == 0x7f) {
				if (out + 1 >= sizeof buf) {
					buf[out] = '\0';
					if (push_line(v, buf) < 0)
						return -1;
					out = 0;
					cells = 0;
				}
				buf[out++] = '?';
			} else {
				if (out + 1 >= sizeof buf) {
					buf[out] = '\0';
					if (push_line(v, buf) < 0)
						return -1;
					out = 0;
					cells = 0;
				}
				buf[out++] = (char)c;
			}
			cells += need;
			start++;
		}
		if (out > 0 || cells == 0) {
			buf[out] = '\0';
			if (push_line(v, buf) < 0)
				return -1;
		}
	}
	return 0;
}

static void format_addr(char *out, size_t outlen, const struct clif_addr *a)
{
	if (a->name[0] && a->addr[0])
		snprintf(out, outlen, "%s <%s>", a->name, a->addr);
	else if (a->addr[0])
		snprintf(out, outlen, "%s", a->addr);
	else if (a->name[0])
		snprintf(out, outlen, "%s", a->name);
	else
		out[0] = '\0';
}

static void format_addr_list(char *out, size_t outlen,
                             const struct clif_addr_list *list)
{
	size_t used = 0;

	out[0] = '\0';
	for (size_t i = 0; i < list->count; i++) {
		char one[CLIF_NAME_MAX + CLIF_ADDR_MAX + 8];

		format_addr(one, sizeof one, &list->items[i]);
		if (!one[0])
			continue;
		size_t need = strlen(one) + (used ? 2 : 0);
		if (used + need + 1 > outlen)
			break;
		if (used) {
			out[used++] = ',';
			out[used++] = ' ';
		}
		memcpy(out + used, one, strlen(one) + 1);
		used += strlen(one);
	}
}

static void format_date_line(char *out, size_t outlen,
                             const struct clif_header *h)
{
	tam_datetime_t dt;

	if (!h->has_date ||
	    tam_instant_to_utc(h->date, &dt) < 0) {
		out[0] = '\0';
		return;
	}
	snprintf(out, outlen, "%04d-%02d-%02d %02d:%02d:%02d",
	         (int)dt.year, dt.month, dt.day, dt.hour, dt.minute, dt.second);
}

static int append_configured_headers(struct clif_view *v,
                                     const struct clif_config *cfg,
                                     const struct clif_header *h, int width)
{
	const char *list = cfg && cfg->view.headers ? cfg->view.headers
	                                            : "From To Cc Date Subject";
	const char *p = list;

	while (*p) {
		while (*p == ' ' || *p == '\t')
			p++;
		if (!*p)
			break;
		const char *start = p;
		while (*p && *p != ' ' && *p != '\t')
			p++;
		size_t n = (size_t)(p - start);
		char value[CLIF_TEXT_MAX];
		char line[CLIF_TEXT_MAX + 32];
		const char *label = NULL;
		int wrote;

		value[0] = '\0';
		if (eq_ci_n(start, n, "From")) {
			label = "From";
			if (h->has_from)
				format_addr(value, sizeof value, &h->from);
		} else if (eq_ci_n(start, n, "To")) {
			label = "To";
			format_addr_list(value, sizeof value, &h->to);
		} else if (eq_ci_n(start, n, "Cc")) {
			label = "Cc";
			format_addr_list(value, sizeof value, &h->cc);
		} else if (eq_ci_n(start, n, "Date")) {
			label = "Date";
			format_date_line(value, sizeof value, h);
		} else if (eq_ci_n(start, n, "Subject")) {
			label = "Subject";
			snprintf(value, sizeof value, "%s", h->subject);
		} else if (eq_ci_n(start, n, "Message-ID")) {
			label = "Message-ID";
			snprintf(value, sizeof value, "%s", h->message_id);
		} else {
			continue;
		}
		if (!value[0])
			continue;
		wrote = snprintf(line, sizeof line, "%s: %s", label, value);
		if (wrote < 0)
			continue;
		if (append_wrapped(v, line, strlen(line), width) < 0)
			return -1;
	}
	return push_line(v, "");
}

static int append_raw_headers(struct clif_view *v, int width)
{
	if (append_wrapped(v, v->raw.bytes, v->raw.len, width) < 0)
		return -1;
	return push_line(v, "");
}

static void set_filter_status(struct clif_view *v, const char *msg)
{
	if (!v)
		return;
	if (!msg)
		msg = "";
	snprintf(v->filter_status, sizeof v->filter_status, "%s", msg);
}

static void part_bytes(const struct clif_mime_part *part, const char **data,
                       size_t *len)
{
	if (part->decoded) {
		*data = (const char *)part->decoded;
		*len = part->decoded_len;
	} else {
		*data = part->raw ? part->raw : "";
		*len = part->raw_len;
	}
}

/* Show how a filter run went, and its output. */
static int append_filtered(struct clif_view *v,
                           const struct clif_mime_part *part,
                           const struct clif_filter_result *res)
{
	enum clif_filter_outcome outcome = res->outcome;

	if (outcome == CLIF_FILTER_TIMEOUT)
		set_filter_status(v, "filter timed out");
	else if (outcome == CLIF_FILTER_TRUNCATED)
		set_filter_status(v, "filter truncated");
	else if (outcome == CLIF_FILTER_OK)
		snprintf(v->filter_status, sizeof v->filter_status,
		         "filtered %.40s/%.40s",
		         part->type[0] ? part->type : "?",
		         part->subtype[0] ? part->subtype : "?");
	else
		set_filter_status(v, "filter failed");

	if (res->stdout_buf && res->stdout_len > 0)
		return append_wrapped(v, res->stdout_buf, res->stdout_len,
		                      v->wrap);
	if (outcome == CLIF_FILTER_TIMEOUT)
		return push_line(v, "[filter timed out]");
	if (outcome != CLIF_FILTER_OK)
		return push_line(v, "[filter failed]");
	return push_line(v, "");
}

static int append_part_body(struct clif_view *v, const struct clif_mime_part *part,
                            const struct clif_config *cfg, int width)
{
	char stub[192];
	char note[96];
	const char *data;
	size_t len;
	const struct clif_filter_entry *entry;
	struct clif_filter_result fres;
	int rc;

	v->filter_wanted = false;
	v->wrap = width;
	set_filter_status(v, NULL);
	if (!part)
		return push_line(v, "(no part)");
	part_bytes(part, &data, &len);
	if (strcmp(part->type, "text") == 0 &&
	    strcmp(part->subtype, "plain") == 0)
		return append_wrapped(v, data, len, width);

	entry = clif_filter_lookup(cfg, part->type, part->subtype);
	if (!entry) {
		snprintf(stub, sizeof stub, "[%s/%s  %zu bytes]",
		         part->type[0] ? part->type : "?",
		         part->subtype[0] ? part->subtype : "?", len);
		return push_line(v, stub);
	}

	snprintf(note, sizeof note, "filtering %.40s/%.40s",
	         part->type[0] ? part->type : "?",
	         part->subtype[0] ? part->subtype : "?");
	set_filter_status(v, note);

	if (v->defer_filters) {
		if (v->filtered && v->filtered_part == v->part_index)
			return append_filtered(v, part, &v->output);
		v->filter_wanted = true;
		return push_line(v, "[filtering...]");
	}
	/* A failed start leaves its outcome in fres, which is shown. */
	(void)clif_filter_run(cfg, entry, data, len, &fres);
	rc = append_filtered(v, part, &fres);
	clif_filter_result_free(&fres);
	return rc;
}

static int append_attachments(struct clif_view *v)
{
	size_t count = 0;
	size_t i;
	char line[256];
	char safe[CLIF_ATTACH_SAFE_MAX];
	int wrote;

	for (i = 0; i < v->leaf_count; i++) {
		if (clif_attach_is_listable(v->leaves[i]))
			count++;
	}
	if (count == 0)
		return 0;
	wrote = snprintf(line, sizeof line, "Attachments (%zu):", count);
	if (wrote < 0 || (size_t)wrote >= sizeof line)
		return -1;
	if (push_line(v, line) < 0)
		return -1;
	for (i = 0; i < v->leaf_count; i++) {
		const struct clif_mime_part *p = v->leaves[i];
		const char *name;
		size_t size;

		if (!clif_attach_is_listable(p))
			continue;
		size = p->decoded ? p->decoded_len : p->raw_len;
		if (p->filename[0] != '\0' &&
		    clif_attach_sanitize(p->filename, safe, sizeof safe,
		                         NULL, 0) == 0)
			name = safe;
		else if (p->filename[0] != '\0')
			name = "(unsafe name withheld)";
		else
			name = "(no name)";
		wrote = snprintf(line, sizeof line, "[%zu] %s/%s  %zu bytes  %s%s",
		                 i + 1, p->type[0] ? p->type : "?",
		                 p->subtype[0] ? p->subtype : "?", size, name,
		                 i == v->part_index ? " *" : "");
		if (wrote < 0 || (size_t)wrote >= sizeof line)
			return -1;
		if (push_line(v, line) < 0)
			return -1;
	}
	return push_line(v, "");
}

int clif_view_save_part(struct clif_view *v, size_t leaf,
                        const char *dirpath)
{
	const struct clif_mime_part *part;
	char saved[4096];
	char reason[128];

	if (!v || !v->open)
		return -1;
	if (leaf >= v->leaf_count) {
		set_filter_status(v, "no such part");
		return 0;
	}
	part = v->leaves[leaf];
	if (clif_attach_save(part, leaf, dirpath, saved, sizeof saved,
	                     reason, sizeof reason) == 0) {
		snprintf(v->filter_status, sizeof v->filter_status,
		         "saved %.80s", saved[0] ? saved : "(attachment)");
		return 1;
	}
	snprintf(v->filter_status, sizeof v->filter_status, "not saved: %.80s",
	         reason[0] ? reason : "refused");
	return 0;
}

int clif_view_rebuild(struct clif_view *v, const struct clif_config *cfg,
                      int cols)
{
	struct clif_header *hdr;
	int width;
	const struct clif_mime_part *part;

	if (!v || !v->open)
		return -1;
	free_lines(v);
	v->filter_status[0] = '\0';
	width = wrap_width(cfg, cols);
	part = clif_view_current_part(v);

	if (v->show_raw_headers) {
		if (append_raw_headers(v, width) < 0)
			return -1;
	} else {
		hdr = malloc(sizeof *hdr);
		if (!hdr)
			return -1;
		clif_header_parse(&v->raw, hdr);
		snprintf(v->title, sizeof v->title, "%s",
		         hdr->subject[0] ? hdr->subject : "(no subject)");
		if (append_configured_headers(v, cfg, hdr, width) < 0) {
			free(hdr);
			return -1;
		}
		free(hdr);
	}
	if (append_attachments(v) < 0)
		return -1;
	if (append_part_body(v, part, cfg, width) < 0)
		return -1;
	if (v->offset > v->line_count)
		v->offset = v->line_count;
	return 0;
}

int clif_view_open(struct clif_view *v, int mailboxfd, const char *filename,
                   const struct clif_config *cfg, int cols)
{
	size_t plain_alt = SIZE_MAX;

	if (!v || mailboxfd < 0 || !filename)
		return -1;
	clif_view_close(v);
	if (clif_maildir_raw_full(mailboxfd, filename, 0, &v->raw) < 0)
		return -1;
	clif_mime_parse(&v->raw, &v->mime);
	collect_leaves(&v->mime.root, v, false, &plain_alt);
	if (v->leaf_count == 0) {
		v->leaves[0] = &v->mime.root;
		v->leaf_count = 1;
	}
	v->part_index = plain_alt != SIZE_MAX ? plain_alt : 0;
	v->offset = 0;
	v->show_raw_headers = false;
	v->open = true;
	snprintf(v->title, sizeof v->title, "%s", filename);
	if (clif_view_rebuild(v, cfg, cols) < 0) {
		clif_view_close(v);
		return -1;
	}
	return 0;
}

int clif_view_scroll(struct clif_view *v, long step, size_t shown)
{
	size_t max_top;
	size_t next;

	if (!v || !v->open)
		return 0;
	if (shown == 0)
		shown = 1;
	max_top = v->line_count > shown ? v->line_count - shown : 0;
	if (step == LONG_MIN)
		next = 0;
	else if (step == LONG_MAX)
		next = max_top;
	else if (step < 0) {
		size_t back = (size_t)(-step);
		next = v->offset > back ? v->offset - back : 0;
	} else {
		size_t forward = (size_t)step;
		next = v->offset + forward;
		if (next > max_top)
			next = max_top;
	}
	if (next == v->offset)
		return 0;
	v->offset = next;
	return 1;
}

int clif_view_cycle_part(struct clif_view *v, int dir,
                         const struct clif_config *cfg, int cols)
{
	size_t next;

	if (!v || !v->open || v->leaf_count == 0)
		return 0;
	if (dir > 0)
		next = (v->part_index + 1) % v->leaf_count;
	else
		next = (v->part_index + v->leaf_count - 1) % v->leaf_count;
	if (next == v->part_index)
		return 0;
	v->part_index = next;
	v->offset = 0;
	if (clif_view_rebuild(v, cfg, cols) < 0)
		return -1;
	return 1;
}

int clif_view_toggle_headers(struct clif_view *v,
                             const struct clif_config *cfg, int cols)
{
	if (!v || !v->open)
		return 0;
	v->show_raw_headers = !v->show_raw_headers;
	v->offset = 0;
	if (clif_view_rebuild(v, cfg, cols) < 0)
		return -1;
	return 1;
}

const struct clif_mime_part *clif_view_current_part(const struct clif_view *v)
{
	if (!v || !v->open || v->part_index >= v->leaf_count)
		return NULL;
	return v->leaves[v->part_index];
}

const struct clif_filter_entry *
clif_view_filter_request(const struct clif_view *v,
                         const struct clif_config *cfg,
                         const void **data, size_t *len)
{
	const struct clif_mime_part *part = clif_view_current_part(v);
	const char *bytes;

	if (!part || !v->filter_wanted)
		return NULL;
	part_bytes(part, &bytes, len);
	*data = bytes;
	return clif_filter_lookup(cfg, part->type, part->subtype);
}

void clif_view_filtered(struct clif_view *v, size_t part_index,
                        struct clif_filter_result *out)
{
	clif_filter_result_free(&v->output);
	v->output = *out;
	memset(out, 0, sizeof *out);
	v->filtered = true;
	v->filtered_part = part_index;
	v->filter_wanted = false;
}
