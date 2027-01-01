#include "bench.h"

volatile uint32_t clock_ticks;
static Bench b;
extern void timer_irq(void);
static struct Gate {
  uint16_t low, selector;
  uint8_t zero, type;
  uint16_t high;
} __attribute__((packed)) idt[256];

static inline void out(uint16_t port, uint8_t v) {
  __asm__ volatile("outb %0,%1" ::"a"(v), "Nd"(port));
}
static inline uint8_t in(uint16_t port) {
  uint8_t v;
  __asm__ volatile("inb %1,%0" : "=a"(v) : "Nd"(port));
  return v;
}
static void timer_init(void) {
  uint16_t cs;
  __asm__ volatile("mov %%cs,%0" : "=r"(cs));
  uintptr_t p = (uintptr_t)timer_irq;
  idt[32] = (struct Gate){(uint16_t)p, cs, 0, 0x8e, (uint16_t)(p >> 16)};
  struct {
    uint16_t limit;
    uintptr_t base;
  } __attribute__((packed)) table = {sizeof(idt) - 1, (uintptr_t)idt};
  __asm__ volatile("lidt %0" ::"m"(table) : "memory");
  // Remap both PICs and unmask IRQ0 only.
  out(0x20, 0x11);
  out(0xa0, 0x11);
  out(0x21, 32);
  out(0xa1, 40);
  out(0x21, 4);
  out(0xa1, 2);
  out(0x21, 1);
  out(0xa1, 1);
  out(0x21, 0xfe);
  out(0xa1, 0xff);
  out(0x43, 0x34);
  out(0x40, 11932 & 255);
  out(0x40, 11932 >> 8);
}

enum { COM = 0x3f8 };
static void uart_init(void) {
  out(COM + 1, 0);
  out(COM + 3, 0x80);
  out(COM, 1);
  out(COM + 1, 0); // 115200 baud, 8N1
  out(COM + 3, 3);
  out(COM + 2, 7);
  out(COM + 4, 3);
}
static void put(char c) {
  while (!(in(COM + 5) & 32)) {
  }
  out(COM, (uint8_t)c);
}
static void print(const char *s) {
  while (*s)
    put(*s++);
}
static void number(unsigned x) {
  if (x >= 10)
    number(x / 10);
  put('0' + x % 10);
}
static void field(int v) {
  put(',');
  if (v < 0) {
    put('-');
    v = -v;
  }
  number((unsigned)v);
}
static void report(void) {
  number(b.tick);
  field(b.wheel.target);
  field(b.wheel.speed);
  field(b.wheel.duty);
  put(',');
  print(state_name(b.wheel.state));
  put('\n');
}

void run(void) {
  uart_init();
  print("tick,target_rpm,encoder_rpm,duty_permille,mode\n");
  timer_init();
  for (;;) {
    // CLI + STI/HLT avoids losing a wakeup between checking and sleeping.
    __asm__ volatile("cli" ::: "memory");
    uint32_t now = clock_ticks;
    if (now == b.tick) {
      __asm__ volatile("sti; hlt" ::: "memory");
      continue;
    }
    __asm__ volatile("sti" ::: "memory");
    enum state before = b.wheel.state;
    if (now - b.tick > 1) {
      trip(&b.wheel, OVERRUN);
      b.tick = now - 1;
      // Drain queued commands after a missed deadline, including stale resets.
      for (unsigned i = 0; i < 16 && (in(COM + 5) & 1); ++i)
        (void)in(COM);
    } else {
      for (unsigned i = 0; i < 16 && (in(COM + 5) & 1); ++i) {
        char key = (char)in(COM);
        inject(&b, key);
        if (key == '!')
          break;
      }
    }
    step(&b);
    if (b.tick % 10 == 0 || before != b.wheel.state)
      report();
  }
}
