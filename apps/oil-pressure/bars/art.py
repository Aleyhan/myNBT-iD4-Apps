# SPDX-License-Identifier: GPL-3.0-only
# one long bar of the pressure with a red mark at its lowest value, and the captions around it
from PIL import Image, ImageDraw

from band import Band
from drawn_panel import UNITS
from slanted import RED, caption, cool, flat, hairline, stripes, write

BAND = Band(676, 40, color=cool)
SPOT = 6, 136
EDGE = 6, 8  # around the bar for the mark
NOW = 598, 114  # where the pressure ends and its baseline
EXTREMES = (262, 344), (606, 344)


def backdrop(unit, marks):
    image = Image.new("RGBA", (690, 374))
    stripes(image, 8, 10)
    caption(image, "PRESSURE", 10, 112, 26)
    write(image, unit, NOW[0] + 10, NOW[1], 32)
    image.alpha_composite(BAND.track(), SPOT)
    image.alpha_composite(BAND.numbers([(str(mark), i / 4) for i, mark in enumerate(marks)], 18), (SPOT[0], SPOT[1] + 46))
    hairline(image, 10, 226, 680, 226, 60)
    hairline(image, 356, 244, 340, 358, 60)
    for name, left, (right, baseline) in zip(("LOWEST", "HIGHEST"), (10, 372), EXTREMES):
        caption(image, name, left + 20 * (name == "LOWEST"), baseline - 72, 20)
        write(image, unit, right + 8, baseline, 26)
    mark(image, (8, 252, 24, 276))
    return flat(image, 72)


def mark(image, box):
    left, top, right, bottom = box
    large = Image.new("RGBA", ((right - left) * 4, (bottom - top) * 4))
    w, h = large.size
    ImageDraw.Draw(large).polygon([(w - 20, 0), (w, 0), (20, h), (0, h)], RED)
    image.alpha_composite(large.resize((right - left, bottom - top), Image.Resampling.LANCZOS), (left, top))


def backdrops():
    return (backdrop(*unit) for unit in UNITS)


# nothing, then the mark on each blade of the bar and at its end
def marks():
    size, fine = (BAND.width + 2 * EDGE[0], BAND.height + 2 * EDGE[1]), 4
    yield Image.new("RGBA", size)
    for i in range(BAND.count + 1):
        image = Image.new("RGBA", (size[0] * fine, size[1] * fine))
        x, bottom = EDGE[0] * fine + BAND.span * fine * i / BAND.count, size[1] * fine
        lean = .6 * bottom
        x -= .6 * EDGE[1] * fine
        ImageDraw.Draw(image).polygon([(x + lean, 0), (x + lean + 20, 0), (x + 20, bottom), (x, bottom)], RED)
        yield flat(image.resize(size, Image.Resampling.LANCZOS), 16)
