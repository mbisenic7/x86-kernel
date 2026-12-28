"""Boot the actual image, then drive its serial shell."""

import os, re, select, subprocess, time
from pathlib import Path

image = Path("build/milos.img")
assert image.read_bytes()[510:512] == bytes([85, 170])
start = time.monotonic()
q = subprocess.Popen(
    [
        os.environ.get("QEMU", "qemu-system-i386"),
        "-m",
        "32M",
        "-drive",
        f"file={image},format=raw,if=ide",
        "-nic",
        "none",
        "-display",
        "none",
        "-no-reboot",
        "-serial",
        "stdio",
        "-monitor",
        "none",
    ],
    stdin=subprocess.PIPE,
    stdout=subprocess.PIPE,
)


def read(until=b"mos> "):
    deadline = time.monotonic() + 6
    data = b""
    while until not in data:
        assert select.select([q.stdout], [], [], max(0, deadline - time.monotonic()))[
            0
        ], data
        part = os.read(q.stdout.fileno(), 4096)
        assert part, data
        data += part
    print(data.decode(), end="", flush=True)
    return data


def command(s, check):
    q.stdin.write(s.encode() + b"\r")
    q.stdin.flush()
    data = read()
    assert check in data, data
    return data


try:
    assert b"paging on" in read()
    print(f"ready in {time.monotonic()-start:.3f}s")
    command("help", b"bench")
    command("mem", b"3008 / 3072")
    command("test", b"PASS frames")
    command("bench", b"8192 allocation")
    command("mem", b"262128 bytes")

    def ps():
        return [
            int(i)
            for i in re.findall(rb"counter [AB]: (\d+)", command("ps", b"counter A"))
        ]

    first = ps()
    time.sleep(0.18)
    second = ps()
    assert len(first) == len(second) == 2 and all(a < b for a, b in zip(first, second))
    command("nonsense", b"unknown command")
    command("tx\bicks", b"100 Hz")
    print("PASS serial shell, scheduler and heap")
finally:
    q.terminate()
    q.wait(timeout=5)
