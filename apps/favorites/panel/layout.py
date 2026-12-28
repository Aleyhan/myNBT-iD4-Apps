# SPDX-License-Identifier: GPL-3.0-only
# hybrid 58/60 component Favorites layout (23 PNGs + 35 native iDrive labels) with full and split-screen LAYOUTBAG
import io
from pathlib import Path
import xml.etree.ElementTree as ET

from art import avg_markers, backdrop, body_overlays, check_icons, engine_badges, full_bar, health_lines, wheel_capsules
from first_start_notice import with_notice
from sport_panel import Panel as SportPanel
import split_screen

AWAY = (split_screen.HIDDEN, 16)

# (model, full_xy, split_xy, width_full_or_pair, height, bright)
LABELS = (
    (220, (154, 12), (154, 12), 86, 40, True),            # speed
    (221, (242, 12), (242, 12), 46, 26, True),            # gear
    (222, AWAY, (292, 18), 148, 26, True),                # split mini RDC
    (223, (466, 10), (474, 10), (210, 198), 22, True),    # check title
    (224, (466, 32), (474, 32), (210, 198), 22, False),   # check sub
    (225, (268, 66), (268, 66), 86, 26, True),            # oil
    (226, (268, 128), (268, 128), 86, 26, True),          # coolant
    (227, (134, 186), (134, 186), 68, 26, True),          # gearbox
    (228, (552, 66), (552, 66), 122, 26, True),           # instant consumption
    (229, (430, 134), (430, 134), 120, 26, True),         # tank + reserve
    (230, (576, 134), (576, 134), 98, 26, True),          # range
    (231, (144, 228), (144, 228), 58, 22, False),         # boost tag
    (232, (56, 252), (56, 252), 144, 26, True),           # boost val
    (233, (300, 228), (300, 228), 58, 22, False),         # rail tag
    (234, (212, 252), (212, 252), 144, 26, True),         # rail val
    (235, (456, 228), (456, 228), 58, 22, False),         # lambda tag
    (236, (368, 252), (368, 252), 144, 26, True),         # lambda val
    (237, (618, 228), (618, 228), 54, 22, False),         # iat tag
    (238, (524, 252), (524, 252), 144, 26, True),         # iat val
    (239, (56, 326), (56, 326), 108, 26, True),           # avg
    (240, (168, 326), (168, 326), 102, 26, True),         # avg speed
    (241, (274, 326), (274, 326), 96, 26, True),          # trip
    (242, (374, 326), (374, 326), 102, 26, True),         # outside
    (243, (480, 326), (480, 326), 96, 26, True),          # cabin
    (244, (582, 326), (582, 326), 92, 26, True),          # battery
    (245, (908, 12), AWAY, 96, 24, True),                 # rdc tag
    (246, (704, 336), AWAY, 300, 24, False),              # rdc footnote
    (247, (700, 96), AWAY, 82, 24, True),                 # FL bar
    (248, (700, 120), AWAY, 82, 22, False),               # FL temp
    (249, (922, 96), AWAY, 82, 24, True),                 # FR bar
    (250, (922, 120), AWAY, 82, 22, False),               # FR temp
    (251, (700, 228), AWAY, 82, 24, True),                # RL bar
    (252, (700, 252), AWAY, 82, 22, False),               # RL temp
    (253, (922, 228), AWAY, 82, 24, True),                # RR bar
    (254, (922, 252), AWAY, 82, 22, False),               # RR temp
)


class Panel(SportPanel):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def assets(self):
        self.add(55000, [backdrop("en", 1024), backdrop("tr", 1024),
                         backdrop("en", split_screen.WIDTH), backdrop("tr", split_screen.WIDTH)])
        self.add(55010, full_bar(296, 15, 20, "temp"))
        self.add(55040, full_bar(296, 12, 17, "temp"))
        self.add(55070, full_bar(296, 15, 20, "cons"))
        self.add(55100, avg_markers())
        self.add(55130, full_bar(296, 12, 3, "tank"))
        self.add(55160, check_icons())
        self.add(55165, engine_badges())
        self.add(55180, health_lines())
        self.add(55190, wheel_capsules())
        self.add(55199, body_overlays())

    def labels(self):
        models = self.tree.find(".//models")
        for model, full, split, width, h, bright in LABELS:
            w_full, w_split = width if isinstance(width, tuple) else (width, width)
            ET.SubElement(models, "raDataModel", id=str(model))
            widget = ET.SubElement(self.items, "label", id=str(100 + model), model=str(model), text="")
            props = ET.SubElement(widget, "properties")
            for key, value in ((1, str(bright).lower()), (2, "false"), (3, "true"), (39, 0), (10, h)):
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
        self.place(33, 55010, 58, 92)
        self.place(34, 55040, 58, 154)
        self.place(35, 55070, 378, 92)
        self.place(36, 55126, 378, 109)
        self.place(37, 55130, 378, 164)
        self.place(38, 55164, 440, 12)
        self.place(39, 55165, 266, 186)
        for i, x in enumerate((58, 214, 370, 526)):
            self.place(40 + i, 55180, x, 282)
        self.move([33, 34, 35, 36, 37, 39, 40, 41, 42, 43], 0, 0)
        self.move([38], 8, 0)
        for i, pos in enumerate(((782, 98), (912, 98), (782, 232), (912, 232))):
            self.place(44 + i, 55193, *pos)
        for i in range(6):
            self.place(48 + i, 55199, 768, 44)
        return self.save(target)
