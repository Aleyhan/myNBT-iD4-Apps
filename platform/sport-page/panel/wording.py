# SPDX-License-Identifier: GPL-3.0-only
# the words a panel is drawn with: English, or those of the language that tools/build/language_packs.py sets here
from functools import lru_cache
from pathlib import Path

from PIL import ImageFont

FONTS = Path(__file__).parent / "fonts"
SMALLEST = .84
language = None


@lru_cache(None)
def saira(size, weight):
    return ImageFont.truetype(FONTS / f"SairaCondensed-{weight}.ttf", size)


def shown(text):
    return language.say(text) if language else text


# Saira Condensed has the Latin letters, the numerals and the signs between them
def foreign(char):
    return 0x370 <= ord(char) < 0x2000 or ord(char) >= 0x2E80


# each character of the shown text with the font that has it
def letters(text, size, weight="Medium"):
    for char in shown(text):
        yield char, language.font(size, weight) if foreign(char) else saira(size, weight)


# the shown text in pieces of one font each
def runs(text, size, weight="Medium"):
    pieces = []
    for char, face in letters(text, size, weight):
        if pieces and pieces[-1][1] is face:
            pieces[-1][0] += char
        else:
            pieces.append([char, face])
    return pieces


# where a text stands in its image, for the check that no two of them touch
def placed(image, text, left, wide, baseline, size):
    if language and text:
        language.placed(image, text, (left, baseline - .72 * size, left + wide, baseline))


# The size of a translated text that would end outside its image: a little smaller, at least SMALLEST of the size of the
# English one. x and anchor as for the text, wide its width at that size.
def fitted(text, size, wide, x, anchor, image):
    if not language or shown(text) == text:
        return size
    room = {"l": image.width - x, "m": 2 * min(x, image.width - x), "r": x}[anchor]
    if wide <= room + 1:
        return size
    if wide * SMALLEST > room + 1:
        language.too_wide(text, round(wide * SMALLEST - room))
    return max(int(size * room / wide), round(size * SMALLEST))
