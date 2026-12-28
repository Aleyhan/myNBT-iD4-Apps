// SPDX-License-Identifier: GPL-3.0-only
// scalar and rolling fuel-consumption CDS parsers for Favorites
#ifndef APPS_FAVORITES_PAGE_FEEDS_HPP
#define APPS_FAVORITES_PAGE_FEEDS_HPP
#include "apps/favorites/page/body.hpp"

namespace favorites {
enum FeedRoute {
    feed_gear, feed_cons, feed_fuel, feed_avg_cons, feed_avg_spd, feed_odo,
    feed_ext, feed_int, feed_bat, feed_doors, feed_lid, feed_trunk, feed_lang,
    feed_count
};

struct Scalar {
    uint64_t stamp;
    int value, unit;

    Scalar() : stamp(0), value(0), unit(0) {}

    void read(const char* text, uint64_t ms, const char* key, const char* mem, int low, int high, int step = 1000) {
        int64_t raw = 0;
        stamp = 0;
        value = 0;
        if (!ms || !sport_page::cds::thousandths(text, key, mem, raw)) return;
        if (raw < int64_t(low) * step || raw > int64_t(high) * step || raw % step) return;
        value = int(raw / step);
        stamp = ms;
    }

    void average(const char* text, uint64_t ms, const char* key, const char* mem, int limit, int max_u) {
        Scalar u;
        u.read(text, ms, key, "unit", 1, max_u);
        read(text, u.stamp, key, mem, 0, limit, 100);
        unit = stamp ? u.value : 0;
    }
};

struct ConsWindow {
    enum { max_gap_ms = 1500, max_flow_lph = 150, jitter_ms = 300, max_step = 60000 };
    Scalar samples[6];
    unsigned count;

    ConsWindow() : samples(), count(0) {}

    void expire(uint64_t ms) {
        if (count && !recent(ms, samples[count - 1].stamp, max_gap_ms + 1)) count = 0;
    }

    void push(const char* text, uint64_t ms) {
        Scalar s;
        s.read(text, ms, "consumption", 0, 0, 65535);
        expire(ms);
        if (!s.stamp) { count = 0; return; }
        if (count && ms == samples[count - 1].stamp) --count;
        if (count) {
            const unsigned delta = unsigned(s.value - samples[count - 1].value) & 0xffffu;
            const uint64_t gap = ms - samples[count - 1].stamp;
            if (delta > max_step || delta * 36 > max_flow_lph * (gap + jitter_ms) * 10) count = 0;
        }
        if (count == 6) { memmove(samples, samples + 1, 5 * sizeof(Scalar)); --count; }
        samples[count++] = s;
    }

    int tenths(int kmh, bool speed_ok) const {
        if (!speed_ok || kmh < 0 || kmh > 400 || count < 2) return -1;
        const double sec = (samples[count - 1].stamp - samples[0].stamp) / 1000.0;
        if (sec < 2.0) return -1;
        unsigned delta = 0;
        for (unsigned i = 1; i < count; ++i) delta += unsigned(samples[i].value - samples[i - 1].value) & 0xffffu;
        const double lph = delta / sec * 0.0036;
        const double rate = kmh >= 5 ? lph / kmh * 100.0 : lph;
        return rate > 999.9 ? -1 : int(rate * 10.0 + 0.5);
    }
};
}
#endif
