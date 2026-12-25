// SPDX-License-Identifier: GPL-3.0-only
// the battery's slices, readings and column while it charges, supplies and without data
#include "apps/battery/test_models.hpp"
#include <stdio.h>

using namespace battery;

static std::string amps(const Shown& s) {
    return s.at(209) == 55011 ? s.row(203, 55016, 6) : s.row(203, 55016, 6) + "none";
}

int main() {
    const Shown empty((View()));
    assert(empty.set.start == 200 && empty.set.count == 41 && empty.at(202) == 55003 && amps(empty) == "none");
    assert(empty.row(217, 55048) == "-" && empty.row(220, 55032) == "-");
    assert(!empty.lit(211, 55200, 6, 6) && empty.at(210) == 55170);
    empty.column(223, "-", 0, 0, "-", "-", 0);

    const Shown full(charging());
    assert(full.at(200) == 55000 && full.at(202) == 55006 && amps(full) == "6.4" && full.row(217, 55048) == "82");
    assert(full.row(220, 55032) == "18" && full.lit(211, 55200, 6, 6) == 20);
    full.column(223, "14.4", 24, 27, "32", "", 3);

    const Shown low(supplying(), true);
    assert(low.at(200) == 55001 && low.at(202) == 55007 && amps(low) == "118.6" && low.row(217, 55180) == "34");
    assert(low.row(220, 55032) == "25" && low.lit(211, 55236, 6, 6) == 8);
    low.column(223, "12.1", 8, 0, "0", "12", 2);

    View v = charging();
    v.percent = known(100);
    v.volts = known(172);
    v.wanted = known(162);
    v.drain = known(15);
    const Shown most(v);
    assert(most.row(217, 55048) == "100" && most.lit(211, 55200, 6, 6) == 24);
    most.column(223, "17.2", 36, 37, "32", "15", 1);
    // without an engine set the charge still comes from iDrive
    v = View();
    v.state = View::unset;
    v.percent = known(82);
    const Shown unset(v);
    assert(unset.at(202) == 55004 && amps(unset) == "none" && unset.row(217, 55048) == "82");
    puts("Battery bars verified");
}
