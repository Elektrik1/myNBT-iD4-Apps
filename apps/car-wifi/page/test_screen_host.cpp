// SPDX-License-Identifier: GPL-3.0-only
// the four rows with the Wi-Fi on, off, never made, renewed while the page is open, and with odd records
#include "apps/car-wifi/page/screen.hpp"
#include <assert.h>
#include <stdio.h>

using namespace car_wifi;
const Paths car_wifi::paths = {"running.test", "kept.test", "port.test"};

static void write(const char* path, const char* text) {
    FILE* file = fopen(path, "w");
    assert(file && fputs(text, file) >= 0 && !fclose(file));
}
static void forget() {
    unlink(paths.running);
    unlink(paths.kept);
    unlink(paths.port);
}
static void is(const WifiScreen& s, const char* name, const char* password, const char* address, const char* state) {
    const char* const wanted[] = {name, password, address, state};
    for (unsigned i = 0; i < 4; ++i) assert(!strcmp(s.text(4 + i), wanted[i]));
}
static const char* const at = "192.168.105.1:8000";
static const char* const record = "ssid BMW 12345\npassphrase abcd2345efgh6789\nchannel 36\nbssid 02:00:00:00:00:01\n";

int main() {
    forget();
    WifiScreen screen;
    screen.enter();
    screen.expire(1000);
    is(screen, "-", "-", "-", "Not set up");

    write(paths.kept, record);
    screen.expire(2900);
    is(screen, "-", "-", "-", "Not set up");
    screen.expire(3000);
    is(screen, "BMW 12345", "abcd2345efgh6789", at, "Off");

    write(paths.running, "ssid New name\npassphrase other2345\n");
    screen.expire(5000);
    is(screen, "New name", "other2345", at, "On, port 8000 is off");
    write(paths.port, "");
    screen.expire(7000);
    is(screen, "New name", "other2345", at, "On");

    screen.enter();
    is(screen, "-", "-", "-", "Not set up");

    // a damaged running record gives way to the kept one, and a key counts only at the start of a line
    write(paths.running, "ssid passphrase x\nchannel 36\n");
    screen.expire(7100);
    is(screen, "BMW 12345", "abcd2345efgh6789", at, "Off");

    write(paths.running, "passphrase 1234567890123456789012345\r\nssid A\r\n");
    screen.enter();
    screen.expire(9100);
    is(screen, "A", "Too long, see Apps Manager", at, "On");

    // more than a password or a record can hold
    char huge[700];
    memset(huge, 'x', sizeof huge - 1);
    huge[sizeof huge - 1] = 0;
    memcpy(huge, "ssid A\npassphrase ", 18);
    write(paths.running, huge);
    unlink(paths.kept);
    screen.enter();
    screen.expire(12000);
    is(screen, "-", "-", "-", "Not set up");

    unsigned ids[1];
    screen.blank(ids);
    assert(screen.count() == 1 && ids[0] == 55000 && screen.texts() == 8 && !screen.readings());
    forget();
    puts("Car Wi-Fi: every state, renewal and odd records");
}
