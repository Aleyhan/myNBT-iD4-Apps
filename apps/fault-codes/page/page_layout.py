# SPDX-License-Identifier: GPL-3.0-only
# generate the fault memory screens: iDrive's own lists, on the first one beside its render of the car
from pathlib import Path
import sys
import xml.etree.ElementTree as ET

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "tools" / "build"))
from first_start_notice import add_notice
from lights import IMAGES, SIZE, SPOTS
import split_screen

TITLE = "Fault memory"
HOME, UNIT, CONFIRM, RESULT, DETAIL = 100, 110, 130, 132, 200
OPEN, OPEN_COMBINED, DETAIL_ACTION, DETAIL_COMBINED = 470, 471, 400, 420
READ, SEARCH, CLEAR, CLEAR_COMBINED = 475, 476, 480, 490
READ_AGAIN, SEARCH_AGAIN = 477, 478
# rows: one list, then texts and buttons
LIST, HEADING, NOTICE, READ_ROW, SEARCH_ROW, CLEAR_ROW = range(6)
# text models start here, clear of the first start notice's ids
TEXT_BASE = 30
TEXTS = [TITLE, "Control unit", "Read fault memory", "Search every address", "Clear fault memory ...",
         "Clear fault memory and freeze-frame data?", "Faults not listed here are cleared too.",
         "This cannot be undone.", "Cancel", "Clear now", "Back to the unit"]
ENABLED, SELECTABLE, VISIBLE, WIDTH, HEIGHT, X, Y, LAYER = 1, 2, 3, 9, 10, 20, 21, 39
# a state property: the screen uses the whole width, without the menu on the left
WIDE_STATE = 24
RENDER = 58876  # F10 saloon x-ray render in the head unit's images-vehicle.db, shown from there
CAR, CAR_SIZE, LIST_WIDTH = (436, 34), (554, 312), 430
CAR_MODEL, LIGHTS = 890, 900


def element(parent, tag, **attrs):
    return ET.SubElement(parent, tag, {key: str(value) for key, value in attrs.items()})


def properties(node, values):
    props = element(node, "properties")
    for key, value in values.items():
        element(props, "property", id=key, value=str(value).lower())
    return props


def target(state): return 500 + state


class Layout:
    def __init__(self):
        self.root = ET.Element("pluginApps")
        app = element(self.root, "pluginApp", applicationType="VehicleInformation", applicationWeight=207, text=TITLE)
        element(app, "entryButton", id=1, action=target(HOME), model=TEXT_BASE)
        self.actions = element(app, "actions")
        self.models = element(app, "models")
        for index in range(len(TEXTS)):
            element(self.models, "textIdModel", id=index + TEXT_BASE, textId=index + 1, preinst="false")
        for action in (READ, SEARCH):
            element(self.actions, "raAction", id=action)
        # iDrive tells the page first, then opens the screen
        for combined, own, state in ((OPEN_COMBINED, OPEN, UNIT), (DETAIL_COMBINED, DETAIL_ACTION, DETAIL),
                                     (CLEAR_COMBINED, CLEAR, RESULT)):
            both = element(element(self.actions, "combinedAction", id=combined), "actions")
            element(both, "raAction", id=own)
            element(both, "hmiAction", id=combined + 200, target=state)
        self.events = element(app, "events")
        self.states = element(app, "hmiStates")

    def state(self, state, title, parent=None):
        element(self.actions, "hmiAction", id=target(state), target=state)
        element(self.events, "focusEvent", id=9000 + state, target=state)
        node = element(self.states, "hmiState", id=state, textModel=TEXTS.index(title) + TEXT_BASE, text=title)
        if parent is not None:
            node.set("parentId", str(parent))
        properties(node, {WIDE_STATE: 3})
        return state, element(node, "components")

    def row(self, screen, slot, text="", action=None, hidden=False, width=None):
        state, rows = screen
        component = 1000 + state * 24 + slot
        model = TEXTS.index(text) + TEXT_BASE if text else component + 10000
        if slot == LIST:
            # a Richtext list wraps each row over as many lines as its text needs
            element(self.models, "raListModel", id=model, modelType="Richtext")
        elif not text:
            element(self.models, "raDataModel", id=model)
        tag = "list" if slot == LIST else "label" if action is None else "button"
        widget = element(rows, tag, id=component, model=model, **({} if slot == LIST else {"text": text}))
        values = {}
        if action is not None:
            widget.set("action", str(action))
        else:
            values[SELECTABLE] = False
        if hidden:
            values.update({ENABLED: False, VISIBLE: False})
        props = properties(widget, values)
        if width is not None:
            split_screen.position(props, WIDTH, width, 640)

    # beside iDrive's split screen the car makes room for the texts
    def picture(self, screen, model, image, place, size, own):
        element(self.models, "imageIdModel", id=model, imageId=image, preinst=str(not own).lower())
        widget = element(screen[1], "image", id=model + 100, model=model)
        props = properties(widget, {ENABLED: True, SELECTABLE: False, VISIBLE: True, LAYER: 0, WIDTH: size[0],
                                    HEIGHT: size[1], Y: place[1]})
        split_screen.position(props, X, place[0], split_screen.HIDDEN)

    def home(self):
        screen = self.state(HOME, TITLE)
        self.row(screen, READ_ROW, "Read fault memory", READ, width=LIST_WIDTH)
        self.row(screen, HEADING, width=LIST_WIDTH)
        self.row(screen, LIST, action=OPEN_COMBINED, width=LIST_WIDTH)
        self.row(screen, SEARCH_ROW, "Search every address", SEARCH, hidden=True, width=LIST_WIDTH)
        self.picture(screen, CAR_MODEL, RENDER, CAR, CAR_SIZE, False)
        for index, (x, y) in enumerate(SPOTS):
            place = CAR[0] + x - SIZE // 2, CAR[1] + y - SIZE // 2
            self.picture(screen, LIGHTS + index, IMAGES, place, (SIZE, SIZE), True)

    def unit(self):
        screen = self.state(UNIT, "Control unit", HOME)
        self.row(screen, HEADING)
        self.row(screen, NOTICE, hidden=True)
        self.row(screen, LIST, action=DETAIL_COMBINED)
        self.row(screen, CLEAR_ROW, "Clear fault memory ...", target(CONFIRM), hidden=True)

    def clear(self):
        screen = self.state(CONFIRM, "Clear fault memory ...", UNIT)
        self.row(screen, HEADING)
        for slot, text in enumerate(TEXTS[5:8], NOTICE):
            self.row(screen, slot, text)
        self.row(screen, 6, "Cancel", target(UNIT))
        self.row(screen, 7, "Clear now", CLEAR_COMBINED)
        result = self.state(RESULT, "Clear fault memory ...", UNIT)
        self.row(result, HEADING)
        self.row(result, NOTICE, hidden=True)
        self.row(result, READ_ROW, "Back to the unit", target(UNIT))


def write(output):
    layout = Layout()
    layout.home()
    layout.unit()
    layout.clear()
    layout.row(layout.state(DETAIL, "Control unit", UNIT), LIST)
    add_notice(layout.root)
    header = '<?xml version="1.0" encoding="UTF-8"?>\n<!-- SPDX-License-Identifier: GPL-3.0-only -->\n'
    header += "<!-- native fault memory screens -->\n"
    body = ET.tostring(layout.root, encoding="unicode").replace(" />", "/>")
    output.write_bytes((header + body + "\n").encode("utf-8"))


if __name__ == "__main__":
    write(Path(sys.argv[1]))
