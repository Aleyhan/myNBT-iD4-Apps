# SPDX-License-Identifier: GPL-3.0-only
# verify the generated screens: the list actions, the clear's order of buttons and the lights over the car
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
import xml.etree.ElementTree as ET

import lights
import page_layout as layout


class Screens(unittest.TestCase):
    def setUp(self):
        with TemporaryDirectory() as folder:
            xml = Path(folder) / "FaultCodes.xml"
            layout.write(xml)
            self.root = ET.parse(xml).getroot()
        self.states = {int(node.get("id")): node for node in self.root.iter("hmiState")}
        self.actions = {node.get("id"): node.find("actions") for node in self.root.iter("combinedAction")}

    def component(self, state, slot):
        return self.states[state].find(f"components/*[@id='{1000 + state * 24 + slot}']")

    def test_ids_are_unique(self):
        ids = [node.get("id") for node in self.root.iter() if node.get("id") and node.tag != "property"]
        self.assertEqual(len(ids), len(set(ids)))

    def test_lists_tell_the_page_before_the_next_screen(self):
        for state, slot, own, target in ((layout.HOME, layout.LIST, layout.OPEN, layout.UNIT),
                                         (layout.UNIT, layout.LIST, layout.DETAIL_ACTION, layout.DETAIL),
                                         (layout.CONFIRM, 7, layout.CLEAR, layout.RESULT)):
            action = self.actions[self.component(state, slot).get("action")]
            self.assertEqual([part.tag for part in action], ["raAction", "hmiAction"])
            self.assertEqual((action[0].get("id"), action[1].get("target")), (str(own), str(target)))

    def test_back_goes_one_screen_up(self):
        parents = {state: node.get("parentId") for state, node in self.states.items()}
        self.assertEqual(parents, {100: None, 110: "100", 130: "110", 132: "110", 200: "110"})

    def test_cancel_comes_before_clear(self):
        buttons = [node.get("text") for node in self.states[layout.CONFIRM].iter("button")]
        self.assertEqual(buttons, ["Cancel", "Clear now"])

    def test_lights_lie_on_the_car(self):
        images = self.states[layout.HOME].findall("components/image")
        self.assertEqual([node.get("model") for node in images], [str(layout.CAR_MODEL)] +
                         [str(layout.LIGHTS + i) for i in range(len(lights.SPOTS))])
        for x, y in lights.SPOTS:
            self.assertTrue(0 < x < layout.CAR_SIZE[0] and 0 < y < layout.CAR_SIZE[1])
        self.assertEqual([image.getbbox() is None for image in lights.pictures()], [True, False, False])


if __name__ == "__main__":
    unittest.main()
