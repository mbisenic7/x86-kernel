#ifndef WHEEL_H
#define WHEEL_H
#include <stdint.h>

// One sample every 10 ms. 6000 counts/rev means one count/sample = 1 rpm.
enum { MAX_RPM = 240, MAX_DUTY = 1000, WATCHDOG = 30, STALL_TICKS = 20 };
enum state { IDLE, RUN, TIMEOUT, STALL, SENSOR, ESTOP, OVERRUN };
typedef struct {
  uint32_t last_command;
  uint16_t previous;
  int speed, target, duty, sum, still;
  enum state state;
} Wheel;

// Call wheel_init once with the encoder's actual initial position.
void wheel_init(Wheel *w, uint16_t position);
void trip(Wheel *w, enum state reason);
int command(Wheel *w, uint32_t now, char key);
void sample(Wheel *w, uint32_t now, uint16_t position);
const char *state_name(enum state s);
#endif
