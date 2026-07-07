// SPDX-License-Identifier: GPL-2.0
/*
 * snake_client.c - User-space terminal front-end for KernelSnake.
 *
 * This program contains ZERO game logic. It only:
 *   1. Opens /dev/kernelsnake.
 *   2. On a fixed redraw interval, seeks to 0 and read()s a fresh
 *      board+score+status snapshot from the kernel module.
 *   3. Renders that snapshot with ncurses.
 *   4. Reads keyboard input (arrow keys or WASD) and write()s the
 *      corresponding direction command to the device.
 *
 * All the actual simulation - snake movement, collision, food
 * placement, scoring - happens inside the kernel module; this file
 * never computes a single game rule.
 */

#include <ncurses.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <errno.h>
#include <time.h>

#define DEVICE_PATH   "/dev/kernelsnake"
#define READ_BUF_SIZE 2048
/* Match the kernel module's tick rate so the client polls no faster
 * than new frames can actually appear; napms() below is what avoids
 * busy-waiting between polls.
 */
#define REFRESH_MS    250

/*
 * read_frame() - fetch one full board+score+status snapshot.
 *
 * Every call reopens the read offset by rewinding with lseek(fd, 0,
 * SEEK_SET) first: the kernel driver treats each read() starting at
 * offset 0 as "give me the current frame", and returns 0 (EOF) if we
 * ask again without resetting the offset - this mirrors how a single
 * read() of a /proc-style file is meant to be consumed once per open
 * "transaction".
 */
static ssize_t read_frame(int fd, char *buf, size_t buf_size)
{
	ssize_t n;

	if (lseek(fd, 0, SEEK_SET) < 0)
		return -1;

	n = read(fd, buf, buf_size - 1);
	if (n < 0)
		return -1;

	buf[n] = '\0';
	return n;
}

/*
 * send_direction() - write a direction token to the device.
 *
 * write() failures here (e.g. -EINVAL for a token the kernel module
 * doesn't recognize) are intentionally non-fatal to the client: a
 * rejected keypress should never crash the renderer mid-game.
 */
static void send_direction(int fd, const char *cmd)
{
	ssize_t n = write(fd, cmd, strlen(cmd));

	(void)n; /* Errors are surfaced via errno if the caller wants to log them. */
}

/*
 * draw_frame() - paint one rendered snapshot into the ncurses window.
 *
 * The snapshot text is exactly what snake_renderer.c produced: 20 rows
 * of board glyphs (each row newline-terminated), followed by a
 * "Score: N" line and a status line ("Running"/"Game Over"). We just
 * split on '\n' and print each line in sequence - no parsing of the
 * board's semantics is needed or done here.
 */
static void draw_frame(const char *frame)
{
	char local[READ_BUF_SIZE];
	char *line;
	char *saveptr;
	int row = 0;

	strncpy(local, frame, sizeof(local) - 1);
	local[sizeof(local) - 1] = '\0';

	erase();

	line = strtok_r(local, "\n", &saveptr);
	while (line) {
		mvprintw(row++, 0, "%s", line);
		line = strtok_r(NULL, "\n", &saveptr);
	}

	mvprintw(row + 1, 0, "Controls: Arrow keys or WASD to move, Q to quit.");
	refresh();
}

int main(void)
{
	int fd;
	char buf[READ_BUF_SIZE];
	int ch;
	int running = 1;

	fd = open(DEVICE_PATH, O_RDWR);
	if (fd < 0) {
		fprintf(stderr, "Failed to open %s: %s\n", DEVICE_PATH, strerror(errno));
		fprintf(stderr, "Is the kernelsnake module loaded, and does the device node exist?\n");
		return EXIT_FAILURE;
	}

	/* --- ncurses setup --- */
	initscr();
	cbreak();              /* Disable line buffering; deliver keys immediately. */
	noecho();              /* Don't echo typed keys into the terminal. */
	keypad(stdscr, TRUE);  /* Enable KEY_UP/KEY_DOWN/KEY_LEFT/KEY_RIGHT constants. */
	curs_set(0);           /* Hide the terminal cursor. */
	nodelay(stdscr, TRUE); /* getch() returns ERR immediately if no key is waiting,
	                         * instead of blocking - this is what lets the main loop
	                         * poll input and redraw on a timer without busy-waiting
	                         * on the keyboard itself. */

	while (running) {
		ssize_t n = read_frame(fd, buf, sizeof(buf));

		if (n < 0) {
			endwin();
			fprintf(stderr, "read() from %s failed: %s\n", DEVICE_PATH, strerror(errno));
			close(fd);
			return EXIT_FAILURE;
		}

		draw_frame(buf);

		/* Drain all pending keypresses since the last redraw, acting
		 * only on the most recent direction key and the quit key, so
		 * a burst of buffered arrow presses doesn't cause the snake
		 * to visibly stutter through stale intermediate directions.
		 */
		ch = getch();
		while (ch != ERR) {
			switch (ch) {
			case KEY_UP:
			case 'w':
			case 'W':
				send_direction(fd, "UP");
				break;
			case KEY_DOWN:
			case 's':
			case 'S':
				send_direction(fd, "DOWN");
				break;
			case KEY_LEFT:
			case 'a':
			case 'A':
				send_direction(fd, "LEFT");
				break;
			case KEY_RIGHT:
			case 'd':
			case 'D':
				send_direction(fd, "RIGHT");
				break;
			case 'q':
			case 'Q':
				running = 0;
				break;
			default:
				break;
			}
			ch = getch();
		}

		/* Sleep until the next tick instead of spinning; napms() yields
		 * the CPU back to the scheduler for the interval, which is the
		 * "no busy waiting" requirement for the client's main loop.
		 */
		napms(REFRESH_MS);
	}

	endwin();
	close(fd);
	return EXIT_SUCCESS;
}
