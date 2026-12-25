# SPDX-License-Identifier: GPL-3.0-only
# icons in the look of iDrive's toolbar: the flap in its pipe in white lines, and the frame behind every icon
import math

from PIL import Image, ImageDraw

SIZE, FINE, LINE = (57, 51), 8, 2.6  # of the head unit's own icons, how much larger they are drawn, and their stroke
LEFT, RIGHT, TOP, BOTTOM = 11, 46, 14, 38
POSITIONS = (48, 6, 84)  # degrees from the pipe's axis: half open, open and closed
FRAME = 66, 51
ORANGE = (255, 84, 28)


def flap(degrees):
    image = Image.new("L", (SIZE[0] * FINE, SIZE[1] * FINE))
    draw, x, y = ImageDraw.Draw(image), (LEFT + RIGHT) / 2, (TOP + BOTTOM) / 2

    def disc(at_x, at_y, radius):
        draw.ellipse([(at_x - radius) * FINE, (at_y - radius) * FINE, (at_x + radius) * FINE, (at_y + radius) * FINE], 255)

    def line(x0, y0, x1, y1):
        draw.line([(x0 * FINE, y0 * FINE), (x1 * FINE, y1 * FINE)], 255, round(LINE * FINE))
        disc(x0, y0, LINE / 2)
        disc(x1, y1, LINE / 2)

    for wall in (TOP, BOTTOM):
        line(LEFT, wall, RIGHT, wall)
    reach, angle = (BOTTOM - TOP) / 2 - 3.2, math.radians(degrees)
    dx, dy = reach * math.cos(angle), -reach * math.sin(angle)
    line(x - dx, y - dy, x + dx, y + dy)
    disc(x, y, 3.4)
    white = Image.new("RGBA", SIZE, (255, 255, 255, 0))
    white.putalpha(image.resize(SIZE, Image.Resampling.LANCZOS))
    return white


# thin lines that are brightest in the middle, clear inside because iDrive draws the knob's highlight below every image;
# the chosen tab is a little lighter and has an orange edge
def frame(chosen):
    image = Image.new("RGBA", FRAME, (255, 255, 255, 30 if chosen else 8))
    draw, (width, height) = ImageDraw.Draw(image), FRAME
    for x in range(width):
        light = round(60 + 140 * (1 - abs(2 * x / (width - 1) - 1)))
        for y in (0, height - 1):
            draw.point((x, y), (light, light, light + 6, 255))
    for x in (0, width - 1):
        draw.line([(x, 1), (x, height - 2)], (72, 70, 70, 255))
    if chosen:
        draw.rectangle([0, 0, 3, height - 1], (*ORANGE, 255))
    return image


# the flap's three positions, then the frame of a tab and that of the chosen one
def images():
    return [*(flap(degrees) for degrees in POSITIONS), frame(False), frame(True)]
