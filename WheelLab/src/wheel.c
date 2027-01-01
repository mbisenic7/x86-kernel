#include "wheel.h"

static int clip(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static int magnitude(int v) { return v < 0 ? -v : v; }
const char *state_name(enum state s) {
  static const char *const labels[] = {"idle",   "run",   "timeout", "stall",
                                       "sensor", "estop", "overrun"};
  return labels[s];
}
void wheel_init(Wheel *w, uint16_t position) {
  *w = (Wheel){.previous = position};
}
void trip(Wheel *w, enum state reason) {
  // Preserve first fault until acknowledged, including during coasting.
  if (w->state > RUN)
    return;
  w->state = reason;
  w->target = w->duty = w->sum = w->still = 0;
}

int command(Wheel *w, uint32_t now, char key) {
  if (key == '!') {
    trip(w, ESTOP);
    return 1;
  }
  if (key == 'r' && w->state > RUN && magnitude(w->speed) <= 1) {
    w->state = IDLE;
    return 1;
  }
  if (w->state > RUN)
    return 0;
  if (key == '0') {
    trip(w, IDLE);
    return 1;
  }
  int goal;
  switch (key) {
  case 'f':
    goal = 120;
    break;
  case 'b':
    goal = -120;
    break;
  case 'h':
    goal = MAX_RPM;
    break;
  default:
    return 0; // Noise does not renew the watchdog.
  }
  if (goal != w->target)
    w->sum = 0;
  w->target = goal;
  w->last_command = now;
  w->state = RUN;
  return 1;
}

void sample(Wheel *w, uint32_t now, uint16_t position) {
  // Compute shortest signed delta without implementation-defined int16 casts.
  int d = (uint16_t)(position - w->previous);
  if (d >= 32768)
    d -= 65536;
  w->previous = position;
  w->speed = d;
  if (magnitude(d) > 330) {
    trip(w, SENSOR);
    return;
  }
  if (w->state != RUN)
    return;
  if (now - w->last_command >= WATCHDOG) {
    trip(w, TIMEOUT);
    return;
  }
  // Use the preceding duty, the one that actually produced this encoder sample.
  if (magnitude(w->duty) >= 300 && magnitude(d) <= 1) {
    if (++w->still >= STALL_TICKS) {
      trip(w, STALL);
      return;
    }
  } else
    w->still = 0;

  // Feed-forward for a nominal 300 rpm wheel plus PI feedback. Keep the
  // integral in eighths of a duty unit to retain small errors.
  int err = w->target - d;
  int base = w->target * 10 / 3 + 2 * err;
  int candidate = clip(w->sum + err, -4000, 4000);
  int out = base + candidate / 8;
  if ((out <= MAX_DUTY || err < 0) && (out >= -MAX_DUTY || err > 0))
    w->sum = candidate;
  w->duty = clip(base + w->sum / 8, -MAX_DUTY, MAX_DUTY);
}
