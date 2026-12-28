#include "os.h"
static volatile u16 *const video = (u16 *)0xb8000;
static unsigned pos;
static void tx(char c) {
  while (!(in(0x3fd) & 32)) {
  }
  out(0x3f8, c);
}
void clear(void) {
  for (unsigned i = 0; i < 2000; i++)
    video[i] = 0x0720;
  pos = 0;
}
void console_init(void) {
  out(0x3f9, 0);
  out(0x3fb, 0x80);
  out(0x3f8, 1);
  out(0x3f9, 0);
  out(0x3fb, 3);
  out(0x3fa, 0xc7);
  out(0x3fc, 0x0b);
  clear();
}
int serial_read(void) { return (in(0x3fd) & 1) ? in(0x3f8) : -1; }
void put(char c) {
  if (c == '\n') {
    tx('\r');
    pos += 80 - pos % 80;
  } else if (c == '\b') {
    if (pos)
      video[--pos] = 0x0720;
  } else
    video[pos++] = 0x0f00 | (u8)c;
  tx(c);
  if (pos >= 2000) {
    for (unsigned i = 0; i < 1920; i++)
      video[i] = video[i + 80];
    for (unsigned i = 1920; i < 2000; i++)
      video[i] = 0x0720;
    pos -= 80;
  }
  out(0x3d4, 14);
  out(0x3d5, pos >> 8);
  out(0x3d4, 15);
  out(0x3d5, pos);
}
void print(const char *s) {
  while (*s)
    put(*s++);
}
void number(u32 n) {
  if (n >= 10)
    number(n / 10);
  put('0' + n % 10);
}
