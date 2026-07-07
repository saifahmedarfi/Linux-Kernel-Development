savedcmd_kernelsnake.o := ld -m elf_x86_64 -z noexecstack --no-warn-rwx-segments   -r -o kernelsnake.o @kernelsnake.mod  ; /usr/src/linux-headers-7.0.0-27-generic/tools/objtool/objtool --hacks=jump_label --hacks=noinstr --hacks=skylake --retpoline --rethunk --sls --stackval --static-call --uaccess --prefix=16  --link  --module kernelsnake.o

kernelsnake.o: $(wildcard /usr/src/linux-headers-7.0.0-27-generic/tools/objtool/objtool)
