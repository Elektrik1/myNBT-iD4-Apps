// SPDX-License-Identifier: GPL-3.0-only
// which values are asked for and when the reported drive counts
#include "apps/my-dash/page/test_scene.hpp"

static const unsigned fast = 1u << boost | 1u << lambda;

static void nothingWithoutChannels() {
    sport_page::Dash page;
    assert(!page.wantedDids(1000));
    useN55(page);
    assert(page.wantedDids(1000) == (1u << used) - 1);
    page.didRefused(oil);
    assert(!(page.wantedDids(1000) & (1u << oil)));
}

// boost and lambda in every round, the others at least 0.7 s apart
static void rounds() {
    sport_page::Dash page;
    useN55(page);
    page.expire(1000);
    answerAll(page, 1000);
    uint64_t last = 1000 + used;
    unsigned slow = 0;
    for (uint64_t ms = 10000; ms < 100000; ms += 150) {
        const unsigned wanted = page.wantedDids(ms), others = wanted & ~fast;
        assert((wanted & fast) == fast);
        if (!others) continue;
        for (unsigned i = 0; i < used; ++i) {
            if (!(others & (1u << i))) continue;
            page.didReply(i, idle_raw[i], ms);
            ++slow;
        }
        assert(ms - last >= apart_ms);
        last = ms;
    }
    assert(slow > 80 && slow < 128);
}

// 2WD and Sport count from four seconds after the start on, and the mode is asked again then
static void driveAfterStart() {
    sport_page::Dash page;
    useN55(page);
    answerAll(page, 9000);
    page.didReply(drive, 1, 9100);
    SportData data = idleData();
    data.rpm = 0;
    show(page, data, 9200);
    assert(at(M_DRIVE) == DRIVE);
    data.rpm = 700;
    show(page, data, 10000);
    assert(at(M_DRIVE) == DRIVE);
    // these would be due first
    page.didReply(target, idle_raw[target], 13000);
    page.didReply(pressure, idle_raw[pressure], 13000);
    page.didReply(pressure_target, idle_raw[pressure_target], 13000);
    assert(!(page.wantedDids(13900) & (1u << drive)) && page.wantedDids(14000) & (1u << drive));
    for (unsigned mode = 1; mode < 3; ++mode) {
        page.didReply(drive, mode, 14100 + mode);
        show(page, data, 14200);
        assert(at(M_DRIVE) == DRIVE + 1 + mode);
    }
    page.didReply(drive, 255, 14300);
    page.didReply(flap, 7, 14300);
    show(page, data, 14400);
    assert(at(M_DRIVE) == DRIVE && at(M_FLAP) == FLAP);
}

int main() {
    nothingWithoutChannels();
    rounds();
    driveAfterStart();
    puts("Petrol Dashboard schedule passed");
}
