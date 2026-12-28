# SPDX-License-Identifier: GPL-3.0-only
# verify Favorites XML, PNG image database, 60-component hard limit, zero split clipping and real JS installer validation
from pathlib import Path
import shutil
import subprocess
import sys
import xml.etree.ElementTree as ET
from zipfile import ZipFile

from PIL import Image

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
sys.path.insert(0, str(ROOT / "platform/sport-page/panel"))
sys.path.insert(0, str(HERE))

import idrive_page
import split_screen
from layout import LABELS, Panel


def _prop_by_layout(props, prop_id):
    node = props.find(f"property[@id='{prop_id}']")
    assert node is not None
    full = int(node.get("value"))
    split = full
    assigns = node.findall(".//assignment")
    for a in assigns:
        if a.get("conditionValue") == "1":
            split = int(a.get("value"))
    return full, split


def test_favorites_panel_limits_bounds_and_js_validator(tmp_path):
    xml = tmp_path / "Favorites.xml"
    imgs = tmp_path / "Favorites_ALL_Images.zip"
    texts = tmp_path / "Favorites_ALL_Texts.zip"
    manifest = tmp_path / "Favorites.manifest"
    shutil.copyfile(HERE.parent / "page" / "Favorites.manifest", manifest)

    idrive_page.build_images(imgs, Panel().generate(xml))
    idrive_page.write_texts(texts, ("Favorites", "Favorites"), xml)

    raw = xml.read_bytes()
    assert raw.endswith(b"\n")
    assert len(raw) < idrive_page.DESCRIPTION_LIMIT_BYTES
    assert imgs.stat().st_size < idrive_page.IMAGE_LIMIT_BYTES

    root = ET.fromstring(raw)
    page10 = root.find(".//toolbarHmiState[@id='10']")
    assert page10 is not None
    drawn = page10.findall("components/*")
    assert len(drawn) == 58 <= idrive_page.DRAWN_PER_PAGE
    assert len(page10.findall("components/image")) == 23
    assert len(page10.findall("components/label")) == len(LABELS) == 35
    # verify no unused units settings state
    assert root.find(".//hmiState[@id='903']") is None

    # verify EVERY widget fits inside 1024x374 full and 690x374 split (or HIDDEN)
    for w in drawn:
        props = w.find("properties")
        wf, ws = _prop_by_layout(props, 9)
        xf, xs = _prop_by_layout(props, 20)
        yf, ys = _prop_by_layout(props, 21)
        hf, hs = _prop_by_layout(props, 10)
        if xf < split_screen.HIDDEN:
            assert 0 <= xf - 4 and (xf - 4) + wf <= 1024, f"full clip {w.tag}#{w.get('id')}: x={xf} w={wf}"
            assert 0 <= yf - 8 and (yf - 8) + hf <= 374, f"full y clip {w.tag}#{w.get('id')}"
        if xs < split_screen.HIDDEN:
            assert 0 <= xs - 4 and (xs - 4) + ws <= split_screen.WIDTH, f"split clip {w.tag}#{w.get('id')}: x={xs} w={ws}"
            assert 0 <= ys - 8 and (ys - 8) + hs <= 374, f"split y clip {w.tag}#{w.get('id')}"

    with ZipFile(imgs) as zf:
        names = set(zf.namelist())
        for required in ("55000.png", "55001.png", "55002.png", "55003.png", "55199.png", "55205.png"):
            assert required in names
        with zf.open("55000.png") as f:
            im = Image.open(f)
            assert im.size == (1024, 374) and im.getpixel((0, 0))[3] == 0
        with zf.open("55003.png") as f:
            im = Image.open(f)
            assert im.size == (690, 374) and im.getpixel((0, 0))[3] == 0

    with ZipFile(texts) as zf:
        assert "en-UK.txt" in zf.namelist() and "en-US.txt" in zf.namelist()
        assert "1=Favorites\n" in zf.read("en-UK.txt").decode("utf-8")
        assert "1=Favorites\n" in zf.read("en-US.txt").decode("utf-8")

    # run the REAL Apps Manager JS validateIdentity() against generated files
    node = shutil.which("node") or "node"
    script = (
        "const fs = require('fs');"
        "const { validateIdentity } = require('../apps/favorites/installer/identity');"
        f"const dir = {str(tmp_path)!r};"
        "const files = {"
        "  'libFavorites.so': Buffer.from('Favorites\\0favorites-want\\0_ZN3bmw9PluginApp11updateModelEjRKNS_7ImageIDE\\0'),"
        "  'Favorites.manifest': fs.readFileSync(dir + '/Favorites.manifest'),"
        "  'Favorites.xml': fs.readFileSync(dir + '/Favorites.xml'),"
        "  'Favorites_ALL_Texts.zip': fs.readFileSync(dir + '/Favorites_ALL_Texts.zip'),"
        "  'Favorites_ALL_Images.zip': fs.readFileSync(dir + '/Favorites_ALL_Images.zip'),"
        "};"
        "const style = validateIdentity(files);"
        "if (style !== 'default') process.exit(2);"
    )
    subprocess.run([node, "-e", script], cwd=ROOT / "manager", check=True)
