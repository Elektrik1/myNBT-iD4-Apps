# SPDX-License-Identifier: GPL-3.0-only
# the drive and flap symbols with their words, and the three buttons
from PIL import Image, ImageDraw

from draw import GRAY, LIGHT, RED, WHITE, font

DIM = "#59636f"


# text behind a symbol; an arrow marks a setting that is on its way
def caption(im, x, text, color):
    size = 22
    while x + font(size, "Bold").getlength(text) > im.width:
        size -= 1
    ImageDraw.Draw(im).text((x, 25), text, color, font=font(size, "Bold"), anchor="ls")
    return im


# four wheels with their shafts, the driven ones lit: unknown, the three modes, the three on their way, three faults
def drive_icons():
    for state, text, color in ((None, "xDrive", GRAY), (0, "4WD", LIGHT), (1, "2WD", RED), (2, "SPORT", WHITE),
                               (None, "→ 4WD", WHITE), (None, "→ 2WD", WHITE), (None, "→ SPORT", WHITE),
                               (None, "FAILED", RED), (None, "ENGINE OFF", RED), (None, "NOT SET UP", GRAY)):
        im = Image.new("RGBA", (150 * 4, 34 * 4))
        d = ImageDraw.Draw(im)
        front = LIGHT if state in (0, 2) else DIM
        rear = DIM if state is None else LIGHT if state == 0 else WHITE

        def box(x0, y0, x1, y1, color):
            d.rectangle([x0 * 4, y0 * 4, x1 * 4 - 1, y1 * 4 - 1], fill=color)
        for x, c in ((0, front), (33, rear)):  # the front axle on the left
            box(x, 3, x + 13, 10, c)
            box(x, 24, x + 13, 31, c)
            box(x + 5, 10, x + 8, 24, c)
        box(8, 15, 38, 19, front)
        if state == 1:  # the shaft to the front axle is cut
            box(8, 15, 38, 19, (0, 0, 0, 0))
            box(24, 15, 38, 19, WHITE)
        yield caption(im.resize((150, 34), Image.Resampling.BOX), 56, text, color)


# the tail pipe from behind with its flap: across it when closed, edge-on when open. Measured, forced, on their
# way, two faults
def flap_icons():
    for state, text, color in ((None, "FLAP", GRAY), (True, "FLAP OPEN", LIGHT), (False, "FLAP CLOSED", GRAY),
                               (True, "FORCED OPEN", WHITE), (False, "FORCED SHUT", WHITE),
                               (None, "→ AUTO", WHITE), (None, "→ OPEN", WHITE), (None, "→ CLOSED", WHITE),
                               (None, "FAILED", RED), (None, "NOT SET UP", GRAY)):
        im = Image.new("RGBA", (170 * 4, 34 * 4))
        d = ImageDraw.Draw(im)
        pipe = DIM if state is None else color
        d.ellipse([2 * 4, 3 * 4, 30 * 4, 31 * 4], outline=pipe, width=12)
        if state is False:
            d.ellipse([7 * 4, 8 * 4, 25 * 4, 26 * 4], fill=pipe)
        elif state:
            d.rectangle([6 * 4, 15 * 4, 26 * 4, 19 * 4 - 1], fill=pipe)
        yield caption(im.resize((170, 34), Image.Resampling.BOX), 40, text, color)


# the buttons under iDrive's flag: the exhaust flap, the drive and the engine map
def buttons():
    for kind in ("flap", "drive", "map"):
        im = Image.new("RGBA", (52 * 8, 52 * 8))
        d = ImageDraw.Draw(im)

        def box(x0, y0, x1, y1):
            d.rectangle([x0 * 8, y0 * 8, x1 * 8 - 1, y1 * 8 - 1], fill=WHITE)
        if kind == "flap":
            d.ellipse([8 * 8, 8 * 8, 44 * 8, 44 * 8], outline=WHITE, width=32)
            d.polygon([(x * 8, y * 8) for x, y in ((15, 33), (18, 36), (37, 19), (34, 16))], fill=WHITE)
        elif kind == "map":  # a pile of maps over the word that nothing is behind it yet
            d.text((26 * 8, 51 * 8), "TBD", WHITE, font=font(17 * 8, "Bold"), anchor="ms")
            for y in (22, 16, 10):
                d.polygon([(x * 8, (y + v) * 8) for x, v in ((26, -8), (45, 2), (26, 12), (7, 2))],
                          fill=WHITE if y == 10 else (0, 0, 0, 0))
                fold = [(x * 8, (y + v) * 8) for x, v in ((7, 2), (26, 12), (45, 2))]
                d.line(fold, fill=WHITE, width=28, joint="curve")
        else:  # seen from above, the front axle on top
            for y in (7, 32):
                box(9, y, 16, y + 13)
                box(36, y, 43, y + 13)
                box(16, y + 5, 36, y + 8)
            box(24, 13, 28, 39)
            d.ellipse([20 * 8, 20 * 8, 32 * 8, 32 * 8], fill=WHITE)
        yield im.resize((52, 52), Image.Resampling.BOX)
