# 32-bit x86 Kernel and Bootloader

A 32-bit x86 teaching kernel with its own 512-byte BIOS bootloader. Boot it in QEMU, inspect the frame pool, test the heap and watch two kernel tasks share one CPU with the shell.

![Live VGA console captured from QEMU](docs/console.png)

## Wheel control in QEMU

[WheelLab](WheelLab/) is a standalone C firmware exercise with a 100 Hz control loop, serial commands and an interactive replay of a wheel jam, command timeout and encoder glitch. It boots independently of the kernel below.

## Try it on a Mac

With Homebrew installed, open Terminal in this folder and run the following.

```sh
brew install qemu
sh demo.sh
```

The repository includes `demo/milos.img`. The launcher uses a temporary disk snapshot and disables the emulated network. On Linux, install `qemu-system-x86` and run the same script. To see the VGA display, run `qemu-system-i386 -m 32M -drive file=demo/milos.img,format=raw,if=ide -snapshot -nic none`.

At `mos>`, enter these commands one at a time.

| Command | What to watch |
| --- | --- |
| `help` | Show all commands. |
| `ps` twice | Both background counters advance between calls. |
| `ticks` | Timer interrupts since boot at approximately 100 Hz. |
| `mem` | Free physical frames, free heap bytes and largest block. |
| `test` | Reuse a released frame, split blocks, check payloads and coalesce. |
| `bench` then `mem` | Run 8,192 allocation/free pairs. The largest free block should return to 262,128 bytes. |
| `clear` | Clear the VGA display. |
| `halt` | Stop execution in the guest. Close QEMU with Ctrl+C from the serial terminal. |

## Rebuild and verify

On an x86 Linux machine with GCC and GNU binutils, use the following commands.

```sh
sudo apt-get install build-essential gcc-multilib nasm qemu-system-x86 python3
make clean
make test
make run
```

Alternatively, build in an x86 Linux container. The build runs both QEMU tests.

```sh
docker build --platform linux/amd64 -t milos-os .
docker run --rm -it --platform linux/amd64 milos-os
```

`make serial` boots the current build headlessly. After editing the source, `make test && cp build/milos.img demo/` refreshes the bundled image. Use QEMU only. The target is a legacy BIOS PC with IDE, a 16550 serial port and at least 16 MiB of RAM.

## From sector zero to the prompt

```mermaid
flowchart LR
  BIOS --> Boot[Boot sector]
  Boot --> GDT[Protected mode]
  GDT --> Init[Clear BSS and load IDT]
  Init --> MM[Paging and heap]
  MM --> Shell
  PIT[Timer IRQ] --> Switch[Stack switch]
  Switch --> Shell
  Switch --> Tasks[Two counters]
  Keyboard[PS/2 IRQ] --> Ring[Input buffer] --> Shell
```

1. [boot.asm](src/boot.asm) reads 64 sectors from LBA 1 into physical address `0x10000`. It enables A20, loads a flat GDT and enters protected mode. The Makefile rejects kernels above 32 KiB.
2. [entry.asm](src/entry.asm) clears BSS and supplies interrupt stubs. Each stub normalizes the error code, saves registers and hands the stack pointer to C.
3. [memory.c](src/memory.c) identity maps the first 16 MiB except page zero. A bitmap covers 3,072 frames in the 2–14 MiB range. A separate 256 KiB heap at virtual address `0x01000000` maps 64 of those frames. The first-fit allocator uses 16-byte alignment and merges adjacent free blocks.
4. [kernel.c](src/kernel.c) remaps the interrupt controllers and programs the PIT. Each timer interrupt saves the current stack, selects the next of three tasks and returns its stack pointer to the assembly epilogue. `iretd` resumes that task. The keyboard IRQ writes into a 64-byte ring buffer.
5. [console.c](src/console.c) mirrors the shell to COM1 and VGA. The PS/2 driver covers unshifted US keys.

### Debug a context switch

Run `make debug`. In a second terminal run `gdb build/kernel.elf`, then enter the commands below.

```gdb
target remote 127.0.0.1:1234
break kernel
continue
break interrupt
continue
print current
print *f
```

### Evidence and limits

[Recorded test output](docs/test-run.txt) comes from two QEMU boots. One drives serial input and checks that the counters advance, the second injects keyboard scan codes and captures the VGA display. The benchmark reports a virtualized timestamp-counter delta. Host load and emulation affect this value.

Every task shares ring 0 and one address space. The heap is owned by the shell. There is no user mode, disk filesystem, SMP support or dynamic firmware memory discovery. A useful extension would be a separate address space per task with a guard page under each stack.
