// SPDX-License-Identifier: GPL-3.0-only
// for the tests of the drawn styles: rows of glyphs read back as text, and the readings they show
#ifndef APPS_BATTERY_TEST_MODELS_HPP
#define APPS_BATTERY_TEST_MODELS_HPP
#include "apps/battery/style.hpp"
#include <assert.h>
#include <string.h>
#include <string>

namespace battery {

inline Value known(int number) {
    const Value v = {number, true};
    return v;
}

inline View charging() {
    View v = View();
    v.state = View::charging;
    v.percent = known(82);
    v.volts = known(144);
    v.amps = known(64);
    v.celsius = known(180);
    v.alternator = known(32);
    v.wanted = known(146);
    v.drain = known(0);
    return v;
}

inline View supplying() {
    View v = charging();
    v.state = View::supplying;
    v.percent = known(34);
    v.volts = known(121);
    v.amps = known(1186);
    v.celsius = known(-40);
    v.alternator = known(0);
    v.wanted = Value();
    v.drain = known(720);
    return v;
}

struct Shown {
    sport_page::Models set;
    const unsigned* ids;
    explicit Shown(const View& v, bool fahrenheit = false) : ids(set.ids) {
        units::Choice choice = units::metric_units();
        choice.fahrenheit = fahrenheit;
        set.select(v, choice);
    }
    unsigned at(unsigned model) const { return ids[model - sport_page::Models::start]; }

    // the text of a row of cells whose first model is the rightmost one
    std::string row(unsigned model, unsigned base, unsigned cells = 3) const {
        static const char glyphs[] = "0123456789- . :>";
        std::string shown;
        for (unsigned i = cells; i--;) {
            const unsigned glyph = at(model + i) - base;
            assert(glyph < 16);
            if (glyph != 11 && glyph != 13) shown += glyphs[glyph];
        }
        return shown;
    }

    // the sectors of a bar or dial, or the slices of the battery, which count their lit parts together
    unsigned lit(unsigned model, unsigned base, unsigned sectors, unsigned states) const {
        unsigned total = 0;
        for (unsigned i = 0; i < sectors; ++i) {
            const unsigned state = at(model + i) - base - i * states;
            assert(state < states);
            total += state > states - 2 ? states - 2 : state;
        }
        return total;
    }

    void column(unsigned first, const char* volts, unsigned blades, unsigned mark, const char* alternator,
                const char* drain, unsigned word) const {
        assert(row(first, 55032, 4) == volts && lit(first + 4, 55070, 6, 8) == blades);
        assert(at(first + 10) == 55120 + mark && row(first + 11, 55032) == alternator);
        assert(row(first + 14, 55032) == drain && at(first + 17) == 55160 + word);
    }
};

}
#endif
