/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "attach.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <tam.h>

static void set_reason(char *reason, size_t reasonlen, const char *msg)
{
	if (!reason || reasonlen == 0)
		return;
	snprintf(reason, reasonlen, "%s", msg ? msg : "");
}

int clif_attach_is_listable(const struct clif_mime_part *part)
{
	int plain_text, plain_html;

	if (!part || part->child_count != 0 || part->type[0] == '\0')
		return 0;
	if (strcmp(part->type, "multipart") == 0)
		return 0;
	if (part->disp_attachment || part->filename[0] != '\0')
		return 1;
	plain_text = strcmp(part->type, "text") == 0 &&
	             strcmp(part->subtype, "plain") == 0;
	plain_html = strcmp(part->type, "text") == 0 &&
	             strcmp(part->subtype, "html") == 0;
	return !plain_text && !plain_html;
}

/* Shell metacharacters refused even though saving never runs a shell:
 * names stay safe if they later reach one. ASCII space stays allowed. */
static int refused_char(char c)
{
	unsigned char u = (unsigned char)c;

	if (u < 0x20 || u == 0x7f)
		return 1;
	if (c == '/' || c == '\\')
		return 1;
	return strchr(";|&$\"'`(){}<>!*?~#", c) != NULL;
}

int clif_attach_sanitize(const char *name, char *out, size_t outlen,
                         char *reason, size_t reasonlen)
{
	size_t i, keep;

	set_reason(reason, reasonlen, "");
	if (!name || name[0] == '\0') {
		set_reason(reason, reasonlen, "empty filename");
		return -1;
	}
	if (!out || outlen == 0) {
		set_reason(reason, reasonlen, "no room for filename");
		return -1;
	}
	keep = strlen(name);
	if (keep >= outlen)
		keep = outlen - 1;
	for (i = 0; i < keep; i++) {
		if (refused_char(name[i])) {
			set_reason(reason, reasonlen,
			           name[i] == '/' ? "path separator in name"
			                          : "unsafe character in name");
			return -1;
		}
	}
	if (keep == 1 && name[0] == '.') {
		set_reason(reason, reasonlen, "hidden file");
		return -1;
	}
	if (keep == 2 && name[0] == '.' && name[1] == '.') {
		set_reason(reason, reasonlen, "parent directory");
		return -1;
	}
	if (name[0] == '.') {
		set_reason(reason, reasonlen, "hidden file");
		return -1;
	}
	memcpy(out, name, keep);
	out[keep] = '\0';
	return 0;
}

int clif_attach_outbound_name(const char *name, char *reason,
                              size_t reasonlen)
{
	size_t len;

	set_reason(reason, reasonlen, "");
	if (!name || name[0] == '\0') {
		set_reason(reason, reasonlen, "empty filename");
		return -1;
	}
	len = strlen(name);
	if (len > CLIF_ATTACH_NAME_MAX) {
		set_reason(reason, reasonlen, "filename too long");
		return -1;
	}
	if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0) {
		set_reason(reason, reasonlen, "invalid filename");
		return -1;
	}
	for (size_t i = 0; i < len; i++) {
		unsigned char c = (unsigned char)name[i];

		if (c < 0x20 || c == 0x7f || c == '/') {
			set_reason(reason, reasonlen,
			           "unsafe character in name");
			return -1;
		}
	}
	return 0;
}

int clif_attach_path_ok(const char *path, char *reason, size_t reasonlen)
{
	const char *base;
	size_t len;

	set_reason(reason, reasonlen, "");
	if (!path || path[0] == '\0') {
		set_reason(reason, reasonlen, "empty path");
		return -1;
	}
	len = strlen(path);
	if (len > CLIF_ATTACH_PATH_MAX) {
		set_reason(reason, reasonlen, "path too long");
		return -1;
	}
	if (path[0] != '/') {
		set_reason(reason, reasonlen, "path is not absolute");
		return -1;
	}
	base = strrchr(path, '/') + 1;
	return clif_attach_outbound_name(base, reason, reasonlen);
}

int clif_attach_resolve(const char *input, char *out, size_t outlen,
                        size_t *size_out, char *reason, size_t reasonlen)
{
	char *canon;
	struct stat st;

	set_reason(reason, reasonlen, "");
	if (size_out)
		*size_out = 0;
	if (!out || outlen == 0) {
		set_reason(reason, reasonlen, "no room for path");
		return -1;
	}
	out[0] = '\0';
	if (!input || input[0] == '\0') {
		set_reason(reason, reasonlen, "empty path");
		return -1;
	}
	canon = realpath(input, NULL);
	if (!canon) {
		set_reason(reason, reasonlen, "no such file");
		return -1;
	}
	if (strlen(canon) > CLIF_ATTACH_PATH_MAX ||
	    strlen(canon) + 1 > outlen) {
		free(canon);
		set_reason(reason, reasonlen, "path too long");
		return -1;
	}
	if (stat(canon, &st) < 0 || !S_ISREG(st.st_mode)) {
		free(canon);
		set_reason(reason, reasonlen, "not a regular file");
		return -1;
	}
	if (st.st_size < 0 ||
	    (unsigned long long)st.st_size > CLIF_ATTACH_FILE_MAX) {
		free(canon);
		set_reason(reason, reasonlen, "file too large");
		return -1;
	}
	if (clif_attach_path_ok(canon, reason, reasonlen) < 0) {
		free(canon);
		return -1;
	}
	memcpy(out, canon, strlen(canon) + 1);
	if (size_out)
		*size_out = (size_t)st.st_size;
	free(canon);
	return 0;
}

size_t clif_attach_total(const char *const *paths, size_t count)
{
	size_t total = 0;

	if (!paths)
		return 0;
	for (size_t i = 0; i < count; i++) {
		struct stat st;

		if (!paths[i] || stat(paths[i], &st) < 0 ||
		    !S_ISREG(st.st_mode) || st.st_size <= 0)
			continue;
		if ((unsigned long long)st.st_size >
		    (unsigned long long)(SIZE_MAX - total))
			return SIZE_MAX;
		total += (size_t)st.st_size;
	}
	return total;
}

/* Decoded bytes are authoritative; without them there is nothing safe to
 * write (7bit/8bit/binary fall back to the raw span, anything else that
 * failed to decode is refused). */
static int part_data(const struct clif_mime_part *part, const void **data,
                     size_t *len, char *reason, size_t reasonlen)
{
	if (!part) {
		set_reason(reason, reasonlen, "no part");
		return -1;
	}
	if (part->decoded) {
		*data = part->decoded;
		*len = part->decoded_len;
		return 0;
	}
	if (part->encoding == CLIF_MIME_ENC_7BIT ||
	    part->encoding == CLIF_MIME_ENC_8BIT ||
	    part->encoding == CLIF_MIME_ENC_BINARY) {
		*data = part->raw ? part->raw : "";
		*len = part->raw ? part->raw_len : 0;
		return 0;
	}
	set_reason(reason, reasonlen, "part could not be decoded");
	return -1;
}

/* Derived fallback names are built safe, never sanitized from input. */
static void fallback_name(const struct clif_mime_part *part, size_t leaf,
                          char *out, size_t outlen)
{
	size_t i, n = 0;
	int wrote = snprintf(out, outlen, "part-%zu", leaf);

	if (wrote < 0 || (size_t)wrote >= outlen) {
		snprintf(out, outlen, "part");
		return;
	}
	n = (size_t)wrote;
	if (n + 5 >= outlen)
		return;
	out[n++] = '.';
	for (i = 0; part->subtype[i] && n + 1 < outlen && i < 16; i++) {
		char c = part->subtype[i];
		if (c >= 'A' && c <= 'Z')
			c = (char)(c - 'A' + 'a');
		if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))
			out[n++] = c;
	}
	if (n > 0 && out[n - 1] == '.') {
		if (n + 3 < outlen) {
			out[n++] = 'b';
			out[n++] = 'i';
			out[n++] = 'n';
		}
	}
	out[n] = '\0';
}

/* Full path joining; dirpath holds no attacker bytes (it names an existing
 * directory), and the leaf holds no '/'. Bounded attempts keep a hostile
 * pre-created tree from spinning us. */
static int join_unique(const char *dir, const char *base, char *out,
                       size_t outlen, char *reason, size_t reasonlen)
{
	char stem[CLIF_ATTACH_SAFE_MAX];
	char ext[CLIF_ATTACH_SAFE_MAX];
	const char *dot = strrchr(base, '.');
	size_t stemlen, i;

	if (dot && dot != base) {
		stemlen = (size_t)(dot - base);
		if (stemlen >= sizeof stem)
			stemlen = sizeof stem - 1;
		memcpy(stem, base, stemlen);
		stem[stemlen] = '\0';
		snprintf(ext, sizeof ext, "%s", dot);
	} else {
		snprintf(stem, sizeof stem, "%s", base);
		ext[0] = '\0';
	}
	for (i = 0; i < 100; i++) {
		char full[4096];
		struct stat st;
		int wrote = i == 0
			? snprintf(full, sizeof full, "%s/%s%s", dir, stem,
			           ext)
			: snprintf(full, sizeof full, "%s/%s-%zu%s", dir,
			           stem, i, ext);

		if (wrote < 0 || (size_t)wrote >= sizeof full) {
			set_reason(reason, reasonlen,
			           "destination path too long");
			return -1;
		}
		if (lstat(full, &st) < 0) {
			if (errno != ENOENT) {
				set_reason(reason, reasonlen,
				           "cannot check destination");
				return -1;
			}
			if ((size_t)wrote >= outlen) {
				set_reason(reason, reasonlen,
				           "destination path too long");
				return -1;
			}
			memcpy(out, full, (size_t)wrote + 1);
			return 0;
		}
	}
	set_reason(reason, reasonlen, "no free name in destination");
	return -1;
}

int clif_attach_save(const struct clif_mime_part *part, size_t leaf,
                     const char *dirpath, char *saved, size_t savedlen,
                     char *reason, size_t reasonlen)
{
	const void *data;
	size_t len;
	char base[CLIF_ATTACH_SAFE_MAX];
	char full[4096];
	struct stat st;

	set_reason(reason, reasonlen, "");
	if (!saved || savedlen == 0) {
		set_reason(reason, reasonlen, "no room for saved path");
		return -1;
	}
	saved[0] = '\0';
	if (!dirpath || dirpath[0] == '\0')
		dirpath = ".";
	if (stat(dirpath, &st) < 0 || !S_ISDIR(st.st_mode)) {
		set_reason(reason, reasonlen, "destination is not a directory");
		return -1;
	}
	if (part_data(part, &data, &len, reason, reasonlen) < 0)
		return -1;
	if (part && part->filename[0] != '\0') {
		if (clif_attach_sanitize(part->filename, base, sizeof base,
		                         reason, reasonlen) < 0)
			return -1;
	} else {
		fallback_name(part, leaf, base, sizeof base);
	}
	if (join_unique(dirpath, base, full, sizeof full, reason,
	                reasonlen) < 0)
		return -1;
	if (tam_fs_write_atomic(full, data, len, 0, 0600) < 0) {
		set_reason(reason, reasonlen, "write failed");
		return -1;
	}
	if (strlen(full) >= savedlen) {
		set_reason(reason, reasonlen, "destination path too long");
		return -1;
	}
	snprintf(saved, savedlen, "%s", full);
	return 0;
}
