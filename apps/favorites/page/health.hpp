// SPDX-License-Identifier: GPL-3.0-only
// paired MEVD1725 engine health with persistence debounce, RDC wheel and Cold Start
#ifndef APPS_FAVORITES_PAGE_HEALTH_HPP
#define APPS_FAVORITES_PAGE_HEALTH_HPP
#include <stdint.h>

namespace favorites {
enum Level { lvl_none, lvl_ok, lvl_info, lvl_warn, lvl_crit };
enum EnginePhase { eng_off, eng_wait, eng_go, eng_warming, eng_ready, eng_high, eng_hot };
enum WheelReason { whl_none, whl_ok, whl_low, whl_hot };

struct Wheel {
    uint64_t stamp;
    int mbar, temp_c, target_mbar;
    Wheel() : stamp(0), mbar(0), temp_c(-1000), target_mbar(2200) {}

    WheelReason reason() const {
        if (!stamp) return whl_none;
        const int diff = target_mbar - mbar;
        const bool pressure_bad = diff * 5 >= target_mbar || mbar <= 1500 || diff >= 250;
        const bool temp_bad = temp_c > -100 && temp_c >= 80;
        if (temp_bad && !pressure_bad) return whl_hot;
        if (pressure_bad) return whl_low;
        return whl_ok;
    }

    Level level() const {
        if (!stamp) return lvl_none;
        const int diff = target_mbar - mbar;
        const bool temp_crit = temp_c > -100 && temp_c >= 100;
        const bool temp_warn = temp_c > -100 && temp_c >= 80;
        if (diff * 5 >= target_mbar || mbar <= 1500 || temp_crit) return lvl_crit;
        if (diff >= 250 || temp_warn) return lvl_warn;
        return lvl_ok;
    }
};

struct Metric {
    uint64_t stamp;
    double value;
    bool valid;
    Metric() : stamp(0), value(0), valid(false) {}
};

struct HealthItem {
    Level level;
    bool valid, paired, positive_diff;
    double actual, diff;
    HealthItem() : level(lvl_none), valid(false), paired(false), positive_diff(false), actual(0), diff(0) {}
};

// suppresses single-frame turbo lag or overrun fuel-cut spikes until sustained for hold_ms
struct HealthDebounce {
    uint64_t warn_ms, crit_ms;
    Level active;
    HealthDebounce() : warn_ms(0), crit_ms(0), active(lvl_none) {}

    Level step(Level raw, uint64_t now, unsigned hold_ms) {
        if (raw < lvl_warn) { warn_ms = crit_ms = 0; active = raw; return raw; }
        if (!warn_ms) warn_ms = now;
        if (raw == lvl_crit) {
            if (!crit_ms) crit_ms = now;
            if (now >= crit_ms && now - crit_ms >= hold_ms) { active = lvl_crit; return active; }
        } else {
            crit_ms = 0;
        }
        if (now >= warn_ms && now - warn_ms >= hold_ms) { active = lvl_warn; return active; }
        if (active < lvl_warn) active = lvl_ok;
        return active;
    }
};

struct ColdStart {
    bool latched;
    uint64_t below980_ms;
    // start latched so an unlatched cold engine at 500..999 RPM still proves 2 s below 980
    ColdStart() : latched(true), below980_ms(0) {}

    void update(uint64_t now, int rpm, bool rpm_ok, bool parked, bool cold, bool moving) {
        if (!rpm_ok || rpm < 500) { latched = true; below980_ms = 0; return; }
        if (!cold || moving) { latched = false; below980_ms = 0; return; }
        if (!parked) { below980_ms = 0; return; }
        if (rpm >= 1000) { latched = true; below980_ms = 0; return; }
        if (rpm < 980) {
            if (!below980_ms) below980_ms = now;
            if (now >= below980_ms && now - below980_ms >= 2000) latched = false;
        } else {
            below980_ms = 0;
        }
    }
};

inline bool pairedStamps(const Metric& a, const Metric& t, uint64_t window_ms = 600) {
    if (!a.valid || !t.valid) return false;
    const uint64_t hi = a.stamp > t.stamp ? a.stamp : t.stamp;
    const uint64_t lo = a.stamp < t.stamp ? a.stamp : t.stamp;
    return hi - lo <= window_ms;
}

inline HealthItem evalPaired(const Metric& a, const Metric& t, double scale, double offset, double warn, double crit) {
    HealthItem r;
    if (!a.valid) return r;
    r.valid = true;
    r.actual = (a.value - offset) * scale;
    r.level = lvl_none;
    if (pairedStamps(a, t)) {
        r.paired = true;
        r.diff = (a.value - t.value) * scale;
        r.positive_diff = r.diff >= 0;
        const double mag = r.diff < 0 ? -r.diff : r.diff;
        r.level = mag >= crit ? lvl_crit : mag > warn ? lvl_warn : lvl_ok;
    }
    return r;
}
}
#endif
