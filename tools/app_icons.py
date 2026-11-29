#!/usr/bin/env python3
"""The Android apps' launcher icons, drawn for this project: one adaptive icon
per game (background, foreground and the monochrome layer of Android 13's
themed icons), each a strong colour of its own with the game's short name in
large letters and a small mark of its era. The letters are this script's own
geometric alphabet, drawn as polygons; nothing of the games' artwork, logos or
fonts goes into any of it.

    tools/app_icons.py                    writes the vector drawables
    tools/app_icons.py --preview out.png  and a sheet of all of them, as a
                                          home screen shows them and at 48 dp

The drawables are written where each flavour takes them from
(android/app/src/<flavour>/res/drawable; main's is Modern Warfare 2's, which
the campaign and multiplayer flavours use too). Edit this script, not them.
The name under each icon is build.gradle.kts's app_name ("MW3 Port").
"""
import argparse
import math
import os

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
RES = os.path.join(ROOT, "android", "app", "src")

# The adaptive icon's canvas: 108 units, of which a launcher shows the middle
# 72 and every mask keeps the circle of radius 33 around the centre.
C = 54.0
INK = "#FFF6EC"          # the letters, on every icon
AMBER = "#FFB42E"        # the modern games' corner brackets
ACCENT = "@color/icon_accent"   # what the brackets are drawn with (amber; mw3mp's green)

# ---- the alphabet ---------------------------------------------------------
# Glyphs on a cap height of 21 with strokes of 4.3, the origin at the top left,
# each a list of simple polygons that are filled as their union.

H, T = 21.0, 4.3
XH = 14.5                # the small capitals' height ("o", "a")


def rect(x0, y0, x1, y1):
    return [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]


def chamfered(x0, y0, x1, y1, tl=0.0, tr=0.0, br=0.0, bl=0.0):
    """A rectangle with cut corners, clockwise on the screen, each edge named."""
    points = [((x0 + tl, y0), "top"), ((x1 - tr, y0), "tr"), ((x1, y0 + tr), "right"),
              ((x1, y1 - br), "br"), ((x1 - br, y1), "bottom"), ((x0 + bl, y1), "bl"),
              ((x0, y1 - bl), "left"), ((x0, y0 + tl), "tl")]
    kept = []
    for point, name in points:
        if kept and math.dist(kept[-1][0], point) < 1e-6:
            kept[-1] = (point, name)
        else:
            kept.append((point, name))
    if math.dist(kept[0][0], kept[-1][0]) < 1e-6:
        kept.pop()
    return kept


def _meet(a, b, c, d):
    """Where the line through a and b meets the line through c and d."""
    (x1, y1), (x2, y2), (x3, y3), (x4, y4) = a, b, c, d
    den = (x1 - x2) * (y3 - y4) - (y1 - y2) * (x3 - x4)
    s = ((x1 - x3) * (y3 - y4) - (y1 - y3) * (x3 - x4)) / den
    return (x1 + s * (x2 - x1), y1 + s * (y2 - y1))


def outline(shape, t=T, skip=()):
    """The stroke of width t inside a convex shape, one quad per edge, without
    the edges named in skip (whose neighbours end square on that edge's line)."""
    pts = [p for p, _ in shape]
    names = [n for _, n in shape]
    n = len(pts)
    offset = []
    for i in range(n):
        (ax, ay), (bx, by) = pts[i], pts[(i + 1) % n]
        length = math.hypot(bx - ax, by - ay)
        nx, ny = -(by - ay) / length * t, (bx - ax) / length * t   # inward for clockwise on the screen
        offset.append(((ax + nx, ay + ny), (bx + nx, by + ny)))
    quads = []
    for i in range(n):
        if names[i] in skip:
            continue
        prev, nxt = (i - 1) % n, (i + 1) % n
        a, b = pts[i], pts[nxt]
        if names[prev] in skip:
            qa = _meet(*offset[i], pts[prev], pts[i])
        else:
            qa = _meet(*offset[prev], *offset[i])
        if names[nxt] in skip:
            qb = _meet(*offset[i], pts[nxt], pts[(nxt + 1) % n])
        else:
            qb = _meet(*offset[i], *offset[nxt])
        quads.append([a, b, qb, qa])
    return quads


def glyph_M(w=17.0):
    m = H * 0.64
    return w, [rect(0, 0, T, H), rect(w - T, 0, w, H),
               [(0, 0), (T, 0), (w / 2 + T / 2, m), (w / 2 - T / 2, m)],
               [(w - T, 0), (w, 0), (w / 2 + T / 2, m), (w / 2 - T / 2, m)]]


def glyph_W(w=17.0):
    m = H * 0.36
    return w, [rect(0, 0, T, H), rect(w - T, 0, w, H),
               [(0, H), (T, H), (w / 2 + T / 2, m), (w / 2 - T / 2, m)],
               [(w - T, H), (w, H), (w / 2 + T / 2, m), (w / 2 - T / 2, m)]]


def glyph_O(w=15.0, top=0.0, c=5.0):
    return w, outline(chamfered(0, top, w, H, c, c, c, c))


def glyph_C(w=12.5):
    return w, outline(chamfered(0, 0, w, H, 5.5, 0, 0, 5.5), skip=("right",))


def glyph_D(w=14.0):
    return w, outline(chamfered(0, 0, w, H, 0, 6, 6, 0))


def glyph_A(w=15.0, top=0.0, c=None):
    c = (w - 1.6) / 2 if c is None else c
    height = H - top
    bar = top + height * 0.56
    return w, outline(chamfered(0, top, w, H, c, c, 0, 0), skip=("bottom",)) + [rect(0, bar, w, bar + T * 0.9)]


def glyph_B(w=14.5):
    mid = H / 2
    return w, (outline(chamfered(0, 0, w - 1.2, mid + T / 2, 0, 4, 3, 0))
               + outline(chamfered(0, mid - T / 2, w, H, 0, 3, 4.5, 0)))


def glyph_1(w=10.0):
    x = w - T - 1.0
    return w, [rect(x, 0, x + T, H), [(x, 0), (x + 0.01, T * 1.25), (0, T * 1.25 + 3.2), (0, 3.2)]]


def glyph_2(w=13.0):
    mid = H / 2
    return w, (outline(chamfered(0, 0, w, mid + T / 2, 0, 4, 0, 0), skip=("left",))
               + outline(chamfered(0, mid - T / 2, w, H, 0, 0, 0, 0), skip=("right",)))


def glyph_3(w=13.0):
    mid = H / 2
    return w, (outline(chamfered(0, 0, w, mid + T / 2, 0, 4, 0, 0), skip=("left", "bottom"))
               + [rect(w * 0.3, mid - T / 2, w, mid + T / 2)]
               + outline(chamfered(0, mid - T / 2, w, H, 0, 0, 4, 0), skip=("left", "top")))


def glyph_4(w=13.5):
    bar = 12.0
    stem = w - T - 1.6
    slope = bar / stem
    v = T / math.cos(math.atan(slope))
    x_low = stem - (bar + T - v) / slope
    return w, [rect(stem, 0, stem + T, H), rect(0, bar, w, bar + T),
               [(stem, 0), (stem, v), (x_low, bar + T), (0, bar + T), (0, bar)]]


GLYPHS = {
    "M": glyph_M, "W": glyph_W, "O": glyph_O, "C": glyph_C, "D": glyph_D, "A": glyph_A, "B": glyph_B,
    "o": lambda: glyph_O(11.5, H - XH, 3.8),
    "a": lambda: glyph_A(12.5, H - XH),
    "1": glyph_1, "2": glyph_2, "3": glyph_3, "4": glyph_4,
}


def lettering(text, cx=C, cy=C, max_width=52.0, cap=20.0, gap=2.6):
    """The text's polygons, centred on cx, cy: cap high, narrower than max_width."""
    glyphs = [GLYPHS[ch]() for ch in text]
    width = sum(w for w, _ in glyphs) + gap * (len(glyphs) - 1)
    scale = min(cap / H, max_width / width)
    x = cx - width * scale / 2
    y = cy - H * scale / 2
    polys = []
    for w, shapes in glyphs:
        for poly in shapes:
            polys.append([(x + px * scale, y + py * scale) for px, py in poly])
        x += (w + gap) * scale
    return polys


# ---- the era marks ----------------------------------------------------------

def brackets(half_w=28.2, half_h=17.0, arm=7.0, k=3.0):
    """A sight's four corner brackets around the name (the modern games)."""
    polys = []
    for sx in (-1, 1):
        for sy in (-1, 1):
            x, y = C + sx * half_w, C + sy * half_h
            (x0, x1), (y0, y1) = sorted((x, x - sx * arm)), sorted((y, y - sy * k))
            polys.append(rect(x0, y0, x1, y1))
            (x0, x1), (y0, y1) = sorted((x, x - sx * k)), sorted((y, y - sy * arm))
            polys.append(rect(x0, y0, x1, y1))
    return polys


def circle(r, steps=96):
    return [(C + r * math.cos(2 * math.pi * i / steps), C + r * math.sin(2 * math.pi * i / steps)) for i in range(steps)]


def band(r0, r1, a0, a1, steps=40):
    """An arc of a ring from angle a0 to a1 (degrees, anticlockwise, 90 at the top)."""
    outer = [(C + r1 * math.cos(math.radians(a)), C - r1 * math.sin(math.radians(a)))
             for a in (a0 + (a1 - a0) * i / steps for i in range(steps + 1))]
    inner = [(C + r0 * math.cos(math.radians(a)), C - r0 * math.sin(math.radians(a)))
             for a in (a1 - (a1 - a0) * i / steps for i in range(steps + 1))]
    return outer + inner


def shift(polys, dx, dy):
    return [[(x + dx, y + dy) for x, y in poly] for poly in polys]


# ---- the icons --------------------------------------------------------------
# Each layer is a list of (colour, polygons, rule): "union" fills every polygon,
# "ring" fills the first minus the second (an even-odd path).

def modern(text, colour, key):
    name = lettering(text, max_width=48.0, cap=19.0)
    return {
        "key": key, "label": text, "colour": colour,
        "background": [],
        "foreground": [(ACCENT, brackets(), "union"), (INK, name, "union")],
        "monochrome": [("#FFFFFFFF", brackets() + name, "union")],
        "about": f"{text}: the name in the project's own letters inside a sight's four amber corner brackets",
    }


def icon_aw():
    name = lettering("AW", cap=22.0)
    arcs = [band(26.5, 30.0, 32, 148), band(26.5, 30.0, 236, 304)]
    return {
        "key": "aw", "label": "AW", "colour": "#0B7C88",
        "background": [],
        "foreground": [("#FFFFFF", arcs, "union"), (INK, name, "union")],
        "monochrome": [("#FFFFFFFF", arcs + name, "union")],
        "about": "AW: the name between two white arcs, an exoskeleton's frame, on teal",
    }


def icon_bo3():
    name = lettering("BO3")
    return {
        "key": "bo3", "label": "BO3", "colour": "#34105F",
        "background": [],
        "foreground": [("#21E6FF", shift(name, -1.4, -1.1), "union"),
                       ("#FF2FB4", shift(name, 1.4, 1.1), "union"),
                       ("#FFFFFF", name, "union")],
        "monochrome": [("#FFFFFFFF", name, "union")],
        "about": "BO3: the name with a cyan and a magenta neon edge, on violet",
    }






# Where each icon goes: main is Modern Warfare 2's (the mw2, campaign and
# multiplayer flavours); mw3's is the mw3mp flavour's too (its res folder).
ICONS = [
    ("mw3", modern("MW3", "#A3241C", "mw3")),
    ("main", modern("MW2", "#1C4F92", "mw2")),
    ("cod4", modern("CoD4", "#30353D", "cod4")),
    ("aw", icon_aw()),
    ("bo3", icon_bo3()),
]


def shade(colour, f):
    r, g, b = (int(colour[i:i + 2], 16) for i in (1, 3, 5))
    if f >= 0:
        r, g, b = (round(v + (255 - v) * f) for v in (r, g, b))
    else:
        r, g, b = (round(v * (1 + f)) for v in (r, g, b))
    return f"#{r:02X}{g:02X}{b:02X}"


def gradient(colour):
    """The background's light from the top: a little lighter there, darker below."""
    return shade(colour, 0.10), shade(colour, -0.28)


# ---- the drawables ----------------------------------------------------------

def path_data(polys):
    out = []
    for poly in polys:
        if _area(poly) < 0:
            poly = poly[::-1]
        out.append("M" + "L".join(f"{_n(x)},{_n(y)}" for x, y in poly) + "Z")
    return "".join(out)


def _n(v):
    return f"{v:.2f}".rstrip("0").rstrip(".")


def _area(poly):
    return sum(x0 * y1 - x1 * y0 for (x0, y0), (x1, y1) in zip(poly, poly[1:] + poly[:1])) / 2


def vector(comment, body, gradient_attr=False):
    ns = '\n    xmlns:aapt="http://schemas.android.com/aapt"' if gradient_attr else ""
    return (f'<?xml version="1.0" encoding="utf-8"?>\n<!-- {comment}\n     Written by tools/app_icons.py: '
            f'change the script and run it again, not this file. -->\n'
            f'<vector xmlns:android="http://schemas.android.com/apk/res/android"{ns}\n'
            '    android:width="108dp"\n    android:height="108dp"\n'
            '    android:viewportWidth="108"\n    android:viewportHeight="108">\n' + body + "</vector>\n")


def paths(layer):
    out = []
    for colour, polys, rule in layer:
        if rule == "ring":
            outer, inner = polys
            data = path_data([outer]) + path_data([inner[::-1] if _area(inner) > 0 else inner])
            out.append(f'    <path\n        android:fillType="evenOdd"\n        android:fillColor="{colour}"\n'
                       f'        android:pathData="{data}" />\n')
        else:
            out.append(f'    <path\n        android:fillColor="{colour}"\n        android:pathData="{path_data(polys)}" />\n')
    return "".join(out)


def write_drawables():
    for folder, icon in ICONS:
        directory = os.path.join(RES, folder, "res", "drawable")
        os.makedirs(directory, exist_ok=True)
        top, bottom = gradient(icon["colour"])
        background = (
            '    <path android:pathData="M0,0h108v108h-108z">\n'
            '        <aapt:attr name="android:fillColor">\n'
            '            <gradient\n                android:type="linear"\n'
            '                android:startX="54"\n                android:startY="0"\n'
            '                android:endX="54"\n                android:endY="108"\n'
            f'                android:startColor="{top}"\n                android:endColor="{bottom}" />\n'
            '        </aapt:attr>\n    </path>\n' + paths(icon["background"]))
        files = {
            "ic_launcher_background.xml": vector(f"{icon['label']}'s background: {icon['colour']}, lit from the top.",
                                                 background, gradient_attr=True),
            "ic_launcher_foreground.xml": vector(icon["about"] + ". Everything inside the 66 dp safe circle.",
                                                 paths(icon["foreground"])),
            "ic_launcher_monochrome.xml": vector(f"{icon['label']} in one colour, for Android 13's themed icons.",
                                                 paths(icon["monochrome"])),
        }
        for name, text in files.items():
            with open(os.path.join(directory, name), "w", newline="\n", encoding="utf-8") as f:
                f.write(text)
        print("wrote", os.path.relpath(directory, ROOT).replace(os.sep, "/"))


# ---- the preview ------------------------------------------------------------

def preview(path):
    from PIL import Image, ImageDraw, ImageFont

    ss = 4

    def colour_of(c):
        c = AMBER if c == ACCENT else c
        c = c.lstrip("#")
        if len(c) == 8:
            c = c[2:]
        return tuple(int(c[i:i + 2], 16) for i in (0, 2, 4)) + (255,)

    def draw_layer(im, layer, u, ox, oy, tint=None):
        for colour, polys, rule in layer:
            mask = Image.new("L", im.size, 0)
            d = ImageDraw.Draw(mask)
            pts = lambda poly: [((x - ox) * u, (y - oy) * u) for x, y in poly]
            if rule == "ring":
                d.polygon(pts(polys[0]), fill=255)
                d.polygon(pts(polys[1]), fill=0)
            else:
                for poly in polys:
                    d.polygon(pts(poly), fill=255)
            im.paste(Image.new("RGBA", im.size, tint or colour_of(colour)), (0, 0), mask)

    def render(icon, px, shape="circle", themed=False):
        """The icon as a launcher shows it: the middle 72 of 108, masked."""
        n = px * ss
        u = n / 72.0
        im = Image.new("RGBA", (n, n))
        if themed:
            im.paste((0xD8, 0xE6, 0xF5, 255), (0, 0, n, n))
            draw_layer(im, icon["monochrome"], u, 18, 18, tint=(0x1E, 0x3A, 0x5C, 255))
        else:
            top, bottom = (colour_of(c) for c in gradient(icon["colour"]))
            for y in range(n):
                f = (y / u + 18) / 108
                im.paste(tuple(round(a + (b - a) * f) for a, b in zip(top, bottom)), (0, y, n, y + 1))
            draw_layer(im, icon["background"], u, 18, 18)
            draw_layer(im, icon["foreground"], u, 18, 18)
        mask = Image.new("L", (n, n), 0)
        md = ImageDraw.Draw(mask)
        if shape == "circle":
            md.ellipse((0, 0, n - 1, n - 1), fill=255)
        elif shape == "squircle":
            k = 5.0
            md.polygon([(n / 2 + n / 2 * math.copysign(abs(math.cos(a)) ** (2 / k), math.cos(a)),
                         n / 2 + n / 2 * math.copysign(abs(math.sin(a)) ** (2 / k), math.sin(a)))
                        for a in (2 * math.pi * i / 360 for i in range(360))], fill=255)
        else:
            md.rounded_rectangle((0, 0, n - 1, n - 1), radius=int(n * 0.22), fill=255)
        out = Image.new("RGBA", (n, n), (0, 0, 0, 0))
        out.paste(im, (0, 0), mask)
        return out.resize((px, px), Image.LANCZOS)

    def font(size, bold=False):
        for name in (("segoeuib.ttf", "arialbd.ttf") if bold else ("segoeui.ttf", "arial.ttf")):
            try:
                return ImageFont.truetype(name, size)
            except OSError:
                pass
        return ImageFont.load_default()

    icons = [icon for _, icon in ICONS]
    labels = {icon["key"]: f"{icon['label']} Port" for icon in icons}
    width = 1500
    sheet = Image.new("RGBA", (width, 1800), (0xF2, 0xF2, 0xF0, 255))
    d = ImageDraw.Draw(sheet)
    d.text((60, 40), "Launcher icons and names: proposal", font=font(44, True), fill=(20, 20, 20))
    d.text((60, 100), "Original drawings and letters (tools/app_icons.py); no game artwork, logos or fonts.",
           font=font(24), fill=(80, 80, 80))

    # A home screen: four to a row, under a dark wallpaper, 60 dp at 2.75x.
    top = 160
    rows = (len(icons) + 3) // 4
    home_h = 120 + rows * 290
    wall = Image.new("RGBA", (width - 120, home_h))
    for y in range(home_h):
        f = y / home_h
        wall.paste((round(28 + 30 * f), round(34 + 14 * f), round(52 + 20 * f), 255), (0, y, width - 120, y + 1))
    sheet.paste(wall, (60, top))
    cell = (width - 120) // 4
    for i, icon in enumerate(icons):
        cx = 60 + cell * (i % 4) + cell // 2
        cy = top + 70 + 290 * (i // 4)
        im = render(icon, 165)
        sheet.alpha_composite(im, (cx - 82, cy))
        label = labels[icon["key"]]
        f = font(34)
        w = d.textlength(label, font=f)
        d.text((cx - w / 2 + 2, cy + 182), label, font=f, fill=(0, 0, 0, 160))
        d.text((cx - w / 2, cy + 180), label, font=f, fill=(255, 255, 255))

    # Each at 48 dp: as on a 3x phone (144 px) and at 1x (48 px), in three masks.
    y = top + home_h + 50
    d.text((60, y), "Each at 48 dp: 144 px (3x screen) in the circle, rounded square and squircle masks, "
           "48 px (1x), and themed (Android 13)", font=font(24, True), fill=(20, 20, 20))
    y += 50
    step = (width - 120) // len(icons)
    for i, icon in enumerate(icons):
        x = 60 + step * i + (step - 144) // 2
        sheet.alpha_composite(render(icon, 144, "circle"), (x, y))
        sheet.alpha_composite(render(icon, 144, "rounded"), (x, y + 170))
        sheet.alpha_composite(render(icon, 144, "squircle"), (x, y + 340))
        sheet.alpha_composite(render(icon, 48, "circle"), (x + 48, y + 510))
        sheet.alpha_composite(render(icon, 144, "circle", themed=True), (x, y + 590))
        label = labels[icon["key"]]
        f = font(24)
        w = d.textlength(label, font=f)
        d.text((x + 72 - w / 2, y + 750), label, font=f, fill=(30, 30, 30))
    sheet = sheet.crop((0, 0, width, y + 810))
    os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
    sheet.convert("RGB").save(path)
    print("wrote", path)


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--preview", help="also draw the sheet of all icons into this PNG")
    parser.add_argument("--no-write", action="store_true", help="draw the preview only")
    args = parser.parse_args()
    if not args.no_write:
        write_drawables()
    if args.preview:
        preview(args.preview)


if __name__ == "__main__":
    main()
