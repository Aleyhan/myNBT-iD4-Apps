# SPDX-License-Identifier: GPL-3.0-only
# check the bars of both layouts and preview a diesel, an engine with four cylinders and a V8
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from classic_check import check, preview

BUILD = ROOT / "build/cylinder-balance"
FOOT = ["780", "rpm", "92", "\xb0C"]
NONE, ZERO, STEPS = 55002, 55023, 20


# readings: what each cylinder shows; the bars reach the end of the scale at span
def shown(title, unit, span, readings, digits=2):
    start = (8 - len(readings)) // 2
    bars, values, numbers = [NONE] * 8, [""] * 8, [""] * 8
    for i, value in enumerate(readings):
        bars[start + i] = ZERO + max(-STEPS, min(STEPS, round(value / span * STEPS)))
        values[start + i], numbers[start + i] = f"{value:.{digits}f}", str(i + 1)
    far = max(range(len(readings)), key=lambda i: abs(readings[i]))
    words = [title, unit, "Average at idle", str(span), "0", str(-span), *values, *numbers, *FOOT,
             f"Cylinder {far + 1}", f"{readings[far]:.{digits}f}"]
    return [55000, 55001, *bars], words


ENGINES = {"diesel": shown("Fuel correction", "mg/stroke", 5, (0.42, -0.31, 1.84, -0.66, -0.92, 0.18)),
           "n20": shown("Rough running", "1/s\xb2", 5, (0.21, -0.48, 0.12, 0.33)),
           "n63": shown("Rough running", "\xb5s", 50, (4, -7, 12, 3, -21, 8, 2, -5), 0)}


def main():
    page = check(BUILD / "page/payload", "CylinderBalance", range(55000, 55044), 28)
    pictures = page[2]
    assert not pictures[NONE].getbbox() and pictures[ZERO].getbbox()[3] - pictures[ZERO].getbbox()[1] == 2
    for level in range(1, STEPS + 1):
        up, down = pictures[ZERO + level].getbbox(), pictures[ZERO - level].getbbox()
        assert up == (0, 101 - 5 * level, 44, 102) and down == (0, 101, 44, 102 + 5 * level)
    for engine, (ids, words) in ENGINES.items():
        for split, name in ((False, "full"), (True, "split")):
            preview(*page, ids, words, split).save(BUILD / f"{engine}-{name}.png")
    print("Classic cylinder balance verified")


if __name__ == "__main__":
    main()
