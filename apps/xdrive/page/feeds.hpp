// SPDX-License-Identifier: GPL-3.0-only
// what the page takes from CDS: the kind of gearbox and, in a manual car, the parking brake in place of P
#ifndef APPS_XDRIVE_PAGE_FEEDS_HPP
#define APPS_XDRIVE_PAGE_FEEDS_HPP
#include "apps/xdrive/page/readings.hpp"
#include "platform/sport-page/gearbox.hpp"

namespace xdrive {
class Feeds {
public:
    Feeds() : brake_(brake_unknown), braked_(0) {}
    const char* gearbox() const { return gearbox_.name(); }

    static const sport_page::Feed* feed(unsigned i) {
        static const sport_page::Feed brake = {"driving.parkingBrake", 200, 1000, true};
        return i == 0 ? &sport_page::Gearbox::feed() : i == 1 ? &brake : NULL;
    }

    void enter() { brake_ = brake_unknown; }

    // 2, 8 and 32 say that the parking brake is set, 1, 4 and 16 that it is not; any other value says neither
    void deliver(unsigned i, const char* text, uint64_t ms) {
        if (i == 0) gearbox_.deliver(text);
        if (i != 1) return;
        int64_t raw;
        brake_ = brake_unknown;
        braked_ = ms;
        if (!sport_page::cds::thousandths(text, "parkingBrake", 0, raw)) return;
        if (raw == 2000 || raw == 8000 || raw == 32000) brake_ = brake_set;
        if (raw == 1000 || raw == 4000 || raw == 16000) brake_ = brake_released;
    }

    void tell(Readings& car, uint64_t now) {
        if (car.has(Egs)) gearbox_.unitAnswered();
        car.manual = gearbox_.isManual();
        car.brake = now >= braked_ && now - braked_ <= brake_ms ? brake_ : brake_unknown;
    }

private:
    enum { brake_ms = 3000 };
    sport_page::Gearbox gearbox_;
    Brake brake_;
    uint64_t braked_;
};
}
#endif
