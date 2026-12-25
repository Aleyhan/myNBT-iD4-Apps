// SPDX-License-Identifier: GPL-3.0-only
// rows of glyphs that change on their own, in the order in which panel/numbers_row.py draws a set
#ifndef PLATFORM_SPORT_PAGE_ROWS_HPP
#define PLATFORM_SPORT_PAGE_ROWS_HPP
#include "platform/sport-page/images.hpp"

namespace sport_page {
template<unsigned first, unsigned last> struct RowSet : ImageSet<first, last> {
    enum { blank = 11, point, narrow, colon, more, glyphs };

    // from the right: the tenth, the point and as many whole cells
    void tenths(unsigned model, unsigned base, unsigned cells, int value, bool valid) {
        this->at(model) = base + (valid ? value % 10 : blank - 1);
        this->at(model + 1) = base + (valid ? point : narrow);
        if (valid) return this->number(model + 2, base, cells, value / 10, true);
        for (unsigned i = 0; i < cells; ++i) this->at(model + 2 + i) = base + blank;
    }

    // from the right: seconds, a colon, minutes and a sign when it began before anyone looked
    void clock(unsigned model, unsigned base, unsigned seconds, bool valid, bool whole) {
        const unsigned minutes = seconds / 60 > 99 ? 99 : seconds / 60, rest = seconds % 60;
        const unsigned cells[] = {rest % 10, rest / 10, colon, minutes % 10, minutes / 10,
                                  unsigned(whole ? blank : more)};
        for (unsigned i = 0; i < 6; ++i)
            this->at(model + i) = base + (valid ? cells[i] : unsigned(i == 2 ? narrow : blank));
    }
};
}
#endif
