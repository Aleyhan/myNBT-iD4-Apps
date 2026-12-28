# SPDX-License-Identifier: GPL-3.0-only
# the long bar under the pressure, and below it the lowest and the highest value
from art import BAND, EDGE, EXTREMES, NOW, SPOT, backdrops, marks
from drawn_panel import DrawnPanel
from numbers_row import Glyphs

LARGE, SMALL = Glyphs(104), Glyphs(66)
BANDS = 55200


class Panel(DrawnPanel):
    def generate(self, target):
        self.frame(backdrops(), (330, 27, 21), (116, 0))
        self.level(BANDS, BAND, marks(), SPOT, (SPOT[0] - EDGE[0], SPOT[1] - EDGE[1]))
        places = [(right, right, baseline) for right, baseline in (NOW, *EXTREMES)]
        self.pressures(LARGE, SMALL, places)
        return self.save(target)
