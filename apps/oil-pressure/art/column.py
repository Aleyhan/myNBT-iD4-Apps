# SPDX-License-Identifier: GPL-3.0-only
# the right side of the M styles: the oil temperature and the engine speed, each with its bar; ../oil/drawn.hpp selects
from PIL import Image

from band import Band
from numbers_row import Glyphs, row
from slanted import caption, cool, flat, hairline, write

LEFT, WIDTH = 690, 334  # beside iDrive's split screen it is not there
BAND = Band(250, 16, sectors=6, color=cool)
GLYPHS = Glyphs(46)
NUMBERS, BANDS = 55010, 55030
OIL, SPEED = (756, 86), (740, 252)  # where both captions stand
RIGHT = 962  # of the numbers
OIL_MARKS = 40, 95, 150
SPEED_MARKS = 0, 3500, 7000


def scale(image, marks, left, top):
    image.alpha_composite(BAND.track(), (left - LEFT, top))
    numbers = [(str(mark), i / 2) for i, mark in enumerate(marks)]
    image.alpha_composite(BAND.numbers(numbers, 15), (left - LEFT, top + 24))


def backdrop(fahrenheit):
    image = Image.new("RGBA", (WIDTH, 374))
    hairline(image, 742 - LEFT, 14, 712 - LEFT, 356, 90)
    caption(image, "OIL", OIL[0] - LEFT, OIL[1], 20)
    write(image, "°F" if fahrenheit else "°C", RIGHT + 6 - LEFT, OIL[1], 24)
    scale(image, [round(mark * 1.8 + 32) if fahrenheit else mark for mark in OIL_MARKS], OIL[0], OIL[1] + 22)
    hairline(image, 742 - LEFT, 184, 1000 - LEFT, 184, 60)
    caption(image, "RPM", SPEED[0] - LEFT, SPEED[1], 20)
    scale(image, SPEED_MARKS, SPEED[0], SPEED[1] + 22)
    return flat(image, 96)


# models: three digits and the sectors of their bar, then the same with four digits
def add_column(panel, model):
    panel.add(NUMBERS, GLYPHS.images())
    panel.add(BANDS, BAND.states())
    for (left, baseline), right, kinds in ((OIL, RIGHT, "000"), (SPEED, RIGHT + 14, "0000")):
        model = row(panel, model, NUMBERS, GLYPHS, right, baseline + 2, kinds)
        for i in range(BAND.sectors):
            panel.place(model + i, BANDS + 8 * i, left + BAND.box(i)[0], baseline + 22)
        model += BAND.sectors
    return model
