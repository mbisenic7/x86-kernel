#ifndef BENCH_H
#define BENCH_H
#include "wheel.h"

// Virtual bench. Only this adapter sees ground truth, the controller sees
// counts.
typedef struct {
  Wheel wheel;
  int velocity100, fraction, jam, load, glitch;
  uint16_t encoder;
  uint32_t tick;
} Bench;

static inline void inject(Bench *b, char key) {
  switch (key) {
  case 'j':
    b->jam = 1;
    break;
  case 'u':
    b->jam = 0;
    break;
  case 'l':
    b->load = 60;
    break;
  case 'n':
    b->load = 0;
    break;
  case 'g':
    b->glitch = 1;
    break;
  default:
    command(&b->wheel, b->tick, key);
  }
}

static inline void step(Bench *b) {
  int free = b->wheel.duty * 30; // 300 rpm at 100% duty
  int loss = b->load * 100;
  int equilibrium = free > loss ? free - loss : free < -loss ? free + loss : 0;
  b->velocity100 = b->jam ? 0 : (7 * b->velocity100 + equilibrium) / 8;
  b->fraction += b->velocity100;
  b->encoder =
      (uint16_t)(b->encoder + b->fraction / 100 + (b->glitch ? 700 : 0));
  b->fraction %= 100;
  b->glitch = 0;
  sample(&b->wheel, ++b->tick, b->encoder);
}
#endif
