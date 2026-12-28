"""Drive the emulated keyboard via QEMU's monitor and check the serial mirror."""

from pathlib import Path
import os, subprocess, time

out = Path("build/ps2.log")
out.unlink(missing_ok=True)
q = subprocess.Popen(
    [
        os.environ.get("QEMU", "qemu-system-i386"),
        "-m",
        "32M",
        "-drive",
        "file=build/milos.img,format=raw,if=ide",
        "-display",
        "none",
        "-nic",
        "none",
        "-no-reboot",
        "-serial",
        "file:" + str(out),
        "-monitor",
        "stdio",
    ],
    stdin=subprocess.PIPE,
    stdout=subprocess.DEVNULL,
)


def wait(expected):
    for _ in range(200):
        if out.exists() and expected in out.read_text():
            return
        time.sleep(0.025)
    raise RuntimeError(out.read_text() if out.exists() else "no serial log")


def monitor(cmd):
    q.stdin.write((cmd + "\n").encode())
    q.stdin.flush()


try:
    wait("mos> ")
    for cmd, expected in [
        ("help", "bench"),
        ("mem", "largest:"),
        ("test", "PASS frames"),
        ("ps", "counter B:"),
        ("bench", "guest TSC"),
    ]:
        for key in [*cmd, "ret"]:
            monitor("sendkey " + key + " 20")
            time.sleep(0.075)
        wait(expected)
    time.sleep(0.1)
    monitor("screendump build/screen.ppm")
    time.sleep(0.25)
    print("PASS PS/2 input")
finally:
    q.terminate()
    q.wait(timeout=4)
