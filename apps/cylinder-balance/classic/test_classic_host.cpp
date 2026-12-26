// SPDX-License-Identifier: GPL-3.0-only
// where the cylinders of each engine stand, their bars, and the words
#include "apps/cylinder-balance/classic/classic.hpp"
#include <assert.h>

using namespace sport_page;
using balance::View;

static View running(balance::Kind kind, unsigned fitted, unsigned range) {
    View v = View();
    v.state = View::idle;
    v.kind = kind;
    v.fitted = fitted;
    v.range = range;
    const balance::Car car = {{780, true}, {0, true}, {92, true}};
    v.car = car;
    return v;
}

static void set(View& v, unsigned i, int number) {
    v.cylinder[i].number = number;
    v.cylinder[i].valid = true;
}

static bool says(const Models& m, unsigned i, const char* text) { return !strcmp(m.texts[i], text); }

int main() {
    const units::Choice metric = units::metric_units();
    Models empty;
    empty.select(View(), metric);
    assert(empty.start == 31 && empty.count == 10 && empty.text_start == 41 && empty.words == 28);
    assert(empty.ids[0] == 55000 && empty.ids[1] == 55001 && empty.ids[2] == 55002);
    assert(says(empty, Models::title, ""));

    View six = running(balance::correction, 6, 5);
    set(six, 0, 150);
    set(six, 5, -1240);
    Models m;
    m.select(six, metric);
    assert(m.ids[2] == Models::no_bar && m.ids[3] == Models::zero_bar + 6 && m.ids[8] == Models::zero_bar - 20);
    assert(m.ids[9] == Models::no_bar && says(m, Models::values + 1, "1.50") && says(m, Models::values + 2, "-"));
    assert(says(m, Models::values + 6, "-12.4") && says(m, Models::numbers + 1, "1") && says(m, Models::numbers, ""));
    assert(says(m, Models::title, "Fuel correction") && says(m, Models::unit, "mg/stroke"));
    assert(says(m, Models::top, "5") && says(m, Models::bottom, "-5") && says(m, Models::state, "Average at idle"));
    assert(says(m, Models::far_name, "Cylinder 6") && says(m, Models::far_value, "-12.4"));
    assert(says(m, Models::rpm, "780") && says(m, Models::heat, "92"));

    View eight = running(balance::microseconds, 8, 200);
    set(eight, 7, -16425);
    Models v8;
    v8.select(eight, metric);
    assert(v8.ids[9] == Models::zero_bar - 16 && says(v8, Models::values + 7, "-164"));
    assert(says(v8, Models::numbers, "1"));
    assert(says(v8, Models::title, "Rough running") && says(v8, Models::unit, "\xB5s"));

    View none = running(balance::correction, 0, 5);
    none.state = View::waiting;
    Models waiting;
    waiting.select(none, metric);
    assert(says(waiting, Models::state, "Waiting") && says(waiting, Models::top, ""));
    assert(says(waiting, Models::far_name, ""));
    puts("Classic cylinder balance verified");
}
