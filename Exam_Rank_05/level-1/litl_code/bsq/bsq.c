#include "bsq.h"

static int line_width(t_map *map, int i)
{
	int len = map->lengths[i];
	if (map->grid[i][len-1] == '\n')
		len--;
	return len;
}

int check_grid(t_map *map)
{
	int width = line_width(map, 0);
	if (width <= 0)
		return 1;
	map->cols = width;
	for (int i = 0; i < map->rows; i++) {
		if (line_width(map, i) != width)
			return 1;
		if (i < map->rows -1
				&& map->grid[i][map->lengths[i] -1] != '\n')
			return 1;
		for (int j = 0; j < width; j++)
			if (map->grid[i][j] != map->empty
					&& map->grid[i][j] != map->obstacle
					&& map->grid[i][j] != map->full)
				return 1;
	}
	return 0;
}

void print_map(t_map *map)
{
	for (int i = 0; i < map->rows; i++) {
		fputs(map->grid[i], stdout);
		if (map->grid[i][map->lengths[i] -1] != '\n')
			fputs("\n", stdout);
	}
}

int process_stream(FILE *fp)
{
	t_map map;

	map.grid = NULL;
	map.lengths = NULL;
	if (read_header(fp, &map))
		return (fputs("map error\n", stderr), 1);
	if (read_grid(fp, &map) || check_grid(&map))
		return (free_map(&map), fputs("map error\n", stderr), 1);
	solve_map(&map);
	print_map(&map);
	free_map(&map);
	return 0;
}
