// SPDX-License-Identifier: GPL-3.0-only
// channel scaling and built-in MEVD1725 plus GSB231 conversions for Favorites
#ifndef APPS_FAVORITES_PAGE_CHANNELS_HPP
#define APPS_FAVORITES_PAGE_CHANNELS_HPP
#include "platform/sport-channels/sport-channels.hpp"
#include <stdint.h>

namespace favorites {
enum ChannelId {
    ch_boost_abs, ch_boost_tgt, ch_rail_act, ch_rail_tgt,
    ch_lam_act, ch_lam_tgt, ch_charge_air, ch_ambient,
    ch_gearbox, ch_oil_sensor,
    ch_rdc_fl, ch_rdc_fr, ch_rdc_rl, ch_rdc_rr,
    ch_count
};

struct Channels {
    sport::ChannelScale scales[ch_count];
    bool loaded;

    Channels() : loaded(false) {}

    void load(const char* path) { loaded = sport::readChannels(path, scales, ch_count); }

    unsigned absent() const {
        if (!loaded) return (1u << ch_rdc_fl) | (1u << ch_rdc_fr) | (1u << ch_rdc_rl) | (1u << ch_rdc_rr);
        unsigned mask = 0;
        for (unsigned i = 0; i < ch_count; ++i)
            if (!scales[i].present) mask |= 1u << i;
        return mask;
    }

    unsigned did(unsigned i) const {
        static const unsigned builtin[ch_count] = {
            0x4205, 0x4AB0, 0x58EF, 0x5837, 0x5889, 0x5816, 0x580F, 0x4201,
            0xDA12, 0x4425, 0, 0, 0, 0
        };
        if (i >= ch_count) return 0;
        return loaded ? scales[i].did : builtin[i];
    }

    static int roundInt(double v) { return int(v < 0 ? v - 0.5 : v + 0.5); }

    bool decode(unsigned i, unsigned raw, double& out) const {
        if (i >= ch_count) return false;
        if (loaded) {
            const sport::ChannelScale& c = scales[i];
            if (!c.present || (c.bytes < 4 && (raw >> (8 * c.bytes)))) return false;
            out = sport::scaled(c, raw);
            return true;
        }
        return decodeBuiltin(i, raw, out);
    }

    // packed RDCi channel: high byte = pressure * 25 mbar, low byte = temp_c + 40
    bool decodeRdc(unsigned i, unsigned raw, int& mbar, int& temp_c) const {
        if (i < ch_rdc_fl || i > ch_rdc_rr) return false;
        if (loaded && !scales[i].present) return false;
        if (loaded && scales[i].bytes == 2 && scales[i].mul == 1.0 && scales[i].div == 1.0 && scales[i].add == 0.0) {
            const unsigned p = (raw >> 8) & 0xFFu, t = raw & 0xFFu;
            if (p == 0xFFu || t == 0xFFu) return false;
            mbar = int(p) * 25;
            temp_c = int(t) - 40;
            return mbar >= 0 && mbar <= 6000 && temp_c >= -40 && temp_c <= 160;
        }
        double bar = 0;
        if (!decode(i, raw, bar) || bar < 0 || bar > 6.0) return false;
        mbar = roundInt(bar * 1000.0);
        temp_c = -1000;
        return true;
    }

    bool oilNothing(unsigned raw) const {
        double v = 0;
        return decode(ch_oil_sensor, raw, v) && v > -0.004 && v < 0.004;
    }

private:
    static bool decodeBuiltin(unsigned i, unsigned raw, double& out) {
        if (i == ch_charge_air) {
            if (raw > 255u) return false;
            out = double(raw) * 0.75 - 48.0;
            return true;
        }
        if (i >= ch_rdc_fl || raw > 65535u) return false;
        const int s16 = int(raw & 0xFFFFu) - ((raw & 0x8000u) ? 65536 : 0);
        switch (i) {
        case ch_boost_abs: out = double(raw) * 0.078125; return true;
        case ch_boost_tgt:
        case ch_ambient: out = double(raw) * 0.0390625; return true;
        case ch_rail_act:
        case ch_rail_tgt: out = double(raw) * 0.0005; return true;
        case ch_lam_act:
        case ch_lam_tgt: out = double(raw) / 4096.0; return true;
        case ch_gearbox: out = double(s16) - 48.0; return true;
        case ch_oil_sensor: out = double(s16) * 0.1; return true;
        default: return false;
        }
    }
};
}
#endif
