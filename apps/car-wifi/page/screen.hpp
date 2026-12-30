// SPDX-License-Identifier: GPL-3.0-only
// what a phone needs to join the head unit's own Wi-Fi, as text that iDrive draws
#ifndef APPS_CAR_WIFI_PAGE_SCREEN_HPP
#define APPS_CAR_WIFI_PAGE_SCREEN_HPP
#include "apps/car-wifi/page/network.hpp"
#include "platform/sport-page/screen.hpp"

namespace car_wifi {
struct Paths {
    const char *running, *kept, *port;
};
extern const Paths paths;

class WifiScreen : public sport_page::Screen {
public:
    WifiScreen() : on_(false), open_(false), checked_(0) {}
    unsigned first() const { return 31; }
    unsigned count() const { return 1; }
    void blank(unsigned* ids) { ids[0] = 55000; }
    void select(const SportData&, unsigned* ids) { blank(ids); }
    unsigned readings() const { return 0; }
    // four names, then their values in the same order
    unsigned firstText() const { return 32; }
    unsigned texts() const { return 8; }
    const char* text(unsigned i) const {
        static const char* const names[] = {"Name", "Password", "Address", "Wi-Fi"};
        if (i < 4) return names[i];
        if (i == 4) return shown(network_.name);
        if (i == 5) return shown(network_.password);
        if (i == 6) return *network_.name ? "192.168.105.1:8000" : "-";
        return !*network_.name ? "Not set up" : !on_ ? "Off" : open_ ? "On" : "On, port 8000 is off";
    }

    void enter() {
        checked_ = 0;
        network_.clear();
    }
    // the Wi-Fi can come up while the page is open
    void expire(uint64_t now) {
        if (checked_ && now - checked_ < 2000) return;
        checked_ = now;
        on_ = network_.read(paths.running);
        if (!on_) network_.read(paths.kept);
        open_ = !access(paths.port, F_OK);
    }

private:
    // iDrive cuts a long line, and half a password is worse than none
    static const char* shown(const char* value) {
        return !*value ? "-" : strlen(value) > 24 ? "Too long, see Apps Manager" : value;
    }

    Network network_;
    bool on_, open_;
    uint64_t checked_;
};
}
#endif
