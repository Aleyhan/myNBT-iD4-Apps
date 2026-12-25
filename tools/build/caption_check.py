# SPDX-License-Identifier: GPL-3.0-only
# a translated caption that comes nearer to another text or to the cells of a number than the English one does
import xml.etree.ElementTree as ET

from PIL import Image, ImageChops, ImageFilter

from layout_check import position

GAP = 5  # pixels between two captions
CELL = 150  # an image without words up to this size is a digit or a sign
SPECKS = 6


# the texts of one image as they are drawn: English places, then those of a language
class Places:
    def __init__(self):
        self.boxes = {}

    # the texts that this one touches; box: left, top, right, bottom
    def add(self, image, text, box):
        _, drawn = self.boxes.setdefault(id(image), (image, []))
        near = [other for other, (left, top, right, bottom) in drawn
                if box[0] - right < GAP and left - box[2] < GAP and box[1] < bottom and top < box[3]]
        drawn.append((text, box))
        return near


def ink(image):
    red, green, blue, alpha = image.convert("RGBA").split()
    light = ImageChops.lighter(ImageChops.lighter(red, green), blue).point(lambda value: 255 if value > 80 else 0)
    return ImageChops.multiply(light, alpha.point(lambda value: 255 if value > 90 else 0))


def shown(description, images, layout):
    tree = ET.fromstring(description)
    models = {model.get("id"): int(model.get("imageId")) for model in tree.iter("imageIdModel")}
    for node in tree.iter("image"):
        index = models.get(node.get("model"))
        x, y = position(node, "20", layout) - 4, position(node, "21", layout) - 8
        if index in images and x < 2000:
            yield index, (x, y)


# the words of a layout as they lie on the page
def captions(description, images, changed, layout):
    page = Image.new("L", (1100, 460))
    for index, place in shown(description, images, layout):
        if index in changed:
            page.paste(255, place, ink(images[index]))
    return page


# english and other: the description and the images by id; changed: the ids with words. Yields the layout and the
# place where a caption enters the cell of a number that the English one leaves free
def crowded(english, other, changed):
    for layout, name in (("0", "full"), ("1", "split")):
        words, before = captions(*other, changed, layout), captions(*english, changed, layout)
        new = ImageChops.subtract(words, before.filter(ImageFilter.MaxFilter(5)))
        for index, (left, top) in shown(*other, layout):
            width, height = other[1][index].size
            if index in changed or max(width, height) >= CELL:
                continue
            # a numeral leaves the top of its cell free
            cell = left - 3, top + height // 4, left + width + 3, top + height - 3
            pixels = new.crop(cell).histogram()[255]
            if pixels > SPECKS and before.crop(cell).histogram()[255] < pixels / 2:
                yield name, cell
