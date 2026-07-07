// SPDX-License-Identifier: GPL-2.0
/*
 * snake_timer.c - Periodic game tick driver.
 *
 * We use the classic timer_list API rather than hrtimer because a
 * 250ms cadence has no need for high-resolution accuracy, and
 * timer_list callbacks run in softirq context, which is exactly where
 * we want the game tick to live: cheap, non-sleeping, and naturally
 * serialized against itself per-CPU.
 */

#include <linux/kernel.h>
#include <linux/timer.h>
#include <linux/jiffies.h>
#include <linux/module.h>

#include "snake_timer.h"
#include "snake_game.h"

/*
 * snake_timer_callback() - fires every SNAKE_TICK_MS.
 * @t: embedded timer_list, recovered via container_of/from_timer.
 *
 * Advances the simulation by one tick and, if the game is still
 * running, rearms itself. This self-rearming pattern (instead of a
 * separate workqueue or periodic hrtimer) keeps the tick period exact
 * and keeps all game-state access inside the softirq context, so the
 * only cross-context synchronization needed anywhere in the module is
 * the single mutex in snake_game_state.
 */
static void snake_timer_callback(struct timer_list *t)
{
	struct snake_timer *st = container_of(t, struct snake_timer, timer);

	snake_game_tick(st->game);

	if (st->running)
		mod_timer(&st->timer, jiffies + msecs_to_jiffies(SNAKE_TICK_MS));
}

void snake_timer_start(struct snake_timer *st, struct snake_game_state *game)
{
	st->game = game;
	st->running = true;

	timer_setup(&st->timer, snake_timer_callback, 0);
	mod_timer(&st->timer, jiffies + msecs_to_jiffies(SNAKE_TICK_MS));
}

void snake_timer_stop(struct snake_timer *st)
{
	/*
	 * Clear the running flag first so that if the callback is
	 * currently executing on another CPU, it will see running ==
	 * false and choose not to call mod_timer() again. Then
	 * timer_delete_sync() blocks until any such in-flight callback
	 * has fully returned, guaranteeing no callback can execute
	 * after this function returns - safe to free state afterward.
	 */
	st->running = false;
	timer_delete_sync(&st->timer);
}
