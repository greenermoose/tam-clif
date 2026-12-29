/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Lets mbsync sign in to Gmail with an OAuth2 token: the XOAUTH2 mechanism
 * as a client plug-in for Cyrus SASL. mbsync loads it only when
 * tam-clif-fetch starts it, through SASL_PATH.
 * https://developers.google.com/workspace/gmail/imap/xoauth2-protocol
 *
 * It waits for the server to ask before it sends the token. A plug-in that
 * sends it with the command, as cyrus-sasl-xoauth2 does, makes mbsync print
 * the token when the server refuses it.
 */
#include "sasl_abi.h"

#include <limits.h>
#include <stdbool.h>
#include <string.h>

#define VALUE_MAX 16384u

struct context {
	int step;
	char *reply;
	unsigned reply_len;
};

struct value {
	const char *text;
	unsigned len;
};

typedef int simple_fn(void *context, int id, const char **result,
		      unsigned *len);
typedef int secret_fn(void *conn, void *context, int id,
		      struct abi_secret **secret);

static void forget(struct context *c, const struct abi_utils *utils)
{
	if (!c->reply)
		return;
	utils->erasebuffer(c->reply, c->reply_len);
	utils->free(c->reply);
	c->reply = NULL;
	c->reply_len = 0;
}

static int plug_new(void *glob, struct abi_client_params *params,
		    void **context)
{
	struct context *c = params->utils->malloc(sizeof *c);

	(void)glob;
	if (!c)
		return ABI_NOMEM;
	*c = (struct context){ 0 };
	*context = c;
	return ABI_OK;
}

static void plug_dispose(void *context, const struct abi_utils *utils)
{
	if (!context)
		return;
	forget(context, utils);
	utils->free(context);
}

/* One value, from the answers to an earlier question or from a callback.
 * ABI_INTERACT means it has to be asked for. */
static int get_value(const struct abi_utils *utils,
		     const struct abi_interact *answers, unsigned long id,
		     struct value *v)
{
	abi_fn proc = NULL;
	void *context = NULL;
	int rc;

	for (; answers && answers->id != ABI_CB_LIST_END; answers++)
		if (answers->id == id && answers->result) {
			v->text = answers->result;
			v->len = answers->len;
			return ABI_OK;
		}
	rc = utils->getcallback(utils->conn, id, &proc, &context);
	if (rc != ABI_OK)
		return rc;
	if (!proc)
		return ABI_INTERACT;
	if (id == ABI_CB_PASS) {
		struct abi_secret *secret = NULL;

		rc = ((secret_fn *)proc)(utils->conn, context, (int)id, &secret);
		if (rc != ABI_OK)
			return rc;
		if (!secret || secret->len > VALUE_MAX)
			return ABI_BADPARAM;
		v->text = (const char *)secret->data;
		v->len = (unsigned)secret->len;
		return ABI_OK;
	}
	return ((simple_fn *)proc)(context, (int)id, &v->text, &v->len);
}

/* A control character would end the field it is in. */
static bool usable(const struct value *v)
{
	if (!v->text || !v->len || v->len > VALUE_MAX)
		return false;
	for (unsigned i = 0; i < v->len; i++) {
		unsigned char c = (unsigned char)v->text[i];

		if (c < 0x20 || c == 0x7f)
			return false;
	}
	return true;
}

static int ask(const struct abi_utils *utils, bool user, bool token,
	       struct abi_interact **need)
{
	struct abi_interact *q;
	size_t n = 0;

	if (!need)
		return ABI_FAIL;
	q = utils->malloc(3 * sizeof *q);
	if (!q)
		return ABI_NOMEM;
	memset(q, 0, 3 * sizeof *q);
	if (user) {
		q[n].id = ABI_CB_AUTHNAME;
		q[n].challenge = "Authentication Name";
		q[n++].prompt = "Mail address";
	}
	if (token) {
		q[n].id = ABI_CB_PASS;
		q[n].challenge = "Password";
		q[n++].prompt = "Access token";
	}
	q[n].id = ABI_CB_LIST_END;
	*need = q;
	return ABI_INTERACT;
}

static char *put(char *to, const char *from, size_t len)
{
	memcpy(to, from, len);
	return to + len;
}

/* "user=NAME" ^A "auth=Bearer TOKEN" ^A ^A */
static int send_token(struct context *c, struct abi_client_params *params,
		      struct abi_interact **need, struct abi_out_params *result)
{
	static const char head[] = "user=", middle[] = "\1auth=Bearer ",
			  tail[] = "\1\1";
	const struct abi_utils *utils = params->utils;
	struct abi_interact *answers = need ? *need : NULL;
	struct value user = { 0 }, token = { 0 };
	int have_user = get_value(utils, answers, ABI_CB_AUTHNAME, &user);
	int have_token = get_value(utils, answers, ABI_CB_PASS, &token);
	char *p;
	int rc;

	if (answers) {
		utils->free(answers); /* the answers' text is the caller's */
		*need = NULL;
	}
	if (have_user != ABI_OK && have_user != ABI_INTERACT)
		return have_user;
	if (have_token != ABI_OK && have_token != ABI_INTERACT)
		return have_token;
	if (have_user == ABI_INTERACT || have_token == ABI_INTERACT)
		return ask(utils, have_user == ABI_INTERACT,
			   have_token == ABI_INTERACT, need);
	if (!usable(&user) || !usable(&token))
		return ABI_BADPARAM;
	rc = params->canon_user(utils->conn, user.text, user.len,
				ABI_CU_AUTHID | ABI_CU_AUTHZID, result);
	if (rc != ABI_OK)
		return rc;
	c->reply_len = (unsigned)(sizeof head + sizeof middle + sizeof tail - 3) +
		       user.len + token.len;
	c->reply = p = utils->malloc(c->reply_len);
	if (!p) {
		c->reply_len = 0;
		return ABI_NOMEM;
	}
	p = put(p, head, sizeof head - 1);
	p = put(p, user.text, user.len);
	p = put(p, middle, sizeof middle - 1);
	p = put(p, token.text, token.len);
	put(p, tail, sizeof tail - 1);
	return ABI_CONTINUE;
}

static int plug_step(void *context, struct abi_client_params *params,
		     const char *in, unsigned in_len,
		     struct abi_interact **need, const char **out,
		     unsigned *out_len, struct abi_out_params *result)
{
	struct context *c = context;
	int rc;

	(void)in;
	(void)in_len;
	*out = NULL;
	*out_len = 0;
	if (c->step == 0) {
		/* ABI_FEAT_SERVER_FIRST: libsasl calls only once the server
		 * has asked. Its question is empty, and in may be NULL. */
		rc = send_token(c, params, need, result);
		if (rc == ABI_CONTINUE) {
			c->step = 1;
			*out = c->reply;
			*out_len = c->reply_len;
		}
		return rc;
	}
	if (c->step != 1)
		return ABI_BADPROT;
	/* The server refused, gave its reason, and wants an empty answer
	 * before it says so. */
	c->step = 2;
	forget(c, params->utils);
	*out = "";
	result->doneflag = 1;
	return ABI_OK;
}

__attribute__((visibility("default")))
int sasl_client_plug_init(const struct abi_utils *utils, int max_version,
			  int *version, struct abi_client_plug **plugs,
			  int *count)
{
	static struct abi_client_plug plug = {
		.mech_name = "XOAUTH2",
		.security_flags = ABI_SEC_NOANONYMOUS | ABI_SEC_PASS_CREDENTIALS,
		.features = ABI_FEAT_SERVER_FIRST,
		.mech_new = plug_new,
		.mech_step = plug_step,
		.mech_dispose = plug_dispose,
	};

	/* libsasl leaves utils->version unset; this is the version it tells. */
	(void)utils;
	if (max_version != ABI_VERSION)
		return ABI_BADVERS;
	*version = ABI_VERSION;
	*plugs = &plug;
	*count = 1;
	return ABI_OK;
}
