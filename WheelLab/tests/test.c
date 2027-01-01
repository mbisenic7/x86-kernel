#include "bench.h"
#include <assert.h>
#include <stdio.h>

static void advance(Bench *b, int n, char key) {
  for (int i = 0; i < n; i++) {
    if (key && i % 10 == 0)
      inject(b, key);
    step(b);
  }
}
static void rollover(void) {
  Wheel w;
  wheel_init(&w, 65533);
  sample(&w, 1, 2);
  assert(w.speed == 5);
  sample(&w, 2, 65532);
  assert(w.speed == -6);
  uint32_t t = UINT32_MAX - 12;
  assert(command(&w, t, 'f'));
  for (unsigned i = 1; i < WATCHDOG; i++) {
    assert(!command(&w, t + i, '?'));
    sample(&w, t + i, (uint16_t)(w.previous + 80));
    assert(w.state == RUN);
  }
  sample(&w, t + WATCHDOG, (uint16_t)(w.previous + 80));
  assert(w.state == TIMEOUT && w.duty == 0);
  assert(!command(&w, 20, 'r')); // still coasting
}
static void tracking(void) {
  Bench b = {0};
  advance(&b, 200, 'h');
  assert(b.wheel.speed >= 238 && b.wheel.speed <= 242);
  inject(&b, 'l');
  advance(&b, 200, 'f');
  assert(b.wheel.speed >= 117 && b.wheel.speed <= 123);
  inject(&b, 'n');
  advance(&b, 210, 'b');
  assert(b.wheel.speed >= -122 && b.wheel.speed <= -118);
  inject(&b, '0');
  assert(b.wheel.state == IDLE && b.wheel.duty == 0 && b.wheel.sum == 0);
}
static void faults(void) {
  Bench b = {0};
  advance(&b, 150, 'f');
  inject(&b, 'j');
  advance(&b, STALL_TICKS - 1, 'f');
  assert(b.wheel.state == RUN);
  step(&b);
  assert(b.wheel.state == STALL && b.wheel.duty == 0);
  inject(&b, 'u');
  advance(&b, 50, 'f');
  assert(b.wheel.state == STALL);
  inject(&b, 'r');
  assert(b.wheel.state == IDLE && b.wheel.duty == 0);
  advance(&b, 60, 'b');
  inject(&b, 'g');
  step(&b);
  assert(b.wheel.state == SENSOR && !b.wheel.duty);
  advance(&b, 60, 'h');
  assert(b.wheel.state == SENSOR);
  inject(&b, 'r');
  inject(&b, 'h');
  step(&b);
  assert(b.wheel.duty == 1000 && b.wheel.sum == 0); // anti-windup at saturation
  inject(&b, '!');
  assert(b.wheel.state == ESTOP && !b.wheel.duty);
  trip(&b.wheel, OVERRUN);
  assert(b.wheel.state == ESTOP);
  advance(&b, 100, 0);
  inject(&b, 'r');
  trip(&b.wheel, OVERRUN);
  assert(b.wheel.state == OVERRUN && !command(&b.wheel, b.tick, 'f'));
}
static void random_trace(void) {
  uint32_t seed = 2718;
  const char keys[] = "ffbbhhnl0!gju?r";
  Bench b = {0};
  for (unsigned i = 0; i < 100000; i++) {
    seed = 1664525u * seed + 1013904223u;
    enum state old = b.wheel.state;
    char key = keys[(seed >> 8) % (sizeof(keys) - 1)];
    inject(&b, key);
    step(&b);
    Wheel *w = &b.wheel;
    assert(w->duty >= -1000 && w->duty <= 1000);
    if (w->state != RUN)
      assert(!w->duty && !w->target && !w->sum);
    if (old > RUN && key != 'r')
      assert(w->state == old);
  }
}
int main(void) {
  rollover();
  tracking();
  faults();
  random_trace();
  puts("PASS wraparound, tracking, saturation, fault latching, 100000 "
       "randomized steps");
}
