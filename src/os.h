#pragma once
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
static inline void out(u16 port, u8 val) {
  asm volatile("outb %0,%1" ::"a"(val), "Nd"(port));
}
static inline u8 in(u16 port) {
  u8 v;
  asm volatile("inb %1,%0" : "=a"(v) : "Nd"(port));
  return v;
}
static inline void wait_irq(void) { asm volatile("hlt"); }
void put(char c);
void print(const char *s);
void number(u32 n);
void console_init(void);
int serial_read(void);
void clear(void);
void memory_init(void);
void memory_stats(void);
void memory_test(void);
void benchmark(void);
