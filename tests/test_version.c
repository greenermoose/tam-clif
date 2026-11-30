/* Check that the version define and the static libtam link are real. */
#include <stdio.h>
#include <string.h>

#include <tam.h>

#ifndef TAM_CLIF_VERSION
#define TAM_CLIF_VERSION "unknown"
#endif

int main(void)
{
	const char *libtam = tam_version();

	if (strcmp(TAM_CLIF_VERSION, "unknown") == 0) {
		fprintf(stderr, "test_version: no version from the Makefile\n");
		return 1;
	}
	if (libtam == NULL || libtam[0] == '\0') {
		fprintf(stderr, "test_version: libtam is not linked\n");
		return 1;
	}

	printf("test_version: tam-clif %s, libtam %s\n", TAM_CLIF_VERSION,
	       libtam);
	return 0;
}
