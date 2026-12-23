#!/usr/bin/env python3
"""Make the ZanOS boot screen picture (boot-splash.png).

The picture is used by the Plymouth theme: soft aurora bands over a dark
field, the ZanOS logo, the name and the version.

Run:
    python3 assets/make-splash.py [output.png]

The default output is boot-splash.png next to this script.
"""
import os
import sys

from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

W, H = 1920, 1080
HERE = os.path.dirname(os.path.abspath(__file__))
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, "boot-splash.png")

FONT_BOLD = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
FONT_PLAIN = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"


def lerp(a, b, t):
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))


def vertical_gradient(size, top, bottom):
    w, h = size
    column = Image.new("RGB", (1, h))
    draw = ImageDraw.Draw(column)
    for y in range(h):
        draw.point((0, y), lerp(top, bottom, y / (h - 1)))
    return column.resize((w, h))


def band(path, start_colour, end_colour, height, blur):
    """A soft band of colour along a path of (x, y) points."""
    layer = Image.new("RGB", (W, H), (0, 0, 0))
    draw = ImageDraw.Draw(layer)
    steps = len(path)
    for i, (x, y) in enumerate(path):
        colour = lerp(start_colour, end_colour, i / max(steps - 1, 1))
        hh = height
        draw.ellipse([x - hh * 1.6, y - hh * 0.5, x + hh * 1.6, y + hh * 0.5],
                     fill=colour)
    return layer.filter(ImageFilter.GaussianBlur(blur))


def aurora_path(y_start, y_swing, phase):
    import math
    points = []
    for x in range(-200, W + 200, 18):
        t = (x + 200) / (W + 400)
        y = y_start + y_swing * math.sin(t * math.pi * 1.35 + phase)
        points.append((x, y))
    return points


def vignette(strength=0.75):
    mask = Image.new("L", (W, H), 255)
    draw = ImageDraw.Draw(mask)
    # Darken the corners: draw a big soft white ellipse and blur its edge.
    edge = Image.new("L", (W, H), 0)
    ImageDraw.Draw(edge).ellipse(
        [-W * 0.25, -H * 0.45, W * 1.25, H * 1.45], fill=255)
    edge = edge.filter(ImageFilter.GaussianBlur(260))
    mask = ImageChops.multiply(mask, edge)
    dark = Image.new("RGB", (W, H), (0, 0, 0))
    return Image.composite(dark, Image.new("RGB", (W, H), (255, 255, 255)),
                           Image.eval(mask, lambda v: int((255 - v) * strength)))


def main():
    # Dark violet field.
    img = vertical_gradient((W, H), (7, 7, 15), (26, 18, 40))

    # Two wide aurora bands, one cool and one warm, added as light.
    cool = band(aurora_path(430, 120, -0.6), (16, 190, 200), (30, 90, 220),
                185, 165)
    warm = band(aurora_path(600, 110, 1.4), (110, 60, 220), (232, 70, 200),
                175, 175)
    img = ImageChops.screen(img, cool)
    img = ImageChops.screen(img, warm)

    # A dim wash across the middle, so the text sits on a soft glow.
    glow = Image.new("RGB", (W, H), (0, 0, 0))
    ImageDraw.Draw(glow).ellipse(
        [W * 0.24, H * 0.46, W * 0.76, H * 0.82], fill=(18, 12, 34))
    img = ImageChops.screen(img, glow.filter(ImageFilter.GaussianBlur(270)))

    img = ImageChops.multiply(img, vignette(0.9))

    # Logo: a rounded square with a cyan to pink face.
    size = 220
    x0 = (W - size) // 2
    y0 = 288
    face = vertical_gradient((size, size), (72, 216, 222), (226, 106, 224))
    mask = Image.new("L", (size, size), 0)
    ImageDraw.Draw(mask).rounded_rectangle([0, 0, size - 1, size - 1],
                                           radius=52, fill=255)
    img.paste(face, (x0, y0), mask)

    # White Z on the logo.
    zfont = ImageFont.truetype(FONT_BOLD, 150)
    draw = ImageDraw.Draw(img)
    box = draw.textbbox((0, 0), "Z", font=zfont)
    zw, zh = box[2] - box[0], box[3] - box[1]
    draw.text((x0 + (size - zw) / 2 - box[0], y0 + (size - zh) / 2 - box[1]),
              "Z", font=zfont, fill=(255, 255, 255))

    # Name and version.
    name_font = ImageFont.truetype(FONT_BOLD, 132)
    name = "ZanOS"
    box = draw.textbbox((0, 0), name, font=name_font)
    draw.text(((W - (box[2] - box[0])) / 2 - box[0], 580), name,
              font=name_font, fill=(255, 255, 255))

    small = ImageFont.truetype(FONT_PLAIN, 46)
    sub = "ZanOS 1.1 (Northern Lights)"
    box = draw.textbbox((0, 0), sub, font=small)
    draw.text(((W - (box[2] - box[0])) / 2 - box[0], 748), sub,
              font=small, fill=(184, 179, 201))

    # Thin line under the text, like a progress track.
    draw.rectangle([(W - 360) // 2, 818, (W + 360) // 2, 821],
                   fill=(139, 133, 158))

    img.save(OUT, "PNG")
    print("wrote", OUT, img.size)


if __name__ == "__main__":
    main()
