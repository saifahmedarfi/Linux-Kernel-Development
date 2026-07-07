// SPDX-License-Identifier: GPL-2.0
/*
 * snake_game.c - Core game simulation for KernelSnake.
 *
 * This file has no notion of character devices, timers, or user space.
 * It is a pure state machine: given the current state and a tick, it
 * produces the next state. Keeping it isolated like this is what makes
 * the rest of the module easy to reason about under the mutex.
 */

#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/slab.h>

#include "snake_game.h"
#include "snake_renderer.h"

/*
 * snake_prng() - tiny xorshift32 PRNG.
 *
 * We only need "good enough" randomness to scatter food around the
 * board; pulling in the full CSPRNG-backed get_random_bytes() would be
 * overkill and adds unnecessary entropy pool pressure for a game tick
 * that fires 4 times a second.
 */
static u32 snake_prng(struct snake_game_state *state)
{
	u32 x = state->rng_state;

	x ^= x << 13;
	x ^= x >> 17;
	x ^= x << 5;
	state->rng_state = x;
	return x;
}

/* Returns true if (x, y) is currently occupied by any snake segment. */
static bool snake_occupies(struct snake_game_state *state, int x, int y)
{
	int i;

	for (i = 0; i < state->length; i++) {
		if (state->segments[i].x == x && state->segments[i].y == y)
			return true;
	}
	return false;
}

/*
 * snake_place_food() - pick a new food coordinate that isn't on the snake.
 *
 * The board interior is (BOARD_WIDTH - 2) x (BOARD_HEIGHT - 2) since the
 * outer ring is reserved for walls. Bounded retry loop: with a 20x20
 * board and a snake capped well below the interior cell count in
 * practice, this converges almost immediately, but we still cap the
 * attempts so a pathological near-full board can never spin forever
 * inside a timer callback.
 */
static void snake_place_food(struct snake_game_state *state)
{
	int attempts;
	int x, y;

	for (attempts = 0; attempts < 1000; attempts++) {
		x = 1 + (snake_prng(state) % (BOARD_WIDTH - 2));
		y = 1 + (snake_prng(state) % (BOARD_HEIGHT - 2));

		if (!snake_occupies(state, x, y)) {
			state->food.x = x;
			state->food.y = y;
			return;
		}
	}

	/* Board is essentially full; leave food wherever it last was. */
}

void snake_game_reset(struct snake_game_state *state)
{
	/* Caller holds state->lock (or this is init, before anyone else can see it). */
	memset(state->segments, 0, sizeof(state->segments));

	state->length = 3;
	/* Start the snake horizontally in the middle of the board, heading right. */
	state->segments[0].x = BOARD_WIDTH / 2;
	state->segments[0].y = BOARD_HEIGHT / 2;
	state->segments[1].x = BOARD_WIDTH / 2 - 1;
	state->segments[1].y = BOARD_HEIGHT / 2;
	state->segments[2].x = BOARD_WIDTH / 2 - 2;
	state->segments[2].y = BOARD_HEIGHT / 2;

	state->direction = DIR_RIGHT;
	state->pending_dir = DIR_RIGHT;
	state->score = 0;
	state->game_over = false;

	snake_place_food(state);
}

void snake_game_init(struct snake_game_state *state)
{
	mutex_init(&state->lock);

	/* Seed the PRNG from a cheap, always-available time source. Not
	 * cryptographic, and it doesn't need to be: food placement just
	 * needs to look unpredictable to a human player.
	 */
	state->rng_state = (u32)jiffies | 1u; /* ensure non-zero seed */

	mutex_lock(&state->lock);
	snake_game_reset(state);
	mutex_unlock(&state->lock);
}

/*
 * is_opposite() - true if @a and @b are 180 degrees apart.
 *
 * A snake can never reverse directly into itself, so a turn request
 * that is exactly opposite to the current heading is silently ignored
 * rather than rejected outright - this matches classic Snake behavior
 * where pressing the reverse key just does nothing.
 */
static bool is_opposite(enum snake_direction a, enum snake_direction b)
{
	return (a == DIR_UP && b == DIR_DOWN) ||
	       (a == DIR_DOWN && b == DIR_UP) ||
	       (a == DIR_LEFT && b == DIR_RIGHT) ||
	       (a == DIR_RIGHT && b == DIR_LEFT);
}

bool snake_game_set_direction(struct snake_game_state *state, const char *cmd)
{
	enum snake_direction requested;

	if (!strncasecmp(cmd, "UP", 2) || !strncasecmp(cmd, "W", 1))
		requested = DIR_UP;
	else if (!strncasecmp(cmd, "DOWN", 4) || !strncasecmp(cmd, "S", 1))
		requested = DIR_DOWN;
	else if (!strncasecmp(cmd, "LEFT", 4) || !strncasecmp(cmd, "A", 1))
		requested = DIR_LEFT;
	else if (!strncasecmp(cmd, "RIGHT", 5) || !strncasecmp(cmd, "D", 1))
		requested = DIR_RIGHT;
	else
		return false;

	mutex_lock(&state->lock);
	if (!state->game_over && !is_opposite(state->direction, requested))
		state->pending_dir = requested;
	mutex_unlock(&state->lock);

	return true;
}

void snake_game_tick(struct snake_game_state *state)
{
	struct snake_segment new_head;
	bool ate_food;
	int i;

	mutex_lock(&state->lock);

	if (state->game_over)
		goto out_unlock;

	state->direction = state->pending_dir;
	new_head = state->segments[0];

	switch (state->direction) {
	case DIR_UP:
		new_head.y -= 1;
		break;
	case DIR_DOWN:
		new_head.y += 1;
		break;
	case DIR_LEFT:
		new_head.x -= 1;
		break;
	case DIR_RIGHT:
		new_head.x += 1;
		break;
	}

	/* Wall collision: interior playable cells are [1, BOARD_*-2]. */
	if (new_head.x <= 0 || new_head.x >= BOARD_WIDTH - 1 ||
	    new_head.y <= 0 || new_head.y >= BOARD_HEIGHT - 1) {
		state->game_over = true;
		goto out_unlock;
	}

	/* Self collision: check against every segment except the tail,
	 * since the tail cell is vacated this same tick unless we just ate.
	 */
	for (i = 0; i < state->length - 1; i++) {
		if (state->segments[i].x == new_head.x &&
		    state->segments[i].y == new_head.y) {
			state->game_over = true;
			goto out_unlock;
		}
	}

	ate_food = (new_head.x == state->food.x && new_head.y == state->food.y);

	/* Shift body: move every segment one slot further from the head,
	 * working backward so we don't clobber values we still need.
	 */
	if (ate_food && state->length < MAX_SNAKE_LEN) {
		for (i = state->length; i > 0; i--)
			state->segments[i] = state->segments[i - 1];
		state->length++;
	} else {
		for (i = state->length - 1; i > 0; i--)
			state->segments[i] = state->segments[i - 1];
	}
	state->segments[0] = new_head;

	if (ate_food) {
		state->score++;
		snake_place_food(state);
	}

out_unlock:
	mutex_unlock(&state->lock);
}

ssize_t snake_game_render(struct snake_game_state *state, char *buf, size_t buf_size)
{
	/* snake_renderer.c owns the actual formatting; this module only
	 * exposes the locked state to it so that rendering logic doesn't
	 * need to know anything about the mutex.
	 */
	ssize_t ret;

	mutex_lock(&state->lock);
	ret = snake_render_board(state, buf, buf_size);
	mutex_unlock(&state->lock);

	return ret;
}
