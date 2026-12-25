// SPDX-License-Identifier: GPL-3.0-only
// the image models that the drawn styles share: both backdrops, the state and rows of glyphs
#ifndef APPS_BATTERY_BATTERY_BATTERY_SET_HPP
#define APPS_BATTERY_BATTERY_BATTERY_SET_HPP
#include "apps/battery/battery/view.hpp"
#include "platform/sport-page/rows.hpp"

namespace battery {

// panel/numbers_row.py and art/words.py draw the images in these orders
template<unsigned last> struct BatterySet : sport_page::RowSet<200, last> {
    enum { left_panels = 55000, right_panel = 55002, words_base = 55003 };
    enum Drain { no_drain, minutes, hours, none };
    using sport_page::ImageSet<200, last>::at;
    typedef sport_page::RowSet<200, last> Rows;

    void number(unsigned model, unsigned base, unsigned cells, const Value& v) {
        Rows::number(model, base, cells, v.number, v.valid);
    }
    void tenths(unsigned model, unsigned base, unsigned cells, const Value& v) {
        Rows::tenths(model, base, cells, v.number, v.valid);
    }

    // the minutes or hours in three cells and their unit behind them, or one word
    void drain(unsigned model, unsigned base, unsigned words, const View& v) {
        const bool any = !v.drain.valid || v.drain.number > 0;
        if (any) number(model, base, 3, v.drained());
        else for (unsigned i = 0; i < 3; ++i) at(model + i) = base + Rows::blank;
        at(model + 3) = words + (!any ? none : !v.drain.valid ? no_drain : v.hours() ? hours : minutes);
    }

    // models 200 to 202: the panels and the state
    void frame(const View& v, bool fahrenheit) {
        at(200) = left_panels + fahrenheit;
        at(201) = right_panel;
        at(202) = words_base + v.state;
    }
};

}
#endif
