// SPDX-License-Identifier: GPL-3.0-only
// what CDS says about the gearbox and the parking brake; for the tests of the page
#ifndef APPS_XDRIVE_PAGE_TEST_MANUAL_CAR_HOST_HPP
#define APPS_XDRIVE_PAGE_TEST_MANUAL_CAR_HOST_HPP
#include "apps/xdrive/page/test_car_host.hpp"

enum { Info, Handbrake };
static const char* const Manual = "{\"info\":{\"numberOfGears\":6,\"numberOfCylinders\":4,\"fuelType\":4,"
                                  "\"gearboxType\":0,\"displacement\":2000}}";
enum { manual_units = 1 << Dsc | 1 << Lmv };

static void brake(XDrive& page, unsigned raw, uint64_t at) {
    char text[40];
    snprintf(text, sizeof text, "{\"parkingBrake\":%u}", raw);
    page.deliver(Handbrake, text, at);
}

static void confirm(XDrive& page, uint64_t at) {
    page.press(OffButton, at);
    assert(page.popup() == ask_popup);
    page.popupReady(ask_popup - 1, at);
    page.press(SwitchButton, at + 500);
}
#endif
