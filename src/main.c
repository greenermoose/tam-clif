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

#include "config.h"
#include "session.h"

#ifndef TAM_CLIF_VERSION
#define TAM_CLIF_VERSION "unknown"
#endif

static void usage(FILE *out)
{
	fprintf(out, "usage: tam-clif [--version]\n");
}

int main(int argc, char **argv)
{
	bool want_version = false;

	for (int i = 1; i < argc; i++) {
		if (strcmp(argv[i], "--version") == 0 ||
		    strcmp(argv[i], "-V") == 0) {
			want_version = true;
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

	struct clif_config cfg;
	if (clif_config_init(&cfg) < 0) {
		fprintf(stderr, "tam-clif: out of memory\n");
		return 1;
	}

	bool found = false;
	char err[300] = "";
	char *path = NULL;
	int rc = clif_config_load_default(&cfg, &found, &path, err, sizeof err);
	if (rc < 0) {
		fprintf(stderr, "tam-clif: %s\n", err[0] ? err :
		        "cannot load config");
		free(path);
		clif_config_free(&cfg);
		return 1;
	}
	(void)found;
	rc = clif_session_run(&cfg, err, sizeof err);
	if (rc < 0) {
		fprintf(stderr, "tam-clif: %s\n", err[0] ? err :
		        "cannot run the terminal session");
		free(path);
		clif_config_free(&cfg);
		return 1;
	}
	free(path);
	clif_config_free(&cfg);
	return 0;
}
