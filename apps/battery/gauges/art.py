# SPDX-License-Identifier: GPL-3.0-only
# the charge on a dial, orange where it is low, and the captions beside it
import math

from PIL import Image

from dial import Dial
from draw import SCALE
from slanted import caption, cool, flat, hairline, mix, stripes, write
from words import FIRE

AMBER = (255, 176, 70)
CENTER = 172, 194


def by_charge(place):
    return mix(FIRE, AMBER, place * 2) if place < .5 else cool(place * 2 - 1)


DIAL = Dial(340, color=by_charge)


def at_center(size):
    return CENTER[0] - size // 2, CENTER[1] - size // 2


def backdrop(fahrenheit):
    image = Image.new("RGBA", (690, 374))
    image.alpha_composite(DIAL.ring(), at_center(DIAL.size))
    for i in range(5):
        angle = math.radians(225 - 270 * i / 4)
        x, y = CENTER[0] + 116 * math.cos(angle), CENTER[1] - 121 * math.sin(angle)
        write(image, str(25 * i), round(x), round(y + 5), 14, SCALE, anchor="m")
    caption(image, "CHARGE", CENTER[0], 268, 19, "m")
    write(image, "%", CENTER[0] - 8, 304, 24)
    stripes(image, 402, 10)
    caption(image, "CURRENT", 388, 112, 20)
    write(image, "A", 652, 190, 28)
    hairline(image, 378, 226, 686, 226, 60)
    caption(image, "TEMPERATURE", 378, 268, 20)
    write(image, "°F" if fahrenheit else "°C", 626, 326, 24)
    return flat(image, 72)
