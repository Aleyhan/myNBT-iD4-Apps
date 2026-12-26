# SPDX-License-Identifier: GPL-3.0-only
# one gauge and four rows; beside the split screen the gauge over three columns
from pathlib import Path

from classic_page import LEFT, MIDDLE, RIGHT, ClassicPage

GAUGE = (180, 185), (262, 152)
ROWS, NAME, VALUE, UNIT = (78, 142, 206, 270), 400, 850, 860
# beside the split screen: where the values of the columns end and their names start, and the lines of both
COLUMNS, VALUES, NAMES = ((92, 16), (262, 190), (430, 340)), 322, 358


class Panel(ClassicPage):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def generate(self, target):
        self.add_gauge(55000, 1)
        self.gauge(31, 32, GAUGE)
        for i, y in enumerate(ROWS[:3]):
            self.rule(40 + i, (NAME, y + 28), (16, 286) if not i else None)
        self.readings(43, 48, 49, GAUGE)
        for i, y in enumerate(ROWS):
            value, name = COLUMNS[i] if i < 3 else (None, None)
            self.word(50 + i, (NAME, y), name and (name, NAMES), LEFT, 330)
            self.word(54 + i, (VALUE, y), value and (value, VALUES), RIGHT, 88)
            self.unit(58 + i, (UNIT, y), value and (value + 10, VALUES), 74)
        self.word(62, (GAUGE[0][0], 340), None, MIDDLE, 320)
        return self.save(target)
