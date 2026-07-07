# KernelSnake

A terminal Snake game whose **entire game simulation runs inside a Linux
kernel module**. The user-space program is a dumb terminal: it never
computes a single game rule. It just opens a character device, reads a
rendered ASCII frame, draws it with ncurses, and writes back direction
commands.

## Architecture

```
                     ┌───────────────────────────────────────┐
                     │           snake_module.ko              │
                     │                                        │
   read()   ───────► │  snake_device.c   (chardev fops)       │
   write()  ───────► │       │                                │
                     │       ▼                                │
                     │  snake_game.c     (state + rules)◄───┐ │
                     │       │        ▲                     │ │
                     │       ▼        │                     │ │
                     │  snake_renderer.c   snake_timer.c ────┘ │
                     │  (state -> ASCII)   (250ms tick,        │
                     │                      timer_setup/       │
                     │                      mod_timer)         │
                     └───────────────────────────────────────┘
                                     │  /dev/kernelsnake
                                     ▼
                     ┌───────────────────────────────────────┐
                     │       user/snake_client (ncurses)      │
                     │  - reopens/reads a frame every 250ms   │
                     │  - draws the board                     │
                     │  - reads keys, writes direction cmds   │
                     └───────────────────────────────────────┘
```

**Module decomposition:**

| File | Responsibility |
|---|---|
| `snake_module.c` | `module_init`/`module_exit`; wires game, timer, and device together in dependency order. |
| `snake_game.c/.h` | All game rules: movement, wall/self collision, food placement, scoring, direction validation. Owns the single `mutex` that serializes every access to shared state. |
| `snake_timer.c/.h` | `timer_setup()` + `mod_timer()` self-rearming 250ms tick that calls into `snake_game_tick()`. `timer_delete_sync()` on unload guarantees no callback outlives the module. |
| `snake_device.c/.h` | `register_chrdev()`-based `/dev/kernelsnake` character device: `open`/`release`/`read`/`write`, `copy_to_user`/`copy_from_user`. Pure I/O glue — no game rules. |
| `snake_renderer.c/.h` | Pure function: game state in, ASCII board + score + status text out. No locking, no user-copy. |
| `user/snake_client.c` | ncurses front-end. No game logic — only rendering and input forwarding. |

The only synchronization primitive in the whole design is the single
`struct mutex` embedded in `snake_game_state`. The timer callback,
`read()`, and `write()` all take it for the duration of their access to
shared state, which is enough because none of those three paths ever
sleeps while holding it.

## Requirements

- A Linux system with kernel headers installed for your **running**
  kernel (`uname -r` must match a package under `/lib/modules/`).
- `build-essential`, `libncurses-dev`.

```bash
sudo apt update
sudo apt install build-essential linux-headers-$(uname -r) libncurses-dev
```

> **A note on the target kernel:** this project targets modern
> upstream chardev/timer APIs (`register_chrdev()`, single-argument
> `class_create(name)` introduced in 6.4, `timer_setup()`/`mod_timer()`,
> `timer_delete_sync()`). It was built and verified against a real
> 6.11 kernel header tree during development. If your running kernel
> predates the 6.4 `class_create()` signature change, you will need to
> add back the `owner` argument (`class_create(THIS_MODULE, name)`) in
> `snake_device.c`.

## Compilation

Build the kernel module:

```bash
cd KernelSnake
make
```

This produces `snake_module.ko`. Internally, Kbuild links the module's
five source files into one composite object; the Makefile renames the
final artifact to `snake_module.ko` as its last step (see the comment
at the top of `Makefile` for why an intermediate name is needed).

Build the user-space client:

```bash
cd user
make
```

This produces `user/snake_client`.

## Loading the module

```bash
cd KernelSnake
sudo insmod snake_module.ko
```

Check the kernel log to confirm it registered:

```bash
dmesg | tail -n 5
# kernelsnake: loading module
# kernelsnake: registered /dev/kernelsnake (major <N>)
# kernelsnake: module loaded successfully
```

Confirm the device node exists (it's created automatically via
`class_create()`/`device_create()`):

```bash
ls -l /dev/kernelsnake
```

### Creating the device node manually (fallback)

If for any reason the automatic `udev`-based node wasn't created, you
can make it by hand using the major number printed in `dmesg`:

```bash
MAJOR=$(dmesg | grep -oP 'kernelsnake: registered /dev/kernelsnake \(major \K[0-9]+' | tail -1)
sudo mknod /dev/kernelsnake c "$MAJOR" 0
sudo chmod 666 /dev/kernelsnake
```

## Running the client

```bash
cd user
./snake_client
```

You should see a bordered 20x20 board with `@` (head), `O` (body),
`*` (food), `.` (empty), and `#` (wall).

### Gameplay

- Move with **arrow keys** or **WASD**.
- The snake turns immediately on the next tick (every 250ms).
- Eating `*` grows the snake by one segment and increases the score.
- Hitting a wall (`#`) or the snake's own body ends the game
  (`Game Over` is shown in the status line; the board freezes).
- Press **Q** to quit the client at any time.

### Interacting with the device directly

You don't need the ncurses client to control the game — the device
is a plain character device:

```bash
# Read the current frame as raw text:
cat /dev/kernelsnake

# Change direction:
echo LEFT > /dev/kernelsnake
echo w    > /dev/kernelsnake   # WASD also works
```

## Removing the module

```bash
cd KernelSnake
sudo rmmod snake_module
```

`snake_timer_stop()` calls `timer_delete_sync()` before the device and
class are torn down, so this is safe even if a tick is in flight at
the moment `rmmod` is invoked.

## Cleaning the project

```bash
cd KernelSnake
make clean
cd user
make clean
```

## Troubleshooting

**`insmod: ERROR: could not insert module snake_module.ko: Invalid module format`**
Your running kernel doesn't match the headers you built against.
Rebuild with headers matching `uname -r` exactly (`apt install
linux-headers-$(uname -r)`), then `make clean && make`.

**`open() failed: No such file or directory` from `snake_client`**
The module isn't loaded, or the device node wasn't created. Check
`lsmod | grep snake_module` and `ls -l /dev/kernelsnake`; see the
manual `mknod` fallback above.

**`open() failed: Permission denied`**
The device node was created with restrictive permissions. Either run
the client with `sudo`, or `sudo chmod 666 /dev/kernelsnake`.

**Board looks garbled or the client exits with `read() failed:
Message too long`**
This means the client's read buffer is smaller than one rendered
frame. `snake_client.c` allocates a 2048-byte buffer, well above the
worst case (20 rows × 21 bytes + a short header), so this should not
occur unless the renderer's buffer sizing was changed without
updating `READ_BUF_SIZE` to match.

**Snake never seems to turn on the exact key I pressed**
Direction changes are queued and applied on the *next* 250ms tick,
not synchronously with the keypress — this is intentional (it's how
the timer/game-state design avoids the timer callback and `write()`
racing on a direction field mid-tick). Also note: attempting to
reverse 180° directly into the snake's own body is silently ignored,
matching classic Snake behavior, rather than rejected as an error.

**Compiler warns `the compiler differs from the one used to build the
kernel`**
This is expected and harmless on most distro kernels; it's not
specific to this module. It only matters if you're chasing an
ABI-level bug and need bit-for-bit toolchain parity with your kernel.
