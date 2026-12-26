# SPDX-License-Identifier: GPL-3.0-only
# temperature dials become rows beside the split screen
import math
from pathlib import Path

from classic_gauge import START, SWEEP
from classic_page import LEFT, MIDDLE, ClassicPage

CENTRES = (155, 465, 775)
ROWS = (42, 114, 186, 258, 332)
NAME = 48  # where the names of the rows start
WIDTHS = 131, 170, 142, 174, 117  # of the names in iDrive's font, to centre them under a gauge


class Panel(ClassicPage):
    def __init__(self, manual=False):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")
        self.manual = manual

    # name: which of the widths, when it is not that of the row
    def name(self, model, row, full, name=None):
        width = WIDTHS[row if name is None else name]
        self.word(model, (full[0] - width // 2, full[1]), (NAME, ROWS[row]), LEFT, 200)

    def labels(self, i, x):
        y, row = 152, ROWS[i]
        for j, radius in enumerate((66, 68, 72, 68, 66)):
            angle = math.radians(START - SWEEP * j / 4)
            spot = x + round(radius * math.cos(angle)), y - round(radius * math.sin(angle))
            self.word(59 + 5*i + j, spot, None, MIDDLE, 82, "grey")
        self.word(74 + i, (x, y), (362, row), MIDDLE, 90)
        self.word(77 + i, (x, y + 60), (430, row), MIDDLE, 66, "grey")
        self.name(80 + i, i, (x, 289), 3 if self.manual and i == 2 else i)
        self.word((85 if self.manual else 87) + i, (x, y), (362, row), MIDDLE, 90, "orange")

    def below(self):
        self.name(83, 3, (155, 361))
        self.word(84, (324, 361), (390, ROWS[3]), MIDDLE, 148)
        self.name(85, 4, (590, 361))
        self.word(86, (775, 361), (390, ROWS[4]), MIDDLE, 220)
        self.word(90, (324, 361), (390, ROWS[3]), MIDDLE, 148, "orange")

    # a manual car has charge air on the third gauge, and only the engine follows
    def engine(self):
        self.word(83, (340, 361), (NAME, ROWS[3]), LEFT, 140)
        self.word(84, (555, 361), (390, ROWS[3]), MIDDLE, 160)

    def generate(self, target):
        self.add_gauge(55500 if self.manual else 55000, 1)
        for i, x in enumerate(CENTRES):
            self.gauge(31 + i, 34 + 8*i, [(x, 152)])
            self.labels(i, x)
        self.rule(58, (288, 317), (48, 291))
        self.engine() if self.manual else self.below()
        return self.save(target)
