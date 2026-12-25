// SPDX-License-Identifier: GPL-3.0-only
// the first screen's rows: units with present faults, with stored ones, those without any in one row, then the rest
#ifndef APPS_FAULT_CODES_PAGE_OVERVIEW_HPP
#define APPS_FAULT_CODES_PAGE_OVERVIEW_HPP

#include "apps/fault-codes/page/records.hpp"

namespace faults {
class Overview {
public:
    enum { clean_row = -1, no_row = -2 };

    Overview() : rows(0), clean(0), faulty(0), faults(0), partial(false) {}

    explicit Overview(const Result& result) : rows(0), clean(0), faulty(0), faults(0), partial(false) {
        add(result, with_present);
        add(result, with_stored);
        for (unsigned i = 0; i < result.units; ++i) clean += group(result, i) == without;
        if (clean) row_[rows++] = clean_row;
        add(result, unread);
    }

    // the unit's place in the result, clean_row or no_row
    int unit(int row) const { return row >= 0 && unsigned(row) < rows ? row_[row] : int(no_row); }

    static bool isClean(const Result& result, unsigned place) { return group(result, place) == without; }

    unsigned rows, clean, faulty, faults;
    bool partial;  // a unit's answer was cut, so there may be more

private:
    enum Group { with_present, with_stored, without, unread };

    static Group group(const Result& result, unsigned place) {
        const UnitResult& unit = result.unit[place];
        if (unit.count || unit.omitted) return unit.present ? with_present : with_stored;
        return unit.state == ok ? without : unread;
    }

    void add(const Result& result, Group wanted) {
        for (unsigned i = 0; i < result.units; ++i) {
            if (group(result, i) != wanted) continue;
            row_[rows++] = int(i);
            if (wanted == unread) continue;
            ++faulty;
            faults += result.unit[i].count + result.unit[i].omitted;
            partial = partial || result.unit[i].state == incomplete;
        }
    }

    int row_[kMostUnits + 1];
};
}
#endif
