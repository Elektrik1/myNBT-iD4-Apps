// SPDX-License-Identifier: GPL-3.0-only
// temperature digits and warning levels in the selected units
#include "platform/sport-page/sport-page.hpp"
#include "apps/engine-temperatures/style.hpp"
#include <assert.h>

using namespace sport_page;

// charge air takes the third dial and leaves its band, and the engine state its place
static void manualCar() {
    ThermalPanel panel(false);
    const SportData data = {0, 0, 0, 96, 108, SPORT_COOLANT | SPORT_OIL};
    Sample air = {1000, 38};
    panel.engine(data);
    panel.manual(air);
    assert(panel.at(200) == 55172 && panel.at(201) == 55174 && panel.at(204) == 55025);
    assert(panel.at(233) == 55087 && panel.at(234) == 55092);
    assert(panel.at(216) == 55004 + 16 + 3 && panel.at(217) == 55004 + 24);
    assert(panel.at(245) == 55176 && panel.at(246) == 55170);
    for (unsigned i = 0; i < 4; ++i) assert(panel.at(235 + i) == 55052 + 8*i);
    for (unsigned i = 239; i <= 244; ++i) assert(panel.at(i) == (i < 242 ? 55131u : 55155u));
    air.value = 65;
    panel.fahrenheit = true;
    panel.engine(data);
    panel.manual(air);
    assert(panel.at(200) == 55173 && panel.at(201) == 55175 && panel.at(230) == 55097 && panel.at(231) == 55100);
    panel.engine(data);
    panel.diagnostics(air, Sample());
    assert(panel.at(200) == 55001 && panel.at(245) == 55170 && panel.at(246) == 55176);
}

int main() {
    manualCar();
    const units::Car car = {1, 1, 1, 1, 1, true};
    ThermalPanel panel(units::resolve(units::metric, car).fahrenheit);
    const unsigned* ids = panel.ids;
    assert(panel.start == 200 && panel.count == 47);
    SportData data = {0, 0, 0, 96, 108, SPORT_COOLANT | SPORT_OIL};
    panel.engine(data);
    assert(ids[23] == 55093 && ids[24] == 55090 && ids[4] == 55025 && ids[5] == 55028);
    assert(ids[25] == 55085 && ids[26] == 55084 && ids[27] == 55092 && ids[11] == 55030);
    Sample air = {1000, 38}, gearbox = {1000, 84};
    panel.diagnostics(air, gearbox);
    assert(ids[33] == 55092 && ids[34] == 55088 && ids[16] == 55021);
    assert(ids[39] == 55128 && ids[40] == 55123 && ids[42] == 55152 && ids[36] == 55064);
    panel.fahrenheit = units::resolve(units::imperial, car).fahrenheit;
    panel.engine(data);
    assert(ids[0] == 55001 && ids[1] == 55003);
    assert(ids[20] == 55086 && ids[21] == 55084 && ids[22] == 55089 && ids[4] == 55025);
    assert(ids[25] == 55086 && ids[26] == 55086 && ids[27] == 55090 && ids[45] == 55170);
    data.coolant = -40;
    panel.engine(data);
    assert(ids[20] == 55118 && ids[21] == 55112 && ids[22] == 55108);
    panel.fahrenheit = units::resolve(units::automatic, car).fahrenheit;
    data.coolant = 118;
    data.oil = 151;
    gearbox.value = 121;
    panel.engine(data);
    panel.diagnostics(air, gearbox);
    assert(ids[0] == 55000 && ids[1] == 55002);
    assert(ids[20] == 55097 && ids[25] == 55097 && ids[30] == 55097 && ids[45] == 55171);
}
