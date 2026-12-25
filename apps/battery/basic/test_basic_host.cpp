// SPDX-License-Identifier: GPL-3.0-only
// the long bar, the plain figures and the three small bars
#include "apps/battery/test_models.hpp"
#include <stdio.h>

using namespace battery;

int main() {
    const Shown empty((View()));
    assert(empty.set.start == 200 && empty.set.count == 34 && empty.at(202) == 55003 && empty.at(206) == 55100);
    assert(empty.row(203, 55032) == "-" && empty.row(207, 55064, 6) == "-" && empty.row(213, 55064) == "-");
    assert(empty.row(216, 55064) == "-" && empty.at(219) == 55230 && empty.at(224) == 55190);

    const Shown full(charging());
    assert(full.row(203, 55032) == "82" && full.at(206) == 55133 && full.row(207, 55064, 6) == "6.4");
    assert(full.row(213, 55064) == "18" && full.row(216, 55064).empty() && full.at(219) == 55233);
    assert(full.row(220, 55064, 4) == "14.4" && full.at(224) == 55212 && full.row(225, 55064, 4) == "14.6");
    assert(full.at(229) == 55213 && full.row(230, 55064) == "32" && full.at(233) == 55195);

    const Shown low(supplying(), true);
    assert(low.at(200) == 55001 && low.row(203, 55048) == "34" && low.at(206) == 55155);
    assert(low.row(207, 55064, 6) == "118.6" && low.row(213, 55064) == "25" && low.row(216, 55064) == "12");
    assert(low.at(219) == 55232 && low.row(225, 55064, 4) == "-" && low.at(229) == 55190 && low.at(233) == 55190);
    puts("Battery basic verified");
}
