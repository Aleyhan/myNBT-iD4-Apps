// SPDX-License-Identifier: GPL-3.0-only
// CDS delivery, status-file polling and staleness expiry helpers for Favorites
#ifndef APPS_FAVORITES_PAGE_SCREEN_IO_HPP
#define APPS_FAVORITES_PAGE_SCREEN_IO_HPP
#include "apps/favorites/ram_files.h"
#include "apps/favorites/page/format.hpp"
#include "platform/sport-page/files.hpp"

namespace favorites {
inline void deliverFeed(State& st, unsigned i, const char* text, uint64_t ms) {
    switch (i) {
    case feed_gear: parseGear(text, ms, st.gear, st.gear_ms); break;
    case feed_cons: st.cons.push(text, ms); break;
    case feed_fuel:
        st.range.read(text, ms, "fuel", "range", 0, 3000);
        st.tank.read(text, ms, "fuel", "tanklevel", 0, 99);
        st.reserve.read(text, ms, "fuel", "reserve", 0, 1);
        break;
    case feed_avg_cons: st.avg_cons10.average(text, ms, "averageConsumption", "averageConsumption2", 999, 4); break;
    case feed_avg_spd: st.avg_spd10.average(text, ms, "averageSpeed", "averageSpeed2", 4000, 2); break;
    case feed_odo: {
        Scalar odo;
        odo.read(text, ms, "odometer", 0, 0, 999999);
        if (odo.stamp) {
            st.odo_last = odo.value;
            if (st.odo_start < 0) st.odo_start = odo.value;
        }
        break;
    }
    case feed_ext: st.ext10.read(text, ms, "temperatureExterior", 0, -600, 700, 100); break;
    case feed_int: st.int10.read(text, ms, "temperatureInterior", 0, -600, 900, 100); break;
    case feed_bat: st.bat.read(text, ms, "battery", 0, 0, 100); break;
    case feed_doors: st.body.readDoors(text, ms); break;
    case feed_lid: st.body.readLid(text, ms); break;
    case feed_trunk: st.body.readTrunk(text, ms); break;
    case feed_lang: parseTurkish(text, st.turkish); break;
    }
}

inline void readStatusRecord(State& st, uint64_t now, const char* path = RAM3_FAV_STATUS) {
    char buf[64];
    const int fd = open_record(path);
    if (fd < 0) return;
    const ssize_t n = read(fd, buf, sizeof buf - 1);
    close(fd);
    if (n <= 0) return;
    buf[n] = 0;
    long long stamp = 0;
    int trip = -1, faults = -1;
    if (sscanf(buf, "%lld %d %d", &stamp, &trip, &faults) == 3 && stamp > 0 && uint64_t(stamp) <= now)
        st.applyTrip(uint64_t(stamp), trip, faults);
}

inline void expireState(State& st, uint64_t now, unsigned first_oil_ms) {
    st.now_ms = now;
    if (!st.oil_until_ms) st.oil_until_ms = now + first_oil_ms;
    st.cons.expire(now);
    if (!recent(now, st.gear_ms, 6000)) st.gear_ms = 0;
    Scalar* fs[] = {&st.range, &st.tank, &st.reserve, &st.avg_cons10,
                    &st.avg_spd10, &st.ext10, &st.int10, &st.bat};
    for (unsigned i = 0; i < sizeof fs / sizeof *fs; ++i)
        if (!recent(now, fs[i]->stamp, 6000)) *fs[i] = Scalar();
    for (unsigned i = 0; i < ch_count; ++i) {
        const unsigned ttl = i == ch_ambient ? 60000u :
                             i >= ch_gearbox ? 15000u : 6001u;
        if (!recent(now, st.uds[i].stamp, ttl)) st.uds[i] = Metric();
    }
    for (unsigned i = 0; i < 4; ++i)
        if (!recent(now, st.wheels[i].stamp, 25000)) st.wheels[i].stamp = 0;
}
}
#endif
