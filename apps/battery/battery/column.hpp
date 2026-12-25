// SPDX-License-Identifier: GPL-3.0-only
// the right side of the M styles, drawn by art/column.py
#ifndef APPS_BATTERY_BATTERY_COLUMN_HPP
#define APPS_BATTERY_BATTERY_COLUMN_HPP
#include "apps/battery/battery/battery_set.hpp"
#include "platform/sport-page/dial.hpp"

namespace battery {

// 18 models from first on; a bar from 11 to 16 V with a mark at the voltage that the engine unit wants
template<unsigned last, unsigned first> struct ColumnSet : BatterySet<last> {
    enum { bands = 55070, markers = 55120, drains = 55160, band_sectors = 6 };
    enum { band_blades = band_sectors * sport_page::dial::blades };

    unsigned volts_level(const Value& v) {
        return v.valid ? this->level(v.number - View::volts_from, View::volts_span, band_blades) : 0;
    }

    void column(const View& v, unsigned base) {
        this->tenths(first, base, 2, v.volts);
        const unsigned lit = volts_level(v.volts);
        for (unsigned i = 0; i < band_sectors; ++i) this->at(first + 4 + i) = sport_page::dial::image(bands, i, lit);
        this->at(first + 10) = markers + (v.wanted.valid ? 1 + volts_level(v.wanted) : 0);
        this->number(first + 11, base, 3, v.alternator);
        this->drain(first + 14, base, drains, v);
    }
};

}
#endif
