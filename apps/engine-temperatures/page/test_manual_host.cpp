// SPDX-License-Identifier: GPL-3.0-only
// the page in a manual car, in an automatic and in one whose gearbox nobody knows
#include "apps/engine-temperatures/page/temperatures.hpp"
#include <assert.h>

const sport_page::Files sport_page::files = SPORT_PAGE_FILES(".", "lib.so", "want", "did", "loaded",
                                                              "temperatures.log", "reader.log", "TEST");
using namespace sport_page;

static const char* const Manual = "{\"info\":{\"numberOfGears\":6,\"gearboxType\":0}}";
static const char* const Automatic = "{\"info\":{\"numberOfGears\":8,\"gearboxType\":1}}";
static const char* const NotYet = "{\"info\":{\"numberOfGears\":15,\"gearboxType\":15}}";
enum { usual_panel = 55000, manual_panel = 55355 };

static unsigned backdrop(Temperatures& page, uint64_t ms) {
    unsigned ids[max_images];
    page.expire(ms);
    page.select(SportData(), ids);
    return ids[0];
}

static void manualCar() {
    Temperatures page;
    assert(!strcmp(page.feed(0)->property, "engine.info") && !page.feed(1));
    assert(page.wantedDids(1000) == 3 && backdrop(page, 1000) == usual_panel);
    page.deliver(0, NotYet, 1100);
    assert(page.wantedDids(1100) == 3 && backdrop(page, 1100) == usual_panel);
    page.deliver(0, Manual, 1200);
    // nobody asks the gearbox any more, and charge air goes on
    assert(page.wantedDids(1200) == 1 && backdrop(page, 1200) == manual_panel);
    page.deliver(0, NULL, 1300);
    page.enter();
    assert(page.wantedDids(2000) == 1 && backdrop(page, 2000) == manual_panel);
    // the installed description knows only one layout
    unsigned ids[max_images];
    page.blank(ids);
    assert(ids[0] == usual_panel);
}

// a gearbox that stays silent or refuses is no proof of a manual car
static void silentGearbox() {
    Temperatures page;
    page.didRefused(TempChannels::gearbox);
    assert(backdrop(page, 60000) == usual_panel && page.wantedDids(60000) == 1);
    page.enter();
    assert(backdrop(page, 120000) == usual_panel && page.wantedDids(120000) == 3);
}

static void automaticCar() {
    Temperatures page;
    page.deliver(0, Automatic, 1000);
    assert(page.wantedDids(1000) == 3 && backdrop(page, 1000) == usual_panel);
    // the gearbox itself outweighs what the property says
    Temperatures other;
    other.deliver(0, Manual, 1000);
    other.didReply(TempChannels::gearbox, 132, 1100);
    assert(other.wantedDids(4000) == 3 && backdrop(other, 1100) == usual_panel);
}

int main() {
    manualCar();
    silentGearbox();
    automaticCar();
    puts("Temperatures kinds of gearbox passed");
}
