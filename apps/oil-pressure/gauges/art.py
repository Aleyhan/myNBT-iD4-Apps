# SPDX-License-Identifier: GPL-3.0-only
# the dial of the pressure, a red pointer at its lowest value, and the captions beside it
from PIL import Image, ImageDraw

from dial import START, SWEEP, Dial
from drawn_panel import UNITS
from slanted import FINE, RED, caption, cool, flat, hairline, stripes, write

CENTER = 172, 194
DIAL = Dial(340, color=cool)
TOP = CENTER[0] - DIAL.size // 2, CENTER[1] - DIAL.size // 2
RIGHT = 616  # of the lowest and the highest value
ROWS = 178, 318


# the slash that stands for the pointer
def slash(image, x, baseline, height=20):
    large = Image.new("RGBA", (30 * FINE, height * FINE))
    ImageDraw.Draw(large).polygon([(k * FINE, y * FINE) for k, y in ((9, 0), (14, 0), (5, height), (0, height))], RED)
    image.alpha_composite(large.resize((30, height), Image.Resampling.LANCZOS), (x, baseline - height + 2))


def backdrop(unit, marks):
    image = Image.new("RGBA", (690, 374))
    image.alpha_composite(DIAL.ring(), TOP)
    image.alpha_composite(DIAL.numbers([(str(mark), i / 4) for i, mark in enumerate(marks)]), TOP)
    caption(image, "PRESSURE", CENTER[0], 268, 19, "m")
    write(image, unit, CENTER[0] - 6, 302, 24, anchor="m")
    stripes(image, 402, 10)
    for name, baseline in zip(("LOWEST", "HIGHEST"), ROWS):
        caption(image, name, 390 + 20 * (name == "LOWEST"), baseline - 76, 20)
        write(image, unit, RIGHT + 8, baseline, 28)
    slash(image, 388, ROWS[0] - 76)
    hairline(image, 378, ROWS[0] + 28, 686, ROWS[0] + 28, 60)
    return flat(image, 72)


def backdrops():
    return (backdrop(*unit) for unit in UNITS)


# nothing, then a pointer at each blade and after the last one
def pointers():
    yield Image.new("RGBA", (DIAL.size,) * 2)
    for step in range(DIAL.count + 1):
        angle = START - step * SWEEP / DIAL.count
        image = DIAL.large()
        points = [DIAL.at(DIAL.outer + 6, angle + d) for d in (-3, 3)] + [DIAL.at(DIAL.inner + 6, angle)]
        ImageDraw.Draw(image).polygon(points, RED)
        yield flat(DIAL.reduced(image), 16)
