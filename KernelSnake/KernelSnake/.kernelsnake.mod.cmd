savedcmd_kernelsnake.mod := printf '%s\n'   snake_module.o snake_game.o snake_timer.o snake_device.o snake_renderer.o | awk '!x[$$0]++ { print("./"$$0) }' > kernelsnake.mod
