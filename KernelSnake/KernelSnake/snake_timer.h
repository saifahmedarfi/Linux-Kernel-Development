/* SPDX-License-Identifier: GPL-2.0 */
/*
 * snake_timer.h - Drives the game tick at a fixed interval using the
 * kernel's low-resolution timer API (timer_setup/mod_timer).
 */

#ifndef _SNAKE_TIMER_H
#define _SNAKE_TIMER_H

#include <linux/timer.h>

struct snake_game_state;

#define SNAKE_TICK_MS 250

/*
 * struct snake_timer - wraps a struct timer_list together with a
 * pointer back to the game state it drives and a running flag so the
 * callback knows whether to reschedule itself or stop.
 */
struct snake_timer {
	struct timer_list timer;
	struct snake_game_state *game;
	bool running;
};

/* Initializes the timer and arms it for the first tick. */
void snake_timer_start(struct snake_timer *st, struct snake_game_state *game);

/*
 * Stops the timer and blocks until any in-flight callback on another
 * CPU has finished, so module unload can never race a timer callback
 * that is mid-execution against freed memory.
 */
void snake_timer_stop(struct snake_timer *st);

#endif /* _SNAKE_TIMER_H */
