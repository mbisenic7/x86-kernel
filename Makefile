CC = gcc
LD = ld
OBJCOPY = objcopy
QEMU ?= qemu-system-i386
CFLAGS = -m32 -std=gnu11 -g -O2 -ffreestanding -fno-pie -fno-stack-protector -fno-builtin -mno-sse -mno-mmx -msoft-float -mpreferred-stack-boundary=2 -Wall -Wextra -Werror
OBJ = build/entry.o build/kernel.o build/memory.o build/console.o
VM = $(QEMU) -m 32M -drive file=build/milos.img,format=raw,if=ide -nic none -no-reboot -monitor none -serial stdio
.PHONY: all run serial test debug clean
all: build/milos.img
build:
	mkdir -p $@
build/boot.bin: src/boot.asm | build
	nasm -f bin $< -o $@
build/entry.o: src/entry.asm | build
	nasm -f elf32 -g -F dwarf $< -o $@
build/%.o: src/%.c src/os.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/kernel.elf: $(OBJ) src/kernel.ld
	$(LD) -m elf_i386 -T src/kernel.ld -o $@ $(OBJ)
build/milos.img: build/kernel.elf build/boot.bin
	$(OBJCOPY) -O binary $< build/kernel.bin
	test "$$(wc -c < build/kernel.bin)" -le 32768
	cat build/boot.bin build/kernel.bin > $@
	truncate -s 2M $@
run: all
	$(VM)
serial: all
	$(VM) -display none
debug: all
	$(VM) -display none -S -gdb tcp:127.0.0.1:1234
test: all
	QEMU="$(QEMU)" python3 tests/boot.py
	QEMU="$(QEMU)" python3 tests/keyboard.py
clean:
	rm -rf build
