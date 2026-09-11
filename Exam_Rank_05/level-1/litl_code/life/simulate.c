#include "life.h"

static int count_neighbors(t_board *board, int x, int y)
{
	int count = 0;

	for (int dy = -1; dy <= 1; dy++)
		for (int dx = -1; dx <= 1; dx++)
			if ((dx != 0 || dy != 0) && get_cell(board, x+dx, y+dy))
				count++;
	return (count);
}

static void step_once(t_board *board)
{
	t_board next;
	int n;

	create_board(&next, board->width, board->height);
	for (int y = 0; y < board->height; y++) {
		for (int x = 0; x < board->width; x++) {
			n = count_neighbors(board, x, y);
			if (n == 3 || (n == 2 && get_cell(board, x, y)))
				set_cell(&next, x, y, 1);
	} }
	free(board->cells);
	board->cells = next.cells;
}

void run_iterations(t_board *board, int iterations)
{
	for (int i = 0; i < iterations; i++)
		step_once(board);
}
