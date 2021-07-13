#include <stdio.h>
#include <stdlib.h>
#include "disassemble.h"

int main(int argc, const char **argv)
{
	if (argc < 2) {
		fprintf(stderr, "Usage: %s infile\n", argv[0]);
		return 1;
	}

	FILE *fp = fopen(argv[1], "rb");
	fseek(fp, 0L, SEEK_END);
	unsigned size = ftell(fp);
	rewind(fp);

	uint64_t *code = malloc(size); 
	fread(code, 1, size, fp);
	fclose(fp);

	disassemble_valhall(stdout, code, size);
}
