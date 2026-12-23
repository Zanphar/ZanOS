#!/usr/bin/env python3
"""Make the ZanOS small pictures: the logo and the app-grid icon.

- zanos-logo.png  the ZanOS logo: a rounded square, cyan to magenta, white Z.
- zanos-apps.png  a 3 by 3 grid of light squares, used as a menu icon.

Run:
    python3 assets/make-art.py

Both files are written next to this script.
"""
import os

from PIL import Image, ImageDraw, ImageFont

SIZE = 256
SS = 4  # draw four times as large, then shrink, so the edges are smooth
HERE = os.path.dirname(os.path.abspath(__file__))
FONT_BOLD = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"

LOGO_TOP = (40, 190, 200)
LOGO_BOTTOM = (230, 80, 255)
APPS_COLOUR = (235, 235, 240)
Z_ALPHA = 235
APPS_ALPHA = 235
Z_HEIGHT = 112  # of the drawn letter, in the finished 256 px picture
Z_WIDTH = 101  # the white part measures about 111 by 89 after the edge cut
Z_TOP = -4  # the old letter sits a little above the middle


def lerp(a, b, t):
    return tuple(int(round(a[i] + (b[i] - a[i]) * t)) for i in range(3))


def gradient_square(size, top, bottom):
    """A square picture with a top to bottom colour change."""
    column = Image.new("RGB", (1, size))
    draw = ImageDraw.Draw(column)
    for y in range(size):
        draw.point((0, y), lerp(top, bottom, y / (size - 1)))
    return column.resize((size, size))


def flat_alpha(img, alpha, under=None):
    """Clear or opaque only, the way the old pictures were drawn."""
    px = img.load()
    up = under.load() if under is not None else None
    for y in range(SIZE):
        for x in range(SIZE):
            r, g, b, a = px[x, y]
            if a < 128:
                r, g, b = up[x, y] if up is not None else (r, g, b)
                px[x, y] = (r, g, b, 0)
            else:
                px[x, y] = (r, g, b, alpha)
    return img


def logo():
    big = SIZE * SS
    face = gradient_square(big, LOGO_TOP, LOGO_BOTTOM)

    mask = Image.new("L", (big, big), 0)
    ImageDraw.Draw(mask).rounded_rectangle([0, 0, big - 1, big - 1],
                                           radius=50 * SS, fill=255)

    img = Image.new("RGBA", (big, big), (0, 0, 0, 0))
    img.paste(face, (0, 0), mask)

    # White Z, the size it has in the old picture.
    draw = ImageDraw.Draw(img)
    want_h, want_w = Z_HEIGHT * SS, Z_WIDTH * SS
    font_size = 10
    while True:
        font = ImageFont.truetype(FONT_BOLD, font_size)
        box = draw.textbbox((0, 0), "Z", font=font)
        if (box[3] - box[1]) >= want_h:
            break
        font_size += 1
    w, h = box[2] - box[0], box[3] - box[1]
    z = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    ImageDraw.Draw(z).text((-box[0], -box[1]), "Z", font=font,
                           fill=(255, 255, 255, 255))
    z = z.resize((want_w, want_h), Image.LANCZOS)
    img.alpha_composite(z, ((big - want_w) // 2,
                            (big - want_h) // 2 + Z_TOP * SS))

    img = flat_alpha(img.resize((SIZE, SIZE), Image.LANCZOS), 255,
                     gradient_square(SIZE, LOGO_TOP, LOGO_BOTTOM))
    px = img.load()
    for y in range(SIZE):
        for x in range(SIZE):
            r, g, b, a = px[x, y]
            if a and r > 250 and g > 250 and b > 250:
                px[x, y] = (255, 255, 255, Z_ALPHA)
    return img


def apps():
    big = SIZE * SS
    margin, side, gap, radius = 34, 51, 18, 12
    img = Image.new("RGBA", (big, big), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)
    for row in range(3):
        for col in range(3):
            x = (margin + col * (side + gap)) * SS
            y = (margin + row * (side + gap)) * SS
            draw.rounded_rectangle(
                [x, y, x + side * SS - 1, y + side * SS - 1],
                radius=radius * SS, fill=APPS_COLOUR + (255,))
    return flat_alpha(img.resize((SIZE, SIZE), Image.LANCZOS), APPS_ALPHA)


def main():
    for name, img in (("zanos-logo.png", logo()), ("zanos-apps.png", apps())):
        path = os.path.join(HERE, name)
        img.save(path, "PNG")
        print("wrote", path, img.size)


if __name__ == "__main__":
    main()
