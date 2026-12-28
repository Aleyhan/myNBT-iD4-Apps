// SPDX-License-Identifier: GPL-3.0-only
// maps Favorites state to the twenty-three hybrid PNG models and thirty-five iDrive labels
#ifndef APPS_FAVORITES_PAGE_FORMAT_HPP
#define APPS_FAVORITES_PAGE_FORMAT_HPP
#include "apps/favorites/page/format_rdc.hpp"

namespace favorites {
struct View {
    unsigned ids[img_count];
    char texts[txt_count][sport_page::text_size];

    static unsigned clampIdx(int val, int low, int high, unsigned steps) {
        if (val <= low) return 0;
        if (val >= high) return steps;
        return unsigned(((val - low) * int(steps) + (high - low) / 2) / (high - low));
    }

    static unsigned checkImg(Level lv) {
        return lv == lvl_ok ? 55160u : lv == lvl_info ? 55161u : lv == lvl_warn ? 55162u :
               lv == lvl_crit ? 55163u : 55164u;
    }

    // converts CDS averageConsumption (1:L/100, 2:mpg UK, 3:mpg US, 4:km/L) to L/100
    static double avgL100(const Scalar& s) {
        const double v = s.value / 10.0;
        if (v <= 0.05) return 0.0;
        if (s.unit == 2) return 282.481 / v;
        if (s.unit == 3) return 235.215 / v;
        if (s.unit == 4) return 100.0 / v;
        return v;
    }

    // converts CDS averageSpeed (1:km/h, 2:mph) to km/h
    static int avgKmh(const Scalar& s) {
        const double v = (s.unit == 2 ? s.value * 1.60934 : double(s.value)) / 10.0;
        return int(v + 0.5);
    }

    void blank() {
        for (unsigned i = 0; i < img_count; ++i) ids[i] = 55199u;
        ids[im_bg_full] = 55000u;
        ids[im_bg_split] = 55002u;
        ids[im_bar_oil] = 55010u;
        ids[im_bar_cool] = 55040u;
        ids[im_bar_cons] = 55070u;
        ids[im_avg_mark] = 55126u;
        ids[im_bar_tank] = 55130u;
        ids[im_check_icon] = 55164u;
        ids[im_eng_badge] = 55165u;
        for (unsigned i = im_hl_boost; i <= im_hl_iat; ++i) ids[i] = 55180u;
        for (unsigned i = im_whl_fl; i <= im_whl_rr; ++i) ids[i] = 55193u;
        for (unsigned i = 0; i < txt_count; ++i) texts[i][0] = 0;
    }

    void renderFuelFooter(const State& s) {
        const bool moving = (s.sport.valid & SPORT_KMH) && s.sport.kmh >= 5;
        const int c10 = s.cons.tenths(s.sport.kmh, (s.sport.valid & SPORT_KMH) != 0);
        if (c10 >= 0) {
            snprintf(texts[tx_cons], 48, moving ? "%.1f L/100" : "%.1f L/h", c10 / 10.0);
            ids[im_bar_cons] = 55070u + clampIdx(c10, 0, 200, 26);
        } else snprintf(texts[tx_cons], 48, "--.-");
        if (s.avg_cons10.stamp) {
            const double l100 = avgL100(s.avg_cons10);
            snprintf(texts[tx_avg], 48, "%.1f", l100);
            ids[im_avg_mark] = 55100u + clampIdx(int(l100 * 10.0 + 0.5), 0, 200, 25);
        } else snprintf(texts[tx_avg], 48, "--.-");
        if (s.tank.stamp) {
            const bool res = s.tankLevel() >= lvl_warn;
            snprintf(texts[tx_tank], 48, res ? (s.turkish ? "%d L REZ" : "%d L RES") : "%d L", s.tank.value);
            ids[im_bar_tank] = 55130u + clampIdx(s.tank.value, 0, 60, 26);
        } else snprintf(texts[tx_tank], 48, "-- L");
        s.range.stamp ? snprintf(texts[tx_range], 48, "%d km", s.range.value) : snprintf(texts[tx_range], 48, "--- km");
        s.avg_spd10.stamp ? snprintf(texts[tx_avg_spd], 48, "%d km/h", avgKmh(s.avg_spd10))
                          : snprintf(texts[tx_avg_spd], 48, "-- km/h");
        const int tk = s.liveTripKm();
        tk >= 0 ? snprintf(texts[tx_trip], 48, "%d km", tk) : snprintf(texts[tx_trip], 48, "--- km");
        s.ext10.stamp ? snprintf(texts[tx_ext], 48, "%.1f C", s.ext10.value / 10.0)
                      : snprintf(texts[tx_ext], 48, "--.- C");
        s.int10.stamp ? snprintf(texts[tx_cabin], 48, "%.1f C", s.int10.value / 10.0)
                      : snprintf(texts[tx_cabin], 48, "--");
        s.bat.stamp ? snprintf(texts[tx_bat], 48, "%d%%", s.bat.value) : snprintf(texts[tx_bat], 48, "--%%");
    }

    void render(const State& s) {
        blank();
        const unsigned lang = s.turkish ? 1u : 0u;
        ids[im_bg_full] = 55000u + lang;
        ids[im_bg_split] = 55002u + lang;
        const Alert alert = buildAlert(s);
        ids[im_check_icon] = checkImg(alert.level);
        ids[im_eng_badge] = 55165u + lang * 7u + unsigned(s.enginePhase());
        snprintf(texts[tx_chk_title], 48, "%s", alert.title);
        snprintf(texts[tx_chk_sub], 48, "%s", alert.sub);
        if (s.sport.valid & SPORT_KMH) snprintf(texts[tx_speed], 48, "%d", s.sport.kmh);
        else snprintf(texts[tx_speed], 48, "---");
        snprintf(texts[tx_gear], 48, "%s", s.gear_ms ? s.gear : "--");
        int oil = 0, cool = 0, gbx = 0;
        if (s.oilValue(oil)) {
            snprintf(texts[tx_oil], 48, "%d C", oil);
            ids[im_bar_oil] = 55010u + clampIdx(oil, 40, 160, 26);
        } else snprintf(texts[tx_oil], 48, "-- C");
        if (s.coolantValue(cool)) {
            snprintf(texts[tx_cool], 48, "%d C", cool);
            ids[im_bar_cool] = 55040u + clampIdx(cool, 40, 160, 26);
        } else snprintf(texts[tx_cool], 48, "-- C");
        if (s.gearboxValue(gbx)) snprintf(texts[tx_gbx], 48, "%d C", gbx);
        else snprintf(texts[tx_gbx], 48, "-- C");
        renderFuelFooter(s);
        formatHealth(s, ids, texts);
        formatRdc(s, ids, texts);
    }
};
}
#endif
