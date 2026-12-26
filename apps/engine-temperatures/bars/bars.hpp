// SPDX-License-Identifier: GPL-3.0-only
// temperature digits and leading blades for the four thermal scales
#ifndef APPS_ENGINE_TEMPERATURES_BARS_HPP
#define APPS_ENGINE_TEMPERATURES_BARS_HPP
#include "apps/engine-temperatures/thermal.hpp"
#include "platform/sport-page/dial.hpp"

namespace sport_page {
struct ThermalPanel : Thermal<241> {
    explicit ThermalPanel(bool f) : Thermal<241>(f) {}

    void bar(unsigned index, unsigned glyphs, int degrees, bool valid, int low, int span) {
        const unsigned model = 221 + index * 4;
        number(model, glyphs, 3, shown(degrees), valid, model+3);
        at(model+3) += 55136 + 3*fahrenheit - (glyphs+12);
        const unsigned lit = valid ? level(degrees-low, span, 36) : 0;
        for (unsigned i = 0; i < 6; ++i) at(202+6*index+i) = dial::image(55010, i, lit);
    }

    State row(unsigned index, int degrees, bool valid, int red) {
        const State state = status(degrees, valid, red);
        bar(index, state == hot ? 55124 : state == warming ? 55112 : 55100, degrees, valid, 40, 120);
        return state;
    }

    State engine(const SportData& data, uint64_t = 0) {
        const State water = row(0, data.coolant, data.valid & SPORT_COOLANT, coolant_hot);
        const State oil = row(1, data.oil, data.valid & SPORT_OIL, oil_hot);
        const State state = engineState(water, oil);
        at(220) = 55174 + state;
        return state;
    }

    void diagnostics(const Sample& air, const Sample& gearbox) {
        row(2, gearbox.value, gearbox.stamp != 0, gearbox_hot);
        number(233, air.stamp && air.value >= air_hot ? 55162 : 55150, 3, shown(air.value), air.stamp != 0);
        const unsigned lit = air.stamp ? level(air.value, 90, 30) : 0;
        for (unsigned i = 0; i < 5; ++i) at(236+i) = dial::image(55058, i, lit);
        at(241) = 55182;
    }

    // after engine(): charge air on the third bar, and the engine state in its own place
    void manual(const Sample& air) {
        diagnostics(Sample(), Sample());
        bar(2, air.stamp && air.value >= air_hot ? 55124 : 55100, air.value, air.stamp != 0, 0, 90);
        for (unsigned i = 233; i <= 235; ++i) at(i) = 55161;
        at(200) = 55178 + fahrenheit;
        at(201) = 55180 + fahrenheit;
        at(241) = at(220);
        at(220) = 55182;
    }
};
}
#endif
