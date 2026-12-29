# SPDX-License-Identifier: GPL-3.0-only
# rasterize hybrid PNG assets for Favorites (EN/TR transparent backdrops, M bars, badges, RDC & 3D body overlays)
from pathlib import Path
from PIL import Image, ImageDraw

from draw import GRAY
from slanted import LIGHT, BLUE, RED, caption, flat, hairline, m_color, stripes, write

HERE = Path(__file__).resolve().parent
AMBER = (245, 158, 11)
GREEN = (76, 175, 80)
SILVER = (196, 202, 212)
MUTED = (108, 115, 127)
DARK = (26, 30, 37)
RED_DIM = (58, 18, 22)
RED_BRIGHT = (231, 34, 46)

TEXTS = {
    "en": dict(
        brand="FAVORITES", oil="ENGINE OIL", cool="COOLANT", gbx="GEARBOX", eng="ENGINE",
        cons="CONSUMPTION", tank="TANK", boost="BOOST", rail="FUEL RAIL", lam="LAMBDA",
        iat="INTAKE AIR", avg="AVERAGE", avg_spd="AVG SPEED", trip="TRIP", ext="OUTSIDE",
        cabin="CABIN", bat="BATTERY", vehicle="VEHICLE · RDC",
        phases=("OFF", "WAIT", "GO", "WARMING", "READY", "HIGH", "HOT"),
    ),
    "tr": dict(
        brand="FAVORİLER", oil="MOTOR YAĞI", cool="MOTOR SUYU", gbx="ŞANZIMAN", eng="MOTOR",
        cons="TÜKETİM", tank="DEPO", boost="TURBO", rail="YAKIT RAYI", lam="KARIŞIM",
        iat="EMME HAVASI", avg="ORTALAMA", avg_spd="ORT. HIZ", trip="YOL", ext="DIŞ HAVA",
        cabin="KABİN", bat="AKÜ", vehicle="ARAÇ · RDC",
        phases=("KAPALI", "BEKLE", "GO", "ISINIYOR", "HAZIR", "YÜKSEK", "SICAK"),
    ),
}


def transparent_f30(size=(124, 258)):
    """Load real 2015 F30 top-down render and flood-key outer black background to transparent alpha."""
    im = Image.open(HERE / "f30_topdown.png").convert("RGBA").resize(size, Image.Resampling.LANCZOS)
    px = im.load()
    w, h = im.size
    visited = [[False] * w for _ in range(h)]
    stack = [(x, 0) for x in range(w)] + [(x, h - 1) for x in range(w)] + [(0, y) for y in range(h)] + [(w - 1, y) for y in range(h)]
    while stack:
        x, y = stack.pop()
        if x < 0 or x >= w or y < 0 or y >= h or visited[y][x]:
            continue
        r, g, b, a = px[x, y]
        lum = r + g + b
        if lum < 36:
            visited[y][x] = True
            px[x, y] = (r, g, b, 0 if lum < 22 else int((lum - 22) * 14))
            stack.extend(((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)))
    return im


def backdrop(lang, width=1024):
    t = TEXTS[lang]
    img = Image.new("RGBA", (width, 374), (0, 0, 0, 0))
    full = width > 700
    x0 = 26 if full else 18
    x_sep = 354 if full else 344
    x_m1 = 370 if full else 358
    x_m2 = 544 if full else 530
    x_end = 702 if full else 684
    stripes(img, x0, 12, width=22, height=5, gap=4)
    caption(img, t["brand"], x0, 40, size=14, color=SILVER)
    hairline(img, 108, 10, 108, 50, alpha=58)
    write(img, "km/h", 220, 44, 14, color=MUTED)
    hairline(img, x0, 54, x_end, 54, alpha=45)
    hairline(img, x_sep, 62, x_sep, 286, alpha=55)
    hairline(img, x0, 294, x_end, 294, alpha=45)
    hairline(img, x_m2 - 12, 64, x_m2 - 12, 284, alpha=38)
    hairline(img, x_sep + 8, 134, x_end, 134, alpha=38)
    hairline(img, x_sep + 8, 210, x_end, 210, alpha=38)
    caption(img, t["oil"], x0, 84, size=16, color=SILVER)
    caption(img, t["cool"], x0, 142, size=16, color=SILVER)
    caption(img, t["cons"], x0, 200, size=16, color=SILVER)
    caption(img, t["tank"], x0, 258, size=16, color=SILVER)
    caption(img, t["gbx"], x_m1, 82, size=15, color=SILVER)
    caption(img, t["eng"], x_m2, 82, size=15, color=SILVER)
    caption(img, t["boost"], x_m1, 156, size=15, color=SILVER)
    caption(img, t["rail"], x_m2, 156, size=15, color=SILVER)
    caption(img, t["lam"], x_m1, 230, size=15, color=SILVER)
    caption(img, t["iat"], x_m2, 230, size=15, color=SILVER)
    if full:
        for x, key in zip((26, 116, 250, 376, 488, 608), ("avg", "avg_spd", "trip", "ext", "cabin", "bat")):
            caption(img, t[key], x, 314, size=14, color=SILVER)
        hairline(img, 712, 14, 712, 360, alpha=60)
        caption(img, t["vehicle"], 724, 30, size=16, color=SILVER)
        img.alpha_composite(transparent_f30((100, 214)), (818, 66))
    else:
        for x, key in zip((28, 192, 368, 548), ("avg", "ext", "cabin", "bat")):
            caption(img, t[key], x, 314, size=15, color=SILVER)
    return flat(img, 96)


def full_bar(width, height, red_from, mode="temp"):
    count, gap, tilt = 26, 3, 3
    pitch = (width - tilt + gap) / count
    frames = []
    for active in range(count + 1):
        big = Image.new("RGBA", (width * 4, height * 4), (0, 0, 0, 0))
        draw = ImageDraw.Draw(big)
        for i in range(count):
            x0 = round(i * pitch * 4)
            x1 = round(((i + 1) * pitch - gap) * 4) - 1
            pts = [(x0 + tilt * 4, 0), (x1 + tilt * 4, 0), (x1, height * 4 - 1), (x0, height * 4 - 1)]
            lit = i < active
            cursor = lit and i == active - 1
            if mode == "tank":
                res = i < 3
                col = RED_BRIGHT if (lit and res) else ((244, 245, 247) if lit else (RED_DIM if res else DARK))
            else:
                col = (255, 255, 255) if cursor else (m_color(i / (count - 1)) if lit else (RED_DIM if i >= red_from else DARK))
            draw.polygon(pts, fill=col)
        frames.append(flat(big.resize((width, height), Image.Resampling.BOX), 24))
    return frames


def avg_markers(width=296, height=7):
    frames = []
    for step in range(26):
        img = Image.new("RGBA", (width, height), (0, 0, 0, 0))
        cx = round(6 + (width - 12) * step / 25)
        ImageDraw.Draw(img).polygon([(cx, 0), (cx + 4, height - 1), (cx - 4, height - 1)], fill=(244, 245, 247))
        frames.append(flat(img, 8))
    frames.append(Image.new("RGBA", (width, height), (0, 0, 0, 0)))
    return frames


def check_icons():
    colors = (GREEN, LIGHT, AMBER, RED_BRIGHT, MUTED)
    frames = []
    for idx, col in enumerate(colors):
        img = Image.new("RGBA", (24, 38), (0, 0, 0, 0))
        d = ImageDraw.Draw(img)
        if idx == 0:
            d.line([(4, 20), (9, 26), (20, 11)], fill=col, width=3)
        elif idx in (2, 3):
            d.polygon([(12, 8), (21, 27), (3, 27)], outline=col)
            d.line([(12, 14), (12, 21)], fill=col, width=2)
            d.point((12, 24), fill=col)
        else:
            d.ellipse((5, 11, 20, 26), outline=col, width=2)
            d.line([(12, 16), (12, 23)], fill=col, width=2)
        frames.append(flat(img, 12))
    return frames


def engine_badges():
    colors = (MUTED, LIGHT, GREEN, LIGHT, (244, 245, 247), AMBER, RED_BRIGHT)
    frames = []
    for lang in ("en", "tr"):
        for text, col in zip(TEXTS[lang]["phases"], colors):
            img = Image.new("RGBA", (88, 24), (0, 0, 0, 0))
            write(img, text, 84, 20, 17, color=col, weight="Bold", anchor="r")
            frames.append(flat(img, 16))
    return frames


def health_lines():
    return [flat(Image.new("RGBA", (142, 3), (*col, 255)), 4) for col in ((37, 42, 51), AMBER, RED_BRIGHT)]


def wheel_capsules():
    frames = []
    for col in (GREEN, AMBER, RED_BRIGHT, MUTED):
        img = Image.new("RGBA", (10, 38), (0, 0, 0, 0))
        ImageDraw.Draw(img).rounded_rectangle((1, 1, 8, 36), radius=3, fill=col)
        frames.append(flat(img, 8))
    return frames


def body_overlays():
    # Box sits at (768, 44), size 168x284; F30 render spans x=22..146, y=12..270 inside this box
    w, h = 168, 284
    s = 4
    blank = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    overlays = [blank]

    def make_hood():
        im = Image.new("RGBA", (w * s, h * s), (0, 0, 0, 0))
        d = ImageDraw.Draw(im)
        pts = [(42*s, 22*s), (84*s, 17*s), (126*s, 22*s), (132*s, 86*s), (84*s, 82*s), (36*s, 86*s)]
        d.polygon(pts, fill=(210, 26, 36, 175), outline=(255, 130, 136, 245), width=6)
        d.line([(62*s, 24*s), (58*s, 82*s)], fill=(255, 170, 175, 130), width=4)
        d.line([(106*s, 24*s), (110*s, 82*s)], fill=(255, 170, 175, 130), width=4)
        return flat(im.resize((w, h), Image.Resampling.LANCZOS), 20)

    def make_trunk():
        im = Image.new("RGBA", (w * s, h * s), (0, 0, 0, 0))
        d = ImageDraw.Draw(im)
        pts = [(42*s, 218*s), (84*s, 222*s), (126*s, 218*s), (122*s, 260*s), (84*s, 264*s), (46*s, 260*s)]
        d.polygon(pts, fill=(210, 26, 36, 175), outline=(255, 130, 136, 245), width=6)
        return flat(im.resize((w, h), Image.Resampling.LANCZOS), 20)

    def make_door(left, front):
        im = Image.new("RGBA", (w * s, h * s), (0, 0, 0, 0))
        d = ImageDraw.Draw(im)
        y0, y1 = (94, 150) if front else (154, 206)
        if left:
            body_x, tip_x = 34, 4
            outer = [(body_x*s, y0*s), (tip_x*s, (y0 + 30)*s), ((tip_x + 4)*s, (y1 - 4)*s), (body_x*s, (y1 - 8)*s)]
            glass = [((body_x - 4)*s, (y0 + 7)*s), ((tip_x + 9)*s, (y0 + 31)*s), ((tip_x + 11)*s, (y1 - 11)*s), ((body_x - 4)*s, (y1 - 15)*s)]
            mirror = [((body_x - 8)*s, (y0 + 4)*s), ((body_x - 16)*s, (y0 + 9)*s), ((body_x - 12)*s, (y0 + 16)*s), ((body_x - 5)*s, (y0 + 11)*s)]
        else:
            body_x, tip_x = 134, 164
            outer = [(body_x*s, y0*s), (tip_x*s, (y0 + 30)*s), ((tip_x - 4)*s, (y1 - 4)*s), (body_x*s, (y1 - 8)*s)]
            glass = [((body_x + 4)*s, (y0 + 7)*s), ((tip_x - 9)*s, (y0 + 31)*s), ((tip_x - 11)*s, (y1 - 11)*s), ((body_x + 4)*s, (y1 - 15)*s)]
            mirror = [((body_x + 8)*s, (y0 + 4)*s), ((body_x + 16)*s, (y0 + 9)*s), ((body_x + 12)*s, (y0 + 16)*s), ((body_x + 5)*s, (y0 + 11)*s)]
        d.polygon(outer, fill=(215, 28, 38, 210), outline=(255, 165, 170, 250), width=5)
        d.polygon(glass, fill=(70, 12, 18, 185))
        if front:
            d.polygon(mirror, fill=(245, 70, 78, 235), outline=(255, 190, 195, 245), width=3)
        return flat(im.resize((w, h), Image.Resampling.LANCZOS), 20)

    overlays.extend([make_hood(), make_trunk(), make_door(True, True), make_door(False, True),
                     make_door(True, False), make_door(False, False)])
    return overlays
