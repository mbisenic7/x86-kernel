# WheelLab

What should a robot do when its wheel jams, the encoder reports an impossible speed or the host stops sending commands? WheelLab runs a 100 Hz wheel-speed controller against a simulated motor. The same C code runs in a native trace generator and in a freestanding 32-bit x86 guest driven by a timer interrupt in QEMU.

![Wheel speed, setpoint and simulated drive duty across three faults](trace.svg)

**Try the replay.** Download [replay.html](replay.html) using GitHub’s **Download raw file** button and open it locally. Press Play or jump to a fault. The page embeds the 900 samples from one deterministic run. It requires no dependencies or network access.

## Reproduce the results

Run these commands inside the WheelLab folder. The native demo needs a C11 compiler, Make and Python 3.9 or later. On macOS use `make CC=clang test demo`. For the guest use Linux with GCC, binutils, 32-bit build support and QEMU, for example Ubuntu with `build-essential gcc-multilib qemu-system-x86 python3`.

```sh
make test demo           # native tests, CSV, HTML and SVG
make sanitize            # address and undefined-behavior sanitizers
make smoke               # boot the guest and inject commands over COM1
make check               # test + demo + smoke
make run                 # drive the guest from the terminal
```

Generated files live in `build/`. Compare the replay with `cmp replay.html build/replay.html`. The guest loads with QEMU's Multiboot support, independent of the teaching kernel and BIOS loader in the parent directory. The guest never drives physical hardware.

## Experiment

| Simulated time | Input | Observed behavior |
| --- | --- | --- |
| 1.00 s | Add a 60 rpm load | Feedback increases duty and brings speed back toward 120 rpm. |
| 3.00 s | Lock the wheel while commands continue | At 3.20 s, 20 consecutive driven samples with little motion latch a stall. |
| 3.60 s | Free the wheel | Drive remains zero until an explicit reset at rest and a fresh command. |
| 5.50 s | Last reverse command | At 5.80 s the watchdog cuts drive. The wheel continues coasting. |
| 8.01 s | Inject 700 extra counts | The 941 rpm reading exceeds the plausibility limit. Drive goes to zero on that sample. |

[Controller](src/wheel.c) · [Motor model](src/bench.h) · [Scenario](src/sim.c) · [Guest](baremetal/guest.c) · [Serial integration test](tests/serial.py)

### How the control loop works

* A signed duty of ±1000 corresponds to ±300 rpm at no load. Each tick closes one eighth of the gap to the loaded equilibrium speed. The model retains fractional encoder counts, then exposes a 16-bit counter to the controller.
* At 6,000 counts per revolution and 10 ms per sample, the signed counter change equals rpm. Modular subtraction handles both directions across zero. Absolute speeds over 330 rpm trip a sensor fault.
* The output combines nominal feed-forward, proportional feedback and an integral term. Saturation blocks further integration in the saturated direction. A new setpoint clears the integral.
* A jam requires at least 300 per mille drive and at most 1 rpm for 20 samples. A missing command trips after 30 ticks. The first fault stays latched. Reset is accepted only at 1 rpm or below and returns to idle.
* The guest remaps the PIC and programs the PIT. The interrupt handler increments a tick counter. Foreground code polls COM1, executes the controller and emits telemetry every tenth tick or when the mode changes. Missed ticks latch an overrun instead of silently catching up.

### Drive it over serial

In `make run`, keys are individual bytes. Hold **f** or tap it more frequently than every 300 ms. Release it and watch the timeout. Wait for the wheel to coast to rest, press **r** and send **b**. Use Ctrl+C to quit. The automatic test handles timing for you.

| Key | Action |
| --- | --- |
| f / b / h | Request +120 / −120 / +240 rpm and refresh watchdog |
| 0 / ! / r | Coast to idle / latch stop / acknowledge at rest |
| j / u | Jam / release the virtual wheel |
| l / n | Add / remove the load |
| g | Corrupt the next encoder sample |

Telemetry columns are guest tick, target rpm, encoder rpm, signed duty in thousandths and mode. The serial test logs to `build/serial.csv`. Host timing can shift absolute guest ticks. The native replay uses fixed input times.

### Test scope and limitations

The suite covers encoder and clock rollover, direction changes, anti-windup, fault recovery, a seeded 100,000-step invariant test and a QEMU serial session. The wheel model omits electrical dynamics, traction, backlash and actuator limits beyond saturation. The software watchdog depends on a running CPU and timer. It cannot protect against a processor hang. No MCU, physical motor, independent cutoff or lab instrument was tested. This is a software-in-the-loop exercise, not a motor driver.

Developed with AI assistance using Codex. The plots are generated from the C simulator.
