# SPDX-License-Identifier: GPL-3.0-only
# build the MHD page
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE.parents[1] / "platform/control-page"), str(HERE / "panel")]
from build_app import App
from layout import panel

if __name__ == "__main__":
    App(HERE, "MhdControl", "MHD", "nbt_mhd", panel()).build()
