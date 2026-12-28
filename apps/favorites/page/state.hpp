// SPDX-License-Identifier: GPL-3.0-only
// combined live Favorites telemetry state and BMW N13B16 plus ZF 8HP45 thresholds
#ifndef APPS_FAVORITES_PAGE_STATE_HPP
#define APPS_FAVORITES_PAGE_STATE_HPP
#include "apps/favorites/page/channels.hpp"
#include "apps/favorites/page/feeds.hpp"
#include "apps/favorites/page/health.hpp"
#include "platform/sport-page/samples.hpp"

namespace favorites {
struct State {
    enum { front_target_mbar = 2200, rear_target_mbar = 2400, health_hold_ms = 2000 };
    SportData sport;
    ConsWindow cons;
    Scalar range, tank, reserve, avg_cons10, avg_spd10, ext10, int10, bat;
    BodyOpen body;
    ColdStart cold;
    HealthDebounce boost_db, rail_db, lam_db;
    Metric uds[ch_count];
    Wheel wheels[4];
    char gear[4];
    uint64_t gear_ms, oil_until_ms, now_ms, status_stamp_ms;
    int trip_km, odo_start, odo_last, dme_faults;
    bool turkish, oil_refused;

    State() : sport(), cons(), range(), tank(), reserve(), avg_cons10(), avg_spd10(), ext10(), int10(), bat(),
              body(), cold(), boost_db(), rail_db(), lam_db(), uds(), wheels(), gear(), gear_ms(0),
              oil_until_ms(0), now_ms(0), status_stamp_ms(0), trip_km(-1), odo_start(-1), odo_last(-1),
              dme_faults(-1), turkish(false), oil_refused(false) {
        wheels[0].target_mbar = wheels[1].target_mbar = front_target_mbar;
        wheels[2].target_mbar = wheels[3].target_mbar = rear_target_mbar;
    }

    bool oilValue(int& out) const {
        if (!oil_refused && now_ms < oil_until_ms && uds[ch_oil_sensor].valid) {
            out = Channels::roundInt(uds[ch_oil_sensor].value);
            return true;
        }
        if (sport.valid & SPORT_OIL) { out = sport.oil; return true; }
        return false;
    }

    bool coolantValue(int& out) const {
        if (sport.valid & SPORT_COOLANT) { out = sport.coolant; return true; }
        return false;
    }

    bool gearboxValue(int& out) const {
        if (!uds[ch_gearbox].valid) return false;
        out = Channels::roundInt(uds[ch_gearbox].value);
        return true;
    }

    bool parked() const { return (sport.valid & SPORT_KMH) && sport.kmh == 0 && gear_ms && gear[0] == 'P'; }
    bool moving() const { return (sport.valid & SPORT_KMH) && sport.kmh > 0; }
    bool coreTelemetryReady() const {
        int o = 0, c = 0;
        return (sport.valid & (SPORT_RPM | SPORT_KMH)) != 0 && (oilValue(o) || coolantValue(c));
    }

    EnginePhase enginePhase() const {
        const bool rpm_ok = (sport.valid & SPORT_RPM) != 0;
        if (rpm_ok && sport.rpm < 500) return eng_off;
        int oil = 0, cool = 0;
        const bool has_oil = oilValue(oil), has_cool = coolantValue(cool);
        if ((has_oil && oil >= 143) || (has_cool && cool >= 125)) return eng_hot;
        if ((has_oil && oil >= 130) || (has_cool && cool >= 117)) return eng_high;
        const bool is_cold = (has_oil && oil < 80) || (has_cool && cool < 80);
        if (rpm_ok && parked() && is_cold) return cold.latched ? eng_wait : eng_go;
        if (is_cold || (rpm_ok && !has_oil && !has_cool)) return eng_warming;
        return (has_oil || has_cool) ? eng_ready : eng_off;
    }

    HealthItem boostRaw() const {
        if (!uds[ch_ambient].valid) return HealthItem();
        return evalPaired(uds[ch_boost_abs], uds[ch_boost_tgt], 0.001, uds[ch_ambient].value, 0.15, 0.25);
    }

    HealthItem railRaw() const { return evalPaired(uds[ch_rail_act], uds[ch_rail_tgt], 10.0, 0.0, 15.0, 25.0); }
    HealthItem lambdaRaw() const { return evalPaired(uds[ch_lam_act], uds[ch_lam_tgt], 1.0, 0.0, 0.05, 0.09); }

    HealthItem boost() const { HealthItem r = boostRaw(); r.level = boost_db.active; return r; }
    HealthItem rail() const { HealthItem r = railRaw(); r.level = rail_db.active; return r; }
    HealthItem lambda() const { HealthItem r = lambdaRaw(); r.level = lam_db.active; return r; }

    void stepHealth(uint64_t now) {
        boost_db.step(boostRaw().level, now, health_hold_ms);
        rail_db.step(railRaw().level, now, health_hold_ms);
        lam_db.step(lambdaRaw().level, now, health_hold_ms);
    }

    HealthItem intakeAir() const {
        HealthItem r;
        if (!uds[ch_charge_air].valid) return r;
        r.valid = true;
        r.actual = uds[ch_charge_air].value;
        r.level = r.actual >= 70.0 ? lvl_crit : r.actual >= 60.0 ? lvl_warn : lvl_ok;
        return r;
    }

    Level tankLevel() const {
        if (!tank.stamp) return lvl_none;
        if (tank.value <= 5) return lvl_crit;
        if (tank.value <= 8 || (reserve.stamp && reserve.value == 1)) return lvl_warn;
        return lvl_ok;
    }

    Level batteryLevel() const {
        if (!bat.stamp) return lvl_none;
        if (bat.value < 50) return lvl_crit;
        if (bat.value < 60) return lvl_warn;
        return lvl_ok;
    }

    void applyTrip(uint64_t stamp, int km, int faults) {
        if (stamp <= status_stamp_ms) return;
        status_stamp_ms = stamp;
        if (km >= 0) { trip_km = km; odo_start = odo_last; }
        if (faults >= 0 && faults < 100) dme_faults = faults;
    }

    int liveTripKm() const {
        if (trip_km >= 0) return trip_km + (odo_start >= 0 && odo_last > odo_start ? odo_last - odo_start : 0);
        return odo_start >= 0 && odo_last >= odo_start ? odo_last - odo_start : -1;
    }
};
}
#endif
