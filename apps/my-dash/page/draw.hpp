// SPDX-License-Identifier: GPL-3.0-only
// the panel from one state
#ifndef APPS_MY_DASH_PAGE_DRAW_HPP
#define APPS_MY_DASH_PAGE_DRAW_HPP
#include "apps/my-dash/page/models.hpp"
#include "apps/my-dash/page/readings.hpp"

namespace dash {
inline void drawBoost(const State& s, Models& m) {
    const Reading* r = s.r;
    const bool air = r[ambient].fresh(), now = air && r[boost].fresh(), aim = air && r[target].fresh();
    const double bar = now ? (r[boost].value - r[ambient].value) / 1000 : 0;
    const double goal = aim ? (r[target].value - r[ambient].value) / 1000 : 0;
    m.digits(M_BOOST, WHITE70, WHITE70_DOT, 3, 2, clamp(whole(bar * 100), 0, 999), now);
    m.digits(M_BOOST_TARGET, GRAY22, GRAY22_DOT, 3, 2, clamp(whole(goal * 100), 0, 999), aim);
    m.bar(M_BOOST_BAR, BOOST_BAR, 40, bar, now);
    m.bar(M_BOOST_BAR_SPLIT, BOOST_BAR_SPLIT, 20, bar, now);
    // one segment stays where the bar has been, until two seconds are over or the bar reaches it again
    const int top = now && s.peak_ms ? clamp(whole((s.peak - r[ambient].value) / 1000 * 40), 0, 40) : 0;
    m.at(M_PEAK) = PEAK + (top > clamp(whole(bar * 40), 0, 40) ? top : 0);
    m.marker(M_BOOST_MARK, BOOST_MARK, goal, aim, 100);
    m.marker(M_BOOST_MARK_SPLIT, BOOST_MARK_SPLIT, goal, aim);
}

inline void drawMixture(const State& s, Models& m) {
    const Reading* r = s.r;
    // the tables give the rail in MPa
    m.digits(M_RAIL, WHITE32, 0, 3, 0, clamp(whole(r[rail].value * 10), 0, 999), r[rail].fresh());
    m.digits(M_RAIL_TARGET, GRAY18, 0, 3, 0, clamp(whole(r[rail_target].value * 10), 0, 999), r[rail_target].fresh());
    m.bar(M_RAIL_BAR, SLIM_BAR, 24, r[rail].value / 20, r[rail].fresh());
    m.marker(M_RAIL_MARK, SLIM_MARK, r[rail_target].value / 20, r[rail_target].fresh());

    // 0.70 to 1.30, stoichiometric in the middle; far above that while coasting with the fuel cut
    m.digits(M_LAMBDA, WHITE32, WHITE32_DOT, 3, 2, clamp(whole(r[lambda].value * 100), 0, 999), r[lambda].fresh());
    const int mix = r[lambda_target].fresh() ? clamp(whole(r[lambda_target].value * 100), 0, 199) : -1;
    m.at(M_LAMBDA_TARGET) = GRAY18 + (mix < 0 ? 10 : mix % 10);
    m.at(M_LAMBDA_TARGET+1) = LAMBDA_TENTHS + (mix < 0 ? 20 : mix / 10);
    m.bar(M_LAMBDA_BAR, SLIM_BAR, 24, (r[lambda].value - 0.7) / 0.6, r[lambda].fresh());
    m.marker(M_LAMBDA_MARK, SLIM_MARK, (r[lambda_target].value - 0.7) / 0.6, r[lambda_target].fresh());
}

inline void drawPressure(const State& s, Models& m) {
    const Reading* r = s.r;
    // absolute in hPa, shown over the air pressure like any gauge; the bar ends at 6 bar
    const bool air = r[ambient].fresh(), oiled = air && r[pressure].fresh(),
               wants = air && r[pressure_target].fresh();
    const double oil_bar = oiled ? (r[pressure].value - r[ambient].value) / 1000 : 0;
    m.digits(M_PRESSURE, WHITE32, WHITE32_DOT, 2, 1, clamp(whole(oil_bar * 10), 0, 99), oiled);
    m.bar(M_PRESSURE_BAR, SLIM_BAR, 24, oil_bar / 6, oiled);
    m.marker(M_PRESSURE_MARK, SLIM_MARK, (r[pressure_target].value - r[ambient].value) / 6000, wants);
}

inline void drawTemperatures(const State& s, Models& m) {
    const Reading* r = s.r;
    m.temperature(M_OIL, OIL_BAR, s.engine_oil, s.has_oil, OIL_HOT);
    m.temperature(M_COOLANT, COOLANT_BAR, s.water, s.has_water, COOLANT_HOT);
    // the number and its mark on the bar in one image
    m.at(M_WATER_TARGET) = WATER_TARGET + (r[water_target].fresh() ?
        clamp(whole(r[water_target].value), WATER_LOW, WATER_HIGH) - WATER_LOW : WATER_HIGH + 1 - WATER_LOW);
    const int air = whole(r[charge].value), inside = whole(s.cabin10.value / 10.0);
    if (s.manual) {
        m.chargeAir(M_GEARBOX, air, r[charge].fresh());
        m.degrees(M_CHARGE, inside, s.cabin10.stamp != 0);
        m.at(M_CABIN) = NO_CABIN;
        return;
    }
    m.temperature(M_GEARBOX, GEARBOX_BAR, whole(r[gearbox].value), r[gearbox].fresh(), GEARBOX_HOT);
    m.degrees(M_CHARGE, air, r[charge].fresh());
    m.degrees(M_CABIN, inside, s.cabin10.stamp != 0);
}

inline void drawFuel(const State& s, Models& m) {
    // tenths: the digit before the last carries the point
    const int c = clamp(s.consumption10, 0, 999);
    const bool drinks = s.consumption10 >= 0;
    const unsigned three = drinks && c >= 100;
    const unsigned ones = c / 10 % 10, tenths = c % 10;
    m.at(M_USE) = TENTHS + (!drinks ? 20 : three ? 22 + unsigned(c / 100) : 10 + ones);
    m.at(M_USE+1) = TENTHS + (!drinks ? 21 : three ? 10 + ones : tenths);
    m.at(M_USE+2) = TENTHS + (three ? tenths : 21);
    m.at(M_USE_UNIT) = USE_UNIT + (s.moving ? 0 : 3) + (!drinks ? 0 : three ? 2 : 1);
    m.at(M_TANK) = TANK + (s.tank.stamp ? clamp(s.tank.value, 0, 70) : 71);
    // 2 litres a segment, 60 in all; anything above empty lights one
    const int parts = s.tank.stamp ? clamp((s.tank.value + 1) / 2, 0, 30) : 0;
    m.at(M_TANK_BAR) = TANK_BAR + parts;
    m.digits(M_RANGE, WHITE44, 0, 3, 0, clamp(s.range.value, 0, 999), s.range.stamp != 0);
}

inline void draw(const State& s, Models& m) {
    const Reading* r = s.r;
    m.at(M_BACKDROP) = s.manual ? BACKDROP_MANUAL : BACKDROP;
    m.at(M_SPLIT) = s.manual ? SPLIT_MANUAL : SPLIT;
    drawBoost(s, m);
    drawMixture(s, m);
    drawPressure(s, m);
    drawTemperatures(s, m);
    drawFuel(s, m);
    m.at(M_BATTERY) = PERCENT + (s.percent.stamp ? s.percent.value : 101);
    const int tenths = r[volts].fresh() ? clamp(whole(r[volts].value * 10), VOLTS_LOW, VOLTS_HIGH) : VOLTS_HIGH + 1;
    m.at(M_VOLTS) = VOLTS + tenths - VOLTS_LOW;
    m.at(M_DRIVE) = DRIVE + s.drive_icon;
    m.at(M_FLAP) = FLAP + s.flap_icon;
}
}
#endif
