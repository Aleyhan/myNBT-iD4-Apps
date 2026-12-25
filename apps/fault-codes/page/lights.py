# SPDX-License-Identifier: GPL-3.0-only
# the lights over the car render: none, amber for stored faults and red for present ones
import io

from PIL import Image, ImageDraw, ImageFilter

IMAGES = 55000
SIZE, FINE = 92, 4
AMBER, RED, CORE = (255, 170, 40), (255, 52, 30), (255, 242, 228)
# in the render's pixels, in the order of Zone in zones.hpp
SPOTS = ((196, 190), (276, 182), (232, 232), (424, 130), (142, 212), (318, 142), (372, 44), (498, 66))


def spot(color):
    image, middle = Image.new("RGBA", (SIZE, SIZE)), SIZE * FINE / 2
    for radius, blur, strength in ((13, 11, 1.0), (7, 4, 1.0), (4.5, .7, 1.0)):
        alpha = Image.new("L", (SIZE * FINE, SIZE * FINE))
        box = [middle - radius * FINE, middle - radius * FINE, middle + radius * FINE, middle + radius * FINE]
        ImageDraw.Draw(alpha).ellipse(box, 255)
        alpha = alpha.resize((SIZE, SIZE), Image.Resampling.BOX).filter(ImageFilter.GaussianBlur(blur))
        layer = Image.new("RGBA", (SIZE, SIZE), CORE if radius < 5 else color)
        layer.putalpha(alpha.point(lambda v: min(255, round(v * strength))))
        image.alpha_composite(layer)
    return image


def pictures():
    return [Image.new("RGBA", (SIZE, SIZE)), spot(AMBER), spot(RED)]


def frames():
    for index, image in enumerate(pictures()):
        png = io.BytesIO()
        image.save(png, "PNG", optimize=True)
        yield IMAGES + index, png.getvalue()
