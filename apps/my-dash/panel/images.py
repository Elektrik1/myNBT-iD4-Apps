# SPDX-License-Identifier: GPL-3.0-only
# every image of the Petrol Dashboard page, in the order of its ids
import math
import xml.etree.ElementTree as ET

from PIL import Image, ImageDraw

from art import COLD, WATER_HIGH, WATER_LOW, bars, markers, numerals, picture, pitch, segments, value_and_unit
from art import air_bar, warmth, water_targets
from draw import GRAY, LIGHT, RED, SCALE, WHITE, font, label
from icons import buttons, drive_icons, flap_icons

OIL_HOT, COOLANT_HOT, GEARBOX_HOT, AIR_HOT = 151, 118, 121, 65  # the Temperatures app's limits
# left edges in the bottom row; tank, consumption and range share one block over the fuel bar
CABIN, FUEL, FUEL_END, USE, USE_SPLIT, BATTERY = 134, 244, 790, 446, 366, 820
CABIN_LOW, CABIN_HIGH, VOLTS_LOW, VOLTS_HIGH = -30, 90, 90, 160  # volts in tenths


# a manual gearbox reports no temperature: charge air takes its place, and the cabin that of charge air
def words(split, manual=False):
    im = Image.new("RGBA", (690 if split else 1024, 374))
    d = ImageDraw.Draw(im)

    def text(x, y, s, size, color=GRAY, anchor="ls"):
        d.text((x, y), s, color, font=font(size), anchor=anchor)
    label(im, "BOOST", 18, 28, 20, 3)
    text(142, 82, "bar", 22)
    edge = 672 if split else 1006
    text(edge - 48, 32, "target", 22, anchor="rs")
    x0, w = (270, 400) if split else (270, 736)
    for v in (0, .25, .5, .75, 1):
        text(x0 + v * (w - 4), 100, "%g" % v, 18, SCALE, "ms")
    for name, x, y in (("RAIL bar", 18, 144), ("LAMBDA", *((18, 196) if split else (356, 144))),
                       ("OIL PRESSURE bar", 356 if split else 694, 144)):
        label(im, name, x, y, 17, 2)
        if not name.startswith("OIL"):
            text(x + 200, y, "target", 18, anchor="rs")
    y = 268 if split else 246
    if not split:
        d.line([18, 186, 1006, 186], fill="#2a313b")
    for i, name in enumerate(("OIL", "COOLANT", "CHARGE AIR" if manual else "GEARBOX")):
        x = 18 + i * (226 if split else 338)
        label(im, name, x, y, 17, 2)
        text(x + (206 if split else 310), y, "°C", 20, anchor="rs")
        if name == "COOLANT" and not split:
            text(x + 154, y, "target", 18, anchor="rs")
    end = 672 if split else FUEL_END
    small = (("CABIN", 18),) if manual else (("CHARGE AIR", 18), ("CABIN", CABIN))
    for name, x in (*small, ("TANK", FUEL), ("RANGE", end - 54),
                    ("CONSUMPTION", USE_SPLIT if split else USE), ("BATTERY", BATTERY)):
        if x < im.width:
            label(im, name, x, 306, 17, 2)
    text(end, 352, "km", 20, anchor="rs")
    if not split:  # behind the widest voltage, once instead of in every image
        text(912 + math.ceil(font(44, "Bold").getlength("14.4")) + 6, 352, "V", 20)
    return im


def pack(g):
    p44, dot44 = pitch(44), 9
    g.pack("BACKDROP", [words(False)])
    g.pack("SPLIT", [words(True)])
    g.pack("WHITE70", numerals(70, WHITE))
    g.pack("WHITE70_DOT", numerals(70, WHITE, 14))
    g.pack("GRAY22", numerals(22, GRAY))
    g.pack("GRAY22_DOT", numerals(22, GRAY, 5))
    g.pack("WHITE32", numerals(32, WHITE))
    g.pack("WHITE32_DOT", numerals(32, WHITE, 7))
    g.pack("GRAY18", numerals(18, GRAY))
    g.pack("GRAY18_DOT", numerals(18, GRAY, 4))
    g.pack("WHITE44", numerals(44, WHITE))
    g.pack("BLUE44", numerals(44, COLD))
    g.pack("RED44", numerals(44, RED))
    g.pack("BOOST_BAR", bars(736, 20, 40, [LIGHT] * 40))
    g.pack("BOOST_MARK", markers(736, 30))
    g.pack("BOOST_BAR_SPLIT", bars(400, 20, 20, [LIGHT] * 20))
    g.pack("BOOST_MARK_SPLIT", markers(400, 30, 50))
    g.pack("SLIM_BAR", bars(312, 9, 24, [LIGHT] * 24))
    g.pack("SLIM_MARK", markers(312, 19, 50))
    # the lambda target's first two digits: 0.0 to 1.9, then a blank
    p18 = pitch(18)
    tenths = [f"{v / 10:.1f}" for v in range(20)] + [""]
    g.pack("LAMBDA_TENTHS", [picture(2 * p18 + 4, 20, text, 2 * p18 + 4, 14, 18, GRAY, "rs") for text in tenths])
    for name, hot in (("OIL", OIL_HOT), ("COOLANT", COOLANT_HOT), ("GEARBOX", GEARBOX_HOT)):
        g.pack(name + "_BAR", warmth(hot))
        g.names.append((name + "_HOT", hot))
    # a 60 litre tank with the reserve in red
    g.pack("TANK_BAR", bars(FUEL_END - FUEL, 8, 30, [RED] * 4 + [LIGHT] * 26))
    # 0-9 plain, 0-9 with the point, minus, blank, 0-9 as tens, all as wide as a digit with its point
    pt = p44 + dot44
    plain = [picture(pt, 46, c, p44 / 2, 40, 44, WHITE, "ms") for c in "0123456789"]
    dotted = [im.crop((0, 0, pt, 46)) for im in list(numerals(44, WHITE, dot44))[:10]]
    g.pack("TENTHS", plain + dotted + [picture(pt, 46, c, p44 / 2, 40, 44, WHITE, "ms") for c in "− "]
           # tens, right against the digit that follows
           + [picture(pt, 46, c, p44 / 2 + dot44, 40, 44, WHITE, "ms") for c in "0123456789"])
    g.pack("USE_UNIT", [picture(150, 46, t, x, 40, 20, GRAY, "ls", "Medium") for t in ("L/100", "L/h")
                        for x in (p44 + 6, 2 * pt - dot44 + 5, 3 * pt - dot44 + 5)])
    g.pack("TANK", [value_and_unit(str(v), "L") for v in range(71)] + [value_and_unit("−", "L")])
    g.pack("PERCENT", [value_and_unit(str(v), "%") for v in range(101)] + [value_and_unit("−", "%")])
    g.pack("CABINS", [value_and_unit(str(v).replace("-", "−"), "°C") for v in range(CABIN_LOW, CABIN_HIGH + 1)] +
           [value_and_unit("−", "°C")])
    g.pack("VOLTS", [value_and_unit("%.1f" % (v / 10), "", 100) for v in range(VOLTS_LOW, VOLTS_HIGH + 1)] +
           [value_and_unit("−", "", 100)])
    g.pack("DRIVE", drive_icons())
    g.pack("FLAP", flap_icons())
    g.pack("BUTTONS", buttons())
    for model in (28, 29, 27):
        ET.SubElement(g.tree.find(".//models"), "imageIdModel", id=str(model),
                      imageId=str(g.BUTTONS + (model - 28) % 3))
    g.pack("PEAK", segments(736, 20, 40))
    g.pack("WATER_TARGET", water_targets())
    g.pack("BACKDROP_MANUAL", [words(False, True)])
    g.pack("SPLIT_MANUAL", [words(True, True)])
    g.pack("AIR_BAR", air_bar(AIR_HOT))
    g.names.append(("AIR_HOT", AIR_HOT))
    g.pack("NO_CABIN", [value_and_unit("", "")])
