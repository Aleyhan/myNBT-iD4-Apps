# SPDX-License-Identifier: GPL-3.0-only
# maps, cooling and exhaust flap behind an icon each
from pathlib import Path

from control_panel import ControlPanel
from icon import images

FLAG, FAN = 56892, 60676  # the head unit's own icons, by their numbers


def panel():
    template = Path(__file__).resolve().parents[1] / "page/template.xml"
    return ControlPanel(template, 4, (104, 104), images(), (FLAG, FAN, None))
