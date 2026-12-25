// SPDX-License-Identifier: GPL-3.0-only
// the dial, both large readings and the column
#include "apps/battery/test_models.hpp"
#include <stdio.h>

using namespace battery;

int main() {
    const Shown empty((View()));
    assert(empty.set.start == 200 && empty.set.count == 41 && empty.at(201) == 55002 && empty.at(202) == 55003);
    assert(empty.row(203, 55282, 6) == "-" && empty.row(217, 55250) == "-" && empty.row(220, 55298) == "-");
    assert(!empty.lit(209, 55170, 8, 8));
    empty.column(223, "-", 0, 0, "-", "-", 0);

    const Shown full(charging());
    assert(full.at(202) == 55006 && full.row(203, 55282, 6) == "6.4" && full.lit(209, 55170, 8, 8) == 39);
    assert(full.row(217, 55250) == "82" && full.row(220, 55298) == "18");
    full.column(223, "14.4", 24, 27, "32", "", 3);

    const Shown low(supplying(), true);
    assert(low.at(200) == 55001 && low.row(203, 55282, 6) == "118.6" && low.lit(209, 55170, 8, 8) == 16);
    assert(low.row(217, 55266) == "34" && low.row(220, 55298) == "25");
    low.column(223, "12.1", 8, 0, "0", "12", 2);
    puts("Battery gauges verified");
}
