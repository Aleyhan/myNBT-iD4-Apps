// SPDX-License-Identifier: GPL-3.0-only
// the replies of the engine control unit: the absolute oil pressure, the air pressure and the oil sensor
#ifndef APPS_OIL_PRESSURE_OIL_READINGS_HPP
#define APPS_OIL_PRESSURE_OIL_READINGS_HPP
#include "apps/oil-pressure/oil/view.hpp"
#include "platform/sport-channels/sport-channels.hpp"

namespace oil {
// the order of reader/files.cpp and installer/channels.js
enum Channel { pressure, ambient, sensor, channels };

class Readings {
public:
    enum { fresh_ms = 2500, ambient_ms = 120000, sensor_ms = 15000 };
    enum { ambient_every_ms = 30000, sensor_every_ms = 5000 };
    // the pressure builds up after the start, so the first seconds are no lowest value
    enum { running_rpm = 500, settle_ms = 5000 };

    Readings() { useChannels(0); }

    void useChannels(const sport::ChannelScale* scales) {
        for (unsigned i = 0; i < channels; ++i) scale_[i] = scales ? scales[i] : sport::ChannelScale();
        reset();
    }

    void reset() {
        for (unsigned i = 0; i < channels; ++i) {
            stamp_[i] = 0;
            value_[i] = 0;
            refused_[i] = !scale_[i].present;
        }
        lowest_ = highest_ = rpm_ = idrive_oil_ = Value();
        now_ms_ = running_from_ = 0;
    }

    bool loaded() const { return scale_[pressure].present && scale_[ambient].present; }

    unsigned wanted(uint64_t now) const {
        if (!loaded()) return 0;
        unsigned mask = refused_[pressure] ? 0 : 1u << pressure;
        if (!refused_[ambient] && due(ambient, now, ambient_every_ms)) mask |= 1u << ambient;
        if (!refused_[sensor] && due(sensor, now, sensor_every_ms)) mask |= 1u << sensor;
        return mask;
    }

    void refuse(unsigned i) {
        if (i >= channels) return;
        refused_[i] = true;
        stamp_[i] = 0;
    }

    // false for a reply that no engine can mean
    bool reply(unsigned i, unsigned raw, uint64_t ms) {
        const double value = sport::scaled(scale_[i], raw);
        if (ms > now_ms_) now_ms_ = ms;
        const bool good = allowed(i, value);
        // zero degrees is a sensor that is not there
        stamp_[i] = good ? ms : 0;
        value_[i] = good ? value : 0;
        if (good && i == pressure && running_from_ && ms >= running_from_ + settle_ms) keep();
        return good;
    }

    // engine speed and the oil temperature that iDrive reports
    void car(const Value& rpm, const Value& oil, uint64_t now) {
        now_ms_ = now;
        rpm_ = rpm;
        idrive_oil_ = oil;
        const bool running = rpm.valid && rpm.number >= running_rpm;
        if (!running) running_from_ = 0;
        else if (!running_from_) running_from_ = now;
    }

    View view() const {
        View v = View();
        v.now = relative();
        v.lowest = lowest_;
        v.highest = highest_;
        v.rpm = rpm_;
        v.celsius = idrive_oil_;
        if (fresh(sensor, sensor_ms)) {
            const Value own = {int(value_[sensor] < 0 ? value_[sensor] - 0.5 : value_[sensor] + 0.5), true};
            v.celsius = own;
        }
        v.state = !loaded() ? View::unset : rpm_.valid && !running_from_ ? View::off :
                  v.now.valid ? View::running : View::waiting;
        return v;
    }

private:
    bool due(unsigned i, uint64_t now, uint64_t every) const { return !stamp_[i] || now >= stamp_[i] + every; }
    bool fresh(unsigned i, uint64_t limit) const { return stamp_[i] && now_ms_ <= stamp_[i] + limit; }

    static bool allowed(unsigned i, double value) {
        if (i == sensor) return value > -50 && value < 200 && (value > 0.004 || value < -0.004);
        return i == ambient ? value > 500 && value < 1200 : value > 500 && value < 15000;
    }

    // a sensor reads the air around while the engine stands, give or take a little
    Value relative() const {
        Value v = {0, fresh(pressure, fresh_ms) && fresh(ambient, ambient_ms)};
        if (v.valid) v.number = int((value_[pressure] - value_[ambient]) / 10 + 0.5);
        if (v.number < 0) v.number = 0;
        return v;
    }

    void keep() {
        const Value v = relative();
        if (!v.valid) return;
        if (!lowest_.valid || v.number < lowest_.number) lowest_ = v;
        if (!highest_.valid || v.number > highest_.number) highest_ = v;
    }

    sport::ChannelScale scale_[channels];
    uint64_t stamp_[channels], now_ms_, running_from_;
    double value_[channels];
    bool refused_[channels];
    Value lowest_, highest_, rpm_, idrive_oil_;
};
}
#endif
