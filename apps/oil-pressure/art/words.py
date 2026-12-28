# SPDX-License-Identifier: GPL-3.0-only
# what is said when there is no pressure to show, in the order of oil::View::State; a running engine needs no word
from PIL import Image

from draw import GRAY, WHITE
from slanted import flat, write

STATES = (("", GRAY), ("NO ENGINE SET IN APPS MANAGER", GRAY), ("WAITING FOR THE ENGINE", GRAY), ("ENGINE OFF", WHITE))


def slanted(width, size, small):
    for text, color in STATES:
        image = Image.new("RGBA", (width, size + 8))
        if color == GRAY:
            write(image, text, 2, size, small, color, spacing=1.4)
        else:
            write(image, text, 2, size, size, color, "Bold", .8)
        yield flat(image)
