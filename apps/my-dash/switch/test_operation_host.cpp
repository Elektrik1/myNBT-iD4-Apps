// SPDX-License-Identifier: GPL-3.0-only
// whole runs against a pretend car behind the MOST client: one command at most, and none that comes too late
#include "apps/my-dash/switch/test_car_host.hpp"
#include "platform/idrive/page_runtime.hpp"
#include <assert.h>

using page_runtime::now_ms;

static void run(const char* expected, bool flap, unsigned value, unsigned writes, unsigned time_ms = 8000) {
    Tunnel* tunnel = new Tunnel;
    assert(tunnel->open(now_ms() + 4000));
    Operation operation(*tunnel, now_ms() + time_ms);
    const std::string outcome = flap ? operation.setFlap(Flap(value)) : operation.setDrive(Drive(value));
    // a way lost while sending is noticed by either thread, and nothing has left in both cases
    const bool lost = lose_route && !car.writes && (outcome == "no-link" || outcome == "no-answer");
    if ((outcome != expected && !lost) || car.writes != writes) {
        printf("expected %s, found %s after %u writes\n", expected, outcome.c_str(), car.writes);
        assert(false);
    }
    cancelled = 0;
}

static void idle() {
    car = Car();
    car.rpm = 700;
}

static bool sent(std::vector<uint8_t> bytes) { return car.last == bytes; }

static void commands() {
    for (unsigned value = 0; value < 3; ++value) {
        idle();
        run("done", true, value, 1);
        assert(sent({0x12, 0x2F, 0x02, uint8_t(value)}) && car.flap == value);
        idle();
        car.drive = (value + 1) % 3;
        run("done", false, value, 1);
        assert(sent({0x19, 0x31, 0x01, 0xF0, 0x0A, 0x09, uint8_t(0xC4 + value)}) && car.drive == value);
        run("done", false, value, 1);  // already there: nothing more is sent
    }
}

// a car without the tool, a stopped engine or an unknown drive
static void refusals() {
    idle();
    car.refusal = 0x31;
    run("refused-31", true, 1, 1);
    run("refused-31", false, 1, 2);
    idle();
    car.rpm = 0;
    run("engine-off", false, 1, 0);
    idle();
    car.drive = 7;
    run("mode-unknown", false, 1, 0);
    idle();
    car.short_by = 1;
    run("mode-unknown", false, 1, 0);
}

static void unclear() {
    idle();
    car.keeps = true;
    run("unconfirmed", false, 1, 1);
    idle();
    car.mute_write = true;
    run("no-answer", true, 1, 1);
    idle();
    car.cancel_in_send = true;
    run("cancelled", true, 1, 0);
    idle();
    lose_route = true;
    run("no-link", true, 1, 0);
    lose_route = false;
    idle();
    car.delay_ms = 300;
    run("late", false, 1, 0, 400);
    idle();
    car.mute = 0x400B;
    run("mode-unknown", false, 1, 0);
}

int main() {
    alarm(60);
    commands();
    refusals();
    unclear();
    puts("flap and drive runs passed");
    fflush(stdout);
    _exit(0);
}
