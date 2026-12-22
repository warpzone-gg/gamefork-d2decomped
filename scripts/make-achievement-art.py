#!/usr/bin/env python3
"""Draws the fork's own achievement icons (packaging/warpzone/art/<id>.png, 128x128).

Plain shapes and DejaVu Serif numerals only: no game art. Run again after adding an
achievement to packaging/warpzone/diablo2-couch.toml; the PNGs are committed.
"""
import math
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

S = 128
OUT = Path(sys.argv[1] if len(sys.argv) > 1 else Path(__file__).resolve().parent.parent / "packaging/warpzone/art")
DIFF = {  # rim, glow
    "normal": ((196, 152, 72), (90, 62, 24)),
    "nightmare": ((150, 178, 214), (40, 58, 92)),
    "hell": ((214, 64, 48), (96, 18, 14)),
}
ROMAN = ["I", "II", "III", "IV", "V"]


def font(size):
    # DejaVu (free licence) as found on Debian/Ubuntu; only the rendered shapes end up in the PNGs.
    for path in ("/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf", "/usr/share/fonts/TTF/DejaVuSerif-Bold.ttf"):
        if Path(path).exists():
            return ImageFont.truetype(path, size)
    sys.exit("DejaVuSerif-Bold.ttf not found")


def base(rim, glow):
    im = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    for r in range(60, 0, -1):  # radial glow
        t = r / 60
        c = tuple(int(glow[i] * (1 - t) + 14 * t) for i in range(3))
        d.ellipse((64 - r, 64 - r, 64 + r, 64 + r), fill=c + (255,))
    d.ellipse((4, 4, 123, 123), outline=rim + (255,), width=5)
    d.ellipse((12, 12, 115, 115), outline=tuple(v // 2 for v in rim) + (255,), width=2)
    return im, d


def text(d, s, size, fill, y=64):
    f = font(size)
    d.text((64, y), s, font=f, fill=fill, anchor="mm", stroke_width=2, stroke_fill=(10, 8, 6))


def act(n, diff):
    rim, glow = DIFF[diff]
    im, d = base(rim, glow)
    # a horned crest above the numeral
    d.polygon([(40, 34), (52, 46), (64, 30), (76, 46), (88, 34), (84, 52), (44, 52)], fill=rim)
    text(d, ROMAN[n - 1], 40, (240, 232, 214), y=76)
    return im


def level(n):
    im, d = base((120, 200, 120), (24, 70, 30))
    d.polygon([(64, 20), (76, 34), (52, 34)], fill=(140, 220, 140))  # arrow up
    text(d, str(n), 46 if n < 100 else 38, (236, 248, 230), y=74)
    return im


def first_quest():
    im, d = base((210, 190, 140), (70, 56, 30))
    d.rounded_rectangle((36, 34, 92, 94), radius=6, fill=(226, 208, 160), outline=(120, 96, 52), width=3)
    for y in (48, 60, 72):
        d.line((46, y, 82, y), fill=(120, 96, 52), width=3)
    d.ellipse((70, 76, 90, 96), fill=(170, 40, 30))  # seal
    return im


def figure(d, x, y, c, h=1.0):
    r = 7 * h
    d.ellipse((x - r, y - 22 * h - r, x + r, y - 22 * h + r), fill=c)
    d.polygon([(x - 10 * h, y + 18 * h), (x + 10 * h, y + 18 * h), (x + 6 * h, y - 12 * h), (x - 6 * h, y - 12 * h)], fill=c)


def side_by_side():
    im, d = base((200, 170, 90), (60, 40, 20))
    figure(d, 48, 70, (230, 210, 170))
    figure(d, 80, 70, (190, 200, 230))
    d.line((40, 98, 88, 98), fill=(200, 170, 90), width=3)
    return im


def full_couch():
    im, d = base((220, 120, 60), (80, 30, 14))
    cols = [(230, 210, 170), (190, 200, 230), (200, 230, 190), (230, 190, 200)]
    for i, c in enumerate(cols):
        figure(d, 34 + i * 20, 72, c, h=0.8)
    d.rounded_rectangle((24, 88, 104, 100), radius=4, fill=(120, 60, 40))
    return im


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    icons = {"first-quest": first_quest(), "side-by-side": side_by_side(), "full-couch": full_couch()}
    for diff in DIFF:
        for n in range(1, 6):
            icons[f"act{n}-{diff}"] = act(n, diff)
    for n in (10, 25, 50, 75, 99):
        icons[f"level-{n}"] = level(n)
    for name, im in icons.items():
        im.save(OUT / f"{name}.png", optimize=True)
    print(len(icons), "icons in", OUT)


if __name__ == "__main__":
    main()
