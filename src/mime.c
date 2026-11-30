/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "mime.h"

#include <errno.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <tam_b64.h>

struct parse_ctx {
	unsigned depth_max;
	size_t decoded_max;
	size_t decoded_used;
	unsigned problems;
};

static void part_clear(struct clif_mime_part *p)
{
	*p = (struct clif_mime_part){ 0 };
}

static void part_free(struct clif_mime_part *p)
{
	if (!p)
		return;
	free(p->decoded);
	for (size_t i = 0; i < p->child_count; i++)
		part_free(&p->children[i]);
	free(p->children);
	part_clear(p);
}

static void note(struct parse_ctx *ctx, struct clif_mime_part *p, unsigned bit)
{
	p->problems |= bit;
	ctx->problems |= bit;
}

static bool is_wsp(char c)
{
	return c == ' ' || c == '\t';
}

static int hex_val(char c)
{
	if (c >= '0' && c <= '9')
		return c - '0';
	if (c >= 'A' && c <= 'F')
		return c - 'A' + 10;
	if (c >= 'a' && c <= 'f')
		return c - 'a' + 10;
	return -1;
}

static void lower_copy(char *out, size_t outlen, const char *in, size_t len)
{
	size_t n = len < outlen - 1 ? len : outlen - 1;
	for (size_t i = 0; i < n; i++) {
		char c = in[i];
		if (c >= 'A' && c <= 'Z')
			c = (char)(c - 'A' + 'a');
		out[i] = c;
	}
	out[n] = '\0';
}

static bool name_eq(const char *a, size_t alen, const char *b)
{
	size_t blen = strlen(b);
	if (alen != blen)
		return false;
	for (size_t i = 0; i < alen; i++) {
		char c = a[i];
		if (c >= 'A' && c <= 'Z')
			c = (char)(c - 'A' + 'a');
		if (c != b[i])
			return false;
	}
	return true;
}

/* Split [data, data+len) into headers and body at the blank line. */
static void split_headers(const char *data, size_t len, size_t *hdr_len,
                          size_t *body_off)
{
	size_t line = 0;
	for (size_t i = 0; i < len; i++) {
		if (data[i] != '\n')
			continue;
		if (i == line || (i == line + 1 && data[line] == '\r')) {
			*hdr_len = line;
			*body_off = i + 1;
			return;
		}
		line = i + 1;
	}
	*hdr_len = len;
	*body_off = len;
}

static size_t match_field(const char *line, size_t len, const char *field)
{
	size_t flen = strlen(field);
	if (len <= flen)
		return 0;
	for (size_t i = 0; i < flen; i++) {
		unsigned char a = (unsigned char)line[i];
		unsigned char b = (unsigned char)field[i];
		if (a >= 'A' && a <= 'Z')
			a = (unsigned char)(a - 'A' + 'a');
		if (b >= 'A' && b <= 'Z')
			b = (unsigned char)(b - 'A' + 'a');
		if (a != b)
			return 0;
	}
	size_t i = flen;
	while (i < len && is_wsp(line[i]))
		i++;
	return i < len && line[i] == ':' ? i + 1 : 0;
}

/* Unfold a field value into out (capped). Returns length, or (size_t)-1. */
static size_t unfold_field(const char *hdr, size_t hdr_len, const char *name,
                           char *out, size_t outlen)
{
	if (outlen == 0)
		return (size_t)-1;
	size_t cap = outlen - 1;
	for (size_t i = 0; i < hdr_len;) {
		const char *nl = memchr(hdr + i, '\n', hdr_len - i);
		size_t eol = nl ? (size_t)(nl - hdr) : hdr_len;
		size_t value = is_wsp(hdr[i]) ? 0 : match_field(hdr + i, eol - i, name);
		if (value == 0) {
			i = eol + 1;
			continue;
		}
		size_t n = 0, kept = 0;
		for (size_t p = i + value; p < hdr_len; p++) {
			char c = hdr[p];
			if (c == '\r' && p + 1 < hdr_len && hdr[p + 1] == '\n')
				continue;
			if (c == '\n') {
				if (p + 1 < hdr_len && is_wsp(hdr[p + 1]))
					continue;
				break;
			}
			if (n == 0 && is_wsp(c))
				continue;
			if (n >= cap)
				break;
			out[n++] = c;
			if (!is_wsp(c))
				kept = n;
		}
		out[kept] = '\0';
		return kept;
	}
	out[0] = '\0';
	return 0;
}

static void skip_wsp_and_semi(const char **p, const char *end)
{
	while (*p < end && (is_wsp(**p) || **p == ';'))
		(*p)++;
}

static bool read_token(const char **p, const char *end, const char **start,
                       size_t *len)
{
	skip_wsp_and_semi(p, end);
	if (*p >= end)
		return false;
	*start = *p;
	while (*p < end && **p != ';' && **p != '/' && **p != '=' &&
	       !is_wsp(**p))
		(*p)++;
	*len = (size_t)(*p - *start);
	return *len > 0;
}

static bool read_param_value(const char **p, const char *end, const char **start,
                             size_t *len)
{
	skip_wsp_and_semi(p, end);
	if (*p < end && **p == '=')
		(*p)++;
	skip_wsp_and_semi(p, end);
	if (*p >= end)
		return false;
	if (**p == '"') {
		(*p)++;
		*start = *p;
		while (*p < end && **p != '"')
			(*p)++;
		*len = (size_t)(*p - *start);
		if (*p < end && **p == '"')
			(*p)++;
		return true;
	}
	*start = *p;
	while (*p < end && **p != ';' && !is_wsp(**p))
		(*p)++;
	*len = (size_t)(*p - *start);
	return *len > 0;
}

static void parse_content_type(struct clif_mime_part *part, const char *hdr,
                               size_t hdr_len)
{
	char buf[CLIF_UNFOLDED_MAX];
	size_t n = unfold_field(hdr, hdr_len, "Content-Type", buf, sizeof buf);
	if (n == 0 || n == (size_t)-1) {
		memcpy(part->type, "text", 5);
		memcpy(part->subtype, "plain", 6);
		return;
	}
	const char *p = buf, *end = buf + n, *tok;
	size_t tlen;
	if (!read_token(&p, end, &tok, &tlen)) {
		memcpy(part->type, "text", 5);
		memcpy(part->subtype, "plain", 6);
		return;
	}
	lower_copy(part->type, sizeof part->type, tok, tlen);
	skip_wsp_and_semi(&p, end);
	if (p < end && *p == '/') {
		p++;
		if (read_token(&p, end, &tok, &tlen))
			lower_copy(part->subtype, sizeof part->subtype, tok, tlen);
	}
	while (p < end) {
		skip_wsp_and_semi(&p, end);
		if (!read_token(&p, end, &tok, &tlen))
			break;
		const char *val;
		size_t vlen;
		if (!read_param_value(&p, end, &val, &vlen))
			break;
		if (name_eq(tok, tlen, "charset"))
			lower_copy(part->charset, sizeof part->charset, val, vlen);
		else if (name_eq(tok, tlen, "boundary")) {
			size_t keep = vlen < sizeof part->boundary - 1
			                      ? vlen
			                      : sizeof part->boundary - 1;
			memcpy(part->boundary, val, keep);
			part->boundary[keep] = '\0';
		} else if (name_eq(tok, tlen, "name") &&
		           part->filename[0] == '\0') {
			size_t keep = vlen < sizeof part->filename - 1
			                      ? vlen
			                      : sizeof part->filename - 1;
			memcpy(part->filename, val, keep);
			part->filename[keep] = '\0';
		}
	}
}

static void parse_cte(struct clif_mime_part *part, const char *hdr, size_t hdr_len)
{
	char buf[128];
	size_t n = unfold_field(hdr, hdr_len, "Content-Transfer-Encoding", buf,
	                        sizeof buf);
	if (n == 0 || n == (size_t)-1) {
		part->encoding = CLIF_MIME_ENC_7BIT;
		return;
	}
	if (name_eq(buf, n, "7bit"))
		part->encoding = CLIF_MIME_ENC_7BIT;
	else if (name_eq(buf, n, "8bit"))
		part->encoding = CLIF_MIME_ENC_8BIT;
	else if (name_eq(buf, n, "binary"))
		part->encoding = CLIF_MIME_ENC_BINARY;
	else if (name_eq(buf, n, "quoted-printable"))
		part->encoding = CLIF_MIME_ENC_QP;
	else if (name_eq(buf, n, "base64"))
		part->encoding = CLIF_MIME_ENC_BASE64;
	else
		part->encoding = CLIF_MIME_ENC_OTHER;
}

static void parse_disposition(struct clif_mime_part *part, const char *hdr,
                              size_t hdr_len)
{
	char buf[CLIF_UNFOLDED_MAX];
	size_t n = unfold_field(hdr, hdr_len, "Content-Disposition", buf,
	                        sizeof buf);
	if (n == 0 || n == (size_t)-1)
		return;
	const char *p = buf, *end = buf + n, *tok;
	size_t tlen;
	if (read_token(&p, end, &tok, &tlen) && name_eq(tok, tlen, "attachment"))
		part->disp_attachment = true;
	while (p < end) {
		skip_wsp_and_semi(&p, end);
		if (!read_token(&p, end, &tok, &tlen))
			break;
		const char *val;
		size_t vlen;
		if (!read_param_value(&p, end, &val, &vlen))
			break;
		if (name_eq(tok, tlen, "filename")) {
			size_t keep = vlen < sizeof part->filename - 1
			                      ? vlen
			                      : sizeof part->filename - 1;
			memcpy(part->filename, val, keep);
			part->filename[keep] = '\0';
		}
	}
}

static bool decode_qp(const char *in, size_t len, unsigned char **out,
                      size_t *out_len)
{
	unsigned char *buf = malloc(len + 1);
	if (!buf)
		return false;
	size_t n = 0;
	for (size_t i = 0; i < len; i++) {
		char c = in[i];
		if (c == '=') {
			if (i + 1 < len && in[i + 1] == '\n') {
				i += 1;
				continue;
			}
			if (i + 2 < len && in[i + 1] == '\r' && in[i + 2] == '\n') {
				i += 2;
				continue;
			}
			if (i + 2 < len) {
				int hi = hex_val(in[i + 1]);
				int lo = hex_val(in[i + 2]);
				if (hi >= 0 && lo >= 0) {
					buf[n++] = (unsigned char)((hi << 4) | lo);
					i += 2;
					continue;
				}
			}
			/* Soft break without a following line, or bad =XX: keep '='. */
			buf[n++] = (unsigned char)'=';
			continue;
		}
		buf[n++] = (unsigned char)c;
	}
	buf[n] = '\0';
	*out = buf;
	*out_len = n;
	return true;
}

static bool decode_base64(const char *in, size_t len, unsigned char **out,
                          size_t *out_len)
{
	char *compact = malloc(len + 1);
	if (!compact)
		return false;
	size_t n = 0;
	for (size_t i = 0; i < len; i++) {
		unsigned char c = (unsigned char)in[i];
		if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
			continue;
		compact[n++] = (char)c;
	}
	unsigned char *decoded = tam_b64_decode(compact, n, out_len);
	free(compact);
	if (!decoded)
		return false;
	*out = decoded;
	return true;
}

static void decode_body(struct parse_ctx *ctx, struct clif_mime_part *part)
{
	if (part->encoding == CLIF_MIME_ENC_7BIT ||
	    part->encoding == CLIF_MIME_ENC_8BIT ||
	    part->encoding == CLIF_MIME_ENC_BINARY) {
		return;
	}
	if (part->encoding == CLIF_MIME_ENC_OTHER) {
		note(ctx, part, CLIF_MIME_BAD_CTE);
		return;
	}
	if (ctx->decoded_used >= ctx->decoded_max) {
		note(ctx, part, CLIF_MIME_SIZE);
		return;
	}
	size_t budget = ctx->decoded_max - ctx->decoded_used;
	unsigned char *decoded = NULL;
	size_t dlen = 0;
	bool ok = false;
	if (part->encoding == CLIF_MIME_ENC_QP)
		ok = decode_qp(part->raw, part->raw_len, &decoded, &dlen);
	else
		ok = decode_base64(part->raw, part->raw_len, &decoded, &dlen);
	if (!ok) {
		note(ctx, part, errno == ENOMEM ? CLIF_MIME_NOMEM : CLIF_MIME_BAD_CTE);
		free(decoded);
		return;
	}
	if (dlen > budget) {
		free(decoded);
		note(ctx, part, CLIF_MIME_SIZE);
		return;
	}
	part->decoded = decoded;
	part->decoded_len = dlen;
	ctx->decoded_used += dlen;
}

/* True when [p, end) starts a boundary line for `boundary`. Sets *close when
 * it is the closing delimiter. Advances *p_out past the line ending. */
static bool at_boundary(const char *p, const char *end, const char *boundary,
                        bool *close, const char **p_out)
{
	size_t blen = strlen(boundary);
	if ((size_t)(end - p) < 2 + blen || p[0] != '-' || p[1] != '-')
		return false;
	if (memcmp(p + 2, boundary, blen) != 0)
		return false;
	const char *q = p + 2 + blen;
	*close = false;
	if (q + 1 < end && q[0] == '-' && q[1] == '-') {
		*close = true;
		q += 2;
	}
	while (q < end && (q[0] == ' ' || q[0] == '\t'))
		q++;
	if (q < end && q[0] == '\r')
		q++;
	if (q < end && q[0] == '\n')
		q++;
	else if (q != end && !(*close && q == end))
		return false;
	*p_out = q;
	return true;
}

static void parse_entity(struct parse_ctx *ctx, struct clif_mime_part *part,
                         const char *hdr, size_t hdr_len, const char *body,
                         size_t body_len, unsigned depth);

static void parse_multipart(struct parse_ctx *ctx, struct clif_mime_part *part,
                            const char *body, size_t body_len, unsigned depth)
{
	if (part->boundary[0] == '\0') {
		note(ctx, part, CLIF_MIME_BAD_BOUNDARY);
		return;
	}
	if (depth >= ctx->depth_max) {
		note(ctx, part, CLIF_MIME_DEPTH);
		return;
	}

	const char *p = body, *end = body + body_len;
	bool close = false;
	/* Skip preamble until the first boundary. */
	while (p < end) {
		const char *line = p;
		while (p < end && *p != '\n')
			p++;
		if (p < end)
			p++;
		const char *after;
		if (at_boundary(line, end, part->boundary, &close, &after)) {
			p = after;
			break;
		}
		if (p >= end) {
			note(ctx, part, CLIF_MIME_BAD_BOUNDARY);
			return;
		}
	}
	if (close)
		return;

	struct clif_mime_part *kids = NULL;
	size_t kcount = 0, kcap = 0;

	while (p < end && !close) {
		const char *part_start = p;
		const char *part_end = end;
		const char *next = end;
		bool found = false;
		/* Scan for the next boundary at the start of a line. */
		const char *q = p;
		while (q < end) {
			const char *line = q;
			while (q < end && *q != '\n')
				q++;
			const char *after_nl = q < end ? q + 1 : q;
			const char *after;
			if (at_boundary(line, end, part->boundary, &close, &after)) {
				part_end = line;
				/* Drop the CRLF that precedes the boundary line. */
				if (part_end > part_start && part_end[-1] == '\n')
					part_end--;
				if (part_end > part_start && part_end[-1] == '\r')
					part_end--;
				next = after;
				found = true;
				break;
			}
			q = after_nl;
		}
		if (!found) {
			note(ctx, part, CLIF_MIME_BAD_BOUNDARY);
			break;
		}

		size_t chunk_len = (size_t)(part_end - part_start);
		size_t ph_len = 0, body_off = 0;
		split_headers(part_start, chunk_len, &ph_len, &body_off);

		if (kcount >= CLIF_MIME_CHILDREN_MAX) {
			note(ctx, part, CLIF_MIME_SIZE);
			p = next;
			if (close)
				break;
			continue;
		}
		if (kcount == kcap) {
			size_t ncap = kcap == 0 ? 4 : kcap * 2;
			if (ncap > CLIF_MIME_CHILDREN_MAX)
				ncap = CLIF_MIME_CHILDREN_MAX;
			struct clif_mime_part *nk =
				realloc(kids, ncap * sizeof *kids);
			if (!nk) {
				note(ctx, part, CLIF_MIME_NOMEM);
				break;
			}
			kids = nk;
			kcap = ncap;
		}
		part_clear(&kids[kcount]);
		parse_entity(ctx, &kids[kcount], part_start, ph_len,
		             part_start + body_off, chunk_len - body_off,
		             depth + 1);
		kcount++;
		p = next;
	}

	part->children = kids;
	part->child_count = kcount;
}

static void parse_entity(struct parse_ctx *ctx, struct clif_mime_part *part,
                         const char *hdr, size_t hdr_len, const char *body,
                         size_t body_len, unsigned depth)
{
	parse_content_type(part, hdr, hdr_len);
	parse_cte(part, hdr, hdr_len);
	parse_disposition(part, hdr, hdr_len);
	part->raw = body;
	part->raw_len = body_len;

	if (strcmp(part->type, "multipart") == 0) {
		if (strcmp(part->subtype, "mixed") != 0 &&
		    strcmp(part->subtype, "alternative") != 0)
			note(ctx, part, CLIF_MIME_UNKNOWN);
		parse_multipart(ctx, part, body, body_len, depth);
		return;
	}

	if (strcmp(part->type, "text") != 0 ||
	    (strcmp(part->subtype, "plain") != 0 &&
	     strcmp(part->subtype, "html") != 0))
		note(ctx, part, CLIF_MIME_UNKNOWN);

	decode_body(ctx, part);
}

void clif_mime_parse_ex(const struct clif_raw *raw, struct clif_mime *out,
                        unsigned depth_max, size_t decoded_max)
{
	memset(out, 0, sizeof *out);
	if (!raw || !raw->bytes)
		return;
	if (depth_max == 0)
		depth_max = CLIF_MIME_DEPTH_MAX;
	if (decoded_max == 0)
		decoded_max = CLIF_MIME_DECODED_MAX;

	struct parse_ctx ctx = {
		.depth_max = depth_max,
		.decoded_max = decoded_max,
	};
	if (raw->flags & CLIF_RAW_TRUNCATED)
		note(&ctx, &out->root, CLIF_MIME_TRUNCATED);

	const char *body = NULL;
	size_t body_len = 0;
	if (raw->body_offset > 0 && raw->body_offset <= raw->total) {
		body = raw->bytes + raw->body_offset;
		body_len = raw->total - raw->body_offset;
	}

	parse_entity(&ctx, &out->root, raw->bytes, raw->len, body, body_len, 0);
	out->decoded_used = ctx.decoded_used;
	out->problems = ctx.problems | out->root.problems;
}

void clif_mime_parse(const struct clif_raw *raw, struct clif_mime *out)
{
	clif_mime_parse_ex(raw, out, CLIF_MIME_DEPTH_MAX, CLIF_MIME_DECODED_MAX);
}

void clif_mime_free(struct clif_mime *mime)
{
	if (!mime)
		return;
	part_free(&mime->root);
	*mime = (struct clif_mime){ 0 };
}
