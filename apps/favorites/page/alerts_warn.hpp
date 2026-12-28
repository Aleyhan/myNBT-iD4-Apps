// SPDX-License-Identifier: GPL-3.0-only
// warning and info Check Control collectors for Favorites
#ifndef APPS_FAVORITES_PAGE_ALERTS_WARN_HPP
#define APPS_FAVORITES_PAGE_ALERTS_WARN_HPP
#include "apps/favorites/page/state.hpp"
#include "platform/sport-page/screen.hpp"
#include <stdio.h>

namespace favorites {
struct Alert {
    Level level;
    char title[sport_page::text_size];
    char sub[sport_page::text_size];
    unsigned extra;

    Alert() : level(lvl_ok), title(), sub(), extra(0) {}

    void push(Level lv, const char* t, const char* s) {
        if (extra == 0 && !title[0]) {
            level = lv;
            snprintf(title, sizeof title, "%s", t);
            snprintf(sub, sizeof sub, "%s", s);
        }
        ++extra;
    }
};

inline const char* wheelName(unsigned i, bool tr) {
    static const char* const en[4] = {"FRONT LEFT", "FRONT RIGHT", "REAR LEFT", "REAR RIGHT"};
    static const char* const tn[4] = {"SOL ON", "SAG ON", "SOL ARKA", "SAG ARKA"};
    return (tr ? tn : en)[i & 3u];
}

inline void collectHealthWarn(const State& s, Alert& out) {
    const bool tr = s.turkish;
    char t[48];
    const HealthItem rail = s.rail(), boost = s.boost(), lam = s.lambda(), iat = s.intakeAir();
    if (rail.level == lvl_warn) {
        snprintf(t, sizeof t, "%s %+.0f BAR", tr ? "YAKIT RAYI" : "FUEL RAIL", rail.diff);
        out.push(lvl_warn, t, tr ? "Basinc sapmasi" : "Rail pressure diff");
    }
    if (boost.level == lvl_warn) {
        snprintf(t, sizeof t, "%s %+.2f BAR", tr ? "TURBO" : "BOOST", boost.diff);
        out.push(lvl_warn, t, tr ? "Turbo basinc sapmasi" : "Boost pressure diff");
    }
    if (lam.level == lvl_warn) {
        snprintf(t, sizeof t, "%s %+.2f", tr ? "KARISIM" : "LAMBDA", lam.diff);
        out.push(lvl_warn, t, tr ? "Karisim sapmasi" : "Lambda deviation");
    }
    if (iat.level == lvl_warn) {
        snprintf(t, sizeof t, "%s %.0f C", tr ? "EMME HAVASI" : "INTAKE AIR", iat.actual);
        out.push(lvl_warn, t, tr ? "Emme havasi yuksek" : "Elevated intake air");
    }
}

inline void collectWarnAlerts(const State& s, Alert& out) {
    const bool tr = s.turkish;
    char t[48], sub[48];
    int v = 0;
    if (s.oilValue(v) && v >= 130 && v < 143) {
        snprintf(t, sizeof t, "%s %d C", tr ? "MOTOR YAGI" : "ENGINE OIL", v);
        out.push(lvl_warn, t, tr ? "Yuku azalt" : "Drive moderately");
    }
    if (s.coolantValue(v) && v >= 117 && v < 125) {
        snprintf(t, sizeof t, "%s %d C", tr ? "MOTOR SUYU" : "COOLANT", v);
        out.push(lvl_warn, t, tr ? "BMW sogutma korumasi" : "BMW cooling guard");
    }
    if (s.gearboxValue(v) && v >= 120 && v < 130) {
        snprintf(t, sizeof t, "%s %d C", tr ? "SANZIMAN" : "GEARBOX", v);
        out.push(lvl_warn, t, tr ? "ZF Hot Mode 1 - Sogutma" : "ZF Hot Mode 1 - Cooling");
    }
    if (s.tankLevel() == lvl_warn) {
        snprintf(t, sizeof t, "%s %d L", tr ? "REZERV" : "RESERVE", s.tank.value);
        out.push(lvl_warn, t, tr ? "Yakit rezervi" : "Fuel reserve");
    }
    for (unsigned i = 0; i < 4; ++i) {
        if (s.wheels[i].level() != lvl_warn) continue;
        snprintf(t, sizeof t, "%s %.1f BAR", wheelName(i, tr), s.wheels[i].mbar / 1000.0);
        snprintf(sub, sizeof sub, "%s %.1f bar", tr ? "Hedef" : "Target", s.wheels[i].target_mbar / 1000.0);
        out.push(lvl_warn, t, sub);
    }
    collectHealthWarn(s, out);
    if (s.dme_faults > 0) {
        snprintf(t, sizeof t, tr ? "DME %d ARIZA" : "DME %d FAULT", s.dme_faults);
        out.push(lvl_warn, t, tr ? "Detay: Fault Memory" : "Open Fault Memory");
    }
    if (s.batteryLevel() == lvl_warn) {
        snprintf(t, sizeof t, "%s %d%%", tr ? "AKU" : "BATTERY", s.bat.value);
        out.push(lvl_warn, t, tr ? "IBS tasarruf modu" : "IBS conservation mode");
    }
    if (s.ext10.stamp && s.ext10.value <= 30) {
        snprintf(t, sizeof t, "%s %.1f C", tr ? "BUZLANMA" : "ICE RISK", s.ext10.value / 10.0);
        out.push(lvl_info, t, tr ? "Soguk zemin riski" : "Cold road surface");
    }
}
}
#endif
