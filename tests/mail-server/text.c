/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "server.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

_Noreturn void die(const char *what)
{
	fprintf(stderr, "mail-server: %s\n", what);
	exit(1);
}

tam_str_t str_ok(tam_str_t s)
{
	if (s == NULL)
		die("out of memory");
	return s;
}

tam_str_t str_add(tam_str_t s, const char *data, size_t len)
{
	return len == 0 ? s : str_ok(tam_str_cat_len(s, data, len));
}

bool word_is(const char *s, size_t len, const char *word)
{
	return strlen(word) == len && strncasecmp(s, word, len) == 0;
}

bool has_control(const char *s, size_t len)
{
	for (size_t i = 0; i < len; i++)
		if ((unsigned char)s[i] < 32 || s[i] == 127)
			return true;
	return false;
}
