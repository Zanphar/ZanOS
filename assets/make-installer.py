#!/usr/bin/env python3
"""Make the Calamares installer pictures for ZanOS.

The pictures use the same dark aurora field and logo as the boot screen, so
the installer looks like ZanOS and not like Debian.

Run:
    python3 assets/make-installer.py

It writes installer-welcome.png and installer-slide-1.png to
installer-slide-3.png next to this script.
"""
import math
import os

from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

W, H = 1920, 1080
HERE = os.path.dirname(os.path.abspath(__file__))

FONT_BOLD = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
FONT_PLAIN = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"

WHITE = (255, 255, 255)
GREY = (184, 179, 201)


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
    points = []
    for x in range(-200, W + 200, 18):
        t = (x + 200) / (W + 400)
        y = y_start + y_swing * math.sin(t * math.pi * 1.35 + phase)
        points.append((x, y))
    return points


def vignette(strength=0.9):
    edge = Image.new("L", (W, H), 0)
    ImageDraw.Draw(edge).ellipse(
        [-W * 0.25, -H * 0.45, W * 1.25, H * 1.45], fill=255)
    edge = edge.filter(ImageFilter.GaussianBlur(260))
    dark = Image.new("RGB", (W, H), (0, 0, 0))
    return Image.composite(dark, Image.new("RGB", (W, H), (255, 255, 255)),
                           Image.eval(edge, lambda v: int((255 - v) * strength)))


def background():
    img = vertical_gradient((W, H), (7, 7, 15), (26, 18, 40))
    cool = band(aurora_path(430, 120, -0.6), (16, 190, 200), (30, 90, 220),
                185, 165)
    warm = band(aurora_path(600, 110, 1.4), (110, 60, 220), (232, 70, 200),
                175, 175)
    img = ImageChops.screen(img, cool)
    img = ImageChops.screen(img, warm)
    glow = Image.new("RGB", (W, H), (0, 0, 0))
    ImageDraw.Draw(glow).ellipse(
        [W * 0.24, H * 0.46, W * 0.76, H * 0.82], fill=(18, 12, 34))
    img = ImageChops.screen(img, glow.filter(ImageFilter.GaussianBlur(270)))
    return ImageChops.multiply(img, vignette())


def logo(img, y0, size=220):
    x0 = (W - size) // 2
    face = vertical_gradient((size, size), (72, 216, 222), (226, 106, 224))
    mask = Image.new("L", (size, size), 0)
    ImageDraw.Draw(mask).rounded_rectangle([0, 0, size - 1, size - 1],
                                           radius=int(size * 0.236), fill=255)
    img.paste(face, (x0, y0), mask)
    zfont = ImageFont.truetype(FONT_BOLD, int(size * 0.68))
    draw = ImageDraw.Draw(img)
    box = draw.textbbox((0, 0), "Z", font=zfont)
    zw, zh = box[2] - box[0], box[3] - box[1]
    draw.text((x0 + (size - zw) / 2 - box[0], y0 + (size - zh) / 2 - box[1]),
              "Z", font=zfont, fill=WHITE)


def line(img, y, half=180, colour=(139, 133, 158)):
    draw = ImageDraw.Draw(img)
    draw.rectangle([(W - 2 * half) // 2, y, (W + 2 * half) // 2, y + 3],
                   fill=colour)


def text(img, value, font_path, size, y, fill=WHITE):
    draw = ImageDraw.Draw(img)
    font = ImageFont.truetype(font_path, size)
    box = draw.textbbox((0, 0), value, font=font)
    draw.text(((W - (box[2] - box[0])) / 2 - box[0], y), value,
              font=font, fill=fill)


def welcome():
    img = background()
    logo(img, 250)
    text(img, "ZanOS", FONT_BOLD, 132, 540)
    text(img, "ZanOS 1.1 (Northern Lights)", FONT_PLAIN, 46, 710, GREY)
    line(img, 790)
    img.save(os.path.join(HERE, "installer-welcome.png"), "PNG")


def slide_install():
    img = background()
    logo(img, 170, 190)
    text(img, "ZanOS is being installed.", FONT_BOLD, 86, 440)
    text(img, "This takes a few minutes.", FONT_PLAIN, 46, 570, GREY)
    line(img, 660)
    img.save(os.path.join(HERE, "installer-slide-1.png"), "PNG")


def slide_desktop():
    img = background()
    shot = Image.open(os.path.join(HERE, "..", "shots", "zanos-desktop.png"))
    shot = shot.convert("RGB")
    width = 960
    shot = shot.resize((width, int(shot.height * width / shot.width)),
                       Image.LANCZOS)
    x0 = (W - shot.width) // 2
    y0 = 250
    frame = ImageDraw.Draw(img)
    frame.rounded_rectangle(
        [x0 - 10, y0 - 10, x0 + shot.width + 10, y0 + shot.height + 10],
        radius=14, fill=(16, 14, 26), outline=(90, 84, 110), width=3)
    img.paste(shot, (x0, y0))
    text(img, "This is the ZanOS desktop.", FONT_BOLD, 58, 105)
    img.save(os.path.join(HERE, "installer-slide-2.png"), "PNG")


def slide_done():
    img = background()
    logo(img, 250)
    text(img, "All your programs are on the disk.", FONT_BOLD, 78, 550)
    text(img, "Remove the stick, then restart.", FONT_PLAIN, 46, 670, GREY)
    line(img, 760)
    img.save(os.path.join(HERE, "installer-slide-3.png"), "PNG")


if __name__ == "__main__":
    welcome()
    slide_install()
    slide_desktop()
    slide_done()
    print("wrote installer pictures to", HERE)
