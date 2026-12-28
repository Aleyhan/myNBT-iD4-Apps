# SPDX-License-Identifier: GPL-3.0-only
# for the panels' tests: M Gauges and M Bars have the same models, only the images of the level differ
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from installed import Installed, empty_row, row, sectors

BAR, PSI = "0.00", "000"
SHARED = {*range(55000, 55008), *range(55010, 55026), *range(55030, 55078), *range(55080, 55096), *range(55100, 55116)}


def pressure(model, base, text=None, psi=False):
    if text is None:
        return empty_row(model, base, BAR) | empty_row(model + 4, base, PSI, False)
    if psi:
        return empty_row(model, base, BAR, False) | row(model + 4, base, text, PSI)
    return row(model, base, text, BAR) | empty_row(model + 4, base, PSI, False)


class PressurePanel(Installed):
    def __init__(self, folder, levels):
        self.levels = levels
        empty = self.scene([None] * 3) | empty_row(233, 55010, "000") | empty_row(242, 55010)
        super().__init__(ROOT / "build/oil-pressure", "OilPressure", folder, empty, SHARED | {*range(levels, levels + 114)},
                         set(empty) - {201, *range(233, 252)})

    # pressures: now, the lowest and the highest; lit: of the level, the oil and the engine speed
    def scene(self, pressures, imperial=False, word=0, mark=0, lit=(0, 0, 0)):
        shown = {200: 55000 + imperial, 201: 55002 + imperial, 202: 55004 + word, 203: self.levels + 64 + mark}
        shown |= sectors(204, self.levels, 8, lit[0]) | sectors(236, 55030, 6, lit[1]) | sectors(246, 55030, 6, lit[2])
        for i, text in enumerate(pressures):
            shown |= pressure(212 + 7 * i, 55100 if i else 55080, text, imperial)
        return shown

    def verify(self, name):
        self.check_glyphs((55010, 55080, 55100))
        for first, count in ((55000, 2), (55002, 2), (55004, 4), (self.levels + 64, 50)):
            images = [self.images[first + i] for i in range(count)]
            assert len({image.size for image in images}) == 1 and len({image.tobytes() for image in images}) == count
        self.preview(self.scene(["3.6", "1.8", "4.4"], mark=12, lit=(22, 17, 13)) | row(233, 55010, "93", "000") |
                     row(242, 55010, "2500"), name)
        self.preview(self.scene(["104", "36", "110"], True, mark=15, lit=(42, 17, 35)) | row(233, 55010, "199", "000") |
                     row(242, 55010, "6850"), name + "-imperial")
        self.preview(self.scene(["0.0", None, None], word=3) | row(233, 55010, "-5", "000") | row(242, 55010, "0"),
                     name + "-off")
        print(len(self.images), "installed images verified")
