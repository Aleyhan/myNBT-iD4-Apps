// SPDX-License-Identifier: GPL-3.0-only
// the pressure on a factory-style gauge, with its extremes, the oil's temperature and the engine speed in rows
#ifndef APPS_OIL_PRESSURE_CLASSIC_CLASSIC_HPP
#define APPS_OIL_PRESSURE_CLASSIC_CLASSIC_HPP
#include "apps/oil-pressure/oil/oil.hpp"
#include "platform/sport-page/classic.hpp"

namespace sport_page {
// layout.py places the words in this order
struct Models : ClassicSet<31, 42, 20> {
    enum { rule = 63533, rows = 4 };
    enum Word { marks, value = 5, unit, names, values = names + rows, row_units = values + rows,
                state = row_units + rows };

    void pressure(unsigned index, const oil::Value& v, bool imperial) {
        if (imperial) whole(index, oil::Scale::psi(v.number), v.valid);
        else fraction(index, (v.number + 5) / 10, v.valid, 1);
    }

    void row(unsigned i, const char* name, const char* unit_name) {
        word(names + i, name);
        word(row_units + i, unit_name);
    }

    void select(const oil::View& v, const units::Choice& u) {
        static const char* const states[oil::View::states] = {"", "No engine set", "Waiting", "Engine off", ""};
        const char* const unit_name = u.psi ? "psi" : "bar";
        at(31) = 55000;
        gauge(32, 55001, oil::Scale(u.psi).level(v.now, dial::count), v.now.valid);
        for (unsigned i = 0; i < 3; ++i) at(40 + i) = rule;
        const int end = u.psi ? oil::Scale::psi_end : oil::Scale::bar_end / 100;
        for (int i = 0; i < 5; ++i) whole(marks + i, end * i / 4, true);
        pressure(value, v.now, u.psi);
        word(unit, unit_name);
        row(0, "Lowest", unit_name);
        row(1, "Highest", unit_name);
        row(2, "Engine oil", u.fahrenheit ? "\xB0" "F" : "\xB0" "C");
        row(3, "Engine speed", "rpm");
        pressure(values, v.lowest, u.psi);
        pressure(values + 1, v.highest, u.psi);
        whole(values + 2, u.fahrenheit ? units::fahrenheit(v.celsius.number) : v.celsius.number, v.celsius.valid);
        whole(values + 3, v.rpm.number, v.rpm.valid);
        word(state, states[v.state]);
    }
};
}
#endif
