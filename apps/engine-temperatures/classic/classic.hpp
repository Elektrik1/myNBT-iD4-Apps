// SPDX-License-Identifier: GPL-3.0-only
// three temperature gauges, charge air and the combined coolant and oil state
#ifndef APPS_ENGINE_TEMPERATURES_CLASSIC_HPP
#define APPS_ENGINE_TEMPERATURES_CLASSIC_HPP
#include "apps/engine-temperatures/thermal.hpp"
#include "platform/sport-page/classic.hpp"

namespace sport_page {
struct ThermalPanel : ClassicSet<31, 56, 34>, ThermalState {
    enum Word { scales, values = 15, units = 18, names = 21, air_name = 24, air_value, engine_name, state, warnings,
                manual_name = 32, manual_state };

    bool fahrenheit;
    explicit ThermalPanel(bool f) : fahrenheit(f) {}
    void reset() {}
    void revisit() {}
    void gearboxRate(const Sample&) {}
    int shown(int celsius) const { return fahrenheit ? units::fahrenheit(celsius) : celsius; }

    void dial(unsigned i, const char* name, int celsius, bool valid, int red, int low, int step) {
        for (int j = 0; j < 5; ++j) whole(scales + 5*i + j, low + j*step, true);
        const int offset = valid ? shown(celsius) - low : 0;
        gauge(32 + 8*i, 55001, level(offset, 4*step, sport_page::dial::count), valid);
        word(names + i, name);
        degrees(values + i, warnings + i, units + i, celsius, valid, red, fahrenheit);
    }

    State row(unsigned i, const char* name, int celsius, bool valid, int red) {
        dial(i, name, celsius, valid, red, fahrenheit ? 100 : 40, fahrenheit ? 60 : 30);
        return status(celsius, valid, red);
    }

    void engine(const SportData& data, uint64_t) {
        const State water = row(0, "Coolant", data.coolant, data.valid & SPORT_COOLANT, coolant_hot);
        const State oil = row(1, "Engine oil", data.oil, data.valid & SPORT_OIL, oil_hot);
        static const char* const states[] = {"-", "Warming", "Ready", "Hot"};
        word(engine_name, "Engine");
        word(state, states[combined(water, oil)]);
        at(31) = 55000;
        at(56) = 63533;
    }

    void diagnostics(const Sample& air, const Sample& gearbox) {
        row(2, "Gearbox", gearbox.value, gearbox.stamp != 0, gearbox_hot);
        word(air_name, "Charge air");
        const bool high = air.stamp && air.value >= air_hot;
        word(high ? air_value : warnings + 3, "");
        const unsigned index = high ? warnings + 3 : air_value;
        whole(index, shown(air.value), air.stamp != 0);
        const size_t n = strlen(texts[index]);
        snprintf(texts[index] + n, word_size - n, " %s", fahrenheit ? "\xB0" "F" : "\xB0" "C");
        word(manual_name, "");
        word(manual_state, "");
    }

    // after engine(): charge air on the third gauge and the engine alone below, in the split screen's fourth row
    void manual(const Sample& air) {
        dial(2, "Charge air", air.value, air.stamp != 0, air_hot, fahrenheit ? 40 : 0, fahrenheit ? 40 : 25);
        word(manual_name, "Engine");
        word(manual_state, texts[state]);
        for (unsigned i = air_name; i <= state; ++i) word(i, "");
        word(warnings + 3, "");
    }
};
}
#endif
