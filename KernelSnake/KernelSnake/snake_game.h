/* SPDX-License-Identifier: GPL-2.0 */
/*
 * snake_game.h - Core game state and logic API for KernelSnake.
 *
 * All game state (board, snake body, food, score, direction, game-over
 * flag) lives here and is protected by a single mutex. Every other
 * subsystem (character device, timer, renderer) goes through the
 * functions declared in this header instead of touching the struct
 * fields directly, so the locking discipline stays in one place.
 */

#ifndef _SNAKE_GAME_H
#define _SNAKE_GAME_H

#include <linux/types.h>
#include <linux/mutex.h>

#define BOARD_WIDTH   20
#define BOARD_HEIGHT  20

/* Upper bound on snake length: every playable cell could theoretically
 * be occupied by the snake body, so size the segment array for the
 * worst case and avoid any dynamic allocation in the tick path.
 */
#define MAX_SNAKE_LEN (BOARD_WIDTH * BOARD_HEIGHT)

enum snake_direction {
	DIR_UP = 0,
	DIR_DOWN,
	DIR_LEFT,
	DIR_RIGHT,
};

struct snake_segment {
	int x;
	int y;
};

/*
 * struct snake_game_state - single global instance of the game.
 * @segments:    ring-style array of body coordinates, segments[0] is the head.
 * @length:      number of valid entries in @segments.
 * @direction:   current heading; only changed if the requested turn is legal.
 * @pending_dir: direction requested via write(), applied on the next tick.
 * @food:        current food coordinates.
 * @score:       number of food items eaten.
 * @game_over:   set once the snake collides with a wall or itself.
 * @lock:        serializes all access to this structure (timer vs read vs write).
 * @rng_state:   small xorshift PRNG state used for food placement, so we
 *               avoid pulling in get_random_bytes() for something this cheap.
 */
struct snake_game_state {
	struct snake_segment segments[MAX_SNAKE_LEN];
	int length;
	enum snake_direction direction;
	enum snake_direction pending_dir;
	struct snake_segment food;
	unsigned int score;
	bool game_over;
	struct mutex lock;
	u32 rng_state;
};

/* Lifecycle */
void snake_game_init(struct snake_game_state *state);

/* Called from timer context (softirq): advance the simulation by one tick. */
void snake_game_tick(struct snake_game_state *state);

/*
 * Called from write(): validate and queue a direction change. Returns
 * true if the command string was recognized (regardless of whether the
 * turn was legal to apply), false if the token is unknown.
 */
bool snake_game_set_direction(struct snake_game_state *state, const char *cmd);

/*
 * Render the full board + score + status into @buf (caller-owned,
 * @buf_size bytes). Returns the number of bytes written (excluding the
 * NUL terminator), or a negative value if @buf_size is too small.
 */
ssize_t snake_game_render(struct snake_game_state *state, char *buf, size_t buf_size);

/* Reset the game to a fresh initial state (used when restarting after game over). */
void snake_game_reset(struct snake_game_state *state);

#endif /* _SNAKE_GAME_H */
