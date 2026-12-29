# SPDX-License-Identifier: GPL-3.0-only
# 3-column Favorites cockpit: 4 stacked M bars left, 6 engine/health cards mid, RDC right (auto-hidden in split)
import io
from pathlib import Path
import xml.etree.ElementTree as ET

from art import avg_markers, backdrop, body_overlays, check_icons, engine_badges, full_bar, health_lines, wheel_capsules
from first_start_notice import with_notice
from sport_panel import Panel as SportPanel
import split_screen

FULL_WIDTH = 1024
AWAY = (split_screen.HIDDEN, 16)
LEFT, MIDDLE, RIGHT = 3, 4, 5

# (model, full_xy, split_xy, width_full_or_pair, height, bright, align)
# Tuned on real 2015 F30 HU_NBT for iDrive 4 fixed 36px native label font; strictly <= 1024 (full) and <= 690 (split)
LABELS = (
    (220, (112, 6), (112, 6), 102, 42, True, RIGHT),          # speed
    (221, (256, 6), (256, 6), 74, 42, True, LEFT),            # gear
    (222, AWAY, AWAY, 160, 40, True, LEFT),                   # split mini RDC hidden
    (223, (374, 6), (370, 6), (316, 304), 42, True, LEFT),    # check title
    (224, AWAY, AWAY, 200, 38, False, LEFT),                  # check sub hidden (avoids 36px vertical overlap)
    # Left column: 4 stacked bars (values right-aligned above each 316px bar)
    (225, (206, 56), (194, 56), 136, 38, True, RIGHT),        # oil
    (226, (206, 114), (194, 114), 136, 38, True, RIGHT),      # coolant
    (228, (152, 172), (140, 172), 190, 38, True, RIGHT),      # instant consumption
    (229, (112, 230), (102, 230), 96, 38, False, LEFT),       # tank liters (muted grey)
    (230, (206, 230), (194, 230), 136, 38, True, RIGHT),      # range
    # Middle column: 3 rows x 2 cards
    (227, (366, 86), (354, 86), (160, 154), 40, True, LEFT),  # gearbox
    (231, AWAY, AWAY, 58, 22, False, LEFT),                   # boost tag hidden
    (232, (366, 160), (354, 160), (168, 164), 40, True, LEFT),# boost val
    (233, AWAY, AWAY, 58, 22, False, LEFT),                   # rail tag hidden
    (234, (540, 160), (526, 160), (160, 154), 40, True, LEFT),# rail val
    (235, AWAY, AWAY, 58, 22, False, LEFT),                   # lambda tag hidden
    (236, (366, 234), (354, 234), (156, 150), 40, True, LEFT),# lambda val
    (237, AWAY, AWAY, 54, 22, False, LEFT),                   # iat tag hidden
    (238, (540, 234), (526, 234), (160, 154), 40, True, LEFT),# iat val
    # Bottom telemetry strip: 6 items full, 4 spacious items split (AVG SPEED + TRIP hidden in split)
    (239, (20, 320), (22, 320), (88, 134), 42, True, LEFT),   # avg
    (240, (110, 320), AWAY, (132, 132), 42, True, LEFT),      # avg speed (full only)
    (241, (244, 320), AWAY, (124, 124), 42, True, LEFT),      # trip (full only)
    (242, (370, 320), (186, 320), (112, 148), 42, True, LEFT),# outside
    (243, (482, 320), (362, 320), (120, 150), 42, True, LEFT),# cabin
    (244, (602, 320), (542, 320), (104, 134), 42, True, LEFT),# battery
    # Right RDC panel (strictly <= 1024px, full screen only, auto-hidden in split)
    (245, (916, 6), AWAY, 100, 42, True, RIGHT),              # rdc tag
    (246, (724, 320), AWAY, 294, 42, False, LEFT),            # rdc footnote
    (247, (710, 82), AWAY, 102, 38, True, RIGHT),             # FL bar
    (248, (710, 118), AWAY, 102, 38, False, RIGHT),           # FL temp
    (249, (922, 82), AWAY, 96, 38, True, LEFT),               # FR bar
    (250, (922, 118), AWAY, 96, 38, False, LEFT),             # FR temp
    (251, (710, 200), AWAY, 102, 38, True, RIGHT),            # RL bar
    (252, (710, 236), AWAY, 102, 38, False, RIGHT),           # RL temp
    (253, (922, 200), AWAY, 96, 38, True, LEFT),              # RR bar
    (254, (922, 236), AWAY, 96, 38, False, LEFT),             # RR temp
)


class Panel(SportPanel):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def assets(self):
        self.add(55000, [backdrop("en", FULL_WIDTH), backdrop("tr", FULL_WIDTH),
                         backdrop("en", split_screen.WIDTH), backdrop("tr", split_screen.WIDTH)])
        self.add(55010, full_bar(316, 12, 20, "temp"))
        self.add(55040, full_bar(316, 12, 17, "temp"))
        self.add(55070, full_bar(316, 12, 20, "cons"))
        self.add(55100, avg_markers(316))
        self.add(55130, full_bar(316, 12, 3, "tank"))
        self.add(55160, check_icons())
        self.add(55165, engine_badges())
        self.add(55180, health_lines())
        self.add(55190, wheel_capsules())
        self.add(55199, body_overlays())

    def labels(self):
        models = self.tree.find(".//models")
        for model, full, split, width, h, bright, align in LABELS:
            w_full, w_split = width if isinstance(width, tuple) else (width, width)
            ET.SubElement(models, "raDataModel", id=str(model))
            widget = ET.SubElement(self.items, "label", id=str(100 + model), model=str(model), text="")
            props = ET.SubElement(widget, "properties")
            for key, value in ((1, str(bright).lower()), (2, "false"), (3, "true"), (17, align), (39, 0), (10, h)):
                ET.SubElement(props, "property", id=str(key), value=str(value))
            split_screen.position(props, 9, w_full, w_split)
            split_screen.position(props, 20, full[0] + 4, split[0] + 4)
            split_screen.position(props, 21, full[1] + 8, split[1] + 8)

    def widgets(self):
        super().widgets()
        self.labels()

    def save(self, target):
        self.widgets()
        target.write_bytes(with_notice(self.tree.getroot()))
        for index, image in self.images.items():
            stream = io.BytesIO()
            image.save(stream, "PNG", optimize=True)
            yield index, stream.getvalue()

    def generate(self, target):
        self.assets()
        self.place(31, 55000, 0, 0)
        self.split = True
        self.place(32, 55002, 0, 0)
        self.split = False
        self.place(33, 55010, 26, 98)
        self.place(34, 55040, 26, 156)
        self.place(35, 55070, 26, 214)
        self.place(36, 55126, 26, 227)
        self.place(37, 55130, 26, 272)
        self.place(38, 55164, 344, 10)
        self.place(39, 55165, 546, 96)
        self.place(40, 55180, 370, 204)
        self.place(41, 55180, 544, 204)
        self.place(42, 55180, 370, 278)
        self.place(43, 55180, 544, 278)
        self.move([33, 34, 35, 36, 37], -8, 0)
        self.move([38], -4, 0)
        self.move([39], -14, 0)
        self.move([40, 42], -12, 0)
        self.move([41, 43], -14, 0)
        for i, pos in enumerate(((812, 104), (912, 104), (812, 222), (912, 222))):
            self.place(44 + i, 55193, *pos)
        for i in range(6):
            self.place(48 + i, 55199, 800, 56)
        return self.save(target)
