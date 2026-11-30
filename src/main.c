/* tam-clif: terminal mail client. P1/0.1.0 is the build skeleton only. */
#include <stdio.h>
#include <string.h>

#include <tam.h>

#ifndef TAM_CLIF_VERSION
#define TAM_CLIF_VERSION "unknown"
#endif

int main(int argc, char **argv)
{
	if (argc != 2 || (strcmp(argv[1], "--version") != 0 &&
			  strcmp(argv[1], "-V") != 0)) {
		fprintf(stderr, "usage: tam-clif --version\n");
		return 2;
	}

	printf("tam-clif %s (libtam %s)\n", TAM_CLIF_VERSION, tam_version());
	return 0;
}
