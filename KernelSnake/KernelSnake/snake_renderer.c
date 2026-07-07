// SPDX-License-Identifier: GPL-2.0
/*
 * snake_renderer.c - Pure formatting: game state in, ASCII text out.
 *
 * No locking, no user-copy, no device knowledge lives here on purpose.
 */

#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/errno.h>

#include "snake_game.h"
#include "snake_renderer.h"

/* Cell glyphs, matching the spec: head '@', body 'O', food '*',
 * empty '.', wall '#'.
 */
#define GLYPH_HEAD  '@'
#define GLYPH_BODY  'O'
#define GLYPH_FOOD  '*'
#define GLYPH_EMPTY '.'
#define GLYPH_WALL  '#'

static char cell_glyph(struct snake_game_state *state, int x, int y)
{
	int i;

	if (x == 0 || x == BOARD_WIDTH - 1 || y == 0 || y == BOARD_HEIGHT - 1)
		return GLYPH_WALL;

	if (state->segments[0].x == x && state->segments[0].y == y)
		return GLYPH_HEAD;

	for (i = 1; i < state->length; i++) {
		if (state->segments[i].x == x && state->segments[i].y == y)
			return GLYPH_BODY;
	}

	if (state->food.x == x && state->food.y == y)
		return GLYPH_FOOD;

	return GLYPH_EMPTY;
}

ssize_t snake_render_board(struct snake_game_state *state, char *buf, size_t buf_size)
{
	size_t pos = 0;
	int x, y;
	int written;

	for (y = 0; y < BOARD_HEIGHT; y++) {
		for (x = 0; x < BOARD_WIDTH; x++) {
			if (pos + 1 >= buf_size)
				return -ENOSPC;
			buf[pos++] = cell_glyph(state, x, y);
		}
		if (pos + 1 >= buf_size)
			return -ENOSPC;
		buf[pos++] = '\n';
	}

	written = scnprintf(buf + pos, buf_size - pos, "Score: %u\n%s\n",
			     state->score,
			     state->game_over ? "Game Over" : "Running");
	if (written <= 0)
		return -ENOSPC;

	pos += written;
	return (ssize_t)pos;
}
