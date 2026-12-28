# SPDX-License-Identifier: GPL-3.0-only
# check the installed dial and compose both layouts with sample readings
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "art"))
from pressure_panel import PressurePanel

if __name__ == "__main__":
    PressurePanel("page", 55120).verify("gauges")
