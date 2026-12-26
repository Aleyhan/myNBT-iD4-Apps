// SPDX-License-Identifier: GPL-3.0-only
// a bar up or down from zero for each cylinder, with iDrive's own words around them
#ifndef APPS_CYLINDER_BALANCE_CLASSIC_CLASSIC_HPP
#define APPS_CYLINDER_BALANCE_CLASSIC_CLASSIC_HPP
#include "apps/cylinder-balance/balance/balance.hpp"
#include "platform/sport-page/classic.hpp"

namespace sport_page {
// layout.py draws the images and places the words in this order
struct Models : ClassicSet<31, 40, 28> {
    enum { grids = 55000, no_bar = 55002, zero_bar = 55023, steps = 20 };
    enum Word { title, unit, state, top, zero, bottom, values, numbers = values + balance::places,
                rpm = numbers + balance::places, rpm_unit, heat, heat_unit, far_name, far_value };

    static int level(const balance::Value& v, unsigned range) {
        const int whole = int(range) * 100, sign = v.number < 0 ? -1 : 1;
        const int size = (v.number * sign * steps + whole / 2) / whole;
        return sign * (size > steps ? int(steps) : size);
    }

    // hundredths below ten, tenths above; microseconds are whole
    void reading(unsigned index, const balance::Value& v, balance::Kind kind) {
        const int size = v.number < 0 ? -v.number : v.number, round = v.number < 0 ? -1 : 1;
        if (kind == balance::microseconds) whole(index, (v.number + 50 * round) / 100, v.valid);
        else if (size < 1000) fraction(index, v.number, v.valid, 2);
        else fraction(index, (v.number + 5 * round) / 10, v.valid, 1);
    }

    void scale(const balance::View& v) {
        static const char* const names[] = {"mg/stroke", "1/s\xB2", "\xB5s"};
        const bool known = v.fitted && v.state != balance::View::unset;
        word(title, v.kind == balance::correction ? "Fuel correction" : "Rough running");
        word(unit, names[v.kind]);
        word(zero, "0");
        whole(top, int(v.range), known);
        whole(bottom, -int(v.range), known);
        if (known) return;
        word(top, "");
        word(bottom, "");
    }

    // the cylinders stand in the middle of the eight places
    void cylinders(const balance::View& v) {
        const unsigned from = (balance::places - v.fitted) / 2;
        for (unsigned i = 0; i < v.fitted; ++i) {
            const balance::Value& value = v.cylinder[i];
            at(33 + from + i) = value.valid ? unsigned(zero_bar + level(value, v.range)) : unsigned(no_bar);
            reading(values + from + i, value, v.kind);
            whole(numbers + from + i, int(i) + 1, true);
        }
        const int far = v.farthest();
        if (far < 0) return;
        snprintf(texts[far_name], word_size, "Cylinder %d", far + 1);
        reading(far_value, v.cylinder[far], v.kind);
    }

    void select(const balance::View& v, const units::Choice& u) {
        static const char* const states[balance::View::states] = {"", "No engine set", "Waiting", "No cylinders",
            "Engine off", "Only at idle", "Engine cold", "Average at idle"};
        at(31) = grids;
        at(32) = grids + 1;
        for (unsigned i = 0; i < balance::places; ++i) at(33 + i) = no_bar;
        word(state, states[v.state]);
        whole(rpm, v.car.rpm.number, v.car.rpm.valid);
        word(rpm_unit, "rpm");
        whole(heat, u.fahrenheit ? units::fahrenheit(v.car.coolant.number) : v.car.coolant.number, v.car.coolant.valid);
        word(heat_unit, u.fahrenheit ? "\xB0" "F" : "\xB0" "C");
        if (v.state == balance::View::unset || v.state == balance::View::nothing) return;
        scale(v);
        cylinders(v);
    }
};
}
#endif
