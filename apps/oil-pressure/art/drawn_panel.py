# SPDX-License-Identifier: GPL-3.0-only
# the parts and models that M Gauges and M Bars share; ../oil/drawn.hpp has the same order
from pathlib import Path

from column import LEFT, add_column, backdrop
from numbers_row import BLANK, row
from sport_panel import Panel
from words import slanted

PAGE = Path(__file__).resolve().parents[1] / "page/template.xml"
PANELS, COLUMNS, WORDS, NOW, EXTREMES = 55000, 55002, 55004, 55080, 55100
SECTORS, STATES = 8, 8
BAR = "0.00"
UNITS = (("bar", (0, 2, 4, 6, 8)), ("psi", (0, 30, 60, 90, 120)))


class DrawnPanel(Panel):
    def __init__(self):
        super().__init__(PAGE)

    # beside the split screen the left side keeps its place
    def both(self, model, image, x, y):
        self.place(model, image, x, y)
        self.move([model], 0, 0)

    # four cells for bar and three for psi, of which one row is blank
    def pressure(self, model, base, glyphs, right, psi_right, baseline):
        end = row(self, model, base, glyphs, right, baseline, BAR)
        end = row(self, end, base, glyphs, psi_right, baseline, "000", BLANK)
        self.move(range(model, end), 0, 0)

    # backdrops: one for bar and one for psi; words: the width and both sizes of the state
    def frame(self, backdrops, words, spot):
        self.add(PANELS, backdrops)
        self.add(COLUMNS, map(backdrop, (False, True)))
        self.add(WORDS, slanted(*words))
        self.both(200, PANELS, 0, 0)
        self.place(201, COLUMNS, LEFT, 0)
        self.both(202, WORDS, *spot)
        add_column(self, 233)

    def level(self, base, shape, marks, spot, mark_spot):
        self.add(base, shape.states())
        self.add(base + SECTORS * STATES, marks)
        for i in range(SECTORS):
            x, y = shape.box(i)[:2]
            self.both(204 + i, base + STATES * i, spot[0] + x, spot[1] + y)
        self.both(203, base + SECTORS * STATES, *mark_spot)  # over the lit blades

    def pressures(self, now, extremes, places):
        self.add(NOW, now.images())
        self.add(EXTREMES, extremes.images())
        for i, place in enumerate(places):
            self.pressure(212 + 7 * i, EXTREMES if i else NOW, extremes if i else now, *place)
