// SPDX-License-Identifier: GPL-3.0-only
// the pressure above the air around, its extremes, the oil sensor and what is asked when
#include "apps/oil-pressure/oil/oil.hpp"
#include <assert.h>
#include <stdio.h>

using namespace oil;

static const char* const n55 = "12 586F 2 1 1 0 1\n12 4201 2 0.0390625 1 0 0\n12 4425 2 0.1 1 0 1\n";

static Value known(int number) {
    const Value v = {number, true};
    return v;
}

static void install(Readings& r) {
    sport::ChannelScale scales[channels];
    assert(sport::parseChannels(n55, scales, channels));
    r.useChannels(scales);
}

static void standing() {
    Readings r;
    assert(!r.wanted(1000) && r.view().state == View::unset);
    install(r);
    assert(r.wanted(1000) == 7 && r.view().state == View::waiting);
    // an M2 with its engine off: 999 hPa of oil in 999 hPa of air
    assert(r.reply(pressure, 0x03E7, 1000) && !r.view().now.valid && r.reply(ambient, 25574, 1100));
    r.car(known(0), known(60), 1200);
    assert(r.view().state == View::off && r.view().now.number == 0 && !r.view().lowest.valid);
    assert(r.wanted(1200) == 5 && r.wanted(31100) == 7);
}

static void running() {
    Readings r;
    install(r);
    r.reply(ambient, 25574, 900);
    r.car(known(700), known(80), 1000);
    // the first seconds after the start are no lowest value
    assert(r.reply(pressure, 1200, 2000) && r.view().state == View::running && !r.view().lowest.valid);
    assert(r.reply(pressure, 0x0B00, 7000) && r.reply(pressure, 0x153C, 7300) && r.reply(pressure, 3000, 7600));
    r.car(known(2500), known(80), 7700);
    View v = r.view();
    assert(v.now.number == 200 && v.lowest.number == 182 && v.highest.number == 444);
    // the engine's own oil sensor comes before what iDrive says, unless it answers zero
    assert(v.celsius.number == 80 && r.reply(sensor, 931, 7800) && r.view().celsius.number == 93);
    assert(r.wanted(7900) == 1 && !r.reply(sensor, 0, 8000) && r.view().celsius.number == 80);
    r.car(known(2500), known(80), 10200);
    assert(r.view().state == View::waiting && r.view().lowest.number == 182);
    assert(!r.reply(pressure, 0x8000, 10300) && !r.reply(pressure, 0x7FFF, 10300) && !r.view().now.valid);
    r.refuse(pressure);
    assert(!(r.wanted(10400) & 1));
    r.reset();
    assert(!r.view().lowest.valid && (r.wanted(10500) & 1));
}

int main() {
    standing();
    running();
    puts("oil pressure readings verified");
}
