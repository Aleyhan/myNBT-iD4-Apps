# SPDX-License-Identifier: GPL-3.0-only
# one short list of iDrive's own buttons under its heading and a line of status below, and on the left an icon for each
# tab. iDrive's own toolbar lets the knob reach nothing beside it, so the icons are buttons of the page in its look.
from pathlib import Path
import sys
import xml.etree.ElementTree as ET

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path[:0] = [str(HERE.parent / "art"), str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]
from sport_panel import Panel as SportPanel
import split_screen

# as control-page.hpp counts them: the rows' actions and then the icons', the event that goes to the first row, the texts
FIRST_ACTION, TO_ROWS, STATUS, HEADING, FIRST_LABEL = 40, 60, 220, 221, 222
HEAD, RULE, FOOT, FIRST_ROW, FIRST_ICON, FIRST_SIGN = 320, 321, 322, 330, 340, 350
ROW, BUTTON, HEADING_Y, LINE_Y, FIRST_Y, STATUS_Y = 50, 48, 16, 62, 70, 318
PICTURES, FRAMES, PICTURE_MODEL, SIGN_MODEL = 55000, 55003, 200, 30
# the highlight has a tip of its own, so the button is narrower than the frame; EMPTY: a text model that stays empty
ICON, ICON_PITCH, EMPTY = (56, 50), 50, 230


def element(parent, tag, **attrs):
    return ET.SubElement(parent, tag, {key: str(value) for key, value in attrs.items()})


class ControlPanel(SportPanel):
    # rows: the buttons of the longest tab. icons: one per tab, an image of the head unit by its number or None for the
    # app's own pictures. spot: where those stand on the page instead.
    def __init__(self, template, rows, x, pictures, icons=(), spot=None):
        super().__init__(template)
        self.rows, self.x, self.pictures, self.icons, self.spot = rows, x, pictures, icons, spot

    # the words come from the page
    def texts(self):
        return ()

    def generate(self, target):
        self.add(PICTURES, self.pictures)
        if self.spot:
            self.place(PICTURE_MODEL, PICTURES, *self.spot)
        for i in range(len(self.icons)):
            self.place(PICTURE_MODEL + 1 + i, FRAMES + (i == 0), 0, ICON_PITCH * i)
            self.move([PICTURE_MODEL + 1 + i], 0, 0)
        return self.save(target)

    def native(self, tag, name, y, width, height, bright, pressable, x=None, **attrs):
        props = element(element(self.items, tag, id=name, **attrs), "properties")
        for key, value in ((1, bright), (2, pressable), (3, True), (10, height)):
            element(props, "property", id=key, value=str(value).lower())
        split_screen.position(props, 9, *width)
        split_screen.position(props, 20, *(at + 4 for at in x or self.x))
        split_screen.position(props, 21, y + 8, y + 8)

    def widgets(self):
        super().widgets()
        models, actions = self.tree.find(".//models"), self.tree.find(".//actions")
        for i in range(FIRST_LABEL - STATUS + self.rows):
            element(models, "raDataModel", id=STATUS + i)
        for i in range(self.rows + len(self.icons)):
            element(actions, "raAction", id=FIRST_ACTION + i)
        self.tabs(models)
        wide = 400, 400
        self.native("label", HEAD, HEADING_Y, wide, BUTTON, True, False, model=HEADING, text="")
        self.native("separator", RULE, LINE_Y, wide, 2, True, False)
        for i in range(self.rows):
            self.native("button", FIRST_ROW + i, FIRST_Y + ROW * i, wide, BUTTON, True, True,
                        action=FIRST_ACTION + i, model=FIRST_LABEL + i, text="")
        self.native("label", FOOT, STATUS_Y, (760, 640), BUTTON, False, False, model=STATUS, text="")

    # an empty button gives the knob its highlight in the frame, and the sign lies above it
    def tabs(self, models):
        if not self.icons:
            return
        element(models, "raDataModel", id=EMPTY)
        element(self.tree.find(".//events"), "focusEvent", id=TO_ROWS, target=FIRST_ROW)
        for i, icon in enumerate(self.icons):
            y, sign = ICON_PITCH * i, SIGN_MODEL + i if icon else PICTURE_MODEL
            element(models, "imageIdModel", id=sign, imageId=icon or PICTURES, **({"preinst": "true"} if icon else {}))
            self.native("button", FIRST_ICON + i, y, (ICON[0],) * 2, ICON[1], True, True, (0, 0),
                        action=FIRST_ACTION + self.rows + i, model=EMPTY, text="")
            width, height = 57, 51
            self.native("image", FIRST_SIGN + i, y, (width,) * 2, height, True, False, (1, 1), model=sign)
            element(self.items[-1].find("properties"), "property", id=39, value=0)
