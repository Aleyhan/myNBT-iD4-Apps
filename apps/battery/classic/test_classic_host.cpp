// SPDX-License-Identifier: GPL-3.0-only
// the words of the list, a low charge in orange and the battery's picture
#include "apps/battery/test_models.hpp"
#include <stdio.h>

using namespace battery;

static void reads(const Shown& s, unsigned first, const char* const* expected, unsigned count) {
    for (unsigned i = 0; i < count; ++i) assert(!strcmp(s.set.texts[first + i], expected[i]));
}

int main() {
    const Shown empty((View()));
    assert(empty.set.start == 31 && empty.set.count == 12 && empty.set.text_start == 43 && empty.set.words == 16);
    const char* const nothing[] = {"Charge", "Voltage", "Current", "Alternator", "Temperature", "-", "-", "-", "-", "-",
                                   "%", "V", "A", "A", "\xB0" "C", ""};
    reads(empty, 0, nothing, 16);
    assert(empty.at(31) == 55000 && !empty.lit(32, 55001, 6, 6) && empty.at(38) == 63533 && empty.at(42) == 63533);

    const Shown full(charging());
    const char* const charged[] = {"Charging", "Alternator", "Temperature", "82", "14.4", "6.4", "32", "18"};
    reads(full, 2, charged, 8);
    assert(full.lit(32, 55001, 6, 6) == 20 && !*full.set.texts[15]);

    const Shown low(supplying(), true);
    const char* const drained[] = {"Supplying", "Alternator", "Temperature", "", "12.1", "118.6", "0", "25"};
    reads(low, 2, drained, 8);
    assert(low.lit(32, 55037, 6, 6) == 8 && !strcmp(low.set.texts[15], "34"));
    View v = View();
    v.state = View::unset;
    assert(!strcmp(Shown(v).set.texts[2], "No engine set"));
    puts("Battery list verified");
}
