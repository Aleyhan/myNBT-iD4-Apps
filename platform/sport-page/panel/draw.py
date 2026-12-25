# SPDX-License-Identifier: GPL-3.0-only
# rasterize the captions, marks, tracks and Saira Condensed numerals that sit on iDrive's own background
from PIL import Image, ImageDraw

import wording

WHITE, GRAY, SCALE = "#f2f4f7", "#8f99a6", "#7d8794"
LIGHT, BLUE, RED = "#81c4ff", "#16588e", "#e7222e"


def font(size, weight="Medium"):
    return wording.saira(size, weight)


def label(image, text, x, baseline, size, spacing=0, color=GRAY):
    draw = ImageDraw.Draw(image)
    size = wording.fitted(text, size, drawn_width(text, size, spacing=spacing), x, "l", image)
    wording.placed(image, text, x, drawn_width(text, size, spacing=spacing), baseline, size)
    for char, face in wording.letters(text, size):
        draw.text((round(x), baseline), char, color, font=face, anchor="ls")
        x += face.getlength(char) + spacing


# the width of a text as label() or word() draws it
def drawn_width(text, size, weight="Medium", spacing=0):
    pieces = wording.runs(text, size, weight)
    count = sum(len(piece) for piece, _ in pieces)
    return sum(face.getlength(piece) for piece, face in pieces) + spacing * (count-1)


# a word in one piece in the weight of the numerals; anchor: l or r, the end of the word that stands at x
def word(image, text, x, baseline, size, color=WHITE, anchor="l"):
    size = wording.fitted(text, size, drawn_width(text, size, "Bold"), x, anchor, image)
    pieces, draw = wording.runs(text, size, "Bold"), ImageDraw.Draw(image)
    if len(pieces) == 1:
        return draw.text((x, baseline), pieces[0][0], color, font=pieces[0][1], anchor=anchor + "s")
    left = x - (drawn_width(text, size, "Bold") if anchor == "r" else 0)
    for piece, face in pieces:
        draw.text((left, baseline), piece, color, font=face, anchor="ls")
        left += face.getlength(piece)


def spread(image, texts, left, right, baseline, size, spacing, red=True):
    widths = [drawn_width(text, size, spacing=spacing) for text in texts]
    gap = (right - left - sum(widths)) / (len(texts)-1)
    for text, room in zip(texts, widths):
        color = RED if red and text == texts[-1] else SCALE
        label(image, text, left, baseline, size, spacing, color)
        left += room + gap


def glyphs(width, size):
    face = font(size, "Bold")
    for char in "0123456789− ":
        image = Image.new("RGBA", (width, size))
        ImageDraw.Draw(image).text((width//2, size-4), char, WHITE, font=face, anchor="ms")
        yield image


def captions(text, width):
    for count in range(1, 5):
        image = Image.new("RGBA", (3*width+58, 25))
        label(image, text, (count-1)*width+9, 21, 22, 2)
        yield image


# no panel fill: a filled rectangle shows its edge against iDrive's background
def frame():
    image = Image.new("RGBA", (1024, 374))
    draw = ImageDraw.Draw(image)
    for y in range(16, 356):
        draw.point((730, y), (255, 255, 255, round(255 * (170-abs(186-y)) / 1062)))
    for x, color in zip((18, 56, 94), (LIGHT, BLUE, RED)):
        draw.polygon([(x+2, 6), (x+35, 6), (x+33, 11), (x, 11)], color)
    return image


# the part of the frame that iDrive's split screen leaves
def split_frame():
    return frame().crop((0, 0, 690, 374))


OFF = "#1a1f27"


def track(colors, width, height, tilt, gap, red_zone=None):
    count = len(colors)
    pitch = (width - tilt + gap) / count
    image = Image.new("RGBA", (width*4, height*4))
    draw = ImageDraw.Draw(image)
    segments = []
    for i in range(count):
        x = round(i*pitch*4)
        end = round(((i+1)*pitch-gap)*4)-1
        bottom = height*4-1
        points = [(x+4*tilt, 0), (end+4*tilt, 0), (end, bottom), (x, bottom)]
        segments.append(points)
        draw.polygon(points, "#3a1216" if red_zone is not None and i >= red_zone else OFF)
    yield image.resize((width, height), Image.Resampling.BOX)
    for points, color in zip(segments, colors):
        draw.polygon(points, color)
        yield image.resize((width, height), Image.Resampling.BOX)
