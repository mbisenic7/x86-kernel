#include "os.h"
struct Gate {
  u16 low, cs;
  u8 zero, flags;
  u16 high;
} __attribute__((packed));
static struct Gate idt[256];
extern void *vectors[];
typedef struct {
  u32 regs[8], vector, error, eip, cs, flags;
} Frame;
static Frame *saved[3];
static u32 stacks[2][2048] __attribute__((aligned(16)));
static volatile u32 ticks, counts[3], current;
static volatile char keys[64];
static volatile unsigned write_at, read_at;
static const char ascii[128] =
    "\0\0331234567890-=\b\tqwertyuiop[]\n\0asdfghjkl;'\x60\0\\zxcvbnm,./\0*\0 ";
static void counter(void) {
  for (;;) {
    counts[current]++;
    wait_irq();
  }
}
static void init_tasks(void) {
  for (int i = 1; i < 3; i++) {
    Frame *f = (Frame *)&stacks[i - 1][2047] - 1;
    f->eip = (u32)counter;
    f->cs = 8;
    f->flags = 0x202;
    saved[i] = f;
  }
}
Frame *interrupt(Frame *f) {
  if (f->vector == 32) {
    ticks++;
    saved[current] = f;
    current = (current + 1) % 3;
    out(0x20, 0x20);
    return saved[current];
  }
  if (f->vector == 33) {
    u8 code = in(0x60);
    unsigned next = (write_at + 1) % 64;
    if (code < 128 && ascii[code] && next != read_at) {
      keys[write_at] = ascii[code];
      write_at = next;
    }
    out(0x20, 0x20);
    return f;
  }
  print("\nCPU exception ");
  number(f->vector);
  print(" at EIP ");
  number(f->eip);
  print(" error ");
  number(f->error);
  put('\n');
  for (;;)
    wait_irq();
}
static void idt_init(void) {
  for (unsigned i = 0; i < 34; i++) {
    u32 addr = (u32)vectors[i];
    idt[i] = (struct Gate){addr, 8, 0, 0x8e, addr >> 16};
  }
  struct {
    u16 size;
    u32 addr;
  } __attribute__((packed)) reg = {sizeof(idt) - 1, (u32)idt};
  asm volatile("lidt %0" ::"m"(reg));
  out(0x20, 0x11);
  out(0xa0, 0x11);
  out(0x21, 32);
  out(0xa1, 40);
  out(0x21, 4);
  out(0xa1, 2);
  out(0x21, 1);
  out(0xa1, 1);
  out(0x21, 0xfc);
  out(0xa1, 0xff);
  unsigned divisor = 1193182 / 100;
  out(0x43, 0x36);
  out(0x40, divisor);
  out(0x40, divisor >> 8);
}
static int equal(const char *a, const char *b) {
  while (*a && *a == *b) {
    a++;
    b++;
  }
  return *a == *b;
}
static void execute(char *line) {
  if (equal(line, "help"))
    print("help  ps  ticks  mem  test  bench  clear  halt\n");
  else if (equal(line, "mem"))
    memory_stats();
  else if (equal(line, "test"))
    memory_test();
  else if (equal(line, "bench"))
    benchmark();
  else if (equal(line, "ticks")) {
    number(ticks);
    print(" ticks @ 100 Hz\n");
  } else if (equal(line, "ps")) {
    print("0 shell\n1 counter A: ");
    number(counts[1]);
    print("\n2 counter B: ");
    number(counts[2]);
    put('\n');
  } else if (equal(line, "clear"))
    clear();
  else if (equal(line, "halt")) {
    print("halted\n");
    asm volatile("cli");
    for (;;)
      wait_irq();
  } else if (*line)
    print("unknown command, try help\n");
}
void kernel(void) {
  console_init();
  print("\nMilosOS  /  i386\n");
  idt_init();
  memory_init();
  init_tasks();
  print("paging on  |  PIT 100 Hz  |  3 tasks\nType help for commands.\nmos> ");
  asm volatile("sti");
  unsigned n = 0;
  char line[80];
  for (;;) {
    int c = serial_read();
    if (c < 0 && write_at != read_at) {
      c = keys[read_at];
      read_at = (read_at + 1) % 64;
    }
    if (c < 0) {
      wait_irq();
      continue;
    }
    if (c == '\r' || c == '\n') {
      put('\n');
      line[n] = 0;
      execute(line);
      n = 0;
      print("mos> ");
    } else if (c == 8 || c == 127) {
      if (n) {
        n--;
        print("\b \b");
      }
    } else if (c >= 32 && c < 127 && n < sizeof(line) - 1) {
      line[n++] = c;
      put(c);
    }
  }
}
