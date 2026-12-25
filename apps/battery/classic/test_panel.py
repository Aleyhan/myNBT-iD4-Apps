# SPDX-License-Identifier: GPL-3.0-only
# check the list with the battery beside it and preview it with iDrive's own words
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from classic_check import check, preview, spot

BUILD = ROOT / "build/battery"
CHARGING = ["Charge", "Voltage", "Charging", "Alternator", "Temperature", "82", "14.4", "6.4", "32", "18",
            "%", "V", "A", "A", "\xb0C", ""]
SUPPLYING = ["Charge", "Voltage", "Supplying", "Alternator", "Temperature", "", "12.1", "118.6", "0", "25",
             "%", "V", "A", "A", "\xb0F", "34"]


# the picture and its slices at a level of 24, blue from 55001 on and orange from 55037 on
def battery_ids(base, lit):
    return [55000] + [base + 6*i + min(max(lit - 4*i, 0), 5) for i in range(6)] + [63533] * 5


def main():
    page = check(BUILD / "page-classic/payload", "Battery", range(55000, 55073), len(CHARGING))
    for item in page[0].find("components"):
        x, _ = spot(item, True)
        assert (x > 690) == (int(item.get("model")) < 38)
    for split, name in ((False, "full"), (True, "split")):
        preview(*page, battery_ids(55001, 20), CHARGING, split).save(BUILD / f"classic-{name}.png")
        preview(*page, battery_ids(55037, 8), SUPPLYING, split).save(BUILD / f"classic-supplying-{name}.png")
    print("Classic battery verified")


if __name__ == "__main__":
    main()
