# SPDX-License-Identifier: GPL-3.0-only
# a list as in the head unit's own menus with the battery beside it, which leaves the page beside the split screen
from pathlib import Path

from classic_page import LEFT, RIGHT, ClassicPage
from cutaway import COOL, HOT, SLICES, STEPS, Cutaway

ART = Path(__file__).resolve().parents[1] / "art"
PICTURE, SPOT = 440, (556, 34)  # the width and the place of the battery
ROWS = 5
NAMES, VALUES, UNITS = 120, 424, 436
NAME, VALUE, UNIT, FIRE = 43, 48, 53, 58  # the first word of each kind, the last a low charge in orange


def line(row):
    return 34 + 62 * row


class Panel(ClassicPage):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    # the list keeps its place beside the split screen
    def cell(self, model, x, y, align, width, colour="white"):
        self.word(model, (x, y), (x, y), align, width, colour)

    def generate(self, target):
        cutaway = Cutaway(ART / "battery.png", ART / "glow.png", PICTURE)
        self.add(55000, [cutaway.picture])
        self.add(55001, cutaway.states(COOL))
        self.add(55037, cutaway.states(HOT))
        self.place(31, 55000, *SPOT)
        for i in range(SLICES):
            left, top, _, _ = cutaway.box(i)
            self.place(32 + i, 55001 + (STEPS + 2) * i, SPOT[0] + left, SPOT[1] + top)
        for row in range(ROWS):
            y = line(row)
            self.rule(38 + row, *((NAMES, y + 27),) * 2)
            self.cell(NAME + row, NAMES, y, LEFT, 250)
            self.cell(VALUE + row, VALUES, y, RIGHT, 120)
            self.cell(UNIT + row, UNITS, y, LEFT, 60, "grey")
        self.cell(FIRE, VALUES, line(0), RIGHT, 120, "orange")
        return self.save(target)
