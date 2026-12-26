# SPDX-License-Identifier: GPL-3.0-only
# temperature dials become rows beside the split screen
import math
from pathlib import Path

from PIL import Image

from classic_gauge import CENTER, SECTORS, START, STEPS, SWEEP
from classic_page import LEFT, MIDDLE, ClassicPage

CENTRES = (155, 465, 775)
ROWS = (42, 114, 186, 258, 332)
NAME = 48  # where the names of the rows start
WIDTHS = 131, 170, 142, 174, 117  # of the names in iDrive's font, to centre them under a gauge


class Panel(ClassicPage):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def name(self, model, row, full):
        self.word(model, (full[0] - WIDTHS[row] // 2, full[1]), (NAME, ROWS[row]), LEFT, 200)

    # one picture holds the scales of all three gauges, which leaves room for two more words on the page
    def gauges(self):
        self.add_gauge(55000, 1)
        scale, left, top = self.images[55000], CENTRES[0] - CENTER, 152 - CENTER
        row = Image.new("RGBA", (CENTRES[2] - CENTRES[0] + scale.width, scale.height))
        for x in CENTRES:
            row.paste(scale, (x - CENTRES[0], 0))
        self.images[55000] = row
        self.place(31, 55000, left, top)
        for i, x in enumerate(CENTRES):
            for sector in range(SECTORS):
                dx, dy, _, _ = self.shape.box(sector)
                self.place(32 + 8*i + sector, 55001 + sector * (STEPS + 2), x - CENTER + dx, top + dy)

    def labels(self, i, x):
        y, row = 152, ROWS[i]
        for j, radius in enumerate((66, 68, 72, 68, 66)):
            angle = math.radians(START - SWEEP * j / 4)
            spot = x + round(radius * math.cos(angle)), y - round(radius * math.sin(angle))
            self.word(57 + 5*i + j, spot, None, MIDDLE, 82, "grey")
        self.word(72 + i, (x, y), (362, row), MIDDLE, 90)
        self.word(75 + i, (x, y + 60), (430, row), MIDDLE, 66, "grey")
        self.name(78 + i, i, (x, 289))
        self.word(85 + i, (x, y), (362, row), MIDDLE, 90, "orange")

    def generate(self, target):
        self.gauges()
        for i, x in enumerate(CENTRES):
            self.labels(i, x)
        self.rule(56, (288, 317), (48, 291))
        self.name(81, 3, (155, 361))
        self.word(82, (324, 361), (390, ROWS[3]), MIDDLE, 148)
        self.name(83, 4, (590, 361))
        self.word(84, (775, 361), (390, ROWS[4]), MIDDLE, 220)
        self.word(88, (324, 361), (390, ROWS[3]), MIDDLE, 148, "orange")
        # a manual car has charge air on the third gauge, and only the engine follows
        self.word(89, (340, 361), (NAME, ROWS[3]), LEFT, 140)
        self.word(90, (555, 361), (390, ROWS[3]), MIDDLE, 160)
        return self.save(target)
