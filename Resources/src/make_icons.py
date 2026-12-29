#!/usr/bin/env python3
"""Draw HikeAstray's icons: its map, with a path straying from the route.

Needs Pillow. Writes icon_60x60.png and icon_30x30.png to Resources/, in the
64 colours the watch can show.
"""
from pathlib import Path

from PIL import Image, ImageDraw

SCALE = 16                      # drawn large, then scaled down smoothly
MAP, RIM = (255, 255, 170), (0, 170, 170)
ROUTE, PATH, ARROW, EDGE = (0, 0, 255), (0, 170, 0), (255, 0, 0), (0, 0, 0)


def bezier(points, steps=60):
    (ax, ay), (bx, by), (cx, cy), (dx, dy) = points
    for i in range(steps + 1):
        t = i / steps
        u = 1 - t
        k = u * u * u, 3 * u * u * t, 3 * u * t * t, t * t * t
        yield (k[0] * ax + k[1] * bx + k[2] * cx + k[3] * dx,
               k[0] * ay + k[1] * by + k[2] * cy + k[3] * dy)


def icon(size):
    # Coordinates are for 60 x 60; the small icon has fatter lines.
    f = size * SCALE / 60
    fat = 1.25 if size < 40 else 1.0
    img = Image.new("RGBA", (size * SCALE,) * 2, (0, 0, 0, 0))
    d = ImageDraw.Draw(img)

    def disc(x, y, r, color):
        d.ellipse([(x - r) * f, (y - r) * f, (x + r) * f, (y + r) * f], fill=color)

    def line(points, width, color):
        for x, y in points:
            disc(x, y, width * fat / 2, color)

    disc(30, 30, 29, RIM)
    disc(30, 30, 29 - 3 * fat, MAP)

    line(bezier([(27, 52), (29, 38), (46, 34), (42, 10)], 400), 6.5, ROUTE)
    line(bezier([(27, 52), (29, 42), (19, 40), (19, 28)], 400), 4.5, PATH)

    def arrow(grow, color):
        x, y, w, h = 19, 20.5, 7.5 * fat ** 0.5 + grow, 9 * fat ** 0.5 + grow
        d.polygon([(px * f, py * f) for px, py in
                   ((x, y - h), (x + w, y + h * 0.8), (x, y + h * 0.45), (x - w, y + h * 0.8))], fill=color)

    arrow(2, EDGE)
    arrow(0, ARROW)

    img = img.convert("RGBa").resize((size, size), Image.LANCZOS).convert("RGBA")
    return img.point(lambda v: round(v / 85) * 85)


if __name__ == "__main__":
    out = Path(__file__).resolve().parent.parent
    for size in (60, 30):
        icon(size).save(out / f"icon_{size}x{size}.png")
