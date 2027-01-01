"""Drive the bare-metal image through COM1. All checks use guest ticks."""
import os
from pathlib import Path
from selectors import DefaultSelector, EVENT_READ
from subprocess import Popen, PIPE
from time import monotonic

vm = [os.getenv("QEMU", "qemu-system-i386"), "-kernel", "build/wheel.elf",
      "-display", "none", "-monitor", "none", "-serial", "stdio",
      "-nic", "none", "-no-reboot"]
p = Popen(vm, stdin=PIPE, stdout=PIPE, bufsize=0)
sel = DefaultSelector()
sel.register(p.stdout, EVENT_READ)
log = Path("build/serial.csv").open("wb")


def wait(mode, stopped=False, feed=b""):
    deadline = monotonic() + 6
    while sel.select(max(0, deadline - monotonic())):
        line = p.stdout.readline()
        if not line:
            raise RuntimeError("VM exited")
        log.write(line)
        if line.startswith(b"tick,"):
            continue
        tick, target, rpm, duty, state = line.decode().strip().split(",")
        if state != "run":
            assert int(duty) == 0, line
        assert state != "overrun", line
        if state == mode and (not stopped or abs(int(rpm)) <= 1):
            print(line.decode().strip())
            return int(tick)
        if feed:
            p.stdin.write(feed)
        if monotonic() >= deadline:
            break
    raise TimeoutError(mode)


try:
    wait("idle")
    p.stdin.write(b"f")
    start = wait("run")
    p.stdin.write(b"?")
    assert wait("timeout") - start == 29  # first report is one tick after receipt
    wait("timeout", stopped=True)
    p.stdin.write(b"rbj")
    wait("run")
    wait("stall", feed=b"b")
    p.stdin.write(b"uf")  # clearing the jam alone cannot restart the motor
    wait("stall")
    p.stdin.write(b"rh")
    wait("run")
    p.stdin.write(b"g")
    wait("sensor")
    wait("sensor", stopped=True)
    p.stdin.write(b"rf")
    wait("run")
    p.stdin.write(b"!")
    wait("estop")
    print("PASS QEMU / COM1")
finally:
    sel.close()
    log.close()
    p.terminate()
    p.wait(timeout=5)
