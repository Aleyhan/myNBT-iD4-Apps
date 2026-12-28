// SPDX-License-Identifier: GPL-3.0-only
// the image models of M Gauges and M Bars, which differ only in the shape of the level; art/drawn_panel.py places them
#ifndef APPS_OIL_PRESSURE_OIL_DRAWN_HPP
#define APPS_OIL_PRESSURE_OIL_DRAWN_HPP
#include "apps/oil-pressure/oil/scale.hpp"
#include "platform/sport-page/dial.hpp"
#include "platform/sport-page/rows.hpp"

namespace oil {

// levels: the first image of the dial or bar, whose marks follow its sectors
template<unsigned levels> struct DrawnSet : sport_page::RowSet<200, 251> {
    enum { panels = 55000, columns = 55002, state_words = 55004, small = 55010, bands = 55030 };
    enum { large = 55080, medium = 55100 };
    enum { marks = levels + sport_page::dial::sectors * sport_page::dial::states };
    enum { bar_cells = 4, psi_cells = 3, pressure_models = bar_cells + psi_cells };
    enum { oil_from = 40, oil_span = 110, speed_span = 7000, band_sectors = 6 };
    enum { band_blades = band_sectors * sport_page::dial::blades };

    void sectors(unsigned model, unsigned base, unsigned count, unsigned lit) {
        for (unsigned i = 0; i < count; ++i) at(model + i) = sport_page::dial::image(base, i, lit);
    }

    // bar with a tenth in the first cells or whole psi in the others
    void pressure(unsigned model, unsigned base, const Value& v, bool psi) {
        for (unsigned i = 0; i < pressure_models; ++i) at(model + i) = base + (i == 1 ? narrow : blank);
        if (psi) number(model + bar_cells, base, psi_cells, Scale::psi(v.number), v.valid);
        else tenths(model, base, 2, (v.number + 5) / 10, v.valid);
    }

    void select(const View& v, const units::Choice& u) {
        const Scale scale(u.psi);
        at(200) = panels + u.psi;
        at(201) = columns + u.fahrenheit;
        at(202) = state_words + (v.state == View::running ? unsigned(View::nothing) : unsigned(v.state));
        at(203) = marks + (v.lowest.valid ? 1 + scale.level(v.lowest, sport_page::dial::count) : 0);
        sectors(204, levels, sport_page::dial::sectors, scale.level(v.now, sport_page::dial::count));
        pressure(212, large, v.now, u.psi);
        pressure(212 + pressure_models, medium, v.lowest, u.psi);
        pressure(212 + 2 * pressure_models, medium, v.highest, u.psi);
        const int heat = u.fahrenheit ? units::fahrenheit(v.celsius.number) : v.celsius.number;
        number(233, small, 3, heat, v.celsius.valid);
        const unsigned warm = v.celsius.valid ? level(v.celsius.number - oil_from, oil_span, band_blades) : 0;
        sectors(236, bands, band_sectors, warm);
        number(242, small, 4, v.rpm.number, v.rpm.valid);
        sectors(246, bands, band_sectors, v.rpm.valid ? level(v.rpm.number, speed_span, band_blades) : 0);
    }
};

}
#endif
