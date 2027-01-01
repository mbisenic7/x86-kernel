#include "bench.h"
#include <stdio.h>

// Identical controller and plant to the QEMU guest, driven in logical time.
int main(void) {
  Bench b = {0};
  puts("ms,target_rpm,encoder_rpm,duty_permille,mode,load_rpm,jammed");
  for (int i = 0; i < 900; i++) {
    if (i == 100)
      inject(&b, 'l');
    if (i == 240)
      inject(&b, 'n');
    if (i == 300)
      inject(&b, 'j');
    if (i == 360)
      inject(&b, 'u');
    if (i == 390 || i == 660)
      inject(&b, 'r');
    if (i == 800)
      inject(&b, 'g');
    if (i % 10 == 0) {
      if (i < 360)
        inject(&b, 'f');
      else if (i >= 400 && i < 560)
        inject(&b, 'b');
      else if (i >= 670)
        inject(&b, 'h');
    }
    step(&b);
    Wheel *w = &b.wheel;
    printf("%u,%d,%d,%d,%s,%d,%d\n", b.tick * 10, w->target, w->speed, w->duty,
           state_name(w->state), b.load, b.jam);
  }
  return 0;
}
