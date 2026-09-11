#include "bsq.h"

int read_header(FILE *fp, t_map *map)
{
	int matched = fscanf(fp, " %d %c %c %c", &map->rows,
			&map->empty, &map->obstacle, &map->full);
	if (matched != 4 || map->rows <= 0)
		return 1;
	if (map->empty == map->obstacle || map->empty == map->full
			|| map->obstacle == map->full)
		return 1;
	(void)fscanf(fp,"%*[^\n]");
	(void)fscanf(fp, "%*c");
	return 0;
}

int read_grid(FILE *fp, t_map *map)
{
	ssize_t len;
	size_t cap;

	map->grid = calloc(map->rows, sizeof(char *));
	map->lengths = calloc(map->rows, sizeof(int));
	if (!map->grid || !map->lengths) return 1;
	for (int i = 0; i < map->rows; i++) {
		cap = 0;
		len = getline(&map->grid[i], &cap, fp);
		if (len <= 0) return 1;
		map->lengths[i] = (int)len;
	}
	return 0;
}

void free_map(t_map *map)
{
	if (map->grid) {
		for (int i = 0; i < map->rows; i++)
			free(map->grid[i]);
		free(map->grid);
	}
	if (map->lengths)
		free(map->lengths);
}
