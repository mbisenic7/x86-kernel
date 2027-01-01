"""Black-box checks of the fixed nine-second experiment."""
import csv
from itertools import groupby
from pathlib import Path

with Path("build/trace.csv").open() as source:
    data = list(csv.DictReader(source))
assert [int(row["ms"]) for row in data] == list(range(10, 9001, 10))
modes = [(int(next(rows)["ms"]), mode)
         for mode, rows in groupby(data, key=lambda r: r["mode"])]
assert modes == [(10, "run"), (3200, "stall"), (3910, "idle"), (4010, "run"),
                 (5800, "timeout"), (6610, "idle"), (6710, "run"), (8010, "sensor")], modes
assert all(int(r["duty_permille"]) == 0 for r in data if r["mode"] != "run")
assert abs(int(data[238]["encoder_rpm"]) - 120) <= 3
print("PASS 900 samples:", modes)
