// SPDX-License-Identifier: GPL-3.0-only
// values at a place inside a longer reply: the battery sensor's voltage, current and temperature come from one
#include "platform/sport-channels/sport-channels.hpp"
#include "platform/sport-reader/session.hpp"
#include <assert.h>

using namespace sport;
const Channel sport::channels[] = {{0x12, 1, 2}, {0x12, 2, 2}, {0x12, 3, 2}, {0x12, 4, 2}};
const unsigned sport::channelCount = 4;

static const char table[] = "12 402B 2 0.00025 1 6 0 @2\n12 402B 2 0.08 1 -200 0 @4\n12 402B 2 0.1 1 0 1 @0\n"
                            "12 4604 2 0.125 1 0 1\n";
// 28 bytes as an N20 sent them while its battery was charged, behind the frame of the head unit's tunnel
static const uint8_t battery[] = {0xF0, 0x63, 0x71, 1, 0x0F, 0x0B, 0x12, 0, 31, 0x62, 0x40, 0x2B, 0x00, 0x14,
    0x8A, 0xF8, 0x09, 0x50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

static void ask(Session& s, unsigned mask, long long now) {
    assert(s.queue(mask, now) && s.begin(mask, now));
    s.sent(true, now + 1);
}

static void together() {
    ChannelScale scales[4];
    assert(parseChannels(table, scales, 4) && scales[0].place == 3 && scales[2].place == 1 && !scales[3].place);
    Session s;
    Samples out;
    ask(s, 15, 1000);
    const std::vector<uint8_t> asked = s.request();
    assert(asked.size() == 12 && asked[10] == 0x40 && asked[11] == 0x2B);
    Session cut(s), refused(s), part(s);
    s.receive(battery, sizeof battery, 1010);
    assert(s.take(out, 1011) && out.time_ms[0] == 1010 && out.time_ms[1] == 1010 && out.time_ms[2] == 1010);
    const double volts = scaled(scales[0], out.raw[0]), amps = scaled(scales[1], out.raw[1]);
    assert(volts > 14.89 && volts < 14.9 && amps > -9.3 && amps < -9.2 && scaled(scales[2], out.raw[2]) == 2);
    // the reply is not asked again for its other values
    assert(!out.time_ms[3] && s.queue(15, 1300) && s.metric() == 3);
    // a reply that ends before the current
    uint8_t brief[17];
    memcpy(brief, battery, sizeof brief);
    brief[8] = 8;
    cut.receive(brief, sizeof brief, 1010);
    assert(cut.status() == kExchange);
    // a unit without this reply takes all three away, and the rest goes on
    const uint8_t no[] = {0xF0, 0x63, 0x71, 1, 0x0F, 0x0B, 0x12, 0, 3, 0x7F, 0x22, 0x31};
    refused.receive(no, sizeof no, 1010);
    Samples none;
    assert(refused.take(none, 1011) && none.refused == 7 && refused.queue(15, 1300) && refused.metric() == 3);
    // the page can want fewer of them
    part.restrictTo(9);
    part.receive(battery, sizeof battery, 1010);
    Samples one;
    assert(part.take(one, 1011) && one.time_ms[0] && !one.time_ms[1] && !one.time_ms[2]);
}

static void lines() {
    ChannelScale s[2];
    assert(!parseChannels("12 402B 2 1 1 0 0 @2\n12 402B 1 1 1 0 0 @2\n", s, 2));
    assert(!parseChannels("12 402B 2 1 1 0 0 @\n-\n", s, 2) && !parseChannels("12 402B 2 1 1 0 0 @-1\n-\n", s, 2));
    assert(!parseChannels("12 402B 2 1 1 0 0 @201\n-\n", s, 2) && !parseChannels("12 402B 2 1 1 0 0 2\n-\n", s, 2));
    assert(parseChannels("12 402B 2 1 1 0 0 @2\n12 402B 2 1 1 0 0 list\n", s, 2) && s[1].listed && !s[1].place);
}

int main() {
    lines();
    FILE* file = fopen("places.test", "w");
    assert(file && fputs(table, file) >= 0 && !fclose(file) && loadTable("places.test") && validTable());
    unlink("places.test");
    together();
    puts("values inside longer replies passed");
}
