# SPDX-License-Identifier: GPL-3.0-only
# the charge as one long bar, three readings below it and three with a bar of their own on the right
from PIL import Image, ImageDraw

from draw import SCALE, WHITE, font, frame, label, spread, track
from words import DRAINS, FIRE

LEFT = 690  # where the right side starts; beside iDrive's split screen it is not there
SKY, FULL = "#81c4ff", "#16588e"
WAY, WAY_LEVELS, WAY_SPOT = (668, 22), 40, (18, 78)
SMALL, SMALL_LEVELS = (257, 14), 32
READINGS = (("VOLTAGE", "V", ("11", "13.5", "16")), ("WANTED", "V", ("11", "13.5", "16")),
            ("ALTERNATOR", "A", ("0", "100", "200")))


def ways():
    for color in (SKY, FIRE):
        yield from track([color] * WAY_LEVELS, *WAY, 5, 3)


def small():
    return track([FULL] * SMALL_LEVELS, *SMALL, 0, 2)


def left_backdrop(fahrenheit):
    image = frame().crop((0, 0, LEFT, 374))
    label(image, "CHARGE", 18, 64, 20, 3)
    label(image, "%", 662, 66, 22)
    spread(image, ("0", "25", "50", "75", "100"), 18, 686, 122, 16, 1, False)
    for i, (name, unit) in enumerate((("CURRENT", "A"), ("TEMPERATURE", "°F" if fahrenheit else "°C"))):
        label(image, name, 18 + 356 * i, 176, 20, 3)
        label(image, unit, 292 + 330 * i, 236, 22)
    label(image, "DRAIN AT REST", 18, 296, 20, 3)
    label(image, "TIME WITH MORE THAN 80 MA WHILE PARKED", 18, 358, 16, 1, SCALE)
    return image


def right_backdrop():
    image = frame().crop((LEFT, 0, 1024, 374))
    for i, (name, unit, marks) in enumerate(READINGS):
        y = 72 + 116 * i
        label(image, name, 763 - LEFT, y - 34, 18, 3)
        label(image, unit, 1020 - LEFT - font(19).getlength(unit), y, 19, 1)
        spread(image, marks, 763 - LEFT, 1020 - LEFT, y + 48, 14, 0, False)
    return image


# the unit behind the three digits, or the word that stands for no drain where they would end
def drains(width, left, size, unit):
    for text in DRAINS:
        image = Image.new("RGBA", (width, size + 8))
        if text == "NONE":
            ImageDraw.Draw(image).text((left, size), text, WHITE, font=font(size, "Bold"), anchor="rs")
        else:
            label(image, text, left + 6, size, unit)
        yield image
