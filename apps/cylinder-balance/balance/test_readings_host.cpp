// SPDX-License-Identifier: GPL-3.0-only
// the kinds of engines, what counts as idle, the means and the scale of the bars
#include "apps/cylinder-balance/balance/readings.hpp"
#include <assert.h>
#include <stdio.h>

using namespace balance;

static const char* const diesel = "12 5591 2 0.003052 1 -100 0 list\n12 5592 2 0.003052 1 -100 0 list\n"
    "12 5593 2 0.003052 1 -100 0 list\n12 5594 2 0.003052 1 -100 0 list\n12 5595 2 0.003052 1 -100 0 list\n"
    "12 5596 2 0.003052 1 -100 0 list\n-\n-\n12 5956 1 1 1 0 0 list\n";
static const char* const n20 = "12 4A30 2 0.00710545 1 0 1\n12 4A35 2 0.00710545 1 0 1\n"
    "12 4A34 2 0.00710545 1 0 1\n12 4A32 2 0.00710545 1 0 1\n-\n-\n-\n-\n-\n";
static const char* const n63 = "12 4A30 4 0.25 1 0 1\n12 4A46 4 0.25 1 0 1\n12 4A33 4 0.25 1 0 1\n"
    "12 4A32 4 0.25 1 0 1\n12 4A34 4 0.25 1 0 1\n12 4A31 4 0.25 1 0 1\n12 4A45 4 0.25 1 0 1\n"
    "12 4A35 4 0.25 1 0 1\n-\n";

static void install(Readings& r, const char* text) {
    sport::ChannelScale scales[channels];
    assert(sport::parseChannels(text, scales, channels));
    r.useChannels(scales);
}

static Car car(int rpm, int kmh, int coolant) {
    const Car c = {{rpm, true}, {kmh, true}, {coolant, true}};
    return c;
}

static void dieselCounts() {
    Readings r;
    assert(!r.wanted() && r.view().state == View::unset);
    install(r, diesel);
    // six descriptions are no proof of six cylinders
    assert(r.wanted() == 1u << count && r.view().kind == correction && !r.view().fitted);
    r.expire(car(780, 0, 90), 1000);
    assert(r.view().state == View::waiting);
    assert(!r.reply(count, 0, 1100) && !r.reply(count, 5, 1100) && r.reply(count, 4, 1100));
    assert(r.wanted() == 15 && r.view().fitted == 4);
    Readings refused;
    install(refused, diesel);
    refused.expire(car(780, 0, 90), 1000);
    refused.refuse(count);
    assert(!refused.wanted() && refused.view().state == View::uncounted);
}

static void idle() {
    Readings r;
    install(r, diesel);
    r.reply(count, 6, 500);
    r.expire(car(780, 0, 90), 1000);
    // the first seconds of an idle belong to what was before
    assert(r.reply(0, 33094, 3000) && r.view().state == View::waiting);
    // 32766 is the middle of the scale: 2 mg more is 655 steps
    assert(r.reply(0, 32766 + 655, 5000) && r.reply(0, 32766 + 328, 5500) && r.reply(5, 32766 - 1966, 6000));
    r.expire(car(780, 0, 90), 6100);
    View v = r.view();
    assert(v.state == View::idle && v.fitted == 6 && v.cylinder[0].number == 150 && v.cylinder[5].number == -600);
    assert(!v.cylinder[1].valid && v.range == 10 && v.farthest() == 5);
    r.expire(car(780, 0, 40), 6200);
    assert(r.view().state == View::cold);
    // a missing signal gives the ends of the range and takes the mean away, as a refusal does
    assert(!r.reply(1, 0, 6300) && !r.reply(1, 65535, 6300) && !r.view().cylinder[1].valid);
    assert(r.reply(1, 32766, 6310) && r.view().cylinder[1].valid && !r.reply(1, 0, 6320));
    assert(!r.view().cylinder[1].valid && r.reply(2, 32766, 6330) && r.view().cylinder[2].valid);
    r.refuse(2);
    assert(!r.view().cylinder[2].valid && r.wanted() == 59);
    r.expire(car(780, 0, 90), 15600);
    assert(!r.view().cylinder[0].valid && r.view().cylinder[5].valid);
    // driving, revving and the end of the engine take everything away, and the next idle starts afresh
    r.expire(car(1500, 40, 90), 15700);
    assert(r.view().state == View::away && !r.view().cylinder[5].valid && r.view().range == 10);
    r.expire(car(2000, 0, 90), 15800);
    assert(r.view().state == View::away);
    r.expire(car(0, 0, 90), 15900);
    assert(r.view().state == View::off);
    r.expire(Car(), 16000);
    assert(r.view().state == View::waiting);
}

static void petrol() {
    Readings four, eight;
    install(four, n20);
    assert(four.wanted() == 15 && four.view().kind == per_second && four.view().fitted == 4);
    install(eight, n63);
    assert(eight.wanted() == 255 && eight.view().kind == microseconds && eight.view().fitted == 8);
    four.expire(car(700, 0, 90), 1000);
    eight.expire(car(550, 0, 90), 1000);
    assert(four.reply(1, 0xFF9C, 5000) && !four.reply(2, 0x7FFF, 5000) && !four.reply(2, 0x8000, 5000));
    assert(eight.reply(7, 0xFFFFFD6Fu, 5000) && !eight.reply(0, 0x7FFFFFFF, 5000));
    assert(!eight.reply(0, 0x80000000u, 5000));
    assert(four.view().cylinder[1].number == -71 && four.view().range == 5);
    const View v = eight.view();
    assert(v.cylinder[7].number == -16425 && v.range == 200 && v.farthest() == 7);
}

// only the last sixteen count
static void mean() {
    Readings r;
    install(r, n20);
    r.expire(car(700, 0, 90), 1000);
    for (unsigned i = 0; i < 20; ++i) r.reply(0, i < 4 ? 30000 : 1000 + (i % 2) * 200, 5000 + i * 100);
    assert(r.view().cylinder[0].number == 782);
}

int main() {
    dieselCounts();
    idle();
    petrol();
    mean();
    puts("cylinder readings verified");
}
