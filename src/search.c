/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-clif: bounded incremental search and filter state (0.4.2).
 */
#include "search.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

void clif_search_init(struct clif_search *s)
{
	if (!s)
		return;
	memset(s, 0, sizeof *s);
}

void clif_search_free(struct clif_search *s)
{
	if (!s)
		return;
	free(s->matches);
	free(s->rows);
	free(s->view_hits);
	clif_search_init(s);
}

void clif_search_clear(struct clif_search *s)
{
	if (!s)
		return;
	clif_search_free(s);
}

void clif_search_clear_search(struct clif_search *s)
{
	if (!s)
		return;
	free(s->matches);
	s->matches = NULL;
	free(s->view_hits);
	s->view_hits = NULL;
	s->active = false;
	s->active_backward = false;
	s->query[0] = '\0';
	s->query_len = 0;
	s->match_count = 0;
	s->match_pos = 0;
	s->overflow = false;
	s->view_active = false;
	s->view_hit_count = 0;
	s->view_pos = 0;
}

void clif_search_clear_filter(struct clif_search *s)
{
	if (!s)
		return;
	free(s->rows);
	s->rows = NULL;
	s->filter_active = false;
	s->predicate[0] = '\0';
	s->predicate_len = 0;
	s->row_count = 0;
}

static unsigned char fold(unsigned char c)
{
	return c >= 'A' && c <= 'Z' ? (unsigned char)(c + ('a' - 'A')) : c;
}

bool clif_search_match(const char *hay, size_t haylen, const char *needle,
                       size_t needlelen)
{
	size_t i, j;

	if (!hay || !needle || needlelen == 0 || needlelen > haylen)
		return false;
	for (i = 0; i + needlelen <= haylen; i++) {
		for (j = 0; j < needlelen; j++) {
			if (fold((unsigned char)hay[i + j]) !=
			    fold((unsigned char)needle[j]))
				break;
		}
		if (j == needlelen)
			return true;
	}
	return false;
}

int clif_search_validate(const char *q, size_t len)
{
	if (!q && len > 0) {
		errno = EINVAL;
		return -1;
	}
	if (len > CLIF_SEARCH_QUERY_MAX) {
		errno = EINVAL;
		return -1;
	}
	if (q && memchr(q, '\0', len) != NULL) {
		errno = EINVAL;
		return -1;
	}
	return 0;
}

int clif_search_push(size_t **list, size_t *count, size_t value)
{
	size_t *grown;

	if (!list || !count) {
		errno = EINVAL;
		return -1;
	}
	grown = realloc(*list, (*count + 1) * sizeof *grown);
	if (!grown) {
		errno = ENOMEM;
		return -1;
	}
	grown[*count] = value;
	*list = grown;
	(*count)++;
	return 0;
}
