// SPDX-License-Identifier: GPL-3.0-only
// one clear permission per confirmation visit and current vehicle interlocks
#ifndef APPS_FAULT_CODES_PAGE_PERMISSION_HPP
#define APPS_FAULT_CODES_PAGE_PERMISSION_HPP

#include "apps/fault-codes/page/records.hpp"

namespace faults {
struct Sample {
    uint64_t stamp;
    int value;
    uint64_t motion_ms;
};

inline bool fresh(uint64_t now, uint64_t stamp, uint64_t limit_ms) {
    return stamp && now >= stamp && now - stamp < limit_ms;
}

inline bool within(uint64_t now, uint64_t since, uint64_t limit_ms) {
    return since && (now < since || now - since < limit_ms);
}

class Permission {
public:
    explicit Permission(uint64_t created)
        : created_(created), confirmed_(0), pressed_(0), last_clear_(0), until_(0), unit_(kNoUnit),
          read_(0), readable_(), cleared_(), samples() {}

    void visit(unsigned unit, uint64_t now) {
        confirmed_ = now;
        pressed_ = 0;
        unit_ = unit;
    }

    void leave() { visit(kNoUnit, 0); }

    void press(uint64_t now) {
        if (!pressed_ && unit_ != kNoUnit && fresh(now, confirmed_, 60000)) pressed_ = now;
    }

    // a clear needs a complete read of an identified unit
    void read(const Result& result, uint64_t stamp) {
        read_ = stamp;
        for (unsigned i = 0; i < kNoUnit; ++i) readable_[i] = false;
        for (unsigned i = 0; i < result.units; ++i)
            readable_[result.unit[i].address] = result.unit[i].state == ok && result.unit[i].identified;
    }
    void forget() { read_ = 0; }

    void sample(unsigned property, Sample next) {
        Sample& current = samples[property];
        if (next.motion_ms > current.motion_ms) current.motion_ms = next.motion_ms;
        if (next.stamp >= current.stamp) {
            current.stamp = next.stamp;
            current.value = next.value;
        }
    }

    const char* take(unsigned unit, uint64_t now, bool running) {
        if (!clearable(unit) || unit != unit_ || !fresh(now, confirmed_, 60000) || !fresh(now, pressed_, 2000)) {
            leave();
            return "Open confirmation and select Clear now.";
        }
        const uint64_t pressed = pressed_;
        leave();
        if (running) return "A diagnostic reader is still running.";
        if (!fresh(now, read_, 300000) || !readable_[unit]) return "Read this unit again before clearing.";
        if (samples[0].value < 0 || !fresh(now, samples[0].stamp, 5001))
            return "Engine speed is unavailable or stale.";
        if (samples[0].value || fresh(now, samples[0].motion_ms, 10000)) return "Stop the engine before clearing.";
        if (samples[1].value < 0 || !fresh(now, samples[1].stamp, 5001))
            return "Vehicle speed is unavailable or stale.";
        if (samples[1].value || fresh(now, samples[1].motion_ms, 10000)) return "Stop the vehicle before clearing.";
        if (!created_ || now < created_ || now - created_ < 30000) return "Wait 30 seconds after startup.";
        // the same unit needs time to test itself again, another one only a moment
        if (within(now, last_clear_, 10000) || within(now, cleared_[unit], 60000))
            return "Wait a moment before the next clear.";
        // the reader sends nothing after the press and both stationary readings have gone stale
        until_ = pressed + 2000;
        for (unsigned i = 0; i < 2; ++i) {
            if (samples[i].stamp + 5001 < until_) until_ = samples[i].stamp + 5001;
        }
        return 0;
    }

    uint64_t until() const { return until_; }

    void started(unsigned unit, uint64_t now) {
        last_clear_ = cleared_[unit] = now;
        readable_[unit] = false;
    }

private:
    uint64_t created_, confirmed_, pressed_, last_clear_, until_;
    unsigned unit_;
    uint64_t read_;
    bool readable_[kNoUnit];
    uint64_t cleared_[kNoUnit];

public:
    Sample samples[2];
};
}
#endif
