// SPDX-License-Identifier: GPL-3.0-only
// the replies of the engine control unit: their kind, their ranges, and their mean while the car stands and idles
#ifndef APPS_CYLINDER_BALANCE_BALANCE_READINGS_HPP
#define APPS_CYLINDER_BALANCE_BALANCE_READINGS_HPP
#include "apps/cylinder-balance/balance/mean.hpp"
#include "apps/cylinder-balance/balance/view.hpp"
#include "platform/sport-channels/sport-channels.hpp"

namespace balance {
// the order of reader/files.cpp and installer/channels.js
enum { count = places, channels };

class Readings {
public:
    enum { fresh_ms = 10000, settle_ms = 3000 };
    enum { running_rpm = 400, idle_rpm = 1300, warm_c = 60 };

    Readings() : fitted_(0) { useChannels(0); }

    // null when nothing is installed; a petrol engine has as many cylinders as its table, a diesel says how many
    void useChannels(const sport::ChannelScale* scales) {
        unsigned present = 0;
        for (unsigned i = 0; i < channels; ++i) {
            scale_[i] = scales ? scales[i] : sport::ChannelScale();
            present += i < places && scale_[i].present;
        }
        const sport::ChannelScale& first = scale_[0];
        kind_ = first.add != 0 ? correction : first.mul >= 0.2 ? microseconds : per_second;
        loaded_ = present != 0;
        counted_ = scale_[count].present;
        fitted_ = counted_ ? 0 : present;
        reset();
    }

    void reset() {
        clear();
        refused_ = 0;
        now_ms_ = idle_from_ = 0;
        range_ = 0;
        idle_ = false;
        car_ = Car();
    }

    unsigned wanted() const {
        if (!loaded_) return 0;
        const unsigned mask = fitted_ ? (1u << fitted_) - 1 : 1u << count;
        return mask & ~refused_;
    }

    void refuse(unsigned i) {
        if (i < channels) refused_ |= 1u << i;
        if (i < places) cylinder_[i] = Mean();
    }

    // false for a reply that no engine can mean
    bool reply(unsigned i, unsigned raw, uint64_t ms) {
        const double value = sport::scaled(scale_[i], raw);
        if (ms > now_ms_) now_ms_ = ms;
        if (i == count) {
            const bool good = value == 3 || value == 4 || value == 6;
            if (good) fitted_ = unsigned(value);
            return good;
        }
        if (!allowed(raw, value)) {
            cylinder_[i] = Mean();
            return false;
        }
        if (idle_ && ms >= idle_from_ + settle_ms) cylinder_[i].add(value, ms);
        return true;
    }

    // an idle that ends or begins starts every mean afresh
    void expire(const Car& car, uint64_t now) {
        now_ms_ = now;
        car_ = car;
        const bool idle = running() && car.rpm.number <= idle_rpm && car.kmh.valid && !car.kmh.number;
        if (idle != idle_) {
            clear();
            idle_from_ = now;
        }
        idle_ = idle;
    }

    View view() {
        View v = View();
        v.kind = kind_;
        v.fitted = fitted_;
        v.car = car_;
        bool any = false;
        double most = 0;
        for (unsigned i = 0; i < fitted_; ++i) {
            const Mean& mean = cylinder_[i];
            if (!mean.stored || now_ms_ > mean.stamp + fresh_ms) continue;
            const double value = mean.value() * 100;
            v.cylinder[i].number = int(value < 0 ? value - 0.5 : value + 0.5);
            v.cylinder[i].valid = any = true;
            most = most < v.size(i) ? v.size(i) : most;
        }
        v.range = range_ = widened(most / 100);
        v.state = state(any);
        return v;
    }

private:
    bool running() const { return car_.rpm.valid && car_.rpm.number >= running_rpm; }

    void clear() {
        for (unsigned i = 0; i < places; ++i) cylinder_[i] = Mean();
    }

    // the ends of a number's range stand for a missing signal
    bool allowed(unsigned raw, double value) const {
        if (kind_ == correction) return value > -50 && value < 50;
        const unsigned bits = 8 * scale_[0].bytes, sign = 1u << (bits - 1);
        return raw != sign && raw != sign - 1;
    }

    // the bars keep their scale until a reading needs a wider one
    unsigned widened(double most) const {
        static const unsigned fuel[] = {5, 10, 20, 50}, time[] = {50, 100, 200, 500, 1000, 2000, 5000};
        static const unsigned speed[] = {5, 10, 20, 50, 100, 200};
        const unsigned* const steps = kind_ == correction ? fuel : kind_ == microseconds ? time : speed;
        const unsigned last = kind_ == correction ? 3 : kind_ == microseconds ? 6 : 5;
        unsigned i = 0;
        while (i < last && (steps[i] < range_ || most > steps[i])) ++i;
        return steps[i];
    }

    View::State state(bool any) const {
        if (!loaded_) return View::unset;
        if (!car_.rpm.valid) return View::waiting;
        if (!running()) return View::off;
        if (!idle_) return View::away;
        if (!fitted_) return refused_ & (1u << count) ? View::uncounted : View::waiting;
        if (!any) return View::waiting;
        return car_.coolant.valid && car_.coolant.number < warm_c ? View::cold : View::idle;
    }

    sport::ChannelScale scale_[channels];
    Mean cylinder_[places];
    Car car_;
    Kind kind_;
    unsigned fitted_, refused_, range_;
    uint64_t now_ms_, idle_from_;
    bool loaded_, counted_, idle_;
};
}
#endif
