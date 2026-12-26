// SPDX-License-Identifier: GPL-3.0-only
// the line above the car render
#ifndef APPS_XDRIVE_PAGE_HEADLINE_HPP
#define APPS_XDRIVE_PAGE_HEADLINE_HPP
#include "apps/xdrive/page/readings.hpp"
#include "platform/sport-reader/sport-reader.h"

namespace xdrive {
// have: shown stands on readings that still count; settled: they had the time to come
inline const char* headline(const Readings& car, const SportData& live, Drive shown, bool have, bool settled) {
    if (car.ruledOut()) return "Not supported in this car.";
    if (!have) return !settled ? "Checking..." : car.asleep() ? "Start the engine." : "No xDrive data.";
    switch (shown) {
        case all_wheels: return "All-wheel drive.";
        case rear_wheels: return "Rear-wheel drive.";
        case standby: return (live.valid & SPORT_RPM) && live.rpm ? "State not confirmed." : "Start the engine.";
        case fallback: return car.engine_off ? "Start the engine." : "Transfer case fallback.";
        default: return "State not confirmed.";
    }
}
}
#endif
