#include "bsq.h"

static int cell_empty(t_map *map, int i, int j)
{
	return (map->grid[i][j] == map->empty);
}

static int min3(int a, int b, int c)
{
	if (b < a) a = b;
	if (c < a) a = c;
	return a;
}

static void fill_square(t_map *map, int row, int col, int size)
{
	if (size <= 0) return ;
	for (int i = row; i < row + size; i++)
		for (int j = col; j < col + size; j++)
			map->grid[i][j] = map->full;
}

void solve_map(t_map *map)
{
	int *dp = calloc(map->rows * map->cols, sizeof(int));
	if (!dp) return ;
	int best_size = 0, best_row = 0, best_col = 0;
	for (int i = 0; i < map->rows; i++) {
		for (int j = 0; j < map->cols; j++) {
			if (cell_empty(map, i, j)) {
				if (i == 0 || j == 0)
					dp[i * map->cols + j] = 1;
				else
					dp[i * map->cols + j] = min3(
							dp[(i-1) * map->cols + j],
							dp[i * map->cols + (j-1)],
							dp[(i-1) * map->cols + (j-1)]) +1;
				if (dp[i * map->cols + j] > best_size) {
					best_size = dp[i * map->cols + j];
					best_row = i - best_size + 1;
					best_col = j - best_size +1;
	} } } }
	free(dp);
	fill_square(map, best_row, best_col, best_size);
}
