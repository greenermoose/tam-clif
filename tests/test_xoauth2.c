/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The XOAUTH2 plug-in against a made-up libsasl. */
#include "xoauth2.c"

#include <stdio.h>
#include <stdlib.h>

static int failures;

#define CHECK(cond) do { \
	if (!(cond)) { \
		fprintf(stderr, "%s:%d: CHECK failed: %s\n", \
		        __FILE__, __LINE__, #cond); \
		failures++; \
	} \
} while (0)

/* Our copy of the interface must match the system's, where it is present. */
#if __has_include(<sasl/saslplug.h>)
#include <sasl/sasl.h>
#include <sasl/saslplug.h>
#define SAME_AT(ours, om, theirs, tm) \
	_Static_assert(offsetof(ours, om) == offsetof(theirs, tm) && \
	               sizeof(((ours *)0)->om) == sizeof(((theirs *)0)->tm), \
	               #tm)
SAME_AT(struct abi_utils, version, sasl_utils_t, version);
SAME_AT(struct abi_utils, conn, sasl_utils_t, conn);
SAME_AT(struct abi_utils, malloc, sasl_utils_t, malloc);
SAME_AT(struct abi_utils, free, sasl_utils_t, free);
SAME_AT(struct abi_utils, erasebuffer, sasl_utils_t, erasebuffer);
SAME_AT(struct abi_utils, getcallback, sasl_utils_t, getcallback);
SAME_AT(struct abi_client_params, utils, sasl_client_params_t, utils);
SAME_AT(struct abi_client_params, canon_user, sasl_client_params_t, canon_user);
SAME_AT(struct abi_out_params, doneflag, sasl_out_params_t, doneflag);
SAME_AT(struct abi_secret, len, sasl_secret_t, len);
_Static_assert(offsetof(struct abi_secret, data) == offsetof(sasl_secret_t, data),
               "data");
SAME_AT(struct abi_interact, id, sasl_interact_t, id);
SAME_AT(struct abi_interact, challenge, sasl_interact_t, challenge);
SAME_AT(struct abi_interact, prompt, sasl_interact_t, prompt);
SAME_AT(struct abi_interact, defresult, sasl_interact_t, defresult);
SAME_AT(struct abi_interact, result, sasl_interact_t, result);
SAME_AT(struct abi_interact, len, sasl_interact_t, len);
_Static_assert(sizeof(struct abi_interact) == sizeof(sasl_interact_t), "size");
SAME_AT(struct abi_client_plug, mech_name, sasl_client_plug_t, mech_name);
SAME_AT(struct abi_client_plug, max_ssf, sasl_client_plug_t, max_ssf);
SAME_AT(struct abi_client_plug, security_flags, sasl_client_plug_t, security_flags);
SAME_AT(struct abi_client_plug, features, sasl_client_plug_t, features);
SAME_AT(struct abi_client_plug, required_prompts, sasl_client_plug_t, required_prompts);
SAME_AT(struct abi_client_plug, glob_context, sasl_client_plug_t, glob_context);
SAME_AT(struct abi_client_plug, mech_new, sasl_client_plug_t, mech_new);
SAME_AT(struct abi_client_plug, mech_step, sasl_client_plug_t, mech_step);
SAME_AT(struct abi_client_plug, mech_dispose, sasl_client_plug_t, mech_dispose);
SAME_AT(struct abi_client_plug, mech_free, sasl_client_plug_t, mech_free);
SAME_AT(struct abi_client_plug, idle, sasl_client_plug_t, idle);
_Static_assert(sizeof(struct abi_client_plug) == sizeof(sasl_client_plug_t), "size");
_Static_assert(ABI_VERSION == SASL_CLIENT_PLUG_VERSION &&
               (int)ABI_CONTINUE == SASL_CONTINUE && (int)ABI_OK == SASL_OK &&
               (int)ABI_FAIL == SASL_FAIL && (int)ABI_NOMEM == SASL_NOMEM &&
               (int)ABI_BADPROT == SASL_BADPROT &&
               (int)ABI_BADPARAM == SASL_BADPARAM &&
               (int)ABI_INTERACT == SASL_INTERACT &&
               (int)ABI_BADVERS == SASL_BADVERS &&
               ABI_CB_LIST_END == SASL_CB_LIST_END &&
               ABI_CB_AUTHNAME == SASL_CB_AUTHNAME &&
               ABI_CB_PASS == SASL_CB_PASS &&
               ABI_SEC_NOANONYMOUS == SASL_SEC_NOANONYMOUS &&
               ABI_SEC_PASS_CREDENTIALS == SASL_SEC_PASS_CREDENTIALS &&
               ABI_FEAT_SERVER_FIRST == SASL_FEAT_SERVER_FIRST &&
               ABI_CU_AUTHID == SASL_CU_AUTHID &&
               ABI_CU_AUTHZID == SASL_CU_AUTHZID, "values");
#endif

#define REPLY "user=you@gmail.com\1auth=Bearer made-up-token\1\1"

static int allocated, refuse_after = -1;
static bool wiped, use_callbacks;
static char canon[64];
static const char *user_text = "you@gmail.com", *token_text = "made-up-token";

static void *fake_malloc(size_t n)
{
	if (refuse_after == 0)
		return NULL;
	if (refuse_after > 0)
		refuse_after--;
	allocated++;
	return malloc(n);
}

static void fake_free(void *p)
{
	allocated -= p != NULL;
	free(p);
}

static void fake_erase(char *buf, unsigned len)
{
	wiped = len == sizeof REPLY - 1 && memcmp(buf, REPLY, len) == 0;
	memset(buf, 0, len);
}

static int give_user(void *context, int id, const char **result, unsigned *len)
{
	(void)context;
	CHECK(id == (int)ABI_CB_AUTHNAME);
	*result = user_text;
	*len = (unsigned)strlen(user_text);
	return ABI_OK;
}

static int give_token(void *conn, void *context, int id, struct abi_secret **secret)
{
	static struct { unsigned long len; char data[64]; } s;

	(void)conn;
	(void)context;
	CHECK(id == (int)ABI_CB_PASS);
	s.len = strlen(token_text);
	memcpy(s.data, token_text, s.len + 1);
	*secret = (struct abi_secret *)(void *)&s;
	return ABI_OK;
}

static int fake_getcallback(void *conn, unsigned long id, abi_fn *proc,
                            void **context)
{
	(void)conn;
	*context = NULL;
	*proc = NULL;
	if (!use_callbacks)
		return ABI_INTERACT;
	*proc = id == ABI_CB_PASS ? (abi_fn)give_token : (abi_fn)give_user;
	return ABI_OK;
}

static int fake_canon(void *conn, const char *in, unsigned len, unsigned flags,
                      struct abi_out_params *result)
{
	(void)conn;
	(void)result;
	CHECK(flags == (ABI_CU_AUTHID | ABI_CU_AUTHZID));
	snprintf(canon, sizeof canon, "%.*s", (int)len, in);
	return ABI_OK;
}

static const struct abi_utils utils = {
	.malloc = fake_malloc, .free = fake_free,
	.erasebuffer = fake_erase, .getcallback = fake_getcallback,
};
static struct abi_client_params params = {
	.utils = &utils, .canon_user = fake_canon,
};
static struct abi_client_plug *plug;

struct run {
	void *context;
	struct abi_interact *need;
	const char *out;
	unsigned len;
	struct abi_out_params result;
};

static void start(struct run *r)
{
	*r = (struct run){ 0 };
	wiped = false;
	CHECK(plug->mech_new(NULL, &params, &r->context) == ABI_OK);
}

static int step(struct run *r, const char *in)
{
	return plug->mech_step(r->context, &params, in,
	                       in ? (unsigned)strlen(in) : 0, &r->need, &r->out,
	                       &r->len, &r->result);
}

static void finish(struct run *r)
{
	plug->mech_dispose(r->context, &utils);
	fake_free(r->need);
	CHECK(allocated == 0);
}

static bool replied(const struct run *r)
{
	return r->len == sizeof REPLY - 1 && memcmp(r->out, REPLY, r->len) == 0;
}

static void test_load(void)
{
	int version = 0, count = 0;

	CHECK(sasl_client_plug_init(&utils, 5, &version, &plug, &count) == ABI_BADVERS);
	CHECK(sasl_client_plug_init(&utils, 3, &version, &plug, &count) == ABI_BADVERS);
	CHECK(sasl_client_plug_init(&utils, 4, &version, &plug, &count) == ABI_OK);
	CHECK(version == 4 && count == 1 && strcmp(plug->mech_name, "XOAUTH2") == 0);
	/* Without this, the token goes out with the command and mbsync shows it. */
	CHECK(plug->features & ABI_FEAT_SERVER_FIRST);
}

static void test_callbacks(void)
{
	struct run r;

	use_callbacks = true;
	start(&r);
	/* mbsync gives an empty question as NULL. */
	CHECK(step(&r, NULL) == ABI_CONTINUE);
	CHECK(replied(&r));
	CHECK(strcmp(canon, "you@gmail.com") == 0);
	finish(&r); /* accepted: libsasl is not called again */
	CHECK(wiped);

	start(&r);
	CHECK(step(&r, "") == ABI_CONTINUE);
	CHECK(replied(&r));
	CHECK(step(&r, "{\"status\":\"400\"}") == ABI_OK);
	CHECK(r.out && r.len == 0 && wiped);
	CHECK(step(&r, "") == ABI_BADPROT);
	finish(&r);
}

static void test_questions(void)
{
	struct run r;

	/* The way mbsync does it: no callback functions, only questions. */
	use_callbacks = false;
	start(&r);
	CHECK(step(&r, NULL) == ABI_INTERACT);
	CHECK(r.need && r.need[0].id == ABI_CB_AUTHNAME &&
	      r.need[1].id == ABI_CB_PASS && r.need[2].id == ABI_CB_LIST_END);
	if (r.need) {
		r.need[0].result = user_text;
		r.need[0].len = (unsigned)strlen(user_text);
		r.need[1].result = token_text;
		r.need[1].len = (unsigned)strlen(token_text);
	}
	CHECK(step(&r, NULL) == ABI_CONTINUE);
	CHECK(replied(&r) && !r.need);
	finish(&r);

	/* Unanswered questions are asked again, not sent empty. */
	start(&r);
	CHECK(step(&r, NULL) == ABI_INTERACT);
	CHECK(step(&r, NULL) == ABI_INTERACT);
	finish(&r);
}

static void test_refusals(void)
{
	static const char *const bad[] = { "", "tok\1en", "token\n", "tok\177en" };
	struct run r;

	use_callbacks = true;
	for (size_t i = 0; i < sizeof bad / sizeof *bad; i++) {
		token_text = bad[i];
		start(&r);
		CHECK(step(&r, NULL) == ABI_BADPARAM && !r.out);
		finish(&r);
		token_text = "made-up-token";
		user_text = bad[i];
		start(&r);
		CHECK(step(&r, NULL) == ABI_BADPARAM && !r.out);
		finish(&r);
		user_text = "you@gmail.com";
	}
	start(&r);
	refuse_after = 0;
	CHECK(step(&r, NULL) == ABI_NOMEM && !r.out);
	refuse_after = -1;
	finish(&r);
	refuse_after = 0;
	CHECK(plug->mech_new(NULL, &params, &r.context) == ABI_NOMEM);
	refuse_after = -1;
	plug->mech_dispose(NULL, &utils);
}

int main(void)
{
	test_load();
	test_callbacks();
	test_questions();
	test_refusals();
	if (failures)
		return 1;
	puts("xoauth2 tests passed");
	return 0;
}
