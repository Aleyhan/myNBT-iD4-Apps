# SPDX-License-Identifier: GPL-3.0-only
# eight places for a bar around a line of zero, beside the split screen closer together and without the numbers
from pathlib import Path

from PIL import Image, ImageDraw

from classic_page import LEFT, MIDDLE, RIGHT, ClassicPage

PLACES, STEPS, STEP = 8, 20, 5
WIDTH, HALF = 44, STEPS * STEP  # of a bar, and its height above and below zero
ZERO = 186  # the line of zero
# the middle of the first place and the way to the next, in full and beside the split screen
FULL, SPLIT = (176, 108), (120, 50)
VALUE, NUMBER, FOOT = 62, 308, 354  # the middle lines of the words
TITLE, LOWER = 20, 12  # beside the split screen a line of words more stands above the bars


def middle(place, i):
    return place[0] + place[1] * i


# lines at both ends of the scale and at zero, the last one brighter
def grid(place):
    image = Image.new("RGBA", (place[1] * PLACES, 2 * HALF + 3))
    draw = ImageDraw.Draw(image)
    for y, shine in ((1, 48), (HALF + 1, 130), (2 * HALF + 1, 48)):
        draw.line((0, y, image.width, y), (255, 255, 255, shine))
    return image


# a bar that is lit in its middle like iDrive's sliders; level 0 is a thin line
def bar(level):
    image = Image.new("RGBA", (WIDTH, 2 * HALF + 3))
    if level is None:
        return image
    ends = sorted((HALF + 1, HALF + 1 - level * STEP))
    draw = ImageDraw.Draw(image)
    for x in range(WIDTH):
        shade = 214 - round(90 * abs(2 * x - WIDTH + 1) / WIDTH)
        draw.line((x, ends[0] - (not level), x, ends[1]), (shade, shade, shade, 255))
    return image


class Panel(ClassicPage):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def bars(self):
        self.add(55000, [grid(FULL), grid(SPLIT)])
        self.add(55002, [bar(None), *(bar(level) for level in range(-STEPS, STEPS + 1))])
        for i, place in enumerate((FULL, SPLIT)):
            self.split = bool(i)  # each layout has its own lines
            self.place(31 + i, 55000 + i, place[0] - place[1] // 2, ZERO - HALF - 1 + LOWER * i)
        for i in range(PLACES):
            for self.split, place in enumerate((FULL, SPLIT)):
                self.place(33 + i, 55002, middle(place, i) - WIDTH // 2, ZERO - HALF - 1 + LOWER * self.split)
        self.split = False

    def generate(self, target):
        self.bars()
        self.word(41, (24, TITLE), (16, TITLE), LEFT, 330)
        self.word(42, (980, TITLE), (500, TITLE), RIGHT, 180, "grey")
        self.word(43, (24, FOOT), (16, FOOT + LOWER), LEFT, 460)
        for i, y in enumerate((ZERO - HALF, ZERO, ZERO + HALF)):
            self.word(44 + i, (112, y), (92, y + LOWER), RIGHT, 92, "grey")
        for i in range(PLACES):
            self.word(47 + i, (middle(FULL, i), VALUE), None, MIDDLE, 108)
            self.word(55 + i, (middle(FULL, i), NUMBER), (middle(SPLIT, i), NUMBER + LOWER), MIDDLE, 50, "grey")
        self.word(63, (690, FOOT), None, RIGHT, 100)
        self.unit(64, (700, FOOT), None, 110)
        self.word(65, (910, FOOT), None, RIGHT, 90)
        self.unit(66, (920, FOOT), None, 60)
        self.word(67, None, (16, VALUE), LEFT, 260)
        self.word(68, None, (500, VALUE), RIGHT, 130)
        return self.save(target)
