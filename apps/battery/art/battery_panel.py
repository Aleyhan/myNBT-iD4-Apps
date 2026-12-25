# SPDX-License-Identifier: GPL-3.0-only
# for the panels' tests: the parts of the page that its drawn styles share
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from installed import Installed, empty_row, row, sectors

AMPS, VOLTS = "0.0000", "0.00"
NOTHING, WAITING, CHARGING, SUPPLYING = 0, 2, 3, 4
NO_DRAIN, MINUTES, HOURS, NONE = range(4)


def frame(state=0):
    return {200: 55000, 201: 55002, 202: 55003 + state}


def column(model, volts, alternator, drain, unit, lit=0, mark=0):
    return row(model, 55032, volts, VOLTS) | sectors(model + 4, 55070, 6, lit) | {model + 10: 55120 + mark} | \
        row(model + 11, 55032, alternator, "000") | row(model + 14, 55032, drain, "000") | {model + 17: 55160 + unit}


def empty_column(model):
    return empty_row(model, 55032, VOLTS) | sectors(model + 4, 55070, 6) | {model + 10: 55120} | \
        empty_row(model + 11, 55032, "000") | empty_row(model + 14, 55032, "000") | {model + 17: 55160}


class BatteryPanel(Installed):
    def __init__(self, *checked):
        super().__init__(ROOT / "build/battery", "Battery", *checked)

    def check_frame(self):
        assert self.images[55000].size == self.images[55001].size
        assert self.images[55000].tobytes() != self.images[55001].tobytes()
        words = [self.images[55003 + i] for i in range(6)]
        assert len({image.size for image in words}) == 1 and not words[0].getbbox()
        assert len({image.tobytes() for image in words}) == 6
