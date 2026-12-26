// SPDX-License-Identifier: GPL-3.0-only
// which cars count as manual, and what the control units are asked then
#include "apps/xdrive/page/test_manual_car_host.hpp"

static const char* const Automatic = "{\"info\":{\"numberOfGears\":8,\"gearboxType\":2}}";

// anything but a clear manual keeps what an automatic car has to show
static void others() {
    const char* const texts[] = {Automatic, "{\"info\":{\"numberOfGears\":15,\"gearboxType\":15}}", NULL};
    for (const char* text : texts) {
        XDrive page;
        page.enter();
        page.expire(1000);
        page.deliver(Info, text, 1000);
        brake(page, 1, 1000);
        assert(page.wantedDids(1000) == identities);
        page.didReply(Dsc, 0x0F1BD0, 1001);
        page.didReply(Lmv, 0x0F1480, 1002);
        assert(page.wantedDids(1003) == 1u << Egs);
        page.expire(12000);
        page.press(OffButton, 12000);
        expect(page, 12000, "No xDrive data.", "", Neither, Dark);
        assert(!strcmp(page.text(5), "No answer: gearbox.") && !page.task(12000));
        page.didReply(Egs, 0x0F14B0, 12100);
        read(page, 12200, 1, 0x20);
        confirm(page, 12300);
        const char* const* args = page.task(12900);
        assert(args && !strcmp(args[1], "off") && !args[4]);
    }
}

// a gearbox that names itself proves an automatic, whatever the property says
static void contradicted() {
    XDrive page;
    page.enter();
    page.expire(1000);
    identify(page, 1000);
    page.deliver(Info, Manual, 1100);
    read(page, 1200, 1, 0x20);
    expect(page, 1200, Awd, "", On, Both);
    confirm(page, 1300);
    assert(!page.task(1900)[4]);
    page.enter();
    assert(page.wantedDids(2000) == identities);
}

static void silent() {
    XDrive page;
    page.enter();
    page.expire(1000);
    page.deliver(Info, Manual, 1000);
    page.didReply(Dsc, 0x0F1BD0, 1001);
    page.expire(12000);
    page.press(OffButton, 12000);
    expect(page, 12000, "No xDrive data.", "", Neither, Dark);
    assert(!strcmp(page.text(5), "No answer: transfer case."));
    // a refusal of the gearbox address is no reason to stop in a car without one
    page.enter();
    page.expire(20000);
    page.didRefused(Egs);
    assert(page.wantedDids(20000) == manual_units);
}

int main() {
    others();
    contradicted();
    silent();
    puts("xDrive kinds of gearbox passed");
}
