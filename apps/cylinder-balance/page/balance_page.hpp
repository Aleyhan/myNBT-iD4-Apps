// SPDX-License-Identifier: GPL-3.0-only
// one reading per cylinder while the car stands and idles; the page only reads
#ifndef APPS_CYLINDER_BALANCE_PAGE_BALANCE_PAGE_HPP
#define APPS_CYLINDER_BALANCE_PAGE_BALANCE_PAGE_HPP
#include "apps/cylinder-balance/balance/balance.hpp"
#include "apps/cylinder-balance/classic/classic.hpp"
#include "apps/cylinder-balance/home.h"
#include "platform/sport-page/sport-page.hpp"
#include "platform/sport-page/styled_screen.hpp"

namespace sport_page {
class BalancePage : public StyledScreen<Models> {
public:
    enum { log_ms = 10000 };

    BalancePage() : car_(), units_(units::metric_units()), seen_(0), logged_ms_(0), state_(-1) {}

    unsigned readings() const { return SPORT_RPM | SPORT_KMH | SPORT_COOLANT; }
    void units(const units::Choice& choice) { units_ = choice; }

    void enter() {
        seen_ = 0;
        logged_ms_ = 0;
        state_ = -1;
        car_ = balance::Car();
        sport::ChannelScale scales[balance::channels];
        useChannels(sport::readChannels(CYLINDERS_CHANNELS, scales, balance::channels) ? scales : 0);
    }

    // the install's channels file; for tests and enter()
    void useChannels(const sport::ChannelScale* scales) { readings_.useChannels(scales); }

    unsigned wantedDids(uint64_t) const { return readings_.wanted(); }

    void didRefused(unsigned i) {
        readings_.refuse(i);
        char line[32];
        snprintf(line, sizeof line, "channel %u refused", i);
        note(line);
    }

    void didReply(unsigned i, unsigned raw, uint64_t ms) {
        if (i >= balance::channels) return;
        const bool good = readings_.reply(i, raw, ms);
        if (!(seen_ & (1u << i))) {
            char line[48];
            snprintf(line, sizeof line, "channel %u raw=%u%s", i, raw, good ? "" : " rejected");
            note(line);
        }
        seen_ |= 1u << i;
    }

    void expire(uint64_t now) {
        readings_.expire(car_, now);
        record(now);
    }

    void select(const SportData& data, unsigned* ids) {
        car_.rpm = reported(data, SPORT_RPM, data.rpm);
        car_.kmh = reported(data, SPORT_KMH, data.kmh);
        car_.coolant = reported(data, SPORT_COOLANT, data.coolant);
        render(readings_.view(), ids);
    }
    void blank(unsigned* ids) { render(balance::View(), ids); }

    balance::View view() { return readings_.view(); }

private:
    static balance::Value reported(const SportData& data, unsigned bit, int number) {
        const balance::Value v = {data.valid & bit ? number : 0, (data.valid & bit) != 0};
        return v;
    }

    // the means as they are shown, in hundredths, to compare with a tester afterwards; - for a missing one
    void record(uint64_t ms) {
        const balance::View v = readings_.view();
        if (v.state == state_ && recent(ms, logged_ms_, log_ms)) return;
        logged_ms_ = ms;
        state_ = v.state;
        char line[160];
        int size = snprintf(line, sizeof line, "state=%d kind=%d rpm=%d coolant=%d cylinders=", state_, v.kind,
                            v.car.rpm.valid ? v.car.rpm.number : -1, v.car.coolant.valid ? v.car.coolant.number : -99);
        for (unsigned i = 0; i < v.fitted; ++i)
            size += v.cylinder[i].valid ? snprintf(line + size, sizeof line - size, "%d;", v.cylinder[i].number)
                                        : snprintf(line + size, sizeof line - size, "-;");
        note(line);
    }

    void render(const balance::View& v, unsigned* ids) {
        Models set;
        set.select(v, units_);
        show(set, ids);
    }

    balance::Car car_;
    units::Choice units_;
    unsigned seen_;
    uint64_t logged_ms_;
    int state_;
    balance::Readings readings_;
};
}
#endif
