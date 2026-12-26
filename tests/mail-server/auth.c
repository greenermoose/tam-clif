/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "server.h"

#include <stdlib.h>
#include <string.h>

/* PLAIN: identity NUL user NUL secret. */
bool auth_plain(struct conn *c, const char *b64, size_t len)
{
	size_t n;
	bool ok = false;
	char *raw = (char *)tam_b64_decode(b64, len, &n);
	if (raw == NULL)
		return false;
	char *user = memchr(raw, '\0', n);
	char *secret = user == NULL ? NULL :
		memchr(user + 1, '\0', n - (size_t)(user + 1 - raw));
	/* The decoder ends the buffer with NUL, so the secret is a string. */
	if (secret != NULL && strlen(secret + 1) == n - (size_t)(secret + 1 - raw))
		ok = store_login(c->store, user + 1, secret + 1);
	free(raw);
	return ok;
}

/* XOAUTH2: "user=NAME" ^A "auth=Bearer TOKEN" ^A ^A. */
bool auth_xoauth2(struct conn *c, const char *b64, size_t len)
{
	size_t n;
	bool ok = false;
	char *raw = (char *)tam_b64_decode(b64, len, &n);
	if (raw == NULL)
		return false;
	static const char bearer[] = "auth=Bearer ";
	char *user_end = strchr(raw, 1);
	if (strlen(raw) == n && strncmp(raw, "user=", 5) == 0 &&
	    user_end != NULL &&
	    strncmp(user_end + 1, bearer, sizeof bearer - 1) == 0) {
		char *token = user_end + sizeof bearer;
		char *token_end = strchr(token, 1);
		if (token_end != NULL && strcmp(token_end, "\1\1") == 0) {
			*user_end = *token_end = '\0';
			ok = store_login(c->store, raw + 5, token);
		}
	}
	free(raw);
	return ok;
}

bool auth_login(struct conn *c, const char *user64, const char *secret64)
{
	size_t n, m;
	char *user = (char *)tam_b64_decode(user64, strlen(user64), &n);
	char *secret = (char *)tam_b64_decode(secret64, strlen(secret64), &m);
	bool ok = user != NULL && secret != NULL && strlen(user) == n &&
	          strlen(secret) == m && store_login(c->store, user, secret);
	free(user);
	free(secret);
	return ok;
}
