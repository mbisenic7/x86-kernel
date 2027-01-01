"""Render the native C trace as a GitHub preview and offline scrubber."""
import csv
import json
from pathlib import Path

out = Path("build")
with (out / "trace.csv").open() as log:
    rows = [[int(ms), int(goal), int(rpm), int(duty), mode, int(load), int(jam)]
            for ms, goal, rpm, duty, mode, load, jam in list(csv.reader(log))[1:]]
assert len(rows) == 900

# An unclamped sample stays in the readout even when the speed plot clips it.
def x(ms):
    return 76 + ms / 9


def y(rpm):
    return 210 - min(300, max(-300, rpm)) * .45


def line(col, transform, color, dash=""):
    pts = " ".join(f"{x(r[0]):.1f},{transform(r[col]):.1f}" for r in rows)
    return (f'<polyline points="{pts}" fill="none" stroke="{color}" '
            f'stroke-width="2.6" stroke-linejoin="round" {dash}/>')


svg = ['''<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1120 540"
 role="img" aria-label="Nine-second speed and duty trace showing load, jam, timeout and encoder error">
<rect width="1120" height="540" rx="14" fill="#101c29"/>
<g font-family="monospace" font-size="16" fill="#b4c6da">
<text x="28" y="35" fill="#fff">WHEEL SPEED / RPM</text>
<text x="830" y="35" fill="#60e1d2">━ Measured</text>
<text x="962" y="35" fill="#ffdd96">┄ Target</text>
<text x="28" y="385" fill="#adadff">DRIVE / %</text>''']
for sec in range(10):
    xx = x(sec * 1000)
    svg.append(f'<path d="M{xx} 75V490" stroke="#24394c"/>'
               f'<text x="{xx}" y="518" text-anchor="middle">{sec}s</text>')
for val, yy in [(i, y(i)) for i in [-240, -120, 0, 120, 240]] + [(100, 395), (0, 443), (-100, 491)]:
    svg.append(f'<path d="M76 {yy}H1076" stroke="{"#52647a" if val==0 else "#24394c"}"/>'
               f'<text x="62" y="{yy+5}" text-anchor="end">{val}</text>')
for i, row in enumerate(rows):
    if row[4] in ("stall", "timeout", "sensor") and rows[i-1][4] != row[4]:
        end = next((r[0] for r in rows[i:] if r[4] != row[4]), 9000)
        xx = x(row[0])
        svg.append(f'<rect x="{xx}" y="75" width="{x(end)-xx}" height="416" fill="#fa826c" opacity=".11"/>'
                   f'<path d="M{xx} 75V491" stroke="#fa826c" stroke-dasharray="3 4"/>'
                   f'<text x="{xx}" y="64" fill="#ffa58d">{row[4].upper()}</text>')
svg.extend([line(2, y, "#60e1d2"), line(1, y, "#ffdd96", 'stroke-dasharray="7 6"'),
            line(3, lambda d: 443 - d * .048, "#adadff"),
            '<text x="1076" y="381" text-anchor="end">Encoder clipped at ±300 rpm</text>',
            '</g></svg>'])
chart = "\n".join(svg)
(out / "trace.svg").write_text(chart, encoding="utf8")
template = Path("tools/replay.html").read_text(encoding="utf8")
page = template.replace("@CHART@", chart).replace("@ROWS@", json.dumps(rows, separators=(",", ":")))
(out / "replay.html").write_text(page, encoding="utf8")
print("Open build/replay.html locally to replay the 900 samples.")
