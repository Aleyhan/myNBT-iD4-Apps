# SPDX-License-Identifier: GPL-3.0-only
# the output of a section's renderer as two pictures for cutaway.py: what it looks like, and what glows where.
# usage: python pack_section.py <file> <width> <height> <picture.png> <glow.png>
from pathlib import Path
import sys

from PIL import Image

source, width, height, picture, glow_picture = sys.argv[1:]
data, size = Path(source).read_bytes(), (int(width), int(height))
red, green, blue, cover, glow, place = (Image.frombytes("L", size, data[i::6]) for i in range(6))
box = cover.getbbox()
# the open part from 1 to 255, 0 where nothing glows
seen = place.histogram(glow.point(lambda v: 255 if v > 20 else 0))
low, high = min(i for i, n in enumerate(seen) if n), max(i for i, n in enumerate(seen) if n)
place = place.point([max(1, min(255, round(1 + 254 * (i - low) / (high - low)))) if i else 0 for i in range(256)])
shape = Image.merge("RGBA", (red, green, blue, cover)).crop(box)
shape.quantize(128, method=Image.Quantize.FASTOCTREE).convert("RGBA").save(picture, optimize=True)
Image.merge("LA", (place, glow)).crop(box).save(glow_picture, optimize=True)
