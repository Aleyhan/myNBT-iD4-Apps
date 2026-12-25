# SPDX-License-Identifier: GPL-3.0-only
# what the battery does, in the order of View::State, and what is said of the current at rest
from PIL import Image, ImageDraw

from draw import GRAY, WHITE, font, label
from slanted import flat, text_width, write

FIRE = (255, 112, 20)
STATES = (("", GRAY), ("NO ENGINE SET IN APPS MANAGER", GRAY), ("WAITING FOR THE ENGINE", GRAY),
          ("CHARGING", WHITE), ("SUPPLYING", FIRE), ("STEADY", WHITE))
DRAINS = ("", "MIN", "H", "NONE")  # the last one instead of a number


def slanted(width, size, small):
    for text, color in STATES:
        image = Image.new("RGBA", (width, size + 8))
        if color == GRAY:
            write(image, text, 2, size, small, color, spacing=1.4)
        else:
            write(image, text, 2, size, size, color, "Bold", .8)
        yield flat(image)


def upright(width, size, small):
    for text, color in STATES:
        image = Image.new("RGBA", (width, size + 8))
        if color == GRAY:
            label(image, text, 0, size, small, 2)
        else:
            ImageDraw.Draw(image).text((0, size), text, color, font=font(size, "Bold"), anchor="ls")
        yield image


# the unit begins at left, and the word that stands for no drain ends where the unit does
def drains(width, left, size, unit):
    for text in DRAINS:
        image = Image.new("RGBA", (width, size + 8))
        if text == "NONE":
            write(image, text, left + text_width("MIN", unit), size, size, WHITE, "Bold", .8, "r")
        else:
            write(image, text, left, size, unit)
        yield flat(image)


def ampere(size):
    yield Image.new("RGBA", (size, size + 6))
    image = Image.new("RGBA", (size, size + 6))
    write(image, "A", 2, size, size)
    yield flat(image)
