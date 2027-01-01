CC = gcc
CFLAGS = -std=c11 -O2 -Wall -Wextra -Werror -Isrc
GUEST = -m32 -ffreestanding -fno-pie -fno-stack-protector -fno-builtin -mno-sse -mno-mmx -msoft-float -mpreferred-stack-boundary=2
QEMU ?= qemu-system-i386
VM = $(QEMU) -kernel build/wheel.elf -display none -serial stdio -monitor none -nic none -no-reboot
CORE = src/wheel.c src/wheel.h src/bench.h
.PHONY: all clean demo test check run smoke sanitize
all: demo
build:
	mkdir -p build
build/sim: $(CORE) src/sim.c | build
	$(CC) $(CFLAGS) src/wheel.c src/sim.c -o $@
build/test: $(CORE) tests/test.c | build
	$(CC) $(CFLAGS) src/wheel.c tests/test.c -o $@
build/trace.csv: build/sim
	./build/sim > $@
demo: build/trace.csv tools/report.py
	python3 tools/report.py
test: build/test build/trace.csv
	./build/test
	python3 tests/trace.py
sanitize: | build
	$(CC) $(CFLAGS) -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie src/wheel.c tests/test.c -o build/sanitize
	./build/sanitize
build/wheel.elf: $(CORE) baremetal/guest.c baremetal/start.S baremetal/link.ld | build
	$(CC) $(CFLAGS) $(GUEST) -c src/wheel.c -o build/core.o
	$(CC) $(CFLAGS) $(GUEST) -c baremetal/guest.c -o build/guest.o
	$(CC) -m32 -c baremetal/start.S -o build/start.o
	ld -m elf_i386 -T baremetal/link.ld build/start.o build/core.o build/guest.o -o $@
run: build/wheel.elf
	$(VM)
smoke: build/wheel.elf
	QEMU="$(QEMU)" python3 tests/serial.py
check: test demo smoke
clean:
	rm -rf build
