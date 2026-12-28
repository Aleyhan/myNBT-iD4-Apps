// SPDX-License-Identifier: GPL-3.0-only
// open door, hood, trunk, gear and language CDS parsers for Favorites
#ifndef APPS_FAVORITES_PAGE_BODY_HPP
#define APPS_FAVORITES_PAGE_BODY_HPP
#include "platform/sport-page/value.hpp"
#include "platform/idrive/page_runtime.hpp"
#include <stdio.h>
#include <string.h>

namespace favorites {
struct BodyOpen {
    bool doors_known, lid_known, trunk_known;
    bool fl, fr, rl, rr, hood, trunk;

    BodyOpen() : doors_known(false), lid_known(false), trunk_known(false),
                 fl(false), fr(false), rl(false), rr(false), hood(false), trunk(false) {}

    static bool readDoorBit(const char* text, const char* inner, bool& open) {
        int64_t v = 0;
        if (!sport_page::cds::thousandths(text, "doors", inner, v)) return false;
        if (v != 0 && v != 1000) return false;
        open = (v == 1000);
        return true;
    }

    // change-driven CDS body flags stay latched for the visit; partial payloads preserve omitted doors
    void readDoors(const char* text, uint64_t ms) {
        if (!text || !ms) return;
        bool v = false;
        bool any = false;
        if (readDoorBit(text, "driver", v)) { fl = v; any = true; }
        if (readDoorBit(text, "passenger", v)) { fr = v; any = true; }
        if (readDoorBit(text, "driverRear", v)) { rl = v; any = true; }
        if (readDoorBit(text, "passengerRear", v)) { rr = v; any = true; }
        if (any) doors_known = true;
    }

    void readLid(const char* text, uint64_t ms) {
        int64_t v = 0;
        if (ms && sport_page::cds::thousandths(text, "lid", 0, v) && (v == 0 || v == 1000)) {
            hood = (v == 1000);
            lid_known = true;
        }
    }

    void readTrunk(const char* text, uint64_t ms) {
        int64_t v = 0;
        if (ms && sport_page::cds::thousandths(text, "trunk", 0, v) && (v == 0 || v == 1000)) {
            trunk = (v == 1000);
            trunk_known = true;
        }
    }

    bool anyOpen() const { return fl || fr || rl || rr || hood || trunk; }
};

inline void parseGear(const char* text, uint64_t ms, char* out, uint64_t& stamp) {
    if (!text || !ms) return;
    int64_t raw = 0;
    // BMW CDS driving.gear: 0=invalid, 1=N, 2=R, 3=P, 4=D, 5..12=D1..D8 (verify live on car)
    if (sport_page::cds::thousandths(text, "gear", 0, raw)) {
        const int g = int(raw / 1000);
        if (g == 1) snprintf(out, 4, "N");
        else if (g == 2) snprintf(out, 4, "R");
        else if (g == 3) snprintf(out, 4, "P");
        else if (g == 4) snprintf(out, 4, "D");
        else if (g >= 5 && g <= 12) snprintf(out, 4, "D%d", g - 4);
        else return;
        stamp = ms;
        return;
    }
    const char* key = strstr(text, "\"gear\"");
    if (!key) return;
    const char* q = strchr(key + 6, '"');
    if (!q || !q[1]) return;
    ++q;
    char tmp[4];
    unsigned n = 0;
    while (n < 3 && q[n] && q[n] != '"') { tmp[n] = q[n]; ++n; }
    if (!n || q[n] != '"') return;
    tmp[n] = 0;
    memcpy(out, tmp, n + 1);
    stamp = ms;
}

// Turkish iDrive language code 16 or "tr" string; all other languages fall back to English
inline bool parseTurkish(const char* text, bool& is_tr) {
    if (!text) return false;
    int64_t raw = 0;
    if (sport_page::cds::thousandths(text, "language", 0, raw)) {
        is_tr = (raw == 16000);
        return true;
    }
    if (strstr(text, "\"tr\"") || strstr(text, "\"TR\"") || strstr(text, "turkish")) {
        is_tr = true;
        return true;
    }
    if (strstr(text, "\"language\"")) { is_tr = false; return true; }
    return false;
}
}
#endif
