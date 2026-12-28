// SPDX-License-Identifier: GPL-3.0-only
// the size of the tank from its file, and the bar and scale of the style that was built with it
#include "apps/trip-and-fuel/style.hpp"
#include <assert.h>
#include <string.h>

using namespace trip;

static Tank read(const char* text) {
    const char* const path = "tank-test";
    FILE* file = fopen(path, "w");
    assert(file && fputs(text, file) >= 0 && fclose(file) == 0);
    Tank tank;
    tank.load(path);
    remove(path);
    return tank;
}

static Values with(int litres, int size) {
    Values v = Values();
    v.tank.value = litres;
    v.tank.stamp = 1;
    v.size.litres = size;
    return v;
}

int main() {
    assert(read("57\n").litres == 57 && read("57").litres == 57 && read("120\n").full() == 120);
    const char* const bad[] = {"", "x", "29\n", "121\n", "570\n", "57 l", "-57\n"};
    for (unsigned i = 0; i < sizeof bad / sizeof *bad; ++i) assert(!read(bad[i]).chosen() && read(bad[i]).full() == 80);
    Tank none;
    none.load("no-such-file");
    assert(!none.chosen() && !Values().size.chosen());
    const units::Choice metric = units::metric_units(), us = units::resolve(units::imperial, units::Car());
    // 40 litres in a tank of 80 fill as much as 30 in one of 60, and the scale is another one
    const Models usual(with(40, 0), SportData(), metric), full(with(60, 60), SportData(), metric);
    const Models half(with(30, 60), SportData(), metric), gallons(with(30, 60), SportData(), us);
#if defined STYLE_CLASSIC
    const char* const litres[] = {"0", "15", "30", "45", "60"}, *const gal[] = {"0", "4", "8", "12", "16"};
    for (unsigned i = 0; i < 5; ++i) {
        assert(!strcmp(half.texts[Models::fuel_scale + i], litres[i]));
        assert(!strcmp(gallons.texts[Models::fuel_scale + i], gal[i]));
    }
    assert(!memcmp(half.ids + 10, usual.ids + 10, 8 * sizeof(unsigned)) && memcmp(half.ids, full.ids, sizeof half.ids));
#else
#if defined STYLE_GAUGES
    const unsigned bar = 41 - 31, sectors = 6, scale = 49 - 31, chosen = 55311, unset = 55173;
    assert(gallons.ids[scale] == chosen + 2);
#elif defined STYLE_BARS
    const unsigned bar = 42 - 31, sectors = 6, scale = 40 - 31, chosen = 55368, unset = 55162;
    assert(gallons.ids[scale] == chosen);
#else
    const unsigned bar = 45 - 32, sectors = 1, scale = 80 - 32, chosen = 57033, unset = 57020;
    assert(gallons.ids[scale] == chosen && half.ids[82 - 32] == 57034 && usual.ids[82 - 32] == 57023);
    assert(full.ids[bar] == 55097 + 40 && half.ids[bar] == 55097 + 20);
#endif
    assert(half.ids[scale] == chosen && usual.ids[scale] == unset);
    assert(!memcmp(half.ids + bar, usual.ids + bar, sectors * sizeof(unsigned)));
    assert(memcmp(half.ids + bar, full.ids + bar, sectors * sizeof(unsigned)));
#endif
    puts("Tank size passed");
}
