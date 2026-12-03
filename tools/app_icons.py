#!/usr/bin/env python3
"""The Android apps' launcher icons: the project's own emblem (a reticle ring
with ticks on gunmetal, lit from the upper left), one for each game. Each has
the game's colour on its ring, its background and its mark (the stencil bars,
chevrons or diamond the emblem always had, small above), and the game's short
name on a plate across the ring, in Oxanium ExtraBold (SIL OFL 1.1,
third_party/fonts). Nothing of the games' artwork, logos or fonts goes into
any of it.

    tools/app_icons.py                    writes the vector drawables
    tools/app_icons.py --preview out.png  and a sheet of all of them, as a
                                          home screen shows them and at 48 dp,
                                          beside the emblem they come from

Each layer is written where its flavour takes it from
(android/app/src/<flavour>/res/drawable: background, foreground and the
monochrome layer of Android 13's themed icons); main's is Modern Warfare 2's,
which the campaign and multiplayer flavours use too. Edit this script, not
them. The name under each icon is build.gradle.kts's app_name ("MW3 Port").
Needs fontTools; the preview needs Pillow and numpy.
"""
import argparse
import math
import os

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
RES = os.path.join(ROOT, "android", "app", "src")
FONT = os.path.join(ROOT, "third_party", "fonts", "Oxanium-wght.ttf")

# The adaptive icon's canvas: 108 units, of which a launcher shows the middle
# 72 and every mask keeps the circle of radius 33 around the centre.
C = 54.0
ACCENT = "@color/icon_accent"   # Modern Warfare 3's ring: amber, the mw3mp flavour's green
MW3_AMBER = "#E8A33D"           # what values/colors.xml gives icon_accent
GUNMETAL = ("#2A323C", "#0B0E12")

# ---- geometry ---------------------------------------------------------------
# A shape is a list of closed contours (lists of points). Contours are filled
# by the non-zero rule, so a hole runs the other way round from its outline.


def rect(x0, y0, x1, y1):
    return [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]


def area(poly):
    return sum(x0 * y1 - x1 * y0 for (x0, y0), (x1, y1) in zip(poly, poly[1:] + poly[:1])) / 2


def circle(r, cx=C, cy=C, steps=120, reverse=False):
    pts = [(cx + r * math.cos(2 * math.pi * i / steps), cy + r * math.sin(2 * math.pi * i / steps))
           for i in range(steps)]
    return pts[::-1] if reverse else pts


def band(r0, r1, a0, a1, steps=48):
    """An arc of a ring from angle a0 to a1 (degrees, anticlockwise, 90 at the top)."""
    angles = [math.radians(a0 + (a1 - a0) * i / steps) for i in range(steps + 1)]
    outer = [(C + r1 * math.cos(a), C - r1 * math.sin(a)) for a in angles]
    inner = [(C + r0 * math.cos(a), C - r0 * math.sin(a)) for a in reversed(angles)]
    return outer + inner


def chamfered(x0, y0, x1, y1, c):
    return [(x0 + c, y0), (x1 - c, y0), (x1, y0 + c), (x1, y1 - c), (x1 - c, y1), (x0 + c, y1),
            (x0, y1 - c), (x0, y0 + c)]


def shift(shape, dx, dy):
    return [[(x + dx, y + dy) for x, y in poly] for poly in shape]


def hexagon(r, cx=C, cy=C, reverse=False):
    """A pointy-top hexagon, its first vertex at the top (90 degrees)."""
    pts = [(cx + r * math.cos(math.radians(a)), cy - r * math.sin(math.radians(a)))
           for a in (90, 150, 210, 270, 330, 30)]
    return pts[::-1] if reverse else pts


def plus(cx, cy, arm, width):
    """A crosshair's plus: a horizontal and a vertical bar joined at the centre."""
    a, w, hw = arm, width, width / 2
    return [(cx - hw, cy - a), (cx + hw, cy - a), (cx + hw, cy - hw), (cx + a, cy - hw),
            (cx + a, cy + hw), (cx + hw, cy + hw), (cx + hw, cy + a), (cx - hw, cy + a),
            (cx - hw, cy + hw), (cx - a, cy + hw), (cx - a, cy - hw), (cx - hw, cy - hw)]


def diamond(r, cx=C, cy=C):
    """A rhombus on its point, for the crosshair's bullseye."""
    return [(cx, cy - r), (cx + r, cy), (cx, cy + r), (cx - r, cy)]


# ---- the name ---------------------------------------------------------------

_glyphs = None


def _font():
    global _glyphs
    if _glyphs is None:
        from fontTools.ttLib import TTFont
        from fontTools.varLib import instancer
        font = instancer.instantiateVariableFont(TTFont(FONT), {"wght": 800})
        _glyphs = (font.getGlyphSet(), font.getBestCmap(), font["OS/2"].sCapHeight)
    return _glyphs


def _outline(glyph_set, name):
    """A glyph's contours in font units, curves cut into short lines."""
    from fontTools.pens.basePen import BasePen

    class Flatten(BasePen):
        def __init__(self):
            super().__init__(glyph_set)
            self.contours, self.current = [], []

        def _moveTo(self, p):
            self.current = [p]

        def _lineTo(self, p):
            self.current.append(p)

        def _qCurveToOne(self, p1, p2):
            p0 = self.current[-1]
            for i in range(1, 9):
                t = i / 8
                self.current.append(tuple((1 - t) ** 2 * a + 2 * (1 - t) * t * b + t * t * c
                                          for a, b, c in zip(p0, p1, p2)))

        def _curveToOne(self, p1, p2, p3):
            p0 = self.current[-1]
            for i in range(1, 11):
                t = i / 10
                self.current.append(tuple((1 - t) ** 3 * a + 3 * (1 - t) ** 2 * t * b + 3 * (1 - t) * t * t * c
                                          + t ** 3 * d for a, b, c, d in zip(p0, p1, p2, p3)))

        def _closePath(self):
            if len(self.current) > 1 and math.dist(self.current[0], self.current[-1]) < 1e-6:
                self.current.pop()
            if len(self.current) > 2:
                self.contours.append(self.current)
            self.current = []

        _endPath = _closePath

    pen = Flatten()
    glyph_set[name].draw(pen)
    return pen.contours


def lettering(text, cx=C, cy=C, cap=15.0, max_width=51.0, tracking=30):
    """The text's contours, its capitals cap high (narrower than max_width) and centred on cx, cy."""
    glyph_set, cmap, cap_height = _font()
    contours, x = [], 0
    for ch in text:
        name = cmap[ord(ch)]
        contours += [[(px + x, py) for px, py in c] for c in _outline(glyph_set, name)]
        x += glyph_set[name].width + tracking
    left = min(px for c in contours for px, _ in c)
    right = max(px for c in contours for px, _ in c)
    scale = min(cap / cap_height, max_width / (right - left))
    mid = (left + right) / 2
    return [[(cx + (px - mid) * scale, cy + (cap_height / 2 - py) * scale) for px, py in c] for c in contours]


# ---- colour -----------------------------------------------------------------

def rgb(colour):
    colour = MW3_AMBER if colour == ACCENT else colour
    return tuple(int(colour[i:i + 2], 16) for i in (1, 3, 5))


def mix(a, b, f):
    return "#" + "".join(f"{round(x + (y - x) * f):02X}" for x, y in zip(rgb(a), rgb(b)))


def alpha(colour, a):
    return f"#{round(a * 255):02X}" + mix(colour, colour, 0)[1:]


def linear(y0, y1, *stops):
    return ("linear", C, y0, C, y1, stops)


def radial(cx, cy, r, *stops):
    return ("radial", cx, cy, r, stops)


# ---- the emblem -------------------------------------------------------------

RING_R, RING_W = 27.0, 3.2
HEX_R, HEX_W = 26.0, 3.4          # BO3's new emblem: a hexagonal shield ring
PLATE = (23.0, 43.5, 85.0, 64.5)            # the name's plate across the ring


def mark(kind):
    """The emblem's old mark, small, above the plate."""
    top, bottom = 32.8, 41.0
    if kind in (1, 2, 3):                      # stencil bars, each cut on a slant
        w, gap, slant = 3.0, 2.0, 1.5
        x = C - (kind * w + (kind - 1) * gap) / 2
        bars = []
        for i in range(kind):
            raise_ = 0.8 if kind == 3 and i == 1 else 0.0
            bars.append([(x, top + slant - raise_), (x + w, top - raise_), (x + w, bottom), (x, bottom)])
            x += w + gap
        return bars
    if kind == "chevron":                      # apex up
        return [[(C, top), (C + 6, bottom), (C + 3.4, bottom), (C, top + 3.6), (C - 3.4, bottom), (C - 6, bottom)]]
    if kind == "chevrons":                     # two, apex up
        return [[(C, top - 0.5 + dy), (C + 5.5, top + 3.3 + dy), (C + 5.5, top + 5.3 + dy), (C, top + 1.5 + dy),
                 (C - 5.5, top + 5.3 + dy), (C - 5.5, top + 3.3 + dy)] for dy in (0.0, 3.6)]
    if kind == "chevron-down":                 # apex down
        return [[(C - 6, top), (C - 3.4, top), (C, bottom - 3.6), (C + 3.4, top), (C + 6, top), (C, bottom)]]
    if kind == "diamond":
        return [[(C, top - 0.8), (C + 4.6, (top + bottom) / 2), (C, bottom + 0.8), (C - 4.6, (top + bottom) / 2)]]
    raise ValueError(kind)


def emblem(key, label, accent, ring, kind, about, cap=15.0):
    """One game's icon: its layers as lists of (fill, contours)."""
    # The ring, open where the plate crosses it, and its north and south ticks.
    gap = math.degrees(math.asin((C - PLATE[1] + 1.6) / RING_R))
    arcs = [band(RING_R - RING_W / 2, RING_R + RING_W / 2, gap, 180 - gap),
            band(RING_R - RING_W / 2, RING_R + RING_W / 2, 180 + gap, 360 - gap)]
    ticks = [rect(52.4, 22, 55.6, 31), rect(52.4, 77, 55.6, 86)]
    x0, y0, x1, y1 = PLATE
    plate = [chamfered(x0, y0, x1, y1, 3.0)]
    edges = [rect(x0 + 3.0, y0, x1 - 3.0, y0 + 0.9), rect(x0 + 3.0, y1 - 0.9, x1 - 3.0, y1)]
    caps = [rect(x0 + 1.0, 50.0, x0 + 2.8, 58.0), rect(x1 - 2.8, 50.0, x1 - 1.0, 58.0)]
    name = lettering(label, cap=cap)
    symbol = mark(kind)
    shine = linear(C - RING_R - 2, C + RING_R + 2, (0, "#66FFFFFF"), (0.5, "#00FFFFFF"), (1, "#73000000"))
    return {
        "key": key, "label": label, "accent": accent, "about": about,
        "background": [(radial(38, 34, 90, (0, mix(GUNMETAL[0], accent, 0.18)),
                               (1, mix(GUNMETAL[1], accent, 0.05))), [rect(0, 0, 108, 108)])],
        "foreground": [
            (radial(C, 50, RING_R, (0, alpha(accent, 0.20)), (1, alpha(accent, 0.0))), [circle(RING_R - 1.6)]),
            (ring, arcs + ticks),
            (shine, arcs),
            (ring, symbol),
            (linear(y0, y1, (0, "#F2161B21"), (1, "#F2050608")), plate),
            (ring, edges + caps),
            ("#A6000000", shift(name, 0, 0.9)),
            (linear(C - cap / 2, C + cap / 2, (0, "#FFFFFF"), (1, mix("#FFFFFF", accent, 0.32))), name),
        ],
        "monochrome": [("#FFFFFFFF", arcs + ticks + symbol + edges + caps + name)],
    }


def hex_emblem(key, label, accent, about):
    """BO3's new emblem: a hexagonal shield ring, a crosshair and a diamond
    bullseye, all in the game's colour on the same gunmetal. A bold, flat
    tactical mark with no plate and no name, drawn for the safe circle."""
    ring = [hexagon(HEX_R), hexagon(HEX_R - HEX_W, reverse=True)]
    cross = [plus(C, C, 12.5, 3.2)]
    bull = [diamond(10.0)]
    # The ring and the diamond are lit from above, as the family's emblem is.
    shine = linear(C - HEX_R, C + HEX_R, (0, "#66FFFFFF"), (0.5, "#00FFFFFF"), (1, "#73000000"))
    bull_shine = linear(C - 10.0, C + 10.0, (0, "#FFFFFF"), (1, mix("#FFFFFF", accent, 0.32)))
    return {
        "key": key, "label": label, "accent": accent, "about": about, "lettering": False,
        "background": [(radial(38, 34, 90, (0, mix(GUNMETAL[0], accent, 0.18)),
                               (1, mix(GUNMETAL[1], accent, 0.05))), [rect(0, 0, 108, 108)])],
        "foreground": [
            (accent, ring),
            (shine, ring),
            (accent, cross),
            (bull_shine, bull),
        ],
        "monochrome": [("#FFFFFFFF", ring + cross + bull)],
    }


def game(key, label, accent, kind, about, ring=None):
    return emblem(key, label, accent, ring or accent, kind, about)


# Where each icon goes: main is Modern Warfare 2's (the mw2, campaign and
# multiplayer flavours); mw3's is the mw3mp flavour's too (its res folder), so
# its ring takes icon_accent.
ICONS = [
    ("mw3", game("mw3", "MW3", MW3_AMBER, 3, "MW3: amber, the three stencil bars", ring=ACCENT)),
    ("main", game("mw2", "MW2", "#4F8FEA", 2, "MW2: blue, two stencil bars")),
    ("cod4", game("cod4", "CoD4", "#35C7C0", 1, "CoD4: teal, one stencil bar")),
    ("aw", game("aw", "AW", "#A98BFF", "chevron", "AW: violet, a chevron")),
    ("waw", game("waw", "WaW", "#A3BE4C", "chevrons", "WaW: olive, two chevrons")),
    ("bo1", game("bo1", "BO1", "#E5463B", "chevron-down", "BO1: red, a chevron pointing down")),
    ("ghosts", game("ghosts", "GH", "#9FB2C4", "chevrons", "Ghosts: slate, two chevrons")),
    ("bo3", hex_emblem("bo3", "BO3", "#FF4FB4", "BO3: magenta, a hexagonal shield with a diamond crosshair")),
]


def before():
    """The emblem every app had before: amber ring and ticks, three white bars."""
    ring = [circle(RING_R + RING_W / 2), circle(RING_R - RING_W / 2, reverse=True)]
    ticks = [rect(52.4, 22, 55.6, 31), rect(52.4, 77, 55.6, 86), rect(22, 52.4, 31, 55.6), rect(77, 52.4, 86, 55.6)]
    bars = [[(43, 45.5), (48, 43), (48, 64.5), (43, 64.5)], [(51.5, 43.5), (56.5, 41), (56.5, 64.5), (51.5, 64.5)],
            [(60, 45.5), (65, 43), (65, 64.5), (60, 64.5)]]
    return {"key": "before", "label": "before", "about": "",
            "background": [(radial(38, 34, 90, (0, GUNMETAL[0]), (1, GUNMETAL[1])), [rect(0, 0, 108, 108)])],
            "foreground": [(MW3_AMBER, [ring[0], ring[1]] + ticks), ("#ECEFF2", bars)],
            "monochrome": []}


# ---- the drawables ----------------------------------------------------------

def _n(v):
    return f"{v:.2f}".rstrip("0").rstrip(".")


def path_data(shape):
    return "".join("M" + "L".join(f"{_n(x)},{_n(y)}" for x, y in poly) + "Z" for poly in shape)


def path(fill, shape):
    data = path_data(shape)
    if isinstance(fill, str):
        return f'    <path\n        android:fillColor="{fill}"\n        android:pathData="{data}" />\n'
    if fill[0] == "linear":
        _, sx, sy, ex, ey, stops = fill
        head = (f'android:type="linear"\n                android:startX="{_n(sx)}"\n                android:startY="{_n(sy)}"\n'
                f'                android:endX="{_n(ex)}"\n                android:endY="{_n(ey)}"')
    else:
        _, cx, cy, r, stops = fill
        head = (f'android:type="radial"\n                android:centerX="{_n(cx)}"\n                android:centerY="{_n(cy)}"\n'
                f'                android:gradientRadius="{_n(r)}"')
    items = "".join(f'                <item android:offset="{_n(o)}" android:color="{c}" />\n' for o, c in stops)
    return (f'    <path android:pathData="{data}">\n        <aapt:attr name="android:fillColor">\n'
            f'            <gradient\n                {head}>\n{items}            </gradient>\n'
            '        </aapt:attr>\n    </path>\n')


def vector(comment, layer):
    gradients = any(not isinstance(fill, str) for fill, _ in layer)
    ns = '\n    xmlns:aapt="http://schemas.android.com/aapt"' if gradients else ""
    return (f'<?xml version="1.0" encoding="utf-8"?>\n<!-- {comment}\n     Written by tools/app_icons.py: '
            f'change the script and run it again, not this file. -->\n'
            f'<vector xmlns:android="http://schemas.android.com/apk/res/android"{ns}\n'
            '    android:width="108dp"\n    android:height="108dp"\n'
            '    android:viewportWidth="108"\n    android:viewportHeight="108">\n'
            + "".join(path(fill, shape) for fill, shape in layer) + "</vector>\n")


def write_drawables():
    for folder, icon in ICONS:
        directory = os.path.join(RES, folder, "res", "drawable")
        os.makedirs(directory, exist_ok=True)
        files = {
            "ic_launcher_background.xml": vector(f"{icon['label']}'s background: gunmetal in its colour, lit from "
                                                 "the upper left.", icon["background"]),
            "ic_launcher_foreground.xml": vector(
                ("The project's emblem for " + icon["about"] + " and the name on a plate across the ring "
                 "(Oxanium, SIL OFL 1.1). Everything inside the 66 dp safe circle.")
                if icon.get("lettering", True)
                else ("The project's emblem for " + icon["about"] + ". Everything inside the 66 dp safe circle."),
                icon["foreground"]),
            "ic_launcher_monochrome.xml": vector(f"{icon['label']}'s emblem in one colour, for Android 13's themed "
                                                 "icons.", icon["monochrome"]),
        }
        for name, text in files.items():
            with open(os.path.join(directory, name), "w", newline="\n", encoding="utf-8") as f:
                f.write(text)
        print("wrote", os.path.relpath(directory, ROOT).replace(os.sep, "/"))


# ---- the preview ------------------------------------------------------------

def preview(path_out):
    import numpy as np
    from PIL import Image, ImageDraw, ImageFont

    ss = 4

    def rgba(c):
        if c == ACCENT:
            c = MW3_AMBER
        c = c.lstrip("#")
        a = int(c[:2], 16) / 255 if len(c) == 8 else 1.0
        c = c[-6:]
        return np.array([int(c[i:i + 2], 16) / 255 for i in (0, 2, 4)] + [a])

    def paint(fill, xs, ys):
        """The fill's colour at every pixel, in icon units."""
        if isinstance(fill, str):
            return np.broadcast_to(rgba(fill), xs.shape + (4,))
        if fill[0] == "linear":
            _, sx, sy, ex, ey, stops = fill
            dx, dy = ex - sx, ey - sy
            t = ((xs - sx) * dx + (ys - sy) * dy) / (dx * dx + dy * dy)
        else:
            _, cx, cy, r, stops = fill
            t = np.hypot(xs - cx, ys - cy) / r
        t = np.clip(t, 0, 1)
        offsets = [o for o, _ in stops]
        colours = np.array([rgba(c) for _, c in stops])
        return np.stack([np.interp(t, offsets, colours[:, k]) for k in range(4)], axis=-1)

    def coverage(shape, n, u):
        winding = np.zeros((n, n), np.int16)
        for poly in shape:
            mask = Image.new("L", (n, n), 0)
            ImageDraw.Draw(mask).polygon([((x - 18) * u, (y - 18) * u) for x, y in poly], fill=1)
            winding += np.asarray(mask, np.int16) * (1 if area(poly) > 0 else -1)
        return (winding != 0).astype(np.float64)

    def render(icon, px, shape="circle", themed=False):
        n = px * ss
        u = n / 72.0
        ys, xs = np.mgrid[0:n, 0:n].astype(np.float64)
        xs, ys = xs / u + 18, ys / u + 18
        out = np.zeros((n, n, 3))
        if themed:
            out[:] = rgba("#D8E6F5")[:3]
            layers = [("#1E3A5C", s) for _, s in icon["monochrome"]]
        else:
            layers = icon["background"] + icon["foreground"]
        for fill, contours in layers:
            colour = paint(fill, xs, ys)
            a = colour[..., 3] * coverage(contours, n, u)
            out = out * (1 - a[..., None]) + colour[..., :3] * a[..., None]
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
        im = Image.fromarray((np.clip(out, 0, 1) * 255).round().astype(np.uint8), "RGB").convert("RGBA")
        im.putalpha(mask)
        return im.resize((px, px), Image.LANCZOS)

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
    sheet = Image.new("RGBA", (width, 2200), (0xF2, 0xF2, 0xF0, 255))
    d = ImageDraw.Draw(sheet)
    d.text((60, 40), "Launcher icons and names: proposal 2", font=font(44, True), fill=(20, 20, 20))
    d.text((60, 100), "The apps' own emblem, one for each game: its colour, its mark and its short name "
           "(Oxanium, SIL OFL 1.1). No game artwork, logos or fonts.", font=font(22), fill=(80, 80, 80))

    # A home screen: four to a row, under a dark wallpaper, 60 dp at 2.75x;
    # the emblem as it was first, for reference.
    top = 160
    rows = (len(icons) + 1 + 3) // 4
    home_h = 90 + rows * 290
    wall = Image.new("RGBA", (width - 120, home_h))
    for y in range(home_h):
        f = y / home_h
        wall.paste((round(28 + 30 * f), round(34 + 14 * f), round(52 + 20 * f), 255), (0, y, width - 120, y + 1))
    sheet.paste(wall, (60, top))
    cell = (width - 120) // 4
    entries = [(before(), "Before (all apps)")] + [(icon, labels[icon["key"]]) for icon in icons]
    for i, (icon, label) in enumerate(entries):
        cx = 60 + cell * (i % 4) + cell // 2
        cy = top + 55 + 290 * (i // 4)
        sheet.alpha_composite(render(icon, 165), (cx - 82, cy))
        f = font(34 if icon["key"] != "before" else 28)
        w = d.textlength(label, font=f)
        colour = (255, 255, 255) if icon["key"] != "before" else (190, 196, 205)
        d.text((cx - w / 2 + 2, cy + 182), label, font=f, fill=(0, 0, 0, 160))
        d.text((cx - w / 2, cy + 180), label, font=f, fill=colour)

    # Each at 48 dp: as on a 3x phone (144 px) and at 1x (48 px), in three masks, and themed.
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
    os.makedirs(os.path.dirname(os.path.abspath(path_out)), exist_ok=True)
    sheet.convert("RGB").save(path_out)
    print("wrote", path_out)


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
