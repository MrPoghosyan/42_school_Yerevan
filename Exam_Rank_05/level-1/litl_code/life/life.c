#include "life.h"

int create_board(t_board *board, int width, int height)
{
	board->width = width;
	board->height = height;
	board->cells = calloc((size_t)width * (size_t)height, sizeof(char));
	if (!board->cells) return 1;
	return 0;
}

char get_cell(t_board *board, int x, int y)
{
	if (x < 0 || x >= board->width || y < 0 || y >= board->height)
		return 0;
	return board->cells[y * board->width + x];
}

void set_cell(t_board *board, int x, int y, char value)
{
	if (x < 0 || x >= board->width || y < 0 || y >= board->height)
		return ;
	board->cells[y * board->width + x] = value;
}

void print_board(t_board *board)
{
	for (int y = 0; y < board->height; y++) {
		for (int x = 0; x < board->width; x++) {
			if (get_cell(board, x, y))
				putchar('O');
			else
				putchar(' ');
		}
		putchar('\n');
	}
}
