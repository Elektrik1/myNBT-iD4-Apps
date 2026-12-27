// SPDX-License-Identifier: GPL-3.0-only
// a channel that is one byte of a longer reply
#include "platform/sport-channels/sport-channels.hpp"
#include "platform/sport-reader/metrics.hpp"
#include <assert.h>

const sport::Channel sport::channels[] = {{0x19, 0x400B, 1}};
const unsigned sport::channelCount = 1;

using namespace sport;

int main() {
    ChannelScale c;
    char good[] = "19 400B 1 1 1 0 0 at:2/4", late[] = "19 400B 1 1 1 0 0 at:4/4", wide[] = "19 400B 2 1 1 0 0 at:2/4",
         word[] = "19 400B 1 1 1 0 0 at:2/4x", list[] = "19 400B 1 1 1 0 0 list";
    assert(!parseLine(late, c) && !parseLine(wide, c) && !parseLine(word, c));
    assert(parseLine(list, c) && c.listed && !c.part.size);
    assert(parseLine(good, c) && !c.listed && c.part.at == 2 && c.part.size == 4);
    const Channel mode = {c.ecu, c.did, c.bytes};
    loadedChannels()[0] = mode;
    loadedParts()[0] = c.part;
    channelsLoaded() = true;
    uint8_t reply[] = {0xF0, 0x63, 0x71, 1, 0x0F, 0x0B, 0x19, 0, 7, 0x62, 0x40, 0x0B, 9, 8, 2, 7};
    Reading r;
    assert(decode(0, reply, sizeof reply, r) == kValue && r.raw == 2 && r.bytes == 1);
    reply[11] = 0x0C;
    assert(decode(0, reply, sizeof reply, r) == kBad);
    reply[11] = 0x0B;
    reply[8] = 6;
    assert(decode(0, reply, sizeof reply - 1, r) == kBad);
    puts("part of a reply passed");
}
