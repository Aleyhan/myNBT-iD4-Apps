# SPDX-License-Identifier: GPL-3.0-only
# the captions that lie over the battery and point to what they mean
from PIL import Image, ImageDraw

from slanted import FINE, caption, flat, stripes, write


def leader(image, points):
    large = Image.new("RGBA", (image.width * FINE, image.height * FINE))
    draw = ImageDraw.Draw(large)
    draw.line([(x * FINE, y * FINE) for x, y in points], (255, 255, 255, 105), 5)
    x, y = (at * FINE for at in points[-1])
    draw.ellipse([x-14, y-14, x+14, y+14], (255, 255, 255, 230))
    image.alpha_composite(large.resize(image.size, Image.Resampling.LANCZOS))


def backdrop(fahrenheit):
    image = Image.new("RGBA", (690, 374))
    stripes(image, 8, 10)
    caption(image, "CHARGE", 566, 70, 20)
    write(image, "%", 662, 124, 20)
    leader(image, [(556, 84), (512, 84), (470, 150)])
    caption(image, "TEMPERATURE", 446, 358, 20, "r")
    write(image, "°F" if fahrenheit else "°C", 536, 360, 20)
    return flat(image, 48)
