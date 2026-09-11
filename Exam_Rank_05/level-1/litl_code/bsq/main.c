#include "bsq.h"

static int process_file(char *path)
{
	FILE *fp = fopen(path, "r");
	if (!fp) return 1;
	int ret = process_stream(fp);
	fclose(fp);
	return ret;
}

int main(int argc, char **argv)
{
	if (argc == 1)
		process_stream(stdin);
	else
		for (int i = 1; i < argc; i++)
			process_file(argv[i]);
	return 0;
}
