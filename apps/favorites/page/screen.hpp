// SPDX-License-Identifier: GPL-3.0-only
// Favorites Sport screen wiring thirteen CDS streams, fourteen UDS channels and parked check
#ifndef APPS_FAVORITES_PAGE_SCREEN_HPP
#define APPS_FAVORITES_PAGE_SCREEN_HPP
#include "apps/favorites/home.h"
#include "apps/favorites/page/screen_io.hpp"
#include "platform/sport-page/sport-page.hpp"

namespace sport_page {
class Favorites : public Screen {
    enum { first_oil_ms = 4000, oil_hold_ms = 15000 };
    favorites::Channels channels_;
    favorites::State state_;
    favorites::View view_;
    unsigned refused_;
    uint64_t reply_ms_[favorites::ch_count];
    bool check_asked_, check_cancel_;

public:
    Favorites() : channels_(), state_(), view_(), refused_(0), reply_ms_(),
                  check_asked_(false), check_cancel_(false) { enter(); }

    unsigned first() const { return favorites::img_first; }
    unsigned count() const { return favorites::img_count; }
    unsigned firstText() const { return favorites::txt_first; }
    unsigned texts() const { return favorites::txt_count; }
    const char* text(unsigned i) const { return i < favorites::txt_count ? view_.texts[i] : ""; }
    unsigned readings() const { return SPORT_RPM | SPORT_KMH | SPORT_COOLANT | SPORT_OIL; }

    const Feed* feed(unsigned i) const {
        static const Feed feeds[favorites::feed_count] = {
            {"driving.gear", 500, 2000, true}, {"engine.consumption", 1000, 1100, false},
            {"sensors.fuel", 1000, 2000, true}, {"driving.averageConsumption", 1000, 2000, false},
            {"driving.averageSpeed", 1000, 2000, false}, {"driving.odometer", 1000, 2000, false},
            {"sensors.temperatureExterior", 1000, 2000, false}, {"sensors.temperatureInterior", 1000, 2000, true},
            {"sensors.battery", 1000, 2000, false}, {"sensors.doors", 500, 2000, true},
            {"sensors.lid", 1000, 2000, true}, {"sensors.trunk", 1000, 2000, true},
            {"vehicle.language", 5000, 10000, true}
        };
        return i < favorites::feed_count ? feeds + i : 0;
    }

    void enter() {
        channels_.load(FAV_CHANNELS);
        refused_ = channels_.absent();
        state_ = favorites::State();
        state_.oil_refused = (refused_ & (1u << favorites::ch_oil_sensor)) != 0;
        for (unsigned i = 0; i < favorites::ch_count; ++i) reply_ms_[i] = 0;
        check_asked_ = check_cancel_ = false;
        view_.blank();
    }

    void useChannels(const favorites::Channels& c) {
        channels_ = c;
        refused_ = channels_.absent();
        state_.oil_refused = (refused_ & (1u << favorites::ch_oil_sensor)) != 0;
    }

    void deliver(unsigned i, const char* text, uint64_t ms) { favorites::deliverFeed(state_, i, text, ms); }

    const char* const* task(uint64_t) {
        static const char* const args[] = {FAV_CHECK, 0};
        if (check_asked_ || !state_.parked()) return 0;
        check_asked_ = true;
        return args;
    }

    void moves(uint64_t) { check_cancel_ = true; }
    bool cancelTask() const { return check_cancel_; }
    void taskEnded(uint64_t now, bool) { favorites::readStatusRecord(state_, now); }

    unsigned wantedDids(uint64_t now) const {
        unsigned mask = 0;
        for (unsigned i = 0; i < favorites::ch_count; ++i) {
            const unsigned gap = i == favorites::ch_ambient ? 20000u :
                                 i >= favorites::ch_rdc_fl ? 5000u :
                                 i >= favorites::ch_gearbox ? 3000u : 450u;
            if (!recent(now, reply_ms_[i], gap)) mask |= 1u << i;
        }
        return mask & ~refused_;
    }

    void didRefused(unsigned i) {
        if (i >= favorites::ch_count) return;
        refused_ |= 1u << i;
        state_.uds[i] = favorites::Metric();
        if (i == favorites::ch_oil_sensor) state_.oil_refused = true;
    }

    void didReply(unsigned i, unsigned raw, uint64_t stamp) {
        using namespace favorites;
        if (i >= ch_count || !stamp || (refused_ & (1u << i))) return;
        reply_ms_[i] = stamp;
        if (i >= ch_rdc_fl) {
            int mbar = 0, tc = -1000;
            if (channels_.decodeRdc(i, raw, mbar, tc)) {
                Wheel& w = state_.wheels[i - ch_rdc_fl];
                w.stamp = stamp; w.mbar = mbar; w.temp_c = tc;
            }
            return;
        }
        double v = 0;
        if (!channels_.decode(i, raw, v)) return;
        if (i == ch_oil_sensor && (channels_.oilNothing(raw) || v < -40.0 || v > 200.0)) return;
        if (i == ch_gearbox && (v < -40.0 || v > 180.0)) return;
        if (i == ch_charge_air && (v < -40.0 || v > 150.0)) return;
        state_.uds[i].stamp = stamp;
        state_.uds[i].value = v;
        state_.uds[i].valid = true;
        if (i == ch_oil_sensor) state_.oil_until_ms = stamp + oil_hold_ms;
    }

    void expire(uint64_t now) {
        favorites::expireState(state_, now, first_oil_ms);
        favorites::readStatusRecord(state_, now);
        state_.stepHealth(now);
    }

    void select(const SportData& data, unsigned* ids) {
        state_.sport = data;
        int oil = 0, cool = 0;
        const bool cold = (state_.oilValue(oil) && oil < 80) || (state_.coolantValue(cool) && cool < 80);
        state_.cold.update(state_.now_ms, data.rpm, (data.valid & SPORT_RPM) != 0,
                           state_.parked(), cold, state_.moving());
        view_.render(state_);
        for (unsigned i = 0; i < favorites::img_count; ++i) ids[i] = view_.ids[i];
    }

    void blank(unsigned* ids) {
        view_.blank();
        for (unsigned i = 0; i < favorites::img_count; ++i) ids[i] = view_.ids[i];
    }

    const favorites::State& state() const { return state_; }
    const favorites::View& view() const { return view_; }
};
}
#endif
