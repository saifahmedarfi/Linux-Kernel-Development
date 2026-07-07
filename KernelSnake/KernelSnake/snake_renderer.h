/* SPDX-License-Identifier: GPL-2.0 */
/*
 * snake_renderer.h - Converts game state into the ASCII text blob
 * that the character device hands back to user space on read().
 *
 * This is deliberately kept separate from snake_game.c: the game
 * simulation shouldn't know or care how its state is textually
 * formatted, and the device layer shouldn't know the board layout
 * rules. All three concerns compose through plain function calls.
 */

#ifndef _SNAKE_RENDERER_H
#define _SNAKE_RENDERER_H

#include <linux/types.h>

struct snake_game_state;

/*
 * snake_render_board() - format board + score + status into @buf.
 *
 * Caller (snake_game_render) must already hold state->lock; this
 * function only reads fields, never locks.
 *
 * Returns number of bytes written (excluding NUL), or -ENOSPC if
 * @buf_size is insufficient.
 */
ssize_t snake_render_board(struct snake_game_state *state, char *buf, size_t buf_size);

/*
 * Upper bound on the rendered buffer size: (width + 1 newline) * height
 * rows, plus a generous fixed allowance for "Score: <uint>\nRunning\n"
 * or "Score: <uint>\nGame Over\n". Exposed so the device layer can size
 * its internal buffer without duplicating the arithmetic.
 */
#define SNAKE_RENDER_BUF_SIZE 1024

#endif /* _SNAKE_RENDERER_H */
