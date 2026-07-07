savedcmd_toy_module.mod := printf '%s\n'   toy_module.o | awk '!x[$$0]++ { print("./"$$0) }' > toy_module.mod
