# SPDX-License-Identifier: GPL-3.0-only
# render exact 1:1 visual composites directly from generated Favorites.xml + Favorites_ALL_Images.zip
from pathlib import Path
import sys
import xml.etree.ElementTree as ET
from zipfile import ZipFile

from PIL import Image, ImageDraw, ImageFont

REPO = Path(__file__).resolve().parents[3]
ASSETS = REPO / "build/favorites/assets"
FONT_PATH = REPO / "platform/sport-page/panel/fonts/SairaCondensed-Medium.ttf"
OUT_DIR = REPO / "build/favorites/previews"


def prop_val(props, prop_id, split=False):
    node = props.find(f"property[@id='{prop_id}']")
    val = int(node.get("value"))
    if split:
        for a in node.findall(".//assignment"):
            if a.get("conditionValue") == "1":
                return int(a.get("value"))
    return val


def render_scene(name, split, img_overrides, text_values):
    root = ET.parse(ASSETS / "Favorites.xml").getroot()
    page10 = root.find(".//toolbarHmiState[@id='10']")
    width = 690 if split else 1024
    # Simulate BMW NBT dark native background (#08090c) so transparency edges are visible if any exist
    canvas = Image.new("RGBA", (width, 374), (8, 9, 12, 255))
    draw = ImageDraw.Draw(canvas)

    img_models = {int(m.get("id")): int(m.get("imageId")) for m in root.findall(".//imageIdModel")}
    img_models.update(img_overrides)

    with ZipFile(ASSETS / "Favorites_ALL_Images.zip") as zf:
        for w in page10.findall("components/*"):
            props = w.find("properties")
            x = prop_val(props, 20, split) - 4
            y = prop_val(props, 21, split) - 8
            if x >= 1500:
                continue
            model = int(w.get("model"))
            if w.tag == "image":
                img_id = img_models[model]
                with zf.open(f"{img_id}.png") as f:
                    im = Image.open(f).convert("RGBA")
                canvas.alpha_composite(im, (x, y))
            elif w.tag == "label":
                lw = prop_val(props, 9, split)
                lh = prop_val(props, 10, split)
                enabled = props.find("property[@id='1']").get("value") == "true"
                txt = text_values.get(model, "")
                # Subtle cyan debug outline of exact XML box (1px, very faint) to verify zero overlap
                draw.rectangle((x, y, x + lw - 1, y + lh - 1), outline=(40, 90, 120, 70))
                font_size = max(13, min(32, lh - 4))
                font = ImageFont.truetype(str(FONT_PATH), font_size)
                color = (242, 244, 247, 255) if enabled else (148, 156, 168, 255)
                draw.text((x + 2, y + 1), txt, fill=color, font=font)

    OUT_DIR.mkdir(parents=True, exist_ok=True)
    out = OUT_DIR / f"composite_{name}.png"
    canvas.save(out, "PNG")
    print(f"Wrote {out} ({width}x374)")


def main():
    normal_imgs = {
        31: 55001, 32: 55003,
        33: 55010 + 14, 34: 55040 + 12, 35: 55070 + 9, 36: 55100 + 9, 37: 55130 + 19,
        38: 55160, 39: 55165 + 7 + 4,
        40: 55180, 41: 55180, 42: 55180, 43: 55180,
        44: 55190, 45: 55190, 46: 55190, 47: 55190,
        48: 55199, 49: 55199, 50: 55199, 51: 55199, 52: 55199, 53: 55199,
    }
    normal_tx = {
        220: "92", 221: "D6", 222: "2.2 2.2 | 2.4 2.4",
        223: "SISTEM NORMAL", 224: "Tum degerler normal",
        225: "104 C", 226: "94 C", 227: "82 C",
        228: "6.8 L/100", 229: "44 L", 230: "580 km",
        231: "OK", 232: "0.62 bar", 233: "OK", 234: "142 bar",
        235: "OK", 236: "1.00", 237: "OK", 238: "36 C",
        239: "7.4", 240: "54 km/h", 241: "412 km", 242: "18.5 C", 243: "21.5 C", 244: "86%",
        245: "OK", 246: "Hedef 2.2 on - 2.4 arka",
        247: "2.2 bar", 248: "29 C", 249: "2.2 bar", 250: "28 C",
        251: "2.4 bar", 252: "27 C", 253: "2.4 bar", 254: "27 C",
    }
    render_scene("tr_full_normal", False, normal_imgs, normal_tx)

    alert_imgs = dict(normal_imgs)
    alert_imgs.update({
        33: 55010 + 23, 37: 55130 + 2, 38: 55163, 39: 55165 + 7 + 6,
        40: 55182, 41: 55182, 44: 55192, 48: 55200, 50: 55202,
    })
    alert_tx = dict(normal_tx)
    alert_tx.update({
        220: "0", 221: "P", 223: "KAPUT ACIK (+3)", 224: "Surus oncesi kapatin",
        225: "144 C", 229: "5 L REZ", 230: "42 km",
        231: "LEAK", 232: "-0.28", 233: "LOW", 234: "-26 bar",
        245: "ACIK", 246: "Kapilari kontrol et", 247: "1.6 bar", 248: "36 C",
    })
    render_scene("tr_full_alert", False, alert_imgs, alert_tx)

    split_imgs = dict(normal_imgs)
    split_imgs.update({38: 55160, 39: 55165 + 7 + 2})
    split_tx = dict(normal_tx)
    split_tx.update({220: "0", 221: "P", 223: "GO 780 RPM", 224: "Rolanti oturdu - Sakin sur", 228: "0.9 L/h"})
    render_scene("tr_split_go", True, split_imgs, split_tx)


if __name__ == "__main__":
    main()
