# SPDX-License-Identifier: GPL-3.0-only
# four rows of a name and its value with a line between them, in the same place in both layouts
from pathlib import Path

from PIL import Image, ImageDraw

from classic_page import LEFT, ClassicPage

ROWS, NAME, VALUE = (72, 140, 208, 276), 40, 230
LINES = 620, 138


# as bright in the middle and fading at both ends as the lines of iDrive's lists
def lines():
    image = Image.new("RGBA", LINES)
    draw = ImageDraw.Draw(image)
    for x in range(LINES[0]):
        shine = min(1, 5 * min(x + 1, LINES[0] - x) / LINES[0])
        for y in range(0, LINES[1], ROWS[1] - ROWS[0]):
            draw.point((x, y), (255, 255, 255, round(96 * shine)))
            draw.point((x, y + 1), (255, 255, 255, round(36 * shine)))
    return image


class Panel(ClassicPage):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def generate(self, target):
        self.add(55000, [lines()])
        for self.split in (False, True):
            self.place(31, 55000, NAME, (ROWS[0] + ROWS[1]) // 2)
        self.split = False
        for i, y in enumerate(ROWS):
            self.word(32 + i, (NAME, y), (NAME, y), LEFT, 180, "grey")
            self.word(36 + i, (VALUE, y), (VALUE, y), LEFT, 440)
        return self.save(target)
