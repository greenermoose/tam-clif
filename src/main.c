/* tam-clif: terminal mail client. */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <tam.h>
/* Built and tested against libtam 0.20.7 (libtam work/W36). */
#if TAM_VERSION_MAJOR == 0 && (TAM_VERSION_MINOR < 20 || \
    (TAM_VERSION_MINOR == 20 && TAM_VERSION_PATCH < 7))
#error "tam-clif needs libtam 0.20.7 or later"
#endif

#include "accounts.h"
#include "config.h"
#include "intent.h"
#include "session.h"

#ifndef TAM_CLIF_VERSION
#define TAM_CLIF_VERSION "unknown"
#endif

static void usage(FILE *out)
{
	fprintf(out, "usage: tam-clif [--version] [--binds]\n");
}

int main(int argc, char **argv)
{
	bool want_version = false;
	bool want_binds = false;

	for (int i = 1; i < argc; i++) {
		if (strcmp(argv[i], "--version") == 0 ||
		    strcmp(argv[i], "-V") == 0) {
			want_version = true;
		} else if (strcmp(argv[i], "--binds") == 0) {
			want_binds = true;
		} else {
			usage(stderr);
			return 2;
		}
	}

	if (want_version) {
		printf("tam-clif %s (libtam %s)\n", TAM_CLIF_VERSION,
		       tam_version());
		return 0;
	}

	if (want_binds) {
		struct clif_keymap km;
		char err[300] = "";
		int rc;

		clif_keymap_init(&km);
		rc = clif_keymap_load_default(&km, NULL, err, sizeof err);
		if (rc == 0)
			rc = clif_keymap_print_binds(&km, stdout);
		clif_keymap_free(&km);
		if (rc < 0) {
			fprintf(stderr, "tam-clif: %s\n",
			        err[0] ? err : "cannot print bindings");
			return 1;
		}
		return 0;
	}

	struct clif_config cfg;
	if (clif_config_init(&cfg) < 0) {
		fprintf(stderr, "tam-clif: out of memory\n");
		return 1;
	}

	bool found;
	char err[300] = "";
	int rc = clif_config_load_default(&cfg, &found, NULL, err, sizeof err);
	struct clif_snapshot accounts = { 0 };

	if (rc == 0)
		rc = clif_accounts_load_default(&accounts, err, sizeof err);
	if (rc == 0)
		rc = clif_session_run(&cfg, &accounts, err, sizeof err);
	if (rc < 0)
		fprintf(stderr, "tam-clif: %s\n", err[0] ? err : "cannot start");
	clif_accounts_free(&accounts);
	clif_config_free(&cfg);
	return rc < 0 ? 1 : 0;
}
