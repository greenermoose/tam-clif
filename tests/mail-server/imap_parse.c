/* SPDX-License-Identifier: GPL-3.0-or-later */
#define _XOPEN_SOURCE 700   /* strptime */
#include "server.h"

#include <string.h>

bool take(struct cursor *c, char ch)
{
	if (c->p >= c->end || *c->p != ch)
		return false;
	c->p++;
	return true;
}

/* Letters, digits, '.' and '-', in upper case. */
bool take_word(struct cursor *c, char *out, size_t size)
{
	size_t n = 0;
	for (; c->p < c->end; c->p++) {
		char ch = *c->p;
		if (ch >= 'a' && ch <= 'z')
			ch = (char)(ch - 'a' + 'A');
		if (!((ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') ||
		      ch == '.' || ch == '-'))
			break;
		if (n + 1 >= size)
			return false;
		out[n++] = ch;
	}
	out[n] = '\0';
	return n > 0;
}

/* The bytes before the first of `stop`, or up to the end. */
bool take_until(struct cursor *c, const char *stop, tam_str_t *out)
{
	const char *from = c->p;
	while (c->p < c->end && *c->p != '\0' && strchr(stop, *c->p) == NULL)
		c->p++;
	if (c->p == from)
		return false;
	*out = str_ok(tam_str_new_len(from, (size_t)(c->p - from)));
	return true;
}

bool line_literal(const char *line, size_t len, uint64_t *size, bool *sync)
{
	if (len > 0 && line[len - 1] == '\n')
		len--;
	if (len > 0 && line[len - 1] == '\r')
		len--;
	if (len < 3 || line[len - 1] != '}')
		return false;
	size_t end = len - 1;
	*sync = line[end - 1] != '+';
	if (!*sync)
		end--;
	size_t from = end;
	while (from > 0 && line[from - 1] >= '0' && line[from - 1] <= '9')
		from--;
	return from > 0 && line[from - 1] == '{' &&
	       tam_parse_u64(line + from, end - from, 10, 0, size) == 0;
}

bool take_literal(struct cursor *c, const char **data, size_t *len)
{
	uint64_t size;
	bool sync;
	if (c->p >= c->end || *c->p != '{')
		return false;
	const char *nl = memchr(c->p, '\n', (size_t)(c->end - c->p));
	if (nl == NULL ||
	    !line_literal(c->p, (size_t)(nl + 1 - c->p), &size, &sync) ||
	    size > (uint64_t)(c->end - (nl + 1)))
		return false;
	*data = nl + 1;
	*len = (size_t)size;
	c->p = nl + 1 + size;
	return true;
}

tam_str_t take_string(struct cursor *c)
{
	const char *data;
	size_t len;
	if (c->p >= c->end)
		return NULL;
	if (*c->p == '{')
		return take_literal(c, &data, &len) ?
		       str_ok(tam_str_new_len(data, len)) : NULL;
	if (*c->p != '"') {
		tam_str_t atom = NULL;
		return take_until(c, " ()\"\r\n", &atom) ? atom : NULL;
	}
	tam_str_t s = str_ok(tam_str_new(""));
	for (c->p++; c->p < c->end; c->p++) {
		if (*c->p == '"') {
			c->p++;
			return s;
		}
		if (*c->p == '\\' && ++c->p == c->end)
			break;
		if (*c->p == '\r' || *c->p == '\n' || *c->p == '\0')
			break;
		s = str_add(s, c->p, 1);
	}
	tam_str_free(s);
	return NULL;
}

/* One number of a set: 1 or more, or '*' for `max`. */
static bool set_number(const char **s, uint32_t max, uint32_t *out)
{
	if (**s == '*') {
		(*s)++;
		*out = max;
		return true;
	}
	size_t n = strspn(*s, "0123456789");
	uint64_t v;
	if (tam_parse_u64(*s, n, 10, 0, &v) != 0 || v == 0 || v > UINT32_MAX)
		return false;
	*s += n;
	*out = (uint32_t)v;
	return true;
}

static bool set_walk(const char *set, uint32_t n, uint32_t max, bool *has)
{
	*has = false;
	for (const char *s = set;; s++) {
		uint32_t a, b;
		if (!set_number(&s, max, &a))
			return false;
		b = a;
		if (*s == ':') {
			s++;
			if (!set_number(&s, max, &b))
				return false;
		}
		if ((n >= a && n <= b) || (n >= b && n <= a))
			*has = true;
		if (*s == '\0')
			return true;
		if (*s != ',')
			return false;
	}
}

bool set_valid(const char *set)
{
	bool has;
	return set_walk(set, 0, 0, &has);
}

bool set_has(const char *set, uint32_t n, uint32_t max)
{
	bool has;
	return set_walk(set, n, max, &has) && has;
}

/* '*' matches anything and '%' anything but the separator. `row[j]` says
 * whether the pattern so far matches the first j bytes of the name, so a
 * hostile pattern costs only its length times the name's. */
bool list_match(const char *pattern, const char *name)
{
	bool row[257] = { true };
	size_t len = strlen(name);
	if (len > 255)
		return false;
	for (const char *p = pattern; *p != '\0'; p++) {
		bool wild = *p == '*' || *p == '%';
		bool diagonal = row[0];
		if (!wild)
			row[0] = false;
		for (size_t j = 1; j <= len; j++) {
			bool above = row[j];
			if (wild)
				row[j] = above || (row[j - 1] &&
				         (*p == '*' || name[j - 1] != '/'));
			else
				row[j] = diagonal && *p == name[j - 1];
			diagonal = above;
		}
	}
	return row[len];
}

/* "17-Jul-2026 02:44:25 -0700", with a space for a missing first digit. */
bool parse_date(const char *s, time_t *out)
{
	struct tm tm = { 0 };
	while (*s == ' ')
		s++;
	const char *zone = strptime(s, "%d-%b-%Y %H:%M:%S", &tm);
	uint64_t z;
	if (zone == NULL || zone[0] != ' ' || strlen(zone) != 6 ||
	    (zone[1] != '+' && zone[1] != '-') ||
	    tam_parse_u64(zone + 2, 4, 10, 0, &z) != 0)
		return false;
	time_t offset = (time_t)(z / 100 * 3600 + z % 100 * 60);
	*out = timegm(&tm) - (zone[1] == '+' ? offset : -offset);
	return true;
}
