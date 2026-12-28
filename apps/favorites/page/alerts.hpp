// SPDX-License-Identifier: GPL-3.0-only
// critical Check Control queue and Cold Start status priority builder for Favorites
#ifndef APPS_FAVORITES_PAGE_ALERTS_HPP
#define APPS_FAVORITES_PAGE_ALERTS_HPP
#include "apps/favorites/page/alerts_warn.hpp"

namespace favorites {
inline void collectBodyAlerts(const State& s, Alert& out) {
    const bool tr = s.turkish;
    const char* sub = tr ? "Surus oncesi kapatin" : "Close before driving";
    if (s.body.hood) out.push(lvl_crit, tr ? "KAPUT ACIK" : "HOOD OPEN", sub);
    if (s.body.trunk) out.push(lvl_crit, tr ? "BAGAJ ACIK" : "TRUNK OPEN", sub);
    if (s.body.fl) out.push(lvl_crit, tr ? "SURUCU KAPISI" : "DRIVER DOOR", sub);
    if (s.body.fr) out.push(lvl_crit, tr ? "SAG ON KAPI" : "PASSENGER DOOR", sub);
    if (s.body.rl) out.push(lvl_crit, tr ? "SOL ARKA KAPI" : "REAR LEFT DOOR", sub);
    if (s.body.rr) out.push(lvl_crit, tr ? "SAG ARKA KAPI" : "REAR RIGHT DOOR", sub);
}

inline void collectHealthCrit(const State& s, Alert& out) {
    const bool tr = s.turkish;
    char t[48];
    const HealthItem rail = s.rail(), boost = s.boost(), lam = s.lambda(), iat = s.intakeAir();
    if (rail.level == lvl_crit) {
        snprintf(t, sizeof t, "%s %+.0f BAR", tr ? "YAKIT RAYI" : "FUEL RAIL", rail.diff);
        out.push(lvl_crit, t, rail.diff < 0 ? (tr ? "Hedef basincin altinda" : "Below DME target")
                                            : (tr ? "Hedef basincin ustunde" : "Above DME target"));
    }
    if (boost.level == lvl_crit) {
        snprintf(t, sizeof t, "%s %+.2f BAR", tr ? "TURBO" : "BOOST", boost.diff);
        out.push(lvl_crit, t, boost.diff < 0 ? (tr ? "Turbo basinc kacagi" : "Boost leak / underboost")
                                             : (tr ? "Asiri turbo basinci" : "Overboost deviation"));
    }
    if (lam.level == lvl_crit) {
        snprintf(t, sizeof t, "%s %+.2f", tr ? "KARISIM" : "LAMBDA", lam.diff);
        out.push(lvl_crit, t, lam.diff > 0 ? (tr ? "Fakir karisim uyarisi" : "Lean mixture warning")
                                           : (tr ? "Zengin karisim uyarisi" : "Rich mixture warning"));
    }
    if (iat.level == lvl_crit) {
        snprintf(t, sizeof t, "%s %.0f C", tr ? "EMME HAVASI" : "INTAKE AIR", iat.actual);
        out.push(lvl_crit, t, tr ? "Emme havasi cok sicak" : "High charge air temp");
    }
}

inline void collectCritAlerts(const State& s, Alert& out) {
    const bool tr = s.turkish;
    char t[48], sub[48];
    for (unsigned i = 0; i < 4; ++i) {
        if (s.wheels[i].level() != lvl_crit) continue;
        snprintf(t, sizeof t, "%s %.1f BAR", wheelName(i, tr), s.wheels[i].mbar / 1000.0);
        const bool hot = s.wheels[i].temp_c >= 100;
        if (hot) {
            snprintf(sub, sizeof sub, tr ? "Lastik asiri sicak (%d C)" : "Tyre overheat (%d C)", s.wheels[i].temp_c);
        } else {
            snprintf(sub, sizeof sub, "%s", tr ? "Basinci hemen kontrol et" : "Check tyre pressure now");
        }
        out.push(lvl_crit, t, sub);
    }
    int v = 0;
    if (s.coolantValue(v) && v >= 125) {
        snprintf(t, sizeof t, "%s %d C", tr ? "MOTOR SUYU" : "COOLANT", v);
        out.push(lvl_crit, t, tr ? "Hararet kritik - Dur" : "Engine overheated - Stop");
    }
    if (s.oilValue(v) && v >= 143) {
        snprintf(t, sizeof t, "%s %d C", tr ? "MOTOR YAGI" : "ENGINE OIL", v);
        out.push(lvl_crit, t, tr ? "N13 DME koruma siniri" : "N13 DME component protection");
    }
    if (s.gearboxValue(v) && v >= 130) {
        snprintf(t, sizeof t, "%s %d C", tr ? "SANZIMAN" : "GEARBOX", v);
        out.push(lvl_crit, t, tr ? "ZF Hot Mode 2 - Tork kisma" : "ZF Hot Mode 2 - Torque limit");
    }
    collectHealthCrit(s, out);
    if (s.tankLevel() == lvl_crit) {
        snprintf(t, sizeof t, "%s %d L", tr ? "REZERV" : "RESERVE", s.tank.value);
        out.push(lvl_crit, t, tr ? "Acil yakit seviyesi" : "Urgent fuel level");
    }
    if (s.batteryLevel() == lvl_crit) {
        snprintf(t, sizeof t, "%s %d%%", tr ? "AKU" : "BATTERY", s.bat.value);
        out.push(lvl_crit, t, tr ? "Kis mars siniri (IBS)" : "Winter startability limit");
    }
}

inline Alert buildAlert(const State& s) {
    Alert out;
    if (!s.moving()) collectBodyAlerts(s, out);
    collectCritAlerts(s, out);
    if (s.moving()) collectBodyAlerts(s, out);
    collectWarnAlerts(s, out);
    const bool tr = s.turkish;
    const EnginePhase ph = s.enginePhase();
    // Cold Start WAIT/GO outranks info-only ICE RISK on freezing mornings, only when core telemetry is ready
    if (s.coreTelemetryReady() && (out.extra == 0 || out.level < lvl_warn)) {
        if (ph == eng_wait) {
            Alert cs;
            cs.level = lvl_info;
            snprintf(cs.title, sizeof cs.title, tr ? "SOGUK MARS %d RPM" : "COLD START %d RPM", s.sport.rpm);
            snprintf(cs.sub, sizeof cs.sub, "%s", tr ? "980 devir alti bekleniyor" : "Wait for < 980 RPM (2s)");
            return cs;
        }
        if (ph == eng_go) {
            Alert cs;
            cs.level = lvl_ok;
            snprintf(cs.title, sizeof cs.title, "GO %d RPM", s.sport.rpm);
            snprintf(cs.sub, sizeof cs.sub, "%s", tr ? "Rolanti oturdu - Sakin sur" : "Idle settled - Drive gently");
            return cs;
        }
    }
    if (out.extra > 1) {
        char base[sport_page::text_size];
        snprintf(base, sizeof base, "%s", out.title);
        snprintf(out.title, sizeof out.title, "%.38s (+%u)", base, out.extra - 1);
        return out;
    }
    if (out.extra == 1) return out;
    if (!s.coreTelemetryReady()) {
        out.level = lvl_none;
        snprintf(out.title, sizeof out.title, "%s", tr ? "KISMI VERI" : "LIMITED DATA");
        snprintf(out.sub, sizeof out.sub, "%s", tr ? "Arac verisi bekleniyor" : "Waiting for vehicle data");
    } else if (ph == eng_off) {
        out.level = lvl_none;
        snprintf(out.title, sizeof out.title, "%s", tr ? "KONTAK ACIK" : "IGNITION ON");
        snprintf(out.sub, sizeof out.sub, "%s", tr ? "Motor calismiyor" : "Engine stopped");
    } else {
        out.level = lvl_ok;
        snprintf(out.title, sizeof out.title, "%s", tr ? "SISTEM NORMAL" : "CHECK OK");
        snprintf(out.sub, sizeof out.sub, "%s", tr ? "Tum degerler normal" : "All systems normal");
    }
    return out;
}
}
#endif
