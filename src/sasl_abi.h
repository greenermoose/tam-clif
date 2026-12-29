/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef CLIF_SASL_ABI_H
#define CLIF_SASL_ABI_H
/*
 * The part of the Cyrus SASL client plug-in interface that xoauth2.c uses,
 * written out here so that building needs no SASL headers. Version 4 of the
 * interface, which libsasl2 has kept since 2.1.x. Members we never touch are
 * only counted. tests/test_xoauth2.c compares every offset and value with
 * the system's own headers wherever they are installed, and the plug-in
 * refuses any other version when it is loaded.
 */
#include <stddef.h>

#define ABI_VERSION 4

enum {
	ABI_CONTINUE = 1,
	ABI_OK = 0,
	ABI_FAIL = -1,
	ABI_NOMEM = -2,
	ABI_BADPROT = -5,
	ABI_BADPARAM = -7,
	ABI_INTERACT = 2,
	ABI_BADVERS = -23,
};

#define ABI_CB_LIST_END 0ul
#define ABI_CB_AUTHNAME 0x4002ul
#define ABI_CB_PASS 0x4004ul

#define ABI_SEC_NOANONYMOUS 0x0010u
#define ABI_SEC_PASS_CREDENTIALS 0x0020u
#define ABI_FEAT_SERVER_FIRST 0x0010u
#define ABI_CU_AUTHID 0x01u
#define ABI_CU_AUTHZID 0x02u

typedef void (*abi_fn)(void);

struct abi_secret {
	unsigned long len;
	unsigned char data[1];
};

struct abi_interact {
	unsigned long id;
	const char *challenge, *prompt, *defresult;
	const void *result;
	unsigned len;
};

struct abi_utils {
	int version;
	void *conn;
	void *rpool, *getopt_context;
	abi_fn getopt;
	void *(*malloc)(size_t size);
	abi_fn calloc, realloc;
	void (*free)(void *p);
	abi_fn mutexes[4], digests[8], random[4], checkpass, base64[2];
	void (*erasebuffer)(char *buf, unsigned len);
	abi_fn props[2];
	int (*getcallback)(void *conn, unsigned long id, abi_fn *proc,
			   void **context);
	/* More follows. */
};

struct abi_out_params {
	unsigned doneflag;
	/* More follows. */
};

struct abi_client_params {
	const char *service, *server_name, *client_name;
	const struct abi_utils *utils;
	const void *callbacks;
	const char *local, *remote;
	unsigned lengths[5];
	struct {
		unsigned min_ssf, max_ssf, maxbufsize, security_flags;
		const char **names, **values;
	} props;
	unsigned external_ssf;
	const void *more[4];
	int (*canon_user)(void *conn, const char *in, unsigned len,
			  unsigned flags, struct abi_out_params *out);
	/* More follows. */
};

struct abi_client_plug {
	const char *mech_name;
	unsigned max_ssf, security_flags, features;
	const unsigned long *required_prompts;
	void *glob_context;
	int (*mech_new)(void *glob, struct abi_client_params *params,
			void **context);
	int (*mech_step)(void *context, struct abi_client_params *params,
			 const char *in, unsigned in_len,
			 struct abi_interact **need, const char **out,
			 unsigned *out_len, struct abi_out_params *result);
	void (*mech_dispose)(void *context, const struct abi_utils *utils);
	abi_fn mech_free, idle, spare[2];
};

int sasl_client_plug_init(const struct abi_utils *utils, int max_version,
			  int *version, struct abi_client_plug **plugs,
			  int *count);

#endif
