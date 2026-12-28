// SPDX-License-Identifier: GPL-3.0-only
// engine health and four-wheel RDC image and label formatters for Favorites
#ifndef APPS_FAVORITES_PAGE_FORMAT_RDC_HPP
#define APPS_FAVORITES_PAGE_FORMAT_RDC_HPP
#include "apps/favorites/page/alerts.hpp"
#include "platform/sport-page/screen.hpp"

namespace favorites {
enum { img_first = 31, img_count = 23, txt_first = 220, txt_count = 35 };

enum ImageSlot {
    im_bg_full, im_bg_split, im_bar_oil, im_bar_cool, im_bar_cons, im_avg_mark, im_bar_tank,
    im_check_icon, im_eng_badge, im_hl_boost, im_hl_rail, im_hl_lam, im_hl_iat,
    im_whl_fl, im_whl_fr, im_whl_rl, im_whl_rr,
    im_ov_hood, im_ov_trunk, im_ov_dfl, im_ov_dfr, im_ov_drl, im_ov_drr
};

enum TextSlot {
    tx_speed, tx_gear, tx_split_rdc, tx_chk_title, tx_chk_sub,
    tx_oil, tx_cool, tx_gbx, tx_cons, tx_tank, tx_range,
    tx_boost_tag, tx_boost_val, tx_rail_tag, tx_rail_val,
    tx_lam_tag, tx_lam_val, tx_iat_tag, tx_iat_val,
    tx_avg, tx_avg_spd, tx_trip, tx_ext, tx_cabin, tx_bat,
    tx_rdc_tag, tx_rdc_foot,
    tx_fl_bar, tx_fl_tmp, tx_fr_bar, tx_fr_tmp,
    tx_rl_bar, tx_rl_tmp, tx_rr_bar, tx_rr_tmp
};

inline unsigned lineImg(Level lv) { return lv == lvl_crit ? 55182u : lv == lvl_warn ? 55181u : 55180u; }
inline unsigned wheelImg(Level lv) {
    return lv == lvl_ok ? 55190u : lv == lvl_warn ? 55191u : lv == lvl_crit ? 55192u : 55193u;
}

inline void formatHealth(const State& s, unsigned* ids, char (*tx)[sport_page::text_size]) {
    const HealthItem b = s.boost(), r = s.rail(), l = s.lambda(), ia = s.intakeAir();
    ids[im_hl_boost] = lineImg(b.level);
    ids[im_hl_rail] = lineImg(r.level);
    ids[im_hl_lam] = lineImg(l.level);
    ids[im_hl_iat] = lineImg(ia.level);
    snprintf(tx[tx_boost_tag], 48, "%s", !b.valid ? "--" : b.level == lvl_none ? "--" : b.level == lvl_ok ? "OK" :
             b.level == lvl_warn ? "DIFF" : b.positive_diff ? "OVER" : "LEAK");
    if (!b.valid) snprintf(tx[tx_boost_val], 48, "--");
    else if (b.level < lvl_warn) snprintf(tx[tx_boost_val], 48, "%.2f bar", b.actual);
    else snprintf(tx[tx_boost_val], 48, "%+.2f", b.diff);
    snprintf(tx[tx_rail_tag], 48, "%s", !r.valid ? "--" : r.level == lvl_none ? "--" : r.level == lvl_ok ? "OK" :
             r.level == lvl_warn ? "DIFF" : r.positive_diff ? "HIGH" : "LOW");
    if (!r.valid) snprintf(tx[tx_rail_val], 48, "--");
    else if (r.level < lvl_warn) snprintf(tx[tx_rail_val], 48, "%.0f bar", r.actual);
    else snprintf(tx[tx_rail_val], 48, "%+.0f bar", r.diff);
    snprintf(tx[tx_lam_tag], 48, "%s", !l.valid ? "--" : l.level == lvl_none ? "--" : l.level == lvl_ok ? "OK" :
             l.level == lvl_warn ? "DIFF" : l.positive_diff ? "LEAN" : "RICH");
    if (!l.valid) snprintf(tx[tx_lam_val], 48, "--");
    else if (l.level < lvl_warn) snprintf(tx[tx_lam_val], 48, "%.2f", l.actual);
    else snprintf(tx[tx_lam_val], 48, "%+.2f", l.diff);
    snprintf(tx[tx_iat_tag], 48, "%s", !ia.valid ? "--" : ia.level == lvl_ok ? "OK" :
             ia.level == lvl_crit ? "HOT" : "HIGH");
    if (!ia.valid) snprintf(tx[tx_iat_val], 48, "--");
    else snprintf(tx[tx_iat_val], 48, "%.0f C", ia.actual);
}

inline void formatRdc(const State& s, unsigned* ids, char (*tx)[sport_page::text_size]) {
    const bool tr = s.turkish;
    const unsigned slots[4][2] = {{tx_fl_bar, tx_fl_tmp}, {tx_fr_bar, tx_fr_tmp},
                                  {tx_rl_bar, tx_rl_tmp}, {tx_rr_bar, tx_rr_tmp}};
    int worst = -1;
    unsigned valid_count = 0;
    Level worst_lv = lvl_ok;
    for (unsigned i = 0; i < 4; ++i) {
        const Wheel& w = s.wheels[i];
        const Level lv = w.level();
        ids[im_whl_fl + i] = wheelImg(lv);
        if (w.stamp) {
            ++valid_count;
            snprintf(tx[slots[i][0]], 48, "%.1f bar", w.mbar / 1000.0);
            if (w.temp_c > -100) snprintf(tx[slots[i][1]], 48, "%d C", w.temp_c);
            else snprintf(tx[slots[i][1]], 48, "-- C");
            if (lv > worst_lv) { worst_lv = lv; worst = int(i); }
        } else {
            snprintf(tx[slots[i][0]], 48, "-- bar");
            snprintf(tx[slots[i][1]], 48, "-- C");
        }
    }
    ids[im_ov_hood] = s.body.hood ? 55200u : 55199u;
    ids[im_ov_trunk] = s.body.trunk ? 55201u : 55199u;
    ids[im_ov_dfl] = s.body.fl ? 55202u : 55199u;
    ids[im_ov_dfr] = s.body.fr ? 55203u : 55199u;
    ids[im_ov_drl] = s.body.rl ? 55204u : 55199u;
    ids[im_ov_drr] = s.body.rr ? 55205u : 55199u;
    if (s.body.anyOpen()) {
        snprintf(tx[tx_rdc_tag], 48, "%s", tr ? "ACIK" : "OPEN");
        snprintf(tx[tx_rdc_foot], 48, "%s", tr ? "Kapilari kontrol et" : "Check doors / lids");
    } else if (worst >= 0) {
        const Wheel& w = s.wheels[worst];
        const bool hot = w.reason() == whl_hot;
        snprintf(tx[tx_rdc_tag], 48, "%s", hot ? (tr ? "SICAK" : "HOT") :
                 worst_lv == lvl_crit ? (tr ? "DUSUK" : "LOW") : (tr ? "KONTROL" : "CHECK"));
        if (hot) snprintf(tx[tx_rdc_foot], 48, "%s %d C", wheelName(unsigned(worst), tr), w.temp_c);
        else snprintf(tx[tx_rdc_foot], 48, "%s %.1f bar", wheelName(unsigned(worst), tr), w.mbar / 1000.0);
    } else if (valid_count == 4) {
        snprintf(tx[tx_rdc_tag], 48, "OK");
        snprintf(tx[tx_rdc_foot], 48, tr ? "Hedef 2.2 on - 2.4 arka" : "Target 2.2 front - 2.4 rear");
    } else {
        snprintf(tx[tx_rdc_tag], 48, "--");
        snprintf(tx[tx_rdc_foot], 48, "%s", tr ? "RDC verisi yok" : "No RDC data");
    }
    char p[4][8];
    for (unsigned i = 0; i < 4; ++i)
        s.wheels[i].stamp ? snprintf(p[i], 8, "%.1f", s.wheels[i].mbar / 1000.0) : snprintf(p[i], 8, "--");
    snprintf(tx[tx_split_rdc], 48, "%s %s | %s %s", p[0], p[1], p[2], p[3]);
}
}
#endif
